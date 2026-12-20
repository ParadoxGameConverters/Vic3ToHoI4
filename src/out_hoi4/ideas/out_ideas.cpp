#include "src/out_hoi4/ideas/out_ideas.h"

#include <external/fmt/include/fmt/format.h>

#include <fstream>
#include <map>
#include <ranges>
#include <string>
#include <utility>

#include "src/hoi4_world/characters/hoi4_characters_converter.h"



using std::filesystem::path;



namespace
{

// HoI4 shows a question mark for an idea without a picture, so use a generic portrait that fits the country.
std::string GetMonarchIdeaPicture(const std::string& graphical_culture, bool is_female)
{
   // graphical culture -> {male picture, female picture}
   static const std::map<std::string, std::pair<std::string, std::string>> kPictures{
       {"african_gfx", {"generic_political_advisor_african_1", "generic_political_advisor_female_africa"}},
       {"asian_gfx", {"generic_political_advisor_asia_1", "generic_political_advisor_female_asia"}},
       {"middle_eastern_gfx", {"generic_political_advisor_arab_1", "generic_political_advisor_female_arab"}},
       {"southamerican_gfx",
           {"generic_political_advisor_south_america_1", "generic_political_advisor_female_south_america"}},
   };

   const auto pictures = kPictures.find(graphical_culture);
   if (pictures == kPictures.end())
   {
      return is_female ? "generic_political_advisor_female_europe" : "generic_political_advisor_europe_2";
   }
   return is_female ? pictures->second.second : pictures->second.first;
}

}  // namespace



void out::OutputMonarchIdeas(const path& output_name,
    const std::map<std::string, hoi4::Country>& countries,
    const std::map<int, hoi4::Character>& characters)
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
      monarch_ideas << fmt::format("\t\t\tpicture = {}\n",
          GetMonarchIdeaPicture(country.GetGraphicsBlock().graphical_culture, monarch_itr->second.IsFemale()));
      monarch_ideas << "\n";
      monarch_ideas << "\t\t\ttraits = { popular_figurehead }\n";
      monarch_ideas << "\t\t}\n";
   }

   monarch_ideas << "\t}\n";
   monarch_ideas << "}\n";

   monarch_ideas.close();
}