#include "src/hoi4_world/countries/war_support_converter.h"

#include <algorithm>
#include <cmath>



namespace
{

constexpr float kBaseWarSupport = 0.35F;
constexpr float kMaxArmedForcesWarSupport = 0.15F;
constexpr float kLeaderCloutFactor = 0.5F;
constexpr float kMaxWarWarSupport = 0.1F;
constexpr float kRevanchismFactor = 0.2F;
constexpr float kPartialMobilisationWarSupport = 0.25F;
constexpr float kLimitedConscriptionWarSupport = 0.10F;

}  // namespace



float hoi4::GetIdeologyWarSupport(std::string_view ideology)
{
   if (ideology == "fascism")
   {
      return 0.15F;
   }
   if (ideology == "communism")
   {
      return 0.05F;
   }
   if (ideology == "democratic")
   {
      return -0.20F;
   }
   return 0.0F;
}


float hoi4::GetArmedForcesWarSupport(const vic3::Country& country, const std::map<int, vic3::InterestGroup>& igs)
{
   float clout = 0.0F;
   for (const int ig_id: country.GetInterestGroupIds())
   {
      if (const auto ig_itr = igs.find(ig_id); ig_itr != igs.end() && ig_itr->second.GetType() == "ig_armed_forces")
      {
         clout += ig_itr->second.GetClout();
      }
   }

   return std::clamp(clout, 0.0F, kMaxArmedForcesWarSupport);
}


float hoi4::GetLeaderWarSupport(const vic3::Country& country,
    const std::map<int, vic3::InterestGroup>& igs,
    const std::map<int, vic3::Character>& characters)
{
   float clout = 0.0F;
   for (const int ig_id: country.GetInterestGroupIds())
   {
      const auto ig_itr = igs.find(ig_id);
      if (ig_itr == igs.end())
      {
         continue;
      }
      const auto leader_itr = characters.find(ig_itr->second.GetLeader());
      if (leader_itr == characters.end())
      {
         continue;
      }

      if (leader_itr->second.GetIdeology() == "ideology_jingoist_leader")
      {
         clout += ig_itr->second.GetClout();
      }
      else if (leader_itr->second.GetIdeology() == "ideology_pacifist")
      {
         clout -= ig_itr->second.GetClout();
      }
   }

   return clout * kLeaderCloutFactor;
}


float hoi4::GetArmyLawWarSupport(const std::set<std::string>& active_laws)
{
   if (active_laws.contains("law_mass_conscription"))
   {
      return 0.10F;
   }
   if (active_laws.contains("law_national_militia"))
   {
      return -0.05F;
   }
   return 0.0F;
}


float hoi4::GetWarWarSupport(const vic3::Country& country)
{
   const std::optional<float>& war_support = country.GetWarSupport();
   if (!war_support.has_value())
   {
      return 0.0F;
   }

   const float vic3_war_support = std::clamp(*war_support, 0.0F, 100.0F) / 100.0F;
   return (vic3_war_support - 0.5F) * 2.0F * kMaxWarWarSupport;
}


float hoi4::RoundWarSupport(float war_support)
{
   return std::clamp(std::round(war_support * 20.0F) / 20.0F, 0.0F, 1.0F);
}


float hoi4::ConvertWarSupport(const vic3::Country& country,
    std::string_view ideology,
    const std::map<int, vic3::InterestGroup>& igs,
    const std::map<int, vic3::Character>& characters)
{
   float war_support =
       RoundWarSupport(kBaseWarSupport + GetIdeologyWarSupport(ideology) + GetArmedForcesWarSupport(country, igs) +
                       GetLeaderWarSupport(country, igs, characters) + GetArmyLawWarSupport(country.GetActiveLaws()) +
                       GetWarWarSupport(country));

   if (ideology == "fascism")
   {
      war_support = std::max(war_support, kPartialMobilisationWarSupport);
   }
   if (country.GetActiveLaws().contains("law_mass_conscription"))
   {
      war_support = std::max(war_support, kLimitedConscriptionWarSupport);
   }

   return war_support;
}


float hoi4::GetRevanchismWarSupport(const std::string& tag, const std::vector<State>& states)
{
   int core_manpower = 0;
   int lost_manpower = 0;
   for (const State& state: states)
   {
      if (!state.GetCores().contains(tag))
      {
         continue;
      }
      core_manpower += state.GetManpower();
      if (state.GetOwner() != tag)
      {
         lost_manpower += state.GetManpower();
      }
   }

   if (core_manpower <= 0)
   {
      return 0.0F;
   }

   return kRevanchismFactor * static_cast<float>(lost_manpower) / static_cast<float>(core_manpower);
}


void hoi4::AddRevanchism(std::map<std::string, Country>& countries, const std::vector<State>& states)
{
   for (auto& [tag, country]: countries)
   {
      country.SetWarSupport(RoundWarSupport(country.GetWarSupport() + GetRevanchismWarSupport(tag, states)));
   }
}
