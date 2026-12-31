#ifndef BATTLE_DAMAGE_H
#define BATTLE_DAMAGE_H
#include "battle_internal.h"

enum { BATTLE_DAMAGE_PART_HEAD = 0, BATTLE_DAMAGE_PART_ARM = 1 };

typedef struct { float body_hp, ground_speed; } BattleDamageRules;
/* Synchronous effects; must not replace the damaged entity's type mid-call.
 * Their order is gameplay-visible (parts, clip metadata, spawned entities). */
typedef struct {
    void (*throw_part)(Zombie *, int which);
    int (*death_clip)(int type, int variant, int *frames, float *fps);
    /* v158：hypno = 母体（巨人）的阵营。被魅惑的友方巨人抛出的小鬼
     * 必须也是友方，否则会出现「友军扔出敌军」反过来打自家植物。 */
    void (*spawn_imp)(int row, float x, int hypno);
    /* 亡语：本体血量归零、dying 由 0 置 1 的那一帧只回调一次。
     * 回调拿整只 Zombie，由战斗层按名字决定要不要生成、生成在哪、阵营如何；
     * 这里不许改本体的 type/used（见上方同步效应说明）。 */
    void (*on_death)(Zombie *z);
} BattleDamageEffects;
void battle_damage_land(Zombie *, float ground_speed);
void battle_damage_start_death(Zombie *, const BattleDamageEffects *);
void battle_damage_normal(Zombie *, float damage, BattleDamageRules, const BattleDamageEffects *);
/* v81 灰烬/爆炸伤害：对应原作 HurtComponent.ExplodeHurt()（与 ProjectileHurt /
 * Hurt 并列的独立通道）。唯一差别是**不拦地下矿工** —— 樱桃/毁灭菇/辣椒/
 * 玉米炮这类灰烬能把还在地下的矿工直接炸死（用户 2026-11-05 真机确认，
 * 亦见 TowerDefenseZombieDigger.cs: DigEntered 把 collisionFlags/maskFlags
 * 都设成 16=UNDER_GROUND，普通攻击按掩码匹配不到，但 ExplodeHurt 不走掩码）。
 * 蹦极 Drop/Grab/Rise 的 invincible 仍然拦住，别连坐放开。 */
void battle_damage_ash(Zombie *, float damage, BattleDamageRules, const BattleDamageEffects *);
void battle_damage_body(Zombie *, float damage, BattleDamageRules, const BattleDamageEffects *);
/* v371 大海菇：与 battle_damage_body 同口径，但放行水下潜水僵尸。 */
void battle_damage_body_aquatic(Zombie *, float damage, BattleDamageRules, const BattleDamageEffects *);
/* v371 大海菇：普通伤害通道，额外放行水下潜水僵尸。 */
void battle_damage_normal_aquatic(Zombie *, float damage, BattleDamageRules, const BattleDamageEffects *);
/* Returns one if the dying phase consumed the update. Parts advance before
 * recycling, including the last frame; the caller then skips living behavior. */
int battle_damage_update_death(Zombie *, float dt, void (*update_parts)(Zombie *,float));
/* Applies damage before checking post-damage air state for hit statuses. */
void battle_damage_projectile_hit(Bullet*,Zombie*,void (*damage)(Zombie*,float));
#endif
