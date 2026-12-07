#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <map>
#include <sstream>
#include <string>

#include "src/hoi4_world/countries/hoi4_countries_converter.h"
#include "src/hoi4_world/countries/hoi4_country.h"
#include "src/mappers/country/country_mapper.h"
#include "src/mappers/culture/culture_graphics_mapper_importer.h"
#include "src/mappers/world/world_mapper.h"
#include "src/mappers/world/world_mapper_builder.h"
#include "src/vic3_world/countries/vic3_country.h"



namespace hoi4
{

TEST(Hoi4worldCountriesCountriesConverter, CountriesAreConverted)  // NOLINT(cert-err58-cpp)
{
   std::map<int, Character> characters;
   std::map<std::string, mappers::CultureQueue> culture_queues;
   const mappers::WorldMapper world_mapper =
       mappers::WorldMapperBuilder::CreateNullMapper()
           .AddCountries({{1, "TAG"}, {2, "TWO"}})
           .SetCultureGraphicsMapper(mappers::ImportCultureGraphicsMapper("configurables/culture_graphics.txt"))
           .AddTechs({{{"source_technology_one"}, std::nullopt, {"dest_technology_one", "dest_technology_two"}},
               {{"source_technology_two"}, std::nullopt, {"dest_technology_three", "dest_technology_four"}}})
           .Build();


   const vic3::Country source_country_one({
       .number = 1,
       .color = commonItems::Color{std::array{1, 2, 3}},
       .capital_state = 1,
       .primary_cultures = {"culture_0"},
       .head_of_state_id = 1,
       .character_ids = {1, 3, 4},
   });
   const vic3::Country source_country_two({
       .number = 2,
       .color = commonItems::Color{std::array{2, 4, 6}},
       .capital_state = 2,
       .active_laws = {"law_universal_suffrage", "law_presidential_republic"},
       .primary_cultures = {"culture_1"},
       .head_of_state_id = 2,
       .character_ids = {2},
   });

   vic3::WorldOptions options = {
       .countries =
           {
               {1, source_country_one},
               {2, source_country_two},
           },
       .states =
           {
               {1, vic3::State({.id = 1})},
               {2, vic3::State({.id = 2})},
               {3, vic3::State({.id = 3})},
               {4, vic3::State({.id = 4})},
           },
       .acquired_technologies =
           {
               {1, {"source_technology_one"}},
               {2, {"source_technology_two"}},
           },
       .buildings = vic3::Buildings({
           {1,
               {
                   vic3::Building(vic3::kBuildingTypePort,
                       1,
                       vic3::GoodsSalesValue{0},
                       vic3::StaffingLevel{1},
                       std::vector<std::string>{"pm_port_3"}),
                   vic3::Building(vic3::kBuildingTypeNavalBase,
                       1,
                       vic3::GoodsSalesValue{0},
                       vic3::StaffingLevel{1},
                       std::vector<std::string>{"pm_navy"}),
               }},
           {2,
               {vic3::Building(vic3::kBuildingTypePort,
                   2,
                   vic3::GoodsSalesValue{0},
                   vic3::StaffingLevel{1},
                   std::vector<std::string>{"pm_port_1"})}},
           {3,
               {vic3::Building(vic3::kBuildingTypePort,
                   3,
                   vic3::GoodsSalesValue{0},
                   vic3::StaffingLevel{1},
                   std::vector<std::string>{"pm_port_2"})}},
       }),
       .culture_definitions =
           {
               {"culture_0", vic3::CultureDefinition({.name = "culture_0"})},
               {"culture_1", vic3::CultureDefinition({.name = "culture_1"})},
           },
       .characters =
           {
               {1, vic3::Character({.id = 1, .roles = {"politician"}})},
               {2, vic3::Character({.id = 2, .roles = {"general"}})},
               {3, vic3::Character({.id = 3, .roles = {"general"}})},
               {4, vic3::Character({.id = 4, .roles = {"agitator"}})},
           },
   };

   const States states{
       .states{
           State(10,
               {
                   .owner = "TAG",
                   .provinces = {10},
                   .naval_base_location = 10,
               }),
           State(20,
               {
                   .owner = "TWO",
                   .provinces = {20},
               }),
           State(30,
               {
                   .owner = "TWO",
                   .provinces = {30},
               }),
           State(40,
               {
                   .owner = "TWO",
                   .provinces = {40},
               }),
       },
       .vic3_state_ids_to_hoi4_state_ids{{1, 10}, {2, 20}, {3, 30}, {4, 40}},
       .hoi4_state_ids_to_owner{{10, "TAG"}, {20, "TWO"}, {30, "TWO"}, {40, "TWO"}},
   };
   const vic3::World v3_world = vic3::World(options);

   const auto countries = ConvertCountries(v3_world,
       world_mapper,
       commonItems::LocalizationDatabase{{}, {}},
       states,
       characters,
       culture_queues);

   const Technologies expected_techs_one{
       std::map<std::optional<std::string>, std::set<std::string>>{
           {std::nullopt, std::set<std::string>{"dest_technology_one", "dest_technology_two"}}},
   };
   const Technologies expected_techs_two{
       std::map<std::optional<std::string>, std::set<std::string>>{
           {std::nullopt, std::set<std::string>{"dest_technology_three", "dest_technology_four"}}},
   };
   const std::vector<EquipmentVariant> expected_legacy_ship_variants_one = {
       EquipmentVariant(EquipmentVariantName{"Test Legacy Ship Variant One"},
           EquipmentVariantType{"legacy_test_ship"},
           {"dest_technology_one"},
           {},
           {}),
       EquipmentVariant(EquipmentVariantName{"Test Legacy Ship Variant Four"},
           EquipmentVariantType{""},
           {},
           {"dest_technology_four"},
           {}),
   };
   const std::vector<EquipmentVariant> expected_legacy_ship_variants_two = {
       EquipmentVariant(EquipmentVariantName{"Test Legacy Ship Variant Two"},
           EquipmentVariantType{""},
           {"dest_technology_three"},
           {},
           {}),
       EquipmentVariant(EquipmentVariantName{"Test Legacy Ship Variant Three"},
           EquipmentVariantType{""},
           {},
           {"dest_technology_two"},
           {}),
   };
   const std::vector<EquipmentVariant> expected_ship_variants_one = {
       EquipmentVariant(EquipmentVariantName{"Test Ship Variant One"},
           EquipmentVariantType{"mtg_test_ship"},
           {"dest_technology_one"},
           {},
           {}),
       EquipmentVariant(EquipmentVariantName{"Test Ship Variant Four"},
           EquipmentVariantType{""},
           {},
           {"dest_technology_four"},
           {}),
   };
   const std::vector<EquipmentVariant> expected_ship_variants_two = {
       EquipmentVariant(EquipmentVariantName{"Test Ship Variant Two"},
           EquipmentVariantType{""},
           {"dest_technology_three"},
           {},
           {}),
       EquipmentVariant(EquipmentVariantName{"Test Ship Variant Three"},
           EquipmentVariantType{""},
           {},
           {"dest_technology_two"},
           {}),
   };
   const std::vector<EquipmentVariant> expected_plane_variants_one = {
       EquipmentVariant(EquipmentVariantName{"Test Plane Design One"},
           EquipmentVariantType{""},
           {"dest_technology_one"},
           {},
           {}),
       EquipmentVariant(EquipmentVariantName{"Test Plane Design Four"},
           EquipmentVariantType{""},
           {},
           {"dest_technology_four"},
           {}),
   };
   const std::vector<EquipmentVariant> expected_plane_variants_two = {
       EquipmentVariant(EquipmentVariantName{"Test Plane Design Two"},
           EquipmentVariantType{""},
           {"dest_technology_three"},
           {},
           {}),
       EquipmentVariant(EquipmentVariantName{"Test Plane Design Three"},
           EquipmentVariantType{""},
           {},
           {"dest_technology_two"},
           {}),
   };
   const std::vector<EquipmentVariant> expected_tank_variants_one = {
       EquipmentVariant(EquipmentVariantName{"Test Tank Design One"},
           EquipmentVariantType{""},
           {"dest_technology_one"},
           {},
           {}),
       EquipmentVariant(EquipmentVariantName{"Test Tank Design Four"},
           EquipmentVariantType{""},
           {},
           {"dest_technology_four"},
           {}),
   };
   const std::vector<EquipmentVariant> expected_tank_variants_two = {
       EquipmentVariant(EquipmentVariantName{"Test Tank Design Two"},
           EquipmentVariantType{""},
           {"dest_technology_three"},
           {},
           {}),
       EquipmentVariant(EquipmentVariantName{"Test Tank Design Three"},
           EquipmentVariantType{""},
           {},
           {"dest_technology_two"},
           {}),
   };
   const std::vector<TaskForce> expected_task_forces = {
       TaskForce{
           .name = "1. Fleet",
           .ships = {Ship{
               .name = "Test Ship 1",
               .definition = "test_ship",
               .equipment = "mtg_test_ship",
               .legacy_equipment = "legacy_test_ship",
               .version = "Test Ship Variant One",
           }},
           .location = 10,
       },
   };

   const mappers::GraphicsBlock expected_graphics_block_one{
       .portrait_paths = {{"army", {"GFX_general_0"}}},
       .graphical_culture = "western_european_gfx",
       .graphical_culture_2d = "western_european_2d",
   };
   const mappers::GraphicsBlock expected_graphics_block_two{
       .portrait_paths = {{"army", {"GFX_general_1"}}},
       .graphical_culture = "asian_gfx",
       .graphical_culture_2d = "asian_2d",
   };

   EXPECT_THAT(countries,
       testing::ElementsAre(testing::Pair("TAG",
                                Country(CountryOptions{
                                    .source_country_number = 1,
                                    .tag = "TAG",
                                    .color = commonItems::Color{std::array{1, 2, 3}},
                                    .capital_state = 10,
                                    .primary_cultures = {"culture_0"},
                                    .ideology = "neutrality",
                                    .ideology_support = {{"neutrality", 100}},
                                    .technologies = expected_techs_one,
                                    .legacy_ship_variants = expected_legacy_ship_variants_one,
                                    .ship_variants = expected_ship_variants_one,
                                    .plane_variants = expected_plane_variants_one,
                                    .tank_variants = expected_tank_variants_one,
                                    .graphics_block = expected_graphics_block_one,
                                    .character_ids = {1, 3},
                                    .spy_ids = {4},
                                    .starting_research_slots = 3,
                                    .units = {},
                                    .stability = 0.3F,
                                    .convoys = 100,
                                    .task_forces = expected_task_forces,
                                })),
           testing::Pair("TWO",
               Country(CountryOptions{
                   .source_country_number = 2,
                   .tag = "TWO",
                   .color = commonItems::Color{std::array{2, 4, 6}},
                   .capital_state = 20,
                   .primary_cultures = {"culture_1"},
                   .ideology = "democratic",
                   .ideology_support = {{"neutrality", 100}},
                   .technologies = expected_techs_two,
                   .legacy_ship_variants = expected_legacy_ship_variants_two,
                   .ship_variants = expected_ship_variants_two,
                   .plane_variants = expected_plane_variants_two,
                   .tank_variants = expected_tank_variants_two,
                   .graphics_block = expected_graphics_block_two,
                   .character_ids = {2},
                   .starting_research_slots = 3,
                   .units = {},
                   .stability = 0.3F,
                   .convoys = 11,
                   .task_forces = {},
               }))));
}

}  // namespace hoi4
