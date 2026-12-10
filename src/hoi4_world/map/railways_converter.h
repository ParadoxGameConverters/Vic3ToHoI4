#ifndef SRC_HOI4WORLD_MAP_RAILWAYS_CONVERTER_H
#define SRC_HOI4WORLD_MAP_RAILWAYS_CONVERTER_H



#include <map>
#include <string>
#include <vector>

#include "src/hoi4_world/map/railways.h"
#include "src/hoi4_world/states/hoi4_states.h"
#include "src/mappers/provinces/province_mapper.h"
#include "src/maps/map_data.h"
#include "src/vic3_world/buildings/buildings.h"
#include "src/vic3_world/provinces/vic3_province_definitions.h"
#include "src/vic3_world/states/vic3_state.h"



namespace hoi4
{

// Railways are converted in two steps.
//
// GetBuiltRailwayPaths decides where railways exist. Vic3 ships every road and railway it can draw as spline paths in
// gfx/map/spline_network/spline_network.splnet, but saves do not record which of them are drawn as railways: the game
// works that out while running, from the railway buildings in each state. So a path is kept only if every state it
// runs through has a railway building.
//
// ConvertRailways then lays HoI4 railways along the kept paths:
//  1. Each Vic3 path is followed through the HoI4 provinces its Vic3 provinces map to.
//  2. The provinces railways must connect (terminals) are the victory points, which include capitals, and the naval
//     bases. A terminal that is not on a path gets a short branch to the nearest railway province in its state. If its
//     state has no railway, it stays unconnected.
//  3. Only the parts of the network on the shortest routes between terminals are kept. Branches that lead only to Vic3
//     farms, mines, forests and the like are dropped.
//  4. The network is cut into railways at every terminal and every place where it branches.
//  5. Each railway's level follows the Vic3 infrastructure of the states along it.
//  6. Both ends of each railway become supply nodes, except naval bases, which already supply units in HoI4. So supply
//     nodes end up at victory points, junctions and the ends of lines.
//
// Vic3 province anchors for farms, mines and forests are not terminals: railways reach them only if they lie on the way
// between terminals.

// Keeps the Vic3 spline paths that run only through states with a railway building.
std::vector<std::vector<std::string>> GetBuiltRailwayPaths(
    const std::vector<std::vector<std::string>>& vic3_spline_paths,
    const std::map<int, vic3::State>& vic3_states,
    const vic3::Buildings& vic3_buildings,
    const vic3::ProvinceDefinitions& vic3_province_definitions);

// Lays railways along the given Vic3 paths so that they connect victory points and naval bases, and places supply nodes
// at their ends. See the steps above.
Railways ConvertRailways(const std::vector<std::vector<std::string>>& vic3_spline_paths,
    const mappers::ProvinceMapper& province_mapper,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    const States& hoi4_states);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_MAP_RAILWAYS_CONVERTER_H