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

}  // namespace mappers
