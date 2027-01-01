#ifndef SRC_VIC3WORLD_TREATIES_TREATYARTICLESIMPORTER_H
#define SRC_VIC3WORLD_TREATIES_TREATYARTICLESIMPORTER_H



#include <istream>
#include <map>

#include "src/vic3_world/treaties/treaty_article.h"



namespace vic3
{

// Imports the save's treaty_article_manager, keyed by article id.
std::map<int, TreatyArticle> ImportTreatyArticles(std::istream& input_stream);

}  // namespace vic3



#endif  // SRC_VIC3WORLD_TREATIES_TREATYARTICLESIMPORTER_H
