#include "src/mappers/country/subject_type_mapper_importer.h"

#include <external/commonItems/Parser.h>

#include "src/mappers/country/subject_type_link_importer.h"



mappers::SubjectTypeMapper mappers::ImportSubjectTypeMapper(const std::filesystem::path& mapping_file)
{
   std::map<std::string, std::string> subject_types_to_autonomous_states;

   SubjectTypeLinkImporter link_importer;
   commonItems::parser file_parser;
   file_parser.registerKeyword("link",
       [&link_importer, &subject_types_to_autonomous_states](std::istream& input_stream) {
          // subject types that are already mapped keep their first mapping
          subject_types_to_autonomous_states.merge(link_importer.ImportLink(input_stream));
       });
   file_parser.IgnoreAndLogUnregisteredItems();

   file_parser.parseFile(mapping_file);

   return SubjectTypeMapper(subject_types_to_autonomous_states);
}
