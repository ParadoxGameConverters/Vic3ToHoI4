#include "src/vic3_world/treaties/treaties_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <sstream>

#include "src/vic3_world/treaties/treaty_importer.h"



std::map<int, vic3::Treaty> vic3::ImportTreaties(std::istream& input_stream)
{
   std::map<int, Treaty> treaties;
   TreatyImporter treaty_importer;

   commonItems::parser database_parser;
   database_parser.registerRegex(commonItems::integerRegex,
       [&treaty_importer, &treaties](const std::string& number_string, std::istream& input_stream) {
          const int id = std::stoi(number_string);
          const std::string treaty_string = commonItems::stringOfItem(input_stream).getString();
          if (treaty_string.find('{') == std::string::npos)
          {
             return;
          }
          std::istringstream treaty_stream(treaty_string);

          treaties.emplace(id, treaty_importer.ImportTreaty(treaty_stream));
       });
   database_parser.IgnoreUnregisteredItems();

   commonItems::parser treaties_parser;
   treaties_parser.registerKeyword("database", [&treaties, &database_parser](std::istream& input_stream) {
      treaties.clear();
      database_parser.parseStream(input_stream);
   });
   treaties_parser.IgnoreUnregisteredItems();
   treaties_parser.parseStream(input_stream);

   Log(LogLevel::Info) << fmt::format("\tImported {} treaties.", treaties.size());

   return treaties;
}
