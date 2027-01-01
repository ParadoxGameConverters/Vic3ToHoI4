#ifndef SRC_HOI4WORLD_STATES_HOMELANDCORES_H
#define SRC_HOI4WORLD_STATES_HOMELANDCORES_H



#include <map>
#include <string>
#include <vector>

#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/hoi4_world/states/hoi4_state.h"



namespace hoi4
{

// True if the country's capital state is a homeland of one of its primary cultures.
// states_by_id: state id -> state
bool HasCapitalInOwnHomeland(const Country& country, const std::map<int, const State*>& states_by_id);

// Total manpower of the states each country owns. Unowned states are ignored. Returns owner tag -> manpower.
std::map<std::string, int> GetOwnedManpower(const std::vector<State>& states);

// For each culture, the claimant is the country with that primary culture that owns the most manpower. Countries whose
// capital is not in a homeland of their own primary cultures (colonial offshoots such as a British Raj with British
// primary culture) are never claimants. Returns culture -> claimant tag.
std::map<std::string, std::string> DetermineHomelandClaimants(const std::map<std::string, Country>& countries,
    const std::vector<State>& states);

// The claimant of a culture gets cores on every state that is a homeland of that culture and is owned by another
// country. Cores on the owner's own states are left as they are.
void AddHomelandCores(const std::map<std::string, Country>& countries, std::vector<State>& states);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_STATES_HOMELANDCORES_H
