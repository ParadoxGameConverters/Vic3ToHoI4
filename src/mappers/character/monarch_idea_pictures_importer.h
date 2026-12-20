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

}  // namespace mappers



#endif  // SRC_MAPPERS_CHARACTER_MONARCHIDEAPICTURESIMPORTER_H
