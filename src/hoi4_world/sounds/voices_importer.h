#ifndef SRC_HOI4WORLD_SOUNDS_VOICESIMPORTER_H
#define SRC_HOI4WORLD_SOUNDS_VOICESIMPORTER_H



#include <filesystem>
#include <map>
#include <string>
#include <vector>



namespace hoi4
{

// voice (such as GER) -> sound effect type (such as infantry_idle) -> sounds
using Voices = std::map<std::string, std::map<std::string, std::vector<std::string>>>;


// The folders HoI4 loads sounds from, those of DLCs included, followed by the converter's own.
std::vector<std::filesystem::path> GetSoundFolders(const std::filesystem::path& hoi4_directory);

// Imports the infantry voice sound effects (such as GER_infantry_idle) defined in the .asset files of the given
// folders.
Voices ImportVoices(const std::vector<std::filesystem::path>& sound_folders);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_SOUNDS_VOICESIMPORTER_H
