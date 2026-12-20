#include "src/vic3_world/wars/war_support_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <numeric>
#include <sstream>
#include <vector>

#include "src/vic3_world/wars/war_participants_importer.h"



std::map<int, float> vic3::ImportWarSupport(std::istream& input_stream)
{
   std::map<int, std::vector<float>> war_supports;
   WarParticipantsImporter war_participants_importer;

   commonItems::parser database_parser;
   database_parser.registerRegex(commonItems::integerRegex,
       [&war_participants_importer, &war_supports]([[maybe_unused]] const std::string& unused,
           std::istream& input_stream) {
          const commonItems::stringOfItem war_item(input_stream);
          if (war_item.foundScalar())
          {
             return;
          }
          std::istringstream war_stream(war_item.getString());

          const std::optional<std::vector<std::pair<int, float>>> participants =
              war_participants_importer.ImportWarParticipants(war_stream);
          if (!participants)
          {
             return;
          }
          for (const auto& [participant, support]: *participants)
          {
             war_supports[participant].push_back(support);
          }
       });
   database_parser.IgnoreUnregisteredItems();

   commonItems::parser war_manager_parser;
   war_manager_parser.registerKeyword("database", [&database_parser](std::istream& input_stream) {
      database_parser.parseStream(input_stream);
   });
   war_manager_parser.IgnoreUnregisteredItems();
   war_manager_parser.parseStream(input_stream);

   std::map<int, float> average_war_supports;
   for (const auto& [participant, supports]: war_supports)
   {
      const float total = std::accumulate(supports.begin(), supports.end(), 0.0F);
      average_war_supports.emplace(participant, total / static_cast<float>(supports.size()));
   }

   Log(LogLevel::Info) << fmt::format("\tImported war support for {} countries.", average_war_supports.size());

   return average_war_supports;
}
