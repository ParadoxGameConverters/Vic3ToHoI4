#include "src/vic3_world/wars/civil_wars_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include "src/vic3_world/wars/civil_war_importer.h"



std::map<int, float> vic3::ImportPendingCivilWars(std::istream& input_stream)
{
   std::map<int, float> pending_civil_wars;
   CivilWarImporter civil_war_importer;

   commonItems::parser database_parser;
   database_parser.registerRegex(commonItems::integerRegex,
       [&pending_civil_wars, &civil_war_importer]([[maybe_unused]] const std::string& unused,
           std::istream& input_stream) {
          const std::string civil_war_string = commonItems::stringOfItem(input_stream).getString();
          if (civil_war_string.find('{') == std::string::npos)
          {
             return;
          }
          std::istringstream civil_war_stream(civil_war_string);

          const std::optional<PendingCivilWar> civil_war = civil_war_importer.ImportCivilWar(civil_war_stream);
          if (!civil_war)
          {
             return;
          }
          if (const auto [itr, inserted] = pending_civil_wars.emplace(civil_war->origin_country, civil_war->progress);
              !inserted)
          {
             itr->second = std::max(itr->second, civil_war->progress);
          }
       });
   database_parser.IgnoreUnregisteredItems();

   commonItems::parser civil_wars_parser;
   civil_wars_parser.registerKeyword("database", [&pending_civil_wars, &database_parser](std::istream& input_stream) {
      pending_civil_wars.clear();
      database_parser.parseStream(input_stream);
   });
   civil_wars_parser.IgnoreUnregisteredItems();
   civil_wars_parser.parseStream(input_stream);

   Log(LogLevel::Info) << fmt::format("\tImported {} countries with pending civil wars.", pending_civil_wars.size());

   return pending_civil_wars;
}
