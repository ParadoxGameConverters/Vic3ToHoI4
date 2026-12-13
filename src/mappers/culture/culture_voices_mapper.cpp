#include "src/mappers/culture/culture_voices_mapper.h"

#include <algorithm>
#include <iterator>



std::vector<std::string> mappers::CultureVoicesMapper::GetVoices(const std::set<std::string>& primary_cultures,
    const std::map<std::string, vic3::CultureDefinition>& cultures) const
{
   std::vector<std::string> voices;
   for (const std::string& culture: primary_cultures)
   {
      const std::vector<std::string>* culture_voices = GetCultureVoices(culture, cultures);
      if (culture_voices == nullptr)
      {
         continue;
      }
      std::ranges::copy_if(*culture_voices, std::back_inserter(voices), [&voices](const std::string& voice) {
         return std::ranges::find(voices, voice) == voices.end();
      });
   }

   return voices;
}


const std::vector<std::string>* mappers::CultureVoicesMapper::GetCultureVoices(const std::string& culture,
    const std::map<std::string, vic3::CultureDefinition>& cultures) const
{
   if (const auto voices = cultures_to_voices_.find(culture); voices != cultures_to_voices_.end())
   {
      return &voices->second;
   }

   const auto culture_itr = cultures.find(culture);
   if (culture_itr == cultures.end())
   {
      return nullptr;
   }
   if (const auto voices = languages_to_voices_.find(culture_itr->second.GetLanguage());
       voices != languages_to_voices_.end())
   {
      return &voices->second;
   }

   return nullptr;
}
