#ifndef SRC_MAPPERS_COUNTRY_SUBJECTTYPELINKIMPORTER_H
#define SRC_MAPPERS_COUNTRY_SUBJECTTYPELINKIMPORTER_H



#include <external/commonItems/Parser.h>

#include <istream>
#include <map>
#include <string>
#include <vector>



namespace mappers
{

// Imports one link = { hoi4 = autonomous_state vic3 = subject_type ... } and returns its subject types mapped to the
// autonomous state.
class SubjectTypeLinkImporter
{
  public:
   SubjectTypeLinkImporter();

   std::map<std::string, std::string> ImportLink(std::istream& input_stream);

  private:
   commonItems::parser parser_;

   std::string autonomous_state_;
   std::vector<std::string> subject_types_;
};

}  // namespace mappers



#endif  // SRC_MAPPERS_COUNTRY_SUBJECTTYPELINKIMPORTER_H
