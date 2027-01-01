#ifndef SRC_VIC3WORLD_TREATIES_TREATYIMPORTER_H
#define SRC_VIC3WORLD_TREATIES_TREATYIMPORTER_H



#include <external/commonItems/Parser.h>

#include <istream>
#include <optional>

#include "src/vic3_world/treaties/treaty.h"



namespace vic3
{

class TreatyImporter
{
  public:
   TreatyImporter();

   [[nodiscard]] Treaty ImportTreaty(std::istream& input_stream);

  private:
   commonItems::parser treaty_parser_;

   std::optional<int> first_country_;
   std::optional<int> second_country_;
   bool has_withdrawn_countries_ = false;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_TREATIES_TREATYIMPORTER_H
