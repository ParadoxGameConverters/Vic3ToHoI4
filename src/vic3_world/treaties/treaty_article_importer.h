#ifndef SRC_VIC3WORLD_TREATIES_TREATYARTICLEIMPORTER_H
#define SRC_VIC3WORLD_TREATIES_TREATYARTICLEIMPORTER_H



#include <external/commonItems/Parser.h>

#include <istream>
#include <string>

#include "src/vic3_world/treaties/treaty_article.h"



namespace vic3
{

class TreatyArticleImporter
{
  public:
   TreatyArticleImporter();

   [[nodiscard]] TreatyArticle ImportTreatyArticle(std::istream& input_stream);

  private:
   commonItems::parser treaty_article_parser_;

   std::string article_;
   int treaty_ = 0;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_TREATIES_TREATYARTICLEIMPORTER_H
