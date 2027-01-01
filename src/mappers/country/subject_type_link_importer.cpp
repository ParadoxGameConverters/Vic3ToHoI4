#include "src/mappers/country/subject_type_link_importer.h"

#include <external/commonItems/ParserHelpers.h>

#include <algorithm>
#include <iterator>



mappers::SubjectTypeLinkImporter::SubjectTypeLinkImporter()
{
   parser_.registerKeyword("hoi4", [this](std::istream& input_stream) {
      autonomous_state_ = commonItems::getString(input_stream);
   });
   parser_.registerKeyword("vic3", [this](std::istream& input_stream) {
      subject_types_.push_back(commonItems::getString(input_stream));
   });
   parser_.IgnoreAndLogUnregisteredItems();
}


std::map<std::string, std::string> mappers::SubjectTypeLinkImporter::ImportLink(std::istream& input_stream)
{
   autonomous_state_.clear();
   subject_types_.clear();
   parser_.parseStream(input_stream);

   std::map<std::string, std::string> subject_types_to_autonomous_states;
   std::ranges::transform(subject_types_,
       std::inserter(subject_types_to_autonomous_states, subject_types_to_autonomous_states.end()),
       [this](const std::string& subject_type) {
          return std::make_pair(subject_type, autonomous_state_);
       });

   return subject_types_to_autonomous_states;
}
