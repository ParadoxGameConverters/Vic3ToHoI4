#include "src/mappers/country/subject_type_mapper_importer.h"

#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>

#include <vector>



mappers::SubjectTypeMapper mappers::ImportSubjectTypeMapper(const std::filesystem::path& mapping_file)
{
   std::map<std::string, std::string> subject_types_to_autonomous_states;

   std::string autonomous_state;
   std::vector<std::string> subject_types;
   commonItems::parser link_parser;
   link_parser.registerKeyword("hoi4", [&autonomous_state](std::istream& input_stream) {
      autonomous_state = commonItems::getString(input_stream);
   });
   link_parser.registerKeyword("vic3", [&subject_types](std::istream& input_stream) {
      subject_types.push_back(commonItems::getString(input_stream));
   });
   link_parser.IgnoreAndLogUnregisteredItems();

   commonItems::parser file_parser;
   file_parser.registerKeyword("link",
       [&subject_types_to_autonomous_states, &autonomous_state, &subject_types, &link_parser](
           std::istream& input_stream) {
          autonomous_state.clear();
          subject_types.clear();
          link_parser.parseStream(input_stream);
          for (const std::string& subject_type: subject_types)
          {
             subject_types_to_autonomous_states.emplace(subject_type, autonomous_state);
          }
       });
   file_parser.IgnoreAndLogUnregisteredItems();

   file_parser.parseFile(mapping_file);

   return SubjectTypeMapper(subject_types_to_autonomous_states);
}
