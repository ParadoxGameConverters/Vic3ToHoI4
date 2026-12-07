#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>
#include <external/fmt/include/fmt/format.h>
#include <gmock/gmock-matchers.h>

#include "src/hoi4_world/map/railways_converter.h"



namespace hoi4
{

namespace
{

// Maps Vic3 province xN to HoI4 province N.
mappers::ProvinceMapper MakeProvinceMapper(const std::vector<int>& provinces)
{
   std::map<std::string, std::vector<int>> vic3_to_hoi4_province_map;
   for (const int province: provinces)
   {
      vic3_to_hoi4_province_map.emplace(fmt::format("x{}", province), std::vector{province});
   }
   return mappers::ProvinceMapper{vic3_to_hoi4_province_map, {}};
}


maps::MapData MakeMapData(const std::vector<std::pair<int, int>>& borders)
{
   std::map<std::string, std::set<std::string>> neighbors;
   for (const auto& [province_one, province_two]: borders)
   {
      neighbors[std::to_string(province_one)].insert(std::to_string(province_two));
      neighbors[std::to_string(province_two)].insert(std::to_string(province_one));
   }
   return maps::MapData{{.province_neighbors = neighbors}};
}


maps::ProvinceDefinitions MakeProvinceDefinitions(const std::vector<int>& land_provinces)
{
   std::set<std::string> land;
   for (const int province: land_provinces)
   {
      land.insert(std::to_string(province));
   }
   return maps::ProvinceDefinitions{{.land_provinces = land}};
}


States MakeStates(const std::set<int>& provinces,
    const std::map<int, int>& victory_points,
    std::optional<int> naval_base_location = std::nullopt)
{
   States states{
       .states = {State(1,
           {
               .provinces = provinces,
               .victory_points = victory_points,
               .naval_base_location = naval_base_location,
           })},
   };
   for (const int province: provinces)
   {
      states.province_to_state_id_map.emplace(province, 1);
   }
   return states;
}

}  // namespace


TEST(Hoi4worldMapRailwaysConverterTests, NoSplinePathsMeanNoRailways)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({},
       MakeProvinceMapper({1, 2}),
       MakeMapData({{1, 2}}),
       MakeProvinceDefinitions({1, 2}),
       MakeStates({1, 2}, {{1, 1}, {2, 1}}));

   EXPECT_TRUE(railways.railways.empty());
   EXPECT_TRUE(railways.supply_nodes.empty());
}


TEST(Hoi4worldMapRailwaysConverterTests, SplinePathsBecomeRailways)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x3"}},
       MakeProvinceMapper({1, 2, 3}),
       MakeMapData({{1, 2}, {2, 3}}),
       MakeProvinceDefinitions({1, 2, 3}),
       MakeStates({1, 2, 3}, {{1, 1}, {3, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2, 3})));
}


TEST(Hoi4worldMapRailwaysConverterTests, SplinePathsWithinOneHoi4ProvinceAreJoined)  // NOLINT(cert-err58-cpp)
{
   const mappers::ProvinceMapper province_mapper{{
                                                     {"x1", {1}},
                                                     {"x1b", {1}},
                                                     {"x2", {2}},
                                                     {"x3", {3}},
                                                 },
       {}};

   const Railways railways = ConvertRailways({{"x1", "x1b", "x2", "x3"}},
       province_mapper,
       MakeMapData({{1, 2}, {2, 3}}),
       MakeProvinceDefinitions({1, 2, 3}),
       MakeStates({1, 2, 3}, {{1, 1}, {3, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2, 3})));
}


TEST(Hoi4worldMapRailwaysConverterTests, GapsInSplinePathsAreFilled)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x3"}},
       MakeProvinceMapper({1, 3}),
       MakeMapData({{1, 2}, {2, 3}}),
       MakeProvinceDefinitions({1, 2, 3}),
       MakeStates({1, 2, 3}, {{1, 1}, {3, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2, 3})));
}


TEST(Hoi4worldMapRailwaysConverterTests, SplinePathsThatDoubleBackLoseTheLoop)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x4", "x2", "x3"}},
       MakeProvinceMapper({1, 2, 3, 4}),
       MakeMapData({{1, 2}, {2, 3}, {2, 4}}),
       MakeProvinceDefinitions({1, 2, 3, 4}),
       MakeStates({1, 2, 3, 4}, {{1, 1}, {3, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2, 3})));
}


TEST(Hoi4worldMapRailwaysConverterTests, NonLandProvincesBreakSplinePaths)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x5", "x3", "x4"}},
       MakeProvinceMapper({1, 2, 3, 4, 5}),
       MakeMapData({{1, 2}, {2, 5}, {5, 3}, {3, 4}}),
       MakeProvinceDefinitions({1, 2, 3, 4}),
       MakeStates({1, 2, 3, 4, 5}, {{1, 1}, {2, 1}, {3, 1}, {4, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2}), Railway(4, {3, 4})));
}


TEST(Hoi4worldMapRailwaysConverterTests, UnmappedProvincesBreakSplinePaths)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x_sea", "x3", "x4"}},
       MakeProvinceMapper({1, 2, 3, 4}),
       MakeMapData({{1, 2}, {3, 4}}),
       MakeProvinceDefinitions({1, 2, 3, 4}),
       MakeStates({1, 2, 3, 4}, {{1, 1}, {2, 1}, {3, 1}, {4, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2}), Railway(4, {3, 4})));
}


