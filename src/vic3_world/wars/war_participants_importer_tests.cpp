#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/wars/war_participants_importer.h"



namespace vic3
{

TEST(Vic3WorldWarsWarParticipantsImporter, WarWithoutParticipantsHasNone)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << "= { start_date=1930.6.28 }";

   WarParticipantsImporter importer;
   const auto participants = importer.ImportWarParticipants(input);

   ASSERT_TRUE(participants.has_value());
   EXPECT_TRUE(participants.value_or(std::vector<std::pair<int, float>>{}).empty());
}


TEST(Vic3WorldWarsWarParticipantsImporter, ParticipantsAreImported)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << "= {\n";
   input << "\twar_participants={ { country=67109418 violator=4294967295 war_support=99.5 } { country=5 "
            "war_support=-56.5 } }\n";
   input << "}";

   WarParticipantsImporter importer;
   const auto participants = importer.ImportWarParticipants(input);

   ASSERT_TRUE(participants.has_value());
   EXPECT_THAT(participants.value_or(std::vector<std::pair<int, float>>{}),
       testing::ElementsAre(std::pair{67109418, 99.5F}, std::pair{5, -56.5F}));
}


TEST(Vic3WorldWarsWarParticipantsImporter, IncompleteParticipantsAreSkipped)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << "= { war_participants={ { country=6 } { war_support=10 } { country=7 war_support=70 } } }";

   WarParticipantsImporter importer;
   const auto participants = importer.ImportWarParticipants(input);

   ASSERT_TRUE(participants.has_value());
   EXPECT_THAT(participants.value_or(std::vector<std::pair<int, float>>{}), testing::ElementsAre(std::pair{7, 70.0F}));
}


TEST(Vic3WorldWarsWarParticipantsImporter, EndedWarsHaveNoParticipants)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << "= { war_participants={ { country=5 war_support=20 } } dead=yes }";

   WarParticipantsImporter importer;

   EXPECT_FALSE(importer.ImportWarParticipants(input).has_value());
}


TEST(Vic3WorldWarsWarParticipantsImporter, ImporterCanBeReused)  // NOLINT(cert-err58-cpp)
{
   std::stringstream dead_input;
   dead_input << "= { war_participants={ { country=5 war_support=20 } } dead=yes }";
   std::stringstream live_input;
   live_input << "= { war_participants={ { country=6 war_support=30 } } }";

   WarParticipantsImporter importer;
   EXPECT_FALSE(importer.ImportWarParticipants(dead_input).has_value());
   const auto participants = importer.ImportWarParticipants(live_input);

   ASSERT_TRUE(participants.has_value());
   EXPECT_THAT(participants.value_or(std::vector<std::pair<int, float>>{}), testing::ElementsAre(std::pair{6, 30.0F}));
}

}  // namespace vic3
