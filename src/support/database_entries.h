#ifndef SRC_SUPPORT_DATABASEENTRIES_H
#define SRC_SUPPORT_DATABASEENTRIES_H



#include <map>
#include <string>
#include <utility>



// Paradox database files allow prefixed keys such as REPLACE_OR_CREATE:name, which mods use to change entries defined
// elsewhere.
enum class DatabaseOperation
{
   kDefine,
   kReplace,
   kTryReplace,
   kReplaceOrCreate,
   kInject,
   kTryInject,
   kInjectOrCreate,
};


struct DatabaseKey
{
   std::string name;
   DatabaseOperation operation = DatabaseOperation::kDefine;

   bool operator==(const DatabaseKey&) const = default;
};


[[nodiscard]] DatabaseKey ParseDatabaseKey(const std::string& key);


// Adds an entry under a key that may carry a database prefix. Injections only add some fields to an entry, so they
// cannot stand in for one: they are skipped unless they create a missing entry.
template <typename T>
void AddDatabaseEntry(std::map<std::string, T>& entries, const std::string& key, T entry)
{
   auto [name, operation] = ParseDatabaseKey(key);
   switch (operation)
   {
      case DatabaseOperation::kReplace:
      case DatabaseOperation::kTryReplace:
         if (const auto existing = entries.find(name); existing != entries.end())
         {
            existing->second = std::move(entry);
         }
         break;
      case DatabaseOperation::kReplaceOrCreate:
         entries.insert_or_assign(std::move(name), std::move(entry));
         break;
      case DatabaseOperation::kInject:
      case DatabaseOperation::kTryInject:
         break;
      case DatabaseOperation::kDefine:
      case DatabaseOperation::kInjectOrCreate:
         entries.emplace(std::move(name), std::move(entry));
         break;
   }
}



#endif  // SRC_SUPPORT_DATABASEENTRIES_H
