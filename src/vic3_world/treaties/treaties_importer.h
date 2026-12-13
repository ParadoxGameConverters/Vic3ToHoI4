#ifndef SRC_VIC3WORLD_TREATIES_TREATIESIMPORTER_H
#define SRC_VIC3WORLD_TREATIES_TREATIESIMPORTER_H



#include <istream>
#include <map>

#include "src/vic3_world/treaties/treaty.h"



namespace vic3
{

// Imports the save's treaty_manager, keyed by treaty id.
std::map<int, Treaty> ImportTreaties(std::istream& input_stream);

}  // namespace vic3



#endif  // SRC_VIC3WORLD_TREATIES_TREATIESIMPORTER_H
