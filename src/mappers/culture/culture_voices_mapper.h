#ifndef SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPER_H
#define SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPER_H



#include <map>
#include <set>
#include <string>
#include <vector>

#include "src/vic3_world/cultures/culture_definition.h"



namespace mappers
{

struct CultureVoicesMapping
{
   std::set<std::string> cultures;
   std::set<std::string> languages;
   std::vector<std::string> voices;
};


class CultureVoicesMapper
{
  public:
   explicit CultureVoicesMapper(std::vector<CultureVoicesMapping> mappings): mappings_(std::move(mappings)) {}

   // The voices of all the primary cultures, in the order they're found, without repeats. A culture matches mappings
   // that name it, or failing that, mappings that name its language.
   [[nodiscard]] std::vector<std::string> GetVoices(const std::set<std::string>& primary_cultures,
       const std::map<std::string, vic3::CultureDefinition>& cultures) const;

  private:
   std::vector<CultureVoicesMapping> mappings_;
};

}  // namespace mappers



#endif  // SRC_MAPPERS_CULTURE_CULTUREVOICESMAPPER_H
