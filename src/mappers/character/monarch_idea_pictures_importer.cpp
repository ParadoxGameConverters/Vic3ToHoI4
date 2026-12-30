#include "src/mappers/character/monarch_idea_pictures_importer.h"

#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>



mappers::MonarchIdeaPicturesMap mappers::ImportMonarchIdeaPictures(const std::filesystem::path& mapping_file)
{
   MonarchIdeaPicturesMap pictures;

   std::string graphical_culture;
   MonarchIdeaPictures link_pictures;

   commonItems::parser link_parser;
   link_parser.registerKeyword("graphical_culture", [&graphical_culture](std::istream& input_stream) {
      graphical_culture = commonItems::getString(input_stream);
   });
   link_parser.registerKeyword("male", [&link_pictures](std::istream& input_stream) {
      link_pictures.male = commonItems::getString(input_stream);
   });
   link_parser.registerKeyword("female", [&link_pictures](std::istream& input_stream) {
      link_pictures.female = commonItems::getString(input_stream);
   });
   link_parser.IgnoreAndLogUnregisteredItems();

   commonItems::parser file_parser;
   file_parser.registerKeyword("link",
       [&link_parser, &graphical_culture, &link_pictures, &pictures](std::istream& input_stream) {
          graphical_culture.clear();
          link_pictures = {};
          link_parser.parseStream(input_stream);
          pictures.emplace(graphical_culture, link_pictures);
       });
   file_parser.IgnoreAndLogUnregisteredItems();

   file_parser.parseFile(mapping_file);

   return pictures;
}



std::string mappers::GetMonarchIdeaPicture(const MonarchIdeaPicturesMap& monarch_idea_pictures,
    const std::string& graphical_culture,
    bool is_female)
{
   auto pictures = monarch_idea_pictures.find(graphical_culture);
   if (pictures == monarch_idea_pictures.end())
   {
      pictures = monarch_idea_pictures.find("western_european_gfx");
   }
   if (pictures == monarch_idea_pictures.end())
   {
      return is_female ? "generic_political_advisor_female_europe" : "generic_political_advisor_europe_2";
   }
   return is_female ? pictures->second.female : pictures->second.male;
}
