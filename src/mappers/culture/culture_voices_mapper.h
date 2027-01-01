#ifndef SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPER_H
#define SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPER_H



#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "src/vic3_world/cultures/culture_definition.h"



namespace mappers
{

class CultureVoicesMapper
{
  public:
   CultureVoicesMapper(std::map<std::string, std::vector<std::string>> cultures_to_voices,
       std::map<std::string, std::vector<std::string>> languages_to_voices):
       cultures_to_voices_(std::move(cultures_to_voices)),
       languages_to_voices_(std::move(languages_to_voices))
   {
   }

   // The voices of all the primary cultures, in the order they're found, without repeats. A culture gets its own
   // voices, or failing that, the voices of its language.
   [[nodiscard]] std::vector<std::string> GetVoices(const std::set<std::string>& primary_cultures,
       const std::map<std::string, vic3::CultureDefinition>& cultures) const;

  private:
   // The voices of the culture. If it has none, the voices of its language.
   [[nodiscard]] const std::vector<std::string>* GetCultureVoices(const std::string& culture,
       const std::map<std::string, vic3::CultureDefinition>& cultures) const;

   std::map<std::string, std::vector<std::string>> cultures_to_voices_;
   std::map<std::string, std::vector<std::string>> languages_to_voices_;
};

}  // namespace mappers



#endif  // SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPER_H
