#ifndef SRC_HOI4WORLD_SOUNDS_SOUNDEFFECT_H
#define SRC_HOI4WORLD_SOUNDS_SOUNDEFFECT_H



#include <string>
#include <vector>



namespace hoi4
{

struct SoundEffect
{
   std::string name;
   std::vector<std::string> sounds;

   bool operator==(const SoundEffect&) const = default;
};

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_SOUNDS_SOUNDEFFECT_H
