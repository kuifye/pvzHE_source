#include <assert.h>
#include <string.h>
#include "battle_projectile_policy.h"
#include "battle_common.h"     /* zombie_underground_hidden */
#include "boss_classic.h"
#include "orig/td_zombie.h"

int battle_projectile_absorbed_by_portal(const Zombie *z, const Bullet *b) {
    return z && b && z->used && !b->lob &&
           !strcmp(zdef(z)->name, "ZombiePortal");
}
int battle_projectile_target_allowed(const Zombie *z, const Bullet *b,
                                     BattleProjectileTargetPolicy policy) {
    return z && b && z->used && !z->hypno &&
           (!z->boss_classic || boss_classic_vulnerable(z->boss_action, z->boss_t)) &&
           !zombie_blown_hidden(z) &&   /* v187：吹飞中 HitBoxDestroy，子弹打不到 */
           /* v81：ExplodeHurt 不按碰撞掩码筛目标，灰烬能炸死地下矿工。 */
           (policy == BATTLE_TARGET_ASH || !zombie_underground_hidden(z)) &&
           !zombie_bungi_hidden(z) &&
           (policy != BATTLE_TARGET_ACQUIRE || !z->dying) &&
           !(z->air && !b->air_hit);
}
BattleProjectileBounds battle_projectile_map_bounds(float w, float h) {
    assert(w > 0 && h > 0);
    /* TowerDefenseBattleFeatureMap.BuildProjectileBoundaryRect: world-space
     * (-100,0) to (mapSize.X+100,mapSize.Y), not the visible viewport. */
    return (BattleProjectileBounds){W2SX(-100.0f),W2SY(0),W2SX(w+100.0f),W2SY(h)};
}
int battle_projectile_outside_bounds(const Bullet *b, const BattleProjectileBounds *r) {
    /* BulletField default half-size (15,15), in art/world pixels. Per-projectile
     * hitBoxScale has not yet been imported; do not confuse this with hit_radius. */
    float half = S(15.0f);
    return b->x + half < r->left || b->x - half > r->right ||
           b->y + half < r->top || b->y - half > r->bottom;
}
int battle_projectile_timer_expired(Bullet *b, float dt) {
    if (!b->lifetime_limited) return 0;
    b->life -= dt;
    return b->life <= 0;
}
int battle_projectile_travel_exceeded(const Bullet *b) {
    /* 对齐 BulletField:2684 / :3053 的严格大于语义。 */
    if (!b || !(b->travel_limit > 0.0f)) return 0;
    const float dx = b->x - b->ox;
    const float dy = b->y - b->oy;
    return dx * dx + dy * dy > b->travel_limit * b->travel_limit;
}
