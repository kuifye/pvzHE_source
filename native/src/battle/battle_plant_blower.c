/* BloverComponent: 风力、刺雨、弱冰冻和使用结束销毁统一拥有者。
 * 组件由 plant_components_try_early 首位调用；此文件不遍历植物网格、
 * 不抢占其它植物组件的 act_timer。旧版雨滴的初始速度/高度/发射窗口
 * 及吹飞状态入口均保留。 */
#include "battle_plant_blower.h"
#include "battle_plant_effect_rng.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_projectiles.h"
#include "battle_fog.h"
#include "battle_plant_life.h"
#include "audio_sfx.h"
#include "plant_visual_action.h"
#include "plant_behavior.h"
#include <string.h>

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

static int spike_proj_index(void) {
    for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
        if (strcmp(TD_PROJECTILES[i].name, "Spike") == 0) return i;
    return 0;
}

static void fire_spike(Game *world, int row) {
    static int cached_pj = -1;
    if (cached_pj < 0) cached_pj = spike_proj_index();
    if (cached_pj == 0) return;
    for (int i = 0; i < BULLET_COUNT; i++) {
        if (world->bullets[i].used) continue;
        Bullet *b = &world->bullets[i];
        memset(b, 0, sizeof(*b));
        b->used = 1;
        b->row = row;
        b->ptype = cached_pj;
        b->dmg = 10.0f;
        b->dir = 1;
        b->air_hit = 1;        /* collisionFlags=11 含 OFF_GROUND */
        b->pierce = 1;
        b->pierce_left = 0;    /* 0 = 无限穿透（刺雨） */
        b->x = GRID_X - S(50.0f);                     /* 左缘外 -50 */
        b->y = cell_bottom(row) - S(battle_plant_effect_randf( 10.0f, 60.0f));
        b->speed = S(battle_plant_effect_randf( 400.0f, 800.0f));    /* 世界 400~800/s */
        b->hit_radius = 20.0f;
        b->spike_blow = 1;     /* v188：首根命中的刺负责把飞行僵尸带走 */
        return;
    }
}

/* v386：寒冰三叶草的冰豌豆雨 —— 同一套纺锤波次与出膛几何，弹种换成
 * SnowPea（寒冰子弹）：命中挂 15 秒强减速(x0.5)，单发不穿透
 * （仙人三叶草的 Spike 是 penetrateNum=-1 无限穿透）。 */
static void fire_ice_pea(Game *world, int row) {
    static int cached_pj = 0;
    if (!cached_pj) {
        for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
            if (strcmp(TD_PROJECTILES[i].name, "SnowPea") == 0) { cached_pj = i; break; }
    }
    if (!cached_pj) return;
    for (int i = 0; i < BULLET_COUNT; i++) {
        if (world->bullets[i].used) continue;
        Bullet *b = &world->bullets[i];
        memset(b, 0, sizeof(*b));
        b->used = 1;
        b->row = row;
        b->ptype = cached_pj;
        b->dmg = 20.0f;
        b->dir = 1;
        b->frozen = 1;         /* 命中由 battle_damage_projectile_hit 挂强减速 */
        b->x = GRID_X - S(50.0f);
        b->y = cell_bottom(row) - S(battle_plant_effect_randf(10.0f, 60.0f));
        b->speed = S(battle_plant_effect_randf(400.0f, 800.0f));
        b->hit_radius = 20.0f;
        return;
    }
}

/* ---- v188 纺锤形刺雨 ---------------------------------------------------
 * 用户口径：每行波数减半、近的行最多 12 波、远的行最稀 4 波，且
 * 「当前行先起风 -> 扩散到别的行 -> 别的行先停 -> 当前行最后停」。
 * 用一个全局 0.1s tick 同时表达行与时间：
 *   行 rr 的发射窗口 = [d, d + waves(rr))，d = |rr - home|
 *   waves(home) = 总 tick；d 越大开始越晚、波数越少 => 在「时间 × 行」
 *   平面上是一枚中间宽、两头窄的纺锤（菱形）。
 * 每行再叠加 ±1~2 波随机抖动；rain_seed 起风时抽一次，跨帧稳定。 */
#define BLOWER_WAVE_NEAR  12
#define BLOWER_WAVE_FAR   4
#define BLOWER_WAVE_STEP  0.1f

