#ifndef BATTLE_NUT_BANDAGE_H
#define BATTLE_NUT_BANDAGE_H

#include "battle_internal.h"
#include "shop_rules.h"

/* Includes all plants marked as nuts in the project's plant catalog. */
static inline int nut_bandage_ready(const Game *w, const Plant *p, int type, int physique) {
    return w && p && (w->shop_features & SHOP_NUT_BANDAGE) && p->used &&
           p->type == type && (physique & 1) && p->hp > 0.0f &&
           p->max_hp > 0.0f && p->hp < p->max_hp;
}

static inline void nut_bandage_restore(Game *w, Plant *p, int row, int col, int slot) {
    p->hp = p->max_hp;
    if (slot != TD_SLOT_SURROUND) return;
    for (int s = 0; s < TD_SLOT_COUNT; ++s) {
        Plant *host = &w->plants[row][col][s];
        if (host != p && host->used && host->shield == p->type)
            host->shield_hp = p->max_hp;
    }
}
#endif
