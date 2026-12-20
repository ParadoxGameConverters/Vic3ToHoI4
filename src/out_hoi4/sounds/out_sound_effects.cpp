#include "src/out_hoi4/sounds/out_sound_effects.h"

#include <external/commonItems/OSCompatibilityLayer.h>
#include <external/fmt/include/fmt/format.h>

#include <fstream>



void out::OutputSoundEffects(const std::filesystem::path& output_name,
    const std::vector<hoi4::SoundEffect>& sound_effects)
{
   if (sound_effects.empty())
   {
      return;
   }

   const std::filesystem::path sound_folder = "output" / output_name / "sound";
   if (!commonItems::DoesFolderExist(sound_folder) && !std::filesystem::create_directories(sound_folder))
   {
      throw std::runtime_error(fmt::format("Could not create {}", sound_folder.string()));
   }

   const std::filesystem::path sound_effects_file_name = sound_folder / "converter_voices.asset";
   std::ofstream sound_effects_file(sound_effects_file_name);
   if (!sound_effects_file.is_open())
   {
      throw std::runtime_error(fmt::format("Could not create {}", sound_effects_file_name.string()));
   }

   sound_effects_file << "category = {\n";
   sound_effects_file << "\tname = \"Voices\"\n";
   sound_effects_file << "\tsoundeffects = {\n";
   for (const hoi4::SoundEffect& sound_effect: sound_effects)
   {
      sound_effects_file << fmt::format("\t\t{}\n", sound_effect.name);
   }
   sound_effects_file << "\t}\n";
   sound_effects_file << "}\n";

   for (const hoi4::SoundEffect& sound_effect: sound_effects)
   {
      sound_effects_file << "\n";
      sound_effects_file << "soundeffect = {\n";
      sound_effects_file << fmt::format("\tname = {}\n", sound_effect.name);
      sound_effects_file << "\tsounds = {\n";
      for (const std::string& sound: sound_effect.sounds)
      {
         sound_effects_file << fmt::format("\t\tsound = {}\n", sound);
      }
      sound_effects_file << "\t}\n";
      sound_effects_file << "\tmax_audible = 1\n";
      sound_effects_file << "\tmax_audible_behaviour = fail\n";
      sound_effects_file << "\tvolume = 0.45\n";
      sound_effects_file << "\tvolume_random_offset = { 0.0 -0.15 }\n";
      sound_effects_file << "\tplaybackrate_random_offset = { 0.0 -0.15 }\n";
      sound_effects_file << "}\n";
   }
}
