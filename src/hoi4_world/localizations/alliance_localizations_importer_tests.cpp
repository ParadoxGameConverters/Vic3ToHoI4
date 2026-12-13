#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/hoi4_world/localizations/alliance_localizations_importer.h"



namespace hoi4
{

TEST(Hoi4worldLocalizationsAlliancelocalizationsimporter, MissingFileGivesNoNames)  // NOLINT(cert-err58-cpp)
{
   const AllianceLocalizations alliance_localizations = ImportAllianceLocalizations("missing_file.txt");

   EXPECT_TRUE(alliance_localizations.GetNamesByIdeology().empty());
   EXPECT_TRUE(alliance_localizations.GetNounFirstLanguages().empty());
   EXPECT_TRUE(alliance_localizations.GetNoSpaceLanguages().empty());
   EXPECT_TRUE(alliance_localizations.GetFallbackIdeology().empty());
}


TEST(Hoi4worldLocalizationsAlliancelocalizationsimporter, AllianceLocalizationsCanBeImported)  // NOLINT(cert-err58-cpp)
{
   const AllianceLocalizations alliance_localizations =
       ImportAllianceLocalizations("test_files/hoi4_world/localizations/alliance_localizations.txt");

   EXPECT_THAT(alliance_localizations.GetNamesByIdeology(),
       testing::UnorderedElementsAre(testing::Pair("democratic",
                                         std::vector<FactionNames>{
                                             {{"english", "Alliance"}, {"french", "Alliance"}, {"japanese", "同盟"}},
                                             {{"english", "Entente"}},
                                         }),
           testing::Pair("fascism", std::vector<FactionNames>{{{"english", "Axis"}, {"french", "Axe"}}})));
   EXPECT_THAT(alliance_localizations.GetNounFirstLanguages(), testing::UnorderedElementsAre("french", "spanish"));
   EXPECT_THAT(alliance_localizations.GetNoSpaceLanguages(), testing::UnorderedElementsAre("japanese"));
   EXPECT_EQ(alliance_localizations.GetFallbackIdeology(), "neutrality");
}


TEST(Hoi4worldLocalizationsAlliancelocalizationsimporter,
    LinksWithoutIdeologyAreSkippedWithWarning)  // NOLINT(cert-err58-cpp)
{
   std::stringstream log;
   std::streambuf* cout_buffer = std::cout.rdbuf();
   std::cout.rdbuf(log.rdbuf());

   const AllianceLocalizations alliance_localizations =
       ImportAllianceLocalizations("test_files/hoi4_world/localizations/alliance_localizations.txt");

   std::cout.rdbuf(cout_buffer);

   EXPECT_FALSE(alliance_localizations.GetNamesByIdeology().contains(""));
   EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] A faction name in alliance localizations has no ideology."));
}

}  // namespace hoi4
