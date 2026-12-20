#ifndef SRC_OUTHOI4_IDEAS_OUTIDEAS_H
#define SRC_OUTHOI4_IDEAS_OUTIDEAS_H



#include <filesystem>

#include "src/hoi4_world/characters/hoi4_character.h"
#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/mappers/character/monarch_idea_pictures_importer.h"



namespace out
{

void OutputMonarchIdeas(const std::filesystem::path& output_name,
    const std::map<std::string, hoi4::Country>& countries,
    const std::map<int, hoi4::Character>& characters,
    const mappers::MonarchIdeaPicturesMap& monarch_idea_pictures);

}



#endif  // SRC_OUTHOI4_IDEAS_OUTIDEAS_H