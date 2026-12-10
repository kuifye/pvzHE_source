#ifndef BATTLE_ZOMBIE_MELEE_ATTACK_H
#define BATTLE_ZOMBIE_MELEE_ATTACK_H
/* T29: own attacker animation clocks, bite damage, smash/husk events and
 * immediate plant/foe injury. Existing reaction handlers are synchronous
 * callback ports; no duplication of garlic, hypnotize or hologram logic. */
#include "battle_zombies.h"
typedef struct {
    Game *world;
    const BattleZombieEffects *effects;
    void *reaction_ctx;
    int (*plant_immune)(const Plant *);
    int (*contact_reaction)(void *, Zombie *, Plant *);
    int (*holo_grossout)(void *, Zombie *, Plant *);
    int (*hypno_reaction)(void *, Zombie *, Plant *);
} BattleZombieMeleeContext;
float battle_zombie_melee_smash_damage(const Zombie *z);
float battle_zombie_melee_eat_anim_speed(const Zombie *z);
int battle_zombie_melee_eat_sfx(Zombie *z);
extern const char *const battle_zombie_melee_chomp_variants[3];
void battle_zombie_melee_smash_impact(Game *w, float x, int row);
void battle_zombie_melee_bite_foe(const BattleZombieMeleeContext *ctx,
                                  Zombie *z, Zombie *foe, float dt);
int battle_zombie_melee_bite_plant(const BattleZombieMeleeContext *ctx,
                                   Zombie *z, Plant *target, int col,
                                   Zombie *foe, float dt);
#endif
