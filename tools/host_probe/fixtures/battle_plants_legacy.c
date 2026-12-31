/* 差分基线（v40 重冻）。
 *
 * 本文件 = native/src/battle/battle_plants.c 在同一提交点的逐字副本，
 * 只把 4 个对外入口改名为 legacy_plants_*，好和现役实现同时链接、做逐字节
 * 状态差分（tools/host_probe/plants_probe.c）。
 *
 * 为什么是「现役副本」而不是更早的 Git 版本：
 *   v40 按逆向源码逐株修正了爆炸/成长等机制，这些是**有意变更**，
 *   基线必须跟着走一次；基线的作用是「以后再改时，别的植物会不会被
 *   顺手碰坏」，而不是「和旧行为保持一致」。
 *
 * 更新方式：改完机制、跑通 check_plant_mechanics 之后，
 *   执行 work/_refreeze2.py 重新生成本文件并刷新 FIXTURE_SHA。
 *   改动夹具必须是一次显式的、说得出理由的动作，不能顺手同步。
 */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "battle_internal.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "battle_projectiles.h"
#include "plant_behavior.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"
#include "battle_plants.h"
#include "battle_world.h"

typedef struct { Game *world; const BattlePlantEffects *effects; } BattlePlantsContext;

static const TowerDefensePlantRow *pdef(int type) {
    if (type <= 0 || type > TD_PLANT_COUNT) return &TD_PLANTS[0];
    return &TD_PLANTS[type - 1];
}

static inline const TowerDefenseZombieDef *zdef_of(int type) {
    /* 越界兜底也要落回普通僵尸，不能是 DEFS[0]——第 0 条是 ZombieAngel，
     * 那是空中单位（会飞、600 血），兜底成它比兜底成普通僵尸更离谱。 */
    if (type < 0 || type >= TD_ZOMBIE_DEF_COUNT)
        return td_zombie_find("ZombieNormal");
    return &TD_ZOMBIE_DEFS[type];
}

static inline const TowerDefenseZombieDef *zdef(const Zombie *z) {
    return zdef_of(z ? z->type : 0);
}

static int ztype_by_name(const char *name) {
    for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
        if (strcmp(TD_ZOMBIE_DEFS[i].name, name) == 0) return i;
    return 0;
}

static int pj_frozen(BattlePlantsContext *ctx, int pj) {
    (void)ctx;
    if (pj <= 0 || pj >= TD_PROJECTILE_COUNT) return 0;
    const char *nm = TD_PROJECTILES[pj].name;
    return (strstr(nm, "Snow") || strstr(nm, "Ice")) ? 1 : 0;
}

static int pj_lob(BattlePlantsContext *ctx, int pj) {
    (void)ctx;
    if (pj <= 0 || pj >= TD_PROJECTILE_COUNT) return 0;
    const char *nm = TD_PROJECTILES[pj].name;
    if (strstr(nm, "Melon") || strstr(nm, "Cabbage") || strstr(nm, "Kernel") ||
        strstr(nm, "Corn") || strstr(nm, "Cob") || strstr(nm, "Butter") ||
        strstr(nm, "Cask") || strstr(nm, "Cupid"))
        return 1;
    return 0;
}


static void fire_bullet_proj(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d, int ptype,
                             int dir, int proj, float dmg, int butter) {
    (void)ctx;
    PbShot shot;
    if (!pb_shot(ptype, &shot)) return;

    for (int i = 0; i < BULLET_COUNT; i++) {
        if (ctx->world->bullets[i].used) continue;
        Bullet *b = &ctx->world->bullets[i];
        memset(b, 0, sizeof(*b));
        b->used = 1;
        b->row = r;
        b->ptype = proj;
        b->dmg = dmg;
        b->frozen = pj_frozen(ctx, proj);
        b->butter = butter;
        if (proj > 0 && proj < TD_PROJECTILE_COUNT &&
            strstr(TD_PROJECTILES[proj].name, "Butter")) {
            b->butter = 1;
        }
        b->dir = dir < 0 ? -1 : 1;
        /* 这一发能不能打到空中单位（气球）：
         * 由**发射者**的 collisionFlags 决定（原作 bullet 继承 fireCharacter
         * 的 collisionFlags），带 OFF_GROUND 位的植物（仙人掌 11 / 投手 43 /
         * 香蒲 11 / 忧郁菇 43 …）才打得到。 */
        b->air_hit = pb_can_hit_air(ptype);
        b->x = cell_cx(c) + (float)b->dir * 22.0f;
        b->y = cell_shot_y(r);
        b->speed = shot.speed;
        b->track = shot.track;
        b->hit_radius = shot.hitRadius;
        /* 射程：原作 checkDistance = 地图格宽 * fireLength（世界单位），
         * 这里换算成屏幕像素；cells <= 0 表示不限（fireLength = -1）。 */
        b->ox = b->x;
        b->oy = b->y;
        {
            float cells = pb_shot_range(ptype);
            b->travel_limit = (cells > 0.0f) ? S(CELL_W) * cells : 0.0f;
        }

        if (shot.lob) {
            /* 投手找最远目标的上限：对齐 groundRight（草坪右缘 + 1 列）。
             * 原作 FindCatapultTarget 走 GetCharacterTarget(checkCollision)，
             * 同样受 groundRight 约束 —— 僵尸一出生（第 10 列）即可被投手
             * 锁定并抛射，而不是等它踩进草坪。 */
            float tx = GROUND_RIGHT_S - 40.0f;
            for (int k = 0; k < ZOMBIE_COUNT; k++) {
                Zombie *z = &ctx->world->zombies[k];
                if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
                if (z->row == r && z->x > b->x && z->x < tx)
                    tx = z->x;
            }
            float ty = cell_shot_y(r);
            const float G = 2000.0f;
            /* 弧顶高度：shot.height 是世界单位（pb_shot 里已按比例缩到
             * 原作的 1/3），这里换算成屏幕像素，与 b->y 同一坐标轴。 */
            float h = S(shot.height);
            float dy = ty - b->y;
            float t_up = sqrtf(2.0f * h / G);
            float t_down = sqrtf(2.0f * (h + dy) / G);
            float T = t_up + t_down;
            if (T < 0.05f) T = 0.05f;
            b->lob = 1;
            b->vx = (tx - b->x) / T;
            b->vy = -sqrtf(2.0f * G * h);
            b->target_y = ty;
        } else if (shot.track) {
            /* 追踪弹：全屏搜索目标（跨行！）
             * 原作 FireComponent.cs:1901 -> CheckTrackTarget -> HasTrackTarget，
             * 初始锁定走 TargetSystem.GetProjectileInitialTrackTarget：
             *   - 遍历全场景，取「距离最近」（TARGET_NEAR_METHOD.POSITION，
             *     欧氏距离，不分前后）；
             *   - 过滤 X > edgeZ（edgeZ = mapFeature.confictx->world->edge.Z，即 groundRight
             *     = 草坪右缘 + 1 列），僵尸一出生（第 10 列）即可被锁定。
             * 旧实现只按 |dx| 取「前方最近」+ 手动本行偏好 + 排除身后，
             * 既少了 groundRight 边界，又偏离了原作的欧氏最近语义。 */
            float best = 1e9f;
            int   best_row = r;
            for (int k = 0; k < ZOMBIE_COUNT; k++) {
                Zombie *z = &ctx->world->zombies[k];
                if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
                if (z->x > GROUND_RIGHT_S) continue;   /* 对齐 groundRight 边界 */
                /* 欧氏距离（含 Y），取最近 —— 与 POSITION 方法一致 */
                float dx = z->x - b->x;
                float dy = cell_shot_y(z->row) - b->y;
                float score = dx * dx + dy * dy;
                if (score < best) {
                    best = score;
                    best_row = z->row;
                    b->target_x = z->x;
                    b->target_id = battle_zombie_handle(ctx->world->zombies, k);
                }
            }
            if (best < 1e8f) {
                b->has_target = 1;
                b->target_row = best_row;
                b->target_y = cell_shot_y(best_row);
                /* 朝目标方向发射（不是水平向右） */
                float dx = b->target_x - b->x;
                float dy = b->target_y - b->y;
                float len = sqrtf(dx * dx + dy * dy);
                if (len > 0.001f) {
                    b->vx = dx / len * shot.speed;
                    b->vy = dy / len * shot.speed;
                } else {
                    b->vx = shot.speed;
                }
            } else {
                b->vx = shot.speed;
            }
        } else {
            /* 直线：匀速朝发射方向（dir） */
            b->vx = shot.speed * (float)b->dir;
        }
        return;
    }
}

/* Visual effects and scene adapters; numeric rules live in battle_damage.c. */

static int clip_axis(BattlePlantsContext *ctx, float o, float d, float lo, float hi, float *t0, float *t1) {
    (void)ctx;
    /* 线段：o + d*t，t∈[0,1]；区间 [lo,hi]。
     * 返回 0 = 无交；返回 1 = 交到，t 区间收窄进 t0 与 t1。 */
    if (fabsf(d) < 1e-6f) {
        return (o >= lo && o <= hi);
    }
    float ta = (lo - o) / d;
    float tb = (hi - o) / d;
    if (ta > tb) { float t = ta; ta = tb; tb = t; }
    if (ta > *t0) *t0 = ta;
    if (tb < *t1) *t1 = tb;
    return *t0 <= *t1;
}

/* 单只僵尸的碰撞矩形（AABB），返回 1 = 有效。 */
static int zombie_ray_rect(BattlePlantsContext *ctx, const Zombie *z, float *x0, float *x1, float *y0, float *y1) {
    (void)ctx;
    if (!z->used) return 0;
    /* 撑杆跳中：原作 JumpEntered 把 collisionFlags / maskFlags 全清零，
     * 整段跳跃对植物和子弹都「不存在」，落地 JumpExited 才恢复 1。
     * 本作所有命中判定（子弹、射线、点选）都走这个函数，在这里失效即可
     * —— 否则撑杆跳到半空还能被打掉，是行为和原作最明显的差异之一。 */
    if ((z->zbh & TD_ZBF_POLE) && z->pole_state == 2 && !z->pole_done) return 0;
    const TowerDefenseZombieDef *zd = zdef(z);
    /* 命中盒高度优先取烘焙出来的真实站立高 —— 与 draw_zombie 同一来源，
     * 否则点选/射线判定框和屏幕上的贴图对不上（巨人贴图 258 而判定框
     * 只有 172，打头会打空）。没有独立贴图的才退回体型档位值。 */
    float bh = zombie_sprite_world_h(z->type);
    if (bh <= 0.0f) {
        bh = 166.0f;
        if (zd->physique >= TD_ZP_HUGE)        bh = 258.0f;
        else if (zd->physique == TD_ZP_VEHICLE) bh = 140.0f;
        else if (zd->physique == TD_ZP_SMALL)   bh = 100.0f;
    }
    float lift = z->air ? S(54.0f) : 0.0f;
    float foot = cell_bottom(z->row) - lift;
    float h = S(bh);
    float hw = S(CELL_W) * 0.5f;
    *x0 = z->x - hw;  *x1 = z->x + hw;
    *y0 = foot - h;   *y1 = foot;
    return 1;
}

