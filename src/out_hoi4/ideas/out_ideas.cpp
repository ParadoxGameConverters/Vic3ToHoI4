#include "src/out_hoi4/ideas/out_ideas.h"

#include <external/fmt/include/fmt/format.h>

#include <fstream>
#include <optional>
#include <ranges>
#include <string>

#include "src/hoi4_world/characters/hoi4_characters_converter.h"



using std::filesystem::path;



namespace
{

// HoI4 shows a question mark for an idea without a picture.
std::optional<std::string> GetMonarchIdeaPicture(const std::string& graphical_culture,
    bool is_female,
    const mappers::MonarchIdeaPicturesMap& monarch_idea_pictures)
{
   auto pictures = monarch_idea_pictures.find(graphical_culture);
   if (pictures == monarch_idea_pictures.end())
   {
      pictures = monarch_idea_pictures.find("western_european_gfx");
   }
   if (pictures == monarch_idea_pictures.end())
   {
      return std::nullopt;
   }
   return is_female ? pictures->second.female : pictures->second.male;
}

}  // namespace



void out::OutputMonarchIdeas(const path& output_name,
    const std::map<std::string, hoi4::Country>& countries,
    const std::map<int, hoi4::Character>& characters,
    const mappers::MonarchIdeaPicturesMap& monarch_idea_pictures)
{
   const path monarch_ideas_file_name = "output" / output_name / "common/ideas/_monarchs.txt";
   std::ofstream monarch_ideas(monarch_ideas_file_name);
   if (!monarch_ideas.is_open())
   {
      throw std::runtime_error(fmt::format("Could not create {}", monarch_ideas_file_name.string()));
   }

   monarch_ideas << "ideas = {\n";
   monarch_ideas << "\tcountry = {\n";

   for (const auto& [tag, country]: countries)
   {
      const std::optional<int64_t>& monarch_idea_id = country.GetMonarchIdeaIds();
      if (!monarch_idea_id.has_value())
      {
         continue;
      }

      const auto monarch_itr = characters.find(static_cast<int>(*monarch_idea_id));
      if (monarch_itr == characters.end())
      {
         continue;
      }

      const std::string monarch_idea_name = hoi4::GetMonarchIdeaName(tag, monarch_itr->second);

      monarch_ideas << fmt::format("\t\t{} = {{\n", monarch_idea_name);
      monarch_ideas << "\t\t\tallowed = {\n";
      monarch_ideas << fmt::format("\t\t\t\toriginal_tag = {}\n", tag);
      monarch_ideas << "\t\t\t}\n";
      monarch_ideas << "\n";
      monarch_ideas << "\t\t\tallowed_civil_war = {\n";
      monarch_ideas << fmt::format("\t\t\t\toriginal_tag = {}\n", tag);
      monarch_ideas << "\t\t\t\thas_government = democratic\n";
      monarch_ideas << "\t\t\t}\n";
      monarch_ideas << "\n";
      monarch_ideas << "\t\t\tremoval_cost = -1\n";
      monarch_ideas << "\n";
      if (const std::optional<std::string> picture = GetMonarchIdeaPicture(country.GetGraphicsBlock().graphical_culture,
              monarch_itr->second.IsFemale(),
              monarch_idea_pictures);
          picture.has_value())
      {
         monarch_ideas << fmt::format("\t\t\tpicture = {}\n", *picture);
         monarch_ideas << "\n";
      }
      monarch_ideas << "\t\t\ttraits = { popular_figurehead }\n";
      monarch_ideas << "\t\t}\n";
   }

   monarch_ideas << "\t}\n";
   monarch_ideas << "}\n";

   monarch_ideas.close();
}