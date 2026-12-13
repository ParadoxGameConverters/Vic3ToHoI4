#ifndef SRC_HOI4WORLD_DIPLOMACY_HOI4ALLIANCEFACTIONSCONVERTER_H
#define SRC_HOI4WORLD_DIPLOMACY_HOI4ALLIANCEFACTIONSCONVERTER_H



#include <map>
#include <set>
#include <string>
#include <string_view>
#include <utility>

#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/mappers/country/country_mapper.h"



namespace hoi4
{

// Whether a faction led by a country of the leader's ideology may take in a country of the ally's ideology. These are
// the rules of Vic2ToHoI4, with neutrality in place of absolutism.
[[nodiscard]] bool GovernmentsAllowFaction(std::string_view leader_ideology, std::string_view ally_ideology);


// Puts great powers and their allies into factions at the start: each independent great power not yet in a faction
// leads one with all its independent allies that are not yet in a faction and whose ideology fits its own.
void CreateAllianceFactions(const std::set<std::pair<int, int>>& vic3_alliances,
    const std::set<std::string>& great_powers,
    const mappers::CountryMapper& country_mapper,
    std::map<std::string, Country>& countries);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_DIPLOMACY_HOI4ALLIANCEFACTIONSCONVERTER_H
