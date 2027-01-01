#include "src/vic3_world/treaties/treaty_partners.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>

#include <algorithm>
#include <ranges>



std::set<std::pair<int, int>> vic3::FindTreatyPartners(const std::map<int, Treaty>& treaties,
    const std::map<int, TreatyArticle>& treaty_articles,
    std::string_view article_type)
{
   std::set<std::pair<int, int>> partners;
   for (const TreatyArticle& treaty_article: treaty_articles | std::views::values)
   {
      if (treaty_article.GetArticle() != article_type)
      {
         continue;
      }

      const auto treaty_itr = treaties.find(treaty_article.GetTreaty());
      if (treaty_itr == treaties.end())
      {
         Log(LogLevel::Warning) << fmt::format("Treaty {} for a {} could not be found.",
             treaty_article.GetTreaty(),
             treaty_article.GetArticle());
         continue;
      }

      const Treaty& treaty = treaty_itr->second;
      const std::optional<int> first_country = treaty.GetFirstCountry();
      const std::optional<int> second_country = treaty.GetSecondCountry();
      if (treaty.HasWithdrawnCountries() || !first_country.has_value() || !second_country.has_value() ||
          *first_country == *second_country)
      {
         continue;
      }
      partners.emplace(std::min(*first_country, *second_country), std::max(*first_country, *second_country));
   }

   return partners;
}
