#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/mappers/culture/culture_voices_mapper.h"
#include "src/mappers/culture/culture_voices_mapper_importer.h"



namespace mappers
{

TEST(MappersCultureCultureVoicesMapperImporter, MappingsAreImported)  // NOLINT(cert-err58-cpp)
{
   const CultureVoicesMapper mapper = ImportCultureVoicesMapper("configurables/culture_voices.txt");

   const std::map<std::string, vic3::CultureDefinition> cultures{
       {"north_german", vic3::CultureDefinition({.name = "north_german", .language = "language_germanophone"})},
       {"south_german", vic3::CultureDefinition({.name = "south_german", .language = "language_germanophone"})},
       {"lao", vic3::CultureDefinition({.name = "lao", .language = "language_laotian"})},
   };

   EXPECT_THAT(mapper.GetVoices({"north_german"}, cultures), testing::ElementsAre("GER"));
   EXPECT_THAT(mapper.GetVoices({"south_german"}, cultures), testing::ElementsAre("AUS", "GER"));
   EXPECT_THAT(mapper.GetVoices({"thai"}, cultures), testing::ElementsAre("SIA", "conv_SIA"));
   EXPECT_THAT(mapper.GetVoices({"lao"}, cultures), testing::ElementsAre("SIA", "conv_SIA"));
}


TEST(MappersCultureCultureVoicesMapperImporter, VoicesOfLinksAreCombinedWithoutRepeats)  // NOLINT(cert-err58-cpp)
{
   const CultureVoicesMapper mapper = ImportCultureVoicesMapper("configurables/culture_voices.txt");

   const std::map<std::string, vic3::CultureDefinition> cultures{
       {"dutch", vic3::CultureDefinition({.name = "dutch", .language = "language_dutch"})},
   };

   EXPECT_THAT(mapper.GetVoices({"flemish"}, cultures), testing::ElementsAre("HOL", "BEL", "FRA"));
   EXPECT_THAT(mapper.GetVoices({"dutch"}, cultures), testing::ElementsAre("HOL", "BEL", "FRA"));
}


TEST(MappersCultureCultureVoicesMapperImporter, LinksWithoutVoicesAreSkipped)  // NOLINT(cert-err58-cpp)
{
   const CultureVoicesMapper mapper = ImportCultureVoicesMapper("configurables/culture_voices.txt");

   const std::map<std::string, vic3::CultureDefinition> cultures{
       {"swiss", vic3::CultureDefinition({.name = "swiss", .language = "language_germanophone"})},
       {"romansh", vic3::CultureDefinition({.name = "romansh", .language = "language_romansh"})},
   };

   EXPECT_THAT(mapper.GetVoices({"swiss"}, cultures), testing::ElementsAre("GER"));
   EXPECT_TRUE(mapper.GetVoices({"romansh"}, cultures).empty());
}

}  // namespace mappers
