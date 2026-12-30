#ifndef SRC_HOI4WORLD_POWERBLOCS_HOI4POWERBLOC_H
#define SRC_HOI4WORLD_POWERBLOCS_HOI4POWERBLOC_H



#include <compare>
#include <set>
#include <string>



namespace hoi4
{

// A Vic3 power bloc, held by its leader. HoI4 has no power blocs, so it becomes country flags and a story that lets
// the leader found a faction and invite the members.
struct PowerBloc
{
   std::string name;  // the Vic3 localization key of the bloc's name
   std::string identity;
   std::set<std::string> principles;
   std::set<std::string> members;  // independent members, not the leader

   std::strong_ordering operator<=>(const PowerBloc&) const = default;
};

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_POWERBLOCS_HOI4POWERBLOC_H
