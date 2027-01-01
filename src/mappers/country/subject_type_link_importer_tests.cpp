#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/mappers/country/subject_type_link_importer.h"



namespace mappers
{

TEST(MappersCountrySubjecttypelinkimporter, DefaultsAreEmpty)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;

   EXPECT_TRUE(SubjectTypeLinkImporter().ImportLink(input).empty());
}


TEST(MappersCountrySubjecttypelinkimporter, SubjectTypesAreMappedToTheAutonomousState)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << "hoi4 = autonomy_dominion vic3 = dominion vic3 = personal_union";

   EXPECT_THAT(SubjectTypeLinkImporter().ImportLink(input),
       testing::UnorderedElementsAre(testing::Pair("dominion", "autonomy_dominion"),
           testing::Pair("personal_union", "autonomy_dominion")));
}


TEST(MappersCountrySubjecttypelinkimporter, ImporterIsResetBetweenLinks)  // NOLINT(cert-err58-cpp)
{
   SubjectTypeLinkImporter importer;
   std::stringstream first_input;
   first_input << "hoi4 = autonomy_dominion vic3 = dominion";
   std::stringstream second_input;
   second_input << "hoi4 = autonomy_colony vic3 = colony";

   const auto first_link = importer.ImportLink(first_input);
   const auto second_link = importer.ImportLink(second_input);

   EXPECT_THAT(first_link, testing::UnorderedElementsAre(testing::Pair("dominion", "autonomy_dominion")));
   EXPECT_THAT(second_link, testing::UnorderedElementsAre(testing::Pair("colony", "autonomy_colony")));
}

}  // namespace mappers
