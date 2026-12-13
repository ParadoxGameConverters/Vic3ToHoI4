#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/power_blocs/power_bloc_importer.h"



namespace vic3
{


TEST(Vic3WorldPowerBlocsPowerBlocImporter, DefaultsAreDefaulted)  // NOLINT(cert-err58-cpp)
{
   PowerBlocImporter importer;
   std::stringstream input;
   input << R"(
{
}
)";

   const PowerBloc power_bloc = importer.ImportPowerBloc(0, input);

   EXPECT_EQ(power_bloc.GetId(), 0);
   EXPECT_TRUE(power_bloc.GetName().empty());
   EXPECT_TRUE(power_bloc.GetIdentity().empty());
   EXPECT_TRUE(power_bloc.GetPrinciples().empty());
   EXPECT_FALSE(power_bloc.GetLeader().has_value());
   EXPECT_TRUE(power_bloc.IsActive());
   EXPECT_TRUE(power_bloc.GetMembers().empty());
}


TEST(Vic3WorldPowerBlocsPowerBlocImporter, ItemsCanBeImported)  // NOLINT(cert-err58-cpp)
{
   PowerBlocImporter importer;
   std::stringstream input;
   input << R"(
{
	status=active
	founding_date=1784.5.12
	name={
		name={
			localized_name="BRITISH_EMPIRE"
		}
	}
	map_color=rgb {
		229 68 78
	}
	identity="identity_sovereign_empire"
	principles={
		"principle_vassalization_3" "principle_colonial_offices_3"
	}
	principle_selection_dates={
		1841.2.4.18 1839.8.16.6
	}
	founder_definition="GBR"
	founder=1
	leader=1
	cohesion=66.621
	mandates=3
}
)";

   const PowerBloc power_bloc = importer.ImportPowerBloc(42, input);

   EXPECT_EQ(power_bloc.GetId(), 42);
   EXPECT_EQ(power_bloc.GetName(), "BRITISH_EMPIRE");
   EXPECT_EQ(power_bloc.GetIdentity(), "identity_sovereign_empire");
   EXPECT_THAT(power_bloc.GetPrinciples(),
       testing::UnorderedElementsAre("principle_vassalization_3", "principle_colonial_offices_3"));
   EXPECT_EQ(power_bloc.GetLeader(), std::make_optional(1));
   EXPECT_TRUE(power_bloc.IsActive());
   EXPECT_TRUE(power_bloc.GetMembers().empty());
}


TEST(Vic3WorldPowerBlocsPowerBlocImporter, GeneratedNamesCanBeImported)  // NOLINT(cert-err58-cpp)
{
   PowerBlocImporter importer;
   std::stringstream input;
   input << R"(
{
	name={
		name={
			power_bloc_name="league_of_liberty"
		}
	}
}
)";

   const PowerBloc power_bloc = importer.ImportPowerBloc(16777220, input);

   EXPECT_EQ(power_bloc.GetId(), 16777220);
   EXPECT_EQ(power_bloc.GetName(), "league_of_liberty");
}


TEST(Vic3WorldPowerBlocsPowerBlocImporter, InactivePowerBlocsAreMarked)  // NOLINT(cert-err58-cpp)
{
   PowerBlocImporter importer;
   std::stringstream input;
   input << R"(
{
	status=inactive
}
)";

   const PowerBloc power_bloc = importer.ImportPowerBloc(0, input);

   EXPECT_FALSE(power_bloc.IsActive());
}


TEST(Vic3WorldPowerBlocsPowerBlocImporter, LeaderSentinelValueMeansNoLeader)  // NOLINT(cert-err58-cpp)
{
   PowerBlocImporter importer;
   std::stringstream input;
   input << R"(
{
	leader=4294967295
}
)";

   const PowerBloc power_bloc = importer.ImportPowerBloc(0, input);

   EXPECT_FALSE(power_bloc.GetLeader().has_value());
}


TEST(Vic3WorldPowerBlocsPowerBlocImporter, ImporterIsResetBetweenPowerBlocs)  // NOLINT(cert-err58-cpp)
{
   PowerBlocImporter importer;
   std::stringstream input_one;
   input_one << R"(
{
	status=inactive
	name={ name={ localized_name="BLOC_ONE" } }
	identity="identity_trade_league"
	principles={ "principle_internal_trade_1" }
	leader=6
}
)";
   std::stringstream input_two;
   input_two << R"(
{
}
)";

   const PowerBloc power_bloc_one = importer.ImportPowerBloc(1, input_one);
   const PowerBloc power_bloc_two = importer.ImportPowerBloc(2, input_two);

   EXPECT_EQ(power_bloc_one.GetName(), "BLOC_ONE");
   EXPECT_EQ(power_bloc_two, PowerBloc({.id = 2}));
}


}  // namespace vic3
