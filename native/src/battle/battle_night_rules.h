#ifndef BATTLE_NIGHT_RULES_H
#define BATTLE_NIGHT_RULES_H
#include <string.h>
#include <stdio.h>
#include "orig/td_level.h"
/* Stable IDs 21..25 are inserted before the existing 01..20 arc. Keeping old
 * IDs intact preserves rewards, snow transition, authored waves and saves. */
static inline int battle_is_dave_frost_intro(const char *name){
 return name && !strcmp(name,"Dave6_21");
}
static inline int battle_is_dave_chapter_six(const TowerDefenseLevelConfig *lv){
 int n=0;char tail=0;
 return lv && lv->name && sscanf(lv->name,"Dave6_%d%c",&n,&tail)==1 && n>=1 && n<=25;
}
static inline int battle_night_fog_intro(const TowerDefenseLevelConfig *lv){
 int n=0;char tail=0;
 if(lv && lv->name && sscanf(lv->name,"Dave6_%d%c",&n,&tail)==1 && n>=21&&n<=25)return n-20;
 return 0;
}
static inline float battle_night_darkness(const TowerDefenseLevelConfig *lv){
 if(!lv || !lv->map || (strcmp(lv->map,"DaveFogBackyardNight") && strcmp(lv->map,"DaveHighlandSnow")))return 0;
 int n=0;char tail=0;
 if(lv->name && sscanf(lv->name,"Dave6_%d%c",&n,&tail)==1 && n>=1&&n<=20)
  return 70.0f+170.0f*(float)(n-1)/19.0f;
 return 222.0f;
}
/* v317（2026-12-12，用户要求）：雪雾段缩到 3 关，
 *   6-12 = Dave6_11 / 6-13 = Dave6_14 / 6-14 = Dave6_20。
 * 只有 6-12 保留开局雾，由第 2 波起「每波右移 3 列」的演出散掉；
 * 6-13 / 6-14 一进关就是无雾的雪地（battle_night_darkness 仍生效，只是不画雾）。 */
static inline int battle_is_dave_snow_fog(const char *name){
 return name && (!strcmp(name,"Dave6_11") || !strcmp(name,"Dave6_14") || !strcmp(name,"Dave6_20"));
}
/* 需要「进关有雾、按波散掉」的雪雾关：只有 6-12。 */
static inline int battle_night_fog_dissolve(const TowerDefenseLevelConfig *lv){
 return lv && lv->name && !strcmp(lv->name,"Dave6_11");
}
static inline int battle_night_fog_columns(const TowerDefenseLevelConfig *lv){
 int intro=battle_night_fog_intro(lv);
 if(intro==1)return 6;
 if(intro==2)return 1;
 if(intro)return intro+1;
 if(battle_is_dave_snow_fog(lv ? lv->name : NULL))
  return battle_night_fog_dissolve(lv) ? 6 : 0;
 if(battle_night_darkness(lv)>0)return 6;
 return 0;
}
static inline const char *battle_night_spawn_replacement(const char *name,
        int bungee, int dancer, int *football_count){
 if(bungee)return "ZombieWitch";
 if(!strcmp(name,"ZombieNormal"))return "ZombieBobsledMember";
 if(dancer || !strncmp(name,"ZombieDisco",11))return "ZombieDiscoFire";
 if(!strcmp(name,"ZombieFootball") && ++*football_count % 3 == 0)return "ZombieVampire";
 return NULL;
}
static inline int battle_night_early_witch(const char *name, int bungee, int wave) {
    return wave >= 1 && wave <= 7 && (bungee || (name && !strcmp(name, "ZombieWitch")));
}

/* Linear 0..50% growth over the level, rounded to the nearest whole zombie. */
static inline int battle_night_wave_growth(int count, int wave, int total) {
    if (total <= 1 || count <= 0) return 0;
    int span = total - 1;
    return (count * (wave - 1) + span) / (2 * span);
}

