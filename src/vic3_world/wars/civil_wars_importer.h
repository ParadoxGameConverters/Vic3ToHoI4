#ifndef SRC_VIC3WORLD_WARS_CIVILWARSIMPORTER_H
#define SRC_VIC3WORLD_WARS_CIVILWARSIMPORTER_H



#include <istream>
#include <map>



namespace vic3
{

// Returns, for each country, the progress (0 to 1) of its most advanced civil war that has not yet broken out
std::map<int, float> ImportPendingCivilWars(std::istream& input_stream);

}  // namespace vic3



#endif  // SRC_VIC3WORLD_WARS_CIVILWARSIMPORTER_H
