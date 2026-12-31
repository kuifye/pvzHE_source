#include "battle_projectile_wall.h"
/* Independent projectile phases. Locks use lifetime handles; trajectory and
 * collision formulas retain the existing policy. */
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "battle_projectiles.h"
#include "achievements.h"
void achievements_battle_cob_kill(void);
#include "boss_classic.h"
#include "battle_geometry.h"
#include "battle_collision.h"
#include "battle_entities.h"
#include "battle_common.h"   /* v81 zombie_underground_hidden */
#include "battle_zombies.h" /* v279：battle_zombie_in_grid_window（载具命中框） */
#include "battle_projectile_policy.h"
#include "battle_projectile_row_candidates.h"
#include "orig/td_zombie.h"  /* v138 zdef()->name 判气球家族 */
#include "battle_world.h"    /* v341 海盗三线：撞宝箱扣血 */

/* 屏幕 x -> 格列（v132：**不夹取**）。子弹位置和僵尸位置都是**屏幕坐标**，
 * 所以这里与 zombie_col() 同源；只是落点用的是格中心，不带 zombie_col
 * 里那 24px 的「僵尸左缘->中心」偏移，因此单独写一个。
 *
 * 原版 TowerDefenseManager.GetMapGridPos() 是 Floor((pos-gridBegin)/gridSize)，
 * 且不做 [1,gridNum] 夹取。玉米炮落点落在草坪右缘之外时，格窗口必须仍以
 * 真实落点列为中心；旧实现的夹取会把窗口整体左移一格，把草坪外那一圈
 * 僵尸漏掉（与灰烬爆炸同一个 bug）。 */
/* T21: one index per synchronous projectile phase, never a separate
 * gameplay source of truth. Birth/version changes and callbacks invalidate it.
 * Without the production generation pointer, fall back to exact full scans. */
static ProjectileRowCandidates g_projectile_rows;
static Zombie *g_projectile_zombies;
static const uint64_t *g_projectile_sequence;
static uint64_t g_projectile_seen;
static int g_projectile_active, g_projectile_dirty;
static BattleProjectileIndexStats g_projectile_stats;
typedef struct {int used,row,boss,air;} ProjectileMembership;
static ProjectileMembership g_projectile_members[ZOMBIE_COUNT];
static ProjectileMembership projectile_membership(const Zombie *z){
    return (ProjectileMembership){!!z->used,z->row,!!z->boss_classic,!!z->air};
}
static void projectile_rebuild(const BattleProjectileWorld *w) {
    projectile_row_candidates_clear(&g_projectile_rows);
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        const Zombie *z = &w->zombies[i];
        g_projectile_members[i]=projectile_membership(z);
        if (z->used) {
            projectile_row_candidates_add(&g_projectile_rows, i, z->row, z->boss_classic);
            if (z->air) projectile_row_candidates_add_airborne(&g_projectile_rows, i, z->row);
        }
    }
#if PVZ_PERF_STATS
    ++g_projectile_stats.rebuilds;
#endif
    g_projectile_seen = *w->zombie_sequence;
    g_projectile_dirty = 0;
}
/* Every candidate query shares the same birth token and callback-dirty
 * freshness check. Unversioned legacy/host calls scan all 320 pool slots. */
static int projectile_index_ready(const BattleProjectileWorld *w, int narrow) {
    int indexed = narrow && g_projectile_active &&
        w->zombies == g_projectile_zombies && w->zombie_sequence &&
        w->zombie_sequence == g_projectile_sequence;
#if PVZ_PERF_STATS
    if(indexed) ++g_projectile_stats.indexed_queries;
    else ++g_projectile_stats.fallback_queries;
#endif
    if (indexed && (g_projectile_dirty || g_projectile_seen != *w->zombie_sequence))
        projectile_rebuild(w);
    return indexed;
}
static ProjectileRowCandidateQuery projectile_query(const BattleProjectileWorld *w,
        int from, int to, int include_boss, int narrow) {
    ProjectileRowCandidateQuery q;
    int indexed = projectile_index_ready(w, narrow);
    projectile_row_candidates_query(&g_projectile_rows, from, to,
                                    include_boss, indexed, &q);
    return q;
}
/* Pool-wide targeting retains ascending original slot order
 * and identical strict-< tie handling. Filtering is membership-only. */
static ProjectileRowCandidateQuery projectile_pool_query(
        const BattleProjectileWorld *w, int airborne_only) {
    ProjectileRowCandidateQuery q;
    int indexed = projectile_index_ready(w, 1);
    projectile_row_candidates_pool_query(&g_projectile_rows, airborne_only,
                                         indexed, &q);
    return q;
}
/* Return airborne candidates for an ordinary fixed-row shot. Spread bullets
 * retain exact full-pool fallback because their physical height crosses rows.
 * Invalid rows yield the original empty row bitmap (or full-scan fallback). */
static ProjectileRowCandidateQuery projectile_air_query(
        const BattleProjectileWorld *w, int row, int narrow) {
    ProjectileRowCandidateQuery q = projectile_query(w, row, row, 0, narrow);
    if (!q.fallback && row >= 0 && row < GRID_MAX_ROWS)
        for (int word = 0; word < BP_ROW_WORDS; ++word)
            q.bits[word] &= g_projectile_rows.airborne[row][word];
    return q;
}
void battle_projectiles_index_stats(BattleProjectileIndexStats *out) {
    if(out) *out = g_projectile_stats;
}
/* Reconcile membership, not HP, armor, faction or target eligibility.
 * Those remain live filters in the original acquisition paths. */
static void projectile_refresh_member(Zombie *z){
    if(!g_projectile_active||g_projectile_dirty||!g_projectile_sequence)return;
    if(g_projectile_seen!=*g_projectile_sequence){g_projectile_dirty=1;return;}
    uintptr_t p=(uintptr_t)z,begin=(uintptr_t)g_projectile_zombies;
    if(p<begin||p-begin>=sizeof(Zombie)*ZOMBIE_COUNT||(p-begin)%sizeof(Zombie))return;
    unsigned slot=(unsigned)((p-begin)/sizeof(Zombie));
    ProjectileMembership old=g_projectile_members[slot],now=projectile_membership(z);
#if PVZ_PERF_STATS
    ++g_projectile_stats.membership_checks;
#endif
    if(old.used==now.used&&(!now.used||(old.row==now.row&&old.boss==now.boss&&old.air==now.air)))return;
    uint64_t mask=~(UINT64_C(1)<<(slot&63));unsigned word=slot>>6;
    g_projectile_rows.all_used[word]&=mask;g_projectile_rows.all_airborne[word]&=mask;
    g_projectile_rows.bosses[word]&=mask;
    if(old.row>=0&&old.row<GRID_MAX_ROWS){
        g_projectile_rows.row[old.row][word]&=mask;
        g_projectile_rows.airborne[old.row][word]&=mask;
    }
    if(now.used){
        projectile_row_candidates_add(&g_projectile_rows,slot,now.row,now.boss);
        if(now.air)projectile_row_candidates_add_airborne(&g_projectile_rows,slot,now.row);
    }
    g_projectile_members[slot]=now;
#if PVZ_PERF_STATS
    ++g_projectile_stats.membership_updates;
#endif
}
static void projectile_candidates_changed(void) {
    /* Opaque hit/AoE callbacks can mutate more than their nominal target.
     * Check the pool conservatively, but patch changed slots in place instead
     * of invalidating/rebuilding every row after an ordinary HP-only hit. */
    if(!g_projectile_active||g_projectile_dirty)return;
    if(g_projectile_seen!=*g_projectile_sequence){g_projectile_dirty=1;return;}
    for(int i=0;i<ZOMBIE_COUNT;i++)projectile_refresh_member(&g_projectile_zombies[i]);
}
static void projectile_effect_impact(const BattleProjectileEffects *fx, const Bullet *b) {
    int visual = fx->impact_visual_only && fx->impact_visual_only(b);
    fx->impact(b);
    if (!visual) projectile_candidates_changed();
}
static void projectile_effect_hit(const BattleProjectileEffects *fx, Bullet *b, Zombie *z) {
    int narrow = fx->hit_single_survivor && fx->hit_single_survivor(b,z);
    fx->hit(b,z);
    if (narrow && z && z->used && !z->dying && z->hp > 0) projectile_refresh_member(z);
    else projectile_candidates_changed();
}
static void projectile_effect_damage(const BattleProjectileEffects *fx, Zombie *z, float amount) {
    fx->damage(z,amount); projectile_refresh_member(z);
}
static void projectile_effect_damage_body(const BattleProjectileEffects *fx, Zombie *z, float amount) {
    fx->damage_body(z,amount); projectile_refresh_member(z);
}
static void projectile_effect_damage_ash(const BattleProjectileEffects *fx, Zombie *z, float amount) {
    fx->damage_ash(z,amount); projectile_refresh_member(z);
}
static void projectile_effect_gloom(const BattleProjectileEffects *fx, const Bullet *b, Zombie *z) {
    fx->gloom(b,z); projectile_candidates_changed();
}
static void projectile_effect_cannon_land(const BattleProjectileEffects *fx, const Bullet *b) {
    fx->cannon_land(b); projectile_candidates_changed();
}
static void projectile_effect_pea_bomb(const BattleProjectileEffects *fx, const Bullet *b) {
    fx->pea_bomb(b); projectile_candidates_changed();
}

/* 自转分两类，来源都是各弹种 .tres 的 rotateScale（Melon/WinterMelon/Cabbage/
 * Kernal/Butter = 5.0，Star = 2.0），但**语义**不同：
 *
 *   - 抛射自转（lob spin）：5.0 这一档是「投手抛出的瓜菜在空中翻滚」的演出，
 *     只在真正抛射（fireMethodFlags & 2）时成立。同一个 "Melon" 在 registry 里
 *     有两套配置 —— MelonDefault（flags=2 抛射）与 MelonLine（无 flags 直线），
 *     所以「西瓜」不等于「抛射」。
 *   - 本体自转（intrinsic spin）：Star 这类 radially 对称、原设定就一直转的弹种，
 *     直线飞行时照样转。
 *
 * 旧实现只有一张按**名字**查的表，且无条件施加，于是任何「把西瓜当直线子弹
 * 打出去」的射手（汉堡射手等）都会播抛射的翻滚演出（用户 2026-11-05 反馈）。 */
static float projectile_spin_lob(const Bullet *b) {
    if (b->ptype <= 0 || b->ptype >= TD_PROJECTILE_COUNT) return 0.0f;
    const char *n = TD_PROJECTILES[b->ptype].name;
    if (strstr(n, "Star")) return 2.0f;
    if (strstr(n, "CabbageCob")) return 0.0f;
    if (strstr(n, "Melon") || !strcmp(n, "Cabbage") ||
        !strcmp(n, "JalaCabbage") || !strcmp(n, "Kernal") ||
        !strcmp(n, "Butter") || !strcmp(n, "MagnetDisable") ||
        !strcmp(n, "Jala") || !strcmp(n, "Magnet") ||
        !strcmp(n, "FriedKernel") || !strcmp(n, "Popcorn") ||
        !strcmp(n, "IcePopcorn") ||   /* v315：IcePopcorn.tres rotateScale 同 5.0 */
        !strcmp(n, "PumpkinKernal")) return 5.0f;
    return 0.0f;
}

/* 直线/追踪飞行时仍然成立的本体自转：目前只有星类（isStar，rotateScale 2.0）。 */
static float projectile_spin_flight(const Bullet *b) {
    if (b->ptype <= 0 || b->ptype >= TD_PROJECTILE_COUNT) return 0.0f;
    return strstr(TD_PROJECTILES[b->ptype].name, "Star") ? 2.0f : 0.0f;
}

