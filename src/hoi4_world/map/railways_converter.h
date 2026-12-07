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

// Saves do not record which paths Vic3 draws railways along: the game draws them through every state with a railway.
// Keeps the paths that run only through such states.
std::vector<std::vector<std::string>> GetBuiltRailwayPaths(
    const std::vector<std::vector<std::string>>& vic3_spline_paths,
    const std::map<int, vic3::State>& vic3_states,
    const vic3::Buildings& vic3_buildings,
    const vic3::ProvinceDefinitions& vic3_province_definitions);

// Railways follow the paths Vic3 draws its own roads and railways along.
Railways ConvertRailways(const std::vector<std::vector<std::string>>& vic3_spline_paths,
    const mappers::ProvinceMapper& province_mapper,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    const States& hoi4_states);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_MAP_RAILWAYS_CONVERTER_H