#include "src/vic3_world/wars/civil_wars_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <optional>



namespace
{

// civil wars that have not yet broken out have no uprisen country
constexpr unsigned long long kNoUprisenCountry = 4294967295;

// country references in civil wars may carry extra data in their high bits
constexpr unsigned long long kCountryIdMask = 0xFFFFFF;

}  // namespace


std::map<int, float> vic3::ImportPendingCivilWars(std::istream& input_stream)
{
   std::map<int, float> pending_civil_wars;

   std::optional<int> origin_country;
   unsigned long long uprisen_country = kNoUprisenCountry;
   float progress = 0.0F;

   commonItems::parser civil_war_parser;
   civil_war_parser.registerKeyword("origin_country", [&origin_country](std::istream& input_stream) {
      origin_country = static_cast<int>(commonItems::getULlong(input_stream) & kCountryIdMask);
   });
   civil_war_parser.registerKeyword("uprisen_country", [&uprisen_country](std::istream& input_stream) {
      uprisen_country = commonItems::getULlong(input_stream);
   });
   civil_war_parser.registerKeyword("progress", [&progress](std::istream& input_stream) {
      progress = static_cast<float>(commonItems::getDouble(input_stream));
   });
   civil_war_parser.IgnoreUnregisteredItems();

   commonItems::parser database_parser;
   database_parser.registerRegex(commonItems::integerRegex,
       [&]([[maybe_unused]] const std::string& unused, std::istream& input_stream) {
          const std::string civil_war_string = commonItems::stringOfItem(input_stream).getString();
          if (civil_war_string.find('{') == std::string::npos)
          {
             return;
          }
          std::istringstream civil_war_stream(civil_war_string);

          origin_country.reset();
          uprisen_country = kNoUprisenCountry;
          progress = 0.0F;
          civil_war_parser.parseStream(civil_war_stream);

          if (!origin_country || uprisen_country != kNoUprisenCountry)
          {
             return;
          }
          if (const auto [itr, inserted] = pending_civil_wars.emplace(*origin_country, progress); !inserted)
          {
             itr->second = std::max(itr->second, progress);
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
