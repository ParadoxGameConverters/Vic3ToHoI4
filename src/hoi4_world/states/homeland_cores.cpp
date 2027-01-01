#include "src/hoi4_world/states/homeland_cores.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>

#include <algorithm>
#include <ranges>



bool hoi4::HasCapitalInOwnHomeland(const Country& country, const std::map<int, const State*>& states_by_id)
{
   const std::optional<int>& capital_state = country.GetCapitalState();
   if (!capital_state)
   {
      return false;
   }

   const auto state_itr = states_by_id.find(*capital_state);
   if (state_itr == states_by_id.end())
   {
      return false;
   }

   return std::ranges::any_of(country.GetPrimaryCultures(), [&state_itr](const std::string& culture) {
      return state_itr->second->HasHomeland(culture);
   });
}


std::map<std::string, int> hoi4::GetOwnedManpower(const std::vector<State>& states)
{
   std::map<std::string, int> owned_manpower;
   for (const State& state: states)
   {
      if (const std::optional<std::string>& owner = state.GetOwner(); owner.has_value())
      {
         owned_manpower[*owner] += state.GetManpower();
      }
   }
   return owned_manpower;
}



std::map<std::string, std::string> hoi4::DetermineHomelandClaimants(const std::map<std::string, Country>& countries,
    const std::vector<State>& states)
{
   std::map<int, const State*> states_by_id;
   for (const State& state: states)
   {
      states_by_id.emplace(state.GetId(), &state);
   }
   const std::map<std::string, int> owned_manpower = GetOwnedManpower(states);

   std::map<std::string, std::string> claimants;
   std::map<std::string, int> claimant_manpower;
   for (const auto& [tag, country]: countries)
   {
      if (!HasCapitalInOwnHomeland(country, states_by_id))
      {
         continue;
      }

      int manpower = 0;
      if (const auto manpower_itr = owned_manpower.find(tag); manpower_itr != owned_manpower.end())
      {
         manpower = manpower_itr->second;
      }
      for (const std::string& culture: country.GetPrimaryCultures())
      {
         if (const auto itr = claimant_manpower.find(culture);
             itr != claimant_manpower.end() && itr->second >= manpower)
         {
            continue;
         }
         claimants[culture] = tag;
         claimant_manpower[culture] = manpower;
      }
   }

   return claimants;
}


void hoi4::AddHomelandCores(const std::map<std::string, Country>& countries, std::vector<State>& states)
{
   const std::map<std::string, std::string> claimants = DetermineHomelandClaimants(countries, states);

   int num_cores = 0;
   for (State& state: states)
   {
      if (!state.GetOwner())
      {
         continue;
      }

      for (const std::string& culture: state.GetHomelands())
      {
         const auto claimant = claimants.find(culture);
         if (claimant == claimants.end() || state.GetOwner() == claimant->second)
         {
            continue;
         }

         if (state.AddCore(claimant->second))
         {
            ++num_cores;
         }
      }
   }

   Log(LogLevel::Info) << fmt::format("\t\tAdded {} cores on homelands owned by other countries.", num_cores);
}
