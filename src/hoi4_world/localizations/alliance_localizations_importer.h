#ifndef SRC_HOI4WORLD_LOCALIZATIONS_ALLIANCELOCALIZATIONSIMPORTER_H
#define SRC_HOI4WORLD_LOCALIZATIONS_ALLIANCELOCALIZATIONSIMPORTER_H



#include <filesystem>

#include "src/hoi4_world/localizations/alliance_localizations.h"



namespace hoi4
{

AllianceLocalizations ImportAllianceLocalizations(const std::filesystem::path& alliance_localizations_file);

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_LOCALIZATIONS_ALLIANCELOCALIZATIONSIMPORTER_H
