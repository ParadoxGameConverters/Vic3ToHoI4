#ifndef SRC_HOI4WORLD_POWERBLOCS_HOI4POWERBLOCSCONVERTER_H
#define SRC_HOI4WORLD_POWERBLOCS_HOI4POWERBLOCSCONVERTER_H



#include <map>
#include <set>
#include <string>

#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/mappers/country/country_mapper.h"
#include "src/vic3_world/power_blocs/power_bloc.h"



namespace hoi4
{

// Gives each independent member of an active Vic3 power bloc the tag of the bloc's leader, and gives each leader with
// at least one such member its bloc. Subjects are left out: they follow their overlord.
void AssignPowerBlocs(const std::map<int, vic3::PowerBloc>& vic3_power_blocs,
    const mappers::CountryMapper& country_mapper,
    std::map<std::string, Country>& countries);


}  // namespace hoi4



#endif  // SRC_HOI4WORLD_POWERBLOCS_HOI4POWERBLOCSCONVERTER_H