/* checkRay 射线索敌：从 (ox,oy) 向 (tx,ty) 打射线，返回最近命中的僵尸下标，
 * 没命中返回 -1。
 *   air_ok  = 0 时跳过空中单位（打不到气球的植物不该锁气球）
 *   all_line = 1 时全屏搜索（checkAllLine），否则只搜 row 这一行
 *   row      = 发射者所在行（all_line=0 时限制搜索范围）
 * 命中判据与 RayAttackGridSelector.CanConsider 对齐：
 *   非魅惑、非空中(若 air_ok=0)、行匹配、碰撞矩形与射线相交。
 */
static int check_ray_hit(BattlePlantsContext *ctx, float ox, float oy, float tx, float ty,
        int air_ok, int all_line, int row) {
    (void)ctx;
    int best = -1;
    float best_t = 1e9f;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        if (z->dying) continue;             /* v49：正在死亡的僵尸不再被索敌 */
        if (z->air && !air_ok) continue;
        if (!all_line && z->row != row) continue;
        float x0, x1, y0, y1;
        if (!zombie_ray_rect(ctx, z, &x0, &x1, &y0, &y1)) continue;
        float dx = tx - ox, dy = ty - oy;
        float t0 = 0.0f, t1 = 1.0f;
        if (!clip_axis(ctx, ox, dx, x0, x1, &t0, &t1)) continue;
        if (!clip_axis(ctx, oy, dy, y0, y1, &t0, &t1)) continue;
        /* enterT = t0（线段刚进入矩形处的参数） */
        if (t0 < best_t) { best_t = t0; best = i; }
    }
    return best;
}

/* 全屏有无可用僵尸（追踪弹索敌用）：air_ok=0 时跳过空中单位。
 * 与 check_ray_hit 的 all_line 语义一致，但不局限于某条水平射线——
 * 屏幕上存在任意行的僵尸即可开火，追踪弹随后自行全屏锁定
 * （见 bullet update 的 track 分支）。旧实现对追踪类也用「本行水平射线」，
 * 只有本行有僵尸才开火，等同于没放开行限制。
 * v63：加 groundRight 边界 —— 原作 HasTrackTarget 过滤 X <= groundRight，
 * 僵尸在草坪右缘 + 1 列（spawnColStart=10）以内才算「有追踪目标」。 */
static int zombie_anywhere(BattlePlantsContext *ctx, int air_ok) {
    (void)ctx;
    for (int k = 0; k < ZOMBIE_COUNT; k++) {
        Zombie *z = &ctx->world->zombies[k];
        if (!z->used || z->hypno) continue;
        if (z->air && !air_ok) continue;
        if (z->x > GROUND_RIGHT_S) continue;   /* 对齐 groundRight 边界 */
        return 1;
    }
    return 0;
}

/* 普通发射：弹种/伤害取植物行 */
static void fire_bullet_dir_dmg(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d,
                                int ptype, int dir, float dmg_ov) {
    (void)ctx;
    float dmg = dmg_ov > 0.0f ? dmg_ov : d->projectileDamage;
    fire_bullet_proj(ctx, r, c, d, ptype, dir, d->projectile, dmg, 0);
}

static void fire_bullet_dir(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d, int ptype, int dir) {
    fire_bullet_dir_dmg(ctx, r, c, d, ptype, dir, 0.0f);
}

/* 成长后的飞弹伤害：ScaredySunShroom 的 GowUp 把 projectileData.baseDamage
 * 从 20 改成 40（TowerDefensePlantScaredySunShroom.cs GowUp）。0 = 不覆盖。 */
static float plant_grown_damage(Plant *p) {
    if (!p->grown) return 0.0f;
    PbGrow gw;
    if (!pb_grow(p->type, &gw)) return 0.0f;
    return gw.dmg_after;
}

/* ---- 刺雨（v35，仙人三叶草 BloverComponent.SpawnProjectileWaves）----
 *
 * 原作每一发：
 *   pos = (projectileLeftSpawnX=-50, GetMapCellPlantPos((0,line)).Y)，
 *   即从**草坪左缘外**发出（flip 时换成 GetMapGroundRight()）；
 *   vel = (RandomRange(projectileSpeedRange) * 方向, 0) —— 纯水平直线；
 *   高度 = baseHeight + RandomRange(projectileHeightOffsetRange)，
 *   即地面之上 10~60 世界单位的随机高度（雨滴般的错落感）。
 * 弹种来自 projectileDataList（CactusBlover 只有一个）：
 *   Spike: fmf=5 直线 / damageFlags=2 穿盾直伤 / collisionFlags=11
 *   （1|2|8，含 OFF_GROUND，打得到气球）/ penetrateNum=-1 无限穿透 /
 *   baseDamage 未覆盖 = C# 默认 10。
 * 与常规弹的关键差异：命中**不消失**，一路戳穿整行——
 * 由 Bullet.pierce 驱动，hitmask 防止同一只被反复结算。 */

static unsigned s_spike_rng = 0x1B7F3D2Eu;

static float spike_randf(BattlePlantsContext *ctx, float lo, float hi) {
    (void)ctx;
    s_spike_rng = s_spike_rng * 1664525u + 1013904223u;
    float t = (float)(s_spike_rng >> 8) / (float)0x00FFFFFFu;
    return lo + (hi - lo) * t;
}

static int spike_proj_index(BattlePlantsContext *ctx) {
    (void)ctx;
    for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
        if (strcmp(TD_PROJECTILES[i].name, "Spike") == 0) return i;
    return 0;
}

static void fire_spike(BattlePlantsContext *ctx, int row) {
    (void)ctx;
    static int cached_pj = -1;
    if (cached_pj < 0) cached_pj = spike_proj_index(ctx);
    if (cached_pj == 0) return;
    for (int i = 0; i < BULLET_COUNT; i++) {
        if (ctx->world->bullets[i].used) continue;
        Bullet *b = &ctx->world->bullets[i];
        memset(b, 0, sizeof(*b));
        b->used = 1;
        b->row = row;
        b->ptype = cached_pj;
        b->dmg = 10.0f;
        b->dir = 1;
        b->air_hit = 1;        /* collisionFlags=11 含 OFF_GROUND */
        b->pierce = 1;
        b->x = GRID_X - S(50.0f);                     /* 左缘外 -50 */
        b->y = cell_bottom(row) - S(spike_randf(ctx, 10.0f, 60.0f));
        b->speed = S(spike_randf(ctx, 400.0f, 800.0f));    /* 世界 400~800/s */
        b->hit_radius = 20.0f;
        return;
    }
}

/* 默认向右发射的便捷包装 */
static void fire_bullet(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d, int ptype) {
    (void)ctx;
    fire_bullet_dir(ctx, r, c, d, ptype, 1);
}

/* ---------------- 加农炮弹（CannonComponent）----------------
 *
 * 原作 CannonComponent（CannonComponent.cs:40）
 *   mode = "Marker"        点地选点后朝该点抛射
 *   restTime = 35.0        装填时间（TowerDefensePlantCobCannon.cs:34）
 *   markerProjectileHeight = 600   抛射最高点
 *   markerProjectileFallSpeed = 800
 *   markerProjectileHitBoxScale = (2,1)  命中框 2 格 x 1 格
 *
 * 移植版没有鼠标选点（PSV 是纯按键盘操作），
 * 改成「自动瞄准僵尸最密集的格子」，落点仍然是范围爆炸，
 * 其余参数（装填 35s、1800 伤害、3x3 爆炸）照抄。
 *
 * aoe = 1 表示落点周围 ±1 格（3x3），与忧郁菇同口径。
 */
static void fire_cannon_shell(BattlePlantsContext *ctx, int r, int c, float tx, float ty, int trow, float dmg, int aoe,
                              int air_hit) {
    (void)ctx;
    for (int i = 0; i < BULLET_COUNT; i++) {
        if (ctx->world->bullets[i].used) continue;
        Bullet *b = &ctx->world->bullets[i];
        memset(b, 0, sizeof(*b));
        b->used = 1;
        b->row = r;
        b->ptype = 8;            /* TD_PROJECTILES[8] = "CabbageCob"（玉米炮弹） */
        b->dmg = dmg;
        b->frozen = 0;
        b->dir = 1;
        b->x = cell_cx(c);
        b->y = cell_shot_y(r) - S(30.0f);   /* 炮口：植物躯干再往上一点（炮管） */
        b->lob = 1;
        b->air_hit = air_hit;
        b->aoe = aoe;            /* 落点范围伤害半径（格）；0 = 单体命中 */
        b->hit_radius = S(CELL_W);

        /* 抛射：markerProjectileHeight 原作 600（世界单位），
         * 与投手弹丸一样按 1/3 缩放（见 fire_bullet_proj 的说明），
         * 否则整条弹道会飞出屏幕只看到落点。 */
        const float G = 2000.0f;
        float h = S(200.0f);
        float dy = ty - b->y;
        float t_up = sqrtf(2.0f * h / G);
        float t_down = sqrtf(2.0f * (h + dy) / G);
        float T = t_up + t_down;
        if (T < 0.1f) T = 0.1f;
        b->vx = (tx - b->x) / T;
        b->vy = -sqrtf(2.0f * G * h);
        b->target_y = ty;
        b->target_x = tx;
        b->target_row = trow;
        return;
    }
}

/* 找「僵尸最密集」的格子：以每只僵尸为中心统计 ±1 格内的僵尸数。
 * 原作是玩家手动选点，这里用密度代替，选点效果最接近。 */
static Zombie *densest_zombie(BattlePlantsContext *ctx) {
    (void)ctx;
    Zombie *best = NULL;
    int best_score = 0;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        int zc = zombie_col(z->x);
        int score = 0;
        for (int k = 0; k < ZOMBIE_COUNT; k++) {
            Zombie *o = &ctx->world->zombies[k];
            if (!o->used) continue;
            if (abs(zombie_col(o->x) - zc) <= 1 && abs(o->row - z->row) <= 1) score++;
        }
        if (score > best_score) {
            best_score = score;
            best = z;
        }
    }
    return best;
}

/* ---------------- 初始化 ---------------- */

