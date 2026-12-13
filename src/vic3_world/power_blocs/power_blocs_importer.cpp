#include "src/vic3_world/power_blocs/power_blocs_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include "src/vic3_world/power_blocs/power_bloc_importer.h"



std::map<int, vic3::PowerBloc> vic3::ImportPowerBlocs(std::istream& input_stream)
{
   std::map<int, PowerBloc> power_blocs;
   PowerBlocImporter power_bloc_importer;

   commonItems::parser database_parser;
   database_parser.registerRegex(commonItems::integerRegex,
       [&power_bloc_importer, &power_blocs](const std::string& number_string, std::istream& input_stream) {
          const int id = std::stoi(number_string);
          const std::string power_bloc_string = commonItems::stringOfItem(input_stream).getString();
          if (power_bloc_string.find('{') == std::string::npos)
          {
             return;
          }
          std::istringstream power_bloc_stream(power_bloc_string);

          power_blocs.emplace(id, power_bloc_importer.ImportPowerBloc(id, power_bloc_stream));
       });
   database_parser.IgnoreUnregisteredItems();

   commonItems::parser power_bloc_manager_parser;
   power_bloc_manager_parser.registerKeyword("database", [&power_blocs, &database_parser](std::istream& input_stream) {
      power_blocs.clear();
      database_parser.parseStream(input_stream);
   });
   power_bloc_manager_parser.IgnoreUnregisteredItems();
   power_bloc_manager_parser.parseStream(input_stream);

   Log(LogLevel::Info) << fmt::format("\tImported {} power blocs.", power_blocs.size());

   return power_blocs;
}
