#include "src/hoi4_world/localizations/alliance_localizations.h"



std::optional<hoi4::FactionNames> hoi4::AllianceLocalizations::PickFactionNames(const Country& leader) const
{
   auto ideology_itr = names_by_ideology_.find(leader.GetIdeology());
   if (ideology_itr == names_by_ideology_.end() || ideology_itr->second.empty())
   {
      ideology_itr = names_by_ideology_.find(fallback_ideology_);
   }
   if (ideology_itr == names_by_ideology_.end() || ideology_itr->second.empty())
   {
      return std::nullopt;
   }

   size_t tag_sum = 0;
   for (const char character: leader.GetTag())
   {
      tag_sum += static_cast<unsigned char>(character);
   }
   const std::vector<FactionNames>& choices = ideology_itr->second;
   return choices.at(tag_sum % choices.size());
}


commonItems::LocalizationBlock hoi4::AllianceLocalizations::BuildFactionNameBlock(const std::string& key,
    const commonItems::LocalizationBlock& adjective_block,
    const FactionNames& faction_names) const
{
   commonItems::LocalizationBlock name_block(key, adjective_block);
   name_block.ModifyForEveryLanguage([&faction_names](const std::string& adjective, const std::string& language) {
      auto name_itr = faction_names.find(language);
      if (name_itr == faction_names.end())
      {
         name_itr = faction_names.find("english");
      }
      if (name_itr == faction_names.end())
      {
         return adjective;
      }

      std::string name = name_itr->second;
      static const std::string kAdjectivePlaceholder = "$ADJ$";
      for (size_t position = name.find(kAdjectivePlaceholder); position != std::string::npos;
           position = name.find(kAdjectivePlaceholder, position + adjective.size()))
      {
         name.replace(position, kAdjectivePlaceholder.size(), adjective);
      }
      return name;
   });
   return name_block;
}
