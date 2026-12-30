#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/mappers/character/monarch_idea_pictures_importer.h"



namespace mappers
{

TEST(MappersCharacterMonarchIdeaPicturesImporter, PicturesAreImported)  // NOLINT(cert-err58-cpp)
{
   const MonarchIdeaPicturesMap pictures = ImportMonarchIdeaPictures("configurables/monarch_idea_pictures.txt");

   EXPECT_THAT(pictures,
       testing::ElementsAre(
           testing::Pair("african_gfx", MonarchIdeaPictures{.male = "male_africa", .female = "female_africa"}),
           testing::Pair("western_european_gfx",
               MonarchIdeaPictures{.male = "male_europe", .female = "female_europe"})));
}


TEST(MappersCharacterMonarchIdeaPicturesImporter, PicturesMatchGraphicalCultureAndGender)  // NOLINT(cert-err58-cpp)
{
   const MonarchIdeaPicturesMap pictures = ImportMonarchIdeaPictures("configurables/monarch_idea_pictures.txt");

   EXPECT_THAT(GetMonarchIdeaPicture(pictures, "african_gfx", false), "male_africa");
   EXPECT_THAT(GetMonarchIdeaPicture(pictures, "african_gfx", true), "female_africa");
}


TEST(MappersCharacterMonarchIdeaPicturesImporter, UnknownGraphicalCulturesUseWesternEuropean)  // NOLINT(cert-err58-cpp)
{
   const MonarchIdeaPicturesMap pictures = ImportMonarchIdeaPictures("configurables/monarch_idea_pictures.txt");

   EXPECT_THAT(GetMonarchIdeaPicture(pictures, "", false), "male_europe");
   EXPECT_THAT(GetMonarchIdeaPicture(pictures, "unknown_gfx", true), "female_europe");
}


TEST(MappersCharacterMonarchIdeaPicturesImporter, VanillaPicturesAreTheLastResort)  // NOLINT(cert-err58-cpp)
{
   EXPECT_EQ(GetMonarchIdeaPicture({}, "african_gfx", false), "generic_political_advisor_europe_2");
   EXPECT_EQ(GetMonarchIdeaPicture({}, "african_gfx", true), "generic_political_advisor_female_europe");
}

}  // namespace mappers
