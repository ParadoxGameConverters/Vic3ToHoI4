#ifndef SRC_VIC3WORLD_WARS_WARPARTICIPANTSIMPORTER_H
#define SRC_VIC3WORLD_WARS_WARPARTICIPANTSIMPORTER_H



#include <external/commonItems/Parser.h>

#include <istream>
#include <optional>
#include <utility>
#include <vector>



namespace vic3
{

// Reads one war from the war_manager database. Returns the (country number, war support) of each participant, or
// nothing if the war has ended.
class WarParticipantsImporter
{
  public:
   WarParticipantsImporter();
   std::optional<std::vector<std::pair<int, float>>> ImportWarParticipants(std::istream& input);

  private:
   commonItems::parser war_parser_;
   commonItems::parser participant_parser_;

   std::vector<std::pair<int, float>> participants_;
   bool is_dead_ = false;
   std::optional<int> country_;
   std::optional<float> war_support_;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_WARS_WARPARTICIPANTSIMPORTER_H
