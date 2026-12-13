#ifndef SRC_HOI4WORLD_SOUNDS_SOUNDEFFECTSCREATOR_H
#define SRC_HOI4WORLD_SOUNDS_SOUNDEFFECTSCREATOR_H



#include <map>
#include <string>
#include <vector>

#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/hoi4_world/sounds/sound_effect.h"
#include "src/hoi4_world/sounds/voices_importer.h"
#include "src/mappers/culture/culture_voices_mapper.h"
#include "src/vic3_world/cultures/culture_definition.h"



namespace hoi4
{

// Gives the infantry of countries HoI4 doesn't voice the voices of their primary cultures.
std::vector<SoundEffect> CreateSoundEffects(const std::map<std::string, Country>& countries,
    const std::map<std::string, vic3::CultureDefinition>& cultures,
    const mappers::CultureVoicesMapper& culture_voices_mapper,
    const Voices& voices);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_SOUNDS_SOUNDEFFECTSCREATOR_H
