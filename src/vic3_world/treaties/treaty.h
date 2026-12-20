#ifndef SRC_VIC3WORLD_TREATIES_TREATY_H
#define SRC_VIC3WORLD_TREATIES_TREATY_H



#include <compare>
#include <optional>



namespace vic3
{

struct TreatyOptions
{
   std::optional<int> first_country;
   std::optional<int> second_country;
   bool has_withdrawn_countries = false;
};


// A treaty between two countries, from the save's treaty_manager. What the treaty does is in its articles.
class Treaty
{
  public:
   explicit Treaty(const TreatyOptions& options):
       first_country_(options.first_country),
       second_country_(options.second_country),
       has_withdrawn_countries_(options.has_withdrawn_countries)
   {
   }

   [[nodiscard]] std::optional<int> GetFirstCountry() const { return first_country_; }
   [[nodiscard]] std::optional<int> GetSecondCountry() const { return second_country_; }
   [[nodiscard]] bool HasWithdrawnCountries() const { return has_withdrawn_countries_; }

   [[nodiscard]] std::strong_ordering operator<=>(const Treaty&) const = default;

  private:
   std::optional<int> first_country_;
   std::optional<int> second_country_;
   bool has_withdrawn_countries_ = false;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_TREATIES_TREATY_H