float battle_projectile_visual_angle(const Bullet *b) {
    if (!b) return 0.0f;
    /* v196：磁力弹在冲刺段要「头朝目标」—— 磁铁是被拽着走的，贴图朝向
     * 必须跟着速度，而不是继续翻滚。上升段仍用自转（b->visual_rotation）。 */
    if (b->mag_lob && b->mag_phase == 2) return atan2f(b->vy, b->vx);
    if (b->track) return b->visual_rotation;
    if (b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT) {
        const char *n = TD_PROJECTILES[b->ptype].name;
        /* v180：手动炮炮弹（玉米 / 冰玉米 / 花瓶 / 末日 / 土豆 / 南瓜 / 豌豆）
         * 必须沿**运动方向**旋转。
         *
         * 原作 TowerDefenseProjectile.ApplyFallVisual()：
         *   projectileBodyNode.Rotation = new Vector2(velocity.X, ySpeed).Angle();
         * 手动炮弹道是「竖直上升 -> 竖直下落」，速度角恒为 ±90°，于是
         * 横躺的贴图（CobCannonCob 的 162×78 画布是一条横放的玉米）被立起来。
         *
         * 移植版此前只对 Spike / CabbageCob 取速度角，其余一律返回
         * visual_rotation（直线弹恒 0），所以玉米、土豆炮的弹体全程横躺 ——
         * 用户 2026-11-10 报「玉米是横着的，实际是竖着发射的 / 土豆炮也要竖」。
         *
         * phase 1 是屏外悬停（v180 起 WAIT=0，基本不出现），保持上升姿态。 */
        if (b->cannon_arc)
            return (b->cannon_arc_phase >= 2) ? 1.57079633f : -1.57079633f;
        if (b->lob && (!strcmp(n, "Spike") || !strcmp(n, "CabbageCob")))
            return atan2f(b->vy, b->vx);
    }
    return b->visual_rotation;
}

/* v138：还在飞的气球僵尸（气球未破、未落地）。
 * 与 battle_render.c 画气球图标同一口径：z->air 且僵尸定义名含 Balloon。
 * 天使 / 小鬼云 / 蹦极虽然也在空中，但不抢这个优先级（用户说的是气球）。
 * 气球被打爆后 battle_damage_land() 会置 air=0 / popped=1，这里自然失效，
 * 弹丸随即转向下一只气球 —— 这就是「直到没有气球僵尸为止」。 */
static int is_flying_balloon(const Zombie *z) {
    if (!z || !z->used || z->dying || z->hypno) return 0;
    if (!z->air || z->popped) return 0;
    const TowerDefenseZombieDef *zd = zdef(z);
    return zd && strstr(zd->name, "Balloon") != NULL;
}

/* 全屏（跨行）找最近的活气球。groundRight 边界与下面的普通索敌一致，
 * 避免把刚刷出、还在草坪右缘之外的气球当成目标。 */
static Zombie *find_balloon_target(const BattleProjectileWorld *world, Bullet *b) {
    Zombie *best = NULL;
    float best_d2 = 1e9f;
    ProjectileRowCandidateQuery flying = projectile_pool_query(world, 1);
    for (int k = projectile_row_candidate_next(&flying); k >= 0;
         k = projectile_row_candidate_next(&flying)) {
        Zombie *z = &world->zombies[k];
        if (!is_flying_balloon(z)) continue;
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        if (z->x > GROUND_RIGHT_S) continue;
        float dx = z->x - b->x;
        float dy = terrain_shot_y_x(world->map,z->row,z->x) - b->y;
        float d2 = dx * dx + dy * dy;
        if (d2 < best_d2) { best_d2 = d2; best = z; }
    }
    return best;
}

/* ---- v330 / v331b 魔法猫尾草：索敌分档 ----------------------------------
 * 只用弹种名识别 SpikeMagic，不改 Bullet 字段，也不动其它 6 株猫蒲类
 * （它们的 balloon_first / 最近距离逻辑原样保留）。SpikeMagic 的 air_hit
 * 本来就是 1，所以空中与地面候选都在同一个池子里。
 * v330：同档内按「当前血最高」选，同血取最近破平局。
 * v331b（用户 2026-11-26）：分三档，档间严格优先、档内才比血量：
 *   tier 0 = 非免疫的飞行单位（air=1 且气球未破）  —— 最优先
 *   tier 1 = 非免疫的其余单位（按血量高）
 *   tier 2 = 变形免疫名单内的单位（含免疫的飞行单位）—— 最后才打
 * 理由：免疫名单里的僵尸不吃「变成普通僵尸」，打它们收益低；飞行单位
 * 则是用户要求的最优先目标。免疫判定复用 battle_zombie_magic_morph_immune()，
 * 与 battle.c 的 v330 变身抽签同一份名单，不另立一套。
 * 注意：免疫单位仍可被追踪弹命中（30% 淡紫传送照常生效），只是排到最后；
 * 这里改的只是选目标的先后，不是把它从候选池里删掉。 */
static int bullet_is_magic_spike(const Bullet *b) {
    if (!b || b->ptype <= 0 || b->ptype >= TD_PROJECTILE_COUNT) return 0;
    return !strcmp(TD_PROJECTILES[b->ptype].name, "SpikeMagic");
}
/* 档位越小越优先。气球破掉（popped）后 air 会被置 0，这里再挡一次，避免
 * 破裂演出那一帧把「刚落地的气球」当成飞行目标。 */
static int magic_spike_target_tier(const Zombie *z) {
    if (battle_zombie_magic_morph_immune(z)) return 2;
    return (z->air && !z->popped) ? 0 : 1;
}
static Zombie *find_highest_hp_tracking_target(const BattleProjectileWorld *world,
                                               Bullet *b) {
    Zombie *best = NULL;
    float best_hp = -1.0f, best_d2 = 1e9f;
    int best_tier = 3;   /* 3 = 还没选中任何目标 */
    ProjectileRowCandidateQuery live = projectile_pool_query(world, 0);
    for (int k = projectile_row_candidate_next(&live); k >= 0;
         k = projectile_row_candidate_next(&live)) {
        Zombie *z = &world->zombies[k];
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        if (z->x > GROUND_RIGHT_S) continue;   /* 与既有 groundRight 口径一致 */
        float dx = z->x - b->x;
        float dy = terrain_shot_y_x(world->map,z->row,z->x) - b->y;
        float d2 = dx * dx + dy * dy;
        /* v331b：先看档位（飞行 > 非免疫 > 免疫），同档才比血量；
         * 同血（0.5 以内）时取最近的，避免来回跳目标。 */
        int tier = magic_spike_target_tier(z);
        if (!best || tier < best_tier ||
            (tier == best_tier && (z->hp > best_hp + 0.5f ||
             (fabsf(z->hp - best_hp) <= 0.5f && d2 < best_d2)))) {
            best = z; best_hp = z->hp; best_d2 = d2; best_tier = tier;
        }
    }
    if (best) {
        b->has_target = 1;
        b->target_id = battle_zombie_handle(world->zombies,
                                            (int)(best - world->zombies));
        b->target_row = best->row;
        b->target_x = best->x;
    } else {
        b->has_target = 0;
        b->target_id = (ZombieHandle){0};
    }
    return best;
}

static Zombie *find_tracking_target(const BattleProjectileWorld *world, Bullet *b) {
    /* v330：每帧重新选血最厚的目标（含原先被 balloon_first 抢走的气球），
     * 因此魔法猫尾草自身不再吃 v138 的气球绝对优先。 */
    if (bullet_is_magic_spike(b)) return find_highest_hp_tracking_target(world, b);
    Zombie *target = NULL;
    /* v138：猫蒲类的气球第一优先级。每帧都重新确认，不能只看 has_target：
     * 已经锁着地面僵尸时刷出气球，也必须立刻甩开地面目标转去打气球；
     * 反过来，最后一只气球落地后才落回普通的最近目标索敌。 */
    if (b->balloon_first) {
        Zombie *cur = b->has_target
            ? battle_zombie_resolve(world->zombies, b->target_id) : NULL;
        /* 已锁定的仍是活气球就继续打它：多只气球时不会每帧来回跳目标，
         * 而是一只接一只地全打下来。 */
        if (cur && is_flying_balloon(cur) &&
            battle_projectile_target_allowed(cur, b, BATTLE_TARGET_ACQUIRE) &&
            cur->x <= GROUND_RIGHT_S) {
            target = cur;
        } else {
            target = find_balloon_target(world, b);
        }
        if (target) {
            b->has_target = 1;
            b->target_id = battle_zombie_handle(world->zombies,
                                                (int)(target - world->zombies));
            b->target_row = target->row;
            b->target_x = target->x;
            return target;
        }
    }
    if (b->has_target) {
        target = battle_zombie_resolve(world->zombies, b->target_id);
        if (target && !battle_projectile_target_allowed(target, b, BATTLE_TARGET_ACQUIRE)) target = NULL;
        if (!target) {
            b->has_target = 0;
            b->target_id = (ZombieHandle){0};
        }
    }
    if (!target) {
        /* 重新搜索：全屏（跨行），欧氏最近 + groundRight 边界
         * （对齐 GetProjectileInitialTrackTarget 语义） */
        float best = 1e9f;
        ProjectileRowCandidateQuery live = projectile_pool_query(world, 0);
        for (int k = projectile_row_candidate_next(&live); k >= 0;
             k = projectile_row_candidate_next(&live)) {
            Zombie *z = &world->zombies[k];
            if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
            if (z->x > GROUND_RIGHT_S) continue;   /* 对齐 groundRight */
            float dx = z->x - b->x;
            float dy = terrain_shot_y_x(world->map,z->row,z->x) - b->y;
            float score = dx * dx + dy * dy;
            if (score < best) {
                best = score;
                target = z;
            }
        }
        if (target) {
            b->has_target = 1;
            b->target_id = battle_zombie_handle(world->zombies, (int)(target - world->zombies));
        }
    }
    if (target) {
        b->target_row = target->row;
        b->target_x = target->x;
    }
    return target;
}

/* v284：地形贴合 —— 能飞上高台的弹沿坡道升降，不再在台阶处瞬间跳。
 *
 * 旧行为：highland_wall_hit() 在跨过 x=618 那一帧把刺整体 `y -= 43`，
 * 视觉上就是「贴地飞、一过台阶忽然弹高」。现在每帧把弹的 y 按地形偏移的
 * **变化量**平移，弹与地面的相对高度保持不变，过坡时自然沿坡爬升/下降。
 *
 * delta 用「新值 - 上次已贴合的旧值」而不是绝对值，所以：
 *   · 弹自身的抛物线（坚果球）不会被抹平，只是整体跟着地形平移；
 *   · 第一次调用时 terrain_y 是发射时填的初值，delta 为 0，不会瞬移。
 * target_y 一并平移：坚果球用它判落地，不平移会提前/推迟砸地。 */
static void nutpult_terrain_follow(Bullet *b) {
    if (!terrain_is_dave_highland() || b->row < 0 || b->row >= DAVE_HIGHLAND_ROWS) return;
    float want = S(terrain_dy_x(b->row, b->x));
    float d = want - b->terrain_y;
    if (d == 0.0f) return;
    b->y += d;
    b->target_y += d;
    b->terrain_y = want;
}

/* 高台台阶在第 4/5 列之间，横跨第 1~3 行（高台本体就是这三行 × 第 5~9 列）。
 * v281：旧版只判 row==2，于是第 1、2 行的低地植物能把直线弹直接送进高台
 * —— 玩家看到的现象是「只有第三行有高台」。仙人掌刺可攻击高处；
 * 抛射弹（lob）走自己的分支，不受台阶影响。 */
