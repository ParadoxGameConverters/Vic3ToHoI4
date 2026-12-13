#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <map>
#include <set>
#include <string>

#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/hoi4_world/diplomacy/hoi4_alliance_factions_converter.h"
#include "src/mappers/country/country_mapper.h"



namespace hoi4
{

TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, IdeologiesAllowFactions)  // NOLINT(cert-err58-cpp)
{
   EXPECT_TRUE(GovernmentsAllowFaction("democratic", "democratic"));
   EXPECT_TRUE(GovernmentsAllowFaction("democratic", "neutrality"));
   EXPECT_FALSE(GovernmentsAllowFaction("democratic", "fascism"));
   EXPECT_FALSE(GovernmentsAllowFaction("democratic", "communism"));
   EXPECT_TRUE(GovernmentsAllowFaction("neutrality", "fascism"));
   EXPECT_FALSE(GovernmentsAllowFaction("neutrality", "democratic"));
   EXPECT_TRUE(GovernmentsAllowFaction("communism", "fascism"));
   EXPECT_FALSE(GovernmentsAllowFaction("communism", "democratic"));
   EXPECT_TRUE(GovernmentsAllowFaction("fascism", "communism"));
   EXPECT_TRUE(GovernmentsAllowFaction("fascism", "neutrality"));
   EXPECT_FALSE(GovernmentsAllowFaction("fascism", "democratic"));
}


TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, AlliedGreatPowersFormFactions)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"AAA", Country({.tag = "AAA", .ideology = "democratic"})},
       {"BBB", Country({.tag = "BBB", .ideology = "neutrality"})},
       {"CCC", Country({.tag = "CCC", .ideology = "democratic"})},
   };

   CreateAllianceFactions({{1, 2}, {1, 3}},
       {"AAA", "BBB", "CCC"},
       mappers::CountryMapper({{1, "AAA"}, {2, "BBB"}, {3, "CCC"}}),
       countries);

   EXPECT_THAT(countries.at("AAA").GetFactionMembers(), testing::ElementsAre("BBB", "CCC"));
   EXPECT_TRUE(countries.at("BBB").GetFactionMembers().empty());
   EXPECT_TRUE(countries.at("CCC").GetFactionMembers().empty());
}


TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, IncompatibleIdeologiesFormNoFaction)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"AAA", Country({.tag = "AAA", .ideology = "democratic"})},
       {"BBB", Country({.tag = "BBB", .ideology = "communism"})},
   };

   CreateAllianceFactions({{1, 2}}, {"AAA", "BBB"}, mappers::CountryMapper({{1, "AAA"}, {2, "BBB"}}), countries);

   EXPECT_TRUE(countries.at("AAA").GetFactionMembers().empty());
   EXPECT_TRUE(countries.at("BBB").GetFactionMembers().empty());
}


TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, GreatPowersBringSmallAllies)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"AAA", Country({.tag = "AAA"})},
       {"BBB", Country({.tag = "BBB"})},
       {"SML", Country({.tag = "SML"})},
   };

   CreateAllianceFactions({{1, 3}},
       {"AAA", "BBB"},
       mappers::CountryMapper({{1, "AAA"}, {2, "BBB"}, {3, "SML"}}),
       countries);

   EXPECT_THAT(countries.at("AAA").GetFactionMembers(), testing::ElementsAre("SML"));
   EXPECT_TRUE(countries.at("BBB").GetFactionMembers().empty());
   EXPECT_TRUE(countries.at("SML").GetFactionMembers().empty());
}


TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, OnlyGreatPowersLeadFactions)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"AAA", Country({.tag = "AAA"})},
       {"ONE", Country({.tag = "ONE"})},
       {"TWO", Country({.tag = "TWO"})},
   };

   CreateAllianceFactions({{2, 3}}, {"AAA"}, mappers::CountryMapper({{1, "AAA"}, {2, "ONE"}, {3, "TWO"}}), countries);

   EXPECT_TRUE(countries.at("AAA").GetFactionMembers().empty());
   EXPECT_TRUE(countries.at("ONE").GetFactionMembers().empty());
   EXPECT_TRUE(countries.at("TWO").GetFactionMembers().empty());
}


TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, AlliesAlreadyInAFactionAreSkipped)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"AAA", Country({.tag = "AAA"})},
       {"BBB", Country({.tag = "BBB"})},
       {"ONE", Country({.tag = "ONE"})},
       {"TWO", Country({.tag = "TWO"})},
   };

   CreateAllianceFactions({{1, 3}, {2, 3}, {2, 4}},
       {"AAA", "BBB"},
       mappers::CountryMapper({{1, "AAA"}, {2, "BBB"}, {3, "ONE"}, {4, "TWO"}}),
       countries);

   EXPECT_THAT(countries.at("AAA").GetFactionMembers(), testing::ElementsAre("ONE"));
   EXPECT_THAT(countries.at("BBB").GetFactionMembers(), testing::ElementsAre("TWO"));
}


TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, SubjectAlliesAreSkipped)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"AAA", Country({.tag = "AAA"})},
       {"SUB", Country({.tag = "SUB", .overlord = "OVR"})},
   };

   CreateAllianceFactions({{1, 2}}, {"AAA"}, mappers::CountryMapper({{1, "AAA"}, {2, "SUB"}}), countries);

   EXPECT_TRUE(countries.at("AAA").GetFactionMembers().empty());
}


TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, CountriesJoinOnlyOneFaction)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"AAA", Country({.tag = "AAA"})},
       {"BBB", Country({.tag = "BBB"})},
       {"CCC", Country({.tag = "CCC"})},
   };

   CreateAllianceFactions({{1, 2}, {2, 3}},
       {"AAA", "BBB", "CCC"},
       mappers::CountryMapper({{1, "AAA"}, {2, "BBB"}, {3, "CCC"}}),
       countries);

   EXPECT_THAT(countries.at("AAA").GetFactionMembers(), testing::ElementsAre("BBB"));
   EXPECT_TRUE(countries.at("BBB").GetFactionMembers().empty());
   EXPECT_TRUE(countries.at("CCC").GetFactionMembers().empty());
}


TEST(Hoi4worldDiplomacyHoi4alliancefactionsconverter, SubjectGreatPowersFormNoFactions)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"AAA", Country({.tag = "AAA", .overlord = "OVR"})},
       {"BBB", Country({.tag = "BBB"})},
   };

   CreateAllianceFactions({{1, 2}}, {"AAA", "BBB"}, mappers::CountryMapper({{1, "AAA"}, {2, "BBB"}}), countries);

   EXPECT_TRUE(countries.at("AAA").GetFactionMembers().empty());
   EXPECT_TRUE(countries.at("BBB").GetFactionMembers().empty());
}

}  // namespace hoi4
