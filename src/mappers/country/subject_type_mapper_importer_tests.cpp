#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/mappers/country/subject_type_mapper_importer.h"



namespace mappers
{

TEST(MappersCountrySubjecttypemapperimporter, MappingsCanBeImported)  // NOLINT(cert-err58-cpp)
{
   const SubjectTypeMapper subject_type_mapper =
       ImportSubjectTypeMapper("test_files/configurables/subject_type_mappings.txt");

   EXPECT_EQ(subject_type_mapper.GetAutonomousState("crown_land"), "autonomy_integrated_puppet");
   EXPECT_EQ(subject_type_mapper.GetAutonomousState("dominion"), "autonomy_dominion");
   EXPECT_EQ(subject_type_mapper.GetAutonomousState("personal_union"), "autonomy_dominion");
   EXPECT_EQ(subject_type_mapper.GetAutonomousState("puppet"), "autonomy_puppet");
}



TEST(MappersCountrySubjecttypemapperimporter, EarlierLinksWin)  // NOLINT(cert-err58-cpp)
{
   const SubjectTypeMapper subject_type_mapper =
       ImportSubjectTypeMapper("test_files/configurables/subject_type_mappings.txt");

   // crown_land is linked to autonomy_integrated_puppet first and to autonomy_puppet later
   EXPECT_EQ(subject_type_mapper.GetAutonomousState("crown_land"), "autonomy_integrated_puppet");
}

}  // namespace mappers