static void blower_rain_setup(Plant *p) {
    unsigned h = battle_plant_effect_rng_next();
    p->rain_seed = h;
    int mag = 1 + (int)((h >> 16) & 1u);            /* 1 或 2 */
    int jitter = ((h >> 17) & 1u) ? mag : -mag;     /* +1/+2 或 -1/-2 */
    p->rain_total = BLOWER_WAVE_NEAR + jitter;      /* 10..14 波 */
    p->rain_left = p->rain_total;
    p->rain_tick = 0;
    p->rain_timer = 0.0f;
}

static int blower_row_waves(const Plant *p, int rr, int home) {
    int d = rr > home ? rr - home : home - rr;
    if (d == 0) return p->rain_total;
    int rows = ROWS;
    int max_d = home > rows - 1 - home ? home : rows - 1 - home;
    int base = BLOWER_WAVE_NEAR;
    if (max_d > 0)
        base -= (BLOWER_WAVE_NEAR - BLOWER_WAVE_FAR) * d / max_d;
    /* 按行 hash 出独立的 ±1~2 抖动，不用每次现抽（否则每帧波数会跳）。 */
    unsigned h = (p->rain_seed ^ (unsigned)(rr * 0x9E3779B9u)) * 1664525u + 1013904223u;
    int mag = 1 + (int)((h >> 16) & 1u);
    int jitter = ((h >> 17) & 1u) ? mag : -mag;
    int w = base + jitter;
    if (w < 2) w = 2;
    /* 严格保证「别的行先停、当前行最后停」：该行最后一波
     * tick = d + w - 1 必须小于当前行最后一波 tick = rain_total - 1。 */
    int cap = p->rain_total - d - 1;
    if (w > cap) w = cap;
    return w > 0 ? w : 0;
}

/* 起风当帧的 Blow / BlowBack：保留逐个僵尸遍历及原先的判定顺序。
 * rain=true 的飞行单位由首根刺触发 Blow()，此处刻意不提前吹走。 */
static void blower_apply_wind(Game *world, int r, const PbBlover *bl) {
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &world->zombies[i];
            if (!z->used) continue;
            /* checkLine=true 的变体（三仙人掌）只吹本行 */
            if (bl->checkLine && z->row != r) continue;
            /* 体型判定：巨人(HUGE) / 车类(CAR) 都推不动 */
            int huge = td_zombie_is_crush(zdef(z));
            if (z->air) {
                /* 空中单位：blowAirCharacterOut=true 直接吹出画面
                 * （原作 Blow()），否则按 airLength 击退 */
                if (bl->airOut) {
                    /* v188：有刺雨的变体（仙人三叶草）不在起风瞬间吹走
                     * 飞行单位 —— 等第一根 Spike 命中，才由那根刺带着它
                     * 一起飞出屏（见 battle_projectiles.c::update_pierce）。
                     * 其余三叶草没有刺，仍按原作 Execute() 当场 Blow()。 */
                    /* v386：rain==1（仙人三叶草刺雨）等首根刺命中再带走；
                     * rain==2（寒冰三叶草冰豌豆雨）仍按原作起风当场吹出。 */
                    if (bl->rain != 1) zombie_blow_start(z);
                    continue;
                }
            } else if (huge && !bl->hugeAllowed) {
                /* checkPhysiqueHuge=false：巨人/冰车推不动。
                 * 原作 CanProcessTarget 直接把它们从目标表剔除。 */
                continue;
            }
            float dist = z->air ? bl->airLength
                                : (huge ? bl->hugeLength : bl->length);
            if (dist <= 0.0f) continue;
            /* BlowBackComponent：num3 = 格宽 × 距离，
             * 速度 = num3 / time，持续 time 秒（叠加在移动上）。
             * 不是瞬移——SnowBlover 推 1 格只给 0.5 秒，
             * 观感是"被风猛地吹退一大步"。 */
            float px = S(CELL_W * dist);
            if (bl->time > 0.05f) {
                z->push_v = px / bl->time;
                z->push_t = bl->time;
            } else {
                z->x += px;
                if (z->x > LAWN_RIGHT_S) z->x = LAWN_RIGHT_S;
            }
        }
}

/* 弱冰冻与击退同帧结算，但不能覆盖更强的冻结/减速。 */
static void blower_apply_weak_freeze(Game *world, const TowerDefensePlantRow *d) {
        /* v175：寒冰三叶草在吹散的同时给全场上一个弱冰冻 debuff。
         * 与吹飞/击退并行，不互相覆盖；已有更强冰/冻的僵尸不被覆盖。 */
        if (!strcmp(d->saveName, "PlantSnowBlover")) {
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &world->zombies[i];
                if (!z->used) continue;
                /* v386：减速 25% -> 50%（速度 ×0.5），时长仍 15 秒；
                 * 走强减速 z->slow，不覆盖已有冻结/更强减速。 */
                if (!ZOMBIE_HAS_STRONG_FREEZE(z)) {
                    if (z->slow < FREEZE_SLOW_SEC) z->slow = FREEZE_SLOW_SEC;
                    z->weak_freeze = 0.0f;
                }
            }
        }
}

