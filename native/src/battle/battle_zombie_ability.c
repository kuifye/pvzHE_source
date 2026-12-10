/* T36: periodic cast abilities extracted from the zombie world loop.
 * Keep the original ability table, jitter/static sequence, timer gating,
 * event ordering and spawn callbacks. No new fields or RNG calls. */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "battle_zombie_ability.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_plant_life.h"
#include "battle_world.h"
#include "plant_behavior.h"
#include "audio_sfx.h"

/* ---- v196：召唤 / 护盾系（船长、农夫、守护术士）------------------------
 * 这三类在杂交版里都是「出场后按固定周期干一件事」，共用 Zombie.ability_t：
 *
 *   ZombieCaptain    TowerDefenseZombieCaptain.spawnTime = 15.0
 *                    SpawnCrew()：本行 ±1 行、列 ±1.5 格随机空投 4 只
 *                    ZombieCrew（原作走 BungiSpawn 蹦极空投；移植版直接在
 *                    那个位置生成，少一段吊绳演出）
 *                    亡语 SpawnDeathReplacement()：把最近的船员升格成新船长
 *   ZombieFarmer     TowerDefenseZombieFarmer.spawnTime = 10.0
 *                    SpawnPlantZombie()：从 spawnList 随机挑一只植物僵尸生成
 *   ZombieGuardMage  TowerDefenseZombieGuardMage：CastInterval = 10.0
 *                    ShieldGrantHp = 300，对 3x3 内**除自己以外**的同阵营
 *                    僵尸加护盾（它自己 CanReceiveShieldValue = false）
 *
 * 硬控（冰冻 / 黄油 / 冰封）期间计时不走，与死灵法师的口径一致；
 * 施法那一帧不移动，但不像死灵有 1.39 秒的施法动作，所以只停一帧。
 * ---------------------------------------------------------------------- */
typedef enum {
    ZAB_CAPTAIN = 0,
    ZAB_FARMER,
    ZAB_GUARD,
    ZAB_IMPCLOUD,     /* v196：云小鬼每 8 秒扔一只地刺小鬼 */
    /* ---- v198 第三批 ---------------------------------------------------- */
    /* v300：财主僵尸的周期抛币已撤掉，改成死亡掉落，见 battle.c::zombie_drop_loot()。 */
    ZAB_ALIEN,        /* 外星僵尸：每 3 秒镭射前方 3 格植物 80 伤 */
    ZAB_MAGNETRON,    /* 电磁拖车：每 10 秒把本行最近的正常高度植物拔走 */
    ZAB_SLEEPMAGE,    /* 安眠术士：射一发魔弹，然后原地睡 10 秒 */
    ZAB_EVOKER,       /* 唤魔使：每 10 秒召一只魔魂（场上最多 3 只） */
    ZAB_SOCCER,       /* 足球僵尸：出场 10 秒把自带足球放下（只放一次） */
} ZombieAbilityKind;

typedef struct {
    const char *name;
    float interval;
    int   kind;
} ZombieAbilityDef;

static const ZombieAbilityDef ZOMBIE_ABILITY_DEFS[] = {
    { "ZombieCaptain",   15.0f, ZAB_CAPTAIN },
    { "ZombieFarmer",    10.0f, ZAB_FARMER  },
    { "ZombieGuardMage", 10.0f, ZAB_GUARD   },
    /* 图鉴：「飞行，每 8 秒暂停行动、向下扔出一只地刺小鬼僵尸」。 */
    { "ZombieImpCloud",   8.0f, ZAB_IMPCLOUD },
    /* ---- v198 第三批（数值全部来自图鉴原文）---- */
    /* v300：ZombieFatGold（财主）原来每 3 秒抛一枚随机货币，等于无限刷钱，
     * 已改成「死亡时必掉一枚货币」，走 battle.c::zombie_drop_loot() 的专用
     * 掉落表，因此不在这张周期技能表里。 */
    /* 「每 3 秒对前方 3 格内的所有植物（低矮、飞行植物除外）造成 80 伤害」 */
    { "ZombieAlien",      3.0f, ZAB_ALIEN     },
    /* 「若本行有正常高度植物则暂停移动，每隔 10 秒对最靠近自己的那株发射磁力射线」 */
    { "ZombieMagnetron", 10.0f, ZAB_MAGNETRON },
    /* 「发射魔弹后会原地睡着、持续 10 秒后醒来，增加 1000 血量并加速行走」；
     * 施法间隔取 8 秒（睡 10 秒 + 醒着走 6 秒左右的循环，图鉴没给具体值）。 */
    { "ZombieSleepMage",  8.0f, ZAB_SLEEPMAGE },
    /* 「魔魂持续跟随召唤者」：这里做「每 10 秒补一只，场上最多 3 只」 */
    { "ZombieEvoker",    10.0f, ZAB_EVOKER    },
    /* 「出场时自带一个足球，出场 10 秒后将携带的足球原地放下」 */
    { "ZombieSoccer",    10.0f, ZAB_SOCCER    },
};
#define ZOMBIE_ABILITY_COUNT ((int)(sizeof(ZOMBIE_ABILITY_DEFS)/sizeof(ZOMBIE_ABILITY_DEFS[0])))

