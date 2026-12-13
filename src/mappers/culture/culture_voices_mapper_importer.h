#ifndef SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPERIMPORTER_H
#define SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPERIMPORTER_H



#include <filesystem>

#include "src/mappers/culture/culture_voices_mapper.h"



namespace mappers
{

CultureVoicesMapper ImportCultureVoicesMapper(const std::filesystem::path& mapping_file);

}  // namespace mappers



#endif  // SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPERIMPORTER_H
