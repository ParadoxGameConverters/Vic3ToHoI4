#ifndef SRC_VIC3WORLD_WARS_CIVILWARIMPORTER_H
#define SRC_VIC3WORLD_WARS_CIVILWARIMPORTER_H



#include <external/commonItems/Parser.h>

#include <istream>
#include <optional>

#include "src/vic3_world/wars/pending_civil_war.h"



namespace vic3
{

class CivilWarImporter
{
  public:
   CivilWarImporter();

   // Returns the civil war only if it has not yet broken out
   std::optional<PendingCivilWar> ImportCivilWar(std::istream& input);

  private:
   commonItems::parser civil_war_parser_;

   std::optional<int> origin_country_;
   bool is_pending_ = true;
   float progress_ = 0.0F;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_WARS_CIVILWARIMPORTER_H
