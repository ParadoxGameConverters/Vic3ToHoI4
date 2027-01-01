#ifndef SRC_VIC3WORLD_WORLD_VIC3WORLD_H
#define SRC_VIC3WORLD_WORLD_VIC3WORLD_H


#include <external/commonItems/Localization/LocalizationDatabase.h>

#include <map>
#include <set>
#include <utility>

#include "src/vic3_world/buildings/buildings.h"
#include "src/vic3_world/characters/vic3_character.h"
#include "src/vic3_world/countries/vic3_country.h"
#include "src/vic3_world/country_rankings/country_rankings.h"
#include "src/vic3_world/cultures/culture_definition.h"
#include "src/vic3_world/ideologies/ideologies.h"
#include "src/vic3_world/institutions/institution.h"
#include "src/vic3_world/interest_groups/interest_group.h"
#include "src/vic3_world/pacts/pact.h"
#include "src/vic3_world/provinces/vic3_province_definitions.h"
#include "src/vic3_world/states/state_region.h"
#include "src/vic3_world/states/vic3_state.h"
#include "src/vic3_world/wars/war.h"


namespace vic3
{

struct WorldOptions
{
   std::map<int, Country> countries;
   std::map<int, State> states;
   std::map<std::string, vic3::StateRegion> state_regions;
   ProvinceDefinitions province_definitions;
   std::map<int, std::set<std::string>> acquired_technologies;
   Buildings buildings;
   CountryRankings country_rankings;
   commonItems::LocalizationDatabase localizations = commonItems::LocalizationDatabase("english", {});
   std::map<std::string, CultureDefinition> culture_definitions;
   std::map<int, Character> characters;
   std::map<int, InterestGroup> igs;
   std::map<int, Pact> pacts;
   std::set<std::pair<int, int>> alliances;
   std::set<std::pair<int, int>> defensive_pacts;
   Ideologies ideologies;
   std::map<int, std::vector<Institution>> institutions;
   std::vector<War> wars;
   int playthrough_id = 0;
};


class World
{
  public:
   explicit World(WorldOptions world_options):
       countries_(std::move(world_options.countries)),
       states_(std::move(world_options.states)),
       state_regions_(std::move(world_options.state_regions)),
       province_definitions_(world_options.province_definitions),
       acquired_technologies_(std::move(world_options.acquired_technologies)),
       buildings_(std::move(world_options.buildings)),
       country_rankings_(std::move(world_options.country_rankings)),
       localizations_(std::move(world_options.localizations)),
       culture_definitions_(std::move(world_options.culture_definitions)),
       characters_(std::move(world_options.characters)),
       igs_(std::move(world_options.igs)),
       pacts_(std::move(world_options.pacts)),
       alliances_(std::move(world_options.alliances)),
       defensive_pacts_(std::move(world_options.defensive_pacts)),
       ideologies_(std::move(world_options.ideologies)),
       institutions_(world_options.institutions),
       wars_(std::move(world_options.wars)),
       playthrough_id_(world_options.playthrough_id)
   {
   }

   [[nodiscard]] const std::map<int, Country>& GetCountries() const { return countries_; }
   [[nodiscard]] const std::map<int, State>& GetStates() const { return states_; }
   [[nodiscard]] const std::map<std::string, vic3::StateRegion>& GetStateRegions() const { return state_regions_; }
   [[nodiscard]] const ProvinceDefinitions& GetProvinceDefinitions() const { return province_definitions_; }
   [[nodiscard]] const std::map<int, std::set<std::string>>& GetAcquiredTechnologies() const
   {
      return acquired_technologies_;
   }
   [[nodiscard]] const Buildings& GetBuildings() const { return buildings_; }
   [[nodiscard]] const CountryRankings& GetCountryRankings() const { return country_rankings_; }
   [[nodiscard]] const commonItems::LocalizationDatabase& GetLocalizations() const { return localizations_; }
   [[nodiscard]] const std::map<std::string, CultureDefinition>& GetCultureDefinitions() const
   {
      return culture_definitions_;
   }
   [[nodiscard]] const std::map<int, Character>& GetCharacters() const { return characters_; }
   [[nodiscard]] const std::map<int, InterestGroup>& GetInterestGroups() const { return igs_; }
   [[nodiscard]] const std::map<int, Pact>& GetPacts() const { return pacts_; }
   // pairs of allied countries, the lower country number first
   [[nodiscard]] const std::set<std::pair<int, int>>& GetAlliances() const { return alliances_; }
   // pairs of countries with a defensive pact, the lower country number first
   [[nodiscard]] const std::set<std::pair<int, int>>& GetDefensivePacts() const { return defensive_pacts_; }
   [[nodiscard]] const Ideologies& GetIdeologies() const { return ideologies_; }
   [[nodiscard]] std::vector<Institution> GetInstitutions(int country_id) const
   {
      if (institutions_.contains(country_id))
      {
         return institutions_.at(country_id);
      }
      return {};
   }
   [[nodiscard]] const std::vector<War>& GetWars() const { return wars_; }

   [[nodiscard]] int GetPlaythroughId() const { return playthrough_id_; }

  private:
   std::map<int, Country> countries_;
   std::map<int, State> states_;
   std::map<std::string, vic3::StateRegion> state_regions_;
   ProvinceDefinitions province_definitions_;
   std::map<int, std::set<std::string>> acquired_technologies_;
   Buildings buildings_;
   CountryRankings country_rankings_;
   commonItems::LocalizationDatabase localizations_;
   std::map<std::string, CultureDefinition> culture_definitions_;
   std::map<int, Character> characters_;
   std::map<int, InterestGroup> igs_;
   std::map<int, Pact> pacts_;
   std::set<std::pair<int, int>> alliances_;
   std::set<std::pair<int, int>> defensive_pacts_;
   Ideologies ideologies_;
   std::map<int, std::vector<Institution>> institutions_;
   std::vector<War> wars_;

   int playthrough_id_ = 0;  // Seed, for deterministic results across conversions for the same series of saves
};


}  // namespace vic3



#endif  // SRC_VIC3WORLD_WORLD_VIC3WORLD_H