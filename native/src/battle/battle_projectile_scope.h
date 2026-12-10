#ifndef BATTLE_PROJECTILE_SCOPE_H
#define BATTLE_PROJECTILE_SCOPE_H

#include "battle_projectiles.h"
#include "orig/td_zombie.h"

/* Positive whitelist for battle.c's projectile_impact and bullet_hit.
 * Never infer scope from the original plant: fire conversions, bonus fields
 * and copied projectiles are all resolved on the actual Bullet. */
static inline int plain_pea_impact(const Bullet *b) {
    return b && b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
        !strcmp(TD_PROJECTILES[b->ptype].name,"Pea") &&
        !b->jala_fire && !b->land_cell_all;
}
static inline int plain_pea_single_hit(const Bullet *b, const Zombie *z) {
    return plain_pea_impact(b) && b->camp == BULLET_CAMP_PLANT &&
        !b->lob && !b->fire && !b->pow_blast && !b->chest_bullet &&
        !b->tp_zap && !b->mag_strip && !b->sunfire && !b->sunspike &&
        !b->air_double && !b->balloon_bonus &&
        z && z->used && !z->dying && !z->boss_classic && !z->air &&
        z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
        !strcmp(TD_ZOMBIE_DEFS[z->type].name,"ZombieNormal") &&
        b->dmg >= 0 && z->hp > b->dmg;
}
#endif
