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


struct PendingCivilWar
{
   int origin_country = 0;
   float progress = 0.0F;
};


class CivilWarImporter
{
  public:
   CivilWarImporter()
   {
      civil_war_parser_.registerKeyword("origin_country", [this](std::istream& input_stream) {
         origin_country_ = static_cast<int>(commonItems::getULlong(input_stream) & kCountryIdMask);
      });
      civil_war_parser_.registerKeyword("uprisen_country", [this](std::istream& input_stream) {
         is_pending_ = commonItems::getULlong(input_stream) == kNoUprisenCountry;
      });
      civil_war_parser_.registerKeyword("progress", [this](std::istream& input_stream) {
         progress_ = static_cast<float>(commonItems::getDouble(input_stream));
      });
      civil_war_parser_.IgnoreUnregisteredItems();
   }

   // Returns the civil war if it has not yet broken out
   std::optional<PendingCivilWar> ImportCivilWar(std::istream& input_stream)
   {
      origin_country_.reset();
      is_pending_ = true;
      progress_ = 0.0F;
      civil_war_parser_.parseStream(input_stream);

      if (!origin_country_ || !is_pending_)
      {
         return std::nullopt;
      }
      return PendingCivilWar{.origin_country = *origin_country_, .progress = progress_};
   }

  private:
   commonItems::parser civil_war_parser_;

   std::optional<int> origin_country_;
   bool is_pending_ = true;
   float progress_ = 0.0F;
};

}  // namespace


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