static void apply_explode(BattlePlantsContext *ctx, const PbExplode *ex, int r, int c, int air_ok) {
    (void)ctx;
    float bx = cell_cx(c);
    float by = cell_cy(r);

    if (ex->method == PB_EXP_LINE) {
        /* 烧整行：该行**所有**僵尸
         * （原作 CreateJalapenoFire 是沿整行的火焰，不是某个矩形） */
        for (unsigned m = ex->jalaMask; m; m &= m - 1) {
            int bit = __builtin_ctz(m);
            int rr = r + bit - PB_JALA_BIAS;
            if (rr < 0 || rr >= ROWS) continue;
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used || z->row != rr) continue;
                if (z->air && !air_ok) continue;   /* 火再高也烧不到飞过去的气球 */
                ctx->effects->damage_zombie(z, ex->hurt);
            }
        }
        return;
    }

    if (ex->method == PB_EXP_ROW || ex->method == PB_EXP_CROSS) {
        /* 烧整列（Cross 额外再烧整行） */
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            if (zombie_col(z->x) == c) ctx->effects->damage_zombie(z, ex->hurt);
        }
        if (ex->method == PB_EXP_CROSS) {
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used || z->row != r) continue;
                if (z->air && !air_ok) continue;
                ctx->effects->damage_zombie(z, ex->hurt);
            }
        }
        return;
    }

    if (ex->method == PB_EXP_SLASH) {
        /* 斜线：两条对角线上的格子 */
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            int dr = z->row - r;
            int dc = zombie_col(z->x) - c;
            if (dr - dc == 0 || dr + dc == 0) ctx->effects->damage_zombie(z, ex->hurt);
        }
        return;
    }

    /* Range：以 (r,c) 为中心的矩形，rangeX/rangeY 单位是「格」 */
    {
        float rx = ex->rangeX * CELL_W;
        float ry = ex->rangeY * CELL_H;
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            if (fabsf(z->x - bx) <= rx && fabsf(cell_cy(z->row) - by) <= ry)
                ctx->effects->damage_zombie(z, ex->hurt);
        }
    }
}

/* 阳光炸弹版爆炸（v32，PBOV_EXPLODE_SUN）：
 * 原作 SunBombExplodeDefinition 的 explodeEvent =
 *   [ExplodeHurt 1800（默认）, SunCreate num=25 dieCreate=True]
 * SunCreate.Run 里 dieCreate 的语义是「目标已死才掉阳光」：
 *   if ((_dieCreate && !flag) ...) return;   // flag = target.IsDie()
 *   target.ReplicatedEventSunCreate(pos, 25, ...)
 * 即**每炸死一只僵尸**在尸体位置掉 25 阳光，没炸死的一只不掉。
 * 这里逐只结算：先记它是否存活，炸完再查 used，死了就 spawn_sun。 */
static void apply_explode_sun(BattlePlantsContext *ctx, const PbExplode *ex, int r, int c, int air_ok) {
    (void)ctx;
    if (ex->method != PB_EXP_RANGE) {
        apply_explode(ctx, ex, r, c, air_ok);
        return;
    }
    float bx = cell_cx(c);
    float by = cell_cy(r);
    float rx = ex->rangeX * CELL_W;
    float ry = ex->rangeY * CELL_H;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used) continue;
        if (z->air && !air_ok) continue;
        if (fabsf(z->x - bx) > rx || fabsf(cell_cy(z->row) - by) > ry) continue;
        int was_alive = z->used;
        ctx->effects->damage_zombie(z, ex->hurt);
        if (was_alive && !z->used)
            battle_world_spawn_sun(ctx->world, z->x, cell_cy(z->row) - 10.0f, 25);
    }
}

/* ================= v38 组件型植物辅助 ================= */

/* 生成一只友方（被魅惑）僵尸。
 * 原作 TowerDefensePlantWallnutZ.SpawnZombie：
 *   CreateCharacter("ZombieNormalWallnut") + Hypnoses() + Rise(2.5 登场)
 * 移植版沿用「魅惑 = 掉头往右走离场」的既有简化（红眼菇同款），
 * Rise 登场动画暂略。 */
static void spawn_ally_zombie(BattlePlantsContext *ctx, const char *name, int r, int c) {
    (void)ctx;
    int t = ztype_by_name(name);
    if (t <= 0) return;
    int idx = ctx->effects->spawn_zombie(t, r, cell_cx(c));
    if (idx >= 0) ctx->world->zombies[idx].hypno = 1;
}

/* 舞王召唤伴舞（v50）：在舞王身边 4 个槽位各生成一只伴舞。
 * 原作 DancingComponent.SpawnDancer 槽位（相对舞王 grid 位置）：
 *   槽 0 = 上一行同 x        槽 1 = 下一行同 x
 *   槽 2 = 同行 x - 1.25 格  槽 3 = 同行 x + 1.25 格
 * （1.25 格 = gridSizeX * 1.25，原作用「舞王脚底往前/往后 1.25 格」放伴舞，
 *   让 4 只伴舞把舞王围成一个菱形，而不是四只叠在同一格。）
 * 行越界（第 0 行往上 / 第 4 行往下）的槽位不生成；x 偏移不越草坪边。
 * 伴舞生成为独立的 backup 类型僵尸，带 rise_t（出土动画），
 * 出土期间不啃食、原地不动（对应 RiseComponent.Rise 1.5s）。 */

static int s_drop_catalog[TD_PLANT_COUNT + 1];
static int s_drop_catalog_n = -1;
static void ensure_drop_catalog(BattlePlantsContext *ctx) {
    (void)ctx;
    if (s_drop_catalog_n >= 0) return;
    s_drop_catalog_n = 0;
    for (int i = 0; i < TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *d = &TD_PLANTS[i];
        if (d->cost <= 0 || d->cost > 100) continue;          /* 只取便宜植物 */
        if (strcmp(d->saveName, "PlantBYWZ") == 0) continue; /* 不打自己，避免连锁 */
        if (s_drop_catalog_n <= TD_PLANT_COUNT)
            s_drop_catalog[s_drop_catalog_n++] = i + 1;       /* 1-based 植物类型 */
    }
}

static void drop_packet_pickup(BattlePlantsContext *ctx, int r, int c) {
    (void)ctx;
    for (int i = 0; i < 8; i++) {
        Packet *pk = &ctx->world->packets[i];
        if (pk->used) continue;
        memset(pk, 0, sizeof(*pk));
        ensure_drop_catalog(ctx);
        int pool[TD_PLANT_COUNT + 1], n = 0;
        if (s_drop_catalog_n > 0) {
            for (int k = 0; k < s_drop_catalog_n && n <= TD_PLANT_COUNT; k++)
                pool[n++] = s_drop_catalog[k];
        } else {   /* 目录池为空（理论上不会）兜底到本局卡组 */
            for (int k = 1; k <= ctx->world->seed_count && n <= TD_PLANT_COUNT; k++)
                pool[n++] = ctx->world->seeds[k].plant_type;
        }
        if (n == 0) return;   /* 无任何可掉植物 */
        pk->plant_type = pool[(int)ctx->effects->rndf(0.0f, (float)n)];
        pk->used = 1;
        pk->x = cell_cx(c) + ctx->effects->rndf(-20.0f, 20.0f);
        pk->y = cell_cy(r);
        pk->life = 15.0f;
        return;
    }
}

/* 植物死亡时的生成钩子（原作 DestroySet / death_explode 一族）。
 * 目前：备用物资掉卡、僵尸坚果出友方巨人。
 * ⚠ 只挂在「被啃死」路径；被铲掉（玩家主动）不触发——原作铲子走
 * dig 路径，语义上玩家不该为铲掉奖励物白拿一只巨人。 */
static void plant_death_spawn(BattlePlantsContext *ctx, Plant *p, int r, int c) {
    (void)ctx;
    if (pb_is_packet_drop(p->type)) drop_packet_pickup(ctx, r, c);
    if (pb_is_ally_spawn(p->type)) spawn_ally_zombie(ctx, "ZombieGargantuar", r, c);
}

/* 并列弹幕的独立随机源（原作 RandfRange(200,800) 每颗独立随机）。
 * 单独用一个 LCG，不污染主 ctx->effects->rnd() 的确定性序列。 */
static unsigned s_burst_rng = 0x5EED1234u;
static float burst_randf(BattlePlantsContext *ctx, float lo, float hi) {
    (void)ctx;
    s_burst_rng = s_burst_rng * 1664525u + 1013904223u;
    float t = (float)(s_burst_rng >> 8) / (float)0x00FFFFFFu;
    return lo + (hi - lo) * t;
}

/* ---- 并列弹幕通用发射器（v41，projectileDataList 多弹并列统一抽象）----
 * 一次生成多颗任意角弹丸。方向由 PbVolley.dirs 描述（NULL=全圆 36 向），
 * 速度 speed<0 时每颗 200~800 随机（原作 RandfRange）。弹种/dmg/air_hit
 * 由调用侧按植物行补全（proj/dmg/air_hit 字段在本函数内覆盖为最终值）。
 * v37 豌豆炸弹爆发 / v38 狂野机枪扇形 / v38 豌豆许愿池径向都收敛到这里。 */
static void fire_volley(BattlePlantsContext *ctx, int r, int c, const PbVolley *v,
                        int proj, float dmg, int air_ok) {
    (void)ctx;
    if (!v || proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    float bx = cell_cx(c);
    float by = cell_shot_y(r) - v->spawn_dy;   /* 出膛 y（正=向上） */
    int cnt = (v->dirs == NULL) ? 36 : v->count;
    for (int i = 0; i < cnt; i++) {
        float deg = (v->dirs == NULL) ? (float)i * 10.0f : v->dirs[i];
        float ang = deg * 3.14159265f / 180.0f;
        float sp = (v->speed < 0.0f)
            ? S(burst_randf(ctx, 200.0f, 800.0f)) : v->speed;
        for (int j = 0; j < BULLET_COUNT; j++) {
            if (ctx->world->bullets[j].used) continue;
            Bullet *b = &ctx->world->bullets[j];
            memset(b, 0, sizeof(*b));
            b->used = 1;
            b->row = r;
            b->ptype = proj;
            b->dmg = dmg;
            b->dir = 1;
            b->air_hit = air_ok;
            b->pierce = v->pierce;
            b->angle = 1;
            b->x = bx;
            b->y = by;
            b->vx = cosf(ang) * sp;
            b->vy = sinf(ang) * sp;
            b->hit_radius = v->hit_radius;
            b->life = v->life;
            b->lifetime_limited = 1; /* explicit legacy volley timer; source parity pending */
            break;
        }
    }
}

/* 豌豆许愿池：每 fireInterval=3s **无条件** 36 向全圆弹幕。
 * 原作 PeaWell.Timeout("Fire")：CreateProjectileData()（Pea 模板）
 * 后 for i in 0..35：FromAngle(i*10 度) x 速度 200，出膛高度 = 地面+10，
 * checkAllOverride=true（碰撞全屏物理判定，不分行）。
 * Pea collisionFlags=1：地面弹，打不到气球。 */
static void fire_radial_ring(BattlePlantsContext *ctx, int r, int c, int ptype, const TowerDefensePlantRow *d) {
    (void)ctx;
    int proj = d->projectile;
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    int air_ok = pb_can_hit_air(ptype);
    float dmg = d->projectileDamage > 0.0f ? d->projectileDamage : 20.0f;
    /* v41：走通用并列弹幕发射器（全圆 36 向，速度 200） */
    PbVolley v;
    if (!pb_volley(ptype, &v)) return;
    fire_volley(ctx, r, c, &v, proj, dmg, air_ok);
}

/* 狂野机枪射手：5 连发扇形。
 * 原作 WildPeaFireComponentDefinition.res：
 *   checkRayResources 5 条（0 / ±7.5 / ±15 度），fireProjectileList 5 条
 *   dir 覆写（-15/-7.5/0/7.5/15），弹丸 catapultHeight=400（抛射），
 *   弹种 Pea 20 伤、fireInterval=2.0。
 * 移植版用 v37 任意角弹道直接喷扇形（直弹近似抛射弧，
 * ±15 度的弹自然飞进相邻行，跨行命中由 angle 分支结算）。 */
static void fire_fan(BattlePlantsContext *ctx, int r, int c, int ptype, const TowerDefensePlantRow *d) {
    (void)ctx;
    PbShot shot;
    if (!pb_shot(ptype, &shot)) return;
    int proj = d->projectile;
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    int air_ok = pb_can_hit_air(ptype);
    float dmg = d->projectileDamage > 0.0f ? d->projectileDamage : 20.0f;
    /* v41：走通用并列弹幕发射器（5 向扇形，速度取 pb_shot） */
    PbVolley v;
    if (!pb_volley(ptype, &v)) return;
    v.speed = shot.speed;
    if (shot.hitRadius > 0.0f) v.hit_radius = shot.hitRadius;
    fire_volley(ctx, r, c, &v, proj, dmg, air_ok);
}

/* 魔法石坚果 CastHaste()：给全场植物上 5 秒「攻速 x3」的 coffee buff。
 * 原作 TowerDefensePlantMagicStoneNut.cs:113
 *   timeScaleValue = 3.0, time = 5.0
 * 只对 IsMagicPhysique 生效；本引擎没有 physique 分类，暂对全场生效。 */
static void cast_haste(BattlePlantsContext *ctx) {
    (void)ctx;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *q = &ctx->world->plants[r][c][sl];
                if (q->used) q->haste = 5.0f;
            }
}

