#include "src/out_hoi4/portraits/out_portrait_paths.h"

#include <external/fmt/include/fmt/format.h>

namespace
{
std::string GetIndentation(const int indentation)
{
   return fmt::format("{:\t>{}}", "", indentation);
}
void CloseBrackets(std::ostream& out, const int indentation)
{
   out << fmt::format("{}}}\n", GetIndentation(indentation));
}

void OutPathVector(std::ostream& out, const std::vector<std::string>& path_vector, const int indentation)
{
   for (const auto& path: path_vector)
   {
      out << fmt::format("{}{}\n", GetIndentation(indentation), path);
   }
}

void OutGenderPathVector(std::ostream& out,
    const std::string& gender,
    const std::vector<std::string>& path_vector,
    const int indentation)
{
   out << fmt::format("{}{} = {{\n", GetIndentation(indentation), gender);
   OutPathVector(out, path_vector, indentation + 1);
   CloseBrackets(out, indentation);
}

void OutIdeologyPathVector(std::ostream& out,
    const std::string& ideology,
    const std::vector<std::string>& path_vector,
    const int indentation)
{
   out << fmt::format("{}{} = {{\n", GetIndentation(indentation), ideology);
   OutGenderPathVector(out, "male", path_vector, indentation + 1);
   CloseBrackets(out, indentation);
}

bool HasPaths(const mappers::PortraitPaths& portrait_paths, const std::string& key)
{
   const auto& itr = portrait_paths.find(key);
   return itr != portrait_paths.end() && !itr->second.empty();
}

void OutPortraitCategory(std::ostream& out,
    const mappers::PortraitPaths& portrait_paths,
    const std::string& out_name,
    const int indentation)
{
   // An empty category would hide the more general portraits HoI4 falls back to, so leave it out.
   if (!HasPaths(portrait_paths, out_name))
   {
      return;
   }

   out << fmt::format("{}{} = {{\n", GetIndentation(indentation), out_name);
   OutGenderPathVector(out, "male", portrait_paths.at(out_name), indentation + 1);
   CloseBrackets(out, indentation);
}

void OutPortraitCategory(std::ostream& out,
    const mappers::PortraitPaths& portrait_paths,
    const std::string& out_name,
    const int indentation,
    const std::vector<std::string>& genders)
{
   std::vector<std::string> genders_with_paths;
   for (const auto& gender: genders)
   {
      if (HasPaths(portrait_paths, fmt::format("{}_{}", out_name, gender)))
      {
         genders_with_paths.push_back(gender);
      }
   }
   if (genders_with_paths.empty())
   {
      return;
   }

   out << fmt::format("{}{} = {{\n", GetIndentation(indentation), out_name);
   for (const auto& gender: genders_with_paths)
   {
      OutGenderPathVector(out, gender, portrait_paths.at(fmt::format("{}_{}", out_name, gender)), indentation + 1);
   }
   CloseBrackets(out, indentation);
}

void OutPoliticalCategories(std::ostream& out, const mappers::PortraitPaths& portrait_paths)
{
   std::vector<std::string> ideologies_with_paths;
   for (const auto& ideology: {"communism", "democratic", "fascism", "neutrality"})
   {
      if (HasPaths(portrait_paths, fmt::format("leader_{}", ideology)))
      {
         ideologies_with_paths.emplace_back(ideology);
      }
   }
   if (ideologies_with_paths.empty())
   {
      return;
   }

   out << "\tpolitical = {\n";
   for (const auto& ideology: ideologies_with_paths)
   {
      OutIdeologyPathVector(out, ideology, portrait_paths.at(fmt::format("leader_{}", ideology)), 2);
   }
   CloseBrackets(out, 1);
}
}  // namespace

void mappers::OutPortraitPaths(std::ostream& out, const mappers::PortraitPaths& portrait_paths)
{
   OutPortraitCategory(out, portrait_paths, "army", 1);
   OutPortraitCategory(out, portrait_paths, "navy", 1);
   OutPoliticalCategories(out, portrait_paths);
   OutPortraitCategory(out, portrait_paths, "operative", 1, {"male", "female"});
   OutPortraitCategory(out, portrait_paths, "scientist", 1, {"male", "female"});
   if (HasPaths(portrait_paths, "female_leader"))
   {
      OutGenderPathVector(out, "female", portrait_paths.at("female_leader"), 1);
   }
}