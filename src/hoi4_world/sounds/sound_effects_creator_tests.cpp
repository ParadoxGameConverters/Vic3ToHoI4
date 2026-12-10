#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/hoi4_world/sounds/sound_effects_creator.h"



namespace hoi4
{

namespace
{

const std::map<std::string, vic3::CultureDefinition>& GetCultures()
{
   static const std::map<std::string, vic3::CultureDefinition> kCultures{
       {"north_german", vic3::CultureDefinition({.name = "north_german", .language = "language_germanophone"})},
       {"thai", vic3::CultureDefinition({.name = "thai", .language = "language_siamese"})},
       {"khmer", vic3::CultureDefinition({.name = "khmer", .language = "language_khmeric"})},
   };
   return kCultures;
}


const mappers::CultureVoicesMapper& GetMapper()
{
   static const mappers::CultureVoicesMapper kMapper({
       {.languages = {"language_germanophone"}, .voices = {"GER"}},
       {.cultures = {"thai"}, .voices = {"SIA", "conv_SIA"}},
       {.cultures = {"khmer"}, .voices = {"conv_CAM"}},
   });
   return kMapper;
}


const Voices& GetVoices()
{
   static const Voices kVoices{
       {"GER", {{"infantry_idle", {"de_idle_001", "de_idle_002"}}, {"infantry_retreat", {"de_retreat_001"}}}},
       {"SIA", {{"infantry_idle", {"sia_idle_001", "shared_idle"}}}},
       {"conv_SIA",
           {{"infantry_idle", {"shared_idle", "conv_sia_idle_001"}}, {"infantry_move_out", {"conv_sia_move"}}}},
   };
   return kVoices;
}

}  // namespace


TEST(Hoi4worldSoundsSoundEffectsCreator, NoCountriesMeansNoSoundEffects)  // NOLINT(cert-err58-cpp)
{
   EXPECT_TRUE(CreateSoundEffects({}, GetCultures(), GetMapper(), GetVoices()).empty());
}


TEST(Hoi4worldSoundsSoundEffectsCreator, CountriesGetTheVoicesOfTheirCultures)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"PRU", Country({.tag = "PRU", .primary_cultures = {"north_german"}})},
   };

   EXPECT_THAT(CreateSoundEffects(countries, GetCultures(), GetMapper(), GetVoices()),
       testing::ElementsAre(SoundEffect{.name = "PRU_infantry_idle", .sounds = {"de_idle_001", "de_idle_002"}},
           SoundEffect{.name = "PRU_infantry_retreat", .sounds = {"de_retreat_001"}}));
}


TEST(Hoi4worldSoundsSoundEffectsCreator, VoicesAreCombinedWithoutRepeats)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"LAN", Country({.tag = "LAN", .primary_cultures = {"thai"}})},
   };

   EXPECT_THAT(CreateSoundEffects(countries, GetCultures(), GetMapper(), GetVoices()),
       testing::ElementsAre(
           SoundEffect{.name = "LAN_infantry_idle", .sounds = {"sia_idle_001", "shared_idle", "conv_sia_idle_001"}},
           SoundEffect{.name = "LAN_infantry_move_out", .sounds = {"conv_sia_move"}}));
}


TEST(Hoi4worldSoundsSoundEffectsCreator, CountriesHoi4AlreadyVoicesAreSkipped)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"GER", Country({.tag = "GER", .primary_cultures = {"north_german"}})},
       {"SIA", Country({.tag = "SIA", .primary_cultures = {"thai"}})},
   };

   EXPECT_TRUE(CreateSoundEffects(countries, GetCultures(), GetMapper(), GetVoices()).empty());
}


TEST(Hoi4worldSoundsSoundEffectsCreator, MissingVoicesAreSkipped)  // NOLINT(cert-err58-cpp)
{
   const std::map<std::string, Country> countries{
       {"CAM", Country({.tag = "CAM", .primary_cultures = {"khmer"}})},
       {"KOR", Country({.tag = "KOR", .primary_cultures = {"korean"}})},
   };

   EXPECT_TRUE(CreateSoundEffects(countries, GetCultures(), GetMapper(), GetVoices()).empty());
}

}  // namespace hoi4
