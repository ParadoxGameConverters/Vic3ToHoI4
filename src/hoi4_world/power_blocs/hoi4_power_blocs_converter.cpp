#include "src/hoi4_world/power_blocs/hoi4_power_blocs_converter.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>
#include <external/fmt/include/fmt/ranges.h>

#include <ranges>



namespace
{

bool IsIndependent(const std::map<std::string, hoi4::Country>& countries, const std::string& tag)
{
   const auto country_itr = countries.find(tag);
   return country_itr != countries.end() && !country_itr->second.GetOverlord().has_value();
}

}  // namespace



void hoi4::AssignPowerBlocs(const std::map<int, vic3::PowerBloc>& vic3_power_blocs,
    const mappers::CountryMapper& country_mapper,
    std::map<std::string, Country>& countries)
{
   int num_power_blocs = 0;
   for (const vic3::PowerBloc& vic3_power_bloc: vic3_power_blocs | std::views::values)
   {
      if (!vic3_power_bloc.IsActive() || !vic3_power_bloc.GetLeader().has_value())
      {
         continue;
      }
      const std::optional<std::string> leader_tag = country_mapper.GetHoiTag(*vic3_power_bloc.GetLeader());
      if (!leader_tag.has_value() || !IsIndependent(countries, *leader_tag))
      {
         continue;
      }

      std::set<std::string> members;
      for (const int member_number: vic3_power_bloc.GetMembers())
      {
         const std::optional<std::string> member_tag = country_mapper.GetHoiTag(member_number);
         if (!member_tag.has_value() || *member_tag == *leader_tag || !IsIndependent(countries, *member_tag))
         {
            continue;
         }
         countries.at(*member_tag).SetPowerBlocLeader(*leader_tag);
         members.insert(*member_tag);
      }
      if (members.empty())
      {
         continue;
      }

      countries.at(*leader_tag)
          .SetPowerBloc(PowerBloc{
              .name = vic3_power_bloc.GetName(),
              .identity = vic3_power_bloc.GetIdentity(),
              .principles = vic3_power_bloc.GetPrinciples(),
              .members = members,
          });
      ++num_power_blocs;
      Log(LogLevel::Info) << fmt::format("\t\t{} leads power bloc {} with {}",
          *leader_tag,
          vic3_power_bloc.GetName(),
          fmt::join(members, ", "));
   }
   Log(LogLevel::Info) << fmt::format("\t{} power blocs with independent members", num_power_blocs);
}