TEST(Hoi4worldMapRailwaysConverterTests, BranchesThatLeadNowhereAreTrimmed)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x3"}, {"x2", "x4"}},
       MakeProvinceMapper({1, 2, 3, 4}),
       MakeMapData({{1, 2}, {2, 3}, {2, 4}}),
       MakeProvinceDefinitions({1, 2, 3, 4}),
       MakeStates({1, 2, 3, 4}, {{1, 1}, {3, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2, 3})));
}


TEST(Hoi4worldMapRailwaysConverterTests, ShortestRouteBetweenVictoryPointsIsKept)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x3"}, {"x1", "x4", "x5", "x3"}},
       MakeProvinceMapper({1, 2, 3, 4, 5}),
       MakeMapData({{1, 2}, {2, 3}, {1, 4}, {4, 5}, {5, 3}}),
       MakeProvinceDefinitions({1, 2, 3, 4, 5}),
       MakeStates({1, 2, 3, 4, 5}, {{1, 1}, {3, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2, 3})));
}


TEST(Hoi4worldMapRailwaysConverterTests, RailwaysAreSplitAtVictoryPoints)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x3"}},
       MakeProvinceMapper({1, 2, 3}),
       MakeMapData({{1, 2}, {2, 3}}),
       MakeProvinceDefinitions({1, 2, 3}),
       MakeStates({1, 2, 3}, {{1, 1}, {2, 1}, {3, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2}), Railway(4, {2, 3})));
}


TEST(Hoi4worldMapRailwaysConverterTests, VictoryPointsOffTheSplinePathsAreConnected)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x3"}},
       MakeProvinceMapper({1, 2, 3}),
       MakeMapData({{1, 2}, {2, 3}, {2, 4}}),
       MakeProvinceDefinitions({1, 2, 3, 4}),
       MakeStates({1, 2, 3, 4}, {{1, 1}, {3, 1}, {4, 1}}));

   EXPECT_THAT(railways.railways, testing::ElementsAre(Railway(4, {1, 2}), Railway(4, {2, 3}), Railway(4, {2, 4})));
}


TEST(Hoi4worldMapRailwaysConverterTests, RailwayLevelsAreSetBasedOnStateInfrastructure)  // NOLINT(cert-err58-cpp)
{
   std::vector<std::vector<std::string>> spline_paths;
   std::map<std::string, std::vector<int>> vic3_to_hoi4_province_map{{"x101", {101}}};
   std::vector<std::pair<int, int>> borders;
   std::vector<int> land_provinces{101};
   std::vector<State> hoi4_states;
   std::map<int, StateId> province_to_state_id_map;
   for (int i = 1; i < 101; ++i)
   {
      spline_paths.push_back({"x101", fmt::format("x{}", i)});
      vic3_to_hoi4_province_map.emplace(fmt::format("x{}", i), std::vector{i});
      borders.emplace_back(i, 101);
      land_provinces.push_back(i);
      hoi4_states.emplace_back(i,
          StateOptions{
              .provinces = {i},
              .victory_points = {{i, 1}},
              .vic3_infrastructure = static_cast<float>(i) * 2.F,
          });
      province_to_state_id_map.emplace(i, i);
   }
   hoi4_states.emplace_back(101,
       StateOptions{
           .provinces = {101},
           .victory_points = {{101, 1}},
           .vic3_infrastructure = 0.F,
       });
   province_to_state_id_map.emplace(101, 101);

   const Railways railways = ConvertRailways(spline_paths,
       mappers::ProvinceMapper{vic3_to_hoi4_province_map, {}},
       MakeMapData(borders),
       MakeProvinceDefinitions(land_provinces),
       {
           .states = hoi4_states,
           .province_to_state_id_map = province_to_state_id_map,
       });

   std::map<int, int> level_counts;
   for (const Railway& railway: railways.railways)
   {
      level_counts[railway.GetLevel()]++;
   }

   EXPECT_THAT(level_counts,
       testing::UnorderedElementsAre(testing::Pair(4, 1),
           testing::Pair(3, 3),
           testing::Pair(2, 46),
           testing::Pair(1, 45),
           testing::Pair(0, 5)));
}


TEST(Hoi4worldMapRailwaysConverterTests, SupplyNodesAreRecorded)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x3"}},
       MakeProvinceMapper({1, 2, 3}),
       MakeMapData({{1, 2}, {2, 3}}),
       MakeProvinceDefinitions({1, 2, 3}),
       MakeStates({1, 2, 3}, {{1, 1}, {2, 1}, {3, 1}}));

   EXPECT_THAT(railways.supply_nodes, testing::ElementsAre(1, 2, 3));
}


TEST(Hoi4worldMapRailwaysConverterTests, NoSupplyNodesInNavalBases)  // NOLINT(cert-err58-cpp)
{
   const Railways railways = ConvertRailways({{"x1", "x2", "x3"}},
       MakeProvinceMapper({1, 2, 3}),
       MakeMapData({{1, 2}, {2, 3}}),
       MakeProvinceDefinitions({1, 2, 3}),
       MakeStates({1, 2, 3}, {{1, 1}, {2, 1}}, 3));

   EXPECT_THAT(railways.supply_nodes, testing::ElementsAre(1, 2));
}

}  // namespace hoi4
