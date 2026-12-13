#include "src/vic3_world/wars/war_support_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <optional>
#include <sstream>
#include <vector>



std::map<int, float> vic3::ImportWarSupport(std::istream& input_stream)
{
   std::map<int, std::vector<float>> war_supports;

   std::optional<int> country;
   std::optional<float> war_support;
   commonItems::parser participant_parser;
   participant_parser.registerKeyword("country", [&country](std::istream& input_stream) {
      country = static_cast<int>(commonItems::getULlong(input_stream));
   });
   participant_parser.registerKeyword("war_support", [&war_support](std::istream& input_stream) {
      war_support = static_cast<float>(commonItems::getDouble(input_stream));
   });
   participant_parser.IgnoreUnregisteredItems();

   std::vector<std::pair<int, float>> participants;

   bool is_dead = false;
   commonItems::parser war_parser;
   war_parser.registerKeyword("war_participants",
       [&participant_parser, &participants, &country, &war_support](std::istream& input_stream) {
          for (const std::string& participant_blob: commonItems::blobList(input_stream).getBlobs())
          {
             country.reset();
             war_support.reset();

             std::stringstream participant_stream;
             participant_stream << participant_blob;
             participant_parser.parseStream(participant_stream);

             if (country && war_support)
             {
                participants.emplace_back(*country, *war_support);
             }
          }
       });
   war_parser.registerKeyword("dead", [&is_dead](std::istream& input_stream) {
      is_dead = commonItems::getString(input_stream) == "yes";
   });
   war_parser.IgnoreUnregisteredItems();

   commonItems::parser database_parser;
   database_parser.registerRegex(commonItems::integerRegex,
       [&war_parser, &participants, &is_dead, &war_supports]([[maybe_unused]] const std::string& unused,
           std::istream& input_stream) {
          const commonItems::stringOfItem war_item(input_stream);
          if (war_item.foundScalar())
          {
             return;
          }
          std::istringstream war_stream(war_item.getString());

          participants.clear();
          is_dead = false;
          war_parser.parseStream(war_stream);
          if (is_dead)
          {
             return;
          }
          for (const auto& [participant, support]: participants)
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
      float total = 0.0F;
      for (const float support: supports)
      {
         total += support;
      }
      average_war_supports.emplace(participant, total / static_cast<float>(supports.size()));
   }

   Log(LogLevel::Info) << fmt::format("\tImported war support for {} countries.", average_war_supports.size());

   return average_war_supports;
}
