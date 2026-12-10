#ifndef BATTLE_PROJECTILES_H
#define BATTLE_PROJECTILES_H
#include "battle_internal.h"
#include "battle_projectile_policy.h"

/* Effects remain owned by the combat rules. Calls are synchronous, in pool
 * order; callbacks must not swap the Game object during this update. */
typedef struct {
    void (*hit)(Bullet *bullet, Zombie *target);
    void (*damage)(Zombie *target, float amount);
    void (*damage_body)(Zombie *target, float amount);
    void (*impact)(const Bullet *bullet);
    void (*gloom)(const Bullet *bullet, Zombie *target);
    /* v81 加农炮弹落点 AOE 的灰烬通道（能炸到地下矿工）。 */
    void (*damage_ash)(Zombie*,float);
    /* v163 豌豆大炮：3x3 的 1800 结算完之后，在落点再喷一轮豌豆炸弹
     * （10 波 x 36 向 Pea，原作 CherryPea.AttackCreateAsync）。 */
    void (*pea_bomb)(const Bullet*);
    /* v164 手动炮落点的附加效果（Bullet.cannon_land = PB_LAND_*）：
     * 全场冰冻 / 留弹坑 / 掉 50 阳光 / 空地种南瓜 / 种花瓶僵尸。
     * 在落点 AOE 伤害结算完之后调用，与豌豆炮的 pea_bomb 同一时机。 */
    void (*cannon_land)(const Bullet*);
    /* Optional pre-callback proofs, only for the matched production callbacks.
     * Missing proof = opaque callback (repair the whole index). A narrow hit
     * still repairs its target after the callback; a death forces full repair. */
    int (*impact_visual_only)(const Bullet*);
    int (*hit_single_survivor)(const Bullet*, const Zombie*);
} BattleProjectileEffects;

/* Only the two fixed-capacity pools and projectile map bounds are exposed.
 * They must hold BULLET_COUNT bullets and ZOMBIE_COUNT zombies respectively. */
typedef struct {
    Bullet *bullets;
    Zombie *zombies;
    BattleProjectileBounds bounds;
    const Game *map; /* optional terrain geometry for planar shots */
    Grave *graves; /* optional dropped neutral projectile blockers */
    const uint64_t *zombie_sequence; /* optional T21 entity-birth change token */
} BattleProjectileWorld;

static inline BattleProjectileWorld battle_projectile_world(Bullet *b, Zombie *z) {
    return (BattleProjectileWorld){.bullets=b,.zombies=z,
        .bounds=battle_projectile_map_bounds(WORLD_W,WORLD_H)};
}

/* Same projectile phase as the legacy tick: pierce, angle, lob, track, straight.
 * No rendering, input, spawning or implicit global Game dependency. */
void battle_projectiles_update(BattleProjectileWorld world, float dt,
                               const BattleProjectileEffects *effects);
/* T21: cumulative counters for device profiling (not FPS estimates). */
typedef struct {
    uint64_t indexed_queries, fallback_queries, rebuilds;
    uint64_t membership_checks, membership_updates;
} BattleProjectileIndexStats;
void battle_projectiles_index_stats(BattleProjectileIndexStats *out);

/* hitmask 只按 zombies[] 下标记位、不记 generation。槽位被重新分配给新僵尸时，
 * 必须清掉该下标在所有穿透弹里的命中位，否则新实体会继承旧实体的「已命中」
 * 状态而被漏打（spawn_zombie 是唯一占槽入口，由它调用）。 */
/* ---- v86 多路扩散 ---------------------------------------------------
 * 三线射手 / 植物僵尸三线的上下两颗子弹从射手所在行出膛，随后在
 * BULLET_SPREAD_SEC 内渐近扩散到目标行（原版 MOTION_THREEPEATER 的
 * vy *= 0.97 指数曲线用 ease-out 近似）。植物弹与僵尸弹两条独立更新
 * 通道都要在移动前调用它，否则 y 不会变化。 */
#define BULLET_SPREAD_SEC 0.28f
void battle_projectile_advance_spread(Bullet *b, float dt);

float battle_projectile_visual_angle(const Bullet *bullet);
void battle_projectiles_forget_zombie(Bullet *bullets, int slot);
#endif
