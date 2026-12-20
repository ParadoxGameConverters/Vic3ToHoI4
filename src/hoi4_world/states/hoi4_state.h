#ifndef SRC_HOI4WORLD_STATES_HOI4STATE_H
#define SRC_HOI4WORLD_STATES_HOI4STATE_H



#include <compare>
#include <optional>
#include <set>
#include <string>

#include "src/hoi4_world/map/resources_map.h"



namespace hoi4
{

using StateId = int;
constexpr int kMaxAirbaseLevel = 10;


struct StateOptions
{
   std::optional<std::string> owner;
   std::set<int> provinces;
   int manpower = 0;
   Resources resources;
   std::string category = "rural";
   bool is_capital = false;
   std::optional<std::string> continent;

   std::map<int, int> victory_points;

   int civilian_factories = 0;
   int military_factories = 0;
   int dockyards = 0;
   std::optional<int> naval_base_location;
   std::optional<int> naval_base_level;
   int air_base_level = 0;
   std::set<std::string> cores;
   std::set<std::string> homelands;

   float vic3_infrastructure = 0.0F;
   int infrastructure = 1;
};


class State
{
  public:
   State(StateId id, StateOptions state_options):
       id_(id),
       owner_(std::move(state_options.owner)),
       provinces_(std::move(state_options.provinces)),
       manpower_(state_options.manpower),
       resources_(std::move(state_options.resources)),
       category_(std::move(state_options.category)),
       is_capital_(state_options.is_capital),
       continent_(std::move(state_options.continent)),
       victory_points_(std::move(state_options.victory_points)),
       civilian_factories_(state_options.civilian_factories),
       military_factories_(state_options.military_factories),
       dockyards_(state_options.dockyards),
       naval_base_location_(state_options.naval_base_location),
       naval_base_level_(state_options.naval_base_level),
       air_base_level_(state_options.air_base_level),
       cores_(state_options.cores),
       homelands_(state_options.homelands),
       vic3_infrastructure_(state_options.vic3_infrastructure),
       infrastructure_(state_options.infrastructure)
   {
   }

   [[nodiscard]] StateId GetId() const { return id_; }
   [[nodiscard]] const std::optional<std::string>& GetOwner() const { return owner_; }
   [[nodiscard]] const std::set<int>& GetProvinces() const { return provinces_; }
   [[nodiscard]] int GetManpower() const { return manpower_; }
   [[nodiscard]] const Resources& GetResources() const { return resources_; }
   [[nodiscard]] const std::string& GetCategory() const { return category_; }
   [[nodiscard]] bool IsCapital() const { return is_capital_; }
   [[nodiscard]] std::optional<std::string> GetContinent() const { return continent_; }
   [[nodiscard]] const std::map<int, int>& GetVictoryPoints() const { return victory_points_; }
   [[nodiscard]] int GetCivilianFactories() const { return civilian_factories_; }
   [[nodiscard]] int GetMilitaryFactories() const { return military_factories_; }
   [[nodiscard]] int GetDockyards() const { return dockyards_; }
   [[nodiscard]] std::optional<int> GetNavalBaseLocation() const { return naval_base_location_; }
   [[nodiscard]] std::optional<int> GetNavalBaseLevel() const { return naval_base_level_; }
   [[nodiscard]] int GetAirBaseLevel() const { return air_base_level_; }
   [[nodiscard]] std::set<std::string> GetCores() const { return cores_; }
   [[nodiscard]] bool HasHomeland(const std::string& homeland) const { return homelands_.contains(homeland); }
   [[nodiscard]] const std::set<std::string>& GetHomelands() const { return homelands_; }
   [[nodiscard]] float GetVic3Infrastructure() const { return vic3_infrastructure_; }
   [[nodiscard]] int GetInfrastructure() const { return infrastructure_; }

   void SetIsCapital(bool value) { is_capital_ = value; }
   bool AddCore(const std::string& tag) { return cores_.insert(tag).second; }
   void IncreaseAirBaseLevel(int amount) { air_base_level_ = std::min(air_base_level_ + amount, kMaxAirbaseLevel); }

   void SetHighestVictoryPointValue(int value);

   bool operator==(const State&) const = default;

   friend void PrintTo(const State& state, std::ostream* os);

  private:
   StateId id_;
   std::optional<std::string> owner_;
   std::set<int> provinces_;
   int manpower_ = 0;
   Resources resources_;
   std::string category_ = "rural";
   bool is_capital_ = false;
   std::optional<std::string> continent_;

   std::map<int, int> victory_points_;

   int civilian_factories_ = 0;
   int military_factories_ = 0;
   int dockyards_ = 0;
   std::optional<int> naval_base_location_;
   std::optional<int> naval_base_level_;
   int air_base_level_ = 0;
   std::set<std::string> cores_;
   std::set<std::string> homelands_;

   float vic3_infrastructure_ = 0.0F;
   int infrastructure_ = 1;
};

}  // namespace hoi4



#endif  // SRC_HOI4WORLD_STATES_HOI4STATE_H