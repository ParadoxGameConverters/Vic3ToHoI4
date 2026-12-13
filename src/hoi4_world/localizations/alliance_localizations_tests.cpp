#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/hoi4_world/localizations/alliance_localizations.h"



namespace hoi4
{

TEST(Hoi4worldLocalizationsAlliancelocalizations, FactionNamesFollowLeaderIdeology)  // NOLINT(cert-err58-cpp)
{
   const AllianceLocalizations alliance_localizations({
       .names_by_ideology =
           {
               {"democratic", {{{"english", "Alliance"}}}},
               {"fascism", {{{"english", "Axis"}}}},
           },
   });

   EXPECT_EQ(alliance_localizations.PickFactionNames(Country({.tag = "TAG", .ideology = "democratic"})),
       std::make_optional(FactionNames{{"english", "Alliance"}}));
   EXPECT_EQ(alliance_localizations.PickFactionNames(Country({.tag = "TAG", .ideology = "fascism"})),
       std::make_optional(FactionNames{{"english", "Axis"}}));
}


TEST(Hoi4worldLocalizationsAlliancelocalizations, PickDependsOnlyOnTag)  // NOLINT(cert-err58-cpp)
{
   const AllianceLocalizations alliance_localizations({
       .names_by_ideology =
           {
               {"democratic", {{{"english", "One"}}, {{"english", "Two"}}}},
           },
   });

   // "AAA" sums to 195, "AAB" to 196
   EXPECT_EQ(alliance_localizations.PickFactionNames(Country({.tag = "AAA", .ideology = "democratic"})),
       std::make_optional(FactionNames{{"english", "Two"}}));
   EXPECT_EQ(alliance_localizations.PickFactionNames(Country({.tag = "AAB", .ideology = "democratic"})),
       std::make_optional(FactionNames{{"english", "One"}}));
   EXPECT_EQ(alliance_localizations.PickFactionNames(Country({.tag = "AAA", .ideology = "democratic"})),
       alliance_localizations.PickFactionNames(Country({.tag = "AAA", .ideology = "democratic"})));
}


TEST(Hoi4worldLocalizationsAlliancelocalizations, UnknownIdeologiesUseFallbackIdeology)  // NOLINT(cert-err58-cpp)
{
   const AllianceLocalizations alliance_localizations({
       .names_by_ideology = {{"neutrality", {{{"english", "Coalition"}}}}},
       .fallback_ideology = "neutrality",
   });

   EXPECT_EQ(alliance_localizations.PickFactionNames(Country({.tag = "TAG", .ideology = "modded_ideology"})),
       std::make_optional(FactionNames{{"english", "Coalition"}}));
}


TEST(Hoi4worldLocalizationsAlliancelocalizations, NoNamesWithoutIdeologyOrFallback)  // NOLINT(cert-err58-cpp)
{
   const AllianceLocalizations alliance_localizations({
       .names_by_ideology = {{"democratic", {{{"english", "Alliance"}}}}},
       .fallback_ideology = "neutrality",
   });

   EXPECT_EQ(alliance_localizations.PickFactionNames(Country({.tag = "TAG", .ideology = "fascism"})), std::nullopt);
}


TEST(Hoi4worldLocalizationsAlliancelocalizations, AdjectiveReplacesPlaceholder)  // NOLINT(cert-err58-cpp)
{
   const AllianceLocalizations alliance_localizations({});
   commonItems::LocalizationBlock adjective_block("TAG_ADJ", "english");
   adjective_block.ModifyLocalization("english", "Testy");
   adjective_block.ModifyLocalization("spanish", "Pruebamente");
   adjective_block.ModifyLocalization("japanese", "テスト");
   adjective_block.ModifyLocalization("german", "Testisch");

   const commonItems::LocalizationBlock name_block =
       alliance_localizations.BuildFactionNameBlock("TAG_alliance_faction",
           adjective_block,
           {{"english", "$ADJ$ Alliance"}, {"spanish", "Alianza $ADJ$"}, {"japanese", "$ADJ$同盟"}});

   EXPECT_THAT(name_block.GetLocalizations(),
       testing::UnorderedElementsAre(testing::Pair("english", "Testy Alliance"),
           testing::Pair("spanish", "Alianza Pruebamente"),
           testing::Pair("japanese", "テスト同盟"),
           testing::Pair("german", "Testisch Alliance")));
}


TEST(Hoi4worldLocalizationsAlliancelocalizations, NamesWithoutPlaceholderStandAlone)  // NOLINT(cert-err58-cpp)
{
   const AllianceLocalizations alliance_localizations({});
   commonItems::LocalizationBlock adjective_block("TAG_ADJ", "english");
   adjective_block.ModifyLocalization("english", "Testy");
   adjective_block.ModifyLocalization("spanish", "Pruebamente");

   const commonItems::LocalizationBlock name_block =
       alliance_localizations.BuildFactionNameBlock("TAG_alliance_faction",
           adjective_block,
           {{"english", "Axis"}, {"spanish", "Eje"}});

   EXPECT_THAT(name_block.GetLocalizations(),
       testing::UnorderedElementsAre(testing::Pair("english", "Axis"), testing::Pair("spanish", "Eje")));
}

}  // namespace hoi4
