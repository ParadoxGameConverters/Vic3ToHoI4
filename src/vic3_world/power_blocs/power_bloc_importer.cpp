#include "src/vic3_world/power_blocs/power_bloc_importer.h"

#include <external/commonItems/ParserHelpers.h>



vic3::PowerBlocImporter::PowerBlocImporter()
{
   inner_name_parser_.registerKeyword("localized_name", [this](std::istream& input_stream) {
      options_.name = commonItems::getString(input_stream);
   });
   inner_name_parser_.registerKeyword("power_bloc_name", [this](std::istream& input_stream) {
      options_.name = commonItems::getString(input_stream);
   });
   inner_name_parser_.IgnoreUnregisteredItems();

   name_parser_.registerKeyword("name", [this](std::istream& input_stream) {
      inner_name_parser_.parseStream(input_stream);
   });
   name_parser_.IgnoreUnregisteredItems();

   power_bloc_parser_.registerKeyword("name", [this](std::istream& input_stream) {
      name_parser_.parseStream(input_stream);
   });
   power_bloc_parser_.registerKeyword("status", [this](std::istream& input_stream) {
      options_.is_active = commonItems::getString(input_stream) != "inactive";
   });
   power_bloc_parser_.registerKeyword("identity", [this](std::istream& input_stream) {
      options_.identity = commonItems::getString(input_stream);
   });
   power_bloc_parser_.registerKeyword("principles", [this](std::istream& input_stream) {
      for (const std::string& principle: commonItems::getStrings(input_stream))
      {
         options_.principles.insert(principle);
      }
   });
   power_bloc_parser_.registerKeyword("leader", [this](std::istream& input_stream) {
      const int64_t leader = commonItems::getLlong(input_stream);
      if (leader == 4294967295)
      {
         options_.leader.reset();
      }
      else
      {
         options_.leader = static_cast<int>(leader);
      }
   });
   power_bloc_parser_.IgnoreUnregisteredItems();
}


vic3::PowerBloc vic3::PowerBlocImporter::ImportPowerBloc(const int id, std::istream& input_stream)
{
   options_ = {};
   options_.id = id;

   power_bloc_parser_.parseStream(input_stream);

   return PowerBloc(options_);
}
