#include "src/hoi4_world/countries/hoi4_country_colors.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <optional>
#include <vector>



namespace
{

constexpr float kMinimumBrightness = 70.0F;  // of 255
constexpr float kMinimumDistance = 12.0F;    // between any two colors, of 441
constexpr float kRelatedDistance = 30.0F;    // between a subject or splinter and the country it comes from
constexpr int kMaximumShifts = 24;


bool IsUsable(const commonItems::Color& color)
{
   return hoi4::GetBrightness(color) >= kMinimumBrightness;
}


commonItems::Color Brighten(const commonItems::Color& color)
{
   commonItems::Color brightened = color;
   for (int i = 0; i < 20 && !IsUsable(brightened); ++i)
   {
      const auto& [hue, saturation, value] = brightened.getHsvComponents();
      brightened = commonItems::Color(std::array{hue, saturation * 0.95F, std::min(1.0F, value + 0.05F)});
   }
   return brightened;
}


// A color for a country with nothing to go by, the same for the same tag every time.
commonItems::Color MakeColor(const std::string& tag)
{
   const int hash = std::accumulate(tag.begin(), tag.end(), 0, [](const int sum, const char character) {
      return ((sum * 31) + character) % 360;
   });
   const float hue = static_cast<float>(hash) / 360.0F;
   return commonItems::Color(std::array{hue, 0.55F, 0.75F});
}


// Steps around the original color: alternately lighter and darker, drifting in hue.
commonItems::Color Shift(const commonItems::Color& color, const int step)
{
   const auto& [hue, saturation, value] = color.getHsvComponents();
   const float direction = step % 2 == 0 ? 1.0F : -1.0F;
   const int rung = (step + 1) / 2;
   const auto amount = static_cast<float>(rung);
   float new_hue = hue + (direction * 0.02F * amount);
   new_hue -= std::floor(new_hue);
   const float new_value = std::clamp(value + (direction * 0.07F * amount), 0.35F, 1.0F);
   const float new_saturation = std::clamp(saturation - (0.03F * amount), 0.2F, 1.0F);
   return commonItems::Color(std::array{new_hue, new_saturation, new_value});
}


std::optional<commonItems::Color> FindRelatedColor(const hoi4::Country& country,
    const std::map<std::string, commonItems::Color>& placed_colors,
    const std::map<std::string, hoi4::Country>& countries)
{
   if (const auto& overlord = country.GetOverlord(); overlord)
   {
      if (const auto color = placed_colors.find(*overlord); color != placed_colors.end())
      {
         return color->second;
      }
   }

   // Otherwise the country sharing the most primary cultures, as revolts and other splinters usually do. Of those, the
   // largest, as that's most likely the one they split from.
   std::optional<commonItems::Color> related_color;
   std::pair<int, int> best_match{0, 0};  // shared cultures, owned states
   for (const auto& [tag, color]: placed_colors)
   {
      const auto other = countries.find(tag);
      if (other == countries.end())
      {
         continue;
      }
      const int shared =
          static_cast<int>(std::ranges::count_if(country.GetPrimaryCultures(), [&other](const std::string& culture) {
             return other->second.GetPrimaryCultures().contains(culture);
          }));
      const std::pair match{shared, static_cast<int>(other->second.GetOwnedStates().size())};
      if (shared > 0 && match > best_match)
      {
         best_match = match;
         related_color = color;
      }
   }
   return related_color;
}


// Whether a color can be told apart from every color already placed, and is far enough from the color of the country
// it comes from, if any.
bool IsDistinct(const commonItems::Color& candidate,
    const std::map<std::string, commonItems::Color>& placed_colors,
    const std::optional<commonItems::Color>& related_color)
{
   if (related_color && hoi4::GetDistance(candidate, *related_color) < kRelatedDistance)
   {
      return false;
   }
   return std::ranges::all_of(placed_colors, [&candidate](const auto& placed) {
      return hoi4::GetDistance(candidate, placed.second) >= kMinimumDistance;
   });
}


commonItems::Color MakeDistinct(const commonItems::Color& color,
    const std::map<std::string, commonItems::Color>& placed_colors,
    const std::optional<commonItems::Color>& related_color = std::nullopt)
{
   if (IsDistinct(color, placed_colors, related_color))
   {
      return color;
   }
   for (int step = 1; step <= kMaximumShifts; ++step)
   {
      if (const commonItems::Color shifted = Brighten(Shift(color, step));
          IsDistinct(shifted, placed_colors, related_color))
      {
         return shifted;
      }
   }
   return color;
}

}  // namespace



float hoi4::GetBrightness(const commonItems::Color& color)
{
   return (0.299F * static_cast<float>(color.r())) + (0.587F * static_cast<float>(color.g())) +
          (0.114F * static_cast<float>(color.b()));
}


float hoi4::GetDistance(const commonItems::Color& one, const commonItems::Color& two)
{
   const auto red = static_cast<float>(one.r() - two.r());
   const auto green = static_cast<float>(one.g() - two.g());
   const auto blue = static_cast<float>(one.b() - two.b());
   return std::sqrt((red * red) + (green * green) + (blue * blue));
}


void hoi4::AdjustCountryColors(std::map<std::string, Country>& countries)
{
   std::map<std::string, commonItems::Color> placed_colors;

   // Countries with a usable color of their own and no overlord keep it if they can, and go first so others are
   // adjusted around them.
   std::vector<std::string> second_pass;
   for (auto& [tag, country]: countries)
   {
      if (!IsUsable(country.GetColor()) || country.GetOverlord())
      {
         second_pass.push_back(tag);
         continue;
      }
      const commonItems::Color color = MakeDistinct(country.GetColor(), placed_colors);
      country.SetColor(color);
      placed_colors.emplace(tag, color);
   }

   for (const std::string& tag: second_pass)
   {
      Country& country = countries.at(tag);
      commonItems::Color color = country.GetColor();
      std::optional<commonItems::Color> related_color;
      if (country.GetOverlord())
      {
         related_color = FindRelatedColor(country, placed_colors, countries);
      }
      if (!IsUsable(color))
      {
         if (color.s() < 0.2F)
         {
            // Black or near-black means there was no real color to begin with.
            related_color = FindRelatedColor(country, placed_colors, countries);
            color = related_color.value_or(MakeColor(tag));
         }
         color = Brighten(color);
      }
      color = MakeDistinct(color, placed_colors, related_color);
      country.SetColor(color);
      placed_colors.emplace(tag, color);
   }
}
