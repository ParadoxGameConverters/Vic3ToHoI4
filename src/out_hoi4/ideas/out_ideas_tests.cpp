#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

#include "src/out_hoi4/ideas/out_ideas.h"



namespace out
{

TEST(Outhoi4IdeasOutideas, MonarchIdeasGetPicturesForTheirGraphicalCulture)  // NOLINT(cert-err58-cpp)
{
   std::filesystem::create_directories("output/MonarchIdeasGetPictures/common/ideas");

   OutputMonarchIdeas("MonarchIdeasGetPictures",
       {
           {"ONE", hoi4::Country({.tag = "ONE", .monarch_idea_id = 1})},
           {"TWO",
               hoi4::Country({
                   .tag = "TWO",
                   .graphics_block = {.graphical_culture = "african_gfx"},
                   .monarch_idea_id = 2,
               })},
           {"THR",
               hoi4::Country({
                   .tag = "THR",
                   .graphics_block = {.graphical_culture = "asian_gfx"},
                   .monarch_idea_id = 3,
               })},
           {"FOU", hoi4::Country({.tag = "FOU"})},
       },
       {
           {1, hoi4::Character({.id = 1, .first_name = "King", .last_name = "One"})},
           {2, hoi4::Character({.id = 2, .first_name = "Queen", .last_name = "Two", .is_female = true})},
           {3, hoi4::Character({.id = 3, .first_name = "King", .last_name = "Three"})},
       },
       {
           {"western_european_gfx", {.male = "male_europe", .female = "female_europe"}},
           {"african_gfx", {.male = "male_africa", .female = "female_africa"}},
       });

   std::ifstream ideas_file("output/MonarchIdeasGetPictures/common/ideas/_monarchs.txt");
   ASSERT_TRUE(ideas_file.is_open());
   std::stringstream ideas;
   std::copy(std::istreambuf_iterator<char>(ideas_file),
       std::istreambuf_iterator<char>(),
       std::ostreambuf_iterator<char>(ideas));
   ideas_file.close();

   EXPECT_EQ(ideas.str(),
       "ideas = {\n"
       "\tcountry = {\n"
       "\t\tONE_King_One = {\n"
       "\t\t\tallowed = {\n"
       "\t\t\t\toriginal_tag = ONE\n"
       "\t\t\t}\n"
       "\n"
       "\t\t\tallowed_civil_war = {\n"
       "\t\t\t\toriginal_tag = ONE\n"
       "\t\t\t\thas_government = democratic\n"
       "\t\t\t}\n"
       "\n"
       "\t\t\tremoval_cost = -1\n"
       "\n"
       "\t\t\tpicture = male_europe\n"
       "\n"
       "\t\t\ttraits = { popular_figurehead }\n"
       "\t\t}\n"
       "\t\tTHR_King_Three = {\n"
       "\t\t\tallowed = {\n"
       "\t\t\t\toriginal_tag = THR\n"
       "\t\t\t}\n"
       "\n"
       "\t\t\tallowed_civil_war = {\n"
       "\t\t\t\toriginal_tag = THR\n"
       "\t\t\t\thas_government = democratic\n"
       "\t\t\t}\n"
       "\n"
       "\t\t\tremoval_cost = -1\n"
       "\n"
       "\t\t\tpicture = male_europe\n"
       "\n"
       "\t\t\ttraits = { popular_figurehead }\n"
       "\t\t}\n"
       "\t\tTWO_Queen_Two = {\n"
       "\t\t\tallowed = {\n"
       "\t\t\t\toriginal_tag = TWO\n"
       "\t\t\t}\n"
       "\n"
       "\t\t\tallowed_civil_war = {\n"
       "\t\t\t\toriginal_tag = TWO\n"
       "\t\t\t\thas_government = democratic\n"
       "\t\t\t}\n"
       "\n"
       "\t\t\tremoval_cost = -1\n"
       "\n"
       "\t\t\tpicture = female_africa\n"
       "\n"
       "\t\t\ttraits = { popular_figurehead }\n"
       "\t\t}\n"
       "\t}\n"
       "}\n");
}

}  // namespace out
