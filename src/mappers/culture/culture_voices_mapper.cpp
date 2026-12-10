#include "src/mappers/culture/culture_voices_mapper.h"

#include <algorithm>
#include <iterator>



std::vector<std::string> mappers::CultureVoicesMapper::GetVoices(const std::set<std::string>& primary_cultures,
    const std::map<std::string, vic3::CultureDefinition>& cultures) const
{
   std::vector<std::string> voices;
   const auto add_voices = [&voices](const CultureVoicesMapping& mapping) {
      std::ranges::copy_if(mapping.voices, std::back_inserter(voices), [&voices](const std::string& voice) {
         return std::ranges::find(voices, voice) == voices.end();
      });
   };

   for (const std::string& culture: primary_cultures)
   {
      bool matched = false;
      for (const CultureVoicesMapping& mapping: mappings_)
      {
         if (mapping.cultures.contains(culture))
         {
            add_voices(mapping);
            matched = true;
         }
      }
      if (matched)
      {
         continue;
      }

      const auto culture_itr = cultures.find(culture);
      if (culture_itr == cultures.end())
      {
         continue;
      }
      for (const CultureVoicesMapping& mapping: mappings_)
      {
         if (mapping.languages.contains(culture_itr->second.GetLanguage()))
         {
            add_voices(mapping);
         }
      }
   }

   return voices;
}
