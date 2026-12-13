#ifndef SRC_MAPPERS_COUNTRY_SUBJECTTYPEMAPPERIMPORTER_H
#define SRC_MAPPERS_COUNTRY_SUBJECTTYPEMAPPERIMPORTER_H



#include <filesystem>

#include "src/mappers/country/subject_type_mapper.h"



namespace mappers
{

SubjectTypeMapper ImportSubjectTypeMapper(const std::filesystem::path& mapping_file);

}  // namespace mappers



#endif  // SRC_MAPPERS_COUNTRY_SUBJECTTYPEMAPPERIMPORTER_H
