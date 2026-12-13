#include "src/hoi4_world/diplomacy/hoi4_alliance_factions_converter.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>
#include <external/fmt/include/fmt/ranges.h>



namespace
{

bool IsIndependent(const std::map<std::string, hoi4::Country>& countries, const std::string& tag)
{
   const auto country_itr = countries.find(tag);
   return country_itr != countries.end() && !country_itr->second.GetOverlord().has_value();
}

}  // namespace



bool hoi4::GovernmentsAllowFaction(std::string_view leader_ideology, std::string_view ally_ideology)
{
   if (leader_ideology == ally_ideology)
   {
      return true;
   }
   if (leader_ideology == "neutrality")
   {
      return ally_ideology == "fascism";
   }
   if (leader_ideology == "democratic")
   {
      return ally_ideology == "neutrality";
   }
   if (leader_ideology == "communism")
   {
      return ally_ideology == "fascism";
   }
   if (leader_ideology == "fascism")
   {
      return ally_ideology == "communism" || ally_ideology == "neutrality";
   }

   return false;
}


void hoi4::CreateAllianceFactions(const std::set<std::pair<int, int>>& vic3_alliances,
    const std::set<std::string>& great_powers,
    const mappers::CountryMapper& country_mapper,
    std::map<std::string, Country>& countries)
{
   std::map<std::string, std::set<std::string>> allies;
   for (const auto& [first, second]: vic3_alliances)
   {
      const std::optional<std::string> first_tag = country_mapper.GetHoiTag(first);
      const std::optional<std::string> second_tag = country_mapper.GetHoiTag(second);
      if (!first_tag.has_value() || !second_tag.has_value())
      {
         continue;
      }
      allies[*first_tag].insert(*second_tag);
      allies[*second_tag].insert(*first_tag);
   }

   std::set<std::string> countries_in_factions;
   int num_factions = 0;
   for (const std::string& leader_tag: great_powers)
   {
      if (countries_in_factions.contains(leader_tag) || !IsIndependent(countries, leader_tag))
      {
         continue;
      }
      const auto leader_allies = allies.find(leader_tag);
      if (leader_allies == allies.end())
      {
         continue;
      }
      Country& leader = countries.at(leader_tag);

      std::set<std::string> faction_members;
      for (const std::string& ally_tag: leader_allies->second)
      {
         if (ally_tag == leader_tag || countries_in_factions.contains(ally_tag) || !IsIndependent(countries, ally_tag))
         {
            continue;
         }
         if (!GovernmentsAllowFaction(leader.GetIdeology(), countries.at(ally_tag).GetIdeology()))
         {
            continue;
         }
         faction_members.insert(ally_tag);
      }
      if (faction_members.empty())
      {
         continue;
      }

      leader.SetFactionMembers(faction_members);
      countries_in_factions.insert(leader_tag);
      countries_in_factions.insert(faction_members.begin(), faction_members.end());
      ++num_factions;
      Log(LogLevel::Info) << fmt::format("\t\t{} leads a faction with {}",
          leader_tag,
          fmt::join(faction_members, ", "));
   }
   Log(LogLevel::Info) << fmt::format("\tCreated {} factions from alliances", num_factions);
}
