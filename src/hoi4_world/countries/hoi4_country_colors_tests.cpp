#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <array>
#include <cmath>
#include <map>
#include <string>

#include "src/hoi4_world/countries/hoi4_country_colors.h"



namespace hoi4
{

TEST(Hoi4worldCountriesCountryColors, BrightnessWeighsGreenOverRedOverBlue)  // NOLINT(cert-err58-cpp)
{
   EXPECT_FLOAT_EQ(GetBrightness(commonItems::Color(std::array{0, 0, 0})), 0.0F);
   EXPECT_NEAR(GetBrightness(commonItems::Color(std::array{255, 255, 255})), 255.0F, 0.01F);
   EXPECT_NEAR(GetBrightness(commonItems::Color(std::array{100, 0, 0})), 29.9F, 0.01F);
   EXPECT_NEAR(GetBrightness(commonItems::Color(std::array{0, 100, 0})), 58.7F, 0.01F);
   EXPECT_NEAR(GetBrightness(commonItems::Color(std::array{0, 0, 100})), 11.4F, 0.01F);
}


TEST(Hoi4worldCountriesCountryColors, DistanceIsStraightLineDistanceInRgb)  // NOLINT(cert-err58-cpp)
{
   const commonItems::Color color(std::array{10, 20, 30});
   EXPECT_FLOAT_EQ(GetDistance(color, color), 0.0F);
   EXPECT_FLOAT_EQ(GetDistance(color, commonItems::Color(std::array{13, 24, 30})), 5.0F);
   EXPECT_FLOAT_EQ(GetDistance(commonItems::Color(std::array{13, 24, 30}), color), 5.0F);
   EXPECT_NEAR(GetDistance(commonItems::Color(std::array{0, 0, 0}), commonItems::Color(std::array{255, 255, 255})),
       441.67F,
       0.01F);
}


TEST(Hoi4worldCountriesCountryColors, DistinctColorsAreKept)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"ONE", Country({.tag = "ONE", .color = commonItems::Color(std::array{200, 50, 50})})},
       {"TWO", Country({.tag = "TWO", .color = commonItems::Color(std::array{50, 200, 50})})},
   };

   AdjustCountryColors(countries);

   EXPECT_EQ(countries.at("ONE").GetColor(), commonItems::Color(std::array{200, 50, 50}));
   EXPECT_EQ(countries.at("TWO").GetColor(), commonItems::Color(std::array{50, 200, 50}));
}


TEST(Hoi4worldCountriesCountryColors, DarkColorsAreBrightened)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"TAG", Country({.tag = "TAG", .color = commonItems::Color(std::array{49, 13, 22})})},
   };

   AdjustCountryColors(countries);

   EXPECT_GE(GetBrightness(countries.at("TAG").GetColor()), 70.0F);
   // Still a red.
   EXPECT_GT(countries.at("TAG").GetColor().r(), countries.at("TAG").GetColor().g());
}


TEST(Hoi4worldCountriesCountryColors, IdenticalColorsAreSeparated)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"ONE", Country({.tag = "ONE", .color = commonItems::Color(std::array{140, 9, 7})})},
       {"TWO", Country({.tag = "TWO", .color = commonItems::Color(std::array{140, 9, 7})})},
       {"THR", Country({.tag = "THR", .color = commonItems::Color(std::array{140, 9, 7})})},
   };

   AdjustCountryColors(countries);

   EXPECT_GE(GetDistance(countries.at("ONE").GetColor(), countries.at("TWO").GetColor()), 12.0F);
   EXPECT_GE(GetDistance(countries.at("ONE").GetColor(), countries.at("THR").GetColor()), 12.0F);
   EXPECT_GE(GetDistance(countries.at("TWO").GetColor(), countries.at("THR").GetColor()), 12.0F);
}


TEST(Hoi4worldCountriesCountryColors, SubjectsAreSimilarToButDifferentFromOverlords)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"OVR", Country({.tag = "OVR", .color = commonItems::Color(std::array{200, 80, 120})})},
       {"SUB", Country({.tag = "SUB", .color = commonItems::Color(std::array{200, 80, 120}), .overlord = "OVR"})},
       {"BLK", Country({.tag = "BLK", .color = commonItems::Color(std::array{0, 0, 0}), .overlord = "OVR"})},
   };

   AdjustCountryColors(countries);

   const commonItems::Color& overlord_color = countries.at("OVR").GetColor();
   EXPECT_EQ(overlord_color, commonItems::Color(std::array{200, 80, 120}));
   for (const std::string tag: {"SUB", "BLK"})
   {
      const commonItems::Color& subject_color = countries.at(tag).GetColor();
      EXPECT_GE(GetDistance(subject_color, overlord_color), 30.0F) << tag;
      EXPECT_LT(GetDistance(subject_color, overlord_color), 120.0F) << tag;
   }
}


TEST(Hoi4worldCountriesCountryColors, SplintersStartFromCountriesSharingCultures)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"ENG",
           Country(
               {.tag = "ENG", .color = commonItems::Color(std::array{200, 80, 120}), .primary_cultures = {"english"}})},
       {"FRA",
           Country(
               {.tag = "FRA", .color = commonItems::Color(std::array{40, 60, 200}), .primary_cultures = {"french"}})},
       {"Z07",
           Country({.tag = "Z07", .color = commonItems::Color(std::array{0, 0, 0}), .primary_cultures = {"english"}})},
   };

   AdjustCountryColors(countries);

   const commonItems::Color& splinter_color = countries.at("Z07").GetColor();
   EXPECT_GE(GetDistance(splinter_color, countries.at("ENG").GetColor()), 30.0F);
   EXPECT_LT(GetDistance(splinter_color, countries.at("ENG").GetColor()),
       GetDistance(splinter_color, countries.at("FRA").GetColor()));
}


TEST(Hoi4worldCountriesCountryColors, CountriesWithNothingToGoByGetAColor)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, Country> countries{
       {"Z00", Country({.tag = "Z00", .color = commonItems::Color(std::array{12, 12, 12})})},
   };

   AdjustCountryColors(countries);

   EXPECT_GE(GetBrightness(countries.at("Z00").GetColor()), 70.0F);
   EXPECT_GT(countries.at("Z00").GetColor().s(), 0.2F);
}

}  // namespace hoi4
