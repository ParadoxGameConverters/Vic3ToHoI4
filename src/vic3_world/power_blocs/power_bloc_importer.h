#ifndef SRC_VIC3WORLD_POWERBLOCS_POWERBLOCIMPORTER_H
#define SRC_VIC3WORLD_POWERBLOCS_POWERBLOCIMPORTER_H



#include <external/commonItems/Parser.h>

#include <istream>

#include "src/vic3_world/power_blocs/power_bloc.h"



namespace vic3
{

class PowerBlocImporter
{
  public:
   PowerBlocImporter();

   [[nodiscard]] PowerBloc ImportPowerBloc(int id, std::istream& input_stream);

  private:
   commonItems::parser power_bloc_parser_;
   commonItems::parser name_parser_;
   commonItems::parser inner_name_parser_;

   PowerBlocOptions options_;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_POWERBLOCS_POWERBLOCIMPORTER_H
