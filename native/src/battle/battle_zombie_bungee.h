#ifndef BATTLE_ZOMBIE_BUNGEE_H
#define BATTLE_ZOMBIE_BUNGEE_H
/* T35: Bungee target reservation is done at spawn. This module owns all
 * Drop/Wait/HypnoHold/Grab/Rise clocks and steal/wake/umbrella effects. */
#include "battle_zombies.h"
#define BUNGI_TOP_Z 600.0f
#define BUNGI_DROP_SEC 1.0f
#define BUNGI_WAIT_SEC 3.0f
#define BUNGI_RISE_SEC 1.5f
#define BUNGI_HYPNO_HOLD_SEC 10.0f
typedef struct { Game *world; } BattleZombieBungeeContext;
/* v337：空投 payload 的站立高度（世界单位）。载体的下降终点就是它 ——
 * payload 挂在载体脚下、高 h，载体降到 z=h 时 payload 正好站到地面，
 * 再往下就会和 payload 的头重叠（画面上像穿透）。 */
float battle_bungi_carry_end_z(int payload_type);
int battle_zombie_bungee_tick(const BattleZombieBungeeContext *, Zombie *, float dt);
#endif
