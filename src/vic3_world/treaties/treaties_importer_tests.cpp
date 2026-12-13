#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/treaties/treaties_importer.h"



namespace vic3
{

TEST(Vic3WorldTreatiesTreatiesImporter, NoTreatiesOnEmptyInput)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   const std::map<int, Treaty> treaties = ImportTreaties(input);

   EXPECT_TRUE(treaties.empty());
}


TEST(Vic3WorldTreatiesTreatiesImporter, TreatiesCanBeImported)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(={
	database={
		33554438={
			first_country=30
			second_country=204
		}
		117440512=none
		134217735={
			first_country=472
			second_country=470
			withdrawn_countries={
				470
			}
		}
	}
})";
   const std::map<int, Treaty> treaties = ImportTreaties(input);

   EXPECT_THAT(treaties,
       testing::ElementsAre(testing::Pair(33554438, Treaty({.first_country = 30, .second_country = 204})),
           testing::Pair(134217735,
               Treaty({.first_country = 472, .second_country = 470, .has_withdrawn_countries = true}))));
}

}  // namespace vic3
