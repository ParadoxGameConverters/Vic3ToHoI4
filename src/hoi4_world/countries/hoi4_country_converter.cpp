#include "src/hoi4_world/countries/hoi4_country_converter.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>
#include <external/fmt/include/fmt/ranges.h>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <ranges>
#include <vector>

#include "src/hoi4_world/characters/hoi4_character_converter.h"
#include "src/hoi4_world/characters/hoi4_characters_converter.h"
#include "src/hoi4_world/military/ship_converter.hpp"
#include "src/hoi4_world/military/task_force_template.h"
#include "src/hoi4_world/states/hoi4_state.h"
#include "src/hoi4_world/technology/technologies_converter.h"
#include "src/mappers/character/leader_type_mapper.h"
#include "src/support/converter_utils.h"
#include "src/vic3_world/countries/vic3_country.h"
#include "src/vic3_world/ideologies/ideologies.h"
#include "src/vic3_world/world/vic3_world.h"



namespace
{

constexpr float kTolerance = 0.01F;

bool StateAsCapitalCompareFunction(const hoi4::State& a, const hoi4::State& b)
{
   // More victory points has priority.
   const auto& a_victory_points = a.GetVictoryPoints();
   const auto& b_victory_points = b.GetVictoryPoints();
   const int a_victory_points_total = std::accumulate(a_victory_points.begin(),
       a_victory_points.end(),
       0,
       [](int total, const std::pair<int, int>& victory_point) {
          return victory_point.second + total;
       });
   const int b_victory_points_total = std::accumulate(b_victory_points.begin(),
       b_victory_points.end(),
       0,
       [](int total, const std::pair<int, int>& victory_point) {
          return victory_point.second + total;
       });
   if (a_victory_points_total > b_victory_points_total)
   {
      return true;
   }
   if (a_victory_points_total < b_victory_points_total)
   {
      return false;
   }

   // Next, higher industry matters.
   const int a_factories = a.GetCivilianFactories() + a.GetMilitaryFactories() + a.GetDockyards();
   const int b_factories = b.GetCivilianFactories() + b.GetMilitaryFactories() + b.GetDockyards();
   if (a_factories > b_factories)
   {
      return true;
   }
   if (a_factories < b_factories)
   {
      return false;
   }

   // Still here? Try population.
   if (a.GetManpower() > b.GetManpower())
   {
      return true;
   }
   if (a.GetManpower() < b.GetManpower())
   {
      return false;
   }

   // There's nothing else left. Lowest id wins.
   return a.GetId() < b.GetId();
}


std::optional<int> DetermineBackupCapital(const std::string_view& tag, const std::vector<hoi4::State>& states)
{
   std::vector<std::reference_wrapper<const hoi4::State>> owned_states;
   for (const hoi4::State& state: states)
   {
      if (state.GetOwner() != tag)
      {
         continue;
      }

      owned_states.emplace_back(state);
   }

   if (owned_states.empty())
   {
      return std::nullopt;
   }
   std::ranges::sort(owned_states, StateAsCapitalCompareFunction);

   return owned_states.begin()->get().GetId();
}


std::set<int> ConvertOwnedStates(const vic3::Country& source_country,
    const std::map<int, hoi4::StateId>& vic3_state_ids_to_hoi4_state_ids)
{
   std::set<int> owned_states;
   for (const int vic3_state: source_country.GetOwnedStates())
   {
      if (auto itr = vic3_state_ids_to_hoi4_state_ids.find(vic3_state); itr != vic3_state_ids_to_hoi4_state_ids.end())
      {
         owned_states.insert(itr->second);
      }
      else
      {
         Log(LogLevel::Warning) << fmt::format("Vic3 state {} had no corresponding hoi4 state", vic3_state);
      }
   }

   return owned_states;
}


std::optional<int> ConvertCapital(const vic3::Country& source_country,
    std::string_view tag,
    const std::map<int, int>& vic3_state_ids_to_hoi4_state_ids,
    const std::vector<hoi4::State>& states)
{
   if (const std::optional<int> vic3_capital_state = source_country.GetCapitalState(); vic3_capital_state)
   {
      if (const auto state_id_mapping = vic3_state_ids_to_hoi4_state_ids.find(*vic3_capital_state);
          state_id_mapping != vic3_state_ids_to_hoi4_state_ids.end())
      {
         return state_id_mapping->second;
      }
   }

   return DetermineBackupCapital(tag, states);
}

date ConvertElection(const std::optional<date>& vic_election)
{
   const auto start_date = date("1936.1.1");
   constexpr int kElectionPeriod = 4;  // All Vic elections have 4-year cycles
   const auto pivot_date = date(start_date.getYear() - kElectionPeriod, start_date.getMonth(), start_date.getDay());

   if (!vic_election)  // Country has no elections in Vic
   {
      return date(pivot_date.getYear(), start_date.getMonth(), start_date.getDay());
   }

   date last_election = vic_election.value();
   int election_year = pivot_date.getYear();
   if (const auto year_offset = FloorMod(pivot_date.getYear() - last_election.getYear(), kElectionPeriod);
       year_offset == 0)
   {
      // Only matters when last_election is on January 1st.
      // Or if we ever allow non January 1st start dates.
      if (pivot_date >= date(pivot_date.getYear(), last_election.getMonth(), last_election.getDay()))
      {
         election_year = pivot_date.getYear() + kElectionPeriod;
      }
   }
   else
   {
      election_year = pivot_date.getYear() + kElectionPeriod - year_offset;
   }

   last_election = date(election_year, last_election.getMonth(), last_election.getDay());
   return last_election;
}


bool ShouldHaveMonarchIdea(bool has_elections, const std::set<std::string>& active_laws)
{
   return has_elections && active_laws.contains("law_monarchy");
}


std::vector<hoi4::EquipmentVariant> DetermineActiveVariants(const std::vector<hoi4::EquipmentVariant>& all_variants,
    const hoi4::Technologies& technologies)
{
   std::vector<hoi4::EquipmentVariant> active_variants;

   for (const hoi4::EquipmentVariant& variant: all_variants)
   {
      if (!std::ranges::all_of(variant.GetRequiredTechs(), [technologies](const std::string& required_technology) {
             return technologies.HasTechnology(required_technology);
          }))
      {
         continue;
      }
      if (std::ranges::any_of(variant.GetBlockingTechs(), [technologies](const std::string& blocking_technology) {
             return technologies.HasTechnology(blocking_technology);
          }))
      {
         continue;
      }

      active_variants.push_back(variant);
   }

   return active_variants;
}


std::optional<hoi4::Unit> FillTemplate(const hoi4::DivisionTemplate& division,
    std::vector<hoi4::Battalion>& battalions,
    int default_location)
{
   hoi4::UnitCount required = division.GetBattalions();
   for (const auto& [ut, str]: division.GetSupport())
   {
      required[ut] += str;
   }
   int total = 0;
   for (const auto& [ut, str]: required)
   {
      total += str;
      float found = 0.0F;
      for (const auto& battalion: battalions)
      {
         if (battalion.GetType() != ut)
         {
            continue;
         }
         found += battalion.GetStrength();
      }
      if (found < static_cast<float>(str))
      {
         return {};
      }
   }
   if (total == 0)
   {
      // Avoid an infinite loop of making divisions that don't require any strength.
      return {};
   }
   int equipment = 100;
   int location = default_location;
   for (const auto& [ut, str]: required)
   {
      auto needed = static_cast<float>(str);
      for (auto& battalion: battalions)
      {
         if (battalion.GetType() != ut)
         {
            continue;
         }
         auto current = battalion.GetStrength();
         current = std::min(current, needed);
         battalion.AddStrength(-current);
         needed -= current;
         // Create division with equipment of worst battalion in it.
         // Approximate but reasonable.
         equipment = std::min({equipment, 100, battalion.GetEquipmentScale()});
         const auto& battalion_location = battalion.GetLocation();
         if (battalion_location.has_value())
         {
            location = *battalion_location;
         }
         if (needed < kTolerance)
         {
            break;
         }
      }
   }

   std::erase_if(battalions, [](const hoi4::Battalion& cand) {
      return cand.GetStrength() < kTolerance;
   });

   return hoi4::Unit{.unit_template = division.GetName(), .equipment = equipment, .location = location};
}

void ExtractActiveItems(const std::vector<hoi4::EquipmentVariant>& variants, std::set<std::string>& active)
{
   for (const auto& variant: variants)
   {
      const auto& eq_name = variant.GetName();
      if (!eq_name.empty())
      {
         active.insert(eq_name);
      }
      const auto& eq_type = variant.GetType();
      if (!eq_type.empty())
      {
         active.insert(eq_type);
      }
   }
}


std::map<int, int> MakeNavalBaseMap(const std::vector<hoi4::State>& states)
{
   std::map<int, int> naval_base_locations;
   for (const auto& state: states)
   {
      auto location = state.GetNavalBaseLocation();
      if (!location)
      {
         continue;
      }
      naval_base_locations[state.GetId()] = location.value();
   }
   return naval_base_locations;
}


std::vector<hoi4::TaskForce> ConvertNavies(const std::string& tag,
    const std::map<int64_t, vic3::MilitaryFormation>& naval_formations,
    const vic3::Buildings& buildings,
    const std::vector<hoi4::TaskForceTemplate>& task_force_templates,
    const std::vector<hoi4::EquipmentVariant>& active_ship_variants,
    const std::vector<hoi4::EquipmentVariant>& active_legacy_ship_variants,
    const hoi4::ShipConverter& ship_converter,
    const hoi4::States& states,
    const std::optional<int> capital_state)
{
   std::vector<hoi4::TaskForce> forces;
   std::map<std::string, float> pm_amounts;
   std::map<std::string, int> ship_names;
   std::set<std::string> active_variants;
   ExtractActiveItems(active_ship_variants, active_variants);
   ExtractActiveItems(active_legacy_ship_variants, active_variants);
   const auto naval_base_locations = MakeNavalBaseMap(states.states);

   int num_fleets = 1;
   for (const auto& [vic3_id, hoi4_id]: states.vic3_state_ids_to_hoi4_state_ids)
   {
      const auto itr = states.hoi4_state_ids_to_owner.find(hoi4_id);
      if (itr == states.hoi4_state_ids_to_owner.end())
      {
         continue;
      }
      if (itr->second != tag)
      {
         continue;
      }
      const auto naval_base = buildings.GetBuildingInState(vic3_id, vic3::kBuildingTypeNavalBase);
      if (!naval_base.has_value())
      {
         continue;
      }
      for (const auto& production_method: naval_base->GetProductionMethods())
      {
         pm_amounts[production_method] += naval_base->GetStaffingLevel();
      }

      if (!naval_base_locations.contains(hoi4_id))
      {
         continue;
      }

      hoi4::TaskForce task_force{.name = fmt::format("{}. Fleet", num_fleets),
          .ships = {},
          .location = naval_base_locations.at(hoi4_id)};
      for (const auto& tmpl: task_force_templates)
      {
         if (!tmpl.AllVariantsActive(active_variants))
         {
            continue;
         }
         tmpl.AddShipsIfPossible(task_force.ships, ship_names, pm_amounts);
      }
      if (!task_force.ships.empty())
      {
         forces.push_back(task_force);
         ++num_fleets;
      }
   }

   std::optional<int> default_naval_base;
   if (capital_state)
   {
      const auto state_id_to_naval_base = naval_base_locations.find(*capital_state);
      if (state_id_to_naval_base != naval_base_locations.end())
      {
         default_naval_base = state_id_to_naval_base->second;
      }
   }
   if (!default_naval_base)
   {
      for (const auto& hoi4_id: states.vic3_state_ids_to_hoi4_state_ids | std::views::values)
      {
         const auto itr = states.hoi4_state_ids_to_owner.find(hoi4_id);
         if (itr == states.hoi4_state_ids_to_owner.end())
         {
            continue;
         }
         if (itr->second != tag)
         {
            continue;
         }

         const auto state_id_to_naval_base = naval_base_locations.find(hoi4_id);
         if (state_id_to_naval_base != naval_base_locations.end())
         {
            default_naval_base = state_id_to_naval_base->second;
            break;
         }
      }
   }

   if (!default_naval_base)
   {
      return forces;
   }

   if (std::ranges::any_of(naval_formations | std::views::values, [](const vic3::MilitaryFormation& naval_formation) {
          return !naval_formation.ships.empty();
       }))
   {
      for (const vic3::MilitaryFormation& naval_formation: naval_formations | std::views::values)
      {
         hoi4::TaskForce task_force{.location = *default_naval_base};
         if (naval_formation.name)
         {
            task_force.name = *naval_formation.name;
         }
         else if (naval_formation.ordinal_number)
         {
            task_force.name = fmt::format("{}. Fleet", *naval_formation.ordinal_number);
         }
         else
         {
            task_force.name = fmt::format("{}. Fleet", num_fleets);
         }

         task_force.ships = ship_converter.ConvertShips(naval_formation.ships, ship_names);
         if (!task_force.ships.empty())
         {
            forces.push_back(task_force);
            ++num_fleets;
         }
      }
   }
   else
   {
      for (const vic3::MilitaryFormation& naval_formation: naval_formations | std::views::values)
      {
         for (const vic3::CombatUnit& unit: naval_formation.combat_units)
         {
            pm_amounts[unit.type.value_or("")] += static_cast<float>(unit.current_manpower);
         }

         hoi4::TaskForce task_force{.location = *default_naval_base};
         if (naval_formation.name)
         {
            task_force.name = *naval_formation.name;
         }
         else if (naval_formation.ordinal_number)
         {
            task_force.name = fmt::format("{}. Fleet", *naval_formation.ordinal_number);
         }
         else
         {
            task_force.name = fmt::format("{}. Fleet", num_fleets);
         }

         for (const auto& task_force_template: task_force_templates)
         {
            if (!task_force_template.AllVariantsActive(active_variants))
            {
               continue;
            }
            task_force_template.AddShipsIfPossible(task_force.ships, ship_names, pm_amounts);
         }
         if (!task_force.ships.empty())
         {
            forces.push_back(task_force);
            ++num_fleets;
         }
      }
   }

   return forces;
}


std::vector<hoi4::Battalion> DetermineBattalions(const std::string& tag,
    const std::map<int64_t, vic3::MilitaryFormation>& military_formations,
    const hoi4::States& states,
    const vic3::Buildings& buildings,
    const mappers::UnitMapper& unit_mapper)
{
   std::vector<hoi4::Battalion> battalions;

   // Pre 1.5
   for (const auto& [vic3_id, hoi4_id]: states.vic3_state_ids_to_hoi4_state_ids)
   {
      const auto itr = states.hoi4_state_ids_to_owner.find(hoi4_id);
      if (itr == states.hoi4_state_ids_to_owner.end())
      {
         continue;
      }
      if (itr->second != tag)
      {
         continue;
      }
      const auto barracks = buildings.GetBuildingInState(vic3_id, vic3::kBuildingTypeBarracks);
      if (!barracks.has_value())
      {
         continue;
      }
      auto current =
          unit_mapper.MakeBattalions(barracks->GetProductionMethods(), static_cast<int>(barracks->GetStaffingLevel()));
      const auto& provinces = states.states[hoi4_id - 1].GetProvinces();
      auto province_itr = provinces.begin();
      for (auto& battalion: current)
      {
         battalion.SetLocation(*province_itr);
         if (++province_itr == provinces.end())
         {
            province_itr = provinces.begin();
         }
      }
      battalions.insert(battalions.end(), current.begin(), current.end());
   }

   for (const auto& formation: military_formations | std::views::values)
   {
      auto current = unit_mapper.MakeBattalions(formation);
      battalions.insert(battalions.end(), current.begin(), current.end());
   }

   std::ranges::sort(battalions, [](const hoi4::Battalion& one, const hoi4::Battalion& two) {
      return one.GetEquipmentScale() > two.GetEquipmentScale();
   });

   return battalions;
}


std::vector<hoi4::Unit> ConvertArmies(const std::string& tag,
    const mappers::UnitMapper& unit_mapper,
    const std::map<int64_t, vic3::MilitaryFormation>& military_formations,
    const vic3::Buildings& buildings,
    const std::vector<hoi4::DivisionTemplate>& division_templates,
    const hoi4::States& states,
    const std::optional<int>& capital_state)
{
   std::vector<hoi4::Unit> units;

   std::vector<hoi4::Battalion> battalions =
       DetermineBattalions(tag, military_formations, states, buildings, unit_mapper);
   if (battalions.empty())
   {
      return units;
   }

   int default_location = 11666;  // Vienna.
   if (capital_state.has_value())
   {
      if (const int capital_number = *capital_state; capital_number < states.states.size())
      {
         const hoi4::State& capital = states.states[capital_number - 1];
         const std::map<int, int>& victory_points = capital.GetVictoryPoints();
         if (!victory_points.empty())
         {
            default_location = victory_points.begin()->first;
         }
         else
         {
            default_location = *capital.GetProvinces().begin();
         }
      }
   }

   while (!battalions.empty())
   {
      std::optional<hoi4::Unit> unit;
      // Try to create division templates in the order they were loaded.
      for (const auto& div_template: division_templates)
      {
         unit = FillTemplate(div_template, battalions, default_location);
         if (!unit.has_value())
         {
            continue;
         }
         units.push_back(*unit);
         break;
      }
      if (!unit.has_value())
      {
         break;
      }
   }

   return units;
}


std::tuple<std::string, std::string, std::string> ConvertLaws(const std::set<std::string>& vic3_laws,
    std::string_view ideology)
{
   // civilian economy with export focus and volunteer military is the default
   std::string economy_law = "civilian_economy";
   std::string trade_law = "export_focus";
   std::string military_law = "volunteer_only";

   // but fascist countries change it up
   if (ideology == "fascism")
   {
      economy_law = "partial_economic_mobilisation";
      trade_law = "limited_exports";
   }

   if (vic3_laws.contains("law_mass_conscription"))
   {
      military_law = "limited_conscription";
   }

   return {economy_law, trade_law, military_law};
}

// Stability starts a bit below the HoI4 default, rises with the clout of the governing interest groups and with the
// share of loyalists, falls with the share of radicals, and falls further when a civil war is brewing.
float ConvertStability(const vic3::Country& country, const std::map<int, vic3::InterestGroup>& igs)
{
   float government_clout = 0.0F;
   for (const int ig_id: country.GetInterestGroupIds())
   {
      const auto ig_itr = igs.find(ig_id);
      if (ig_itr == igs.end() || !ig_itr->second.IsInGovernment())
      {
         continue;
      }
      government_clout += ig_itr->second.GetClout();
   }

   float loyalist_share = 0.0F;
   float radical_share = 0.0F;
   if (country.GetPopulation() > 0)
   {
      loyalist_share = static_cast<float>(country.GetLoyalists()) / static_cast<float>(country.GetPopulation());
      radical_share = static_cast<float>(country.GetRadicals()) / static_cast<float>(country.GetPopulation());
   }

   const float stability = 0.3F + government_clout / 2.0F + (loyalist_share - radical_share) / 2.0F -
                           0.2F * country.GetPendingCivilWarProgress();

   return std::clamp(std::round(stability * 20.0F) / 20.0F, 0.0F, 1.0F);
}


std::string ConvertName(const std::string& vic_name, const commonItems::LocalizationDatabase& vic_localizations)
{
   if (const auto& loc_block = vic_localizations.GetLocalizationBlock(vic_name); loc_block)
   {
      return loc_block->GetLocalization("english");
   }
   Log(LogLevel::Warning) << fmt::format("Missing loc for vic_name: {}.", vic_name);
   return "John";
}

std::set<std::string> ConvertNameSet(const std::set<std::string>& vic_names,
    const commonItems::LocalizationDatabase& vic_localizations)
{
   std::set<std::string> hoi_names;
   for (const auto& vic_name: vic_names)
   {
      hoi_names.emplace(ConvertName(vic_name, vic_localizations));
   }
   return hoi_names;
}

hoi4::NameList ConvertNameList(const std::set<std::string>& primary_cultures,
    const std::map<std::string, vic3::CultureDefinition>& source_cultures,
    const commonItems::LocalizationDatabase& vic_localizations,
    const std::set<std::string>& laws,
    const mappers::LeaderTypeMapper& leader_type_mapper)
{
   const bool has_monarchs = hoi4::HasMonarchs(leader_type_mapper.GetCountryLeaderType(laws), laws);
   hoi4::NameList name_list;
   for (const auto& culture: primary_cultures)
   {
      if (const auto culture_itr = source_cultures.find(culture); culture_itr != source_cultures.end())
      {
         const auto& vic_list = culture_itr->second.GetNameList();

         if (has_monarchs)
         {
            std::ranges::copy(ConvertNameSet(vic_list.male_regal_first, vic_localizations),
                std::inserter(name_list.male_names, name_list.male_names.end()));
            std::ranges::copy(ConvertNameSet(vic_list.female_regal_first, vic_localizations),
                std::inserter(name_list.female_names, name_list.female_names.end()));
            std::ranges::copy(ConvertNameSet(vic_list.noble_last, vic_localizations),
                std::inserter(name_list.surnames, name_list.surnames.end()));
         }
         else
         {
            std::ranges::copy(ConvertNameSet(vic_list.common_last, vic_localizations),
                std::inserter(name_list.surnames, name_list.surnames.end()));
         }

         // HoI4 never repeats a name and surname combination, so a handful of surnames quickly runs out
         if (name_list.surnames.size() < 5)
         {
            const std::set<std::string>& other_last = has_monarchs ? vic_list.common_last : vic_list.noble_last;
            std::ranges::copy(ConvertNameSet(other_last, vic_localizations),
                std::inserter(name_list.surnames, name_list.surnames.end()));
         }

         // The royal first names can often be empty
         if (name_list.male_names.size() < 5)
         {
            std::ranges::copy(ConvertNameSet(vic_list.male_common_first, vic_localizations),
                std::inserter(name_list.male_names, name_list.male_names.end()));
         }
         if (name_list.female_names.size() < 5)
         {
            std::ranges::copy(ConvertNameSet(vic_list.female_common_first, vic_localizations),
                std::inserter(name_list.female_names, name_list.female_names.end()));
         }
      }
   }
   return name_list;
}


std::map<std::string, float> CalculateRawIdeologySupport(const std::vector<int>& interest_group_ids,
    const std::map<int, vic3::InterestGroup>& interest_groups,
    const vic3::Ideologies& vic3_ideologies,
    const mappers::IdeologyMapper& ideology_mapper,
    bool debug)
{
   std::map<std::string, float> ideology_support;
   std::map<std::string, std::map<std::string, float>> total_ideologies_per_law;

   for (const int interest_group_id: interest_group_ids)
   {
      std::map<std::string, float> ig_ideology_support;
      const auto ig_itr = interest_groups.find(interest_group_id);
      if (ig_itr == interest_groups.end())
      {
         continue;
      }
      const vic3::InterestGroup& interest_group = ig_itr->second;

      for (const auto& [vic3_law, approval_amount]:
          vic3_ideologies.CalculateLawApprovals(interest_group.GetIdeologies()))
      {
         mappers::IdeologyPointsMap ideology_points_map = ideology_mapper.CalculateIdeologyPoints({vic3_law});
         for (auto& [ideology, support]: ideology_points_map)
         {
            float total_support =
                static_cast<float>(support) * interest_group.GetClout() * static_cast<float>(approval_amount);
            if (auto [itr, success] = ideology_support.emplace(ideology, total_support); !success)
            {
               itr->second += total_support;
            }
            total_ideologies_per_law[vic3_law][ideology] += total_support;
            ig_ideology_support[ideology] += total_support;
         }
      }
      if (debug)
      {
         Log(LogLevel::Debug) << fmt::format("{}: {:.0f} {:.0f} {:.0f} {:.0f}",
             ig_itr->second.GetType(),
             ig_ideology_support.at("democratic"),
             ig_ideology_support.at("communism"),
             ig_ideology_support.at("fascism"),
             ig_ideology_support.at("neutrality"));
      }
   }

   if (debug)
   {
      for (const auto& law: total_ideologies_per_law)
      {
         Log(LogLevel::Debug) << fmt::format("{} : {:.0f} {:.0f} {:.0f} {:.0f}",
             law.first,
             law.second.at("democratic"),
             law.second.at("communism"),
             law.second.at("fascism"),
             law.second.at("neutrality"));
      }
   }

   if (ideology_support.empty())
   {
      ideology_support.emplace("neutrality", 100.F);
   }

   return ideology_support;
}


std::map<std::string, int> NormalizeIdeologySupport(const std::map<std::string, float>& raw_ideology_support)
{
   // should be impossible to hit, but put in a check in case other functions get modified incorrectly
   if (raw_ideology_support.empty())
   {
      return {};
   }

   const float lowest_support = std::ranges::min_element(raw_ideology_support, [](const auto& a, const auto& b) {
      return a.second < b.second;
   })->second;


   std::map<std::string, float> adjusted_ideology_support;
   for (const auto& [ideology, raw_value]: raw_ideology_support)
   {
      adjusted_ideology_support.emplace(ideology, raw_value - lowest_support);
   }


   const float total_raw_support = std::accumulate(adjusted_ideology_support.begin(),
       adjusted_ideology_support.end(),
       0.F,
       [](float a, const auto& b) {
          return a + b.second;
       });

   std::map<std::string, int> ideology_support;
   if (total_raw_support != 0.F)
   {
      const float normalization_factor = 100.F / total_raw_support;
      for (const auto& [ideology, raw_value]: adjusted_ideology_support)
      {
         int value = static_cast<int>(raw_value * normalization_factor);
         ideology_support.emplace(ideology, value);
      }
   }
   else
   {
      const int normalization_factor = static_cast<int>(100.F / static_cast<float>(adjusted_ideology_support.size()));
      for (const auto& ideology: adjusted_ideology_support | std::views::keys)
      {
         ideology_support.emplace(ideology, normalization_factor);
      }
   }

   ideology_support["neutrality"] = 0;
   const int total_support =
       std::accumulate(ideology_support.begin(), ideology_support.end(), 0, [](int a, const auto& b) {
          return a + b.second;
       });
   ideology_support["neutrality"] = 100 - total_support;

   return ideology_support;
}


std::map<std::string, int> DetermineIdeologySupport(const std::vector<int>& interest_group_ids,
    const std::map<int, vic3::InterestGroup>& interest_groups,
    const vic3::Ideologies& vic3_ideologies,
    const mappers::IdeologyMapper& ideology_mapper,
    bool debug)
{
   const std::map<std::string, float> raw_ideology_support =
       CalculateRawIdeologySupport(interest_group_ids, interest_groups, vic3_ideologies, ideology_mapper, debug);

   return NormalizeIdeologySupport(raw_ideology_support);
}

int DetermineStartingResearchSlots(const vic3::World& source_world, const vic3::Country& source_country)
{
   if (source_country.GetCountryRankCategory(source_world) == vic3::RankCategory::kGreatPower)
   {
      return 4;
   }
   else if (source_country.IsRecognized())
   {
      return 3;
   }
   else
   {
      return 2;
   }
}

int ConvertConvoys(const std::string& tag, const hoi4::States& states, const hoi4::ConvoyDistributor& convoys)
{
   int num_convoys = 0;
   for (const auto& [vic3_id, hoi4_id]: states.vic3_state_ids_to_hoi4_state_ids)
   {
      const auto itr = states.hoi4_state_ids_to_owner.find(hoi4_id);
      if (itr == states.hoi4_state_ids_to_owner.end())
      {
         continue;
      }
      if (itr->second != tag)
      {
         continue;
      }
      num_convoys += convoys.ConvoysFromState(vic3_id);
   }
   return num_convoys;
}

}  // namespace