static int duck_tube_hit(const BattleProjectileWorld *world,Bullet *b,float old_x){
    if(!world->graves || b->lob || b->nutpult || b->mag_lob || b->mote)return 0;
    Grave *hit=NULL;float best=1e30f;
    float lo=fminf(old_x,b->x),hi=fmaxf(old_x,b->x);
    for(int i=0;i<GRAVE_POOL_MAX;i++){
        Grave *p=&world->graves[i];if(!p->used||p->kind!=GRAVE_KIND_DUCK_TUBE||p->hp<=0)continue;
        float y=terrain_shot_y_x(world->map,p->row,p->anchor_x);
        if(fabsf(b->y-y)>S(30.0f))continue;
        float radius=S(24.0f)+b->hit_radius;
        if(p->anchor_x+radius<lo||p->anchor_x-radius>hi)continue;
        float distance=fmaxf(0.0f,fabsf(p->anchor_x-old_x)-radius);
        if(distance<best){best=distance;hit=p;}
    }
    if(!hit)return 0;
    /* Do not let a blocker absorb a shot through a nearer live enemy. */
    ProjectileRowCandidateQuery blockers = projectile_query(world,hit->row,hit->row,0,1);
    for(int i=projectile_row_candidate_next(&blockers);i>=0;
        i=projectile_row_candidate_next(&blockers)){
        Zombie *z=&world->zombies[i];
        if(z->row!=hit->row||!battle_projectile_target_allowed(z,b,BATTLE_TARGET_ACQUIRE))continue;
        if(z->x+b->hit_radius<lo||z->x-b->hit_radius>hi)continue;
        if(fmaxf(0.0f,fabsf(z->x-old_x)-b->hit_radius)<best)return 0;
    }
    hit->hp-=b->dmg;if(hit->hp<=0)hit->used=0;
    b->used=0;return 1;
}

static int highland_wall_hit(const BattleProjectileWorld *world, Bullet *b, float old_x, float old_y) {
    if (duck_tube_hit(world, b, old_x)) return 1;
    return battle_projectile_ground_hit(world->map, b, old_x, old_y);
}

static void update_pierce(const BattleProjectileWorld *world, Bullet *b, float dt,
                         const BattleProjectileEffects *effects) {
    /* v188：这根刺已经扎在飞行僵尸身上，跟着它一起被吹出屏幕。
     * 独占整帧 —— 不再自行移动 / 命中 / 越界剔除；气球到点 Destroy
     * （或槽位被复用）后，刺自己也销毁，不留一根悬空的针。 */
    if (b->blow_carry) {
        Zombie *z = &world->zombies[b->blow_carry - 1];
        if (!z->used || !z->blowing) {
            b->used = 0;
            return;
        }
        b->x = z->x - S(14.0f);
        b->y = cell_bottom(z->row) + S(terrain_surface_dy_x(world->map,z->row,z->x)) - S(59.0f) - S(54.0f);
        return;
    }
    float previous_x = b->x, previous_y = b->y;
    b->x += b->speed * (float)b->dir * dt;
    if (highland_wall_hit(world, b, previous_x, previous_y)) return;
    if (battle_projectile_outside_bounds(b, &world->bounds) ||
        battle_projectile_travel_exceeded(b)) {
        b->used = 0;
        return;
    }
    /* v171：有限穿透（仙人掌 3 只）。每帧只结算最先碰到的一只，
     * 命中数耗尽就销毁；pierce_left==0 表示无限穿透（刺雨），保持旧行为。 */
    int air_only = 0;
    if (b->air_first) {
        ProjectileRowCandidateQuery air_rows = projectile_air_query(world, b->row, 1);
        for (int k = projectile_row_candidate_next(&air_rows); k >= 0;
             k = projectile_row_candidate_next(&air_rows)) {
            Zombie *z = &world->zombies[k];
            if (!z->air || z->row != b->row) continue;
            if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
            if (b->dir > 0 ? z->x > b->x - b->hit_radius
                           : z->x < b->x + b->hit_radius) { air_only = 1; break; }
        }
    }
    Zombie *hit = NULL;
    ProjectileRowCandidateQuery hit_rows = projectile_query(world, b->row, b->row, 1, 1);
    for (int k = projectile_row_candidate_next(&hit_rows); k >= 0;
         k = projectile_row_candidate_next(&hit_rows)) {
        Zombie *z = &world->zombies[k];
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE) ||
            (z->row != b->row && !z->boss_classic)) continue;
        if (air_only && !z->air) continue;
        if (fabsf(z->x - b->x) >= b->hit_radius) continue;
        if (b->hitmask[k >> 6] & (1ull << (k & 63))) continue;
        if (!hit || (b->dir > 0 ? z->x < hit->x : z->x > hit->x)) hit = z;
    }
    if (hit) {
        int k = (int)(hit - world->zombies);
        b->hitmask[k >> 6] |= 1ull << (k & 63);
        /* v188：第一根刺碰到飞行僵尸 -> 由这根刺带着它 Blow() 出屏。
         * HitBoxDestroy 之后碰撞盒已销毁，这一刺不再结算伤害，也不再
         * 递减穿透数；后续刺会被 zombie_blown_hidden() 拦下，不会重复吹。 */
        if (b->spike_blow && hit->air && !hit->dying && !hit->hypno &&
            !hit->blowing && zombie_blow_start(hit)) {
            /* Direct gameplay mutation, not an effect callback. Keep airborne
             * membership conservative for all later bullets this same tick. */
            projectile_refresh_member(hit);
            b->blow_carry = k + 1;
            b->x = hit->x - S(14.0f);
            b->y = cell_bottom(hit->row) + S(terrain_surface_dy_x(world->map,hit->row,hit->x)) - S(59.0f) - S(54.0f);
            return;
        }
        projectile_effect_damage_body(effects, hit, b->dmg);
        if (b->pierce_left > 0) {
            b->pierce_left--;
            if (b->pierce_left == 0) b->used = 0;
        }
    }
}

static void update_angle(const BattleProjectileWorld *world, Bullet *b, float dt,
                         const BattleProjectileEffects *effects) {
    float px = b->x, py = b->y;
    b->x += b->vx * dt;
    b->y += b->vy * dt;
    if (highland_wall_hit(world, b, px, py)) return;
    if (battle_projectile_outside_bounds(b, &world->bounds)) {
        b->used = 0;
        return;
    }
    Zombie *hit = NULL;
    float hit_distance = 0.0f;
    ProjectileRowCandidateQuery live = projectile_pool_query(world, 0);
    for (int k = projectile_row_candidate_next(&live); k >= 0;
         k = projectile_row_candidate_next(&live)) {
        Zombie *z = &world->zombies[k];
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        if (b->pierce_left > 0 && (b->hitmask[k >> 6] & (1ull << (k & 63)))) continue;
        float cx = z->x;
        float ground_dy = terrain_surface_dy_x(world->map,z->row,z->x);
        float base_y = cell_bottom(z->row) + S(ground_dy - 59.0f);
        float cy = base_y - (z->air ? S(54.0f) : 0.0f);
        float rr = b->hit_radius + S(28.0f);
        int take = battle_segment_circle_contact(px, py, b->x, b->y,
                                              cx, cy, rr * rr, NULL)
                   != BATTLE_CIRCLE_NONE;
        if (take) {
            /* Preserve the legacy ranking, including its asymmetric air offset. */
            float dx = cx - px, dy = cy - py;
            if (!hit || dx * dx + dy * dy < hit_distance) {
                hit = z;
                dy = base_y - py;
                hit_distance = dx * dx + dy * dy;
            }
        }
    }
    if (hit) {
        int slot = (int)(hit - world->zombies);
        int absorbed = battle_projectile_absorbed_by_portal(hit, b);
        projectile_effect_hit(effects, b, hit);
        if (!absorbed && b->pierce_left > 0) {
            b->hitmask[slot >> 6] |= 1ull << (slot & 63);
            if (--b->pierce_left > 0) b->used = 1;
        }
    }
}

/* v169/v170：手动炮专属弹道参数（屏幕像素 / 秒；子弹 x/y 是屏幕坐标，屏顶=0）。
 * 三阶段：① 从炮口**垂直上升**（有初速、匀速上行）直到飞出屏幕；② 在屏外
 * **悬停 CANNON_WAIT_SEC 秒**；③ 瞬移到落点**正上方**（仍在屏外），再按重力
 * **加速下坠**到 target_y。全程与投手抛物线（catapult_physics）无关。 */
#define CANNON_RISE_SPEED    (S(800.0f))   /* v180：原作 markerVisualTravelHeight/Duration
                                            * = 600 / 0.75 = 800 px/s（旧值 520 偏慢 35%） */
#define CANNON_RISE_HEIGHT   (600.0f)      /* 上升高度（世界单位，原版同名字段 600） */
#define CANNON_WAIT_SEC      (0.0f)        /* 原作 Tween 结束立刻生成弹体，没有屏外悬停 */
#define CANNON_FALL_SPEED    (S(800.0f))   /* 下落初速（原作 markerProjectileFallSpeed） */
#define CANNON_FALL_GRAVITY  (S(245.0f))   /* v180：原作 BulletField.cs:8939 的默认 gravity 245
                                            * （旧值 1800 是自拟的，末速会飙到 1500+） */

/* ---- v194 坚果投手：独立平抛弹 -------------------------------------
 * 与 CATAPULT_* 那条「先上抛 700、再以 1150 重力落回同高」的高弧线不同：
 * 这一发几乎平射出膛（vy0=-30 世界/s）、水平更快（430），但重力 360
 * 一直把弹体往下拽，末段约 30 度俯冲，4 格内砸地。
 * 落地 = 直接消失，不产生落点伤害；伤害只在撞到僵尸时结算。 */
static void nutpult_apply_hit(Bullet *b, Zombie *z,
                              const BattleProjectileEffects *effects) {
    static const float k_beans[NUTPULT_MAX_HITS] = { 4.0f, 2.0f, 1.0f, 1.0f };
    int idx = b->nutpult_hits;
    if (idx < 0) idx = 0;
    if (idx >= NUTPULT_MAX_HITS) idx = NUTPULT_MAX_HITS - 1;
    float dmg = k_beans[idx] * NUTPULT_BEAN;
    /* 身前一格（含贴脸）额外 +1 豆，只作用于「4 豆」那一下。 */
    if (b->nutpult_hits == 0 && fabsf(z->x - b->ox) <= S(CELL_W))
        dmg += NUTPULT_BEAN;

    const TowerDefenseZombieDef *zd = zdef(z);
    const char *nm = (zd && zd->name) ? zd->name : "";
    int small = (zd && zd->physique == TD_ZP_SMALL) || strstr(nm, "Imp") != NULL;
    int skeleton = strstr(nm, "Skeleton") != NULL;
    /* 击退：普通 1/4 格；小体形（小鬼）/ 骷髅 1 格。
     * 与三叶草同源：push_v 是屏幕 px/s，叠加在僵尸自身移动上。 */
    float dist = S(CELL_W) * ((small || skeleton) ? 1.0f : 0.25f);
    z->push_v = dist / NUTPULT_PUSH_SEC;
    z->push_t = NUTPULT_PUSH_SEC;

    int had_armor = z->armor_hp > 0.0f;
    int crit_kill = b->nutpult_crit && (!had_armor || small);
    /* 暴击打落护甲：用「正好等于护甲血量」的一击走统一破甲链路，
     * 报纸 Gasp / 跳跳落地 / 梯子换动作 / 碎片掉落都会照常触发。 */
    if (b->nutpult_crit && had_armor && effects->damage)
        projectile_effect_damage(effects, z, z->armor_hp);
    if (crit_kill) {
        /* 无护甲（或小体形僵尸无视护甲）直接秒杀，走统一死亡演出。 */
        if (effects->damage) projectile_effect_damage(effects, z, z->hp + 1000.0f);
    } else if (effects->damage) {
        projectile_effect_damage(effects, z, dmg);
    }
    if (effects->impact) projectile_effect_impact(effects, b);
}

