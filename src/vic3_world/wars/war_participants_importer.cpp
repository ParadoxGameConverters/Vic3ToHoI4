#include "src/vic3_world/wars/war_participants_importer.h"

#include <external/commonItems/ParserHelpers.h>

#include <sstream>



vic3::WarParticipantsImporter::WarParticipantsImporter()
{
   participant_parser_.registerKeyword("country", [this](std::istream& input) {
      country_ = static_cast<int>(commonItems::getULlong(input));
   });
   participant_parser_.registerKeyword("war_support", [this](std::istream& input) {
      war_support_ = static_cast<float>(commonItems::getDouble(input));
   });
   participant_parser_.IgnoreUnregisteredItems();

   war_parser_.registerKeyword("war_participants", [this](std::istream& input) {
      for (const std::string& participant_blob: commonItems::blobList(input).getBlobs())
      {
         country_.reset();
         war_support_.reset();

         std::stringstream participant_stream;
         participant_stream << participant_blob;
         participant_parser_.parseStream(participant_stream);

         if (country_ && war_support_)
         {
            participants_.emplace_back(*country_, *war_support_);
         }
      }
   });
   war_parser_.registerKeyword("dead", [this](std::istream& input) {
      is_dead_ = commonItems::getString(input) == "yes";
   });
   war_parser_.IgnoreUnregisteredItems();
}


std::optional<std::vector<std::pair<int, float>>> vic3::WarParticipantsImporter::ImportWarParticipants(
    std::istream& input)
{
   participants_.clear();
   is_dead_ = false;

   war_parser_.parseStream(input);

   if (is_dead_)
   {
      return std::nullopt;
   }
   return participants_;
}
