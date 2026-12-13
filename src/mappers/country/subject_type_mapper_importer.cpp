#include "src/mappers/country/subject_type_mapper_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>



mappers::SubjectTypeMapper mappers::ImportSubjectTypeMapper(const std::filesystem::path& mapping_file)
{
   std::map<std::string, std::string> subject_types_to_autonomous_states;

   commonItems::parser file_parser;
   file_parser.registerRegex(commonItems::catchallRegex,
       [&subject_types_to_autonomous_states](const std::string& subject_type, std::istream& input_stream) {
          subject_types_to_autonomous_states.emplace(subject_type, commonItems::getString(input_stream));
       });

   file_parser.parseFile(mapping_file);

   return SubjectTypeMapper(subject_types_to_autonomous_states);
}
