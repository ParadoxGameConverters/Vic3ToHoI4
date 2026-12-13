#include "src/hoi4_world/localizations/alliance_localizations_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>



hoi4::AllianceLocalizations hoi4::ImportAllianceLocalizations(const std::filesystem::path& alliance_localizations_file)
{
   AllianceLocalizationsOptions options;
   std::string ideology;
   FactionNames faction_names;

   commonItems::parser link_parser;
   link_parser.registerKeyword("ideology", [&ideology](std::istream& input_stream) {
      ideology = commonItems::getString(input_stream);
   });
   link_parser.registerRegex(commonItems::catchallRegex,
       [&faction_names](const std::string& language, std::istream& input_stream) {
          faction_names.emplace(language, commonItems::getString(input_stream));
       });

   commonItems::parser file_parser;
   file_parser.registerKeyword("noun_first", [&options](std::istream& input_stream) {
      for (const std::string& language: commonItems::getStrings(input_stream))
      {
         options.noun_first_languages.insert(language);
      }
   });
   file_parser.registerKeyword("no_space", [&options](std::istream& input_stream) {
      for (const std::string& language: commonItems::getStrings(input_stream))
      {
         options.no_space_languages.insert(language);
      }
   });
   file_parser.registerKeyword("fallback_ideology", [&options](std::istream& input_stream) {
      options.fallback_ideology = commonItems::getString(input_stream);
   });
   file_parser.registerKeyword("link", [&options, &link_parser, &ideology, &faction_names](std::istream& input_stream) {
      ideology.clear();
      faction_names.clear();
      link_parser.parseStream(input_stream);
      if (ideology.empty())
      {
         Log(LogLevel::Warning) << "A faction name in alliance localizations has no ideology.";
         return;
      }
      if (faction_names.empty())
      {
         Log(LogLevel::Warning) << fmt::format("A faction name for {} has no localizations.", ideology);
         return;
      }
      options.names_by_ideology[ideology].push_back(faction_names);
   });
   file_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

   file_parser.parseFile(alliance_localizations_file);

   return AllianceLocalizations(options);
}