std::optional<hoi4::Country> hoi4::ConvertCountry(const vic3::World& source_world,
    const vic3::Country& source_country,
    const commonItems::LocalizationDatabase& source_localizations,
    const mappers::CountryMapper& country_mapper,
    const States& states,
    const mappers::IdeologyMapper& ideology_mapper,
    const mappers::UnitMapper& unit_mapper,
    const std::vector<mappers::TechMapping>& tech_mappings,
    const std::vector<EquipmentVariant>& all_legacy_ship_variants,
    const std::vector<EquipmentVariant>& all_ship_variants,
    const std::vector<EquipmentVariant>& all_plane_variants,
    const std::vector<EquipmentVariant>& all_tank_variants,
    const std::vector<DivisionTemplate>& division_templates,
    const mappers::CultureGraphicsMapper& culture_graphics_mapper,
    const mappers::LeaderTypeMapper& leader_type_mapper,
    const mappers::CharacterTraitMapper& character_trait_mapper,
    const ShipConverter& ship_converter,
    const ConvoyDistributor& convoys,
    const std::vector<hoi4::TaskForceTemplate>& task_force_templates,
    std::map<int, hoi4::Character>& characters,
    std::map<std::string, mappers::CultureQueue>& culture_queues,
    const mappers::MonarchIdeaPicturesMap& monarch_idea_pictures,
    bool debug)
{
   const std::optional<std::string> tag = country_mapper.GetHoiTag(source_country.GetNumber());
   if (!tag.has_value())
   {
      return std::nullopt;
   }

   if (debug)
   {
      Log(LogLevel::Debug) << fmt::format("converting {} (vic {})", tag.value(), source_country.GetTag());
   }

   const std::set<int> owned_states = ConvertOwnedStates(source_country, states.vic3_state_ids_to_hoi4_state_ids);
   const std::optional<int> capital_state =
       ConvertCapital(source_country, *tag, states.vic3_state_ids_to_hoi4_state_ids, states.states);
   const std::string ideology = ideology_mapper.GetRulingIdeology(source_country.GetActiveLaws());
   const std::string sub_ideology = ideology_mapper.GetSubIdeology(ideology, source_country.GetActiveLaws());
   const date last_election = ConvertElection(source_country.GetLastElection());
   bool has_elections = source_country.GetLastElection().has_value();
   const hoi4::Technologies technologies =
       ConvertTechnologies(source_country.GetAcquiredTechnologies(source_world), tech_mappings);
   const std::vector<EquipmentVariant>& active_legacy_ship_variants =
       DetermineActiveVariants(all_legacy_ship_variants, technologies);
   const std::vector<EquipmentVariant>& active_ship_variants = DetermineActiveVariants(all_ship_variants, technologies);
   const std::vector<EquipmentVariant>& active_plane_variants =
       DetermineActiveVariants(all_plane_variants, technologies);
   const std::vector<EquipmentVariant>& active_tank_variants = DetermineActiveVariants(all_tank_variants, technologies);
   auto units = ConvertArmies(*tag,
       unit_mapper,
       source_country.GetArmyFormations(),
       source_world.GetBuildings(),
       division_templates,
       states,
       capital_state);
   auto task_forces = ConvertNavies(*tag,
       source_country.GetNavyFormations(),
       source_world.GetBuildings(),
       task_force_templates,
       active_ship_variants,
       active_legacy_ship_variants,
       ship_converter,
       states,
       capital_state);

   const auto& [economy_law, trade_law, military_law] = ConvertLaws(source_country.GetActiveLaws(), ideology);

   std::set<std::string> ideas;
   if (source_country.IsDecentralized())
   {
      ideas.insert("decentralized");
   }

   auto num_convoys = ConvertConvoys(*tag, states, convoys);

   const auto [character_ids, spy_ids, monarch_id] = ConvertCharacters(source_world.GetCharacters(),
       *tag,
       ideology,
       sub_ideology,
       source_country,
       source_world.GetInterestGroups(),
       leader_type_mapper,
       character_trait_mapper,
       country_mapper,
       ShouldHaveMonarchIdea(has_elections, source_country.GetActiveLaws()),
       characters,
       culture_queues);
   mappers::GraphicsBlock graphics_block =
       culture_graphics_mapper.MatchPrimaryCulturesToGraphics(source_country.GetPrimaryCultures(),
           source_world.GetCultureDefinitions());

   std::string monarch_idea_picture;
   if (monarch_id.has_value())
   {
      const auto& monarch_itr = characters.find(static_cast<int>(*monarch_id));
      if (monarch_itr != characters.end())
      {
         ideas.insert(GetMonarchIdeaName(*tag, monarch_itr->second));
         monarch_idea_picture = mappers::GetMonarchIdeaPicture(monarch_idea_pictures,
             graphics_block.graphical_culture,
             monarch_itr->second.IsFemale());
      }
   }
   NameList name_list = ConvertNameList(source_country.GetPrimaryCultures(),
       source_world.GetCultureDefinitions(),
       source_localizations,
       source_country.GetActiveLaws(),
       leader_type_mapper);

   std::set<std::string> puppets;
   for (const auto puppet: source_country.GetPuppets())
   {
      std::optional<std::string> subject_tag = country_mapper.GetHoiTag(puppet);
      if (!subject_tag.has_value())
      {
         Log(LogLevel::Error) << "Invalid subject relationship between " << source_country.GetNumber()
                              << " and nonexistent country " << puppet;
         continue;
      }
      puppets.insert(*subject_tag);
   }

   std::optional<std::string> overlord;
   if (const std::optional<int>& source_overlord = source_country.GetOverlord(); source_overlord != std::nullopt)
   {
      overlord = country_mapper.GetHoiTag(*source_overlord);
   }

   const auto ideology_support = DetermineIdeologySupport(source_country.GetInterestGroupIds(),
       source_world.GetInterestGroups(),
       source_world.GetIdeologies(),
       ideology_mapper,
       debug);

   if (debug)
   {
      Log(LogLevel::Debug) << fmt::format("{}: {} {} {} {}",
          tag.value_or(""),
          ideology_support.at("democratic"),
          ideology_support.at("communism"),
          ideology_support.at("fascism"),
          ideology_support.at("neutrality"));
   }

   return Country({
       .source_country_number = source_country.GetNumber(),
       .tag = *tag,
       .color = source_country.GetColor(),
       .owned_states = owned_states,
       .capital_state = capital_state,
       .primary_cultures = source_country.GetPrimaryCultures(),
       .ideology = ideology,
       .sub_ideology = sub_ideology,
       .ideology_support = ideology_support,
       .last_election = last_election,
       .has_elections = has_elections,
       .technologies = technologies,
       .legacy_ship_variants = active_legacy_ship_variants,
       .ship_variants = active_ship_variants,
       .plane_variants = active_plane_variants,
       .tank_variants = active_tank_variants,
       .ideas = ideas,
       .economy_law = economy_law,
       .trade_law = trade_law,
       .military_law = military_law,
       .graphics_block = graphics_block,
       .name_list = name_list,
       .character_ids = character_ids,
       .spy_ids = spy_ids,
       .monarch_idea_id = monarch_id,
       .monarch_idea_picture = monarch_idea_picture,
       .puppets = puppets,
       .overlord = overlord,
       .starting_research_slots = DetermineStartingResearchSlots(source_world, source_country),
       .units = units,
       .stability = ConvertStability(source_country, source_world.GetInterestGroups()),
       .convoys = num_convoys,
       .task_forces = task_forces,
   });
}
