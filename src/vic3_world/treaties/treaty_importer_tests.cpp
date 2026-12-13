#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/treaties/treaty_importer.h"



namespace vic3
{

TEST(Vic3WorldTreatiesTreatyImporter, DefaultsAreDefaulted)  // NOLINT(cert-err58-cpp)
{
   TreatyImporter importer;
   std::stringstream input;
   input << R"(
{
}
)";

   const Treaty treaty = importer.ImportTreaty(input);

   EXPECT_EQ(treaty.GetFirstCountry(), std::nullopt);
   EXPECT_EQ(treaty.GetSecondCountry(), std::nullopt);
   EXPECT_FALSE(treaty.HasWithdrawnCountries());
}


TEST(Vic3WorldTreatiesTreatyImporter, TreatyCanBeImported)  // NOLINT(cert-err58-cpp)
{
   TreatyImporter importer;
   std::stringstream input;
   input << R"(
{
	name={
		dynamic={
			dynamic_name="treaty_name_two_power_treaty"
			context={
				first_country=30
				second_country=204
			}
		}
	}
	first_country=30
	second_country=204
	entered_into_force_on=1845.3.22.6
}
)";

   const Treaty treaty = importer.ImportTreaty(input);

   EXPECT_EQ(treaty.GetFirstCountry(), 30);
   EXPECT_EQ(treaty.GetSecondCountry(), 204);
   EXPECT_FALSE(treaty.HasWithdrawnCountries());
}


TEST(Vic3WorldTreatiesTreatyImporter, WithdrawnCountriesCanBeImported)  // NOLINT(cert-err58-cpp)
{
   TreatyImporter importer;
   std::stringstream input;
   input << R"(
{
	first_country=472
	second_country=470
	withdrawn_countries={
		470
	}
}
)";

   const Treaty treaty = importer.ImportTreaty(input);

   EXPECT_TRUE(treaty.HasWithdrawnCountries());
}


TEST(Vic3WorldTreatiesTreatyImporter, SentinelCountriesAreNoCountry)  // NOLINT(cert-err58-cpp)
{
   TreatyImporter importer;
   std::stringstream input;
   input << R"(
{
	first_country=4294967295
	second_country=4294967295
}
)";

   const Treaty treaty = importer.ImportTreaty(input);

   EXPECT_EQ(treaty.GetFirstCountry(), std::nullopt);
   EXPECT_EQ(treaty.GetSecondCountry(), std::nullopt);
}


TEST(Vic3WorldTreatiesTreatyImporter, ImporterIsResetBetweenTreaties)  // NOLINT(cert-err58-cpp)
{
   TreatyImporter importer;
   std::stringstream input_one;
   input_one << "{ first_country=1 second_country=2 withdrawn_countries={ 2 } }";
   std::stringstream input_two;
   input_two << "{ }";

   [[maybe_unused]] const Treaty treaty_one = importer.ImportTreaty(input_one);
   const Treaty treaty_two = importer.ImportTreaty(input_two);

   EXPECT_EQ(treaty_two.GetFirstCountry(), std::nullopt);
   EXPECT_EQ(treaty_two.GetSecondCountry(), std::nullopt);
   EXPECT_FALSE(treaty_two.HasWithdrawnCountries());
}

}  // namespace vic3