/* ---- 豌豆炸弹爆发弹幕（v37，PB_EXP_BURST）----
 * 原作 TowerDefenseProjectileEffectCherryPea.AttackCreateAsync：
 *   for wave in 0..num(10):
 *     TryPrepareProjectileBurstPositionByConfig(..., 10.0, 爆心, ...)
 *     for i in 0..35:
 *       dir = Vector2.FromAngle(i * 10 度)      全向 36 向
 *       spd = random.RandfRange(200, 800)       每颗独立随机
 *       SpawnPreparedProjectileBurstItem(dir * spd, ...)
 *     await PhysicsFrame                        波间仅 1 物理帧（~16ms）
 *   弹种 = BuildTemplateConfig("Pea", "Default") 普通豌豆
 *   （PeaDefault: collisionFlags=1 打不到空中，20 伤，命中消失）。
 *
 * 移植差异：原作 10 波在 10 个物理帧内发完（0.16s），弹幕形态上
 * 近似于同时喷出，这里一次性生成全部 360 颗，不再建波次状态机。
 * 每发伤害取覆写表的 hurt 字段（默认 20）——想调强弱改那一个数。 */

static int pea_proj_index(BattlePlantsContext *ctx) {
    (void)ctx;
    for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
        if (strcmp(TD_PROJECTILES[i].name, "Pea") == 0) return i;
    return 0;
}

static void apply_explode_burst(BattlePlantsContext *ctx, const PbExplode *ex, int r, int c, int air_ok, int ptype) {
    (void)ctx;
    static int cached_pea = -1;
    if (cached_pea < 0) cached_pea = pea_proj_index(ctx);
    if (cached_pea == 0) return;
    /* v41：走通用并列弹幕发射器（36 向 x 10 波，速度 200~800 随机）。
     * 豌豆炸弹的 volley 参数在 pb_volley 表里（speed=-1 表示随机）。 */
    PbVolley v;
    if (pb_volley(ptype, &v)) {
        v.dmg = ex->hurt > 0.0f ? ex->hurt : 20.0f;
        /* 豌豆炸弹 PeaDefault collisionFlags=1：地面豌豆打不到气球 */
        for (int wave = 0; wave < 10; wave++)
            fire_volley(ctx, r, c, &v, cached_pea, v.dmg, air_ok);
        return;
    }
    /* 兜底（不应走到）：保留原硬编码语义 */
    float bx = cell_cx(c);
    float by = cell_cy(r) - S(10.0f);   /* 出膛抬升（原作参数 10.0） */
    for (int wave = 0; wave < 10; wave++) {
        for (int i = 0; i < 36; i++) {
            float ang = (float)i * 10.0f * 3.14159265f / 180.0f;
            float sp = S(burst_randf(ctx, 200.0f, 800.0f));
            for (int j = 0; j < BULLET_COUNT; j++) {
                if (ctx->world->bullets[j].used) continue;
                Bullet *b = &ctx->world->bullets[j];
                memset(b, 0, sizeof(*b));
                b->used = 1;
                b->row = r;
                b->ptype = cached_pea;
                b->dmg = ex->hurt > 0.0f ? ex->hurt : 20.0f;
                b->dir = 1;
                b->air_hit = air_ok;
                b->angle = 1;
                b->x = bx;
                b->y = by;
                b->vx = cosf(ang) * sp;
                b->vy = sinf(ang) * sp;
                b->hit_radius = 20.0f;
                b->life = 4.0f;
                b->lifetime_limited = 1; /* preserve the existing temporary burst policy */
                break;
            }
        }
    }
}

/* ---------------- 近战 / 范围攻击的公共判定 ----------------
 *
 * AttackComponent 的两种检测口径（AttackComponent.cs:1102）：
 *   UsesGridArea = false -> checkShapeResources（矩形/胶囊像素框）
 *   UsesGridArea = true  -> SetCheckAreaGridRadius(radius)，
 *                           以自身格为中心 ±radius 格
 * 忧郁菇家族走后者（Vector2I.One -> 3x3）。
 *
 * checkLine（原作 TargetingChecksLine）：
 *   0 -> 跨行搜索（AOE，忧郁菇就属于这种）
 *   1 -> 只打本行（土豆雷这类接触触发型）
 */
static int melee_in_range(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, const Zombie *z) {
    (void)ctx;
    if (ml->checkLine && z->row != r) return 0;
    if (ml->gridCols > 0 || ml->gridRows > 0) {
        int zc = zombie_col(z->x);
        return (abs(zc - c) <= ml->gridCols) &&
               (abs(z->row - r) <= ml->gridRows);
    }
    {
        float px = cell_cx(c);
        float py = cell_cy(r);
        /* v32 大喷菇雾气：checkShape 是 SegmentShape2D a=(0,0) b=(100,0)，
         * 只覆盖身前 0..100px。左端放宽 30px 容差——正在啃它的僵尸
         * 中心在植物左侧，原作命中框互叠时也能吃到雾。 */
        if (ml->forward) {
            float dx = z->x - px;
            return dx >= -S(30.0f) && dx <= S(100.0f);
        }
        float half_w = ml->width * 0.5f;
        float half_h = ml->height * 0.5f;
        /* 纵向按整格放宽半格：形状高 33，小于格高 98 */
        return (fabsf(z->x - px) <= half_w) &&
               (fabsf(cell_cy(z->row) - py) <= half_h + CELL_H * 0.5f);
    }
}

/* 结算一次范围伤害（范围里**每一只**僵尸都吃一遍，原作 foreach Hurt）。
 * 跳砸型（窝瓜）按原作「压死」= 1800 灰烬伤害。
 * 返回命中的僵尸数。 */
static int melee_apply(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, int air_ok) {
    (void)ctx;
    int n = 0;
    int dmg = ml->smash ? 1800 : ml->damage;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        /* 空中单位：只有 collisionFlags 带 OFF_GROUND 位的植物（仙人掌/
         * 投手/香蒲/忧郁菇…）的攻击才够得着，其余从它底下穿过去。 */
        if (z->air && !air_ok) continue;
        if (!melee_in_range(ctx, ml, r, c, z)) continue;
        /* v32 雾气（damageFlags=2）：手持盾（铁门/梯子/报纸）不吸收，
         * 伤害绕过盾直接进本体；头戴盔（路障/铁桶）走常规先扣护甲。 */
        if (ml->fume && td_zombie_armor_is_shield(zdef(z)))
            ctx->effects->damage_zombie_body(z, (float)dmg);
        else
            ctx->effects->damage_zombie(z, (float)dmg);
        /* 樱桃大喷菇（BuffCherry time=3.0）：命中挂上 3 秒自爆倒计时，
         * 重复命中 time=max(3.0, 现值)，这里等价于「不满 3 秒就补满」。 */
        if (ml->cherry && z->used && !z->air && z->cherry < 3.0f)
            z->cherry = 3.0f;
        n++;
    }
    return n;
}

/* 黄油忧郁菇的版本：爆炸附带黄油定身。
 * 原作 TowerDefensePlantButterGloomShroom 的 Attack() 实例化的是
 * TowerDefenseProjectileEffectGroomButter（不是普通 Groom），
 * 每一爆都会给命中目标挂 BuffButter，所以 4 连爆里每一下都刷新定身。 */
static int melee_apply_butter(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, int air_ok) {
    (void)ctx;
    int n = 0;
    int dmg = ml->smash ? 1800 : ml->damage;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        if (z->air && !air_ok) continue;
        if (!melee_in_range(ctx, ml, r, c, z)) continue;
        ctx->effects->damage_zombie(z, (float)dmg);
        if (!z->air) {
            z->butter = 1;
            z->butter_time = 8.0f;
        }
        n++;
    }
    return n;
}

/* 范围内有没有可打的僵尸（AttackComponent 只在检测框里有目标时才 OnAttack） */
static int melee_has_target(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, int air_ok) {
    (void)ctx;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        if (z->air && !air_ok) continue;
        if (melee_in_range(ctx, ml, r, c, z)) return 1;
    }
    return 0;
}


static int comp_blower_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- A. 三叶草（BloverComponent）----
 * 原作 TowerDefensePlantCactusBlover.cs:186
 *   IdleEntered -> Run()：播 Blow 动画，期间 invincible
 *   BloverComponent.Execute()：遍历全屏角色
 *       空中单位(maskFlags&2) 且 blowAirCharacterOut -> Blow()  直接吹飞出屏
 *       其它单位 -> BlowBack(blowLength=0.5 格, blowTime=2.0s)  后退半格
 *   OnBlowOver -> Destroy()：吹完自身消失
 * 也就是说它是**消耗品**：种下去就吹一次，然后没了。 */
