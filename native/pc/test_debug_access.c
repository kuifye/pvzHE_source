#include <assert.h>
#include "debug_cheat.h"
static int admin;
int profile_is_admin(void){return admin;}
int main(void){
 debug_cheat_init();assert(!cheat_sun_free()&&!cheat_all_levels()&&!cheat_all_plants()&&!cheat_full_slots()&&!cheat_no_cd()&&cheat_hp_multiplier()==1);
 g_cheat.infiniteSun=g_cheat.godMode=g_cheat.unlockAll=g_cheat.unlockPlants=g_cheat.fullSlots=g_cheat.noCd=g_cheat.showZombieName=1;
 assert(!debug_access_allowed()&&!cheat_sun_free()&&!cheat_all_levels()&&!cheat_all_plants()&&!cheat_full_slots()&&!cheat_no_cd()&&!cheat_show_zombie_name()&&cheat_hp_multiplier()==1);
 admin=1;assert(debug_access_allowed()&&cheat_sun_free()&&cheat_all_levels()&&cheat_all_plants()&&cheat_full_slots()&&cheat_no_cd()&&cheat_show_zombie_name()&&cheat_hp_multiplier()==10);
 debug_cheat_init();assert(!cheat_sun_free()&&!cheat_all_plants()&&cheat_hp_multiplier()==1);
 return 0;
}