static void update_nutpult(const BattleProjectileWorld *world, Bullet *b, float dt,
                           const BattleProjectileEffects *effects) {
    float px = b->x;
    b->nutpult_t += dt;
    b->vy += S(NUTPULT_GRAVITY_W) * dt;
    b->x  += b->vx * dt;
    b->y  += b->vy * dt;
    /* v284：坚果球贴地滚动 —— 原来是跨台阶那一帧 `y -= 43`，球会「啪」地
     * 弹高一下；改成每帧贴合地形（target_y 同步平移，落地判定不变）。 */
    nutpult_terrain_follow(b);
    b->visual_rotation += dt * NUTPULT_SPIN * (b->dir < 0 ? -1.0f : 1.0f);

    /* 极限 4 格：硬上限 + 落地（两者都只销毁，不结算伤害）。 */
    if (battle_projectile_outside_bounds(b, &world->bounds) ||
        (b->travel_limit > 0.0f && fabsf(b->x - b->ox) >= b->travel_limit) ||
        (b->vy > 0.0f && b->y >= b->target_y)) {
        b->used = 0;
        return;
    }

    /* 本帧水平线段扫掠：高速/掉帧也不会穿过僵尸；只看本行。 */
    float x0 = px < b->x ? px : b->x;
    float x1 = px < b->x ? b->x : px;
    float rr = b->hit_radius + S(28.0f);
    Zombie *hit = NULL;
    ProjectileRowCandidateQuery nut_rows = projectile_query(world, b->row, b->row, 1, 1);
    for (int k = projectile_row_candidate_next(&nut_rows); k >= 0;
         k = projectile_row_candidate_next(&nut_rows)) {
        Zombie *z = &world->zombies[k];
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        if (z->row != b->row && !z->boss_classic) continue;
        if (b->hitmask[k >> 6] & (1ull << (k & 63))) continue;
        if (z->x < x0 - rr || z->x > x1 + rr) continue;
        if (!hit || (b->dir > 0 ? z->x < hit->x : z->x > hit->x)) hit = z;
    }
    if (!hit) return;
    int k = (int)(hit - world->zombies);
    b->hitmask[k >> 6] |= 1ull << (k & 63);
    nutpult_apply_hit(b, hit, effects);
    b->nutpult_hits++;
    /* 连续三次减速（每次 -80%）后，第 4 只命中即消失：4/2/1/1 豆。 */
    if (b->nutpult_hits >= NUTPULT_MAX_HITS) {
        b->used = 0;
        return;
    }
    b->vx *= NUTPULT_SLOW;
    b->vy *= NUTPULT_SLOW;
    b->speed = fabsf(b->vx);
}

/* v196：磁力玉米投手 —— 在锚点格（col,row）的 3x3 内找最近的僵尸。
 * armor_only=1 只认带铁器（z->armor）的目标；=0 退化成「任意僵尸」，
 * 用于磁吸途中原目标暴毙后的兜底改锁（此时伤害降到 20）。
 * 与开火处的筛选口径完全一致：上下各一行、左右各一列。 */
static Zombie *magnet_lob_pick(const BattleProjectileWorld *world, Bullet *b,
                               int ccol, int crow, int armor_only) {
    Zombie *best = NULL;
    float bd = 1e9f;
    float cx = terrain_cell_cx(crow,ccol);
    float cy = terrain_cell_shot_y(world->map,crow,ccol);
    ProjectileRowCandidateQuery magnet_rows = projectile_query(world, crow - 1, crow + 1, 0, 1);
    for (int k = projectile_row_candidate_next(&magnet_rows); k >= 0;
         k = projectile_row_candidate_next(&magnet_rows)) {
        Zombie *z = &world->zombies[k];
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        if (armor_only && !z->armor) continue;
        if (z->row < crow - 1 || z->row > crow + 1) continue;
        int zc = terrain_zombie_col(z->row,z->x);
        if (zc < ccol - 1 || zc > ccol + 1) continue;
        float dd = fabsf(z->x - cx) + fabsf(terrain_shot_y_x(world->map,z->row,z->x) - cy);
        if (dd < bd) { bd = dd; best = z; }
    }
    return best;
}

/* v196：磁力玉米投手专用弹（三阶段语义见 battle_internal.h 的 MAG_* 注释）。
 *
 * v203：原来的第 4 阶段「低平抛」已删除 —— 没有可吸目标时不再进本函数，
 * 改由 battle_plants.c::setup_catapult_lob() 走标准投手抛物线。
 *
 * 为什么不用通用的 update_lob：投手抛物线只有「重力往下拽」一种力，而这里
 * 要的是「飞过头 -> 悬停蓄磁 -> 被目标硬拽过去」，加速度方向始终指向目标，
 * 还带一个先甩出去的侧向初速。磁铁在空中的轨迹是一条钩形弧，不可能由
 * 单纯重力产生 —— 这就是「强磁力而不是重力」的可视化根据。 */
static void update_magnet_lob(const BattleProjectileWorld *world, Bullet *b, float dt,
                              const BattleProjectileEffects *effects) {
    b->mag_t += dt;

    if (b->mag_phase == 0) {
        /* ① 高空上升：陡直抛物线 + 翻滚自转（磁铁在空中翻着往上飞） */
        b->visual_rotation += dt * MAG_SPIN * (b->dir < 0 ? -1.0f : 1.0f);
        b->vy += S(MAG_GRAVITY_W) * dt;
        b->x  += b->vx * dt;
        b->y  += b->vy * dt;
        if (b->vy >= 0.0f) {                 /* 到顶点：转入蓄磁 */
            b->mag_phase = 1;
            b->mag_t = 0.0f;
            b->vx = 0.0f;
            b->vy = 0.0f;
            int ccol = terrain_point_grid_col(b->target_row,b->target_x);
            Zombie *z = magnet_lob_pick(world, b, ccol, b->target_row, 1);
            if (!z) {
                /* v196c（维护者 2026-11-10）：还没到高空点原目标就被打死时，
                 * 先吸附近别的护甲；附近一个铁器都没有，就退化成普通目标
                 * ——20 点撞击、不再剥甲（与开火时「没磁铁就平射」同口径）。 */
                z = magnet_lob_pick(world, b, ccol, b->target_row, 0);
                if (z) {
                    /* v386：高血量(>500)目标仍按磁吸特效 40 伤，普通兜底 35。 */
                    b->dmg = (z->hp > MAG_HEAVY_HP) ? MAG_DMG_HEAVY : MAG_DMG_FLAT;
                    b->mag_strip = 0;
                }
            }
            if (z) {
                b->has_target = 1;
                b->target_id = battle_zombie_handle(world->zombies,
                                                    (int)(z - world->zombies));
            } else {
                b->has_target = 0;
            }
        }
        return;
    }

    if (b->mag_phase == 1) {
        /* ② 顶点蓄磁：原地悬停一小段，磁铁自转收紧。原作没有这一步，
         *    但「先停住再被吸走」才看得出磁力是从哪儿来的。 */
        b->vx = 0.0f;
        b->vy = 0.0f;
        b->visual_rotation += dt * MAG_SPIN * 2.0f * (b->dir < 0 ? -1.0f : 1.0f);
        if (b->mag_t >= MAG_HOLD_SEC) {
            b->mag_phase = 2;
            b->mag_t = 0.0f;
            Zombie *z = battle_zombie_resolve(world->zombies, b->target_id);
            float tx = b->target_x, ty = b->target_y;
            if (z) { tx = z->x; ty = terrain_shot_y_x(world->map,z->row,z->x) - S(10.0f); }
            float dx = tx - b->x, dy = ty - b->y;
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 1.0f) len = 1.0f;
            float ux = dx / len, uy = dy / len;
            /* 侧向初速：故意把速度甩到目标方向的侧面，再靠下面的加速度
             * 把它拽回来 —— 这一下就是「诡异的姿势」。 */
            float side = S(MAG_DASH_SPEED0_W) * MAG_CURL_RATIO;
            b->vx = ux * S(MAG_DASH_SPEED0_W) - uy * side;
            b->vy = uy * S(MAG_DASH_SPEED0_W) + ux * side;
        }
        return;
    }

    /* ③ 磁吸冲刺：加速度始终指向目标，转向率把速度方向拉过去。
     *    速度从初速一路涨到 MAG_DASH_MAX_W，全程没有一刻是自由落体。 */
    Zombie *z = battle_zombie_resolve(world->zombies, b->target_id);
    /* v196b（维护者 2026-11-10 定）：目标在半空被打死就**不补锁**，磁铁照
     * 原方向扑到锚点格然后落空；「护甲被吸走」的动画由触发方照常播完，
     * 这里只把追踪点换成锚点，命中分支整个跳过。 */
    int lost = (!z || !z->used || z->dying);
    float tx = lost ? b->target_x : z->x;
    float ty = lost ? b->target_y : (terrain_shot_y_x(world->map,z->row,z->x) - S(10.0f));
    float dx = tx - b->x, dy = ty - b->y;
    float sp = sqrtf(b->vx * b->vx + b->vy * b->vy);
    sp += S(MAG_PULL_ACCEL_W) * dt;
    if (sp > S(MAG_DASH_MAX_W)) sp = S(MAG_DASH_MAX_W);
    float want = atan2f(dy, dx);
    float cur = (sp > 1.0f) ? atan2f(b->vy, b->vx) : want;
    float diff = remainderf(want - cur, 6.28318530718f);
    /* 近距自适应转向：目标就在眼前（相邻格，顶点只高一百多像素）时，
     * 固定的 8/s 转向率会配不上 5200 的加速度，磁铁会绕着目标转圈永远
     * 撞不上（数值验算过：120px 距离下恒定 8/s 会进入圆形轨道）。距离越近
     * 转向率越高，最远仍是 MAG_TURN_RATE，观感上就是「越靠近吸得越死」。 */
    float dist = sqrtf(dx * dx + dy * dy);
    float near = S(MAG_TURN_NEAR_W);
    float turn = MAG_TURN_RATE;
    if (dist < near && near > 0.0f)
        turn *= 1.0f + MAG_TURN_CLOSE_BOOST * (1.0f - dist / near);
    float k = dt * turn;
    if (k > 1.0f) k = 1.0f;
    cur += diff * k;
    b->vx = cosf(cur) * sp;
    b->vy = sinf(cur) * sp;
    float px = b->x, py = b->y;
    b->x += b->vx * dt;
    b->y += b->vy * dt;
    if (lost) {
        /* 扑到锚点即回收：不结算任何伤害，也不生成命中特效。 */
        float ddx = tx - b->x, ddy = ty - b->y;
        if (ddx * ddx + ddy * ddy < S(20.0f) * S(20.0f) ||
            b->mag_t >= MAG_DASH_TIMEOUT)
            b->used = 0;
        return;
    }
    float rr = b->hit_radius + S(MAG_HIT_R_W);
    float entry_t = 0.0f;
    BattleCircleContact contact = battle_segment_circle_contact(
        px, py, b->x, b->y, z->x, ty, rr * rr, &entry_t);
    if (contact != BATTLE_CIRCLE_NONE) {
        b->x = px + (b->x - px) * entry_t;
        b->y = py + (b->y - py) * entry_t;
        projectile_effect_hit(effects, b, z);
        return;
    }
    /* 兜底：理论上 0.3 秒内必中，真追不上（目标被传送/卡住）就回收，
     * 免得这一发在场上永远飞。 */
    if (b->mag_t >= MAG_DASH_TIMEOUT) b->used = 0;
}

