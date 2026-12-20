#include "src/hoi4_world/states/hoi4_states_converter.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>
#include <external/fmt/include/fmt/ranges.h>
#include <src/hoi4_world/world/hoi4_world.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <queue>
#include <ranges>
#include <vector>

#include "src/configuration/configuration.h"
#include "src/maps/map_data.h"
#include "src/out_hoi4/world/out_world.h"
#include "src/support/converter_utils.h"
#include "src/support/named_type.h"



namespace
{

constexpr int kMaxFactorySlots = 12;


constexpr std::vector<std::string>& GetResourceNames()
{
   static std::vector<std::string> resource_names =
       {"steel", "oil", "tungsten", "aluminium", "chromium", "rubber", "coal"};
   return resource_names;
}


constexpr std::map<std::string, int>& GetNavalBasePoints()
{
   static std::map<std::string, int> naval_base_points = {
       {"port", 5},
       {"city", 4},
       {"mine", 3},
       {"farm", 2},
       {"wood", 1},
   };
   return naval_base_points;
}


bool AllVic3ProvincesAreInSameState(const std::vector<std::string>& vic3_provinces,
    int state_to_match,
    const std::map<std::string, int>& vic3_province_to_state_id_map)
{
   return std::ranges::all_of(vic3_provinces,
       [&vic3_province_to_state_id_map, state_to_match](const std::string& province_color) {
          const auto& state = vic3_province_to_state_id_map.find(province_color);
          return (state != vic3_province_to_state_id_map.end()) && (state->second == state_to_match);
       });
}


std::optional<int> GetStateIfSharedByAllProvinces(const std::vector<std::string>& vic3_provinces,
    const std::map<std::string, int>& vic3_province_to_state_id_map)
{
   std::string first_vic3_province = vic3_provinces.front();
   const auto& first_state = vic3_province_to_state_id_map.find(first_vic3_province);
   if (first_state == vic3_province_to_state_id_map.end())
   {
      Log(LogLevel::Warning) << fmt::format("Vic3 province {} was not in a state.", first_vic3_province);
      return std::nullopt;
   }

   if (AllVic3ProvincesAreInSameState(vic3_provinces, first_state->second, vic3_province_to_state_id_map))
   {
      return first_state->second;
   }

   return std::nullopt;
}


std::optional<int> FindStateWithMostOfSignificantProvinceType(const std::string& significant_province_type,
    const std::vector<std::string>& vic3_provinces,
    const std::map<std::string, vic3::ProvinceType>& significant_vic3_provinces,
    const std::map<std::string, int>& vic3_province_to_state_id_map)
{
   std::map<int, int> states_to_counts;
   for (const auto& vic3_province: vic3_provinces)
   {
      const auto& significant_province_itr = significant_vic3_provinces.find(vic3_province);
      if (significant_province_itr == significant_vic3_provinces.end())
      {
         continue;
      }
      if (significant_province_itr->second != significant_province_type)
      {
         continue;
      }

      const auto& state = vic3_province_to_state_id_map.find(vic3_province);
      if (state == vic3_province_to_state_id_map.end())
      {
         Log(LogLevel::Warning) << fmt::format("Vic3 province {} was not in a state.", vic3_province);
         continue;
      }

      if (auto [itr, success] = states_to_counts.emplace(state->second, 1); !success)
      {
         itr->second++;
      }
   }

   if (!states_to_counts.empty())
   {
      return std::ranges::max_element(states_to_counts, [](const auto& a, const auto& b) {
         return a.second < b.second;
      })->first;
   }

   return std::nullopt;
}


std::optional<int> DetermineStateWithMostImportantProvinces(const std::vector<std::string>& vic3_provinces,
    const std::map<std::string, int>& vic3_province_to_state_id_map,
    const std::map<std::string, vic3::ProvinceType>& significant_vic3_provinces)
{
   if (const std::optional<int> possible_state = FindStateWithMostOfSignificantProvinceType("city",
           vic3_provinces,
           significant_vic3_provinces,
           vic3_province_to_state_id_map);
       possible_state.has_value())
   {
      return *possible_state;
   }

   return FindStateWithMostOfSignificantProvinceType("port",
       vic3_provinces,
       significant_vic3_provinces,
       vic3_province_to_state_id_map);
}


std::optional<int> DetermineStateWithMostProvinces(const std::vector<std::string>& vic3_provinces,
    const std::map<std::string, int>& vic3_province_to_state_id_map)
{
   std::map<int, int> state_counts;
   for (const auto& vic3_province: vic3_provinces)
   {
      const auto& state = vic3_province_to_state_id_map.find(vic3_province);
      if (state == vic3_province_to_state_id_map.end())
      {
         Log(LogLevel::Warning) << fmt::format("Vic3 province {} was not in a state.", vic3_province);
         continue;
      }
      auto [iterator, success] = state_counts.emplace(state->second, 1);
      if (!success)
      {
         iterator->second++;
      }
   }

   if (state_counts.empty())
   {
      return std::nullopt;
   }

   const auto max_state_count =
       std::ranges::max_element(state_counts, [](std::pair<int, int> a, std::pair<int, int> b) {
          return a.second < b.second;
       });
   return max_state_count->first;
}


std::map<int, std::set<int>> PlaceHoi4ProvincesInStates(
    const std::map<std::string, vic3::ProvinceType>& significant_vic3_provinces,
    const std::map<std::string, int>& vic3_province_to_state_id_map,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const maps::ProvinceDefinitions& hoi4_province_definitions)
{
   std::map<int, std::set<int>> state_id_to_hoi4_provinces;

   for (const auto& [hoi4_province, vic3_provinces]: hoi4_to_vic3_province_mappings)
   {
      if (!hoi4_province_definitions.IsLandProvince(std::to_string(hoi4_province)))
      {
         continue;
      }

      if (vic3_provinces.empty())
      {
         Log(LogLevel::Warning) << fmt::format("No mapping for hoi4 province {}.", hoi4_province);
         continue;
      }

      std::optional<int> state_number;
      state_number = GetStateIfSharedByAllProvinces(vic3_provinces, vic3_province_to_state_id_map);
      if (!state_number)
      {
         state_number = DetermineStateWithMostImportantProvinces(vic3_provinces,
             vic3_province_to_state_id_map,
             significant_vic3_provinces);
      }
      if (!state_number.has_value())
      {
         state_number = DetermineStateWithMostProvinces(vic3_provinces, vic3_province_to_state_id_map);
      }

      if (state_number.has_value())
      {
         if (auto [itr, success] = state_id_to_hoi4_provinces.emplace(*state_number, std::set{hoi4_province}); !success)
         {
            itr->second.insert(hoi4_province);
         }
      }
   }

   return state_id_to_hoi4_provinces;
}


std::set<int> FindUnplacedLandProvinces(const std::map<int, std::set<int>>& state_id_to_hoi4_provinces,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const maps::ProvinceDefinitions& hoi4_province_definitions)
{
   std::set<int> placed_provinces;
   std::ranges::for_each(state_id_to_hoi4_provinces | std::views::values,
       [&placed_provinces](const std::set<int>& provinces) {
          placed_provinces.insert(provinces.begin(), provinces.end());
       });

   std::set<int> unplaced_provinces;
   for (const auto& [hoi4_province, vic3_provinces]: hoi4_to_vic3_province_mappings)
   {
      if (vic3_provinces.empty() || placed_provinces.contains(hoi4_province))
      {
         continue;
      }
      if (!hoi4_province_definitions.IsLandProvince(std::to_string(hoi4_province)))
      {
         continue;
      }
      unplaced_provinces.insert(hoi4_province);
   }

   return unplaced_provinces;
}


std::optional<int> FindStateOfMostNeighbors(int province,
    const std::map<std::string, int>& province_to_state_id,
    const maps::MapData& map_data)
{
   std::map<int, int> state_counts;
   for (const std::string& neighbor: map_data.GetNeighbors(std::to_string(province)))
   {
      const auto state = province_to_state_id.find(neighbor);
      if (state == province_to_state_id.end())
      {
         continue;
      }
      ++state_counts[state->second];
   }

   if (state_counts.empty())
   {
      return std::nullopt;
   }
   return std::ranges::max_element(state_counts,
       [](const std::pair<const int, int>& a, const std::pair<const int, int>& b) {
          return a.second < b.second;
       })
       ->first;
}


// For a province with no land neighbors in any state, such as an island, the state holding most of the placed HoI4
// provinces that share its Vic3 provinces.
std::optional<int> FindStateOfMappedSiblings(int province,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const std::map<std::string, std::set<int>>& vic3_to_hoi4_provinces,
    const std::map<std::string, int>& province_to_state_id)
{
   const auto vic3_provinces = hoi4_to_vic3_province_mappings.find(province);
   if (vic3_provinces == hoi4_to_vic3_province_mappings.end())
   {
      return std::nullopt;
   }

   std::set<int> siblings;
   for (const std::string& vic3_province: vic3_provinces->second)
   {
      if (const auto hoi4_provinces = vic3_to_hoi4_provinces.find(vic3_province);
          hoi4_provinces != vic3_to_hoi4_provinces.end())
      {
         siblings.insert(hoi4_provinces->second.begin(), hoi4_provinces->second.end());
      }
   }

   std::map<int, int> state_counts;
   for (const int sibling: siblings)
   {
      if (const auto state = province_to_state_id.find(std::to_string(sibling)); state != province_to_state_id.end())
      {
         ++state_counts[state->second];
      }
   }
   if (state_counts.empty())
   {
      return std::nullopt;
   }
   return std::ranges::max_element(state_counts,
       [](const std::pair<const int, int>& a, const std::pair<const int, int>& b) {
          return a.second < b.second;
       })
       ->first;
}


std::vector<std::pair<maps::Point, int>> GetPlacedProvinceCenters(
    const std::map<std::string, int>& province_to_state_id,
    const maps::MapData& map_data)
{
   std::vector<std::pair<maps::Point, int>> centers;
   for (const auto& [placed_province, state_id]: province_to_state_id)
   {
      if (const std::optional<maps::Point> center = map_data.GetCentermostPoint(placed_province); center.has_value())
      {
         centers.emplace_back(*center, state_id);
      }
   }
   return centers;
}


// The state of the placed province whose center is closest to the province's center. This ignores that the map wraps
// around east to west, so it is only a last resort.
std::optional<int> FindStateOfNearestProvince(int province,
    const std::vector<std::pair<maps::Point, int>>& placed_province_centers,
    const maps::MapData& map_data)
{
   const std::optional<maps::Point> center = map_data.GetCentermostPoint(std::to_string(province));
   if (!center.has_value())
   {
      return std::nullopt;
   }

   std::optional<int> nearest_state;
   int64_t shortest_distance_squared = std::numeric_limits<int64_t>::max();
   for (const auto& [placed_center, state_id]: placed_province_centers)
   {
      const int64_t delta_x = placed_center.x - center->x;
      const int64_t delta_y = placed_center.y - center->y;
      if (const int64_t distance_squared = (delta_x * delta_x) + (delta_y * delta_y);
          distance_squared < shortest_distance_squared)
      {
         shortest_distance_squared = distance_squared;
         nearest_state = state_id;
      }
   }

   return nearest_state;
}


// Provinces that touch no placed land, such as unowned islands, go to the state of the HoI4 provinces that share their
// Vic3 provinces, or failing that to the state of the nearest placed province.
void PlaceProvincesWithoutPlacedNeighbors(const std::set<int>& unplaced_provinces,
    std::map<int, std::set<int>>& state_id_to_hoi4_provinces,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const std::map<std::string, int>& province_to_state_id,
    const maps::MapData& map_data)
{
   if (unplaced_provinces.empty())
   {
      return;
   }

   std::map<std::string, std::set<int>> vic3_to_hoi4_provinces;
   for (const auto& [hoi4_province, vic3_provinces]: hoi4_to_vic3_province_mappings)
   {
      for (const std::string& vic3_province: vic3_provinces)
      {
         vic3_to_hoi4_provinces[vic3_province].insert(hoi4_province);
      }
   }
   const std::vector<std::pair<maps::Point, int>> placed_province_centers =
       GetPlacedProvinceCenters(province_to_state_id, map_data);

   std::map<int, int> new_placements;
   for (const int province: unplaced_provinces)
   {
      std::optional<int> state_id = FindStateOfMappedSiblings(province,
          hoi4_to_vic3_province_mappings,
          vic3_to_hoi4_provinces,
          province_to_state_id);
      if (!state_id.has_value())
      {
         state_id = FindStateOfNearestProvince(province, placed_province_centers, map_data);
      }
      if (!state_id.has_value())
      {
         Log(LogLevel::Warning) << fmt::format("Hoi4 province {} could not be placed in any state.", province);
         continue;
      }
      new_placements.emplace(province, *state_id);
      Log(LogLevel::Debug) << fmt::format(
          "Hoi4 province {} had no Vic3 state or placed neighbors, placed it with Vic3 state {}.",
          province,
          *state_id);
   }
   for (const auto& [province, state_id]: new_placements)
   {
      state_id_to_hoi4_provinces[state_id].insert(province);
   }
}


// A HoI4 land province whose Vic3 provinces are in no Vic3 state (unowned land in the save) would end up in no HoI4
// state, and HoI4 refuses to load a map with such a province. Give each one to the state holding most of its
// neighbors, repeating so that runs of such provinces fill in from their edges.
void PlaceUnplacedLandProvinces(std::map<int, std::set<int>>& state_id_to_hoi4_provinces,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    const maps::MapData& map_data)
{
   std::set<int> unplaced_provinces =
       FindUnplacedLandProvinces(state_id_to_hoi4_provinces, hoi4_to_vic3_province_mappings, hoi4_province_definitions);

   std::map<std::string, int> province_to_state_id;
   for (const auto& state_and_provinces: state_id_to_hoi4_provinces)
   {
      const int state_id = state_and_provinces.first;
      std::ranges::transform(state_and_provinces.second,
          std::inserter(province_to_state_id, province_to_state_id.end()),
          [state_id](const int province) {
             return std::make_pair(std::to_string(province), state_id);
          });
   }

   bool placed_any = true;
   while (!unplaced_provinces.empty() && placed_any)
   {
      std::map<int, int> new_placements;
      for (const int province: unplaced_provinces)
      {
         if (const std::optional<int> state_id = FindStateOfMostNeighbors(province, province_to_state_id, map_data);
             state_id.has_value())
         {
            new_placements.emplace(province, *state_id);
         }
      }

      placed_any = !new_placements.empty();
      for (const auto& [province, state_id]: new_placements)
      {
         state_id_to_hoi4_provinces[state_id].insert(province);
         province_to_state_id.emplace(std::to_string(province), state_id);
         unplaced_provinces.erase(province);
         Log(LogLevel::Debug) << fmt::format(
             "Hoi4 province {} had no Vic3 state, placed it with neighboring Vic3 state {}.",
             province,
             state_id);
      }
   }

   PlaceProvincesWithoutPlacedNeighbors(unplaced_provinces,
       state_id_to_hoi4_provinces,
       hoi4_to_vic3_province_mappings,
       province_to_state_id,
       map_data);
}


std::vector<int> SortVic3StatesByIndustryDescending(const vic3::Buildings& vic3_buildings,
    const std::map<int, std::set<int>>& vic3_state_id_to_hoi4_provinces)
{
   std::vector<int> vic3_state_ids;
   std::ranges::copy(vic3_state_id_to_hoi4_provinces | std::views::keys, std::back_inserter(vic3_state_ids));
   const auto by_vic3_industry = [vic3_buildings](const int& lhs, const int& rhs) {
      return vic3_buildings.GetTotalGoodSalesValueInState(lhs) > vic3_buildings.GetTotalGoodSalesValueInState(rhs);
   };
   std::ranges::sort(vic3_state_ids, by_vic3_industry);
   return vic3_state_ids;
}


std::set<int> GetWastelandProvinces(const std::map<int, hoi4::DefaultState>& default_states)
{
   std::set<int> wasteland_provinces;
   for (const hoi4::DefaultState& default_state: default_states | std::views::values)
   {
      if (!default_state.IsImpassable())
      {
         continue;
      }

      wasteland_provinces.insert(default_state.GetProvinces().begin(), default_state.GetProvinces().end());
   }

   return wasteland_provinces;
}


std::map<std::string, std::string> GetAllSignificantProvinces(
    const std::map<std::string, vic3::StateRegion>& vic3_state_regions)
{
   std::map<std::string, std::string> significant_provinces;

   for (const vic3::StateRegion& state_region: vic3_state_regions | std::views::values)
   {
      const std::map<vic3::ProvinceId, vic3::ProvinceType>& local_significant_provinces =
          state_region.GetSignificantProvinces();
      significant_provinces.insert(local_significant_provinces.begin(), local_significant_provinces.end());
   }

   return significant_provinces;
}


std::map<std::string, std::string> MapVic3ProvincesToStateNames(
    const std::map<std::string, vic3::StateRegion>& vic3_state_regions)
{
   std::map<std::string, std::string> vic3_provinces_to_state_names;
   for (const auto& [region_name, region]: vic3_state_regions)
   {
      for (const vic3::ProvinceId& province: region.GetProvinces())
      {
         vic3_provinces_to_state_names.emplace(province, region_name);
      }
   }

   return vic3_provinces_to_state_names;
}


std::vector<std::set<int>> GetConnectedProvinceSets(std::set<int> province_numbers,
    const maps::MapData& map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions)
{
   std::vector<std::set<int>> connected_province_sets;
   while (!province_numbers.empty())
   {
      std::set<int> connected_province_set;

      std::queue<int> open_provinces;
      open_provinces.push(*province_numbers.begin());
      std::set<int> closed_provinces{*province_numbers.begin()};
      while (!open_provinces.empty() && !province_numbers.empty())
      {
         auto current_province = open_provinces.front();
         open_provinces.pop();
         if (province_numbers.contains(current_province))
         {
            connected_province_set.insert(current_province);
            province_numbers.erase(current_province);
         }

         for (const auto& neighbor_string: map_data.GetNeighbors(std::to_string(current_province)))
         {
            int neighbor = 0;
            try
            {
               neighbor = std::stoi(neighbor_string);
            }
            catch (...)
            {
               continue;
            }
            if (!closed_provinces.contains(neighbor))
            {
               if (hoi4_province_definitions.IsLandProvince(std::to_string(neighbor)) &&
                   province_numbers.contains(neighbor))
               {
                  open_provinces.push(neighbor);
                  closed_provinces.insert(neighbor);
               }
            }
         }
      }

      connected_province_sets.push_back(connected_province_set);
   }

   return connected_province_sets;
}


std::pair<std::vector<std::set<int>>, std::vector<std::set<int>>> SortProvinceSetsByWastelandStatus(
    const std::vector<std::set<int>>& connected_province_sets,
    const std::set<int>& wasteland_provinces)
{
   std::vector<std::set<int>> non_wasteland_province_sets;
   std::vector<std::set<int>> wasteland_province_sets;
   for (const auto& province_set: connected_province_sets)
   {
      std::set<int> non_wasteland_province_set;
      std::set<int> wasteland_province_set;
      for (const auto province: province_set)
      {
         if (wasteland_provinces.contains(province))
         {
            wasteland_province_set.insert(province);
         }
         else
         {
            non_wasteland_province_set.insert(province);
         }
      }

      if (!non_wasteland_province_set.empty())
      {
         non_wasteland_province_sets.push_back(non_wasteland_province_set);
      }
      if (!wasteland_province_set.empty())
      {
         wasteland_province_sets.push_back(wasteland_province_set);
      }
   }

   return {non_wasteland_province_sets, wasteland_province_sets};
}


std::vector<std::set<int>> ConsolidateProvinceSets(std::vector<std::set<int>> connected_province_sets,
    const std::map<int, int>& province_to_strategic_region_map)
{
   std::vector<std::set<int>> new_connected_province_sets;
   while (!connected_province_sets.empty())
   {
      auto base_set = connected_province_sets.front();
      connected_province_sets.erase(connected_province_sets.begin());

      std::optional<int> strategic_region;
      if (const auto& mapping = province_to_strategic_region_map.find(*base_set.begin());
          mapping != province_to_strategic_region_map.end())
      {
         strategic_region = mapping->second;
      }

      for (auto current_set = connected_province_sets.begin(); current_set != connected_province_sets.end();)
      {
         if (const auto& mapping = province_to_strategic_region_map.find(*current_set->begin());
             mapping != province_to_strategic_region_map.end() && strategic_region &&
             *strategic_region == mapping->second)
         {
            base_set.insert(current_set->begin(), current_set->end());
            current_set = connected_province_sets.erase(current_set);
            continue;
         }
         ++current_set;
      }

      new_connected_province_sets.push_back(base_set);
   }

   return new_connected_province_sets;
}


void RecordStateNamesMapping(const std::set<int>& province_set,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const std::map<std::string, std::string>& vic3_provinces_to_state_names,
    int hoi4_state_number,
    std::map<std::string, std::string>& hoi4_state_names_to_vic3_state_names)
{
   const auto& first_province = *province_set.begin();
   const auto& mapping = hoi4_to_vic3_province_mappings.find(first_province);
   if (mapping == hoi4_to_vic3_province_mappings.end())
   {
      return;
   }

   if (mapping->second.empty())
   {
      return;
   }

   const auto& state_name_mapping = vic3_provinces_to_state_names.find(mapping->second[0]);
   if (state_name_mapping == vic3_provinces_to_state_names.end())
   {
      return;
   }

   hoi4_state_names_to_vic3_state_names.emplace(fmt::format("STATE_{}", hoi4_state_number), state_name_mapping->second);
}


bool IsStateCoastal(const std::set<int>& state_provinces, const hoi4::CoastalProvinces& coastal_provinces)
{
   return std::ranges::any_of(state_provinces, [coastal_provinces](int province) {
      return coastal_provinces.IsProvinceCoastal(province);
   });
}


struct FactoriesStruct
{
   float military;
   float civilian;
   float docks;
};
std::tuple<int, int, int> ConvertIndustry(const float& total_factories,
    const std::set<int>& province_set,
    int num_hoi4_provinces,
    const std::string& state_owner,
    const hoi4::CoastalProvinces& coastal_provinces,
    std::unordered_map<std::string, FactoriesStruct>& accumulator)
{
   const float factories =
       total_factories * static_cast<float>(province_set.size()) / static_cast<float>(num_hoi4_provinces);

   int civilian_factories = 0;
   int military_factories = 0;
   int dockyards = 0;

   if (!accumulator.contains(state_owner))
   {
      accumulator[state_owner] = {.military = 0, .civilian = 0, .docks = 0};
   }
   auto& country_factories = accumulator[state_owner];
   if (IsStateCoastal(province_set, coastal_provinces))
   {
      //		20% chance of dockyard
      //		57% chance of civilian factory
      //		23% chance of military factory
      country_factories.military += 0.23F * factories;
      country_factories.civilian += 0.57F * factories;
      country_factories.docks += 0.20F * factories;
   }
   else
   {
      //		 0% chance of dockyard
      //		71% chance of civilian factory
      //		29% chance of military factory
      country_factories.military += 0.29F * factories;
      country_factories.civilian += 0.71F * factories;
   }

   const float applied_factories = std::max(0.0F, country_factories.military) +
                                   std::max(0.0F, country_factories.civilian) +
                                   (IsStateCoastal(province_set, {}) ? std::max(0.0F, country_factories.docks) : 0.0F);
   const int factories_floor = static_cast<int>(std::round(std::max(factories, applied_factories)));

   for (int i = 0; i < std::min(factories_floor, kMaxFactorySlots); i++)
   {
      if (IsStateCoastal(province_set, coastal_provinces) && (country_factories.docks > 0.0F))
      {
         dockyards++;
         country_factories.docks -= 1.0F;
      }
      else if (country_factories.military >= 0.0F)
      {
         military_factories++;
         country_factories.military -= 1.0F;
      }
      else
      {
         civilian_factories++;
         country_factories.civilian -= 1.0F;
      }
   }

   return {civilian_factories, military_factories, dockyards};
}


float CalculateNavalBaseRatio(const std::set<int>& hoi4_provinces,
    const hoi4::WorldFramework& world_framework,
    int total_coastal_provinces)
{
   const int64_t coastal_province_count = std::ranges::count_if(hoi4_provinces, [&world_framework](int province_id) {
      return world_framework.coastal_provinces.Contains(province_id);
   });
   return static_cast<float>(coastal_province_count) / static_cast<float>(total_coastal_provinces);
}


float FindNavalBaseStaffing(const vic3::World& source_world, int source_state_id)
{
   std::vector<vic3::Building> buildings = source_world.GetBuildings().GetBuildingsInState(source_state_id);
   const auto maybe_building = std::ranges::find_if(buildings, [](const vic3::Building& b) {
      return b.GetType() == vic3::kBuildingTypeNavalBase || b.GetType() == vic3::kBuildingTypeNavalAdministration;
   });
   if (maybe_building != buildings.end())
   {
      return std::min(maybe_building->GetStaffingLevel(), 50.0F);
   }

   return 0.0F;
}


std::optional<int> DetermineNavalBaseLocation(const std::set<int>& hoi4_provinces,
    const hoi4::WorldFramework& world_framework,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const std::map<std::string, std::string>& significant_provinces)
{
   std::optional<int> target;
   int best = -1;
   for (const auto& hoi4_province: hoi4_provinces)
   {
      if (!world_framework.coastal_provinces.IsProvinceCoastal(hoi4_province))
      {
         continue;
      }
      int points = 0;
      for (const auto& vic3_prov: hoi4_to_vic3_province_mappings.at(hoi4_province))
      {
         if (significant_provinces.contains(vic3_prov))
         {
            points = GetNavalBasePoints().at(significant_provinces.at(vic3_prov));
         }
         if (points > best)
         {
            best = points;
            target = hoi4_province;
         }
      }
   }

   return target;
}


/// <summary>
/// Determine naval bases in the hoi4 state.
/// We pick 1 hoi4 province and stick all the naval bases there.
/// </summary>
std::tuple<std::optional<int>, std::optional<int>> DetermineNavalBase(const vic3::World& source_world,
    int source_state_id,
    const hoi4::WorldFramework& world_framework,
    int total_coastal_provinces,
    const std::set<int>& hoi4_provinces,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const std::map<std::string, std::string>& significant_provinces)
{
   const float naval_base_ratio = CalculateNavalBaseRatio(hoi4_provinces, world_framework, total_coastal_provinces);
   const float naval_base_staffing = FindNavalBaseStaffing(source_world, source_state_id);
   if (naval_base_staffing == 0.0F)
   {
      return {std::nullopt, std::nullopt};
   }

   auto level = std::max(1, static_cast<int>(naval_base_staffing * naval_base_ratio / 5.0F));
   std::optional<int> target = DetermineNavalBaseLocation(hoi4_provinces,
       world_framework,
       hoi4_to_vic3_province_mappings,
       significant_provinces);

   return {target, level};
}


using TotalFactoriesType = NamedType<int, struct TotalFactoriesParameter>;
using TotalInfrastructureType = NamedType<int, struct TotalInfrastructureParameter>;
int DetermineAirbaseLevel(TotalFactoriesType total_factories, TotalInfrastructureType total_infrastructure)
{
   constexpr int kNumFactoriesPerAirbase = 4;
   constexpr int kAirbasesForInfrastructureLevel = 3;

   int airbase_level = total_factories.Get() / kNumFactoriesPerAirbase;
   if (total_infrastructure.Get() >= kAirbasesForInfrastructureLevel)
   {
      ++airbase_level;
   }

   return airbase_level;
}


hoi4::Resources AssignResources(const std::set<int>& provinces, const hoi4::ResourcesMap& resources_map)
{
   hoi4::Resources resources;

   for (const int province: provinces)
   {
      const auto resources_itr = resources_map.find(province);
      if (resources_itr == resources_map.end())
      {
         continue;
      }

      for (const auto& resource: resources_itr->second)
      {
         auto [iterator, success] = resources.insert(resource);
         if (!success)
         {
            iterator->second += resource.second;
         }
      }
   }

   return resources;
}


hoi4::Resources CalculateResources(const mappers::ResourceMapper& resource_mapper,
    const hoi4::Resources& totals,
    const std::vector<vic3::Building>& buildings,
    float fraction)
{
   hoi4::Resources resources;
   for (const auto& name: GetResourceNames())
   {
      if (!totals.contains(name))
      {
         continue;
      }
      auto score = resource_mapper.CalculateScore(name, buildings);
      score *= resource_mapper.WorldTotal(name);
      if (score < 0.01)
      {
         continue;
      }
      score *= fraction;
      resources[name] = round(score / totals.at(name));
   }
   return resources;
}


std::optional<int> GetBestHoi4Province(const mappers::Hoi4ToVic3ProvinceMapping::const_iterator province_mapping,
    const mappers::Vic3ToHoi4ProvinceMapping& vic3_to_hoi4_province_mappings,
    const std::set<int>& hoi4_provinces)
{
   const auto reverse_province_mapping = vic3_to_hoi4_province_mappings.find(province_mapping->second.front());
   if (reverse_province_mapping == vic3_to_hoi4_province_mappings.end())
   {
      // again, shouldn't be possible but just in case
      return std::nullopt;
   }

   for (const auto& province: reverse_province_mapping->second)
   {
      if (hoi4_provinces.contains(province))
      {
         return province;
      }
   }

   return std::nullopt;
}


std::optional<int> GetVictoryPointValue(const std::string& special_province_type)
{
   static const std::map<std::string, int> kVpValues{
       {"city", 5},
       {"port", 4},
       {"farm", 3},
       {"mine", 2},
       {"wood", 1},
   };
   if (const auto& mapping = kVpValues.find(special_province_type); mapping != kVpValues.end())
   {
      return mapping->second;
   }

   return std::nullopt;
}


std::map<int, int> SetPossibleVictoryPoints(const std::set<int>& hoi4_provinces,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const mappers::Vic3ToHoi4ProvinceMapping& vic3_to_hoi4_province_mappings,
    const std::map<std::string, std::string>& significant_provinces)
{
   std::map<int, int> possible_victory_points;

   std::set<std::string> applied_types;
   for (const auto hoi4_province: hoi4_provinces)
   {
      const auto province_mapping = hoi4_to_vic3_province_mappings.find(hoi4_province);
      if (province_mapping == hoi4_to_vic3_province_mappings.end() || province_mapping->second.empty())
      {
         // shouldn't be possible, since all hoi4 provinces come from the mappings, but just in case
         continue;
      }

      std::optional<int> best_hoi4_province =
          GetBestHoi4Province(province_mapping, vic3_to_hoi4_province_mappings, hoi4_provinces);
      if (!best_hoi4_province)
      {
         // yet another case that shouldn't be possible
         continue;
      }

      for (const auto& vic3_province: province_mapping->second)
      {
         const auto& significant_province = significant_provinces.find(vic3_province);
         if (significant_province == significant_provinces.end())
         {
            continue;
         }
         const std::string& special_province_type = significant_province->second;

         if (applied_types.contains(special_province_type))
         {
            continue;
         }

         const std::optional<int> possible_vp_value = GetVictoryPointValue(special_province_type);
         if (!possible_vp_value)
         {
            continue;
         }
         if (auto [itr, success] = possible_victory_points.emplace(*best_hoi4_province, *possible_vp_value); !success)
         {
            itr->second = std::max(itr->second, *possible_vp_value);
         }
         applied_types.insert(special_province_type);
      }
   }

   return possible_victory_points;
}


std::map<int, int> CreateVictoryPoints(const std::set<int>& hoi4_provinces,
    const mappers::Hoi4ToVic3ProvinceMapping& hoi4_to_vic3_province_mappings,
    const mappers::Vic3ToHoi4ProvinceMapping& vic3_to_hoi4_province_mappings,
    const std::map<std::string, std::string>& significant_provinces,
    int factory_vps,
    bool debug)
{
   std::map<int, int> possible_victory_points = SetPossibleVictoryPoints(hoi4_provinces,
       hoi4_to_vic3_province_mappings,
       vic3_to_hoi4_province_mappings,
       significant_provinces);
   if (debug)
   {
      return possible_victory_points;
   }

   std::vector<std::pair<int, int>> sorted_possible_victory_points;
   sorted_possible_victory_points.reserve(possible_victory_points.size());
   std::ranges::copy(possible_victory_points,
       std::inserter(sorted_possible_victory_points, sorted_possible_victory_points.end()));
   std::ranges::sort(sorted_possible_victory_points, [](const std::pair<int, int>& a, const std::pair<int, int>& b) {
      return a.second > b.second;
   });

   if (!sorted_possible_victory_points.empty())
   {
      return {{sorted_possible_victory_points[0].first, std::max(factory_vps, 1)}};
   }

   return {};
}


std::optional<std::string> DetermineContinent(const std::set<int>& province_set,
    const maps::ProvinceDefinitions& province_definitions)
{
   std::map<std::string, int> continent_counts;
   for (int province: province_set)
   {
      const std::optional<std::string> possible_continent = province_definitions.GetContinent(std::to_string(province));
      if (possible_continent.has_value())
      {
         continent_counts[*possible_continent]++;
      }
   }
   if (continent_counts.empty())
   {
      Log(LogLevel::Warning) << fmt::format("Province set {} had no continents.", fmt::join(province_set, ", "));
      return std::nullopt;
   }

   const auto element =
       std::ranges::max_element(continent_counts, [](std::pair<std::string, int> a, std::pair<std::string, int> b) {
          return a.second < b.second;
       });
   return element->first;
}


void LogIndustryStats(const std::vector<hoi4::State>& hoi4_states,
    const std::map<int, hoi4::DefaultState>& default_states,
    const hoi4::StateCategories& state_categories)
{
   int civilian_factories = 0;
   int military_factories = 0;
   int dockyards = 0;
   std::map<std::string, double> resources;
   std::map<std::string, int> state_category_counts;
   std::map<int, int> state_slot_differences;
   std::map<int, int> state_factory_numbers;
   std::unordered_map<std::string, FactoriesStruct> accumulator;
   for (const hoi4::State& hoi4_state: hoi4_states)
   {
      if (hoi4_state.GetOwner())
      {
         const std::string& tag = hoi4_state.GetOwner().value_or("");
         if (!accumulator.contains(tag))
         {
            accumulator[tag] = {.military = 0, .civilian = 0, .docks = 0};
         }
         accumulator[tag].military += static_cast<float>(hoi4_state.GetMilitaryFactories());
         accumulator[tag].civilian += static_cast<float>(hoi4_state.GetCivilianFactories());
         accumulator[tag].docks += static_cast<float>(hoi4_state.GetDockyards());
      }
      civilian_factories += hoi4_state.GetCivilianFactories();
      military_factories += hoi4_state.GetMilitaryFactories();
      dockyards += hoi4_state.GetDockyards();
      for (const auto& hoi4_state_resource: hoi4_state.GetResources())
      {
         resources[hoi4_state_resource.first] += hoi4_state_resource.second;
      }
      if (auto [category_itr, category_success] = state_category_counts.emplace(hoi4_state.GetCategory(), 1);
          !category_success)
      {
         category_itr->second++;
      }

      const int total_factories =
          hoi4_state.GetCivilianFactories() + hoi4_state.GetMilitaryFactories() + hoi4_state.GetDockyards();
      if (auto [factories_itr, factories_success] = state_factory_numbers.emplace(total_factories, 1);
          !factories_success)
      {
         factories_itr->second++;
      }

      const int excess_slots = state_categories.GetNumSlots(hoi4_state.GetCategory()) - total_factories;
      if (auto [diff_itr, diff_success] = state_slot_differences.emplace(excess_slots, 1); !diff_success)
      {
         diff_itr->second++;
      }
   }

   int default_civilian_factories = 0;
   int default_military_factories = 0;
   int default_dockyards = 0;
   std::map<std::string, double> default_resources;
   for (const hoi4::DefaultState& hoi4_state: default_states | std::views::values)
   {
      default_civilian_factories += hoi4_state.GetCivilianFactories();
      default_military_factories += hoi4_state.GetMilitaryFactories();
      default_dockyards += hoi4_state.GetDockyards();
      for (const auto& default_hoi4_state_resource: hoi4_state.GetResources())
      {
         default_resources[default_hoi4_state_resource.first] += default_hoi4_state_resource.second;
      }
   }

   OutputStats("Total factories",
       civilian_factories + military_factories + dockyards,
       default_civilian_factories + default_military_factories + default_dockyards);
   OutputStats("Civilian factories", civilian_factories, default_civilian_factories);
   OutputStats("Military factories", military_factories, default_military_factories);
   OutputStats("Dockyards", dockyards, default_dockyards);

   for (const auto& [factories, num_states]: state_factory_numbers)
   {
      Log(LogLevel::Info) << fmt::format("\t\t\t{} states had {} factories", num_states, factories);
   }
   Log(LogLevel::Info) << "\t\tState categories:";
   for (const auto& [category_name, num_states]: state_category_counts)
   {
      Log(LogLevel::Info) << fmt::format("\t\t\t{} states are {}", num_states, category_name);
   }
   for (const auto& [difference, num_states]: state_slot_differences)
   {
      Log(LogLevel::Info) << fmt::format("\t\t\t{} states had {} excess slots", num_states, difference);
   }
   for (const auto& resource: resources)
   {
      Log(LogLevel::Info) << fmt::format("\t\t\tConverter Resource {}:{}", resource.first, resource.second);
   }
   for (const auto& default_resource: default_resources)
   {
      Log(LogLevel::Info) << fmt::format("\t\t\tDefault Resource {}:{}",
          default_resource.first,
          default_resource.second);
   }
   Log(LogLevel::Info) << "\t\tTop industrial powers:";
   auto key_view = std::views::keys(accumulator);
   std::vector<std::string> tags(key_view.begin(), key_view.end());
   std::ranges::sort(tags, [&accumulator](const std::string& one, const std::string& two) {
      return accumulator[one].civilian > accumulator[two].civilian;
   });
   Log(LogLevel::Info) << "\t\t\tTag\tCiv\tMil\tDoc";
   for (const auto& tag: tags)
   {
      Log(LogLevel::Info) << fmt::format("\t\t\t{}\t{}\t{}\t{}",
          tag,
          accumulator[tag].civilian,
          accumulator[tag].military,
          accumulator[tag].docks);
   }
}


void LogManpowerStats(const std::vector<hoi4::State>& hoi4_states,
    const std::map<int, hoi4::DefaultState>& default_states)
{
   const auto manpower = static_cast<double>(std::accumulate(hoi4_states.begin(),
       hoi4_states.end(),
       static_cast<int64_t>(0),
       [](int64_t total, const hoi4::State& state) {
          return static_cast<uint64_t>(total + state.GetManpower());
       }));

   const auto default_manpower = static_cast<double>(std::accumulate(default_states.begin(),
       default_states.end(),
       static_cast<int64_t>(0),
       [](int64_t total, const std::pair<int, hoi4::DefaultState>& state) {
          return total + state.second.GetManpower();
       }));

   OutputStats("Manpower", manpower, default_manpower);
}

void LogInfrastructure(mappers::InfrastructureMapper infrastructure_mapper)
{
   OutputStats("Infrastructure",
       infrastructure_mapper.GetConvertedInfrastructure(),
       infrastructure_mapper.GetTargetInfrastructure());
   Log(LogLevel::Info) << fmt::format("\tfudge factor is {}", infrastructure_mapper.GetFudgeFactor());
}

void LogNavalBases(const std::vector<hoi4::State>& hoi4_states)
{
   const auto naval_bases = static_cast<double>(std::accumulate(hoi4_states.begin(),
       hoi4_states.end(),
       static_cast<int64_t>(0),
       [](int64_t total, const hoi4::State& state) {
          return static_cast<uint64_t>(total + state.GetNavalBaseLevel().value_or(0));
       }));
   OutputStats("Naval base", naval_bases, 1347);
}

hoi4::Resources CalculateResourceTotals(const vic3::Buildings& vic3_buildings,
    const mappers::ResourceMapper& resource_mapper,
    bool dynamic_resources)
{
   hoi4::Resources resource_totals;
   if (!dynamic_resources)
   {
      return resource_totals;
   }

   const std::map<int, std::vector<vic3::Building>> all_buildings = vic3_buildings.GetStorage();
   for (const auto& buildings: all_buildings | std::views::values)
   {
      for (const auto& name: GetResourceNames())
      {
         resource_totals[name] += resource_mapper.CalculateScore(name, buildings);
      }
   }
   return resource_totals;
}


std::optional<std::string> DetermineStateOwner(int vic3_state_id,
    const vic3::State& vic3_state,
    const mappers::CountryMapper& country_mapper)
{
   const std::optional<int>& vic3_state_owner = vic3_state.GetOwnerNumber();
   if (!vic3_state_owner.has_value())
   {
      return std::nullopt;
   }

   std::optional<std::string> state_owner = country_mapper.GetHoiTag(*vic3_state_owner);
   if (!state_owner.has_value())
   {
      Log(LogLevel::Warning) << fmt::format("Could not get tag for owner of Vic3 state {}.", vic3_state_id);
   }
   return state_owner;
}


hoi4::Resources DetermineStateResources(const std::set<int>& province_set,
    int total_non_wasteland_provinces,
    const std::vector<vic3::Building>& vic3_state_buildings,
    const hoi4::Resources& resource_totals,
    const mappers::ResourceMapper& resource_mapper,
    const hoi4::ResourcesMap& resources_map,
    bool dynamic_resources)
{
   if (!dynamic_resources)
   {
      return AssignResources(province_set, resources_map);
   }

   auto fraction = static_cast<float>(province_set.size());
   fraction /= static_cast<float>(total_non_wasteland_provinces);
   return CalculateResources(resource_mapper, resource_totals, vic3_state_buildings, fraction);
}


std::set<std::string> DetermineCores(const vic3::State& vic3_state, const std::optional<std::string>& state_owner)
{
   if (vic3_state.IsIncorporated() && state_owner.has_value())
   {
      return {*state_owner};
   }
   return {};
}


hoi4::States CreateStates(const vic3::World& source_world,
    const mappers::WorldMapper& world_mapper,
    const hoi4::WorldFramework& world_framework,
    const std::map<int, std::set<int>>& vic3_state_id_to_hoi4_provinces,
    const std::vector<int>& vic3_state_ids_by_vic3_industry,
    const maps::MapData& map_data,
    const configuration::Configuration& config)
{
   std::vector<hoi4::State> hoi4_states;
   std::map<int, int> province_to_state_id_map;
   std::map<int, int> vic3_state_ids_to_hoi4_state_ids;
   std::map<int, std::string> hoi4_state_ids_to_owner;
   std::unordered_map<std::string, FactoriesStruct> accumulator;

   mappers::Hoi4ToVic3ProvinceMapping hoi4_to_vic3_province_mappings =
       world_mapper.province_mapper.GetHoi4ToVic3ProvinceMappings();
   mappers::Vic3ToHoi4ProvinceMapping vic3_to_hoi4_province_mappings =
       world_mapper.province_mapper.GetVic3ToHoi4ProvinceMappings();
   const std::set<int> wasteland_provinces = GetWastelandProvinces(world_framework.default_states);
   std::map<std::string, std::string> significant_provinces =
       GetAllSignificantProvinces(source_world.GetStateRegions());
   std::map<std::string, std::string> vic3_provinces_to_state_names =
       MapVic3ProvincesToStateNames(source_world.GetStateRegions());
   std::map<std::string, std::string> hoi4_state_names_to_vic3_state_names;
   mappers::InfrastructureMapper infrastructure_mapper(source_world.GetStates());
   const hoi4::Resources resource_totals =
       CalculateResourceTotals(source_world.GetBuildings(), world_mapper.resource_mapper, config.dynamic_resources);

   for (const auto& vic3_state_id: vic3_state_ids_by_vic3_industry)
   {
      const auto& hoi4_provinces = vic3_state_id_to_hoi4_provinces.at(vic3_state_id);
      const auto vic3_state_itr = source_world.GetStates().find(vic3_state_id);
      if (vic3_state_itr == source_world.GetStates().end())
      {
         // I can't think how this would happen, so we'd better force people to the forums if it does.
         throw std::runtime_error("Something has gone very wrong.");
      }
      const std::optional<std::string> state_owner =
          DetermineStateOwner(vic3_state_id, vic3_state_itr->second, world_mapper.country_mapper);

      const auto initial_connected_province_sets =
          GetConnectedProvinceSets(hoi4_provinces, map_data, world_framework.province_definitions);
      const auto [non_wasteland_province_sets, wasteland_province_sets] =
          SortProvinceSetsByWastelandStatus(initial_connected_province_sets, wasteland_provinces);
      const auto final_connected_province_sets = ConsolidateProvinceSets(non_wasteland_province_sets,
          world_framework.strategic_regions.GetProvinceToStrategicRegionMap());
      const auto final_wasteland_connected_province_sets = ConsolidateProvinceSets(wasteland_province_sets,
          world_framework.strategic_regions.GetProvinceToStrategicRegionMap());
      if (final_connected_province_sets.size() > 1U)
      {
         Log(LogLevel::Info) << fmt::format("\tState {} was split into {} due to disconnected provinces.",
             hoi4_states.size() + 1U,
             final_connected_province_sets.size());
      }

      int total_wasteland_provinces = std::accumulate(final_wasteland_connected_province_sets.begin(),
          final_wasteland_connected_province_sets.end(),
          0,
          [](const int total, const std::set<int>& province_set) {
             return total + static_cast<int>(province_set.size());
          });
      int total_non_wasteland_provinces = static_cast<int>(hoi4_provinces.size()) - total_wasteland_provinces;
      const int64_t total_manpower = vic3_state_itr->second.GetPopulation();
      const float total_factories =
          source_world.GetBuildings().GetTotalGoodSalesValueInState(vic3_state_id) / 175'000.0F;
      const int total_coastal_provinces =
          static_cast<int>(std::ranges::count_if(hoi4_provinces, [&world_framework](int province_id) {
             return world_framework.coastal_provinces.Contains(province_id);
          }));
      for (const auto& province_set: final_connected_province_sets)
      {
         RecordStateNamesMapping(province_set,
             hoi4_to_vic3_province_mappings,
             vic3_provinces_to_state_names,
             static_cast<int>(hoi4_states.size() + 1U),
             hoi4_state_names_to_vic3_state_names);

         int civilian_factories = 0;
         int military_factories = 0;
         int dockyards = 0;
         if (state_owner)
         {
            const auto all_factories = ConvertIndustry(total_factories,
                province_set,
                total_non_wasteland_provinces,
                *state_owner,
                world_framework.coastal_provinces,
                accumulator);
            civilian_factories = std::get<0>(all_factories);
            military_factories = std::get<1>(all_factories);
            dockyards = std::get<2>(all_factories);
         }

         const auto [naval_base_location, naval_base_level] = DetermineNavalBase(source_world,
             vic3_state_id,
             world_framework,
             total_coastal_provinces,
             province_set,
             hoi4_to_vic3_province_mappings,
             significant_provinces);

         int infrastructure = infrastructure_mapper.Map(vic3_state_itr->second.GetInfrastructure());

         const int air_base_level =
             DetermineAirbaseLevel(TotalFactoriesType{civilian_factories + military_factories + dockyards},
                 TotalInfrastructureType{infrastructure});


         const hoi4::Resources resources = DetermineStateResources(province_set,
             total_non_wasteland_provinces,
             source_world.GetBuildings().GetBuildingsInState(vic3_state_id),
             resource_totals,
             world_mapper.resource_mapper,
             world_framework.resources_map,
             config.dynamic_resources);

         const std::string category = world_framework.state_categories.GetBestCategory(
             std::min(civilian_factories + military_factories + dockyards + 2, static_cast<int>(kMaxFactorySlots)));


         const int manpower = static_cast<int>(
             total_manpower * static_cast<int>(province_set.size()) / static_cast<int>(hoi4_provinces.size()));

         const std::map<int, int> victory_points = CreateVictoryPoints(province_set,
             hoi4_to_vic3_province_mappings,
             vic3_to_hoi4_province_mappings,
             significant_provinces,
             static_cast<int>(
                 std::round((static_cast<float>(civilian_factories + military_factories + dockyards)) / 2.0F)),
             config.debug);

         const std::set<std::string> cores = DetermineCores(vic3_state_itr->second, state_owner);

         for (const int province: province_set)
         {
            province_to_state_id_map.emplace(province, static_cast<int>(hoi4_states.size() + 1U));
         }
         int state_id = static_cast<int>(hoi4_states.size() + 1U);
         vic3_state_ids_to_hoi4_state_ids.emplace(vic3_state_id, state_id);
         if (state_owner.has_value())
         {
            hoi4_state_ids_to_owner[state_id] = state_owner.value();
         }

         const std::optional<std::string> continent =
             DetermineContinent(province_set, world_framework.province_definitions);
         hoi4_states.emplace_back(state_id,
             hoi4::StateOptions{
                 .owner = state_owner,
                 .provinces = province_set,
                 .manpower = manpower,
                 .resources = resources,
                 .category = category,
                 .continent = continent,
                 .victory_points = victory_points,
                 .civilian_factories = civilian_factories,
                 .military_factories = military_factories,
                 .dockyards = dockyards,
                 .naval_base_location = naval_base_location,
                 .naval_base_level = naval_base_level,
                 .air_base_level = air_base_level,
                 .cores = cores,
                 .homelands = vic3_state_itr->second.GetHomelands(),
                 .vic3_infrastructure = vic3_state_itr->second.GetInfrastructure(),
                 .infrastructure = infrastructure,
             });
      }
      for (const auto& province_set: final_wasteland_connected_province_sets)
      {
         RecordStateNamesMapping(province_set,
             hoi4_to_vic3_province_mappings,
             vic3_provinces_to_state_names,
             static_cast<int>(hoi4_states.size() + 1U),
             hoi4_state_names_to_vic3_state_names);

         const int manpower = static_cast<int>(
             total_manpower * static_cast<int>(province_set.size()) / static_cast<int>(hoi4_provinces.size()));

         for (const int province: province_set)
         {
            province_to_state_id_map.emplace(province, static_cast<int>(hoi4_states.size() + 1U));
         }
         vic3_state_ids_to_hoi4_state_ids.emplace(vic3_state_id, static_cast<int>(hoi4_states.size() + 1U));
         hoi4_states.emplace_back(static_cast<int>(hoi4_states.size() + 1U),
             hoi4::StateOptions{
                 .owner = state_owner,
                 .provinces = province_set,
                 .manpower = manpower,
                 .category = "wasteland",
             });
      }
   }

   LogIndustryStats(hoi4_states, world_framework.default_states, world_framework.state_categories);
   LogManpowerStats(hoi4_states, world_framework.default_states);
   LogInfrastructure(infrastructure_mapper);
   LogNavalBases(hoi4_states);

   return hoi4::States{.states = hoi4_states,
       .province_to_state_id_map = province_to_state_id_map,
       .vic3_state_ids_to_hoi4_state_ids = vic3_state_ids_to_hoi4_state_ids,
       .hoi4_state_names_to_vic3_state_names = hoi4_state_names_to_vic3_state_names,
       .hoi4_state_ids_to_owner = hoi4_state_ids_to_owner};
}

}  // namespace

