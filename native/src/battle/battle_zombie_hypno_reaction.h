#ifndef BATTLE_ZOMBIE_HYPNO_REACTION_H
#define BATTLE_ZOMBIE_HYPNO_REACTION_H
/* T37: post-bite hypnotize, enchantment and Gargantuar-shroom replacement.
 * Garlic repulsion remains in contact handling; this module receives only
 * the *already bitten* target, after plant_apply_damage() has run. */
#include "battle_zombies.h"
#include "orig/td_zombie.h"

/* v146 魅惑附魔标志（见 battle_internal.h 的 Zombie.hypno_buff）*/
#define HYPNO_BUFF_SUN       (1 << 0)   /* 阳光魅惑菇：被魅惑者每 5s 产 25 阳光 */
#define HYPNO_BUFF_ICE_DEATH (1 << 1)   /* 冰炬魅惑菇：被魅惑者死亡时整行点燃冰火 */
/* v307 荧光魅惑菇：被魅惑者带 BuffRadiance（permanent=true）。
 * 原作 TowerDefenseCharacterBuffRadiance 的可见效果有三层：
 *   ① physiqueTypeFlags |= 64（光辉体质，只影响其它魔法的判定）；
 *   ② 夜晚地图挂一圈雾 + 点光源（纯视觉）；
 *   ③ **死亡时**（flashOnDeath=true、deathFlashRequireSameCamp 默认 true）
 *      在死亡格放一次闪光，并对 3x3 内所有**异阵营**角色挂
 *      BuffDizziness{time=5.0}。
 * 移植版只做 ③ 这条会影响玩法的（① 在本引擎没有消费者，② 是纯视觉）。 */
#define HYPNO_BUFF_LIGHT_FLASH (1 << 2)

typedef struct {
    Game *world;
    const BattleZombieEffects *effects;
    /* Preserve level-scaled HP when a red-eye Garg replaces its eater;
     * the original level policy still lives in the spawning module. */
    void (*reset_hp_for_level)(Zombie *, const TowerDefenseZombieDef *);
} BattleZombieHypnoReactionContext;

/* Returns 1 when the bite reaction consumes the current attack action. */
int battle_zombie_hypno_reaction_apply(const BattleZombieHypnoReactionContext *ctx,
                                      Zombie *z, Plant *target);
#endif