static void update_lob(const BattleProjectileWorld *world, Bullet *b, float dt,
                         const BattleProjectileEffects *effects) {
    /* 投手弹走原作数值（700px/s 初速 + 1150px/s² 重力，见 battle_internal.h
     * 的 CATAPULT_* 说明）；加农炮等其它抛射物仍用通用重力。 */
    if (b->cannon_arc) {
        /* v169/v170：手动炮三阶段弹道（详见文件顶部 CANNON_* 注释）。
         * ① 上升段 x 锁炮口列，y 匀速减小到炮口上方 CANNON_RISE_HEIGHT；
         * ② 悬停 CANNON_WAIT_SEC（v180 起为 0，原作没有这一步）；
         * ③ 瞬移到落点正上方、离地 CANNON_RISE_HEIGHT 处，以
         *    CANNON_FALL_SPEED 初速 + CANNON_FALL_GRAVITY 加速下坠。
         *
         * v180 按原作 CannonComponent.cs 对齐：
         *   上升 = Tween(global_position:y, 600, 0.75s)  -> 800 px/s，纯竖直；
         *   下落 = BulletFieldSpawnOverrides{ useFall=1,
         *          zOverride=markerProjectileHeight(600),
         *          ySpeedOverride=markerProjectileFallSpeed(800) }，
         *          每帧 ySpeed += gravity(245)，所以是「800 初速 + 245 重力」。
         * 旧实现用 520 上升、屏顶外 120 终点、0 初速 + 1800 重力，
         * 结果是升得慢、落得也慢但末速过猛（砸下来像掉落攻击）。 */
        if (b->cannon_arc_phase == 0) {          /* ① 上升 */
            b->y -= CANNON_RISE_SPEED * dt;
            b->vy  = -CANNON_RISE_SPEED;
            if (b->y <= b->oy - S(CANNON_RISE_HEIGHT)) {
                b->y = b->oy - S(CANNON_RISE_HEIGHT);
                b->vy = 0.0f;
                b->cannon_arc_phase = 1;         /* 进入悬停（v180：立即转 2） */
                b->cannon_arc_wait  = CANNON_WAIT_SEC;
            }
        } else if (b->cannon_arc_phase == 1) {   /* ② 悬停（原作无，WAIT=0） */
            b->vy = 0.0f;
            b->cannon_arc_wait -= dt;
            if (b->cannon_arc_wait <= 0.0f) {
                b->cannon_arc_wait = 0.0f;
                b->x  = b->target_x;             /* 瞬移到落点正上方 */
                /* 弹体在「离地 CANNON_RISE_HEIGHT」处生成（原版 z=600） */
                b->y  = b->target_y - S(CANNON_RISE_HEIGHT);
                b->vy = CANNON_FALL_SPEED;       /* 初速 800，不是从静止开始 */
                b->cannon_arc_phase = 2;
            }
        } else {                                 /* ③ 加速下坠 */
            b->vy += CANNON_FALL_GRAVITY * dt;
            b->y  += b->vy * dt;
        }
    } else {
        b->vy += (b->catapult_physics ? S(CATAPULT_GRAVITY) : PROJECTILE_GRAVITY) * dt;
        b->x += b->vx * dt;
        b->y += b->vy * dt;
    }
    Zombie *catapult_hit = NULL;
    if (b->catapult_physics && b->vy > 0.0f &&
        b->target_y - b->y < S(100.0f) && b->has_target) {
        Zombie *z = battle_zombie_resolve(world->zombies, b->target_id);
        if (z && battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE) &&
            z->row == b->target_row && fabsf(z->x - b->x) < S(25.0f))
            catapult_hit = z;
    }
    /* v165：落地必须「已经过了抛物线顶点、正在下落」。
     * 旧条件只看 b->y >= b->target_y —— 瞄准**上方**的行时（加农炮炮口
     * 本身就比目标地面低，即 y 更大），创建的那一帧就已经满足，
     * update_lob 第一帧直接判落地：炮弹还没飞出炮口就原地爆炸
     * （用户 2026-11-09 报「豌豆大炮直接在种植位置爆炸」）。
     * 加 vy > 0 闸门后，上升段一律不判落地；同时 fire_cannon_shell()
     * 会把抛高抬到能越过目标（否则顶点不够高会在半空判落）。
     * 投手弹 vy 初值也是负的，行为不变。 */
    if (catapult_hit || (b->vy > 0.0f && b->y >= b->target_y)) {
        /* v165：把落点回退到精确穿越 target_y 的那一点。
         * 逐帧积分会让落点比目标近十几像素（帧率越低差得越多），而落点列
         * 决定了 3x3 / 5x5 窗口的中心，偏差累积到格边界就会整体偏一格。
         * 用上一帧的 y 做线性插值反算 —— 只在「空中穿越」时修正；
         * catapult_hit 是真命中点，坐标不能动。 */
        if (!catapult_hit && b->vy > 0.0f) {
            float prev_y = b->y - b->vy * dt;
            float span_y = b->y - prev_y;
            if (span_y > 0.0f && prev_y < b->target_y) {
                float frac = (b->target_y - prev_y) / span_y;
                if (frac < 0.0f) frac = 0.0f; else if (frac > 1.0f) frac = 1.0f;
                b->x -= b->vx * dt * (1.0f - frac);
                b->y = b->target_y;
            }
            /* 手动炮：落点严格等于玩家指定的格心（见 Bullet.snap_x）。 */
            if (b->snap_x) { b->x = b->target_x; b->y = b->target_y; }
        }
        if (effects->impact) projectile_effect_impact(effects, b);
        /* v215：玉米卷迫击炮的落点格全体伤害 / 黄油已经在
         * battle.c::projectile_impact() 里结算完，这里不能再走下面的
         * 通用单体命中，否则同一只僵尸会被重复打一次。 */
        if (b->land_cell_all) { b->used = 0; return; }
        /* v318：土豆加农炮落点判定 = 1.5 格宽 × 本行。
         * 它的 spec.aoe 一直是 0，于是落到下面的单体命中，只打锁定那一只
         * 僵尸 —— 维护者 2026-12-04 反馈「爆炸范围太小，要大 1/2」。
         * 这里只放宽**伤害窗口**、不并进下面的 aoe 分支，是为了不连带激活
         * cannon_land 的 PB_LAND_SUN50（没打到东西就种阳光土豆雷 / 掉阳光），
         * 那是另一条行为、本次不动。横向半宽 0.75 格 = 直径 1.5 格。 */
        int potato_cob = b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
                         !strcmp(TD_PROJECTILES[b->ptype].name, "PotatoCobCannonCob");
        if (potato_cob && b->aoe <= 0) {
            for (int k = 0; k < ZOMBIE_COUNT; k++) {
                Zombie *z = &world->zombies[k];
                int ash = z->used && !z->hypno && !z->blowing &&
                          zombie_underground_hidden(z);
                if (!battle_projectile_target_allowed(z, b,
                        ash ? BATTLE_TARGET_ASH : BATTLE_TARGET_LOB_COMPAT)) continue;
                if (z->row != b->target_row) continue;
                if (fabsf(z->x - b->x) > S(CELL_W) * 0.75f) continue;
                if (ash) projectile_effect_damage_ash(effects, z, b->dmg);
                else     projectile_effect_damage(effects, z, b->dmg);
            }
        } else if (b->aoe > 0) {
            /* ---- 加农炮弹：落点范围伤害 ----
             * 原作 TowerDefenseProjectileEffectCobCannonExplode.cs:34
             *   CreateExplode(GlobalPosition, new Vector2(1.5f, 1.5f), ...)
             * 而 TowerDefenseExplode.cs:414 的 CreateExplode 默认
             * useGridRange=true，:612 把 Size 截成 Vector2I(1.5)->(1,1) 后交给
             *   GetCharactersForGridWindowList(gx, gy, w, h)
             * —— w/h 是**半径**（同一函数传 (0,0) 就是单格，见
             * WildMineCannonLandingEvent.cs:181），所以命中范围是
             * **落点格为中心 3×3 格**，不是按像素铺开的圆。
             *
             * 旧实现横向只比 fabsf(z->x - b->x) <= 1*CELL_W（±1 格宽的像素半径），
             * 实际只覆盖 2 格宽：落点左右两格里靠外的那半格炸不到，
             * 与「3×3 格」对不上（用户 2026-11-06 报「爆炸范围可能有问题」）。
             * 改成**按格窗口**判定，与原作一致；行仍然是 ±aoe 行。 */
            int   trow = b->target_row;   /* 落点所在行（可能跨行） */
            int   tcol = terrain_point_grid_col(trow,b->x);
            for (int k = 0; k < ZOMBIE_COUNT; k++) {
                Zombie *z = &world->zombies[k];
                /* v81：玉米炮是灰烬武器（CannonComponent 落点 ExplodeHurt），
                 * 能砸死还在地下的矿工。只对「确实在地下」的目标开这个口子，
                 * 并且走独立的 damage_ash 回调，普通伤害闸门不动。 */
                int ash = z->used && !z->hypno && !z->blowing &&
                          zombie_underground_hidden(z);
                if (!battle_projectile_target_allowed(z, b,
                        ash ? BATTLE_TARGET_ASH : BATTLE_TARGET_LOB_COMPAT)) continue;
                if (abs(z->row - trow) > b->aoe) continue;
                /* v279：载具按包围盒的格列区间判，车头压进落点窗口即算命中。 */
                if (!battle_zombie_in_grid_window(trow, tcol, b->aoe, b->aoe, z)) continue;
                int garg_alive=z->hp>0 && !z->dying && !z->hypno &&
                    z->type>=0 && z->type<TD_ZOMBIE_DEF_COUNT &&
                    strstr(TD_ZOMBIE_DEFS[z->type].name,"Gargantuar")!=NULL;
                if (ash) projectile_effect_damage_ash(effects, z, b->dmg);
                else     projectile_effect_damage(effects, z, b->dmg);
                if(garg_alive && (z->dying || z->hp<=0 || !z->used) &&
                   b->ptype>0 && b->ptype<TD_PROJECTILE_COUNT &&
                   !strcmp(TD_PROJECTILES[b->ptype].name,"CobCannonCob"))
                    achievements_battle_cob_kill();
            }
            /* v164：本战场合（爆炸/加农炮落点）走 damage() 而不是 hit()，
             * 不经过 battle_damage_projectile_hit() 的减速/黄油结算。
             * 寒冰炮的「冰冻」是全场的冷效果而不是单只减速，已挪到
             * 下面的 cannon_land 回调（battle_plants_cold_all）。 */
            /* v164 手动炮落点附加效果：冰冻 / 弹坑 / 阳光 / 南瓜 / 花瓶。
             * 放在 AOE 伤害之后 —— 原作 Explode 脚本都是先 CreateExplode
             * 再执行附加动作。 */
            if (b->cannon_land && effects->cannon_land) projectile_effect_cannon_land(effects, b);
            /* v163 豌豆大炮：1800 的 3x3 已经结算完，再来一轮豌豆炸弹。
             * 放在伤害之后：原作的 CreateExplode 在 AttackCreateAsync 之前，
             * 同一帧里先炸后喷。 */
            if (b->pea_bomb && effects->pea_bomb) projectile_effect_pea_bomb(effects, b);
        } else {
            /* 单体命中（豌豆大炮：baseDamage 是直伤，不溅射）。
             * 落点行可能是别的行（自动瞄准最密集处），
             * 所以这里用 target_row 而不是射手所在行。 */
            int   trow = b->target_row;
            Zombie *hit = catapult_hit;
            ProjectileRowCandidateQuery lob_rows = projectile_query(world, trow, trow, 0, !b->catapult_physics);
            for (int k = projectile_row_candidate_next(&lob_rows);
                 !b->catapult_physics && k >= 0;
                 k = projectile_row_candidate_next(&lob_rows)) {
                Zombie *z = &world->zombies[k];
                if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_LOB_COMPAT) || z->row != trow) continue;
                if (fabsf(z->x - b->x) < 34.0f) { if (!hit || z->x < hit->x) hit = z; }
            }
            /* MelonDefault and WinterMelonDefault: the direct victim is
             * excluded from the separate 25% grid-window explosion.
             * v111：扩展成整族西瓜类（Melon / WinterMelon / WinterMelonX /
             * GoldMelon / SpikeMelon）——它们的 .tres 都带 useRange AOE，
             * 之前只精确比 "Melon"/"WinterMelon"，把抛射的变体漏掉了。 */
            const char *name = b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT
                             ? TD_PROJECTILES[b->ptype].name : "";
            int melon = strstr(name, "Melon") != NULL;
            Bullet splash = *b;
            if (hit) projectile_effect_hit(effects, b, hit);
            if (!strcmp(name, "Gloom") && effects->gloom) projectile_effect_gloom(effects, &splash, hit);
            if (melon) {
                float center_x = hit ? hit->x : b->x;
                int center_col = terrain_point_grid_col(trow,center_x);
                /* v310/v386：极寒冰瓜投手溅射固定 60 点（WMX_SPLASH_DMG）；
                 * 其余西瓜类仍是「弹伤 x0.25」。只认植物阵营的弹，
                 * 免得僵尸冰瓜投手发射的同名弹被一起改。 */
                if (b->camp == BULLET_CAMP_PLANT && !strcmp(name, "WinterMelonX"))
                    splash.dmg = WMX_SPLASH_DMG;
                else
                    splash.dmg *= 0.25f;
                for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                    Zombie *z = &world->zombies[k];
                    if (z == hit || !battle_projectile_target_allowed(z, &splash, BATTLE_TARGET_ACQUIRE)) continue;
                    int col = terrain_point_grid_col(z->row,z->x);
                    if (col != center_col || abs(z->row - trow) > 1) continue;
                    /* Use a copy: the standard callback applies ice to each
                     * victim and retires its projectile after damage. */
                    Bullet effect = splash;
                    projectile_effect_hit(effects, &effect, z);
                }
            }
            /* ---- v315 爆米花 / 冰爆米花的落点 3×3 范围伤 ----------------
             * 原作 Popcorn.tres / IcePopcorn.tres：
             *   useRange=true / rangeSize=(1.5,1.5) / hitPesontage=0.5
             * (Vector2I)(1.5,1.5) -> (1,1) 是 GetCharactersForGridWindowList
             * 的**半径**，所以是落点格为中心的 3×3 格；窗口内每只僵尸走
             * ProjectileHurt(isRange:true)，伤害是弹伤的一半。
             * Butter.tres 没有 useRange，黄油弹只打单体，这里刻意只认
             * 两个精确名字（不能用子串，免得以后 CobCannonPopcorn 被误伤）。
             *
             * IcePopcorn 的 hitCharacterEventList=AddBuff(IceSpeedDown) 对
             * 窗口内**每只**僵尸生效：弹体自带 b->frozen=1，逐只复制后
             * effects->hit() -> battle_damage_projectile_hit() 会各自挂
             * z->slow，不必在这里另写一遍。
             * 只在抛射落地这一路结算：Popcorn 恒由爆米花投手发射
             * （trajectory=2 LOB），不存在直线弹，所以 battle.c::bullet_hit
             * 里不需要对称补一份，也不会和 melon 分支重复。 */
            int popcorn = !strcmp(name, "Popcorn") || !strcmp(name, "IcePopcorn");
            if (popcorn) {
                float center_x = hit ? hit->x : b->x;
                int center_col = terrain_point_grid_col(trow,center_x);
                Bullet pop_splash = *b;
                pop_splash.dmg = b->dmg * POPCORN_SPLASH_SCALE;
                for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                    Zombie *z = &world->zombies[k];
                    if (z == hit || !battle_projectile_target_allowed(z, &pop_splash,
                                                                      BATTLE_TARGET_ACQUIRE)) continue;
                    int col = terrain_point_grid_col(z->row,z->x);
                    if (abs(col - center_col) > 1 || abs(z->row - trow) > 1) continue;
                    Bullet effect = pop_splash;
                    projectile_effect_hit(effects, &effect, z);
                }
            }
        }
        b->used = 0;
    }
}

