#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/treaties/treaty_articles_importer.h"



namespace vic3
{

TEST(Vic3WorldTreatiesTreatyArticlesImporter, NoTreatyArticlesOnEmptyInput)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   const std::map<int, TreatyArticle> treaty_articles = ImportTreatyArticles(input);

   EXPECT_TRUE(treaty_articles.empty());
}


TEST(Vic3WorldTreatiesTreatyArticlesImporter, TreatyArticlesCanBeImported)  // NOLINT(cert-err58-cpp)
{
   std::stringstream input;
   input << R"(={
	database={
		117440512=none
		100663299={
			article="money_transfer"
			treaty=100663399
			source_country=201
			target_country=16777802
		}
		33554439={
			article="defensive_pact"
			treaty=33554438
			source_country=4294967295
			target_country=4294967295
		}
	}
})";
   const std::map<int, TreatyArticle> treaty_articles = ImportTreatyArticles(input);

   EXPECT_THAT(treaty_articles,
       testing::ElementsAre(testing::Pair(33554439, TreatyArticle("defensive_pact", 33554438)),
           testing::Pair(100663299, TreatyArticle("money_transfer", 100663399))));
}

}  // namespace vic3
