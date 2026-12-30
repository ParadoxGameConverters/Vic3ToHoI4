#include "src/vic3_world/countries/country_definitions_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <filesystem>

#include "src/support/database_entries.h"



using std::filesystem::path;



std::map<std::string, commonItems::Color> vic3::ImportCountryColorDefinitions(
    const commonItems::ModFilesystem& mod_filesystem)
{
   std::map<std::string, commonItems::Color> color_definitions;

   commonItems::parser country_definitions_parser;
   commonItems::parser country_definition_parser;
   commonItems::Color::Factory color_factory;

   std::string current_tag;
   country_definitions_parser.registerRegex(commonItems::catchallRegex,
       [&current_tag, &country_definition_parser](const std::string& tag, std::istream& input_stream) {
          current_tag = tag;
          country_definition_parser.parseStream(input_stream);
       });

   country_definition_parser.registerKeyword("color",
       [color_factory, &current_tag, &color_definitions](std::istream& input_stream) {
          try
          {
             commonItems::Color color = color_factory.getColor(input_stream);
             AddDatabaseEntry(color_definitions, current_tag, color);
          }
          catch (...)
          {
             Log(LogLevel::Warning) << fmt::format("Could not parse color for country {}", current_tag);
          }
       });
   country_definition_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

   for (const path& definition_filename: mod_filesystem.GetAllFilesInFolder("common/country_definitions/"))
   {
      if (definition_filename.extension() == ".txt")
      {
         country_definitions_parser.parseFile(definition_filename);
      }
   }

   return color_definitions;
}