static void update_track(const BattleProjectileWorld *world, Bullet *b, float dt,
                         const BattleProjectileEffects *effects) {
    /* Retain the exact entity across movement and row changes. Velocity still
     * retargets directly; angle interpolation is a separate behavior concern. */
    Zombie *target = find_tracking_target(world, b);
    if (target) {
        float dx = target->x - b->x;
        float dy = terrain_shot_y_x(world->map,target->row,target->x) - b->y;
        float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.001f) {
            float wanted = atan2f(dy, dx);
            float delta = remainderf(wanted - b->visual_rotation, 6.28318530718f);
            b->visual_rotation += delta * (dt * 5.0f);
            /* 归一化方向 * speed（原作 ProcessTrackData 的 reference.vel）*/
            b->vx = dx / len * b->speed;
            b->vy = dy / len * b->speed;
        }
        float px = b->x, py = b->y;
        b->x += b->vx * dt;
        b->y += b->vy * dt;
        if (highland_wall_hit(world, b, px, py)) return;
        /* Shared legacy contact convention; exact source boundary semantics
         * remain a separately tracked issue (see the stage-two notes). */
        float tx = target->x, ty = terrain_shot_y_x(world->map,target->row,target->x);
        float entry_t = 0.0f;
        BattleCircleContact contact = battle_segment_circle_contact(
            px, py, b->x, b->y, tx, ty, b->hit_radius * b->hit_radius, &entry_t);
        if (contact == BATTLE_CIRCLE_ENTRY) {
            b->x = px + (b->x - px) * entry_t;
            b->y = py + (b->y - py) * entry_t;
        }
        int hit = contact != BATTLE_CIRCLE_NONE;
        if (hit) {
            projectile_effect_hit(effects, b, target);
        } else if (battle_projectile_travel_exceeded(b)) {
            /* 有目标时不查地图边界（原作亦然），但射程照样生效：
             * ProcessTrackData 的 fireLength 判据在 if/else 之外。 */
            b->used = 0;
        }
    } else {
        /* BulletField.ProcessTrackData: preserve a 2D direction without a target. */
        float vx = b->vx, vy = b->vy;
        float len2 = vx * vx + vy * vy;
        if (len2 <= 0.01f) { vx = b->dir < 0 ? -1.0f : 1.0f; vy = 0; }
        float len = sqrtf(vx * vx + vy * vy);
        b->vx = vx / len * b->speed;
        b->vy = vy / len * b->speed;
        float previous_x = b->x, previous_y = b->y;
        b->x += b->vx * dt;
        b->y += b->vy * dt;
        if (highland_wall_hit(world, b, previous_x, previous_y)) return;
        if (battle_projectile_outside_bounds(b, &world->bounds)) b->used = 0;
        else if (battle_projectile_travel_exceeded(b)) b->used = 0;
    }
}

/* v86：多路子弹的 y 扩散。原版 Projectile.cpp:695 的
 *   mPosY += mVelY; mVelY *= 0.97;
 * 是「初速大、随后指数衰减」的渐近曲线，离散帧率下总位移固定 ≈ 一行。
 * 这里用 1-(1-t)^3 的 ease-out 复刻同样的观感（起步快、尾巴慢），
 * 并在 t>=1 时强制落到 spread_y1、清掉 spread，避免浮点残差让子弹
 * 永远停在两行之间。植物弹与僵尸弹两条通道都调它。 */
/* IceCactus is the air-first spread shooter. Keep its launch lift for the
 * entire fan, but don't count that vertical lift as travel to another lane.
 * oy is the real muzzle; spread_y0 is its unraised lane reference. */
static inline float spread_muzzle_lift(const Bullet *b) {
    return b->air_first ? b->spread_y0 - b->oy : 0.0f;
}

void battle_projectile_advance_spread(Bullet *b, float dt) {
    if (!b->spread || b->air_first == AIR_FIRST_TERRAIN_ARC) return;
    const float lift = spread_muzzle_lift(b);
    b->spread_t += dt / BULLET_SPREAD_SEC;
    if (b->spread_t >= 1.0f) {
        b->spread_t = 1.0f;
        b->y = b->spread_y1 - lift;
        b->spread = 0;
        return;
    }
    float u = 1.0f - b->spread_t;
    float e = 1.0f - u * u * u;
    b->y = b->spread_y0 + (b->spread_y1 - b->spread_y0) * e - lift;
}

static void straight_hit(const BattleProjectileWorld *world, Bullet *b, Zombie *hit,
                         const BattleProjectileEffects *effects);

/* Terrain-aware cactus: follow a single visible path in the assigned lane.
 * No target is kept across ticks. Source and destination can have different
 * ground projections, and a balloon may land while the needle is in flight. */