static const ZombieAbilityDef *zombie_ability_of(const char *name) {
    if (!name) return NULL;
    for (int i = 0; i < ZOMBIE_ABILITY_COUNT; ++i)
        if (!strcmp(ZOMBIE_ABILITY_DEFS[i].name, name)) return &ZOMBIE_ABILITY_DEFS[i];
    return NULL;
}

/* 首次施法延迟 = 一个完整周期（出场就走，不在屏幕外空放）。 */
float battle_zombie_ability_first_delay(const char *name) {
    const ZombieAbilityDef *d = zombie_ability_of(name);
    return d ? d->interval : 0.0f;
}

/* 农夫可召唤的植物僵尸（原作 spawnList 的近似集：关卡里真会出现的几种）。
 * 名字都必须在 TD_ZOMBIE_DEFS 里存在，否则 spawn_zombie 会退化成普通僵尸。 */
static const char *const ZFARMER_LIST[] = {
    "ZombieNormalPeaShooter", "ZombieNormalSunflower", "ZombieNormalWallnut",
    "ZombieNormalSnowPea",    "ZombieNormalChomper",   "ZombieNormalThreePeater",
};
#define ZFARMER_COUNT ((int)(sizeof(ZFARMER_LIST)/sizeof(ZFARMER_LIST[0])))

static void zability_spawn_at(const BattleZombieAbilityContext *ctx, Zombie *owner,
                              const char *name, int row, float x) {
    if (!ctx || !ctx->effects || !ctx->effects->plants ||
        !ctx->effects->plants->spawn_zombie) return;
    int t = ztype_by_name(name);
    if (t < 0) return;
    if (row < 0) row = 0;
    if (row >= ROWS) row = ROWS - 1;
    int slot = ctx->effects->plants->spawn_zombie(t, row, x);
    /* 阵营继承（被魅惑的船长放出来的船员也是友军）。 */
    if (slot >= 0 && slot < ZOMBIE_COUNT && owner && owner->hypno)
        zombie_hypnotize(&ctx->world->zombies[slot]);
}

/* 船长：本行 ±1 行 × 列 ±1.5 格随机，4 只。 */
static void zability_spawn_crew(const BattleZombieAbilityContext *ctx, Zombie *z) {
    static float rnd_state = 0.0f;
    for (int i = 0; i < 4; ++i) {
        /* 用确定性抖动而不是 rand()：同一帧生成 4 只不会挤在同一点。 */
        rnd_state += 0.61803399f + (float)i * 0.271f;
        if (rnd_state > 1.0f) rnd_state -= floorf(rnd_state);
        int r = z->row + ((i & 1) ? 1 : -1) * ((i >= 2) ? 1 : 0);
        float off = (rnd_state * 3.0f - 1.5f) * S(CELL_W);   /* ±1.5 格 */
        zability_spawn_at(ctx, z, "ZombieCrew", r, z->x + off);
    }
}

/* 农夫：随机一只植物僵尸，落在自己前方 1 格。 */
static void zability_spawn_plant_zombie(const BattleZombieAbilityContext *ctx, Zombie *z) {
    static int seq = 0;
    const char *name = ZFARMER_LIST[(seq++) % ZFARMER_COUNT];
    zability_spawn_at(ctx, z, name, z->row, z->x - S(CELL_W));
}

/* 守护术士：3x3 内除自己外的同阵营僵尸 +300 护盾（上限 900，可叠三次）。 */
#define ZGUARD_SHIELD_HP   300.0f
#define ZGUARD_SHIELD_CAP  900.0f
#define ZGUARD_RADIUS      1

static void zability_grant_shield(const BattleZombieAbilityContext *ctx, Zombie *z) {
    int zc = zombie_col(z->x);
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *t = &ctx->world->zombies[i];
        if (!t->used || t == z || t->dying) continue;
        if (t->hypno != z->hypno) continue;              /* 同阵营 */
        if (abs(t->row - z->row) > ZGUARD_RADIUS) continue;
        if (abs(zombie_col(t->x) - zc) > ZGUARD_RADIUS) continue;
        t->shield_hp += ZGUARD_SHIELD_HP;
        if (t->shield_hp > ZGUARD_SHIELD_CAP) t->shield_hp = ZGUARD_SHIELD_CAP;
    }
}


/* ---- v198 第三批：周期能力的公共动作 ----------------------------------
 * 三件事：打前方的植物、把植物整株拔走、按存档名找植物类型。
 * 都以「格」为单位、跳过飞行与低矮（GROUND/LOW）——图鉴对外星僵尸与电磁
 * 拖车都写了「低矮、飞行植物除外」。 */
static void zability_hit_plants_ahead(const BattleZombieAbilityContext *ctx, Zombie *z,
                                      int cells, float dmg) {
    int zc = zombie_col(z->x);
    for (int c = zc - cells; c <= zc; ++c) {
        if (c < 0 || c >= COLS) continue;
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *p = &ctx->world->plants[z->row][c][sl];
            if (!p->used) continue;
            if (p->floating || sl == TD_SLOT_AIR) continue;
            if (pb_plant_height(p->type) <= 1) continue;
            plant_apply_damage(ctx->world, p, dmg, PLANT_HURT_BULLET,
                               ctx->effects->plants);
        }
    }
}

