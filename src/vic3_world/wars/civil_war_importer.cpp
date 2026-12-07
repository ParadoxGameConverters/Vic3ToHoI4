#include "src/vic3_world/wars/civil_war_importer.h"

#include <external/commonItems/ParserHelpers.h>



namespace
{

// civil wars that have not yet broken out have no uprisen country
constexpr unsigned long long kNoUprisenCountry = 4294967295;

// country references in civil wars may carry extra data in their high bits
constexpr unsigned long long kCountryIdMask = 0xFFFFFF;

}  // namespace


vic3::CivilWarImporter::CivilWarImporter()
{
   civil_war_parser_.registerKeyword("origin_country", [this](std::istream& input) {
      origin_country_ = static_cast<int>(commonItems::getULlong(input) & kCountryIdMask);
   });
   civil_war_parser_.registerKeyword("uprisen_country", [this](std::istream& input) {
      is_pending_ = commonItems::getULlong(input) == kNoUprisenCountry;
   });
   civil_war_parser_.registerKeyword("progress", [this](std::istream& input) {
      progress_ = static_cast<float>(commonItems::getDouble(input));
   });
   civil_war_parser_.IgnoreUnregisteredItems();
}


std::optional<vic3::PendingCivilWar> vic3::CivilWarImporter::ImportCivilWar(std::istream& input)
{
   origin_country_.reset();
   is_pending_ = true;
   progress_ = 0.0F;

   civil_war_parser_.parseStream(input);

   if (!origin_country_ || !is_pending_)
   {
      return std::nullopt;
   }

   return PendingCivilWar{.origin_country = *origin_country_, .progress = progress_};
}
