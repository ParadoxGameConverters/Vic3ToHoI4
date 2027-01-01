#include "src/mappers/country/subject_type_mapper.h"



std::string mappers::SubjectTypeMapper::GetAutonomousState(const std::string& subject_type) const
{
   if (const auto mapping = subject_types_to_autonomous_states_.find(subject_type);
       mapping != subject_types_to_autonomous_states_.end())
   {
      return mapping->second;
   }

   return "autonomy_puppet";
}
