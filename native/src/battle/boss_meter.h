#ifndef BOSS_METER_H
#define BOSS_METER_H
#include <string.h>
/* All three implemented Dr. Zomboss variants share the health HUD. */
static inline int boss_meter_is_boss(const char *name){
 return name && (!strcmp(name,"ZombieBoss") || !strcmp(name,"ZombieBossDave") ||
                 !strcmp(name,"ZombieBossEdgarII"));
}
static inline float boss_meter_health(float hp,float maximum){
 if(!(maximum>0) || !(hp>0))return 0;
 float ratio=hp/maximum;return ratio>1?1:ratio;
}
#endif
