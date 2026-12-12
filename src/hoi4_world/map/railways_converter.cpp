#include "src/hoi4_world/map/railways_converter.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>

#include <algorithm>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <queue>
#include <ranges>
#include <tuple>

#include "src/hoi4_world/map/possible_path.h"
#include "src/support/progress_manager.h"


namespace
{

// The Vic3 infrastructure of the state the HoI4 province is in.
std::optional<float> GetInfrastructureLevel(int province, const hoi4::States& states)
{
   const auto state_itr = states.province_to_state_id_map.find(province);
   if (state_itr == states.province_to_state_id_map.end())
   {
      return std::nullopt;
   }

   if (states.states.size() < state_itr->second)
   {
      return std::nullopt;
   }

   return states.states.at(state_itr->second - 1).GetVic3Infrastructure();
}


// The average Vic3 infrastructure along a railway, which decides its level.
float DeterminePathDevelopment(const std::vector<int>& provinces, const hoi4::States& states)
{
   float total_development = 0.F;

   for (const int province: provinces)
   {
      if (std::optional<float> new_development = GetInfrastructureLevel(province, states); new_development)
      {
         total_development += *new_development;
      }
   }

   return total_development / static_cast<float>(provinces.size());
}


// Where a railway has to find its own way (to fill gaps in a Vic3 path or to reach a victory point or naval base), it
// prefers easy terrain.
constexpr float kUrbanCost = 1.F;
constexpr float kPlainsCost = 2.F;
constexpr float kForestCost = 3.F;
constexpr float kHillsCost = 4.F;
constexpr float kDesertCost = 5.F;
constexpr float kMarshCost = 6.F;
constexpr float kJungleCost = 7.F;
constexpr float kMountainCost = 8.F;
constexpr float kUnhandledCost = 100.F;
float GetCostForTerrainType(std::string_view terrain_type)
{
   if (terrain_type == "urban")
   {
      return kUrbanCost;
   }
   if (terrain_type == "plains")
   {
      return kPlainsCost;
   }
   if (terrain_type == "forest")
   {
      return kForestCost;
   }
   if (terrain_type == "hills")
   {
      return kHillsCost;
   }
   if (terrain_type == "desert")
   {
      return kDesertCost;
   }
   if (terrain_type == "marsh")
   {
      return kMarshCost;
   }
   if (terrain_type == "jungle")
   {
      return kJungleCost;
   }
   if (terrain_type == "mountain")
   {
      return kMountainCost;
   }

   Log(LogLevel::Warning) << fmt::format("Unhandled terrain type {}. Please inform the converter team.", terrain_type);
   return kUnhandledCost;
}


// Straight-line distance between the centers of two HoI4 provinces.
double GetDistanceBetweenProvinces(const std::string& province_one,
    const std::string& province_two,
    const maps::MapData& hoi4_map_data)
{
   const auto province_one_centermost_point = hoi4_map_data.GetCentermostPoint(province_one);
   if (!province_one_centermost_point)
   {
      return std::numeric_limits<double>::max();
   }

   const auto province_two_centermost_point = hoi4_map_data.GetCentermostPoint(province_two);
   if (!province_two_centermost_point)
   {
      return std::numeric_limits<double>::max();
   }

   const int delta_x = province_one_centermost_point->x - province_two_centermost_point->x;
   const int delta_y = province_one_centermost_point->y - province_two_centermost_point->y;
   return std::sqrt((delta_x * delta_x) + (delta_y * delta_y));
}


// The cost of extending a railway from one province to its neighbor: terrain cost times distance.
double DeterminePathCost(const maps::ProvinceDefinitions& hoi4_province_definitions,
    const std::string& neighbor_number,
    const std::string& last_province,
    const maps::MapData& hoi4_map_data)
{
   const std::optional<std::string> possible_current_terrain_type =
       hoi4_province_definitions.GetTerrainType(last_province);
   if (!possible_current_terrain_type)
   {
      return std::numeric_limits<double>::max();
   }

   const std::optional<std::string> possible_neighbor_terrain_type =
       hoi4_province_definitions.GetTerrainType(neighbor_number);
   if (!possible_neighbor_terrain_type)
   {
      return std::numeric_limits<double>::max();
   }

   return static_cast<double>(GetCostForTerrainType(*possible_current_terrain_type) +
                              (GetCostForTerrainType(*possible_neighbor_terrain_type) / 2.0F)) *
          GetDistanceBetweenProvinces(neighbor_number, last_province, hoi4_map_data);
}


// Extends a railway being searched for into each allowed land neighbor of its last province.
void FindNextPaths(const hoi4::PossiblePath& possible_railway_path,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    const std::set<int>& allowed_provinces,
    const std::set<int>& reached_provinces,
    std::priority_queue<hoi4::PossiblePath>& possible_railway_paths)
{
   const int last_province = possible_railway_path.GetLastProvince();
   for (const auto& neighbor_number_string: hoi4_map_data.GetNeighbors(std::to_string(last_province)))
   {
      int neighbor_number = 0;
      try
      {
         neighbor_number = std::stoi(neighbor_number_string);
      }
      catch (...)
      {
         continue;
      }
      if (!allowed_provinces.contains(neighbor_number))
      {
         continue;
      }
      if (reached_provinces.contains(neighbor_number))
      {
         continue;
      }

      if (!hoi4_province_definitions.IsLandProvince(neighbor_number_string))
      {
         continue;
      }

      hoi4::PossiblePath new_possible_railway_path = possible_railway_path;
      new_possible_railway_path.AddProvince(hoi4::PossiblePathProvinceType{neighbor_number},
          hoi4::PossiblePathCostType{DeterminePathCost(hoi4_province_definitions,
              neighbor_number_string,
              std::to_string(last_province),
              hoi4_map_data)});
      possible_railway_paths.push(new_possible_railway_path);
   }
}


// A railway that has to find its own way between two provinces may only run through their states.
std::set<int> DetermineAllowedProvinces(int start_province, int end_province, const hoi4::States& states)
{
   std::set<int> allowed_provinces;

   const auto& start_itr = states.province_to_state_id_map.find(start_province);
   if (start_itr == states.province_to_state_id_map.end() || start_itr->second > states.states.size())
   {
      return {};
   }

   const std::set<int>& start_state_provinces = states.states.at(start_itr->second - 1).GetProvinces();
   allowed_provinces.insert(start_state_provinces.begin(), start_state_provinces.end());

   const auto& end_itr = states.province_to_state_id_map.find(end_province);
   if (end_itr == states.province_to_state_id_map.end() || end_itr->second > states.states.size())
   {
      return {};
   }

   const std::set<int>& end_state_provinces = states.states.at(end_itr->second - 1).GetProvinces();
   allowed_provinces.insert(end_state_provinces.begin(), end_state_provinces.end());

   return allowed_provinces;
}


struct Endpoints
{
   int start_province;
   int end_province;
};


// The cheapest railway between two provinces through the allowed land provinces (cheapest first), if there is one.
std::optional<hoi4::PossiblePath> FindPath(const Endpoints& endpoints,
    const std::set<int>& allowed_provinces,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions)
{
   std::priority_queue<hoi4::PossiblePath> possible_railway_paths;
   std::set reached_provinces{endpoints.start_province};

   const hoi4::PossiblePath starting_path(endpoints.start_province);
   possible_railway_paths.push(starting_path);

   while (!possible_railway_paths.empty())
   {
      hoi4::PossiblePath possible_railway_path = possible_railway_paths.top();

      const int last_province = possible_railway_path.GetLastProvince();
      if (possible_railway_path.GetLastProvince() == endpoints.end_province)
      {
         return possible_railway_paths.top();
      }
      reached_provinces.insert(last_province);

      possible_railway_paths.pop();

      FindNextPaths(possible_railway_path,
          hoi4_map_data,
          hoi4_province_definitions,
          allowed_provinces,
          reached_provinces,
          possible_railway_paths);
   }

   return std::nullopt;
}


// The HoI4 province a Vic3 province on a path becomes. Only provinces in HoI4 states can carry railways.
std::optional<int> GetHoi4Province(const std::string& vic3_province,
    const std::optional<int>& last_province,
    const mappers::ProvinceMapper& province_mapper,
    const maps::MapData& hoi4_map_data,
    const hoi4::States& states)
{
   std::vector<int> hoi4_provinces = province_mapper.GetVic3ToHoi4ProvinceMapping(vic3_province);
   std::erase_if(hoi4_provinces, [&states](int province) {
      return !states.province_to_state_id_map.contains(province);
   });
   if (hoi4_provinces.empty())
   {
      return std::nullopt;
   }
   if (!last_province)
   {
      return hoi4_provinces.front();
   }

   // the path continues from the last province, so prefer staying there or moving next door
   if (std::ranges::find(hoi4_provinces, *last_province) != hoi4_provinces.end())
   {
      return *last_province;
   }
   const std::set<std::string> neighbors = hoi4_map_data.GetNeighbors(std::to_string(*last_province));
   if (const auto neighbor = std::ranges::find_if(hoi4_provinces,
           [&neighbors](int province) {
              return neighbors.contains(std::to_string(province));
           });
       neighbor != hoi4_provinces.end())
   {
      return *neighbor;
   }

   return hoi4_provinces.front();
}


// Ends the railway being followed. A railway needs at least two provinces.
void FinishPath(std::optional<hoi4::PossiblePath>& path, std::vector<hoi4::PossiblePath>& paths)
{
   if (path && path->GetProvinces().size() > 1)
   {
      paths.push_back(*path);
   }
   path.reset();
}


// Follows a Vic3 spline path through HoI4 provinces. Where the path leaves land or its provinces cannot be connected,
// it is broken into pieces.
std::vector<hoi4::PossiblePath> ConvertSplinePath(const std::vector<std::string>& spline_path,
    const mappers::ProvinceMapper& province_mapper,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    const hoi4::States& states)
{
   std::vector<hoi4::PossiblePath> paths;
   std::optional<hoi4::PossiblePath> path;

   for (const std::string& vic3_province: spline_path)
   {
      std::optional<int> last_province;
      if (path)
      {
         last_province = path->GetLastProvince();
      }
      const std::optional<int> hoi4_province =
          GetHoi4Province(vic3_province, last_province, province_mapper, hoi4_map_data, states);
      if (!hoi4_province || !hoi4_province_definitions.IsLandProvince(std::to_string(*hoi4_province)))
      {
         FinishPath(path, paths);
         continue;
      }
      if (!path)
      {
         path = hoi4::PossiblePath(*hoi4_province);
         continue;
      }
      if (*hoi4_province == *last_province)
      {
         continue;
      }

      // the path doubled back, so drop the loop
      std::vector<int> provinces = path->GetProvinces();
      if (const auto earlier_visit = std::ranges::find(provinces, *hoi4_province); earlier_visit != provinces.end())
      {
         provinces.erase(std::next(earlier_visit), provinces.end());
         path->ReplaceProvinces(provinces);
         continue;
      }

      const std::optional<hoi4::PossiblePath> connection =
          FindPath(Endpoints{.start_province = *last_province, .end_province = *hoi4_province},
              DetermineAllowedProvinces(*last_province, *hoi4_province, states),
              hoi4_map_data,
              hoi4_province_definitions);
      if (!connection)
      {
         FinishPath(path, paths);
         path = hoi4::PossiblePath(*hoi4_province);
         continue;
      }
      for (const int province: connection->GetProvinces() | std::views::drop(1))
      {
         provinces = path->GetProvinces();
         if (const auto earlier_visit = std::ranges::find(provinces, province); earlier_visit != provinces.end())
         {
            provinces.erase(std::next(earlier_visit), provinces.end());
            path->ReplaceProvinces(provinces);
            continue;
         }
         path->AddProvince(hoi4::PossiblePathProvinceType{province}, hoi4::PossiblePathCostType{0.0});
      }
   }
   FinishPath(path, paths);

   return paths;
}


// Step 1: follows every Vic3 path through HoI4 provinces.
std::vector<hoi4::PossiblePath> ConvertSplinePaths(const std::vector<std::vector<std::string>>& spline_paths,
    const mappers::ProvinceMapper& province_mapper,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    const hoi4::States& states)
{
   std::vector<hoi4::PossiblePath> paths;
   int progress = 0;
   int prev_progress = 0;
   for (const std::vector<std::string>& spline_path: spline_paths)
   {
      std::ranges::copy(
          ConvertSplinePath(spline_path, province_mapper, hoi4_map_data, hoi4_province_definitions, states),
          std::back_inserter(paths));

      progress++;
      const int current_progress = progress * 10 / static_cast<int>(spline_paths.size());
      if (prev_progress != current_progress)
      {
         prev_progress = current_progress;
         ProgressManager::AddProgress(1);
      }
   }

   return paths;
}


// Step 2: the province a victory point or naval base ends up in is not always on a Vic3 path, so connect each one to
// the nearest railway province in its state.
void ConnectTerminals(const std::set<int>& terminals,
    const hoi4::States& states,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    std::vector<hoi4::PossiblePath>& paths)
{
   std::set<int> network_provinces;
   std::ranges::for_each(paths, [&network_provinces](const hoi4::PossiblePath& path) {
      network_provinces.insert(path.GetProvinces().begin(), path.GetProvinces().end());
   });

   for (const int terminal: terminals)
   {
      if (network_provinces.contains(terminal))
      {
         continue;
      }
      const auto state_itr = states.province_to_state_id_map.find(terminal);
      if (state_itr == states.province_to_state_id_map.end() || state_itr->second > states.states.size())
      {
         continue;
      }
      const std::set<int>& state_provinces = states.states.at(state_itr->second - 1).GetProvinces();

      std::vector<std::pair<double, int>> candidates;
      for (const int province: state_provinces)
      {
         if (network_provinces.contains(province))
         {
            candidates.emplace_back(
                GetDistanceBetweenProvinces(std::to_string(terminal), std::to_string(province), hoi4_map_data),
                province);
         }
      }
      std::ranges::sort(candidates);
      for (const int candidate: candidates | std::views::values)
      {
         if (std::optional<hoi4::PossiblePath> connection =
                 FindPath(Endpoints{.start_province = terminal, .end_province = candidate},
                     state_provinces,
                     hoi4_map_data,
                     hoi4_province_definitions);
             connection)
         {
            paths.push_back(*connection);
            break;
         }
      }
   }
}


// A connection between two neighboring provinces, the same whichever way it is walked.
std::pair<int, int> MakeConnection(int province_one, int province_two)
{
   return std::minmax(province_one, province_two);
}


// Step 4: several paths may run through the same provinces. Gather every connection between neighboring provinces once,
// then cut the network into pieces that run from endpoint to endpoint. Endpoints are the given provinces and every
// province where the network branches or ends.
std::vector<hoi4::PossiblePath> CutNetworkAtEndpoints(const std::vector<hoi4::PossiblePath>& all_paths,
    std::set<int> endpoints,
    const hoi4::States& states)
{
   std::map<int, std::set<int>> connections;
   for (const hoi4::PossiblePath& path: all_paths)
   {
      const std::vector<int>& provinces = path.GetProvinces();
      for (size_t i = 1; i < provinces.size(); ++i)
      {
         connections[provinces[i - 1]].insert(provinces[i]);
         connections[provinces[i]].insert(provinces[i - 1]);
      }
   }
   for (const auto& [province, neighbors]: connections)
   {
      if (neighbors.size() != 2)
      {
         endpoints.insert(province);
      }
   }

   std::vector<hoi4::PossiblePath> split_paths;
   std::set<std::pair<int, int>> used_connections;
   const auto follow_from = [&](int start, int next) {
      hoi4::PossiblePath split_path(start);
      int previous = start;
      int current = next;
      used_connections.insert(MakeConnection(previous, current));
      split_path.AddProvince(hoi4::PossiblePathProvinceType{current}, hoi4::PossiblePathCostType{0.0});
      while (!endpoints.contains(current))
      {
         const auto unused = std::ranges::find_if(connections.at(current), [&](int neighbor) {
            return !used_connections.contains(MakeConnection(current, neighbor));
         });
         if (unused == connections.at(current).end())
         {
            break;
         }
         previous = current;
         current = *unused;
         used_connections.insert(MakeConnection(previous, current));
         split_path.AddProvince(hoi4::PossiblePathProvinceType{current}, hoi4::PossiblePathCostType{0.0});
      }
      split_path.SetDevelopment(DeterminePathDevelopment(split_path.GetProvinces(), states));
      split_paths.push_back(split_path);
   };

   for (const auto& [province, neighbors]: connections)
   {
      if (!endpoints.contains(province))
      {
         continue;
      }
      for (const int neighbor: neighbors)
      {
         if (!used_connections.contains(MakeConnection(province, neighbor)))
         {
            follow_from(province, neighbor);
         }
      }
   }

   // whatever is left are loops without endpoints
   for (const auto& [province, neighbors]: connections)
   {
      for (const int neighbor: neighbors)
      {
         if (!used_connections.contains(MakeConnection(province, neighbor)))
         {
            endpoints.insert(province);
            follow_from(province, neighbor);
         }
      }
   }

   return split_paths;
}


std::map<int, std::set<int>> GatherConnections(const std::vector<hoi4::PossiblePath>& paths)
{
   std::map<int, std::set<int>> connections;
   for (const hoi4::PossiblePath& path: paths)
   {
      const std::vector<int>& provinces = path.GetProvinces();
      for (size_t i = 1; i < provinces.size(); ++i)
      {
         connections[provinces[i - 1]].insert(provinces[i]);
         connections[provinces[i]].insert(provinces[i - 1]);
      }
   }
   return connections;
}


double GetConnectionLength(int province_one, int province_two, const maps::MapData& hoi4_map_data)
{
   const double length =
       GetDistanceBetweenProvinces(std::to_string(province_one), std::to_string(province_two), hoi4_map_data);
   return length == std::numeric_limits<double>::max() ? 1.0 : length;
}


// Every province reachable from a terminal, assigned to the region of its nearest terminal.
struct TerminalRegions
{
   std::map<int, double> distances;  // to the nearest terminal
   std::map<int, int> region_of;     // the nearest terminal
   std::map<int, int> previous_of;   // the next province on the way to the nearest terminal
};


TerminalRegions GrowTerminalRegions(const std::map<int, std::set<int>>& connections,
    const std::set<int>& terminals,
    const maps::MapData& hoi4_map_data)
{
   TerminalRegions regions;
   using QueueEntry = std::pair<double, int>;
   std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<>> queue;
   for (const int terminal: terminals)
   {
      if (connections.contains(terminal))
      {
         regions.distances[terminal] = 0.0;
         regions.region_of[terminal] = terminal;
         queue.emplace(0.0, terminal);
      }
   }

   while (!queue.empty())
   {
      const auto [distance, province] = queue.top();
      queue.pop();
      if (distance > regions.distances.at(province))
      {
         continue;
      }
      for (const int neighbor: connections.at(province))
      {
         const double new_distance = distance + GetConnectionLength(province, neighbor, hoi4_map_data);
         if (const auto itr = regions.distances.find(neighbor);
             itr != regions.distances.end() && itr->second <= new_distance)
         {
            continue;
         }
         regions.distances[neighbor] = new_distance;
         regions.region_of[neighbor] = regions.region_of.at(province);
         regions.previous_of[neighbor] = province;
         queue.emplace(new_distance, neighbor);
      }
   }

   return regions;
}


struct RegionLink
{
   double cost;
   int province_one;
   int province_two;
};


// Every connection between two regions, cheapest first, costed as the whole route from one terminal to the other.
std::vector<RegionLink> FindRegionLinks(const std::map<int, std::set<int>>& connections,
    const TerminalRegions& regions,
    const maps::MapData& hoi4_map_data)
{
   std::vector<RegionLink> links;
   for (const auto& [province, neighbors]: connections)
   {
      for (const int neighbor: neighbors)
      {
         if (province < neighbor && regions.region_of.contains(province) && regions.region_of.contains(neighbor) &&
             regions.region_of.at(province) != regions.region_of.at(neighbor))
         {
            links.push_back(
                {.cost = regions.distances.at(province) + GetConnectionLength(province, neighbor, hoi4_map_data) +
                         regions.distances.at(neighbor),
                    .province_one = province,
                    .province_two = neighbor});
         }
      }
   }
   std::ranges::sort(links, [](const RegionLink& one, const RegionLink& two) {
      return std::tie(one.cost, one.province_one, one.province_two) <
             std::tie(two.cost, two.province_one, two.province_two);
   });
   return links;
}


// As in a minimum spanning tree, takes the cheapest links that join regions not yet joined, along with the routes from
// their ends back to their terminals.
std::set<std::pair<int, int>> JoinRegions(const std::vector<RegionLink>& links, const TerminalRegions& regions)
{
   std::map<int, int> joined_with;
   const auto find_root = [&joined_with](int terminal) {
      while (joined_with.contains(terminal) && joined_with.at(terminal) != terminal)
      {
         terminal = joined_with.at(terminal);
      }
      return terminal;
   };

   std::set<std::pair<int, int>> kept_connections;
   const auto keep_route_to_terminal = [&kept_connections, &regions](int province) {
      while (regions.previous_of.contains(province))
      {
         kept_connections.insert(MakeConnection(province, regions.previous_of.at(province)));
         province = regions.previous_of.at(province);
      }
   };
   for (const RegionLink& link: links)
   {
      const int root_one = find_root(regions.region_of.at(link.province_one));
      const int root_two = find_root(regions.region_of.at(link.province_two));
      if (root_one == root_two)
      {
         continue;
      }
      joined_with[root_one] = root_two;
      kept_connections.insert(MakeConnection(link.province_one, link.province_two));
      keep_route_to_terminal(link.province_one);
      keep_route_to_terminal(link.province_two);
   }

   return kept_connections;
}


// Step 3: keeps only the parts of the network needed to connect the given provinces to each other along the shortest
// routes. This is an approximate Steiner tree: regions grow outward from every given province, then the cheapest links
// between regions are taken as in a minimum spanning tree.
std::vector<hoi4::PossiblePath> TrimToTerminals(const std::vector<hoi4::PossiblePath>& paths,
    const std::set<int>& terminals,
    const maps::MapData& hoi4_map_data)
{
   const std::map<int, std::set<int>> connections = GatherConnections(paths);
   const TerminalRegions regions = GrowTerminalRegions(connections, terminals, hoi4_map_data);
   const std::vector<RegionLink> links = FindRegionLinks(connections, regions, hoi4_map_data);

   std::vector<hoi4::PossiblePath> trimmed_paths;
   for (const auto& [province_one, province_two]: JoinRegions(links, regions))
   {
      hoi4::PossiblePath path(province_one);
      path.AddProvince(hoi4::PossiblePathProvinceType{province_two}, hoi4::PossiblePathCostType{0.0});
      trimmed_paths.push_back(path);
   }

   return trimmed_paths;
}


// Victory points, capitals among them, are what railways connect.
std::set<int> GatherVictoryPointLocations(const hoi4::States& hoi4_states)
{
   std::set<int> victory_point_positions;

   for (const hoi4::State& state: hoi4_states.states)
   {
      for (int victory_point_position: state.GetVictoryPoints() | std::views::keys)
      {
         victory_point_positions.insert(victory_point_position);
      }
   }

   return victory_point_positions;
}


// Naval bases are connected too, so supplies landed there can move inland.
std::set<int> GatherNavalBaseLocations(const hoi4::States& hoi4_states)
{
   std::set<int> naval_base_positions;

   for (const hoi4::State& state: hoi4_states.states)
   {
      if (const std::optional<int> possible_naval_base = state.GetNavalBaseLocation(); possible_naval_base)
      {
         naval_base_positions.insert(*possible_naval_base);
      }
   }

   return naval_base_positions;
}


struct RailwayLevelRequirements
{
   float level_one;
   float level_two;
   float level_three;
   float level_four;
};


// Step 5: railway levels are relative to the whole world. The best 1% of railways by Vic3 infrastructure are level 4,
// the next 3% level 3, the better half level 2, and all others level 1 unless their infrastructure is below a tenth of
// the average. Level 0 railways are not written out.
RailwayLevelRequirements DetermineRailwayLevelRequirements(const std::vector<hoi4::PossiblePath>& paths)
{
   if (paths.empty())
   {
      return {.level_one = 0.F, .level_two = 0.F, .level_three = 0.F, .level_four = 0.F};
   }

   std::vector<float> development_levels;
   development_levels.reserve(paths.size());
   std::ranges::transform(paths, std::back_inserter(development_levels), [](const hoi4::PossiblePath& path) {
      return path.GetDevelopment();
   });
   std::ranges::sort(development_levels);

   const float level_four = development_levels.at(development_levels.size() * 99 / 100);
   const float level_three = development_levels.at(development_levels.size() * 96 / 100);
   const float level_two = development_levels.at(development_levels.size() * 50 / 100);
   const float level_one = std::accumulate(development_levels.begin(), development_levels.end(), 0.F) /
                           static_cast<float>(development_levels.size()) / 10.F;

   return {.level_one = level_one, .level_two = level_two, .level_three = level_three, .level_four = level_four};
}


int DetermineRailwayLevel(const hoi4::PossiblePath& path, const RailwayLevelRequirements& requirements)
{
   const float total_development = path.GetDevelopment();
   if (total_development >= requirements.level_four)
   {
      return 4;
   }
   if (total_development >= requirements.level_three)
   {
      return 3;
   }
   if (total_development >= requirements.level_two)
   {
      return 2;
   }
   if (total_development >= requirements.level_one)
   {
      return 1;
   }

   return 0;
}


std::vector<hoi4::Railway> GetRailwaysFromPaths(const std::vector<hoi4::PossiblePath>& paths)
{
   std::vector<hoi4::Railway> railways;

   const RailwayLevelRequirements requirements = DetermineRailwayLevelRequirements(paths);

   for (const hoi4::PossiblePath& possible_path: paths)
   {
      hoi4::Railway railway(DetermineRailwayLevel(possible_path, requirements), possible_path.GetProvinces());
      railways.push_back(railway);
   }

   return railways;
}


// Step 6: supply nodes go at both ends of every railway, so at victory points, junctions and the ends of lines. Naval
// bases get none, because a naval base already supplies units in HoI4.
std::set<int> GetSupplyNodesFromPaths(const std::vector<hoi4::PossiblePath>& paths,
    const std::set<int>& naval_base_locations)
{
   std::set<int> endpoints;

   for (const hoi4::PossiblePath& possible_path: paths)
   {
      if (int province = possible_path.GetFirstProvince(); !naval_base_locations.contains(province))
      {
         endpoints.insert(province);
      }
      if (int province = possible_path.GetLastProvince(); !naval_base_locations.contains(province))
      {
         endpoints.insert(province);
      }
   }

   return endpoints;
}

}  // namespace



