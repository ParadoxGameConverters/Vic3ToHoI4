#include <external/commonItems/external/googletest/googlemock/include/gmock/gmock-matchers.h>
#include <external/commonItems/external/googletest/googletest/include/gtest/gtest.h>

#include <map>
#include <string>

#include "src/support/database_entries.h"



TEST(SupportDatabaseEntries, UnprefixedKeysAreDefinitions)  // NOLINT(cert-err58-cpp)
{
   EXPECT_EQ(ParseDatabaseKey("north_german"),
       (DatabaseKey{.name = "north_german", .operation = DatabaseOperation::kDefine}));
}


TEST(SupportDatabaseEntries, PrefixesAreStripped)  // NOLINT(cert-err58-cpp)
{
   EXPECT_EQ(ParseDatabaseKey("REPLACE:a"), (DatabaseKey{.name = "a", .operation = DatabaseOperation::kReplace}));
   EXPECT_EQ(ParseDatabaseKey("TRY_REPLACE:a"),
       (DatabaseKey{.name = "a", .operation = DatabaseOperation::kTryReplace}));
   EXPECT_EQ(ParseDatabaseKey("REPLACE_OR_CREATE:a"),
       (DatabaseKey{.name = "a", .operation = DatabaseOperation::kReplaceOrCreate}));
   EXPECT_EQ(ParseDatabaseKey("INJECT:a"), (DatabaseKey{.name = "a", .operation = DatabaseOperation::kInject}));
   EXPECT_EQ(ParseDatabaseKey("TRY_INJECT:a"), (DatabaseKey{.name = "a", .operation = DatabaseOperation::kTryInject}));
   EXPECT_EQ(ParseDatabaseKey("INJECT_OR_CREATE:a"),
       (DatabaseKey{.name = "a", .operation = DatabaseOperation::kInjectOrCreate}));
}


TEST(SupportDatabaseEntries, UnknownPrefixesAreKept)  // NOLINT(cert-err58-cpp)
{
   EXPECT_EQ(ParseDatabaseKey("OTHER:a"), (DatabaseKey{.name = "OTHER:a", .operation = DatabaseOperation::kDefine}));
}


TEST(SupportDatabaseEntries, DefinitionsKeepTheFirstEntry)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, int> entries;
   AddDatabaseEntry(entries, "a", 1);
   AddDatabaseEntry(entries, "a", 2);

   EXPECT_THAT(entries, testing::ElementsAre(testing::Pair("a", 1)));
}


TEST(SupportDatabaseEntries, ReplacementsOnlyReplaceExistingEntries)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, int> entries;
   AddDatabaseEntry(entries, "a", 1);
   AddDatabaseEntry(entries, "REPLACE:a", 2);
   AddDatabaseEntry(entries, "TRY_REPLACE:b", 3);

   EXPECT_THAT(entries, testing::ElementsAre(testing::Pair("a", 2)));
}


TEST(SupportDatabaseEntries, ReplaceOrCreateReplacesOrCreates)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, int> entries;
   AddDatabaseEntry(entries, "a", 1);
   AddDatabaseEntry(entries, "REPLACE_OR_CREATE:a", 2);
   AddDatabaseEntry(entries, "REPLACE_OR_CREATE:b", 3);

   EXPECT_THAT(entries, testing::ElementsAre(testing::Pair("a", 2), testing::Pair("b", 3)));
}


TEST(SupportDatabaseEntries, InjectionsOnlyCreateMissingEntries)  // NOLINT(cert-err58-cpp)
{
   std::map<std::string, int> entries;
   AddDatabaseEntry(entries, "a", 1);
   AddDatabaseEntry(entries, "INJECT:a", 2);
   AddDatabaseEntry(entries, "TRY_INJECT:b", 3);
   AddDatabaseEntry(entries, "INJECT_OR_CREATE:a", 4);
   AddDatabaseEntry(entries, "INJECT_OR_CREATE:c", 5);

   EXPECT_THAT(entries, testing::ElementsAre(testing::Pair("a", 1), testing::Pair("c", 5)));
}
