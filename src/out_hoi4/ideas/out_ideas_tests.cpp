#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

#include "src/out_hoi4/ideas/out_ideas.h"



namespace out
{

TEST(Outhoi4IdeasOutideas, MonarchIdeasGetPicturesThatFitTheCountry)  // NOLINT(cert-err58-cpp)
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
           {"THR", hoi4::Country({.tag = "THR"})},
       },
       {
           {1, hoi4::Character({.id = 1, .first_name = "King", .last_name = "One"})},
           {2, hoi4::Character({.id = 2, .first_name = "Queen", .last_name = "Two", .is_female = true})},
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
       "\t\t\tpicture = generic_political_advisor_europe_2\n"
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
       "\t\t\tpicture = generic_political_advisor_female_africa\n"
       "\n"
       "\t\t\ttraits = { popular_figurehead }\n"
       "\t\t}\n"
       "\t}\n"
       "}\n");
}

}  // namespace out
