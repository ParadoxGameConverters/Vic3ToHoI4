#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/hoi4_world/states/homeland_cores.h"



namespace hoi4
{

TEST(Hoi4worldStatesHomelandcoresTests, CountryWithoutCapitalHasNoCapitalInOwnHomeland)  // NOLINT(cert-err58-cpp)
{
   const Country country({.tag = "ONE", .primary_cultures = {"culture_one"}});
   const State state(1, {.owner = "ONE", .homelands = {"culture_one"}});

   EXPECT_FALSE(HasCapitalInOwnHomeland(country, {{1, &state}}));
}


TEST(Hoi4worldStatesHomelandcoresTests, MissingCapitalStateIsNotInOwnHomeland)  // NOLINT(cert-err58-cpp)
{
   const Country country({.tag = "ONE", .capital_state = 2, .primary_cultures = {"culture_one"}});
   const State state(1, {.owner = "ONE", .homelands = {"culture_one"}});

   EXPECT_FALSE(HasCapitalInOwnHomeland(country, {{1, &state}}));
}


TEST(Hoi4worldStatesHomelandcoresTests, CapitalInHomelandOfPrimaryCultureIsInOwnHomeland)  // NOLINT(cert-err58-cpp)
{
   const Country country({.tag = "ONE", .capital_state = 1, .primary_cultures = {"culture_one", "culture_two"}});
   const State state(1, {.owner = "ONE", .homelands = {"culture_two", "culture_three"}});

   EXPECT_TRUE(HasCapitalInOwnHomeland(country, {{1, &state}}));
}


TEST(Hoi4worldStatesHomelandcoresTests,
    CapitalOutsideHomelandsOfPrimaryCulturesIsNotInOwnHomeland)  // NOLINT(cert-err58-cpp)
{
   const Country country({.tag = "ONE", .capital_state = 1, .primary_cultures = {"culture_one"}});
   const State state(1, {.owner = "ONE", .homelands = {"culture_two"}});

   EXPECT_FALSE(HasCapitalInOwnHomeland(country, {{1, &state}}));
}


TEST(Hoi4worldStatesHomelandcoresTests, OwnedManpowerIsSummedPerOwner)  // NOLINT(cert-err58-cpp)
{
   const std::vector<State> states{
       State(1, {.owner = "ONE", .manpower = 100}),
       State(2, {.owner = "ONE", .manpower = 50}),
       State(3, {.owner = "TWO", .manpower = 25}),
   };

   EXPECT_THAT(GetOwnedManpower(states),
       testing::UnorderedElementsAre(testing::Pair("ONE", 150), testing::Pair("TWO", 25)));
}


TEST(Hoi4worldStatesHomelandcoresTests, UnownedStatesAreIgnoredInOwnedManpower)  // NOLINT(cert-err58-cpp)
{
   const std::vector<State> states{
       State(1, {.owner = "ONE", .manpower = 100}),
       State(2, {.manpower = 1000}),
   };

   EXPECT_THAT(GetOwnedManpower(states), testing::UnorderedElementsAre(testing::Pair("ONE", 100)));
}


TEST(Hoi4worldStatesHomelandcoresTests, NoClaimantsWithoutCountries)  // NOLINT(cert-err58-cpp)
{
   const std::vector<State> states{
       State(1, {.owner = "ONE", .cores = {"ONE"}, .homelands = {"culture_one"}}),
   };

   EXPECT_TRUE(DetermineHomelandClaimants({}, states).empty());
}


TEST(Hoi4worldStatesHomelandcoresTests, CountryClaimsItsPrimaryCultures)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"ONE", Country({.tag = "ONE", .capital_state = 1, .primary_cultures = {"culture_one", "culture_two"}})},
   };
   const std::vector<State> states{
       State(1, {.owner = "ONE", .manpower = 100, .homelands = {"culture_one"}}),
   };

   EXPECT_THAT(DetermineHomelandClaimants(countries, states),
       testing::UnorderedElementsAre(testing::Pair("culture_one", "ONE"), testing::Pair("culture_two", "ONE")));
}


TEST(Hoi4worldStatesHomelandcoresTests, CountryWithMostManpowerClaimsSharedCulture)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"BIG", Country({.tag = "BIG", .capital_state = 2, .primary_cultures = {"culture_one"}})},
       {"SML", Country({.tag = "SML", .capital_state = 1, .primary_cultures = {"culture_one"}})},
   };
   const std::vector<State> states{
       State(1, {.owner = "SML", .manpower = 100, .homelands = {"culture_one"}}),
       State(2, {.owner = "BIG", .manpower = 150, .homelands = {"culture_one"}}),
       State(3, {.owner = "BIG", .manpower = 100}),
   };

   EXPECT_THAT(DetermineHomelandClaimants(countries, states),
       testing::UnorderedElementsAre(testing::Pair("culture_one", "BIG")));
}