/* 磁力射线：把本行离自己最近的「正常高度」植物整株拔走。
 * 原作 MagnetronPullEffect 是把植物吸离地面（不是打死），所以按
 * PLANT_DIE_REPLACE 销毁 —— 不跑亡语，与「被吸走」的语义一致。 */
static int zability_magnet_pull(const BattleZombieAbilityContext *ctx, Zombie *z) {
    int zc = zombie_col(z->x);
    if (zc >= COLS) zc = COLS - 1;
    for (int c = zc; c >= 0; --c) {
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *p = &ctx->world->plants[z->row][c][sl];
            if (!p->used) continue;
            if (p->floating || sl == TD_SLOT_AIR) continue;
            if (pb_plant_height(p->type) <= 1) continue;
            plant_destroy(ctx->world, p, PLANT_DIE_REPLACE, ctx->effects->plants);
            return 1;
        }
    }
    return 0;
}

static int zability_plant_type(const char *save_name) {
    for (int t = 1; t <= TD_PLANT_COUNT; ++t)
        if (!strcmp(pdef(t)->saveName, save_name)) return t;
    return -1;
}

/* 足球僵尸放下的球：借保龄球里最标准的一档（坚果保龄球），滚动参数
 * 走 pb_bowling() 的同一张表 —— 图鉴「按照保龄球的速度和移动方式滚动」。 */
static void zability_drop_soccer_ball(const BattleZombieAbilityContext *ctx, Zombie *z) {
    int t = zability_plant_type("PlantWallnutBowling");
    if (t < 0) return;
    int col = zombie_col(z->x);
    if (col < 0) col = 0;
    if (col >= COLS) col = COLS - 1;
    battle_world_spawn_bowling(ctx->world, t, z->row, col);
}

int battle_zombie_ability_tick(const BattleZombieAbilityContext *ctx, Zombie *z, float dt) {
    const ZombieAbilityDef *d = zombie_ability_of(zdef(z)->name);
    if (!d) return 0;
    if (z->dying) return 0;
    /* 硬控期间不计时（与 necro 同口径），也不吃这一帧的移动。 */
    if (z->freeze > 0.0f || z->butter_time > 0.0f || z->seal_t > 0.0f) return 0;
    z->ability_t -= dt;
    if (z->ability_t > 0.0f) return 0;
    z->ability_t = d->interval;

    switch (d->kind) {
    case ZAB_CAPTAIN:
        zability_spawn_crew(ctx, z);
        audio_sfx_play("BungeeScream");
        break;
    case ZAB_FARMER:
        zability_spawn_plant_zombie(ctx, z);
        audio_sfx_play("GraveBusterChomp");
        break;
    case ZAB_GUARD:
        zability_grant_shield(ctx, z);
        audio_sfx_play("ShieldHit");
        break;
    case ZAB_IMPCLOUD:
        zability_spawn_at(ctx, z, "ZombieImpDiggerSpike", z->row,
                          z->x - S(CELL_W * 0.35f));
        audio_sfx_play("Imp");
        break;
    case ZAB_ALIEN:
        /* 「每 3 秒对前方 3 格内的所有植物（低矮、飞行植物除外）造成 80 伤害」 */
        zability_hit_plants_ahead(ctx, z, 3, 80.0f);
        audio_sfx_play("Magnet");
        break;
    case ZAB_MAGNETRON:
        zability_magnet_pull(ctx, z);
        audio_sfx_play("Magnet");
        break;
    case ZAB_SLEEPMAGE:
        /* 魔弹：打前方 2 格 60 伤，然后原地睡 10 秒（醒来 +1000 血由
         * zombie_special_tick 的 sleep_t 归零分支处理）。 */
        zability_hit_plants_ahead(ctx, z, 2, 60.0f);
        z->sleep_t = 10.0f;
        break;
    case ZAB_EVOKER: {
        /* 「魔魂持续跟随召唤者」：这里做「补到 3 只为止」，每 10 秒一次。 */
        int souls = 0;
        for (int i = 0; i < ZOMBIE_COUNT; ++i) {
            const Zombie *o = &ctx->world->zombies[i];
            if (o->used && !strcmp(zdef(o)->name, "ZombieMagicSoul")) ++souls;
        }
        if (souls < 3)
            zability_spawn_at(ctx, z, "ZombieMagicSoul", z->row, z->x + S(28.0f));
        break;
    }
    case ZAB_SOCCER:
        /* 「出场 10 秒后将携带的足球原地放下」—— 只放一次。 */
        if (!z->ability_done) {
            zability_drop_soccer_ball(ctx, z);
            z->ability_done = 1;
        }
        break;
    default:
        break;
    }
    /* 施法那一帧站住（原作是独立的 Cast 状态，至少占一帧）。 */
    z->eating = 0;
    z->attacking = 0;
    return 1;
}

