#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/hoi4_world/sounds/voices_importer.h"



namespace hoi4
{

TEST(Hoi4worldSoundsVoicesImporter, SoundFoldersIncludeDlcsAndTheConverter)  // NOLINT(cert-err58-cpp)
{
   const std::filesystem::path hoi4_folder = "test_files/hoi4_world/sounds/hoi4_folder";

   EXPECT_THAT(GetSoundFolders(hoi4_folder),
       testing::ElementsAre(hoi4_folder / "sound",
           hoi4_folder / "integrated_dlc" / "dlc_one" / "sound",
           hoi4_folder / "dlc" / "dlc_two" / "sound",
           std::filesystem::path("blank_mod/sound")));
}


TEST(Hoi4worldSoundsVoicesImporter, NoFoldersMeansNoVoices)  // NOLINT(cert-err58-cpp)
{
   EXPECT_TRUE(ImportVoices({}).empty());
}


TEST(Hoi4worldSoundsVoicesImporter, InfantryVoicesAreImported)  // NOLINT(cert-err58-cpp)
{
   const std::filesystem::path hoi4_folder = "test_files/hoi4_world/sounds/hoi4_folder";

   const Voices voices = ImportVoices({
       hoi4_folder / "sound",
       hoi4_folder / "integrated_dlc" / "dlc_one" / "sound",
       hoi4_folder / "dlc" / "dlc_two" / "sound",
       hoi4_folder / "missing_folder",
   });

   EXPECT_THAT(voices,
       testing::UnorderedElementsAre(
           testing::Pair("GER",
               testing::UnorderedElementsAre(
                   testing::Pair("infantry_idle", testing::ElementsAre("de_Idle_001", "de_Idle_002")),
                   testing::Pair("infantry_retreat", testing::ElementsAre("de_Retreat_001")))),
           testing::Pair("SIA",
               testing::UnorderedElementsAre(testing::Pair("infantry_idle", testing::ElementsAre("sia_idle_001"))))));
}

}  // namespace hoi4
