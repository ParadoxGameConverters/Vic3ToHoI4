#ifndef SRC_HOI4WORLD_COUNTRIES_HOI4COUNTRYCOLORS_H
#define SRC_HOI4WORLD_COUNTRIES_HOI4COUNTRYCOLORS_H



#include <map>
#include <string>

#include "src/hoi4_world/countries/hoi4_country.h"



namespace hoi4
{

// How bright a color looks, from 0 to 255, weighting green over red over blue as eyes do.
float GetBrightness(const commonItems::Color& color);

// How far apart two colors are, from 0 to 441: the straight-line distance between them in RGB.
float GetDistance(const commonItems::Color& one, const commonItems::Color& two);

// Lightens colors too dark to read on the map, and shifts colors too close to another country's. Countries with no
// usable color of their own (subjects, revolts and other splinters) start from their overlord's or a related
// country's color, so they look alike but can still be told apart.
void AdjustCountryColors(std::map<std::string, Country>& countries);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_COUNTRIES_HOI4COUNTRYCOLORS_H