static inline int battle_night_wave_copies(const char *name) {
    return !strcmp(name, "ZombieVampire") ||
           !strncmp(name, "ZombieBobsledMember", sizeof("ZombieBobsledMember") - 1) ? 2 : 1;
}
static inline int battle_night_heat_plant(const char *name) {
    return name && (!strcmp(name, "PlantJalaSunShroom") || !strcmp(name, "PlantTorchwood") ||
                    !strcmp(name, "PlantJalapult") || !strcmp(name, "PlantUmbrellaTorch") ||
                    !strcmp(name, "PlantJalaNut") || !strcmp(name, "PlantPotatoMineR") ||
                    !strcmp(name, "PlantPumpkinFire") || !strcmp(name, "PlantFeverStar") ||
                    /* v316：辣椒小喷菇 —— 用户要求「和辣椒阳光菇一样可以温暖
                     * 周围九格（v360 起，3x3 含对角）」。消费方 battle_plants.c::
                     * battle_night_plant_is_heat_source() -> battle_night_warm_cells()。
                     * 迷雾驱散（battle_fog.c:329）只额外认 PlantJalaSunShroom，
                     * 这株不驱雾、只供暖。 */
                    !strcmp(name, "PlantJalaPuffShroom") ||
                    !strcmp(name, "PlantFirenut"));
}

static inline int battle_night_wave_giants(const TowerDefenseLevelConfig *level,
                                          int wave, int total, int flag_interval) {
    if (!battle_is_dave_chapter_six(level)) return 0;
    if (wave == total) return 2;
    int intro = battle_night_fog_intro(level);
    /* The three retained fog-intro stages precede the first extra flag giant. */
    return intro == 0 && flag_interval > 0 && wave % flag_interval == 0;
}

static inline int battle_night_is_fire_disco(const char *name) {
    return name && !strcmp(name, "ZombieDiscoFire");
}

static inline int battle_night_warmth_reaches(int source_row, int source_column,
                                              int target_row, int target_column) {
    int dr = target_row - source_row, dc = target_column - source_column;
    return dr >= -1 && dr <= 1 && dc >= -1 && dc <= 1;
}

/* Depth is measured inward from the right lawn edge, in cells. */
static inline float battle_night_arrival_depth(float random) {
    if (random < 0.55f) return 0.35f + random * (1.0f / 0.55f);
    if (random < 0.75f) return 1.35f + (random - 0.55f) * (1.65f / 0.20f);
    return 3.0f + (random - 0.75f) * (1.5f / 0.25f);
}

static inline int battle_night_zombie_immune(const char *name, int is_vehicle){
 return is_vehicle || (name && (strstr(name,"Bobsled") || strstr(name,"Gargantuar") ||
                 strstr(name,"Ice") || strstr(name,"Snow") || strstr(name,"Winter") ||
                 strstr(name,"Zamboni") || strstr(name,"Ghost") ||
                 battle_night_is_fire_disco(name) || !strcmp(name,"ZombieNormalJalapeno") ||
                 !strcmp(name,"ZombieShieldArmor") || !strcmp(name,"ZombieVampire") ||
                 !strcmp(name,"ZombieWitch") || !strcmp(name,"ZombieAngel") ||
                 !strcmp(name,"ZombieMagnetron") || !strcmp(name,"ZombieImpDiamond")));
}
static inline int battle_night_has_disco_escort(const char *name, int wave) {
    if (!name) return 0;
    if (!strcmp(name, "Dave6_24")) return wave == 8;
    return (!strcmp(name, "Dave6_04") || !strcmp(name, "Dave6_14")) &&
           (wave == 8 || wave == 15);
}

#define NIGHT_ZOMBIE_FREEZE_SEC 15.0f

static inline int battle_night_has_frozen_arrivals(const TowerDefenseLevelConfig *lv) {
    return battle_is_dave_chapter_six(lv) && !battle_is_dave_frost_intro(lv->name);
}
#define FOG_RETREAT_SEC 1.25f
/* Taxonomy follows actual names, including hybrid variants. Pure supports
 * and wake-up tools are exceptions so the pool/coffee mechanics remain usable. */
static inline int battle_night_sleep_exempt(const char *name,const char *cn){
 if(!name)return 0;
 if(strstr(name,"Sunflower") || strstr(name,"SunFlower") || strstr(name,"Shroom") ||
    strstr(name,"Coffee") || strstr(name,"Coffeebean"))return 1;
 if(cn && (strstr(cn,"骄阳") || strstr(cn,"向日葵") || strstr(cn,"菇") ||
           strstr(cn,"蘑") || strstr(cn,"咖啡")))return 1;
 return !strcmp(name,"PlantPot") || !strcmp(name,"PlantWaterPot") ||
        !strcmp(name,"PlantLilyPad") || !strcmp(name,"PlantLilyPadMagic");
}
#endif
