#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/wars/war_support_importer.h"



namespace vic3
{

TEST(Vic3WorldWarsWarSupportImporter, NoWarsMeansNoWarSupport)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
{
database={
}
}
)";

   EXPECT_TRUE(ImportWarSupport(input).empty());
}


TEST(Vic3WorldWarsWarSupportImporter, WarSupportIsImportedPerCountry)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
{
database={
585={
	diplomatic_play=402653191
	war_participants={ {
			diplomatic_play=402653191
			country=67109418
			violator=4294967295
			war_support=99.5
			war_start_yearly_gdp=4790041.282
		}
 {
			country=5
			war_support=-56.5
		}
 }
	start_date=1930.6.28
}
}
}
)";

   EXPECT_THAT(ImportWarSupport(input),
       testing::UnorderedElementsAre(testing::Pair(67109418, 99.5F), testing::Pair(5, -56.5F)));
}


TEST(Vic3WorldWarsWarSupportImporter, WarSupportIsAveragedOverWars)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
{
database={
1={
	war_participants={ { country=5 war_support=20 } { country=6 war_support=50 } }
}
2={
	war_participants={ { country=5 war_support=60 } }
}
}
}
)";

   EXPECT_THAT(ImportWarSupport(input),
       testing::UnorderedElementsAre(testing::Pair(5, 40.0F), testing::Pair(6, 50.0F)));
}


TEST(Vic3WorldWarsWarSupportImporter, EndedWarsAndEmptyEntriesAreSkipped)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
{
database={
1={
	war_participants={ { country=5 war_support=20 } }
	dead=yes
}
2=none
3={
	war_participants={ { country=6 } { war_support=10 } { country=7 war_support=70 } }
}
}
}
)";

   EXPECT_THAT(ImportWarSupport(input), testing::UnorderedElementsAre(testing::Pair(7, 70.0F)));
}

}  // namespace vic3
