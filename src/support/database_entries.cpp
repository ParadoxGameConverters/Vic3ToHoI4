#include "src/support/database_entries.h"

#include <array>
#include <string_view>
#include <utility>



DatabaseKey ParseDatabaseKey(const std::string& key)
{
   static constexpr std::array<std::pair<std::string_view, DatabaseOperation>, 6> kPrefixes{{
       {"REPLACE_OR_CREATE:", DatabaseOperation::kReplaceOrCreate},
       {"INJECT_OR_CREATE:", DatabaseOperation::kInjectOrCreate},
       {"TRY_REPLACE:", DatabaseOperation::kTryReplace},
       {"TRY_INJECT:", DatabaseOperation::kTryInject},
       {"REPLACE:", DatabaseOperation::kReplace},
       {"INJECT:", DatabaseOperation::kInject},
   }};

   for (const auto& [prefix, operation]: kPrefixes)
   {
      if (key.starts_with(prefix))
      {
         return {.name = key.substr(prefix.size()), .operation = operation};
      }
   }
   return {.name = key, .operation = DatabaseOperation::kDefine};
}
