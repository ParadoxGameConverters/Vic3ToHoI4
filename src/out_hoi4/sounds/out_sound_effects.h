#ifndef SRC_OUTHOI4_SOUNDS_OUTSOUNDEFFECTS_H
#define SRC_OUTHOI4_SOUNDS_OUTSOUNDEFFECTS_H



#include <filesystem>
#include <vector>

#include "src/hoi4_world/sounds/sound_effect.h"



namespace out
{

void OutputSoundEffects(const std::filesystem::path& output_name, const std::vector<hoi4::SoundEffect>& sound_effects);

}  // namespace out



#endif  // SRC_OUTHOI4_SOUNDS_OUTSOUNDEFFECTS_H
