#ifndef SRC_HOI4WORLD_LOCALIZATIONS_ALLIANCELOCALIZATIONS_H
#define SRC_HOI4WORLD_LOCALIZATIONS_ALLIANCELOCALIZATIONS_H



#include <external/commonItems/Localization/LocalizationBlock.h>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "src/hoi4_world/countries/hoi4_country.h"



namespace hoi4
{

// The name of one kind of faction, by language.
using FactionNames = std::map<std::string, std::string>;


struct AllianceLocalizationsOptions
{
   std::map<std::string, std::vector<FactionNames>> names_by_ideology;
   std::string fallback_ideology;
};


// The names of factions that great powers lead at the start, from configurables/alliance_localizations.txt.
class AllianceLocalizations
{
  public:
   explicit AllianceLocalizations(AllianceLocalizationsOptions options):
       names_by_ideology_(std::move(options.names_by_ideology)),
       fallback_ideology_(std::move(options.fallback_ideology))
   {
   }

   [[nodiscard]] const std::map<std::string, std::vector<FactionNames>>& GetNamesByIdeology() const
   {
      return names_by_ideology_;
   }
   [[nodiscard]] const std::string& GetFallbackIdeology() const { return fallback_ideology_; }

   // Picks one faction name for the leader's ideology, or of the fallback ideology. The pick depends only on the
   // leader's tag, so it is the same in every conversion. Names whose english version is in used_names are skipped
   // while unused ones remain, so factions don't share a name.
   [[nodiscard]] std::optional<FactionNames> PickFactionNames(const Country& leader,
       const std::set<std::string>& used_names) const;

   // The faction name in every language it has. Languages without one fall back to english.
   [[nodiscard]] static commonItems::LocalizationBlock BuildFactionNameBlock(const std::string& key,
       const FactionNames& faction_names);

   bool operator==(const AllianceLocalizations&) const = default;

  private:
   std::map<std::string, std::vector<FactionNames>> names_by_ideology_;
   std::string fallback_ideology_;
};

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_LOCALIZATIONS_ALLIANCELOCALIZATIONS_H
