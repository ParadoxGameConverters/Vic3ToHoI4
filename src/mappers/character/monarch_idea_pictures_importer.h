#ifndef SRC_MAPPERS_CHARACTER_MONARCHIDEAPICTURESIMPORTER_H
#define SRC_MAPPERS_CHARACTER_MONARCHIDEAPICTURESIMPORTER_H



#include <compare>
#include <filesystem>
#include <map>
#include <string>



namespace mappers
{

struct MonarchIdeaPictures
{
   std::string male;
   std::string female;

   std::strong_ordering operator<=>(const MonarchIdeaPictures&) const = default;
};


// graphical culture -> pictures
using MonarchIdeaPicturesMap = std::map<std::string, MonarchIdeaPictures>;

MonarchIdeaPicturesMap ImportMonarchIdeaPictures(const std::filesystem::path& mapping_file);

// Graphical cultures with no pictures of their own use those of western_european_gfx, and without those the vanilla
// generic European portraits.
std::string GetMonarchIdeaPicture(const MonarchIdeaPicturesMap& monarch_idea_pictures,
    const std::string& graphical_culture,
    bool is_female);

}  // namespace mappers



#endif  // SRC_MAPPERS_CHARACTER_MONARCHIDEAPICTURESIMPORTER_H
