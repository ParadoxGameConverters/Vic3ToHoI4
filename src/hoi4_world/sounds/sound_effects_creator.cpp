#include "src/hoi4_world/sounds/sound_effects_creator.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>

#include <algorithm>
#include <array>
#include <iterator>



namespace
{

constexpr std::array kSoundEffectTypes{
    "infantry_idle",
    "infantry_neutral_combat",
    "infantry_positive_combat",
    "infantry_retreat",
    "infantry_move_out",
};

}  // namespace



std::vector<hoi4::SoundEffect> hoi4::CreateSoundEffects(const std::map<std::string, Country>& countries,
    const std::map<std::string, vic3::CultureDefinition>& cultures,
    const mappers::CultureVoicesMapper& culture_voices_mapper,
    const Voices& voices)
{
   std::vector<SoundEffect> sound_effects;

   int voiced_countries = 0;
   for (const auto& [tag, country]: countries)
   {
      // HoI4 already voices this tag, and a second definition would be rejected.
      if (voices.contains(tag))
      {
         continue;
      }

      const std::vector<std::string> country_voices =
          culture_voices_mapper.GetVoices(country.GetPrimaryCultures(), cultures);
      bool voiced = false;
      for (const std::string type: kSoundEffectTypes)
      {
         std::vector<std::string> sounds;
         for (const std::string& voice: country_voices)
         {
            const auto voice_itr = voices.find(voice);
            if (voice_itr == voices.end())
            {
               continue;
            }
            const auto type_itr = voice_itr->second.find(type);
            if (type_itr == voice_itr->second.end())
            {
               continue;
            }
            std::ranges::copy_if(type_itr->second, std::back_inserter(sounds), [&sounds](const std::string& sound) {
               return std::ranges::find(sounds, sound) == sounds.end();
            });
         }

         if (!sounds.empty())
         {
            sound_effects.push_back({.name = fmt::format("{}_{}", tag, type), .sounds = sounds});
            voiced = true;
         }
      }
      if (voiced)
      {
         ++voiced_countries;
      }
   }

   Log(LogLevel::Info) << fmt::format("\tGave voices to {} countries.", voiced_countries);
   return sound_effects;
}