namespace hoi4
{

std::map<std::string, int> MapVic3ProvincesToStates(const std::map<int, vic3::State>& states,
    const vic3::ProvinceDefinitions& vic3_province_definitions)
{
   std::map<std::string, int> vic3_province_to_state_id_map;
   std::ranges::for_each(states,
       [&vic3_province_to_state_id_map, vic3_province_definitions](const std::pair<int, vic3::State>& state) {
          for (const auto& province: state.second.GetProvinces())
          {
             const auto possible_province_color = vic3_province_definitions.GetProvinceDefinition(province);
             if (possible_province_color.has_value())
             {
                vic3_province_to_state_id_map.emplace(possible_province_color.value(), state.first);
             }
             else
             {
                Log(LogLevel::Warning) << fmt::format("No definition for province {}.", province);
             }
          }
       });

   return vic3_province_to_state_id_map;
}

hoi4::States ConvertStates(const vic3::World& source_world,
    const mappers::WorldMapper& world_mapper,
    const hoi4::WorldFramework& world_framework,
    const std::map<std::string, vic3::ProvinceType>& significant_vic3_provinces,
    const maps::MapData& map_data,
    const configuration::Configuration& config)
{
   const std::map<std::string, int> vic3_province_to_state_id_map =
       MapVic3ProvincesToStates(source_world.GetStates(), source_world.GetProvinceDefinitions());
   std::map<int, std::set<int>> vic3_state_id_to_hoi4_provinces = PlaceHoi4ProvincesInStates(significant_vic3_provinces,
       vic3_province_to_state_id_map,
       world_mapper.province_mapper.GetHoi4ToVic3ProvinceMappings(),
       world_framework.province_definitions);
   PlaceUnplacedLandProvinces(vic3_state_id_to_hoi4_provinces,
       world_mapper.province_mapper.GetHoi4ToVic3ProvinceMappings(),
       world_framework.province_definitions,
       map_data);
   const std::vector<int> vic3_state_ids_by_vic3_industry =
       SortVic3StatesByIndustryDescending(source_world.GetBuildings(), vic3_state_id_to_hoi4_provinces);
   return CreateStates(source_world,
       world_mapper,
       world_framework,
       vic3_state_id_to_hoi4_provinces,
       vic3_state_ids_by_vic3_industry,
       map_data,
       config);
}
}  // namespace hoi4
