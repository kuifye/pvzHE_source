#ifndef BATTLE_GLOOM_H
#define BATTLE_GLOOM_H
#include "battle_internal.h"
void battle_gloom_spawn(Game *world, const Bullet *bullet, Zombie *target);
void battle_gloom_update(Game *world, float dt, void (*damage)(Zombie *, float));
#endif
