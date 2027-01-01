#ifndef SRC_VIC3WORLD_PROVINCES_SPLINENETWORKIMPORTER_H
#define SRC_VIC3WORLD_PROVINCES_SPLINENETWORKIMPORTER_H



#include <external/commonItems/ModLoader/ModFilesystem.h>

#include <vector>

#include "src/vic3_world/states/state_region.h"



namespace vic3
{

// Vic3 draws its roads and railways along the paths in gfx/map/spline_network/spline_network.splnet. Each path runs
// between two anchors (a state's significant provinces, or a junction on a state border). This returns each path as
// the provinces it passes through, in order.
[[nodiscard]] std::vector<std::vector<ProvinceId>> ImportSplineNetwork(const commonItems::ModFilesystem& filesystem);

}  // namespace vic3



#endif  // SRC_VIC3WORLD_PROVINCES_SPLINENETWORKIMPORTER_H
