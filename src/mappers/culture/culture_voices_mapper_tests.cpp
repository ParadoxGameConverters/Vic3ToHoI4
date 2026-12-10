#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/mappers/culture/culture_voices_mapper.h"



namespace mappers
{

namespace
{

const std::map<std::string, vic3::CultureDefinition>& GetCultures()
{
   static const std::map<std::string, vic3::CultureDefinition> kCultures{
       {"north_german", vic3::CultureDefinition({.name = "north_german", .language = "language_germanophone"})},
       {"south_german", vic3::CultureDefinition({.name = "south_german", .language = "language_germanophone"})},
       {"thai", vic3::CultureDefinition({.name = "thai", .language = "language_siamese"})},
       {"korean", vic3::CultureDefinition({.name = "korean", .language = "language_korean"})},
   };
   return kCultures;
}


const CultureVoicesMapper& GetMapper()
{
   static const CultureVoicesMapper kMapper({
       {.languages = {"language_germanophone"}, .voices = {"GER"}},
       {.cultures = {"south_german"}, .voices = {"AUS", "GER"}},
       {.cultures = {"thai"}, .voices = {"SIA"}},
       {.cultures = {"thai"}, .voices = {"conv_SIA"}},
   });
   return kMapper;
}

}  // namespace


TEST(MappersCultureCultureVoicesMapper, NoCulturesMeansNoVoices)  // NOLINT(cert-err58-cpp)
{
   EXPECT_TRUE(GetMapper().GetVoices({}, GetCultures()).empty());
}


TEST(MappersCultureCultureVoicesMapper, UnmappedCulturesHaveNoVoices)  // NOLINT(cert-err58-cpp)
{
   EXPECT_TRUE(GetMapper().GetVoices({"korean", "undefined_culture"}, GetCultures()).empty());
}


TEST(MappersCultureCultureVoicesMapper, CulturesMatchByLanguage)  // NOLINT(cert-err58-cpp)
{
   EXPECT_THAT(GetMapper().GetVoices({"north_german"}, GetCultures()), testing::ElementsAre("GER"));
}


TEST(MappersCultureCultureVoicesMapper, CultureMatchesAreUsedBeforeLanguageMatches)  // NOLINT(cert-err58-cpp)
{
   EXPECT_THAT(GetMapper().GetVoices({"south_german"}, GetCultures()), testing::ElementsAre("AUS", "GER"));
}


TEST(MappersCultureCultureVoicesMapper, AllMatchingMappingsAreCombined)  // NOLINT(cert-err58-cpp)
{
   EXPECT_THAT(GetMapper().GetVoices({"thai"}, GetCultures()), testing::ElementsAre("SIA", "conv_SIA"));
}


TEST(MappersCultureCultureVoicesMapper, VoicesOfAllPrimaryCulturesAreCombinedWithoutRepeats)  // NOLINT(cert-err58-cpp)
{
   EXPECT_THAT(GetMapper().GetVoices({"north_german", "south_german", "thai"}, GetCultures()),
       testing::ElementsAre("GER", "AUS", "SIA", "conv_SIA"));
}

}  // namespace mappers
