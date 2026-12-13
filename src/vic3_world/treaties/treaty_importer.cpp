#include "src/vic3_world/treaties/treaty_importer.h"

#include <external/commonItems/ParserHelpers.h>

#include <cstdint>



namespace
{

constexpr int64_t kNoCountry = 4294967295;

}  // namespace



vic3::TreatyImporter::TreatyImporter()
{
   treaty_parser_.registerKeyword("first_country", [this](std::istream& input_stream) {
      if (const int64_t country = commonItems::getLlong(input_stream); country != kNoCountry)
      {
         first_country_ = static_cast<int>(country);
      }
   });
   treaty_parser_.registerKeyword("second_country", [this](std::istream& input_stream) {
      if (const int64_t country = commonItems::getLlong(input_stream); country != kNoCountry)
      {
         second_country_ = static_cast<int>(country);
      }
   });
   treaty_parser_.registerKeyword("withdrawn_countries", [this](std::istream& input_stream) {
      has_withdrawn_countries_ = !commonItems::getLlongs(input_stream).empty();
   });
   treaty_parser_.IgnoreUnregisteredItems();
}


vic3::Treaty vic3::TreatyImporter::ImportTreaty(std::istream& input_stream)
{
   first_country_.reset();
   second_country_.reset();
   has_withdrawn_countries_ = false;

   treaty_parser_.parseStream(input_stream);

   return Treaty({
       .first_country = first_country_,
       .second_country = second_country_,
       .has_withdrawn_countries = has_withdrawn_countries_,
   });
}