TEST(Hoi4worldStatesHomelandcoresTests,
    CountriesWithCapitalOutsideTheirHomelandsAreNotClaimants)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"COL", Country({.tag = "COL", .capital_state = 2, .primary_cultures = {"culture_one"}})},
       {"NOC", Country({.tag = "NOC", .primary_cultures = {"culture_one"}})},
       {"BAD", Country({.tag = "BAD", .capital_state = 42, .primary_cultures = {"culture_one"}})},
   };
   const std::vector<State> states{
       State(1, {.owner = "ONE", .manpower = 10, .homelands = {"culture_one"}}),
       State(2, {.owner = "COL", .manpower = 1000, .homelands = {"culture_two"}}),
   };

   EXPECT_TRUE(DetermineHomelandClaimants(countries, states).empty());
}


TEST(Hoi4worldStatesHomelandcoresTests, ClaimantGetsCoresOnHomelandsOwnedByOthers)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"ONE", Country({.tag = "ONE", .capital_state = 1, .primary_cultures = {"culture_one"}})},
       {"TWO", Country({.tag = "TWO", .capital_state = 2, .primary_cultures = {"culture_two"}})},
   };
   std::vector<State> states{
       State(1, {.owner = "ONE", .manpower = 100, .cores = {"ONE"}, .homelands = {"culture_one"}}),
       State(2, {.owner = "TWO", .manpower = 100, .cores = {"TWO"}, .homelands = {"culture_two"}}),
       State(3, {.owner = "TWO", .manpower = 100, .cores = {"TWO"}, .homelands = {"culture_one"}}),
       State(4, {.owner = "TWO", .manpower = 100, .cores = {"TWO"}, .homelands = {"culture_three"}}),
   };

   AddHomelandCores(countries, states);

   EXPECT_THAT(states.at(0).GetCores(), testing::UnorderedElementsAre("ONE"));
   EXPECT_THAT(states.at(1).GetCores(), testing::UnorderedElementsAre("TWO"));
   EXPECT_THAT(states.at(2).GetCores(), testing::UnorderedElementsAre("ONE", "TWO"));
   EXPECT_THAT(states.at(3).GetCores(), testing::UnorderedElementsAre("TWO"));
}


TEST(Hoi4worldStatesHomelandcoresTests, OnlyClaimantOfSharedCultureGetsCores)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"BIG", Country({.tag = "BIG", .capital_state = 1, .primary_cultures = {"culture_one"}})},
       {"SML", Country({.tag = "SML", .capital_state = 2, .primary_cultures = {"culture_one"}})},
   };
   std::vector<State> states{
       State(1, {.owner = "BIG", .manpower = 200, .cores = {"BIG"}, .homelands = {"culture_one"}}),
       State(2, {.owner = "SML", .manpower = 100, .cores = {"SML"}, .homelands = {"culture_one"}}),
       State(3, {.owner = "THR", .manpower = 100, .homelands = {"culture_one"}}),
   };

   AddHomelandCores(countries, states);

   EXPECT_THAT(states.at(0).GetCores(), testing::UnorderedElementsAre("BIG"));
   EXPECT_THAT(states.at(1).GetCores(), testing::UnorderedElementsAre("BIG", "SML"));
   EXPECT_THAT(states.at(2).GetCores(), testing::UnorderedElementsAre("BIG"));
}


TEST(Hoi4worldStatesHomelandcoresTests, UnownedStatesGetNoCores)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"ONE", Country({.tag = "ONE", .capital_state = 1, .primary_cultures = {"culture_one"}})},
   };
   std::vector<State> states{
       State(1, {.owner = "ONE", .manpower = 100, .cores = {"ONE"}, .homelands = {"culture_one"}}),
       State(2, {.homelands = {"culture_one"}}),
   };

   AddHomelandCores(countries, states);

   EXPECT_TRUE(states.at(1).GetCores().empty());
}


TEST(Hoi4worldStatesHomelandcoresTests, UnincorporatedOwnStatesStayWithoutCores)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"ONE", Country({.tag = "ONE", .capital_state = 1, .primary_cultures = {"culture_one"}})},
   };
   std::vector<State> states{
       State(1, {.owner = "ONE", .manpower = 100, .cores = {"ONE"}, .homelands = {"culture_one"}}),
       State(2, {.owner = "ONE", .manpower = 100, .homelands = {"culture_one"}}),
   };

   AddHomelandCores(countries, states);

   EXPECT_TRUE(states.at(1).GetCores().empty());
}

}  // namespace hoi4
