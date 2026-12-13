#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <sstream>

#include "src/vic3_world/treaties/treaty_article_importer.h"



namespace vic3
{

TEST(Vic3WorldTreatiesTreatyArticleImporter, DefaultsAreDefaulted)  // NOLINT(cert-err58-cpp)
{
   TreatyArticleImporter importer;
   std::stringstream input;
   input << R"(
{
}
)";

   const TreatyArticle treaty_article = importer.ImportTreatyArticle(input);

   EXPECT_TRUE(treaty_article.GetArticle().empty());
   EXPECT_EQ(treaty_article.GetTreaty(), 0);
}


TEST(Vic3WorldTreatiesTreatyArticleImporter, TreatyArticleCanBeImported)  // NOLINT(cert-err58-cpp)
{
   TreatyArticleImporter importer;
   std::stringstream input;
   input << R"(
{
	article="money_transfer"
	treaty=100663399
	source_country=201
	target_country=16777802
	inputs={
		{
			quantity=1000
		}
	}
}
)";

   const TreatyArticle treaty_article = importer.ImportTreatyArticle(input);

   EXPECT_EQ(treaty_article.GetArticle(), "money_transfer");
   EXPECT_EQ(treaty_article.GetTreaty(), 100663399);
}


TEST(Vic3WorldTreatiesTreatyArticleImporter, ImporterIsResetBetweenTreatyArticles)  // NOLINT(cert-err58-cpp)
{
   TreatyArticleImporter importer;
   std::stringstream input_one;
   input_one << R"({ article="alliance" treaty=5 })";
   std::stringstream input_two;
   input_two << "{ }";

   [[maybe_unused]] const TreatyArticle treaty_article_one = importer.ImportTreatyArticle(input_one);
   const TreatyArticle treaty_article_two = importer.ImportTreatyArticle(input_two);

   EXPECT_TRUE(treaty_article_two.GetArticle().empty());
   EXPECT_EQ(treaty_article_two.GetTreaty(), 0);
}

}  // namespace vic3
