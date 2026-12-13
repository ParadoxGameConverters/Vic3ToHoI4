#include "src/hoi4_world/localizations/alliance_localizations.h"

#include <numeric>



std::optional<hoi4::FactionNames> hoi4::AllianceLocalizations::PickFactionNames(const Country& leader,
    const std::set<std::string>& used_names) const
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

   const std::string& tag = leader.GetTag();
   const size_t tag_sum = std::accumulate(tag.begin(), tag.end(), size_t{0}, [](size_t sum, char character) {
      return sum + static_cast<unsigned char>(character);
   });
   const std::vector<FactionNames>& choices = ideology_itr->second;
   for (size_t offset = 0; offset < choices.size(); ++offset)
   {
      const FactionNames& choice = choices.at((tag_sum + offset) % choices.size());
      const auto english_itr = choice.find("english");
      if (english_itr == choice.end() || !used_names.contains(english_itr->second))
      {
         return choice;
      }
   }

   return choices.at(tag_sum % choices.size());
}


commonItems::LocalizationBlock hoi4::AllianceLocalizations::BuildFactionNameBlock(const std::string& key,
    const FactionNames& faction_names)
{
   commonItems::LocalizationBlock name_block(key, "english");
   for (const auto& [language, name]: faction_names)
   {
      name_block.ModifyLocalization(language, name);
   }
   return name_block;
}
