#include <external/commonItems/ModLoader/ModFilesystem.h>
#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include "src/vic3_world/provinces/spline_network_importer.h"



namespace vic3
{

TEST(Vic3WorldProvincesSplineNetworkImporter, MissingSplineNetworkGivesNoPaths)  // NOLINT(cert-err58-cpp)
{
   const std::vector<std::vector<ProvinceId>> paths = ImportSplineNetwork(
       commonItems::ModFilesystem{"test_files/vic3_world/spline_network/MissingSplineNetworkGivesNoPaths", {}});

   EXPECT_TRUE(paths.empty());
}


TEST(Vic3WorldProvincesSplineNetworkImporter, PathsAreImportedAsProvinces)  // NOLINT(cert-err58-cpp)
{
   const std::vector<std::vector<ProvinceId>> paths = ImportSplineNetwork(
       commonItems::ModFilesystem{"test_files/vic3_world/spline_network/PathsAreImportedAsProvinces", {}});

   EXPECT_THAT(paths,
       testing::ElementsAre(testing::ElementsAre("x100000", "x200000", "x700000"),
           testing::ElementsAre("x700000", "x800000")));
}

}  // namespace vic3
