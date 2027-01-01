#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/treaties/treaty_partners.h"



namespace vic3
{

TEST(Vic3WorldTreatiesTreatyPartners, NoPartnersWithoutArticles)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, Treaty> treaties{{1, Treaty({.first_country = 30, .second_country = 4})}};

   EXPECT_TRUE(FindTreatyPartners(treaties, {}, "alliance").empty());
}


TEST(Vic3WorldTreatiesTreatyPartners, PartnersAreFoundByArticleType)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, Treaty> treaties{
       {1, Treaty({.first_country = 30, .second_country = 4})},
       {2, Treaty({.first_country = 6, .second_country = 3})},
       {3, Treaty({.first_country = 7, .second_country = 8})},
   };
   const std::map<int, TreatyArticle> treaty_articles{
       {10, TreatyArticle("alliance", 1)},
       {11, TreatyArticle("defensive_pact", 2)},
       {12, TreatyArticle("alliance", 3)},
       {13, TreatyArticle("money_transfer", 3)},
   };

   EXPECT_THAT(FindTreatyPartners(treaties, treaty_articles, "alliance"),
       testing::ElementsAre(std::pair{4, 30}, std::pair{7, 8}));
   EXPECT_THAT(FindTreatyPartners(treaties, treaty_articles, "defensive_pact"), testing::ElementsAre(std::pair{3, 6}));
}


TEST(Vic3WorldTreatiesTreatyPartners, TreatiesWithWithdrawnCountriesAreSkipped)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, Treaty> treaties{
       {1, Treaty({.first_country = 30, .second_country = 4, .has_withdrawn_countries = true})}};
   const std::map<int, TreatyArticle> treaty_articles{{10, TreatyArticle("alliance", 1)}};

   EXPECT_TRUE(FindTreatyPartners(treaties, treaty_articles, "alliance").empty());
}


TEST(Vic3WorldTreatiesTreatyPartners, TreatiesWithoutTwoCountriesAreSkipped)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, Treaty> treaties{
       {1, Treaty({.second_country = 4})},
       {2, Treaty({.first_country = 30})},
       {3, Treaty({.first_country = 5, .second_country = 5})},
   };
   const std::map<int, TreatyArticle> treaty_articles{
       {10, TreatyArticle("alliance", 1)},
       {11, TreatyArticle("alliance", 2)},
       {12, TreatyArticle("alliance", 3)},
   };

   EXPECT_TRUE(FindTreatyPartners(treaties, treaty_articles, "alliance").empty());
}


TEST(Vic3WorldTreatiesTreatyPartners, ArticlesWithMissingTreatiesAreSkipped)  // NOLINT(cert-err58-cpp)
{
   const std::map<int, TreatyArticle> treaty_articles{{10, TreatyArticle("alliance", 1)}};

   EXPECT_TRUE(FindTreatyPartners({}, treaty_articles, "alliance").empty());
}

}  // namespace vic3
