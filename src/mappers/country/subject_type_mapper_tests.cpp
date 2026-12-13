#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/mappers/country/subject_type_mapper.h"



namespace mappers
{

TEST(MappersCountrySubjecttypemapper, SubjectTypesAreMapped)  // NOLINT(cert-err58-cpp)
{
   const SubjectTypeMapper subject_type_mapper({
       {"crown_land", "autonomy_integrated_puppet"},
       {"dominion", "autonomy_dominion"},
   });

   EXPECT_EQ(subject_type_mapper.GetAutonomousState("crown_land"), "autonomy_integrated_puppet");
   EXPECT_EQ(subject_type_mapper.GetAutonomousState("dominion"), "autonomy_dominion");
}


TEST(MappersCountrySubjecttypemapper, UnmappedSubjectTypesBecomePuppets)  // NOLINT(cert-err58-cpp)
{
   const SubjectTypeMapper subject_type_mapper({});

   EXPECT_EQ(subject_type_mapper.GetAutonomousState("modded_subject_type"), "autonomy_puppet");
}

}  // namespace mappers
