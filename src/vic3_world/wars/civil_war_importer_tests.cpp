#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/wars/civil_war_importer.h"



namespace vic3
{

TEST(Vic3WorldCivilWarImporter, PendingCivilWarCanBeImported)  // NOLINT(cert-err58-cpp)
{
   CivilWarImporter importer;
   std::stringstream input;
   input << R"(
{
	origin_country=144
	uprisen_country=4294967295
	type=revolution
	progress=0.5
}
)";
   const std::optional<PendingCivilWar> civil_war = importer.ImportCivilWar(input);
   EXPECT_TRUE(civil_war.has_value());
   EXPECT_EQ(civil_war.value_or(PendingCivilWar{}), (PendingCivilWar{.origin_country = 144, .progress = 0.5F}));
}


TEST(Vic3WorldCivilWarImporter, ProgressDefaultsToZero)  // NOLINT(cert-err58-cpp)
{
   CivilWarImporter importer;
   std::stringstream input;
   input << R"(
{
	origin_country=144
	uprisen_country=4294967295
}
)";
   const std::optional<PendingCivilWar> civil_war = importer.ImportCivilWar(input);
   EXPECT_TRUE(civil_war.has_value());
   EXPECT_EQ(civil_war.value_or(PendingCivilWar{}), (PendingCivilWar{.origin_country = 144, .progress = 0.0F}));
}


TEST(Vic3WorldCivilWarImporter, ActiveCivilWarGivesNullopt)  // NOLINT(cert-err58-cpp)
{
   CivilWarImporter importer;
   std::stringstream input;
   input << R"(
{
	origin_country=144
	uprisen_country=169
	progress=1
}
)";
   EXPECT_FALSE(importer.ImportCivilWar(input).has_value());
}


TEST(Vic3WorldCivilWarImporter, MissingOriginCountryGivesNullopt)  // NOLINT(cert-err58-cpp)
{
   CivilWarImporter importer;
   std::stringstream input;
   input << R"(
{
	uprisen_country=4294967295
	progress=0.5
}
)";
   EXPECT_FALSE(importer.ImportCivilWar(input).has_value());
}


TEST(Vic3WorldCivilWarImporter, ExtraBitsInOriginCountryAreIgnored)  // NOLINT(cert-err58-cpp)
{
   CivilWarImporter importer;
   std::stringstream input;
   input << R"(
{
	origin_country=67109313
	uprisen_country=4294967295
	progress=0.5
}
)";
   const std::optional<PendingCivilWar> civil_war = importer.ImportCivilWar(input);
   EXPECT_TRUE(civil_war.has_value());
   EXPECT_EQ(civil_war.value_or(PendingCivilWar{}), (PendingCivilWar{.origin_country = 449, .progress = 0.5F}));
}


TEST(Vic3WorldCivilWarImporter, ImporterCanBeReused)  // NOLINT(cert-err58-cpp)
{
   CivilWarImporter importer;
   std::stringstream input_one;
   input_one << R"(
{
	origin_country=144
	uprisen_country=169
	progress=0.5
}
)";
   std::stringstream input_two;
   input_two << R"(
{
	origin_country=169
}
)";
   EXPECT_FALSE(importer.ImportCivilWar(input_one).has_value());
   const std::optional<PendingCivilWar> civil_war = importer.ImportCivilWar(input_two);
   EXPECT_TRUE(civil_war.has_value());
   EXPECT_EQ(civil_war.value_or(PendingCivilWar{}), (PendingCivilWar{.origin_country = 169, .progress = 0.0F}));
}

}  // namespace vic3