if (pb_is_blower(p->type)) {
    p->act_timer += dt;
    PbBlover bl;
    pb_blover(p->type, &bl);
    if (!p->act_done && p->act_timer >= 0.35f) {
        p->act_done = 1;
        /* 刺雨与吹风同时启动（原作 Execute 里
         * ExecuteCharacterEffects 和 SpawnProjectileWaves 并行）。
         * projectileRowNum=20 波 / 波间 0.1s / 每波每行 1 枚。 */
        if (bl.rain) {
            p->rain_left = 20;
            p->rain_timer = 0.0f;
        }
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            /* checkLine=true 的变体（三仙人掌）只吹本行 */
            if (bl.checkLine && z->row != r) continue;
            /* 体型判定：巨人(HUGE) / 车类(CAR) 都推不动 */
            int huge = td_zombie_is_crush(zdef(z));
            if (z->air) {
                /* 空中单位：blowAirCharacterOut=true 直接吹出画面
                 * （原作 Blow()），否则按 airLength 击退 */
                if (bl.airOut) {
                    z->hp = 0;
                    z->used = 0;
                    continue;
                }
            } else if (huge && !bl.hugeAllowed) {
                /* checkPhysiqueHuge=false：巨人/冰车推不动。
                 * 原作 CanProcessTarget 直接把它们从目标表剔除。 */
                continue;
            }
            float dist = z->air ? bl.airLength
                                : (huge ? bl.hugeLength : bl.length);
            if (dist <= 0.0f) continue;
            /* BlowBackComponent：num3 = 格宽 × 距离，
             * 速度 = num3 / time，持续 time 秒（叠加在移动上）。
             * 不是瞬移——SnowBlover 推 1 格只给 0.5 秒，
             * 观感是"被风猛地吹退一大步"。 */
            float px = S(CELL_W * dist);
            if (bl.time > 0.05f) {
                z->push_v = px / bl.time;
                z->push_t = bl.time;
            } else {
                z->x += px;
                if (z->x > LAWN_RIGHT_S) z->x = LAWN_RIGHT_S;
            }
        }
    }
    /* 吹完 Destroy：原作等 blowTime（FeverBlover 长达 15s），
     * 但至少留够一段动画时间，否则刚种下就消失。 */
    /* 刺雨波次推进：一帧内可能赶上多波（dt 抖动时用 while 补齐），
     * 每波对**每一行**各发一枚——原作 SpawnProjectileWaves 的
     * for i in 1..lineCount 不看种植行。20 波 x 0.1s = 2s = blowTime，
     * 正好在植物消失（2.5s）前发完。 */
    if (p->rain_left > 0) {
        p->rain_timer -= dt;
        while (p->rain_timer <= 0.0f && p->rain_left > 0) {
            for (int rr = 0; rr < ROWS; rr++)
                fire_spike(ctx, rr);
            p->rain_left--;
            p->rain_timer += 0.1f;
        }
    }
    float die_after = bl.time + 0.5f;
    if (die_after < 1.2f) die_after = 1.2f;
    if (p->act_timer >= die_after) p->used = 0;
    return 1;
}

    return 0;
}

/* ---- 组件：B. 清墓碑 GravebusterComponent：5s 生命周期 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static int comp_grave_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- B. 清墓碑（GravebusterComponent）----
 * 原作 GravebusterComponent.cs:22  consumeDuration = 5.0
 *      requireGravestoneTarget = true，找不到墓碑就不进入清理状态。
 * ⚠ 本引擎还没有 TowerDefenseGravestone（墓碑格），
 *   所以这里只保留「种下 -> 5 秒 -> 消失」的生命周期，
 *   等墓碑系统移植后再把清除逻辑接上。 */
if (pb_is_gravebuster(p->type)) {
    p->act_timer += dt;
    if (p->act_timer >= 5.0f) p->used = 0;
    return 1;
}

    return 0;
}

/* ---- 组件：C. 大嘴花 ChomperComponent：一口吞 + 30s 咀嚼 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static int comp_chomper_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- C. 吞食（ChomperComponent）----
 * 原作 ChomperComponent.cs:40-46
 *   chewTime = 30.0   咀嚼时长（期间不能再咬，也是它的空窗期）
 *   biteAttack = -1   一口即吞，不走伤害结算
 * 数据表里 PlantGarlicChomper 只有 meleeWidth=100 / meleeDamage=0，
 * 落到通用近战分支就是「每 1.5 秒造成 0 伤害」。 */
if (pb_is_chomper(p->type)) {
    if (p->chew_timer > 0) {
        p->chew_timer -= dt;
        return 1;
    }
    p->melee_timer += dt;
    if (p->melee_timer >= 1.5f) {
        p->melee_timer = 0;
        float px = cell_cx(c);
        Zombie *victim = NULL;
        /* 只吃身前：原作 ChomperComponent 的 suckShape 在正前方，
         * 且 BiteForwardSideTolerance=4 表明是严格的「朝前」判定 */
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used || z->hypno || z->row != r) continue;
            float dx = z->x - px;
            if (dx < -S(CELL_W * 0.35f) || dx > S(CELL_W * 1.4f)) continue;
            if (!victim || z->x < victim->x) victim = z;
        }
        if (victim) {
            victim->hp = 0;
            victim->used = 0;      /* biteAttack=-1：直接吞掉 */
            p->chew_timer = 30.0f; /* chewTime */
        }
    }
    return 1;   /* 不进入通用近战分支 */
}

    return 0;
}

/* ---- 组件：F. 一次性冰冻系：全场冰冻 + 消失 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static int comp_freezer_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- F. 一次性冰冻系（v19）----
 * 冰菇王 PlantIceKinctx->world->cs:118 / 寒光菇 PlantIceSunShroom.cs:117
 * 雪花寒冰菇 PlantSnowShroom.cs:150
 *
 * 三者收尾都调 TowerDefenseCharacter.CreateColdEffect(camp, gridPos)：
 *   CreateSnowEventList():6402
 *       EventForzen { time = 3.0 }   全场冰冻 3 秒
 *       EventHurt   { num  = 20.0 }  20 点伤害
 * 然后 Destroy() 消失，是**一次性消耗品**。
 *
 * 雪花寒冰菇多一段前戏：25 轮 × 0.3s，每轮给所有格子各撒一发雪弹
 * （baseDamage=50），撒完才冰冻。 */
if (pb_is_freezer(p->type)) {
    if (pb_is_snowrain(p->type)) {
        /* 雪弹：25 波，每波对场上每只僵尸 50 伤害 */
        p->fire_timer += dt;
        if (p->fire_timer >= 0.3f && p->burst_left < 25) {
            p->fire_timer = 0;
            p->burst_left++;
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used) continue;
                ctx->effects->damage_zombie(z, 50.0f);
            }
        }
        if (p->burst_left >= 25) {
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used) continue;
                if (!z->air) z->freeze = 3.0f;
                ctx->effects->damage_zombie(z, 20.0f);
            }
            p->used = 0;
        }
        return 1;
    }

    /* 冰菇王 / 寒光菇：播完出场动画直接全场冰冻 */
    p->act_timer += dt;
    if (p->act_timer >= 1.2f) {
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            /* 气球飞行时 unUseBuffFlags=6（FROZEN|BUTTER 免疫），
             * 所以冰冻不生效，但伤害照吃。 */
            if (!z->air) z->freeze = 3.0f;
            ctx->effects->damage_zombie(z, 20.0f);
        }
        /* 冰菇王额外：把其它卡片的冷却清零
         * （原作 seedBank.coldDownTimer = 0，
         *  而自己那张卡 +50 作为代价） */
        if (pb_is_card_reset(p->type)) {
            for (int i = 1; i < P_KIND_COUNT; i++) {
                if (ctx->world->seeds[i].plant_type == p->type) {
                    ctx->world->seeds[i].cd += 50.0f;
                } else {
                    ctx->world->seeds[i].cd = 0;
                }
            }
        }
        p->used = 0;
    }
    return 1;
}

    return 0;
}

/* ---- 组件：D. 加农炮 CannonComponent：装填后抛射 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static void comp_cannon_update(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- D. 加农炮（CannonComponent）----
 * 原作 TowerDefensePlantCobCannon.cs:34  restTime = 35.0
 *      CannonComponent 是「点地选点 -> 抛射 -> 落点爆炸」。
 * 移植版自动瞄准僵尸最密集处，装填时间与伤害照抄。
 *
 * 豌豆大炮（TowerDefensePlantPeaCannon.cs:43 / PeaCannonDefinition.res）：
 *   restTime = 30.0            比玉米炮快 5 秒
 *   projectileData.baseDamage = 1800，damageFlags = 2（直伤）
 *   即「落点单体 1800，不溅射」，所以 aoe 传 0。 */
if (pb_is_cannon(p->type)) {
    float rest = pb_is_pea_cannon(p->type) ? 30.0f : 35.0f;
    int   aoe  = pb_is_pea_cannon(p->type) ? 0 : 1;
    p->act_timer += dt;
    if (p->act_timer >= rest) {
        Zombie *t = densest_zombie(ctx);
        if (t) {
            p->act_timer = 0;
            fire_cannon_shell(ctx, r, c, t->x, cell_shot_y(t->row), t->row,
                              1800.0f, aoe, pb_can_hit_air(p->type));
        }
    }
}
}

/* ---- 组件：E. 磁力 MagnetComponent：扯掉护甲 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static void comp_magnet_update(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- E. 磁力（MagnetComponent）----
 * 原作 MagnetComponent.cs:22  checkRange = (2.5, 2.5) 格
 *   把僵尸身上的 Armor 扯下来（breakDownTime=15s 后铁器消失）。
 * 本引擎用「armor 标记 + 护甲血」表示：
 *   铁桶/铁门/梯子/头盔僵尸，被吸走 -> armor=0、护甲血清零、
 *   血量回落到本体（同时把这段护甲对应的最大血量也扣掉）。
 * 注意这是**附加能力**：磁力土豆雷 / 磁力坚果 仍然保留自己的爆炸/护盾行为，
 * 所以这里不加 continue。 */
if (pb_is_magnet(p->type)) {
    p->magnet_timer += dt;
    if (p->magnet_timer >= 1.5f) {
        p->magnet_timer = 0;
        Zombie *best = NULL;
        float bd = 1e9f;
        float px = cell_cx(c);
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used || z->hypno || !z->armor) continue;
            if (abs(zombie_col(z->x) - c) > 1) continue;
            if (abs(z->row - r) > 1) continue;
            float dd = fabsf(z->x - px);
            if (dd < bd) { bd = dd; best = z; }
        }
        if (best) {
            /* 把还没被打掉的护甲血从两条血里一起扣掉 */
            float left = best->armor_hp;
            if (left > 0.0f) {
                best->hp -= left;
                best->max_hp -= left;
                if (best->max_hp < 1.0f) best->max_hp = 1.0f;
                if (best->hp > best->max_hp) best->hp = best->max_hp;
            }
            best->armor_hp = 0.0f;
            best->armor = 0;
        }
    }
}
}

