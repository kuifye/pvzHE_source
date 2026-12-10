#ifndef BATTLE_PROJECTILE_POLICY_H
#define BATTLE_PROJECTILE_POLICY_H
#include "battle_internal.h"

typedef enum {
    BATTLE_TARGET_ACQUIRE,
    BATTLE_TARGET_LOB_COMPAT, /* explicit unresolved legacy death-state exception */
    /* v81 灰烬爆炸：唯一放行「地下矿工」的策略，其余闸门（倒戈/蹦极无敌/
     * 气球）全部保留。只给加农炮弹的落点 AOE 用，直线弹命中仍走 ACQUIRE。 */
    BATTLE_TARGET_ASH
} BattleProjectileTargetPolicy;
typedef struct { float left, top, right, bottom; } BattleProjectileBounds;
int battle_projectile_target_allowed(const Zombie *, const Bullet *, BattleProjectileTargetPolicy);
/* T15：命中前拦截策略必须由战斗伤害与弹道后处理共用。
 * 被吸收的弹不会伤害、点燃、解冻、传送、剥甲或继续溅射/穿透。 */
int battle_projectile_absorbed_by_portal(const Zombie *, const Bullet *);
BattleProjectileBounds battle_projectile_map_bounds(float map_width, float map_height);
int battle_projectile_outside_bounds(const Bullet *, const BattleProjectileBounds *);
/* Opt-in port compatibility timer; default projectiles have no arbitrary TTL. */
int battle_projectile_timer_expired(Bullet *, float dt);
/* 是否已飞满射程（travel_limit > 0 且累计位移超过它）。
 * 对齐 BulletField 的 fireLength / checkDistance 判据。 */
int battle_projectile_travel_exceeded(const Bullet *);
#endif
