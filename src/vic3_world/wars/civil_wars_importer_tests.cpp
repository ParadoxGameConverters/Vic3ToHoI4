#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/wars/civil_wars_importer.h"



namespace vic3
{

TEST(Vic3WorldWarsCivilWarsImporter, NoInputMeansNoPendingCivilWars)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;

   EXPECT_TRUE(ImportPendingCivilWars(input).empty());
}


TEST(Vic3WorldWarsCivilWarsImporter, PendingCivilWarsCanBeImported)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
{
database={
1={
	origin_country=144
	uprisen_country=4294967295
	type=revolution
	progress=0.5
}
2={
	origin_country=169
	uprisen_country=4294967295
	type=secession
	progress=0.25
}
}
}
)";

   EXPECT_THAT(ImportPendingCivilWars(input),
       testing::UnorderedElementsAre(testing::Pair(144, 0.5F), testing::Pair(169, 0.25F)));
}


TEST(Vic3WorldWarsCivilWarsImporter, ActiveCivilWarsAreSkipped)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
{
database={
1={
	origin_country=144
	uprisen_country=169
	type=revolution
	progress=1
}
2=none
}
}
)";

   EXPECT_TRUE(ImportPendingCivilWars(input).empty());
}


TEST(Vic3WorldWarsCivilWarsImporter, MostAdvancedCivilWarIsKept)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
{
database={
1={
	origin_country=144
	uprisen_country=4294967295
	progress=0.25
}
2={
	origin_country=144
	uprisen_country=4294967295
	progress=0.75
}
3={
	origin_country=144
	uprisen_country=4294967295
	progress=0.5
}
}
}
)";

   EXPECT_THAT(ImportPendingCivilWars(input), testing::UnorderedElementsAre(testing::Pair(144, 0.75F)));
}


TEST(Vic3WorldWarsCivilWarsImporter, ExtraBitsInCountryReferencesAreIgnored)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
{
database={
1={
	origin_country=67109313
	uprisen_country=4294967295
	progress=0.5
}
}
}
)";

   EXPECT_THAT(ImportPendingCivilWars(input), testing::UnorderedElementsAre(testing::Pair(449, 0.5F)));
}

}  // namespace vic3
