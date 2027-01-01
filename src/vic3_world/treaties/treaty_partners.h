#ifndef SRC_VIC3WORLD_TREATIES_TREATYPARTNERS_H
#define SRC_VIC3WORLD_TREATIES_TREATYPARTNERS_H



#include <map>
#include <set>
#include <string_view>
#include <utility>

#include "src/vic3_world/treaties/treaty.h"
#include "src/vic3_world/treaties/treaty_article.h"



namespace vic3
{

// Pairs of countries bound by an article of the given type, such as "alliance" or "defensive_pact", the lower
// country number first. Since Vic3 1.9 alliances and defensive pacts are treaty articles, not pacts.
// Treaties some country has withdrawn from, and treaties without two different countries, are skipped.
std::set<std::pair<int, int>> FindTreatyPartners(const std::map<int, Treaty>& treaties,
    const std::map<int, TreatyArticle>& treaty_articles,
    std::string_view article_type);

}  // namespace vic3



#endif  // SRC_VIC3WORLD_TREATIES_TREATYPARTNERS_H
