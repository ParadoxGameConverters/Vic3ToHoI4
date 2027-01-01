#include "src/vic3_world/treaties/treaty_article_importer.h"

#include <external/commonItems/ParserHelpers.h>



vic3::TreatyArticleImporter::TreatyArticleImporter()
{
   treaty_article_parser_.registerKeyword("article", [this](std::istream& input_stream) {
      article_ = commonItems::getString(input_stream);
   });
   treaty_article_parser_.registerKeyword("treaty", [this](std::istream& input_stream) {
      treaty_ = static_cast<int>(commonItems::getLlong(input_stream));
   });
   treaty_article_parser_.IgnoreUnregisteredItems();
}


vic3::TreatyArticle vic3::TreatyArticleImporter::ImportTreatyArticle(std::istream& input_stream)
{
   article_.clear();
   treaty_ = 0;

   treaty_article_parser_.parseStream(input_stream);

   return {article_, treaty_};
}
