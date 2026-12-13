#include "src/hoi4_world/sounds/voices_importer.h"

#include <external/commonItems/Log.h>
#include <external/commonItems/OSCompatibilityLayer.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <regex>
#include <utility>



namespace
{

// Infantry voice sound effects, such as GER_infantry_idle: the voice, then the sound effect type.
const std::regex& GetVoiceSoundEffectRegex()
{
   static const std::regex kVoiceSoundEffectRegex(
       "(.+)_(infantry_(idle|neutral_combat|positive_combat|retreat|move_out))");
   return kVoiceSoundEffectRegex;
}

}  // namespace



std::vector<std::filesystem::path> hoi4::GetSoundFolders(const std::filesystem::path& hoi4_directory)
{
   std::vector<std::filesystem::path> sound_folders{hoi4_directory / "sound"};
   for (const std::string dlc_folder: {"integrated_dlc", "dlc"})
   {
      for (const std::filesystem::path& dlc: commonItems::GetAllSubfolders(hoi4_directory / dlc_folder))
      {
         sound_folders.push_back(hoi4_directory / dlc_folder / dlc / "sound");
      }
   }
   sound_folders.emplace_back("blank_mod/sound");

   return sound_folders;
}


hoi4::Voices hoi4::ImportVoices(const std::vector<std::filesystem::path>& sound_folders)
{
   Voices voices;

   std::string name;
   std::vector<std::string> sounds;

   commonItems::parser sounds_parser;
   sounds_parser.registerKeyword("sound", [&sounds](std::istream& input_stream) {
      sounds.push_back(commonItems::getString(input_stream));
   });
   sounds_parser.IgnoreUnregisteredItems();

   commonItems::parser sound_effect_parser;
   sound_effect_parser.registerKeyword("name", [&name](std::istream& input_stream) {
      name = commonItems::getString(input_stream);
   });
   sound_effect_parser.registerKeyword("sounds", [&sounds_parser](std::istream& input_stream) {
      sounds_parser.parseStream(input_stream);
   });
   sound_effect_parser.IgnoreUnregisteredItems();

   commonItems::parser file_parser;
   file_parser.registerKeyword("soundeffect", [&](std::istream& input_stream) {
      sound_effect_parser.parseStream(input_stream);
      const std::string sound_effect_name = std::exchange(name, {});
      std::vector<std::string> sound_effect_sounds = std::exchange(sounds, {});

      if (std::smatch match;
          std::regex_match(sound_effect_name, match, GetVoiceSoundEffectRegex()) && !sound_effect_sounds.empty())
      {
         voices[match[1].str()][match[2].str()] = std::move(sound_effect_sounds);
      }
   });
   file_parser.IgnoreUnregisteredItems();

   for (const std::filesystem::path& sound_folder: sound_folders)
   {
      for (const std::filesystem::path& file: commonItems::GetAllFilesInFolder(sound_folder))
      {
         if (file.extension() == ".asset")
         {
            file_parser.parseFile(sound_folder / file);
         }
      }
   }

   Log(LogLevel::Info) << fmt::format("\tImported {} voices.", voices.size());
   return voices;
}
