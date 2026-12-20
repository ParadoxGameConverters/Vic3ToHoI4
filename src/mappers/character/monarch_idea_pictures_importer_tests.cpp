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

}  // namespace mappers
