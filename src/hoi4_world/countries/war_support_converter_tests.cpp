#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/hoi4_world/countries/war_support_converter.h"



namespace hoi4
{

namespace
{

vic3::InterestGroup MakeIg(const std::string& type, float clout, int leader = 0)
{
   return vic3::InterestGroup(type,
       InterestGroupCountryId{1},
       InterestGroupLeader{leader},
       InterestGroupClout{clout},
       InterestGroupInGovernment{false},
       {});
}

}  // namespace


TEST(Hoi4worldCountriesWarSupportConverter,
    IdeologyWarSupportIsLowForDemocraciesAndHighForFascists)  // NOLINT(cert-err58-cpp)
{
   EXPECT_FLOAT_EQ(GetIdeologyWarSupport("democratic"), -0.20F);
   EXPECT_FLOAT_EQ(GetIdeologyWarSupport("neutrality"), 0.0F);
   EXPECT_FLOAT_EQ(GetIdeologyWarSupport("communism"), 0.05F);
   EXPECT_FLOAT_EQ(GetIdeologyWarSupport("fascism"), 0.15F);
   EXPECT_FLOAT_EQ(GetIdeologyWarSupport("unknown_ideology"), 0.0F);
}


TEST(Hoi4worldCountriesWarSupportConverter, ArmedForcesWarSupportIsTheirClout)  // NOLINT(cert-err58-cpp)
{
   const vic3::Country country({.ig_ids = {1, 2, 3}});
   const std::map<int, vic3::InterestGroup> igs{
       {1, MakeIg("ig_armed_forces", 0.1F)},
       {2, MakeIg("ig_landowners", 0.3F)},
   };

   EXPECT_FLOAT_EQ(GetArmedForcesWarSupport(country, igs), 0.1F);
}


TEST(Hoi4worldCountriesWarSupportConverter, ArmedForcesWarSupportIsCapped)  // NOLINT(cert-err58-cpp)
{
   const vic3::Country country({.ig_ids = {1}});
   const std::map<int, vic3::InterestGroup> igs{{1, MakeIg("ig_armed_forces", 0.3F)}};

   EXPECT_FLOAT_EQ(GetArmedForcesWarSupport(country, igs), 0.15F);
}


TEST(Hoi4worldCountriesWarSupportConverter, ArmedForcesWarSupportIsZeroWithoutArmedForces)  // NOLINT(cert-err58-cpp)
{
   const vic3::Country country({.ig_ids = {1}});
   const std::map<int, vic3::InterestGroup> igs{{1, MakeIg("ig_landowners", 0.3F)}};

   EXPECT_FLOAT_EQ(GetArmedForcesWarSupport(country, igs), 0.0F);
}


TEST(Hoi4worldCountriesWarSupportConverter, LeaderWarSupportComesFromJingoistsAndPacifists)  // NOLINT(cert-err58-cpp)
{
   const vic3::Country country({.ig_ids = {1, 2, 3, 4}});
   const std::map<int, vic3::InterestGroup> igs{
       {1, MakeIg("ig_petty_bourgeoisie", 0.3F, 10)},
       {2, MakeIg("ig_rural_folk", 0.1F, 20)},
       {3, MakeIg("ig_landowners", 0.4F, 30)},
       {4, MakeIg("ig_intelligentsia", 0.2F, 99)},
   };
   const std::map<int, vic3::Character> characters{
       {10, vic3::Character({.id = 10, .ideology = "ideology_jingoist_leader"})},
       {20, vic3::Character({.id = 20, .ideology = "ideology_pacifist"})},
       {30, vic3::Character({.id = 30, .ideology = "ideology_royalist"})},
   };

   EXPECT_FLOAT_EQ(GetLeaderWarSupport(country, igs, characters), 0.1F);
}


TEST(Hoi4worldCountriesWarSupportConverter, ArmyLawWarSupportFollowsTheArmyModel)  // NOLINT(cert-err58-cpp)
{
   EXPECT_FLOAT_EQ(GetArmyLawWarSupport({"law_mass_conscription"}), 0.10F);
   EXPECT_FLOAT_EQ(GetArmyLawWarSupport({"law_national_militia"}), -0.05F);
   EXPECT_FLOAT_EQ(GetArmyLawWarSupport({"law_professional_army"}), 0.0F);
   EXPECT_FLOAT_EQ(GetArmyLawWarSupport({}), 0.0F);
}


TEST(Hoi4worldCountriesWarSupportConverter, WarWarSupportIsSmallAndOnlyAtWar)  // NOLINT(cert-err58-cpp)
{
   EXPECT_FLOAT_EQ(GetWarWarSupport(vic3::Country({})), 0.0F);
   EXPECT_FLOAT_EQ(GetWarWarSupport(vic3::Country({.war_support = 100.0F})), 0.1F);
   EXPECT_FLOAT_EQ(GetWarWarSupport(vic3::Country({.war_support = 75.0F})), 0.05F);
   EXPECT_FLOAT_EQ(GetWarWarSupport(vic3::Country({.war_support = 50.0F})), 0.0F);
   EXPECT_FLOAT_EQ(GetWarWarSupport(vic3::Country({.war_support = 0.0F})), -0.1F);
   EXPECT_FLOAT_EQ(GetWarWarSupport(vic3::Country({.war_support = -100.0F})), -0.1F);
}


TEST(Hoi4worldCountriesWarSupportConverter, WarSupportIsRoundedAndClamped)  // NOLINT(cert-err58-cpp)
{
   EXPECT_FLOAT_EQ(RoundWarSupport(0.42F), 0.40F);
   EXPECT_FLOAT_EQ(RoundWarSupport(0.43F), 0.45F);
   EXPECT_FLOAT_EQ(RoundWarSupport(-0.2F), 0.0F);
   EXPECT_FLOAT_EQ(RoundWarSupport(1.3F), 1.0F);
}


TEST(Hoi4worldCountriesWarSupportConverter, WarSupportStartsAtThirtyFivePercent)  // NOLINT(cert-err58-cpp)
{
   EXPECT_FLOAT_EQ(ConvertWarSupport(vic3::Country({}), "neutrality", {}, {}), 0.35F);
}


TEST(Hoi4worldCountriesWarSupportConverter, WarSupportAddsAllTerms)  // NOLINT(cert-err58-cpp)
{
   const vic3::Country country({
       .active_laws = {"law_mass_conscription"},
       .ig_ids = {1, 2},
       .war_support = 100.0F,
   });
   const std::map<int, vic3::InterestGroup> igs{
       {1, MakeIg("ig_armed_forces", 0.1F)},
       {2, MakeIg("ig_petty_bourgeoisie", 0.2F, 10)},
   };
   const std::map<int, vic3::Character> characters{
       {10, vic3::Character({.id = 10, .ideology = "ideology_jingoist_leader"})},
   };

   // 0.35 + 0.05 (communism) + 0.10 (armed forces) + 0.10 (jingoist) + 0.10 (mass conscription) + 0.10 (war)
   EXPECT_FLOAT_EQ(ConvertWarSupport(country, "communism", igs, characters), 0.80F);
}


TEST(Hoi4worldCountriesWarSupportConverter, WarSupportCoversTheConvertedLaws)  // NOLINT(cert-err58-cpp)
{
   const vic3::Country losing_fascists({.war_support = 0.0F});
   const vic3::Country losing_democracy({.active_laws = {"law_mass_conscription"}, .war_support = 0.0F});
   const vic3::Country losing_militia_democracy({.active_laws = {"law_national_militia"}, .war_support = 0.0F});

   // 0.35 + 0.15 - 0.10 = 0.40, already above the floor
   EXPECT_FLOAT_EQ(ConvertWarSupport(losing_fascists, "fascism", {}, {}), 0.40F);
   // 0.35 - 0.20 + 0.10 - 0.10 = 0.15, above the 0.10 floor
   EXPECT_FLOAT_EQ(ConvertWarSupport(losing_democracy, "democratic", {}, {}), 0.15F);
   // 0.35 - 0.20 - 0.05 - 0.10 = 0.00, no floor without mass conscription
   EXPECT_FLOAT_EQ(ConvertWarSupport(losing_militia_democracy, "democratic", {}, {}), 0.00F);
}


TEST(Hoi4worldCountriesWarSupportConverter, NoCoresMeansNoRevanchism)  // NOLINT(cert-err58-cpp)
{
   const std::vector<State> states{State(1, {.owner = "TWO", .manpower = 1000, .cores = {"TWO"}})};

   EXPECT_FLOAT_EQ(GetRevanchismWarSupport("ONE", states), 0.0F);
}


TEST(Hoi4worldCountriesWarSupportConverter, RevanchismFollowsTheManpowerOfLostCores)  // NOLINT(cert-err58-cpp)
{
   const std::vector<State> states{
       State(1, {.owner = "ONE", .manpower = 1000, .cores = {"ONE"}}),
       State(2, {.owner = "TWO", .manpower = 3000, .cores = {"ONE", "TWO"}}),
       State(3, {.owner = "TWO", .manpower = 5000, .cores = {"TWO"}}),
   };

   EXPECT_FLOAT_EQ(GetRevanchismWarSupport("ONE", states), 0.15F);
   EXPECT_FLOAT_EQ(GetRevanchismWarSupport("TWO", states), 0.0F);
}


TEST(Hoi4worldCountriesWarSupportConverter, RevanchismIsAddedToWarSupport)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"ONE", Country({.tag = "ONE", .war_support = 0.40F})},
       {"TWO", Country({.tag = "TWO", .war_support = 0.95F})},
   };
   const std::vector<State> states{
       State(1, {.owner = "TWO", .manpower = 1000, .cores = {"ONE", "TWO"}}),
       State(2, {.owner = "TWO", .manpower = 1000, .cores = {"TWO"}}),
       State(3, {.owner = "ONE", .manpower = 1000, .cores = {"ONE", "TWO"}}),
   };

   AddRevanchism(countries, states);

   // ONE has lost half its core manpower: 0.40 + 0.10
   EXPECT_FLOAT_EQ(countries.at("ONE").GetWarSupport(), 0.50F);
   // TWO has lost a third: 0.95 + 0.07, capped at 1
   EXPECT_FLOAT_EQ(countries.at("TWO").GetWarSupport(), 1.00F);
}

}  // namespace hoi4
