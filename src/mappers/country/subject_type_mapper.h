#ifndef SRC_MAPPERS_COUNTRY_SUBJECTTYPEMAPPER_H
#define SRC_MAPPERS_COUNTRY_SUBJECTTYPEMAPPER_H



#include <map>
#include <string>



namespace mappers
{

class SubjectTypeMapper
{
  public:
   explicit SubjectTypeMapper(std::map<std::string, std::string> subject_types_to_autonomous_states):
       subject_types_to_autonomous_states_(std::move(subject_types_to_autonomous_states))
   {
   }

   [[nodiscard]] std::string GetAutonomousState(const std::string& subject_type) const;

  private:
   std::map<std::string, std::string> subject_types_to_autonomous_states_;
};

}  // namespace mappers



#endif  // SRC_MAPPERS_COUNTRY_SUBJECTTYPEMAPPER_H