std::vector<std::vector<std::string>> hoi4::GetBuiltRailwayPaths(
    const std::vector<std::vector<std::string>>& vic3_spline_paths,
    const std::map<int, vic3::State>& vic3_states,
    const vic3::Buildings& vic3_buildings,
    const vic3::ProvinceDefinitions& vic3_province_definitions)
{
   std::map<std::string, bool> province_has_railway;
   for (const auto& [state_number, state]: vic3_states)
   {
      const std::optional<vic3::Building> railway =
          vic3_buildings.GetBuildingInState(state_number, vic3::kBuildingTypeRailway);
      const bool has_railway = railway && railway->GetLevels() > 0;
      for (const int province_number: state.GetProvinces())
      {
         if (std::optional<std::string> province = vic3_province_definitions.GetProvinceDefinition(province_number);
             province)
         {
            province_has_railway.emplace(*province, has_railway);
         }
      }
   }

   // Provinces outside any state (sea, wasteland) neither allow nor forbid a railway.
   std::vector<std::vector<std::string>> built_paths;
   std::ranges::copy_if(vic3_spline_paths,
       std::back_inserter(built_paths),
       [&province_has_railway](const std::vector<std::string>& path) {
          bool has_railway = false;
          for (const std::string& province: path)
          {
             const auto itr = province_has_railway.find(province);
             if (itr == province_has_railway.end())
             {
                continue;
             }
             if (!itr->second)
             {
                return false;
             }
             has_railway = true;
          }
          return has_railway;
       });

   Log(LogLevel::Info) << fmt::format("\t\t{} of {} Vic3 paths run through states with railways",
       built_paths.size(),
       vic3_spline_paths.size());
   return built_paths;
}