/* 按 0.1s tick 补帧；波次 hash 只由开风时 rain_seed 决定。 */
static void blower_rain_tick(Game *world, Plant *p, int r, float dt, int rain_kind) {
    /* v188 纺锤形波次推进：一帧内可能赶上多 tick（dt 抖动用 while 补齐）。
     * 每个 tick 只对落在自己发射窗口 [d, d + waves) 内的行发一枚，
     * 于是 t=0 只有当前行起风、随后逐行扩散、远行先停、当前行最后停。
     * 总时长最多 14 x 0.1s = 1.4s，仍在植物自毁（>=1.2s，实为 2.5s）前发完。 */
    if (p->rain_left > 0) {
        p->rain_timer -= dt;
        while (p->rain_timer <= 0.0f && p->rain_left > 0) {
            int t = p->rain_tick;
            for (int rr = 0; rr < ROWS; rr++) {
                int d = rr > r ? rr - r : r - rr;
                if (t >= d && t < d + blower_row_waves(p, rr, r)) {
                    if (rain_kind == 2) fire_ice_pea(world, rr);
                    else fire_spike(world, rr);
                }
            }
            p->rain_tick++;
            p->rain_left--;
            p->rain_timer += BLOWER_WAVE_STEP;
        }
    }
}

/* 作用期销毁仍为最后一步；TIMEOUT 经过 plant_destroy 统一处理解绑。 */
static void blower_finish_if_expired(Game *world, Plant *p,
                                    const PbBlover *bl, const PlantActionProfile *profile) {
    float die_after = bl->time + 0.5f;
    if (die_after < 1.2f) die_after = 1.2f;
    if (profile) {
        float clip_time = (float)profile->frames / profile->fps;
        if (die_after < clip_time) die_after = clip_time;
    }
    /* 作用期结束：走统一入口，顺带解绑护盾（壳里的植物自己消失时
     * 不能留下一个幽灵壳占着 SURROUND 槽）。 */
    if (p->act_timer >= die_after)
        plant_destroy(world, p, PLANT_DIE_TIMEOUT, NULL);
}

int battle_plant_blower_try(Game *world, Plant *p, int r, int c,
                            const TowerDefensePlantRow *d, float dt) {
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
    const PlantActionProfile *blow_profile =
        plant_visual_profile(pdef(p->type)->saveName, PLANT_VISUAL_ATTACK);
    if (!p->act_done && p->act_timer >= 0.35f) {
        p->act_done = 1;
        if (blow_profile) {
            p->visual_action.kind = PLANT_VISUAL_ATTACK;
            p->visual_action.elapsed = 0.0f;
        }
        audio_sfx_play("Blover");   /* v97 TowerDefensePlantCactusBlover 吹风 */
        /* v204：整片吹散迷雾。原版 Plant::BlowAwayFliers() 在吹飞气球之后
         * 直接 `mBoard->mFogBlownCountDown = 4000;`（40 秒），
         * 前 20 秒雾被推到屏外、后 20 秒按 EASE_OUT 缓慢回填。
         * 非雾关里 battle_fog_blow 是空操作，不影响任何既有行为。 */
        battle_fog_blow(world);
        /* 刺雨与吹风同时启动（原作 Execute 里
         * ExecuteCharacterEffects 和 SpawnProjectileWaves 并行）。
         * v188：波次改成按行错峰的纺锤形，参数见 blower_rain_setup()。
         * 注意有刺雨的变体此时**不**吹空中单位，等首根刺命中才吹。 */
        if (bl.rain) {
            blower_rain_setup(p);
        }
        blower_apply_wind(world, r, &bl);
        blower_apply_weak_freeze(world, d);
    }
    /* 吹完 Destroy：原作等 blowTime（FeverBlover 长达 15s），
     * 但至少留够一段动画时间，否则刚种下就消失。 */
    blower_rain_tick(world, p, r, dt, bl.rain);
    blower_finish_if_expired(world, p, &bl, blow_profile);
    return 1;
}

    return 0;
}

