#ifndef SRC_VIC3WORLD_WARS_PENDINGCIVILWAR_H
#define SRC_VIC3WORLD_WARS_PENDINGCIVILWAR_H



#include <compare>



namespace vic3
{

// a civil war that has not yet broken out
struct PendingCivilWar
{
   int origin_country = 0;
   float progress = 0.0F;  // 0 to 1

   std::partial_ordering operator<=>(const PendingCivilWar&) const = default;
};

}  // namespace vic3



#endif  // SRC_VIC3WORLD_WARS_PENDINGCIVILWAR_H
