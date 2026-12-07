#ifndef SRC_HOI4WORLD_MAP_RAILWAYS_CONVERTER_H
#define SRC_HOI4WORLD_MAP_RAILWAYS_CONVERTER_H



#include <string>
#include <vector>

#include "src/hoi4_world/map/railways.h"
#include "src/hoi4_world/states/hoi4_states.h"
#include "src/mappers/provinces/province_mapper.h"
#include "src/maps/map_data.h"



namespace hoi4
{

// Railways follow the paths Vic3 draws its own roads and railways along.
Railways ConvertRailways(const std::vector<std::vector<std::string>>& vic3_spline_paths,
    const mappers::ProvinceMapper& province_mapper,
    const maps::MapData& hoi4_map_data,
    const maps::ProvinceDefinitions& hoi4_province_definitions,
    const States& hoi4_states);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_MAP_RAILWAYS_CONVERTER_H