/* ---- 组件：G. 弹射 SpringComponent：把踩上来的僵尸弹回 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static int comp_spring_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- G. 弹射（QQ弹弹大喷菇，v20）----
 * 原作 TowerDefensePlantSpringFumeShroom.cs:133 Hit()
 *   _Ready: SetCheckRectangleSize(GetMapGridSize() * 0.5f)
 *           -> 判定框 40 x 49（半格）
 *   Hit(): Hurt(50.0)；physique >= HUGE 时 Hurt(100.0)
 *          ySpeed = -200（起跳）
 *          Tween 2.0 秒把 x 推到 x + 2 格
 *          （hypnoses 时是 -2 格，即我方植物被魅惑才往反方向弹）
 *          jumpOver = true -> 飞行途中越过其它植物，不啃食
 *   冷却：springList 里同一只僵尸 0.5 秒内只弹一次
 *
 * 语义要点：它是「把踩上来的僵尸弹回去 2 格」的控制型植物，
 * 不是杀伤植物（50 点伤害只是附赠）。所以这里处理完直接
 * continue，不让它再走射击/近战分支。 */
if (pb_is_spring(p->type)) {
    float px = cell_cx(c);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno || z->row != r) continue;
        if (z->air) continue;          /* 飞过去的踩不到弹床 */
        if (z->spring_cd > 0.0f) continue;
        if (fabsf(z->x - px) > S(CELL_W * 0.5f)) continue;
        /* physique >= HUGE（巨人/车类）伤害翻倍，判据改用
         * 配置里的 ZOMBIE_PHYSIQUE，不再拿血量当近似。 */
        float sdmg = (zdef(z)->physique >= TD_ZP_HUGE) ? 100.0f : 50.0f;
        ctx->effects->damage_zombie(z, sdmg);
        if (!z->used) continue;
        z->launch_x0 = z->x;
        z->launch_dx = S(CELL_W * 2.0f);   /* 往右弹 2 格 = 远离房子 */
        z->launch_t  = 2.0f;
        z->spring_cd = 0.5f;
        z->eating = 0;
    }
    return 1;
}

    return 0;
}

/* ---- 组件：H. 火焰区域 PeriodicAreaEventComponent ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static void comp_firepatch_update(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- H. 火焰区域（火焰南瓜壳，v20）----
 * TowerDefensePlantPumpkinFire.scn 挂的是
 * PeriodicAreaEventComponent（不是 BatchUpdate 里那段旧逻辑）：
 *   attackMethod = "StaticTime", staticTime = 1.5 秒
 *   eventList    = [ { num = 40.0, damageFlags = 6 } ]
 *   checkShape   = null -> 区域取本体命中框（自身一格）
 * 即「每 1.5 秒烧自己格里的僵尸 40 点」。
 * 它是南瓜壳（SURROUND 槽），可以罩在别的植物上，
 * 所以这里只做区域伤害，不影响槽位/护盾逻辑。 */
if (pb_is_firepatch(p->type)) {
    p->patch_timer += dt * (p->haste > 0.0f ? 3.0f : 1.0f);
    if (p->patch_timer >= 1.5f) {
        p->patch_timer = 0;
        int ice = pb_is_fireice(p->type);
        float px = cell_cx(c);
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used || z->hypno || z->row != r) continue;
            if (z->air && !pb_can_hit_air(p->type)) continue;
            if (fabsf(z->x - px) > S(CELL_W * 0.6f)) continue;
            ctx->effects->damage_zombie(z, 40.0f);
            /* 冰焰南瓜壳：第二个事件是冰系 buff，
             * 这里用 3 秒减速近似（不用 freeze，
             * 否则每 1.5 秒一次会形成永久冰冻）。 */
            if (ice && !z->air) z->slow = 3.0f;
        }
    }
}
}

/* ---- 组件：豌豆许愿池：无条件 36 向弹幕 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static int comp_radial_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- v38 豌豆许愿池：无条件 36 向全圆弹幕 ----
 * 原作 PeaWell.Timeout("Fire") 每 3s **不看索敌**直接
 * FromAngle(i*10 度) x 速度 200 喷一圈（有怪没怪都喷）。
 * 必须在通用射击分支之前接管——否则会被
 * 「前方本行有僵尸才开火」的索敌挡成摆件。 */
if (pb_is_radial(p->type)) {
    p->fire_timer += dt * (p->haste > 0.0f ? 3.0f : 1.0f);
    if (p->fire_timer >= pb_fire_interval(p->type, d->fireInterval)) {
        /* v40：开火后预置随机偏移，对齐原作 fireIntervalOffset */
        float off = pb_fire_interval_offset(p->type);
        p->fire_timer = ctx->effects->rndf(off, off * 2.0f);
        fire_radial_ring(ctx, r, c, p->type, d);
    }
    return 1;
}

    return 0;
}

/* ---- 组件：狂野机枪射手：全屏索敌 + 5 连发 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static int comp_fan_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- v38 狂野机枪射手：全屏索敌 + 5 连发扇形 ----
 * WildPeaFireComponentDefinition.res：checkAllLine=true
 * （5 条 ±15 度 checkRay 全场索敌），fireProjectileList
 * 5 条 dir 覆写（-15/-7.5/0/7.5/15 度），catapultHeight=400。
 * 移植版用 v37 任意角弹道喷扇形（±15 度的弹自然飞进邻行）。 */
if (pb_is_fan(p->type)) {
    int air_ok = pb_can_hit_air(p->type);
    /* v39：狂野机枪射手原作就是 checkAllLine + 5 条 checkRay
     * 全场索敌，这里改用通用 check_ray_hit 打一条全屏水平射线
     * （all_line=1），命中即开火，语义对齐原作。 */
float oy = cell_shot_y(r);
int has = check_ray_hit(ctx, cell_cx(c), oy, GROUND_RIGHT_S, oy,
    air_ok, 1, r) >= 0;
/* v49：上面这条射线是水平的（oy 固定在本行高度），
     * 只能命中本行；补全屏判定，扇形本该探到邻行。 */
    if (!has && zombie_anywhere(ctx, air_ok)) has = 1;
    if (has) {
        p->fire_timer += dt * (p->haste > 0.0f ? 3.0f : 1.0f);
        if (p->fire_timer >= pb_fire_interval(p->type, d->fireInterval)) {
            /* v40：开火后预置随机偏移，对齐原作 fireIntervalOffset */
            float off = pb_fire_interval_offset(p->type);
            p->fire_timer = ctx->effects->rndf(off, off * 2.0f);
            fire_fan(ctx, r, c, p->type, d);
        }
    } else {
        /* 没目标：计时器停在满值，目标一进屏立刻打 */
        p->fire_timer = pb_fire_interval(p->type, d->fireInterval);
    }
    return 1;
}

    return 0;
}


static void plant_update_timers(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx; (void)p; (void)r; (void)c; (void)d; (void)dt;
    /* 加速增益倒计时（魔法石坚果触发） */
    if (p->haste > 0.0f) p->haste -= dt;

    /* ---- 土豆雷上膛倒计时（v25）----
     * 原作 PotatoComponent.ReadyEntered -> StartReadyTimer(readyTime)，
     * 15 秒走完才 ReadyRise -> Rise 动画 -> ToCharge（isCharge = true）。
     * 上膛前：普通植物，能被啃（300 血 / 僵尸 100 dps，3 秒啃光）。
     * 上膛后：plant_blocks_bite() 让僵尸不再把它当目标，
     *         僵尸只能往前走，踩进接触框即引爆。 */
    if (p->arm_timer > 0.0f) {
        p->arm_timer -= dt;
        if (p->arm_timer <= 0.0f) {
            p->arm_timer = 0.0f;
            p->armed = 1;
        }
    }

    /* ---- 僵尸坚果：每 25s 生成友方 ZombieNormalWallnut（v38）----
     * 原作 CharacterTimerComponent timerDictionary={"Spawn":25.0}，
     * BatchUpdate 里计时器不在跑就重开；到点 SpawnZombie()：
     * 脚下生成 ZombieNormalWallnut + Hypnoses() + Rise(2.5)。 */
    if (p->spawn_timer > 0.0f) {
        p->spawn_timer -= dt;
        if (p->spawn_timer <= 0.0f) {
            p->spawn_timer = 25.0f;
            spawn_ally_zombie(ctx, "ZombieNormalWallnut", r, c);
        }
    }


}

static int plant_try_components(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx; (void)p; (void)r; (void)c; (void)d; (void)dt;
    /* ================= 组件级机制（v19）=================
     *
     * 这一类植物的共同点：数据表里**所有攻击字段都是 0**
     * （flags=0 / fireInterval=0 / projectile=0 / 无爆炸无近战），
     * 行为 100% 写在 C# 组件里，自动生成的数据表一个字段都抓不到。
     * 所以必须在常规三段（射击/爆炸/近战）之前单独处理，
     * 否则它们就是摆件。
     *
     *   三叶草   BloverComponent      一次性吹飞/击退
     *   清墓碑   GravebusterComponent 一次性清墓碑
     *   大嘴花   ChomperComponent     一口吞一只 + 咀嚼
     *   加农炮   CannonComponent      装填 35s 后抛射范围弹
     *   磁力     MagnetComponent      吸走铁器
     */

    /* ================= 组件分发（阶段 2-a）=================
     * 顺序即契约：与原 if 分支顺序完全一致（A→B→C→F→D→E→G→H→Radial→Fan），
     * 先命中先接管。共享 act_timer/fire_timer 的安全性依赖这个顺序，
     * 任何重排都会引入互相踩踏，勿动。
     */
    if (comp_blower_try(ctx, p, r, c, d, dt))     return 1;
    if (comp_grave_try(ctx, p, r, c, d, dt))      return 1;
    if (comp_chomper_try(ctx, p, r, c, d, dt))    return 1;
    if (comp_freezer_try(ctx, p, r, c, d, dt))    return 1;
    comp_cannon_update(ctx, p, r, c, d, dt);
    comp_magnet_update(ctx, p, r, c, d, dt);
    if (comp_spring_try(ctx, p, r, c, d, dt))     return 1;
    comp_firepatch_update(ctx, p, r, c, d, dt);
    if (comp_radial_try(ctx, p, r, c, d, dt))     return 1;
    if (comp_fan_try(ctx, p, r, c, d, dt))        return 1;

    return 0;
}

typedef struct {
    int lanes, lane_off[5], per_lane, wide, can_back, air_ok;
} PlantShotLayout;
typedef struct { int front, back; } PlantShotTargets;

