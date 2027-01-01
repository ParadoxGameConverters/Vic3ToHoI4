#include <external/commonItems/OSCompatibilityLayer.h>
#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>

#include "src/out_hoi4/sounds/out_sound_effects.h"



namespace out
{

TEST(Outhoi4SoundsOutSoundEffects, NoSoundEffectsMeansNoFile)  // NOLINT(cert-err58-cpp)
{
   std::filesystem::create_directories("output/NoSoundEffectsMeansNoFile");

   OutputSoundEffects("NoSoundEffectsMeansNoFile", {});

   EXPECT_FALSE(commonItems::DoesFileExist("output/NoSoundEffectsMeansNoFile/sound/converter_voices.asset"));
}


TEST(Outhoi4SoundsOutSoundEffects, SoundEffectsAreOutput)  // NOLINT(cert-err58-cpp)
{
   std::filesystem::create_directories("output/SoundEffectsAreOutput");

   OutputSoundEffects("SoundEffectsAreOutput",
       {
           {.name = "TAG_infantry_idle", .sounds = {"idle_001", "idle_002"}},
           {.name = "TAG_infantry_retreat", .sounds = {"retreat_001"}},
       });

   std::ifstream sound_effects_file("output/SoundEffectsAreOutput/sound/converter_voices.asset");
   ASSERT_TRUE(sound_effects_file.is_open());
   std::stringstream sound_effects_stream;
   std::copy(std::istreambuf_iterator<char>(sound_effects_file),
       std::istreambuf_iterator<char>(),
       std::ostreambuf_iterator<char>(sound_effects_stream));
   sound_effects_file.close();
   EXPECT_EQ(sound_effects_stream.str(),
       "category = {\n"
       "\tname = \"Voices\"\n"
       "\tsoundeffects = {\n"
       "\t\tTAG_infantry_idle\n"
       "\t\tTAG_infantry_retreat\n"
       "\t}\n"
       "}\n"
       "\n"
       "soundeffect = {\n"
       "\tname = TAG_infantry_idle\n"
       "\tsounds = {\n"
       "\t\tsound = idle_001\n"
       "\t\tsound = idle_002\n"
       "\t}\n"
       "\tmax_audible = 1\n"
       "\tmax_audible_behaviour = fail\n"
       "\tvolume = 0.45\n"
       "\tvolume_random_offset = { 0.0 -0.15 }\n"
       "\tplaybackrate_random_offset = { 0.0 -0.15 }\n"
       "}\n"
       "\n"
       "soundeffect = {\n"
       "\tname = TAG_infantry_retreat\n"
       "\tsounds = {\n"
       "\t\tsound = retreat_001\n"
       "\t}\n"
       "\tmax_audible = 1\n"
       "\tmax_audible_behaviour = fail\n"
       "\tvolume = 0.45\n"
       "\tvolume_random_offset = { 0.0 -0.15 }\n"
       "\tplaybackrate_random_offset = { 0.0 -0.15 }\n"
       "}\n");
}

}  // namespace out
