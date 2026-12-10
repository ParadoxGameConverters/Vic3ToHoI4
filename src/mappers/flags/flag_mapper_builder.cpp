#include "src/mappers/flags/flag_mapper_builder.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/OSCompatibilityLayer.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <filesystem>
#include <map>
#include <string>



using std::filesystem::path;



namespace
{

const std::vector<std::string> kIdeologies{"communism", "democratic", "fascism", "neutrality"};


}  // namespace


namespace mappers
{

void FlagMapperBuilder::ReadConfig(const path& config_file)
{
   commonItems::parser config_parser;
   config_parser.registerKeyword("forbid", [&](std::istream& input_stream) {
      forbid_.insert(commonItems::getString(input_stream));
   });
   config_parser.registerKeyword("custom_flags", [&](std::istream& input_stream) {
      custom_flag_folder_ = commonItems::getString(input_stream);
   });
   // TODO: Add a 'force' keyword to allow tag-to-flag mappings without copying flags to blank_mod.
   config_parser.parseFile(config_file);
}


bool FlagMapperBuilder::CreateTargetFolders(const path& output_name)
{
   // The folders may already exist with custom flags from the blank mod, so don't clear them.
   base_folder_ = "output" / output_name / "gfx/flags";
   create_directories(base_folder_);
   if (!commonItems::DoesFolderExist(base_folder_))
   {
      Log(LogLevel::Warning) << "Could not create flags folder.";
      return false;
   }
   create_directories(base_folder_ / "small");
   if (!commonItems::DoesFolderExist(base_folder_ / "small"))
   {
      Log(LogLevel::Warning) << "Could not create small flags folder.";
      return false;
   }
   create_directories(base_folder_ / "medium");
   if (!commonItems::DoesFolderExist(base_folder_ / "medium"))
   {
      Log(LogLevel::Warning) << "Could not create medium flags folder.";
      return false;
   }

   return true;
}


FlagMapper FlagMapperBuilder::Build(const commonItems::ModFilesystem& hoi4_mod_filesystem)
{
   std::map<std::string, std::vector<path>> available_flags;
   std::set<std::string> custom_flags;
   // Check if there are custom flags in blank mod.
   Log(LogLevel::Info) << "Custom flag folder: " << custom_flag_folder_;
   if (!custom_flag_folder_.empty() && commonItems::DoesFolderExist(custom_flag_folder_))
   {
      Log(LogLevel::Info) << "  Exists.";
      for (const auto& filename: commonItems::GetAllFilesInFolder(custom_flag_folder_))
      {
         // Ignore non-tga files.
         if (filename.extension() != ".tga")
         {
            continue;
         }
         const auto& tag = filename.stem().string();
         // Will be removed later when notified of tag list.
         Log(LogLevel::Info) << "  Found tag " << tag << " at " << filename.string();
         custom_flags.insert(tag);
         forbid_.insert(tag);
      }
   }

   // Find all flags in HoI mod, by tag.
   std::map<std::string, std::map<std::string, path>> flags_by_tag;
   for (const auto& file: hoi4_mod_filesystem.GetAllFilesInFolder("gfx/flags"))
   {
      const auto& name = file.stem().string();
      if (name.size() < 3)
      {
         continue;
      }
      flags_by_tag[name.substr(0, 3)].emplace(name, file);
   }

   // A tag's flags can be used if it has a base flag or a flag for every ideology. Most HoI4 tags only have the
   // ideology flags.
   for (const auto& [tag, flags]: flags_by_tag)
   {
      if (forbid_.contains(tag))
      {
         continue;
      }

      std::vector<path> flags_to_use;
      if (const auto base_flag = flags.find(tag); base_flag != flags.end())
      {
         flags_to_use.push_back(base_flag->second);
      }
      int ideology_flags = 0;
      for (const auto& ideology: kIdeologies)
      {
         if (const auto ideology_flag = flags.find(fmt::format("{}_{}", tag, ideology)); ideology_flag != flags.end())
         {
            flags_to_use.push_back(ideology_flag->second);
            ++ideology_flags;
         }
      }
      if (flags.contains(tag) || ideology_flags == static_cast<int>(kIdeologies.size()))
      {
         available_flags.emplace(tag, flags_to_use);
      }
   }
   FlagMapper flag_mapper(base_folder_, available_flags, custom_flags);
   return flag_mapper;
}


}  // namespace mappers
