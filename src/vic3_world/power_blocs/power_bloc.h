#ifndef SRC_VIC3WORLD_POWERBLOCS_POWERBLOC_H
#define SRC_VIC3WORLD_POWERBLOCS_POWERBLOC_H



#include <optional>
#include <set>
#include <string>



namespace vic3
{

struct PowerBlocOptions
{
   int id = 0;
   std::string name;  // a localization key, either a scripted name or a generated one
   std::string identity;
   std::set<std::string> principles;  // with their levels, e.g. principle_vassalization_3
   std::optional<int> leader;
   bool is_active = true;
   std::set<int> members;
};


class PowerBloc
{
  public:
   explicit PowerBloc(PowerBlocOptions options):
       id_(options.id),
       name_(std::move(options.name)),
       identity_(std::move(options.identity)),
       principles_(std::move(options.principles)),
       leader_(options.leader),
       is_active_(options.is_active),
       members_(std::move(options.members))
   {
   }

   [[nodiscard]] int GetId() const { return id_; }
   [[nodiscard]] const std::string& GetName() const { return name_; }
   [[nodiscard]] const std::string& GetIdentity() const { return identity_; }
   [[nodiscard]] const std::set<std::string>& GetPrinciples() const { return principles_; }
   [[nodiscard]] const std::optional<int>& GetLeader() const { return leader_; }
   [[nodiscard]] bool IsActive() const { return is_active_; }

   // Only countries that are members in their own right. Their subjects are not listed.
   [[nodiscard]] const std::set<int>& GetMembers() const { return members_; }

   void AddMember(int member) { members_.insert(member); }

   bool operator==(const PowerBloc&) const = default;

  private:
   int id_ = 0;
   std::string name_;
   std::string identity_;
   std::set<std::string> principles_;
   std::optional<int> leader_;
   bool is_active_ = true;
   std::set<int> members_;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_POWERBLOCS_POWERBLOC_H