static void update_cactus_needle(const BattleProjectileWorld *world, Bullet *b, float dt,
                              const BattleProjectileEffects *effects) {
    Zombie *aim = NULL;
    float distance = INFINITY;
    ProjectileRowCandidateQuery row = projectile_query(world,b->row,b->row,1,1);
    for (int k=projectile_row_candidate_next(&row); k>=0;
         k=projectile_row_candidate_next(&row)) {
        Zombie *z=&world->zombies[k];
        if ((z->row!=b->row && !z->boss_classic) ||
            !battle_projectile_target_allowed(z,b,BATTLE_TARGET_ACQUIRE)) continue;
        if (b->pierce_left>0 && (b->hitmask[k>>6] & (1ull<<(k&63)))) continue;
        float ahead=(z->x-b->x)*b->dir;
        if (ahead < -b->hit_radius) continue;
        if (aim && (z->air != aim->air ? !z->air : ahead>=distance)) continue;
        aim=z;
        distance=ahead;
    }
    const float px=b->x, py=b->y;
    /* After a piercing hit or on an empty flank, aim at the terrain
     * ahead. Do not wait until the projectile is inside the wall to turn.
     * A live target on this side of the slope still takes priority. */
    /* Same chest anchor as the two-dimensional spike/volley contact test.
     * Lateral lane travel never counts as vertical reach. */
    const float base=cell_bottom(b->row)-S(59.f+(aim && aim->air ? 54.f : 0.f));
    const float actual=base+S(terrain_surface_dy_x(world->map,b->row,aim?aim->x:b->x));
    float chest=actual;
    if (b->dir>0 && terrain_is_highland_cell(b->row,DAVE_HIGHLAND_C0)) {
        const float far=W2SX(DAVE_HIGHLAND_X0+DAVE_HIGHLAND_COLS*DAVE_HIGHLAND_COL_W);
        /* A target beyond the far lip must not lower the whole flight.
         * Turn down near the exit, but collide only at its true height. */
        if ((!aim && b->x<far) ||
            (aim && aim->x>=far && b->x<far-S(DAVE_HIGHLAND_SLOPE_W)))
            chest=base+S(terrain_hl_dy(b->row));
    } else if (!aim && b->dir>0 && world->map && world->map->is_roof) {
        chest=base+S(roof_dy_col(world->map,COLS-1));
    }
    if (b->ice_arc_seconds<=0.f || fabsf(chest-b->spread_y1)>S(10.f)) {
        b->spread_y0=py;
        b->spread_y1=chest;
        b->spread_t=0.f;
        /* A body already overlapping the back of the muzzle can leave the
         * contact circle before the usual short drop. Keep the shot forward,
         * but finish the turn earlier while horizontal overlap remains. */
        float near_time=.125f;
        if (distance<0.f)
            near_time=fmaxf(.05f,fminf(near_time,(distance+b->hit_radius)/S(28.f)));
        b->ice_arc_seconds=aim ? fminf(BULLET_SPREAD_SEC,
            fmaxf(near_time,distance/fmaxf(b->speed,1.f))) : BULLET_SPREAD_SEC;
    }
    float left=(1.f-b->spread_t)*b->ice_arc_seconds;
    float dx=b->speed*dt;
    /* At bite range shorten the horizontal run, not the collision test.
     * Leave enough frames to see the needle turn down from the muzzle. */
    if (aim && left>0.f && (distance<0.f || fabsf(chest-py)>b->hit_radius*.5f)) {
        float room=fmaxf(0.f,distance+b->hit_radius*.35f);
        dx=fminf(dx,room*fminf(1.f,dt/left));
    }
    b->x+=dx*b->dir;
    b->spread_t=fminf(1.f,b->spread_t+dt/b->ice_arc_seconds);
    float t=b->spread_t;
    /* Hermite easing: horizontal tangent at launch and on arrival. A small
     * arch near the midpoint softens the fan, without an end bounce. */
    float bend=t*(1.f-t);
    float dy=b->spread_y1-b->spread_y0;
    b->y=b->spread_y0+dy*t*t*(3.f-2.f*t)
         -fminf(S(5.f),fabsf(dy)*.1f)*16.f*bend*bend;
    if (t>=1.f) b->spread=0;
    /* After the fan has opened most of the flight is flat. Do not pay
     * for atan2f on every frame of that straight section. */
    if (dt>0.f)
        b->visual_rotation=b->y==py && b->x>=px ? 0.f : atan2f(b->y-py,b->x-px);
    if (highland_wall_hit(world,b,px,py)) return;
    /* ENDPOINT deliberately leaves contact untouched; only ENTRY replaces it. */
    float contact=1.f;
    if (aim && battle_segment_circle_contact(px,py,b->x,b->y,aim->x,actual,
               b->hit_radius*b->hit_radius,&contact)!=BATTLE_CIRCLE_NONE) {
        b->x=px+(b->x-px)*contact;
        b->y=py+(b->y-py)*contact;
        straight_hit(world,b,aim,effects);
        return;
    }
    /* A raised top-row muzzle on a pot can lie above the map. Allow only
     * the return arc to cross the top margin; side/bottom exits still cull. */
    BattleProjectileBounds bounds=world->bounds;
    if (t<1.f && b->spread_y0<bounds.top && b->spread_y1>=bounds.top)
        bounds.top=b->spread_y0;
    if (battle_projectile_outside_bounds(b,&bounds) ||
        battle_projectile_travel_exceeded(b)) b->used=0;
}

static void update_straight(const BattleProjectileWorld *world, Bullet *b, float dt,
                         const BattleProjectileEffects *effects) {
    if (b->air_first==AIR_FIRST_TERRAIN_ARC) {
        update_cactus_needle(world,b,dt,effects);
        return;
    }
    float previous_x = b->x, previous_y = b->y;
    b->x += b->speed * (float)b->dir * dt;
    if (highland_wall_hit(world, b, previous_x, previous_y)) return;
    /* Bounds are map-based and independent of travel direction.
     * 顺序对齐 ProcessShooterData: 先判地图边界，再判射程。 */
    if (battle_projectile_outside_bounds(b, &world->bounds)) {
        b->used = 0;
        return;
    }
    if (battle_projectile_travel_exceeded(b)) {
        b->used = 0;
        return;
    }
    /* v341 海盗三线射手「对宝箱特攻」：PeaBomb / CaskPea 撞上宝箱格就按
     * hitChestsScale=3 扣宝箱的血，这一发消失。宝箱在移植里是占格障碍
     * （Grave），本来不吃任何弹丸伤害；只有这两种弹开这个口子，
     * 别的植物照旧从宝箱上面飞过去。 */
    if (b->camp == BULLET_CAMP_PLANT && !b->lob && b->ptype > 0 &&
        b->ptype < TD_PROJECTILE_COUNT) {
        const char *pj = TD_PROJECTILES[b->ptype].name;
        if (!strcmp(pj, "PeaBomb") || !strcmp(pj, "CaskPea")) {
            if (battle_world_chest_damage(world->graves, b->row,
                                          terrain_point_grid_col(b->row,b->x),
                                          b->dmg * PIRATE_CHEST_MULT)) {
                if (effects->impact) projectile_effect_impact(effects,b);
                b->used = 0;
                return;
            }
        }
    }
    /* 命中本行、且在子弹前进方向上最靠前的僵尸。
     * v86：扩散途中弹丸的物理 y 正从射手行移向目标行，按「当前高度最近的
     * 行」结算命中（原版 BulletField 按坐标判定，不认逻辑行）；扩散结束
     * 后 b->spread=0，回到按 b->row 的常规判定。 */
    int spreading = b->spread;
    const float lane_y = spreading ? b->y + spread_muzzle_lift(b) : b->y;
    /* v158：airFirst 仙人掌的刺对空优先。
     * 原作 FireComponent.cs:3616 在 airFirst=true 时跑两轮 priority pass：
     * 第 0 轮只跑 collisionFlags & 2（OFF_GROUND / 空中）那条 check，
     * 有气球就 return，根本不进地面那轮；FireComponentExtendCactus 同时
     * 切 ToUp 用长高版动画。移植版是单一直线 Spike，没有逐发目标，
     * 于是在命中侧动态执行同一口径：本行前方**只要还有飞着的气球**，
     * 这颗刺就穿过地面僵尸只打气球（等价于原作对空时
     * catapultHeight=400 的越顶抛射，本来也不碰地面单位）。
     * 气球落地 / 被打爆后 air_only 立即归 0，已经在飞的刺会恢复打地面，
     * 不会白白飞出屏。每帧重算而不锁死发射瞬间，才贴近原作状态机。 */
    int air_only = 0;
    if (b->air_first) {
        ProjectileRowCandidateQuery air_rows = projectile_air_query(world, b->row, !spreading);
        for (int k = projectile_row_candidate_next(&air_rows); k >= 0;
             k = projectile_row_candidate_next(&air_rows)) {
            Zombie *z = &world->zombies[k];
            if (!z->air || !battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
            if (spreading ? (fabsf(terrain_shot_y_x(world->map,z->row,z->x) - lane_y) > S(CELL_H) * 0.5f)
                          : (z->row != b->row)) continue;
            if (b->dir > 0 ? z->x > b->x - b->hit_radius
                           : z->x < b->x + b->hit_radius) { air_only = 1; break; }
        }
    }
    Zombie *hit = NULL;
    ProjectileRowCandidateQuery hit_rows = projectile_query(world, b->row, b->row, 1, !spreading);
    for (int k = projectile_row_candidate_next(&hit_rows); k >= 0;
         k = projectile_row_candidate_next(&hit_rows)) {
        Zombie *z = &world->zombies[k];
        int row_ok = z->boss_classic || (spreading
            ? (fabsf(terrain_shot_y_x(world->map,z->row,z->x) - lane_y) <= S(CELL_H) * 0.5f)
            : (z->row == b->row));
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE) || !row_ok) continue;
        if (air_only && !z->air) continue;
        /* v313 宝藏树桩：宝箱弹出膛锁定「同行血量最高」的僵尸，途中
         * 穿过其它僵尸一律不结算，只在锁定目标身上开箱。
         * 目标死亡 / 被魅惑 / 被弹飞过头时，battle_richwood_update()
         * 会逐帧解除锁定回退成普通直线弹，避免宝箱弹空飞出屏。 */
        if (b->chest_bullet && b->has_target) {
            Zombie *locked = battle_zombie_resolve(world->zombies, b->target_id);
            if (z != locked) continue;
        }
        /* v171：有限穿透弹（仙人掌）已结算过的僵尸不再重复命中。 */
        if (b->pierce_left > 0 &&
            (b->hitmask[k >> 6] & (1ull << (k & 63)))) continue;
        if (fabsf(z->x - b->x) < b->hit_radius) {
            /* 向右射时取最左边的（最先碰到），向左射时取最右边的 */
            if (!hit || (b->dir > 0 ? z->x < hit->x : z->x > hit->x)) hit = z;
        }
    }
    if (hit) straight_hit(world,b,hit,effects);
}

/* Both straight paths must preserve the pre-hit snapshots, portal
 * absorption, per-victim mask and finite penetration count. */
static void straight_hit(const BattleProjectileWorld *world, Bullet *b, Zombie *hit,
                         const BattleProjectileEffects *effects) {
    int k = (int)(hit - world->zombies);
    /* v223：必须在 effects->hit() **之前**取快照 —— 气球被打爆时
     * battle_damage_land() 会立刻把 z->air 清 0，之后就读不到了。 */
    int hit_was_air = hit->air;
    /* 必须先取快照：effects->hit 可破盾/变身/击杀目标。 */
    int absorbed = battle_projectile_absorbed_by_portal(hit, b);
    projectile_effect_hit(effects, b, hit);
    if (absorbed) return; /* 吸收终止弹丸，不得继续范围溅射/穿透 */
    /* v214：骄阳火球的轻微溅射 —— 命中点上下各 1 行、横向半格内的其它
     * 僵尸各吃 10 点**固定**伤害（维护者口径：溅射只有 10 点）。
     * 直伤仍由 effects->hit 结算（按有没有手持盾分 40 / 20 + 点燃），
     * 这里走 effects->damage 绕开那一套，所以溅射不点燃、不受盾影响。 */
    if (b->sunfire) {
        for (int j = 0; j < ZOMBIE_COUNT; ++j) {
            Zombie *z = &world->zombies[j];
            if (z == hit) continue;
            if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
            if (abs(z->row - hit->row) > 1) continue;
            if (fabsf(z->x - hit->x) > S(CELL_W) * 0.5f) continue;
            projectile_effect_damage(effects, z, 10.0f);
        }
    }
    /* v171：仙人掌/双发仙人掌穿透 3 只。
     * effects->hit() 会按普通命中把 b->used 清零；还有剩余穿透次数时
     * 把它恢复，并记下 hitmask，避免同一只被连续多帧重复扣血。
     * v223：刺打到飞行单位（气球）这一发不恢复 —— 直接消耗掉，
     * 后面的僵尸吃不到这颗刺（维护者：打气球不再穿透）。
     * v321：骄阳尖刺（Bullet.balloon_pass）例外 —— 打的是**气球**时
     * 不消耗，刺继续往后飞；打到别的空中单位仍按 balloon_stop 消耗。
     * 判据用命中前的 hit_was_air 快照 + 名字，别改成读 hit->air：
     * 气球被打爆时 battle_damage_land() 已经把它清 0 了。 */
    if (b->pierce_left > 0) {
        b->hitmask[k >> 6] |= 1ull << (k & 63);
        b->pierce_left--;
        if (b->balloon_stop && hit_was_air &&
            !(b->balloon_pass && !strncmp(zdef(hit)->name, "ZombieBalloon", 13)))
            b->pierce_left = 0;
        if (b->pierce_left > 0) b->used = 1;
    }
}