static PlantShotLayout plant_shot_layout(int type, int row) {
    PlantShotLayout shot = {0};
    shot.lanes = pb_shot_lane_count(type);
    if (shot.lanes < 1) shot.lanes = 1;
    if (shot.lanes > 5) shot.lanes = 5;
    for (int i = 0; i < shot.lanes; i++)
        shot.lane_off[i] = pb_shot_row_offset(type, i, row);
    shot.per_lane = pb_shot_per_lane(type);
    if (shot.per_lane < 1) shot.per_lane = 1;
    shot.wide = pb_is_track(type) || pb_check_all_line(type);
    shot.can_back = pb_can_shoot_back(type);
    shot.air_ok = pb_can_hit_air(type);
    return shot;
}

static int plant_shot_lane_has_target(BattlePlantsContext *ctx, int r, int c,
                                      const PlantShotLayout *shot, int direction) {
    for (int lane = 0; lane < shot->lanes; lane++) {
        int row = r + shot->lane_off[lane];
        if (row < 0 || row >= ROWS) continue;
        float y = cell_shot_y(row);
        float end = direction > 0 ? GROUND_RIGHT_S : W2SX(GRID_X);
        if (check_ray_hit(ctx, cell_cx(c), y, end, y, shot->air_ok, 0, row) >= 0)
            return 1;
    }
    return 0;
}

static PlantShotTargets plant_shot_targets(BattlePlantsContext *ctx, int type,
                                            int r, int c, const PlantShotLayout *shot) {
    PlantShotTargets targets = {0};
    if (shot->wide) {
        if (pb_is_track(type)) {
            targets.front = zombie_anywhere(ctx, shot->air_ok) ? 1 : 0;
        } else {
            float y = cell_shot_y(r);
            if (check_ray_hit(ctx, cell_cx(c), y, GROUND_RIGHT_S, y, shot->air_ok, 1, r) >= 0)
                targets.front = 1;
            else if (shot->can_back && check_ray_hit(ctx, cell_cx(c), y,
                         W2SX(GRID_X), y, shot->air_ok, 1, r) >= 0)
                targets.back = 1;
        }
        return targets;
    }
    targets.front = plant_shot_lane_has_target(ctx, r, c, shot, 1);
    if (!targets.front && shot->can_back)
        targets.back = plant_shot_lane_has_target(ctx, r, c, shot, -1);
    return targets;
}

static void plant_fire_lane(BattlePlantsContext *ctx, Plant *p, int row, int c,
                            const TowerDefensePlantRow *d, const PlantShotLayout *shot,
                            PlantShotTargets targets, int hamburger) {
    if (hamburger) {
        int damage = 20, butter = 0;
        int projectile = pb_hamburger_pick(&damage, &butter);
        if (projectile > 0)
            fire_bullet_proj(ctx, row, c, d, p->type, 1, projectile, (float)damage, butter);
    } else if (targets.front) {
        float dmg_ov = plant_grown_damage(p);
        for (int q = 0; q < shot->per_lane; q++) {
            int projectile = 0, butter = 0;
            float damage = 0.0f;
            if (pb_shot_mix(p->type, q, &projectile, &damage, &butter))
                fire_bullet_proj(ctx, row, c, d, p->type, 1, projectile, damage, butter);
            else
                fire_bullet_dir_dmg(ctx, row, c, d, p->type, 1, dmg_ov);
        }
    }
    if (!hamburger && shot->can_back && targets.back)
        fire_bullet_dir(ctx, row, c, d, p->type, -1);
}

/* Target acquisition, burst timing and emission stay separate. A missing
 * target resets fire_timer but does not consume or clear an existing burst. */
static void plant_update_shooting(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                  const TowerDefensePlantRow *d, float dt) {
    if (!(pb_fire_interval(p->type, d->fireInterval) > 0.0f && pb_is_shooter(p->type))) return;
    PlantShotLayout shot = plant_shot_layout(p->type, r);
    PlantShotTargets targets = plant_shot_targets(ctx, p->type, r, c, &shot);
    if (!(targets.front || targets.back)) { p->fire_timer = 0; return; }
    p->fire_timer += dt * (p->haste > 0.0f ? 3.0f : 1.0f);
    int hamburger = pb_is_hamburger(p->type);
    if (p->burst_left <= 0 && p->fire_timer >= pb_fire_interval(p->type, d->fireInterval)) {
        float offset = pb_fire_interval_offset(p->type);
        p->fire_timer = ctx->effects->rndf(offset, offset * 2.0f);
        p->burst_left = hamburger ? pb_hamburger_burst(p->type) : ((d->fireNum > 0) ? d->fireNum : 1);
        p->burst_timer = 0;
    }
    if (!(p->burst_left > 0)) return;
    p->burst_timer -= dt;
    if (!(p->burst_timer <= 0)) return;
    for (int lane = 0; lane < shot.lanes; lane++) {
        int row = r + shot.lane_off[lane];
        if (row < 0 || row >= ROWS) continue;
        plant_fire_lane(ctx, p, row, c, d, &shot, targets, hamburger);
    }
    p->burst_left--;
    p->burst_timer = hamburger ? 0.042f : 0.15f;
}

static void plant_update_sun(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx; (void)p; (void)r; (void)c; (void)d; (void)dt;
    /* ---- 产阳光：produceInterval 秒一个，价值 sunNum ---- */
    if (d->produceInterval > 0.0f) {
        p->sun_timer += dt;
        if (p->sun_timer >= d->produceInterval) {
            p->sun_timer = 0;
            /* 成长后的产量：阳光菇 25->50、双子 25->50、辣椒菇 15->25、
             * 胆小小阳光菇 15->25、VIP 坚果 25->50（TD_PLANT_GROW）。 */
            int num = d->sunNum;
            if (p->grown) {
                PbGrow gw;
                if (pb_grow(p->type, &gw) && gw.sun_after >= 0) num = gw.sun_after;
            }
            battle_world_spawn_sun(ctx->world, cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f, num);
        }
    }


}

static int plant_try_explosion(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx; (void)p; (void)r; (void)c; (void)d; (void)dt;
    /* ---- 一次性爆炸（ExplodeComponent）----
     * 原作五种形态（ExplodeComponent.cs:484），由 ex.method 分派：
     *   PB_EXP_RANGE -> 以自身为中心的矩形（毁灭菇 2.5x2.5 格、土豆雷 0.5x0.5）
     *   PB_EXP_LINE  -> 沿 jalaMask 每行烧**整行**（辣椒类）
     *   PB_EXP_ROW   -> 沿 jalaMask 每列烧**整列**
     *   PB_EXP_CROSS -> 整列 + 整行
     *   PB_EXP_SLASH -> 斜线（近似：本行 + 相邻行各一格）
     *
     * 【为什么以前一半灰烬植物没反应】
     *   辣椒类的 .res 里 explodeRange 是 null（只有预览框 size），
     *   pb_explode() 见到 range=0 就直接返回 0，整棵植物变摆件。
     *   现在这些参数由 plant_behavior_overrides.h 补齐。
     */
    PbExplode ex;
    /* 土豆雷没上膛时**没有**「接触即爆」能力（原作 PotatoComponent
     * 只在 Charge 状态的 ChargeProcessing 里调 CanAttackOnContact）。
     * 上膛前它就是一片嫩芽：僵尸照常啃，啃光就没了。
     * 不在这里挡住的话，刚种下的土豆雷会立刻炸掉走过来的人，
     * 反而变成「不用等 15 秒」的超模植物。 */
    int mine_unarmed = pb_is_potato_mine(p->type) && !p->armed;
    if (!mine_unarmed && pb_explode(p->type, &ex)) {
        float bx = cell_cx(c);
        float by = cell_cy(r);
        int trigger = 0;
        /* 这株的爆炸能不能波及空中单位（气球）：由植物 collisionFlags
         * 的 OFF_GROUND 位决定。土豆雷/窝瓜这类 1、9 打不到。 */
        int air_ok = pb_can_hit_air(p->type);

        /* --- 触发判定 ---
         * Range 型：爆炸圈里有僵尸就炸。
         * Line/Row/Cross/Slash 型：本行（或目标行/列）有僵尸就炸。 */
        if (ex.method == PB_EXP_LINE) {
            for (unsigned m = ex.jalaMask; m; m &= m - 1) {
                int bit = __builtin_ctz(m);
                int rr = r + bit - PB_JALA_BIAS;
                if (rr < 0 || rr >= ROWS) continue;
                for (int i = 0; i < ZOMBIE_COUNT; i++) {
                    Zombie *z = &ctx->world->zombies[i];
                    if (!z->used) continue;
                    if (z->air && !air_ok) continue;
                    if (z->row == rr) { trigger = 1; break; }
                }
                if (trigger) break;
            }
        } else if (ex.method == PB_EXP_ROW || ex.method == PB_EXP_CROSS) {
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used) continue;
                if (z->air && !air_ok) continue;
                if (zombie_col(z->x) == c) { trigger = 1; break; }
            }
        } else if (ex.method == PB_EXP_SLASH) {
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used) continue;
                if (z->air && !air_ok) continue;
                trigger = 1; break;
            }
        } else {
            float rx = ex.rangeX * CELL_W;
            float ry = ex.rangeY * CELL_H;
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used) continue;
                if (z->air && !air_ok) continue;
                if (fabsf(z->x - bx) <= rx &&
                    fabsf(cell_cy(z->row) - by) <= ry) { trigger = 1; break; }
            }
        }

        if (trigger) {
            /* v37 豌豆炸弹：不结算范围伤害，
             * 改喷 10 波 x 36 向真豌豆弹幕 */
            if (ex.method == PB_EXP_BURST)
                apply_explode_burst(ctx, &ex, r, c, air_ok, p->type);
            /* v32 阳光炸弹：炸死的僵尸每只掉 25 阳光 */
            else if (pb_explode_sun(p->type))
                apply_explode_sun(ctx, &ex, r, c, air_ok);
            else
                apply_explode(ctx, &ex, r, c, air_ok);
            /* 一次性植物：炸完消失 */
            p->used = 0;
            return 1;
        }
    }


    return 0;
}

