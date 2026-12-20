#include "src/mappers/culture/culture_voices_mapper_importer.h"

#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <algorithm>
#include <iterator>
#include <utility>



namespace
{

void AddVoices(const std::vector<std::string>& new_voices, std::vector<std::string>& voices)
{
   std::ranges::copy_if(new_voices, std::back_inserter(voices), [&voices](const std::string& voice) {
      return std::ranges::find(voices, voice) == voices.end();
   });
}

}  // namespace



mappers::CultureVoicesMapper mappers::ImportCultureVoicesMapper(const std::filesystem::path& mapping_file)
{
   std::map<std::string, std::vector<std::string>> cultures_to_voices;
   std::map<std::string, std::vector<std::string>> languages_to_voices;
   int num_links = 0;

   std::vector<std::string> link_voices;
   std::vector<std::string> link_cultures;
   std::vector<std::string> link_languages;

   commonItems::parser mapping_parser;
   mapping_parser.registerKeyword("cultures", [&link_cultures](std::istream& input_stream) {
      link_cultures = commonItems::getStrings(input_stream);
   });
   mapping_parser.registerKeyword("languages", [&link_languages](std::istream& input_stream) {
      link_languages = commonItems::getStrings(input_stream);
   });
   mapping_parser.registerKeyword("voices", [&link_voices](std::istream& input_stream) {
      link_voices = commonItems::getStrings(input_stream);
   });
   mapping_parser.IgnoreUnregisteredItems();

   commonItems::parser file_parser;
   file_parser.registerKeyword("link",
       [&cultures_to_voices,
           &languages_to_voices,
           &num_links,
           &link_voices,
           &link_cultures,
           &link_languages,
           &mapping_parser](std::istream& input_stream) {
          mapping_parser.parseStream(input_stream);
          const std::vector<std::string> voices = std::exchange(link_voices, {});
          const std::vector<std::string> cultures = std::exchange(link_cultures, {});
          const std::vector<std::string> languages = std::exchange(link_languages, {});
          if (voices.empty())
          {
             return;
          }

          for (const std::string& culture: cultures)
          {
             AddVoices(voices, cultures_to_voices[culture]);
          }
          for (const std::string& language: languages)
          {
             AddVoices(voices, languages_to_voices[language]);
          }
          ++num_links;
       });
   file_parser.IgnoreUnregisteredItems();
   file_parser.parseFile(mapping_file);

   Log(LogLevel::Info) << fmt::format("\tImported {} culture voices mappings.", num_links);
   return {cultures_to_voices, languages_to_voices};
}
