#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/power_blocs/power_blocs_importer.h"



namespace vic3
{


TEST(Vic3WorldPowerBlocsPowerBlocsImporter, NoPowerBlocsOnEmptyInput)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   const std::map<int, PowerBloc> power_blocs = ImportPowerBlocs(input);

   EXPECT_TRUE(power_blocs.empty());
}


TEST(Vic3WorldPowerBlocsPowerBlocsImporter, PowerBlocsCanBeImported)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(
	database={
0={
	name={ name={ localized_name="BRITISH_EMPIRE" } }
	identity="identity_sovereign_empire"
	leader=1
}
16777220={
	name={ name={ power_bloc_name="league_of_liberty" } }
	identity="identity_ideological_union"
	leader=16777762
}
	}
	dead_objects={ }
	formation_date_by_country={
		max=2
		1=1784.5.12
	}
)";

   const std::map<int, PowerBloc> power_blocs = ImportPowerBlocs(input);

   EXPECT_THAT(power_blocs,
       testing::UnorderedElementsAre(testing::Pair(0,
                                         PowerBloc({
                                             .name = "BRITISH_EMPIRE",
                                             .identity = "identity_sovereign_empire",
                                             .leader = 1,
                                         })),
           testing::Pair(16777220,
               PowerBloc({
                   .id = 16777220,
                   .name = "league_of_liberty",
                   .identity = "identity_ideological_union",
                   .leader = 16777762,
               }))));
}


TEST(Vic3WorldPowerBlocsPowerBlocsImporter, PowerBlocsSetAsNoneAreSkipped)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << "={\n";
   input << "\tdatabase={\n";
   input << "0 = none\n";
   input << "\t}\n";
   input << "}\n";

   const std::map<int, PowerBloc> power_blocs = ImportPowerBlocs(input);

   EXPECT_TRUE(power_blocs.empty());
}


}  // namespace vic3
