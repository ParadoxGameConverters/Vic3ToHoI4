#ifndef SRC_HOI4WORLD_COUNTRIES_WARSUPPORTCONVERTER_H
#define SRC_HOI4WORLD_COUNTRIES_WARSUPPORTCONVERTER_H



#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/hoi4_world/states/hoi4_state.h"
#include "src/vic3_world/characters/vic3_character.h"
#include "src/vic3_world/countries/vic3_country.h"
#include "src/vic3_world/interest_groups/interest_group.h"



namespace hoi4
{

// Democracies start low and fascists high, as in the vanilla 1936 start.
[[nodiscard]] float GetIdeologyWarSupport(std::string_view ideology);

// The clout of the armed forces interest group, capped at 0.15.
[[nodiscard]] float GetArmedForcesWarSupport(const vic3::Country& country,
    const std::map<int, vic3::InterestGroup>& igs);

// Half the clout of interest groups led by jingoists, less half the clout of those led by pacifists.
[[nodiscard]] float GetLeaderWarSupport(const vic3::Country& country,
    const std::map<int, vic3::InterestGroup>& igs,
    const std::map<int, vic3::Character>& characters);

// Mass conscription raises war support, a national militia lowers it.
[[nodiscard]] float GetArmyLawWarSupport(const std::set<std::string>& active_laws);

// A small bonus or malus (at most 0.1 either way) for countries at war, from their Vic3 war support.
[[nodiscard]] float GetWarWarSupport(const vic3::Country& country);

// Rounds to 0.05 and keeps between 0 and 1.
[[nodiscard]] float RoundWarSupport(float war_support);

// War support from Vic3 politics, before revanchism. Never below what the converted laws need: 0.25 for partial
// economic mobilisation (fascists) and 0.10 for limited conscription (mass conscription).
[[nodiscard]] float ConvertWarSupport(const vic3::Country& country,
    std::string_view ideology,
    const std::map<int, vic3::InterestGroup>& igs,
    const std::map<int, vic3::Character>& characters);

// 0.2 times the share of the manpower in the country's core states that other countries own.
[[nodiscard]] float GetRevanchismWarSupport(const std::string& tag, const std::vector<State>& states);

// Adds revanchism to the war support of every country. Needs the final cores.
void AddRevanchism(std::map<std::string, Country>& countries, const std::vector<State>& states);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_COUNTRIES_WARSUPPORTCONVERTER_H
