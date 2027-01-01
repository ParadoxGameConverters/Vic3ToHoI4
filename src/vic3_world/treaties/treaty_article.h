#ifndef SRC_VIC3WORLD_TREATIES_TREATYARTICLE_H
#define SRC_VIC3WORLD_TREATIES_TREATYARTICLE_H



#include <compare>
#include <string>
#include <utility>



namespace vic3
{

// An article of a treaty, from the save's treaty_article_manager, e.g. an alliance or a defensive pact.
class TreatyArticle
{
  public:
   TreatyArticle(std::string article, int treaty): article_(std::move(article)), treaty_(treaty) {}

   [[nodiscard]] const std::string& GetArticle() const { return article_; }
   [[nodiscard]] int GetTreaty() const { return treaty_; }

   [[nodiscard]] std::strong_ordering operator<=>(const TreatyArticle&) const = default;

  private:
   std::string article_;
   int treaty_ = 0;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_TREATIES_TREATYARTICLE_H
