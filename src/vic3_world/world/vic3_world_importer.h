#ifndef VIC3WORLD_WORLD_VIC3WORLDIMPORTER_H
#define VIC3WORLD_WORLD_VIC3WORLDIMPORTER_H



#include <external/commonItems/ModLoader/ModFilesystem.h>

#include <cstdint>
#include <map>
#include <string_view>
#include <vector>

#include "src/configuration/configuration.h"
#include "src/vic3_world/military/combat_unit.h"
#include "src/vic3_world/military/military_formation.h"
#include "src/vic3_world/world/vic3_world.h"



namespace vic3
{


World ImportWorld(const configuration::Configuration& configuration,
    const commonItems::ConverterVersion& converter_version);

// Groups the army formations (armies = true) or the navy formations (armies = false) by their country.
std::map<int, std::map<int64_t, MilitaryFormation>> GroupFormationsByCountry(
    const std::map<int64_t, MilitaryFormation>& military_formations,
    bool armies);

// Adds each combat unit to its formation, if its country and formation are in formations_by_country.
void AssignCombatUnitsToFormations(const std::vector<CombatUnit>& combat_units,
    std::map<int, std::map<int64_t, MilitaryFormation>>& formations_by_country);


}  // namespace vic3



#endif  // VIC3WORLD_WORLD_VIC3WORLDIMPORTER_H