static void plant_update_spikes(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx; (void)p; (void)r; (void)c; (void)d; (void)dt;
    /* ---- 地刺踩踏伤害（v23）----
     *
     * 【为什么单独一段】
     *   地刺类植物的数据表 flags 是 MELEE_AREA|MELEE_ALL，
     *   但**没有 TD_AF_MELEE**。pb_melee() 的第一行就要求
     *   TD_AF_MELEE，于是直接返回 0，整株被跳过——
     *   地刺种下去既不扎人也不做任何事，僵尸就从上面走过去了。
     *   这是用户反馈的「僵尸直接穿过地刺」的根因。
     *
     * 【原作机制】
     *   每株地刺都挂了一个 AttackComponent，判定框是
     *   ComponentSet 里的 RectangleShape2D size=[73,33]
     *   （宽约 0.9 格、高 33 远小于格高 98，只覆盖脚下这一格）。
     *   框里有僵尸时，每到 attackInterval 就调用
     *       attackComponent.AttackAllFlag(attack, 2)
     *   —— 对框内**所有**僵尸各结算一次 20 点伤害。
     *   脚本取值：
     *     玉米地刺 PlantCorntrop  fireInterval 1.5s
     *     地刺花盆 PlantPotSpike  fireInterval 1.0s
     *     地刺王   PlantSpikeRock fireInterval 0.75s
     *   （地刺王不在可玩表里，参数一并保留，方便以后加卡）
     *
     * 【为什么不并进上面的近战分支】
     *   近战分支的 checkLine=0 表示「跨行 AOE」，而地刺必须
     *   **只打本行**、**只打脚下这一格**，语义正好相反；
     *   节奏也不同（地刺 0.75~1.5s，忧郁菇 2s + 4 连爆）。
     *   混在一起会把地刺变成「隔行扎人」的怪东西。
     *
     * 【和投手的关系】
     *   地刺西瓜投手同时是 SPIKE + 投手，它走上面的射击分支发西瓜，
     *   pb_spike() 会返回 0（数据表没有 MELEE_AREA），
     *   所以不会被误判成会扎人的地刺。 */
    {
        PbSpike sk;
        if (pb_spike(p->type, &sk)) {
            /* 判定框按「AABB 相交」理解：原作是
             * AabbShapeUtil.Intersects(checkRect, zombie.WorldHitRect)，
             * 僵尸的碰撞箱有宽度，所以不能只判断僵尸中心点在框内。
             * 这里给框两端各放宽半个僵尸身位（约 18 世界像素），
             * 让站在格子边缘的僵尸也能被扎到。 */
            float half = (sk.width * 0.5f + 18.0f) * WORLD_SCALE;
            float px = cell_cx(c);
            int in_box = 0;

            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used || z->hypno) continue;
                if (z->air) continue;          /* 气球等空中单位飞过，不踩地刺 */
                if (z->row != r) continue;
                if (fabsf(z->x - px) > half) continue;
                in_box = 1;
                break;
            }

            p->spike_timer += dt;
            if (!in_box) {
                /* AttackComponent 只在检测框内有目标时才回调 OnAttack：
                 * 没僵尸就停在满值等着，僵尸一踏进来立刻结算，
                 * 既不空放也不攒次数。 */
                p->spike_timer = sk.interval;
            } else if (p->spike_timer >= sk.interval) {
                p->spike_timer = 0.0f;
                for (int i = 0; i < ZOMBIE_COUNT; i++) {
                    Zombie *z = &ctx->world->zombies[i];
                    if (!z->used || z->hypno) continue;
                    if (z->air) continue;
                    if (z->row != r) continue;
                    if (fabsf(z->x - px) > half) continue;
                    ctx->effects->damage_zombie(z, (float)sk.damage);
                }
            }
        }
    }


}

static void plant_update_melee(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx; (void)p; (void)r; (void)c; (void)d; (void)dt;
    /* ---- 近战 / 范围攻击（AttackComponent）----
     * 忧郁菇类（黄油忧郁菇、窝瓜忧郁菇、忧郁菇投手、章鱼忧郁菇等）
     * 不走 FireComponent（没有弹丸），而是 AttackComponent：
     *   attackType="Default"  -> 周期性对范围内僵尸造成伤害
     *   attackInterval        -> 攻击间隔
     *
     * 范围有两种，由 pb_melee 给出：
     *   1) 按格（gridCols/gridRows > 0）
     *      忧郁菇家族在 _Ready() 里调了
     *      SetCheckAreaGridRadius(Vector2I.One)，即 3x3 格。
     *      AttackComponent.cs:1102 用格数算 worldRect。
     *   2) 按像素（gridCols==0）
     *      用 .res 里的 checkShapeResources 尺寸。
     * 原作依据：AttackComponentDefinition.cs / AttackComponent.cs
     *
     * 【这是 AOE，不是单体】
     *   AttackComponent.cs:3331 拿 GetCharactersForGridWindowList()
     *   返回窗口内的**全部**僵尸，再 foreach 逐个 Hurt()。
     *   所以忧郁菇每次攻击会把 3x3 里的每只僵尸都打一遍。
     *
     * 【两类植物要排除在外】
     *   a) 土豆雷类（MINE）：靠 ExplodeComponent 触发，
     *      数据表里同时给了 meleeWidth=70，若也走这里会变成
     *      「每 1.5 秒持续掉 70 血」的怪东西。
     *   b) 跳砸型（smash，窝瓜家族）：只结算一次然后消失。
     */
    PbMelee ml;
    int has_melee = pb_melee(p->type, &ml);
    /* 【为什么会把忧郁菇跳过】——
     * 生成器给「黄油忧郁菇 / 窝瓜忧郁菇 / 忧郁菇投手 / 章鱼忧郁菇」
     * 都打了 TD_AF_MINE（0x8000）位（它们的 .res 里带接触型爆炸预览框，
     * 被启发式判成了地雷）。旧代码只要见到 MINE 就整株跳过近战分支，
     * 结果这几株**一次攻击都不会发**，只剩纯忧郁菇能打。
     *
     * 真正的土豆雷没有「格半径」概念（只有 meleeWidth/Height 像素框），
     * 而忧郁菇家族都在覆盖表里显式给了 gridCols/gridRows（3x3）。
     * 所以判据改成「MINE 位 + 没有格半径」才算地雷。 */
    int is_mine = has_melee && ((d->flags & TD_AF_MINE) != 0) &&
                  (ml.gridCols <= 0 && ml.gridRows <= 0);
    if (has_melee && !is_mine) {
        int splat = pb_is_splat(p->type);   /* 忧郁菇家族：4 连爆 */
        /* 这株的范围攻击够不够得着空中单位（气球）：
         * 忧郁菇 43 / 黄油忧郁菇 59 带 OFF_GROUND 位 -> 可以；
         * 窝瓜/土豆雷这类不带的打不到。 */
        int air_ok = pb_can_hit_air(p->type);
        /* 黄油忧郁菇：每一爆都附黄油定身（GroomButter） */
        int p_butter = pb_is_butter_gloom(p->type);

        /* ---- 多段爆裂推进 ----
         * TowerDefenseProjectileEffectGroom：Timer 0.2s，
         * 每 trigger 一次就 CreateExplode 一记（Hurt 20），共 num=4 记。
         * 所以一次 OnAttack 会横跨 0.8 秒，必须在帧循环里推进，
         * 不能像旧实现那样在触发当帧只结算一次。 */
        if (p->splat_left > 0) {
            p->splat_timer -= dt;
            if (p->splat_timer <= 0.0f) {
                if (p_butter) melee_apply_butter(ctx, &ml, r, c, air_ok);
                else melee_apply(ctx, &ml, r, c, air_ok);
                p->splat_left--;
                p->splat_timer = 0.2f;
            }
        }

        p->melee_timer += dt * (p->haste > 0.0f ? 3.0f : 1.0f);
        int ready = (p->splat_left <= 0) && (p->melee_timer >= ml.interval);
        if (ready) {
            /* 原作 AttackComponent 只在检测框里有目标时才回调 OnAttack：
             * 没有目标就不开火，计时器停在满值等着，
             * 目标一进范围立刻打出去（这样不会「空放」也不会延迟）。 */
            if (!melee_has_target(ctx, &ml, r, c, air_ok)) {
                p->melee_timer = ml.interval;
            } else if (ml.smash) {
                /* 跳砸型（窝瓜家族）：砸中一次就消失 */
                if (p_butter) melee_apply_butter(ctx, &ml, r, c, air_ok);
                else melee_apply(ctx, &ml, r, c, air_ok);
                p->used = 0;
                return;
            } else if (splat) {
                /* 第 1 记当帧立即生效，其余 3 记每 0.2 秒一记 */
                p->melee_timer = 0.0f;
                p->splat_left = 4;
                p->splat_timer = 0.0f;
            } else {
                p->melee_timer = 0.0f;
                if (p_butter) melee_apply_butter(ctx, &ml, r, c, air_ok);
                else melee_apply(ctx, &ml, r, c, air_ok);
            }
        }
    }

}

/* ---- 成长推进（GrowUpComponent）----
 * 原作：GrowUpComponent 走完 growUpTime（8 株都是 60s）后回调 OnGrow(reach)，
 * reach == 0 表示成长完成，植物脚本在这一刻把产量/伤害/生命改成目标值。
 * 这里只负责「计时 + 切 grown + 加血」；产量与伤害在各自的消费点按
 * p->grown 取值，避免同一份逻辑写两遍。 */
static void plant_update_grow(Plant *p, float dt) {
    if (p->grown) return;
    PbGrow gw;
    if (!pb_grow(p->type, &gw)) return;
    p->grow_timer += dt;
    if (p->grow_timer < gw.grow_time) return;
    p->grown = 1;
    if (gw.hp_add > 0.0f) { p->max_hp += gw.hp_add; p->hp += gw.hp_add; }
}

static void plant_update_one(BattlePlantsContext *ctx, Plant *p, int r, int c, float dt) {
    const TowerDefensePlantRow *d = pdef(p->type);
    /* 植物冻结（v65）：寒冰菇冰车僵尸计时自爆后全场冻结植物 3 秒。
     * 冻结期间完全静止（不成长/不射击/不产阳光/不攻击），只递减 freeze。 */
    if (p->freeze > 0.0f) { p->freeze -= dt; return; }
    plant_update_grow(p, dt);
    plant_update_timers(ctx, p, r, c, d, dt);
    if (plant_try_components(ctx, p, r, c, d, dt)) return;
    plant_update_shooting(ctx, p, r, c, d, dt);
    plant_update_sun(ctx, p, r, c, d, dt);
    if (plant_try_explosion(ctx, p, r, c, d, dt)) return;
    plant_update_spikes(ctx, p, r, c, d, dt);
    plant_update_melee(ctx, p, r, c, d, dt);
}

void legacy_plants_update(Game *world, float dt, const BattlePlantEffects *effects) {
    BattlePlantsContext ctx = {world, effects};
    int alive_zombies = 0;
    for (int i = 0; i < ZOMBIE_COUNT; i++) if (world->zombies[i].used) alive_zombies++;
    world->zombie_alive_count = alive_zombies;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            for (int slot = 0; slot < TD_SLOT_COUNT; slot++) {
                Plant *p = &world->plants[r][c][slot];
                if (p->used) plant_update_one(&ctx, p, r, c, dt);
            }
        }
    }
}

void legacy_plants_explode(Game *world,const BattlePlantEffects *effects,const PbExplode *ex,int r,int c,int air_ok) {
    BattlePlantsContext ctx={world,effects}; apply_explode(&ctx,ex,r,c,air_ok);
}
void legacy_plants_death_spawn(Game *world,const BattlePlantEffects *effects,Plant *p,int r,int c) {
    BattlePlantsContext ctx={world,effects}; plant_death_spawn(&ctx,p,r,c);
}
void legacy_plants_cast_haste(Game *world) {
    BattlePlantsContext ctx={world,0}; cast_haste(&ctx);
}
