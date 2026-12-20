#include "src/hoi4_world/localizations/alliance_localizations_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>



namespace
{

struct FactionNameLink
{
   std::string ideology;
   hoi4::FactionNames faction_names;
};


FactionNameLink ImportFactionNameLink(std::istream& link_stream)
{
   FactionNameLink link;

   commonItems::parser link_parser;
   link_parser.registerKeyword("ideology", [&link](std::istream& input_stream) {
      link.ideology = commonItems::getString(input_stream);
   });
   link_parser.registerRegex(commonItems::catchallRegex,
       [&link](const std::string& language, std::istream& input_stream) {
          link.faction_names.emplace(language, commonItems::getString(input_stream));
       });
   link_parser.parseStream(link_stream);

   return link;
}

}  // namespace


hoi4::AllianceLocalizations hoi4::ImportAllianceLocalizations(const std::filesystem::path& alliance_localizations_file)
{
   AllianceLocalizationsOptions options;

   commonItems::parser file_parser;
   file_parser.registerKeyword("fallback_ideology", [&options](std::istream& input_stream) {
      options.fallback_ideology = commonItems::getString(input_stream);
   });
   file_parser.registerKeyword("link", [&options](std::istream& input_stream) {
      FactionNameLink link = ImportFactionNameLink(input_stream);
      if (link.ideology.empty())
      {
         Log(LogLevel::Warning) << "A faction name in alliance localizations has no ideology.";
         return;
      }
      if (link.faction_names.empty())
      {
         Log(LogLevel::Warning) << fmt::format("A faction name for {} has no localizations.", link.ideology);
         return;
      }
      options.names_by_ideology[link.ideology].push_back(std::move(link.faction_names));
   });
   file_parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

   file_parser.parseFile(alliance_localizations_file);

   return AllianceLocalizations(options);
}
