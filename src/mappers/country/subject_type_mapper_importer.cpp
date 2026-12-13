#include "src/mappers/country/subject_type_mapper_importer.h"

#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>

#include <algorithm>
#include <iterator>
#include <vector>



namespace
{

class SubjectTypeLinkImporter
{
  public:
   SubjectTypeLinkImporter()
   {
      parser_.registerKeyword("hoi4", [this](std::istream& input_stream) {
         autonomous_state_ = commonItems::getString(input_stream);
      });
      parser_.registerKeyword("vic3", [this](std::istream& input_stream) {
         subject_types_.push_back(commonItems::getString(input_stream));
      });
      parser_.IgnoreAndLogUnregisteredItems();
   }

   void ImportLink(std::istream& input_stream, std::map<std::string, std::string>& subject_types_to_autonomous_states)
   {
      autonomous_state_.clear();
      subject_types_.clear();
      parser_.parseStream(input_stream);

      std::ranges::transform(subject_types_,
          std::inserter(subject_types_to_autonomous_states, subject_types_to_autonomous_states.end()),
          [this](const std::string& subject_type) {
             return std::make_pair(subject_type, autonomous_state_);
          });
   }

  private:
   commonItems::parser parser_;

   std::string autonomous_state_;
   std::vector<std::string> subject_types_;
};

}  // namespace



mappers::SubjectTypeMapper mappers::ImportSubjectTypeMapper(const std::filesystem::path& mapping_file)
{
   std::map<std::string, std::string> subject_types_to_autonomous_states;

   SubjectTypeLinkImporter link_importer;
   commonItems::parser file_parser;
   file_parser.registerKeyword("link",
       [&link_importer, &subject_types_to_autonomous_states](std::istream& input_stream) {
          link_importer.ImportLink(input_stream, subject_types_to_autonomous_states);
       });
   file_parser.IgnoreAndLogUnregisteredItems();

   file_parser.parseFile(mapping_file);

   return SubjectTypeMapper(subject_types_to_autonomous_states);
}