/* 落雪弹（v93 雪花寒冰菇）：从屏幕上方匀速下落，命中本 x 处最靠上
 * （最先被砸到）的僵尸。原作 PlantSnowShroom.cs 的 useFall 投射物就是这样
 * 从天而降、落点命中，不走抛物线。
 * 注意：不能调用 battle_projectile_outside_bounds —— 它把 y<0（屏幕上方）
 * 判成越界，而落雪弹正是从屏幕外上方开始的；这里改为落到 playfield 底部
 * （WORLD_H）即销毁，不落地再砸。 */
static void update_fall(const BattleProjectileWorld *world, Bullet *b, float dt,
                        const BattleProjectileEffects *effects) {
	float old_y = b->y;
	b->y += b->vy * dt;
	if (b->y >= S(WORLD_H) + S(20.0f)) { b->used = 0; return; }
	Zombie *hit = NULL;
	float hit_cy = 0.0f;
	ProjectileRowCandidateQuery live = projectile_pool_query(world, 0);
	for (int k = projectile_row_candidate_next(&live); k >= 0;
	     k = projectile_row_candidate_next(&live)) {
		Zombie *z = &world->zombies[k];
		if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
		float cx = z->x;
		float cy = cell_bottom(z->row) + S(terrain_surface_dy_x(world->map,z->row,z->x)) - S(59.0f) - (z->air ? S(54.0f) : 0.0f);
		float rr = b->hit_radius + S(28.0f);
		if (battle_segment_circle_contact(b->x, old_y, b->x, b->y, cx, cy, rr * rr, NULL)
				!= BATTLE_CIRCLE_NONE) {
			/* 取最先被砸到的：y 最小（最靠上） */
			if (!hit || cy < hit_cy) { hit = z; hit_cy = cy; }
		}
	}
	if (hit) projectile_effect_hit(effects, b, hit);
}

/* 僵尸槽位复用：清掉所有存活穿透弹对 slot 的命中记录。
 * T15：Cupid 等走普通 update_straight 但 pierce_left>0 的弹也持有
 * hitmask。旧判据只认 b->pierce / nutpult 会漏掉 Cupid，新僵尸沿用已命中位。
 * 不改变动画/弹道/弹种字段，仍只在出生复用时扫描。 */
void battle_projectiles_forget_zombie(Bullet *bullets, int slot) {
    if (!bullets || slot < 0 || slot >= ZOMBIE_COUNT) return;
    const int word = slot >> 6;
    const unsigned long long bit = 1ull << (slot & 63);
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &bullets[i];
        /* 穿透刺、坚果投手以及走普通直线弹道的 Cupid / 有限穿透。 */
        if (!b->used || (!b->pierce && !b->nutpult && b->pierce_left <= 0)) continue;
        b->hitmask[word] &= ~bit;
    }
}

/* ---- v217 传送猫尾草的弹丸演出 --------------------------------------
 * v221（用户 2026-11-11 改时长/落点）：出手后 **0.3 秒内就整颗渐隐消失**，
 * 然后**忽然**在僵尸附近 2 格内渐现，接着正常追踪命中；命中时另有 10%
 * 概率把僵尸送回 1.5 格（见 bullet_hit / battle_zombie_tp_begin）。
 *   0.18s 追踪飞行（alpha 1）
 * + 0.12s 渐隐（alpha 1 -> 0）      = 0.30s 整颗消失
 * + 瞬移到目标附近 2 格
 * + 0.10s 渐现（alpha 0 -> 1）       「忽然出现」
 *
 * 演出期间这颗弹**不进任何通用弹道分支**：不结算命中（否则追踪弹几帧内
 * 就打中目标，传送根本没机会发生）、不判越界、不判射程。追踪移动复用
 * find_tracking_target() 的速度解算，所以「飞行 0.18 秒」确实是在朝目标追。
 * 只有 fire_bullet_proj() 按发射者 PlantCatTailTP 置的 tp=1 会进来。 */
#define TP_FLY_SEC    0.18f
#define TP_FADE_SEC   0.12f   /* 渐隐：出手到消失合计 0.30s */
#define TP_IN_SEC     0.10f   /* 渐现：短，读作「忽然出现」 */
#define TP_NEAR_CELLS 2.0f    /* 重新出现的位置：目标附近 2 格 */

static void tp_track_move(const BattleProjectileWorld *world, Bullet *b, float dt) {
    Zombie *target = find_tracking_target(world, b);
    if (target) {
        float dx = target->x - b->x;
        float dy = terrain_shot_y_x(world->map,target->row,target->x) - b->y;
        float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.001f) {
            float wanted = atan2f(dy, dx);
            float delta = remainderf(wanted - b->visual_rotation, 6.28318530718f);
            b->visual_rotation += delta * (dt * 5.0f);
            b->vx = dx / len * b->speed;
            b->vy = dy / len * b->speed;
        }
    }
    b->x += b->vx * dt;
    b->y += b->vy * dt;
}

/* 返回 1 = 本帧被演出独占，主循环不要再走 update_track() 等分支。 */
static int tp_exclusive(const BattleProjectileWorld *world, Bullet *b, float dt) {
    if (!b->tp || b->tp_phase >= 3) return 0;
    b->tp_t += dt;
    switch (b->tp_phase) {
    case 0:
        tp_track_move(world, b, dt);
        b->tp_alpha = 1.0f;
        if (b->tp_t >= TP_FLY_SEC) { b->tp_phase = 1; b->tp_t -= TP_FLY_SEC; }
        return 1;
    case 1:
        tp_track_move(world, b, dt);
        b->tp_alpha = 1.0f - b->tp_t / TP_FADE_SEC;
        if (b->tp_alpha < 0.0f) b->tp_alpha = 0.0f;
        if (b->tp_t >= TP_FADE_SEC) {
            Zombie *target = find_tracking_target(world, b);
            if (!target) { b->used = 0; return 1; }  /* 目标已清空，不留下悬空的弹 */
            /* v221：重新出现在目标**附近 2 格**（原来只有 0.8 格）。
             * 落在来路一侧（目标左边）再飞过去，"传送"才看得出来；目标贴
             * 左边界时改落到右侧 —— 否则子弹会出现在草坪之外，玩家看不到
             * 渐现，只看到一颗弹凭空开始飞。 */
            float one_cell = cell_cx(1) - cell_cx(0);
            float nx = target->x - one_cell * TP_NEAR_CELLS;
            if (nx < one_cell * 0.4f) nx = target->x + one_cell * TP_NEAR_CELLS;
            b->x = nx;
            b->y = terrain_shot_y_x(world->map,target->row,target->x);
            b->fly_z = projectile_launch_z(target->row,b->y);
            b->ox = b->x;   /* 传送是一次新的起点，别让累计位移误伤 */
            b->oy = b->y;
            b->tp_phase = 2;
            b->tp_t -= TP_FADE_SEC;  /* 保留超出那一帧，别让每段各多耗 1 帧 */
            b->tp_alpha = 0.0f;
        }
        return 1;
    case 2:
        b->tp_alpha = b->tp_t / TP_IN_SEC;
        if (b->tp_alpha > 1.0f) b->tp_alpha = 1.0f;
        if (b->tp_t >= TP_IN_SEC) {
            b->tp_phase = 3;
            b->tp_t -= TP_IN_SEC;
            b->tp_alpha = 1.0f;
            b->tp = 0;      /* 交回普通弹道，渲染也回到不带 alpha 的路径。
                             * tp_zap 不清 —— 命中时还要靠它抽那 10%。 */
        }
        return 1;
    }
    return 0;
}

void battle_projectiles_update(BattleProjectileWorld world, float dt,
                              const BattleProjectileEffects *effects) {
    assert(world.bullets && world.zombies && effects && effects->hit &&
           effects->damage && effects->damage_body);
    g_projectile_zombies = world.zombies;
    g_projectile_sequence = world.zombie_sequence;
    g_projectile_active = world.zombie_sequence != NULL;
    g_projectile_dirty = 1;
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &world.bullets[i];
        if (!b->used) continue;
        /* v85：僵尸阵营弹（植物僵尸射的豌豆/投手弹）走 battle.c 的独立
         * 「对植物」弹道。这个模块只认 zombies[]，如果放它进来会按植物弹
         * 的索敌规则去打僵尸（甚至打到发射者自己）。 */
        if (b->camp == BULLET_CAMP_ZOMBIE) continue;
        /* v208：小猫向日葵的「小阳光」萤火虫（Bullet.mote）**不是弹丸**。
         * 它由 battle_plants.c::comp_catmote_update 自己维护位置（停草里闪 /
         * 追敌），命中结算也在那里（掉 15 阳光 + 20 伤害）。
         * 放它进下面任何一条弹道分支都会被重力、寿命、射程回收掉 ——
         * 表现就是「小阳光刚飞出来就没了」。整颗跳过。 */
        if (b->mote) continue;
        /* v86：先推进多路扩散，后面的弹道分支与渲染读到的 b->y 才是最新值。 */
        float spread_old_y=b->y;
        battle_projectile_advance_spread(b, dt);
        if (b->y != spread_old_y &&
            battle_projectile_ground_hit(world.map, b, b->x, spread_old_y)) continue;
        /* 自转是**抛射演出**的一部分，不是弹种美术的属性。
         *
         * 原作 TowerDefenseProjectileCreateData.BuildConfig 里，fireMethodFlags
         * 只从「每一发 fire config」取（&2 = catapult），.tres 里的同名字段不参与；
         * 而弹种美术本身可以有两种形态——registry 里同一个 "Melon" 同时登记
         *   MelonDefault（fireMethodFlags=2，catapultHeight 600）与
         *   MelonLine  （无 flags，直线，collisionFlags=1）。
         * 所以「西瓜」既可能是抛射弹，也可能是直线子弹。
         *
         * 旧实现按**弹种名字**无条件加 5 rad/s 自转，于是汉堡射手这类「把西瓜/
         * 卷心菜当直线子弹打出去」的射手也播了抛射的翻滚演出，观感上像被抛出去
         * 的（用户 2026-11-05 反馈）。现改为：抛射用 projectile_spin_lob，
         * 直线/追踪用 projectile_spin_flight（只有星类为真）。
         * 例外仍是 Spike / CabbageCob：它们的抛射朝向由 atan2(vy,vx) 决定。 */
        if (!(b->lob && b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
              (!strcmp(TD_PROJECTILES[b->ptype].name, "Spike") ||
               !strcmp(TD_PROJECTILES[b->ptype].name, "CabbageCob")))) {
            float spin = b->lob ? projectile_spin_lob(b) : projectile_spin_flight(b);
            b->visual_rotation += dt * spin * (b->dir < 0 ? -1.0f : 1.0f);
        }
        if (battle_projectile_timer_expired(b, dt)) {
            b->used = 0; /* expiry despawns; it never fabricates a landing hit */
            continue;
        }
        /* v217：传送猫尾草的演出帧独占 —— 不结算命中、不判越界 / 射程。 */
        if (b->tp && tp_exclusive(&world, b, dt)) continue;
        /* Flags may overlap: preserve the existing branch priority. */
        /* v194：坚果投手专用弹道优先于所有通用弹道。 */
        /* v196：磁力玉米投手同样独占一条弹道（四阶段），不吃 lob。 */
        if (b->mag_lob) update_magnet_lob(&world, b, dt, effects);
        else if (b->nutpult) update_nutpult(&world, b, dt, effects);
        else if (b->pierce) update_pierce(&world, b, dt, effects);
        else if (b->angle) update_angle(&world, b, dt, effects);
        else if (b->lob) update_lob(&world, b, dt, effects);
		else if (b->track) update_track(&world, b, dt, effects);
		else if (b->fall)  update_fall(&world, b, dt, effects);
		else update_straight(&world, b, dt, effects);
    }
    g_projectile_active = 0;
    g_projectile_zombies = NULL;
    g_projectile_sequence = NULL;
}
