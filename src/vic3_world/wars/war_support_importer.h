#ifndef SRC_VIC3WORLD_WARS_WARSUPPORTIMPORTER_H
#define SRC_VIC3WORLD_WARS_WARSUPPORTIMPORTER_H



#include <istream>
#include <map>



namespace vic3
{

// Reads the war_manager block. Returns country number -> average war support (-100 to 100) over the wars it is
// fighting. Wars that have ended are skipped.
std::map<int, float> ImportWarSupport(std::istream& input_stream);

}  // namespace vic3



#endif  // SRC_VIC3WORLD_WARS_WARSUPPORTIMPORTER_H