hoi4::Railways hoi4::ConvertRailways(const std::vector<std::vector<std::string>>& vic3_spline_paths,
    const mappers::ProvinceMapper& province_mapper,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    const States& hoi4_states)
{
   Log(LogLevel::Info) << "\tCreating railways";

   // 1. follow the Vic3 paths through HoI4 provinces
   std::vector<hoi4::PossiblePath> all_paths =
       ConvertSplinePaths(vic3_spline_paths, province_mapper, hoi4_map_data, hoi4_province_definitions, hoi4_states);

   // 2. railways connect victory points (capitals among them) and naval bases; bring those off the paths onto them
   const std::set<int> vp_locations = GatherVictoryPointLocations(hoi4_states);
   const std::set<int> naval_base_locations = GatherNavalBaseLocations(hoi4_states);
   std::set<int> terminals = naval_base_locations;
   terminals.insert(vp_locations.begin(), vp_locations.end());
   ConnectTerminals(terminals, hoi4_states, hoi4_map_data, hoi4_province_definitions, all_paths);

   // 3. keep only the shortest routes between victory points and naval bases
   const std::vector<hoi4::PossiblePath> trimmed_paths = TrimToTerminals(all_paths, terminals, hoi4_map_data);

   // 4. cut the network into railways at victory points, naval bases and junctions, joining what simply continues
   const std::vector<hoi4::PossiblePath> merged_paths = CutNetworkAtEndpoints(trimmed_paths, terminals, hoi4_states);

   // 5. set railway levels from Vic3 infrastructure
   const std::vector<Railway> railways = GetRailwaysFromPaths(merged_paths);

   // 6. railway ends become supply nodes, except at naval bases
   const std::set<int> endpoints = GetSupplyNodesFromPaths(merged_paths, naval_base_locations);

   return {.railways = railways, .supply_nodes = endpoints};
}