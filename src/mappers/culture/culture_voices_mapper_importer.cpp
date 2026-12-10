#include "src/mappers/culture/culture_voices_mapper_importer.h"

#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>



mappers::CultureVoicesMapper mappers::ImportCultureVoicesMapper(const std::filesystem::path& mapping_file)
{
   std::vector<CultureVoicesMapping> mappings;
   CultureVoicesMapping mapping;

   commonItems::parser mapping_parser;
   mapping_parser.registerKeyword("cultures", [&mapping](std::istream& input_stream) {
      for (const std::string& culture: commonItems::getStrings(input_stream))
      {
         mapping.cultures.insert(culture);
      }
   });
   mapping_parser.registerKeyword("languages", [&mapping](std::istream& input_stream) {
      for (const std::string& language: commonItems::getStrings(input_stream))
      {
         mapping.languages.insert(language);
      }
   });
   mapping_parser.registerKeyword("voices", [&mapping](std::istream& input_stream) {
      mapping.voices = commonItems::getStrings(input_stream);
   });
   mapping_parser.IgnoreUnregisteredItems();

   commonItems::parser file_parser;
   file_parser.registerKeyword("link", [&mappings, &mapping, &mapping_parser](std::istream& input_stream) {
      mapping = CultureVoicesMapping();
      mapping_parser.parseStream(input_stream);
      mappings.push_back(mapping);
   });
   file_parser.IgnoreUnregisteredItems();
   file_parser.parseFile(mapping_file);

   Log(LogLevel::Info) << fmt::format("\tImported {} culture voices mappings.", mappings.size());
   return CultureVoicesMapper(mappings);
}
