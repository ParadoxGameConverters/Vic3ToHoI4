#ifndef SRC_VIC3WORLD_POWERBLOCS_POWERBLOCSIMPORTER_H
#define SRC_VIC3WORLD_POWERBLOCS_POWERBLOCSIMPORTER_H



#include <istream>
#include <map>

#include "src/vic3_world/power_blocs/power_bloc.h"



namespace vic3
{

std::map<int, PowerBloc> ImportPowerBlocs(std::istream& input_stream);

}  // namespace vic3



#endif  // SRC_VIC3WORLD_POWERBLOCS_POWERBLOCSIMPORTER_H
