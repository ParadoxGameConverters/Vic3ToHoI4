#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <map>
#include <set>
#include <string>

#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/hoi4_world/power_blocs/hoi4_power_blocs_converter.h"
#include "src/mappers/country/country_mapper.h"
#include "src/vic3_world/power_blocs/power_bloc.h"



namespace hoi4
{

TEST(Hoi4worldDiplomacyHoi4powerblocsconverter, IndependentMembersGetTheirLeader)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, vic3::PowerBloc> vic3_power_blocs{
       {7,
           vic3::PowerBloc({
               .id = 7,
               .name = "TEST_BLOC",
               .identity = "identity_trade_league",
               .principles = {"principle_internal_trade_2"},
               .leader = 1,
               .members = {1, 2, 3},
           })},
   };
   std::map<std::string, Country> countries{
       {"LED", Country({.tag = "LED"})},
       {"ONE", Country({.tag = "ONE"})},
       {"TWO", Country({.tag = "TWO"})},
   };

   AssignPowerBlocs(vic3_power_blocs, mappers::CountryMapper({{1, "LED"}, {2, "ONE"}, {3, "TWO"}}), countries);

   EXPECT_EQ(countries.at("LED").GetPowerBloc(),
       PowerBloc({
           .name = "TEST_BLOC",
           .identity = "identity_trade_league",
           .principles = {"principle_internal_trade_2"},
           .members = {"ONE", "TWO"},
       }));
   EXPECT_EQ(countries.at("LED").GetPowerBlocLeader(), std::nullopt);
   EXPECT_EQ(countries.at("ONE").GetPowerBlocLeader(), "LED");
   EXPECT_EQ(countries.at("ONE").GetPowerBloc(), std::nullopt);
   EXPECT_EQ(countries.at("TWO").GetPowerBlocLeader(), "LED");
}


TEST(Hoi4worldDiplomacyHoi4powerblocsconverter, SubjectsAndUnconvertedMembersAreSkipped)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, vic3::PowerBloc> vic3_power_blocs{
       {7, vic3::PowerBloc({.id = 7, .leader = 1, .members = {1, 2, 3, 4}})},
   };
   std::map<std::string, Country> countries{
       {"LED", Country({.tag = "LED", .puppets = {"SUB"}})},
       {"SUB", Country({.tag = "SUB", .overlord = "LED"})},
   };

   AssignPowerBlocs(vic3_power_blocs, mappers::CountryMapper({{1, "LED"}, {2, "SUB"}, {3, "GON"}}), countries);

   EXPECT_EQ(countries.at("SUB").GetPowerBlocLeader(), std::nullopt);
   EXPECT_EQ(countries.at("LED").GetPowerBloc(), std::nullopt);
}


TEST(Hoi4worldDiplomacyHoi4powerblocsconverter, InactiveBlocsAndBlocsWithoutLeaderAreSkipped)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, vic3::PowerBloc> vic3_power_blocs{
       {7, vic3::PowerBloc({.id = 7, .leader = 1, .is_active = false, .members = {1, 2}})},
       {8, vic3::PowerBloc({.id = 8, .members = {3}})},
   };
   std::map<std::string, Country> countries{
       {"LED", Country({.tag = "LED"})},
       {"ONE", Country({.tag = "ONE"})},
       {"TWO", Country({.tag = "TWO"})},
   };

   AssignPowerBlocs(vic3_power_blocs, mappers::CountryMapper({{1, "LED"}, {2, "ONE"}, {3, "TWO"}}), countries);

   EXPECT_EQ(countries.at("LED").GetPowerBloc(), std::nullopt);
   EXPECT_EQ(countries.at("ONE").GetPowerBlocLeader(), std::nullopt);
   EXPECT_EQ(countries.at("TWO").GetPowerBlocLeader(), std::nullopt);
}


TEST(Hoi4worldDiplomacyHoi4powerblocsconverter, SubjectLeadersLeadNoBloc)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, vic3::PowerBloc> vic3_power_blocs{
       {7, vic3::PowerBloc({.id = 7, .leader = 1, .members = {1, 2}})},
   };
   std::map<std::string, Country> countries{
       {"LED", Country({.tag = "LED", .overlord = "OVR"})},
       {"ONE", Country({.tag = "ONE"})},
   };

   AssignPowerBlocs(vic3_power_blocs, mappers::CountryMapper({{1, "LED"}, {2, "ONE"}}), countries);

   EXPECT_EQ(countries.at("LED").GetPowerBloc(), std::nullopt);
   EXPECT_EQ(countries.at("ONE").GetPowerBlocLeader(), std::nullopt);
}


}  // namespace hoi4
