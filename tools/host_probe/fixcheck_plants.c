/* 单株行为验收探针（host）
 *
 * 用途：改一株植物的机制后，用固定场景跑一遍，输出可核对的事实数字，
 *       供 tools/pvztool/tests/check_plant_mechanics.py 断言。
 *
 * 与 plants_probe.c 的区别：那个是「新旧实现逐字节差分」，任何有意的
 * 行为变更都会让它变红；这个是「指定场景 → 指定期望」，用来确认
 * 单株改动确实生效。
 *
 * 用法（由 python 运行器调用）：
 *   fixcheck field                      列出全部植物的爆炸/开火解算结果
 *   fixcheck field <saveName>           只列一株
 *   fixcheck scene <saveName> <col> <rows…>  植物种在 (2,2)，僵尸站在给定列的给定行
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "battle_plants.h"
#include "battle_projectiles.h"
#include "battle_world.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "battle_common.h"     /* card_cost_after_discount（v76 降费） */
#include "plant_behavior.h"    /* pb_explode_fuse（Relife 引信） */
#include "battle_projectile_change.h"  /* v79 点燃（任意角 / 冰豌豆退化） */
#include "battle_plant_life.h"         /* plant_destroy 原型（v111 收口） */
#include "challenge_wave.h"           /* challenge_zombie_card */
#include "lookstar_rules.h"           /* lookstar_level / complete */
#include "orig/td_zombie.h"
#include "orig/td_plant.h"

/* GRID_X / battle_grid_cols() 在真机上由 battle.c 提供；v161 起 COLS 也从
 * 宏改成了运行时函数（普通 9 / Big 11 / SuperBig 27），host 探针必须自带
 * 这两个符号，否则链接直接断在 cell_cx() 上。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, GRID_X = 260.0f,
      CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;
int battle_grid_cols(void) { return 9; }
int battle_map_row_count(const TowerDefenseLevelConfig *lv) { (void)lv; return 5; }
Game g;
static Game *active = &g;
static unsigned int rng = 1;

unsigned int rnd(void) { rng = rng * 1103515245u + 12345u; return (rng >> 16) & 0x7fff; }
float rndf(float a, float b) { return a + (b - a) * (float)(rnd() % 1000) / 1000.0f; }
/* 探针僵尸血量。默认 1000，用环境变量 PROBE_ZHP 覆盖 ——
 * 验证「爆炸后魅惑幸存者」这类机制时必须让僵尸扛得住那一发
 * （魅惑毁灭菇 1800 伤），否则永远看不到倒戈。 */
static float z_probe_hp = 1000.0f;
void damage_zombie(Zombie *z, float d) { if (z->used && d > 0) { z->hp -= d; if (z->hp <= 0) z->dying = 1; } }
void damage_zombie_body(Zombie *z, float d) { damage_zombie(z, d); }
int spawn_zombie(int type, int row, float x) {
    for (int i = 0; i < ZOMBIE_COUNT; i++) if (!active->zombies[i].used) {
        Zombie *z = &active->zombies[i];
        if (!battle_zombie_begin_lifetime(z, &active->zombie_sequence)) return -1;
        z->type = type; z->row = row; z->x = x; z->hp = z->max_hp = z_probe_hp;
        return i;
    }
    return -1;
}
void spawn_sun(float x, float y, int value) { battle_world_spawn_sun(active, x, y, value); }
/* battle_plants.c 的亡语接替 / 魔术豆复原会回调它；本探针不验证这两条，
 * 只给空桩让链接通过。 */
void battle_actions_preplant(Game *w, int type, int r, int c) {
    (void)w; (void)type; (void)r; (void)c;
}
/* 音频与销毁：本探针不验证这两块，空桩即可（--gc-sections 也砍不掉，
 * 因为 battle_plants.c 的亡语 / 爆裂路径引用了它们）。 */
void audio_sfx_play(const char *name) { (void)name; }
void audio_sfx_play_pick(const char *base, int count) { (void)base; (void)count; }
const char *audio_sfx_explode_for(const char *plant, int fire_method) {
    (void)plant; (void)fire_method; return "ExplodeCherrybomb";
}
void plant_destroy(Game *w, Plant *p, PlantDeathCause cause,
                   const BattlePlantEffects *fx) {
    (void)w; (void)cause; (void)fx;
    if (p) { p->used = 0; p->hp = 0.0f; }
}
/* 壳绑定 / 挑战卡 / 观星规则 / 阳光落点：都不在本探针的验证范围内，
 * 只需让 battle_plants.c 与 battle_world.c 能链接。 */
void plant_shield_bind_cell(Game *w, int r, int c) { (void)w; (void)r; (void)c; }
const ChallengeZombieCard *challenge_zombie_card(const char *name) { (void)name; return 0; }
int battle_map_sun_fall(const TowerDefenseLevelConfig *lv) { (void)lv; return 0; }
const LookStarLevel *lookstar_level(const char *name) { (void)name; return 0; }
int lookstar_complete(const Game *w, const LookStarLevel *cfg) { (void)w; (void)cfg; return 0; }
float zombie_sprite_world_h(int type) { (void)type; return 166.0f; }

/* 子弹命中回调（对齐 battle.c 的普通弹行为：结算伤害后消失） */
static void bullet_hit(Bullet *b, Zombie *z) {
    if (!b || !z) return;
    /* 与 battle_damage.c 的命中回调同口径：冰冻弹命中挂 freeze-slow。
     * 不补这一句，探针里「寒冰加农炮的炮弹到底冻不冻得住」就永远看不见。 */
    if (b->frozen && !z->air) z->slow = FREEZE_SLOW_SEC;
    damage_zombie(z, b->dmg);
    b->used = 0;
}
static void bullet_damage(Zombie *z, float amount) { damage_zombie(z, amount); }
static void bullet_damage_body(Zombie *z, float amount) { damage_zombie_body(z, amount); }

static int type_by_name(const char *n) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i].saveName, n)) return i + 1;
    return 0;
}

static const char *exp_name(int m) {
    switch (m) { case 0: return "RANGE"; case 1: return "LINE"; case 2: return "ROW";
                 case 3: return "CROSS"; case 4: return "SLASH"; case 5: return "BURST"; }
    return "?";
}

static void dump_field(int t) {
    PbExplode ex, dx;
    int live = pb_explode(t, &ex);
    int dead = pb_death_explode(t, &dx);
    printf("FIELD\t%s\ttype=%d\tlive=%d\tdeath=%d", TD_PLANTS[t - 1].saveName, t, live, dead);
    if (live) printf("\tlmethod=%s\tlrx=%.2f\tlry=%.2f\tlhurt=%.0f", exp_name(ex.method), ex.rangeX, ex.rangeY, ex.hurt);
    if (dead) printf("\tdmethod=%s\tdrx=%.2f\tdry=%.2f\tdhurt=%.0f", exp_name(dx.method), dx.rangeX, dx.rangeY, dx.hurt);
    printf("\n");
}

static void run_scene(const char *name, int zcol, int *rows, int nrows, int ticks) {
    int t = type_by_name(name);
    if (!t) { printf("ERR\tunknown plant %s\n", name); return; }
    memset(&g, 0, sizeof g);
    g.rows = 5;
    g.zombie_sequence = 128;
    Plant *p = &g.plants[2][2][0];
    p->used = 1; p->type = t; p->row = 2; p->col = 2;
    p->hp = p->max_hp = 300; p->armed = 1;
    float before[MAX_ROWS] = {0};
    for (int i = 0; i < nrows; i++) {
        int r = rows[i];
        if (r < 0 || r >= ROWS) continue;
        int idx = spawn_zombie(1, r, cell_cx(zcol));
        (void)idx;
        (void)before;
    }
    printf("SCENE\t%s\ttype=%d\tplanted=1\n", name, t);
    /* 步长必须小：子弹 300px/s，0.1s 一步就是 30px，
     * 超过 20px 的命中半径会直接穿过僵尸（隧穿），
     * 结论会误报成「子弹没伤害」。取 20ms = 6px/步。 */
    const float SIM_DT = 0.02f;
    int maxb = 0;
    for (int tick = 0; tick < ticks; tick++) {
        const BattlePlantEffects fx = { rnd, rndf, damage_zombie, damage_zombie_body, spawn_zombie };
        battle_plants_update(&g, SIM_DT, &fx);
        /* 子弹推进：不跑这一步，子弹会停在出生点，测出来永远是 0 伤害 */
        {
            /* 第 7 项 pea_bomb（v163）留给旧场景：不为 0 的话非豌豆炮弹也会喷散射 */
            const BattleProjectileEffects pe = { bullet_hit, bullet_damage, bullet_damage_body,
                                                 0, 0, 0, 0, 0 };
            battle_projectiles_update(battle_projectile_world(g.bullets, g.zombies), SIM_DT, &pe);
        }
        int nb = 0;
        for (int i = 0; i < BULLET_COUNT; i++) if (g.bullets[i].used) nb++;
        if (nb > maxb) maxb = nb;
    }
    printf("MAXBULLETS\t%d\n", maxb);
    for (int r = 0; r < ROWS; r++) {
        float dmg = 0; int cnt = 0;
        for (int i = 0; i < ZOMBIE_COUNT; i++)
            if (g.zombies[i].used && g.zombies[i].row == r) { dmg += 1000.0f - g.zombies[i].hp; cnt++; }
        printf("ROW\t%d\tzombies=%d\tdamage=%.0f\n", r, cnt, dmg);
    }
    printf("PLANT_USED\t%d\n", g.plants[2][2][0].used);
    /* 状态位统计：验证「冻结全场 / 魅惑 / 减速」这类附带效果。
     * 追加在新行，不影响已有断言（按前缀取值的解析器只找各自的 KEY）。 */
    {
        int frozen = 0, hypno = 0, slowed = 0;
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            const Zombie *z = &g.zombies[i];
            if (!z->used) continue;
            if (z->freeze > 0.0f) frozen++;
            if (z->hypno) hypno++;
            if (z->slow > 0.0f) slowed++;
        }
        printf("STATUS\tfrozen=%d\thypno=%d\tslowed=%d\n", frozen, hypno, slowed);
    }
}

/* 成长验收：种下后跑 secs 秒（无僵尸），打印最后一颗阳光的面值、
 * 是否已成长、当前最大生命。 */
static void run_grow(const char *name, float secs) {
    int t = type_by_name(name);
    if (!t) { printf("ERR\tunknown plant %s\n", name); return; }
    memset(&g, 0, sizeof g);
    /* 必须显式给行数：ROWS 是宏 `#define ROWS g.rows`，
     * memset 之后是 0，整个植物更新循环一次都不跑，
     * 输出恒为 grown=0 / suns=0（这个坑把 grow 模式废掉了很久）。 */
    g.rows = 5;
    g.zombie_sequence = 128;
    Plant *p = &g.plants[2][2][0];
    p->used = 1; p->type = t; p->row = 2; p->col = 2;
    p->hp = p->max_hp = 300; p->armed = 1;
    int tick = 0;
    for (float el = 0.0f; el < secs; el += 1.0f, tick++) {
        const BattlePlantEffects fx = { rnd, rndf, damage_zombie, damage_zombie_body, spawn_zombie };
        battle_plants_update(&g, 1.0f, &fx);
    }
    int last = -1, nsun = 0, npacket = 0, ncoin = 0, sun_total = 0;
    for (int i = 0; i < SUN_POOL_MAX; i++)
        if (g.suns[i].used) { last = g.suns[i].value; nsun++; sun_total += g.suns[i].value; }
    for (int i = 0; i < PACKET_POOL_MAX; i++) if (g.packets[i].used) npacket++;
    for (int i = 0; i < COIN_POOL_MAX; i++) if (g.coins[i].used) ncoin++;
    Plant *q = &g.plants[2][2][0];
    printf("GROW\t%s\ttype=%d\tticks=%d\tgrown=%d\tmax_hp=%.0f\tsuns=%d\tsun_total=%d\tlast_sun=%d\tpackets=%d\tcoins=%d\n",
           name, t, tick, q->grown, q->max_hp, nsun, sun_total, last, npacket, ncoin);
}

/* v76 生命重塑者：同格再放一株向日葵，跑完引信后检查
 * 「同格植物被移除 + 按 cost 吐等额阳光」。 */
static void run_relife(float secs) {
    int t = type_by_name("PlantRelife");
    int t2 = type_by_name("PlantPeaShooterSingle");  /* cost=100，不产阳光 */
    if (!t || !t2) { printf("ERR\tmissing Relife/PeaShooterSingle\n"); return; }
    memset(&g, 0, sizeof g);
    g.rows = 5;
    g.zombie_sequence = 128;
    Plant *p = &g.plants[2][2][0];
    p->used = 1; p->type = t; p->hp = p->max_hp = 300; p->armed = 1;
    p->explode_timer = pb_explode_fuse(t);   /* 种植时由 battle_actions 设置 */
    Plant *q = &g.plants[2][2][1];
    q->used = 1; q->type = t2; q->hp = q->max_hp = 300;
    for (float el = 0.0f; el < secs; el += 0.02f) {
        const BattlePlantEffects fx = { rnd, rndf, damage_zombie, damage_zombie_body, spawn_zombie };
        battle_plants_update(&g, 0.02f, &fx);
    }
    int nsun = 0, total = 0;
    for (int i = 0; i < SUN_POOL_MAX; i++) if (g.suns[i].used) { nsun++; total += g.suns[i].value; }
    printf("RELIFE\tfuse=%.3f\tsuns=%d\tsun_total=%d\tself_used=%d\tneighbor_used=%d\n",
           pb_explode_fuse(t), nsun, total, p->used, q->used);
}

/* 射击解算：确认这株到底会不会开火、间隔多少。 */
static void dump_shot(int t) {
    PbShot sh;
    memset(&sh, 0, sizeof sh);
    int ok = pb_shot(t, &sh);
    float iv = pb_fire_interval(t, 0.0f);
    printf("SHOT\t%s\ttype=%d\tok=%d\tinterval=%.2f\tprojectile=%d\tdamage=%.0f\tspeed=%.0f\ttrack=%d\tlob=%d\n",
           TD_PLANTS[t - 1].saveName, t, ok, iv, TD_PLANTS[t - 1].projectile,
           TD_PLANTS[t - 1].projectileDamage, sh.speed, sh.track, sh.lob);
}

/* ---- v79：两格占位（extendGrid）---------------------------------------- */
static int ptype_by_name(const char *n) {
    for (int i = 1; i < TD_PROJECTILE_COUNT; ++i)
        if (!strcmp(TD_PROJECTILES[i].name, n)) return i;
    return 0;
}

static void run_span(void) {
    static const char *names[] = {
        "PlantDoomCobCannon", "PlantIceCobCannon", "PlantPeaCannon",
        "PlantHotDog", "PlantPumpkinCannon", "PlantPeaShooterSingle"
    };
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        int t = type_by_name(names[i]);
        int sp = t ? pb_plant_col_span(t) : 1;
        printf("SPAN\t%s\tspan=%d\tback=%d\tcx=%.1f\tmuzzle_r=%.1f\tmuzzle_l=%.1f\n",
               names[i], sp, t ? pb_can_shoot_back(t) : 0, grid_plant_cx(4, sp),
               grid_plant_muzzle_x(4, sp, 1), grid_plant_muzzle_x(4, sp, -1));
    }
    /* 占位解析：(2,3) 种一株两格炮 -> (2,4) 是它的右半格 */
    memset(&g, 0, sizeof(g));
    g.rows = 5;
    int t = type_by_name("PlantDoomCobCannon");
    g.plants[2][3][TD_SLOT_GROUND].used = 1;
    g.plants[2][3][TD_SLOT_GROUND].type = t;
    printf("OCC\tc3_ext=%d\tc4_ext=%d\tc5_ext=%d\tat_c4=%d\tat_c3=%d\n",
           grid_extended_into(&g, 2, 3), grid_extended_into(&g, 2, 4),
           grid_extended_into(&g, 2, 5),
           grid_plant_at(&g, 2, 4, TD_SLOT_GROUND) != NULL,
           grid_plant_at(&g, 2, 3, TD_SLOT_GROUND) != NULL);
}

/* ---- v79：火焰南瓜点燃所有豌豆 + 冰豌豆退化 ------------------------------ */
static void run_ignite(void) {
    memset(&g, 0, sizeof(g));
    g.rows = 5;
    int fire = type_by_name("PlantPumpkinFire");
    if (!fire) { printf("ERR\tno PlantPumpkinFire in TD_PLANTS\n"); return; }
    g.plants[2][4][TD_SLOT_SURROUND].used = 1;
    g.plants[2][4][TD_SLOT_SURROUND].type = fire;
    float cx = grid_plant_cx(4, 1), cy = cell_shot_y(2);
    int pea = ptype_by_name("Pea"), snow = ptype_by_name("SnowPea");
    int cob = ptype_by_name("CabbageCob");

    Bullet *b = &g.bullets[0];   /* 普通直线豌豆 */
    memset(b, 0, sizeof(*b));
    b->used = 1; b->row = 2; b->x = cx; b->y = cy; b->ptype = pea;
    b->dmg = 20; b->vx = 200; b->dir = 1;
    Bullet *a = &g.bullets[1];   /* 任意角豌豆：发射行是 1，实际飞在第 2 行 */
    memset(a, 0, sizeof(*a));
    a->used = 1; a->row = 1; a->x = cx; a->y = cy; a->ptype = pea;
    a->dmg = 20; a->angle = 1; a->vx = 150; a->vy = 40; a->dir = 1;
    Bullet *s = &g.bullets[2];   /* 寒冰豌豆 */
    memset(s, 0, sizeof(*s));
    s->used = 1; s->row = 2; s->x = cx; s->y = cy; s->ptype = snow;
    s->dmg = 20; s->frozen = 1; s->vx = 200; s->dir = 1;
    Bullet *k = &g.bullets[3];   /* 加农炮玉米弹：不在白名单，不该被换 */
    memset(k, 0, sizeof(*k));
    k->used = 1; k->row = 2; k->x = cx; k->y = cy; k->ptype = cob;
    k->dmg = 1800; k->aoe = 1; k->vx = 200; k->dir = 1;

    battle_projectile_change_update(&g);
    printf("IGNITE\tframe=1\tstraight=%s(%.0f)\tangle=%s(%.0f)\t"
           "snow=%s(%.0f,frozen=%d)\tcob=%s(%.0f)\n",
           TD_PROJECTILES[b->ptype].name, b->dmg,
           TD_PROJECTILES[a->ptype].name, a->dmg,
           TD_PROJECTILES[s->ptype].name, s->dmg, s->frozen,
           TD_PROJECTILES[k->ptype].name, k->dmg);
    /* 第二帧弹丸仍在触发框里：旧实现会在这里把退化后的 Pea 再点成 FirePea */
    battle_projectile_change_update(&g);
    printf("IGNITE\tframe=2\tsnow=%s(%.0f,frozen=%d)\tstraight=%s\n",
           TD_PROJECTILES[s->ptype].name, s->dmg, s->frozen,
           TD_PROJECTILES[b->ptype].name);
    for (int i = 0; i < 20; ++i) battle_projectile_change_update(&g);
    printf("IGNITE\tframe=22\tsnow=%s(%.0f,frozen=%d)\tcd=%d\n",
           TD_PROJECTILES[s->ptype].name, s->dmg, s->frozen, s->pc_cd[0]);
}

/* v90：原作（PvZ1）植物接入核对 —— 交接文档 §6 建议的 orig 模式。
 * 输出全部植物的数值与组件机制标志，由 python 侧按
 * work/original_plants.json 的 59 株名单过滤断言（见
 * tools/pvztool/tests/test_original_plants_v90.py）。
 * 这里刻意不读 JSON：host 探针保持零外部数据依赖，名单留给测试侧；
 * 这样在编译机上 `fixcheck orig` 的输出可直接对照 .res 数值。 */
static void run_orig(void) {
    printf("ORIG_COUNT\t%d\n", TD_PLANT_COUNT);
    for (int t = 1; t <= TD_PLANT_COUNT; t++) {
        const TowerDefensePlantRow *d = &TD_PLANTS[t - 1];
        printf("ORIG\t%s\ttype=%d\tcost=%d\tcd=%.1f\thp=%.0f\t"
               "chomp=%d\tblower=%d\tgrave=%d\thypno=%d\tfreeze=%d\t"
               "magnet=%d\tgarlic=%d\tcannon=%d\tshooter=%d\tmine=%d\tspike=%d\n",
               d->saveName, t, d->cost, d->packetCooldown, d->hitpoints,
               pb_is_chomper(t), pb_is_blower(t), pb_is_gravebuster(t),
               pb_is_hypno(t), pb_is_freezer(t), pb_is_magnet(t),
               pb_is_garlic_repeller(t), pb_is_cannon(t),
               pb_is_shooter(t), pb_is_potato_mine(t), pb_is_spike(t));
    }
}


/* ---- v163：豌豆大炮 -----------------------------------------------------
 * 验证三件事（都直接跑真函数，不靠推理）：
 *   1) 首装填：种下时 act_timer = restTime - firstRestTime，即 3 秒可开炮；
 *   2) 弹种：发出来的炮弹叫 PeaCobCannonCob、pea_bomb=1、aoe=1（3x3）；
 *   3) 落点：窗口内 3 只各吃 1800，窗口外两只不动；随后喷 10 波 x 36 向
 *      普通豌豆（每发 20 伤、速度 200~800）。
 * 用法： fixcheck peacannon
 */
#include <math.h>

static int s_pea_waves = 0;
static float s_pea_dmg_seen = 0.0f;

static void pea_bomb_probe(const Bullet *b) {
    /* 真机里这一步在 battle.c::projectile_pea_bomb 里做，探针不链接
     * battle.c，所以在这里照抄同一句调用，才算真的「落点散射」。 */
    battle_plants_pea_bomb(&g, b->x, b->target_y, b->target_row);
    s_pea_waves++;
    s_pea_dmg_seen = b->dmg;
}

static void run_pea_cannon(void) {
    memset(&g, 0, sizeof g);
    g.rows = 5;
    g.zombie_sequence = 128;
    int t = type_by_name("PlantPeaCannon");
    if (!t) { printf("ERR\tno PlantPeaCannon\n"); return; }
    Plant *p = &g.plants[2][1][TD_SLOT_GROUND];
    p->used = 1; p->type = t; p->row = 2; p->col = 1;
    p->hp = p->max_hp = 4000; p->armed = 1;
    p->act_timer = pb_cannon_initial_charge(t);

    float rest = pb_cannon_reload(t);
    printf("INIT\ttype=%d\trest=%.1f\tact=%.1f\twait=%.1f\tready=%d\n",
           t, rest, p->act_timer, rest - p->act_timer,
           battle_cannon_ready(&g, 2, 1, TD_SLOT_GROUND));
    /* 差一点没满 -> 不能开炮；一满 -> 能开炮。配合上面的 wait=3.0，
     * 证明「3 秒」这条线真的生效，而不是种下即可打或要等满 30 秒。 */
    p->act_timer = rest - 0.01f;
    int not_yet = battle_cannon_ready(&g, 2, 1, TD_SLOT_GROUND);
    p->act_timer = rest + 0.01f;
    int now_ok = battle_cannon_ready(&g, 2, 1, TD_SLOT_GROUND);
    printf("FIRSTREADY\tnot_yet=%d\tyes=%d\n", not_yet, now_ok);

    /* 装填满 -> 打 (2,4) */
    p->act_timer = rest;
    int fired = battle_plants_cannon_fire(&g, 2, 1, TD_SLOT_GROUND, 2, 4);
    const BattlePlantEffects fx = { rnd, rndf, damage_zombie, damage_zombie_body, spawn_zombie };
    int shell = -1;
    for (int step = 0; step < 300 && shell < 0; step++) {
        for (int i = 0; i < BULLET_COUNT; i++)
            if (g.bullets[i].used && g.bullets[i].lob) { shell = i; break; }
        if (shell < 0) battle_plants_update(&g, 0.02f, &fx);  /* 动画事件延迟发弹 */
    }
    if (shell < 0) { printf("ERR\tno shell spawned (fired=%d)\n", fired); return; }
    const Bullet *b0 = &g.bullets[shell];
    printf("SHELL\tfired=%d\tname=%s\tdmg=%.0f\taoe=%d\tpea_bomb=%d\ttrow=%d\n",
           fired, TD_PROJECTILES[b0->ptype].name, b0->dmg, b0->aoe, b0->pea_bomb,
           b0->target_row);

    /* 3x3 窗口：target=(2,4) -> rows 1..3 / cols 3..5 */
    static const struct { int row, col; const char *tag; } zs[] = {
        { 2, 4, "center" }, { 3, 5, "corner" }, { 1, 3, "corner2" },
        { 0, 4, "row_out" }, { 2, 2, "col_out" },
    };
    int idx[5];
    for (int i = 0; i < 5; i++) {
        idx[i] = spawn_zombie(1, zs[i].row, cell_cx(zs[i].col));
        Zombie *z = battle_zombie_resolve(g.zombies, (ZombieHandle){ (uint32_t)(idx[i] + 1), 1 });
        if (!z) z = &g.zombies[idx[i]];
        z->hp = z->max_hp = 5000.0f;
    }

    s_pea_waves = 0;
    const BattleProjectileEffects pe = { bullet_hit, bullet_damage, bullet_damage_body,
                                         0, 0, damage_zombie, pea_bomb_probe, 0 };
    int landed = 0;
    for (int step = 0; step < 400 && !landed; step++) {
        battle_projectiles_update(battle_projectile_world(g.bullets, g.zombies), 0.02f, &pe);
        if (!g.bullets[shell].used) landed = 1;
    }
    printf("LAND\tlanded=%d\tshell_bombs=%d\n", landed, s_pea_waves);
    for (int i = 0; i < 5; i++) {
        float dmg = 5000.0f - g.zombies[idx[i]].hp;
        printf("LZ\t%s\tdmg=%.0f\n", zs[i].tag, dmg);
    }

    /* 豌豆炸弹：数一下第一帧生成多少颗、速度区间、角度覆盖 */
    int peas = 0;
    float pea_dmg = 0.0f;
    float sp_lo = 1e9f, sp_hi = -1e9f;
    int ang_min = 999, ang_max = -999;
    int pea_idx = 0;
    for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
        if (!strcmp(TD_PROJECTILES[i].name, "Pea")) pea_idx = i;
    for (int i = 0; i < BULLET_COUNT; i++) {
        const Bullet *b = &g.bullets[i];
        if (!b->used || b->ptype != pea_idx) continue;
        peas++;
        pea_dmg = b->dmg;
        float sp = sqrtf(b->vx * b->vx + b->vy * b->vy);
        if (sp < sp_lo) sp_lo = sp;
        if (sp > sp_hi) sp_hi = sp;
        int ang = (int)lroundf(atan2f(b->vy, b->vx) * 57.29578f);
        if (ang < 0) ang += 360;
        if (ang < ang_min) ang_min = ang;
        if (ang > ang_max) ang_max = ang;
    }
    printf("PEAS\tcount=%d\tair_hit=%d\tdmg=%.0f\tshell_dmg=%.0f\n", peas,
           peas ? g.bullets[0].air_hit : -1, pea_dmg, s_pea_dmg_seen);
    printf("SPEED\tlo=%.0f\thi=%.0f\tang_min=%d\tang_max=%d\n", sp_lo, sp_hi, ang_min, ang_max);
}

/* v164：7 门手动炮的逐株参数（弹种索引 / 装填 / 伤害 / 落点半径 / 附加效果）。
 * 用 fixcheck cannons 跑，输出可直接和 s_cannon_specs 的注释对照。 */
static void run_cannons(void) {
    static const char *names[] = {
        "PlantCobCannon", "PlantIceCobCannon", "PlantDoomCobCannon",
        "PlantPumpkinCannon", "PlantGarCobCannon", "PlantPotatoCobCannon",
        "PlantPeaCannon",
    };
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        int t = type_by_name(names[i]);
        if (!t) { printf("ERR\t%s not in TD_PLANTS\n", names[i]); continue; }
        PbCannonSpec sp;
        int ok = pb_cannon_spec(t, &sp);
        int ptype = 0;
        if (ok) {
            for (int k = 1; k < TD_PROJECTILE_COUNT; k++)
                if (!strcmp(TD_PROJECTILES[k].name, sp.shell)) { ptype = k; break; }
        }
        printf("SPEC\t%-20s ok=%d\tshell=%-20s ptype=%2d\trest=%4.1f\tdmg=%5.0f\taoe=%d\tland=%d\tcharge=%4.1f\tis_cannon=%d\n",
               names[i], ok, ok ? sp.shell : "-", ptype,
               ok ? sp.reload : -1.0f, ok ? sp.dmg : -1.0f, ok ? sp.aoe : -1,
               ok ? sp.land : -1, pb_cannon_initial_charge(t), pb_is_cannon(t));
    }
}

/* v165：跨行瞄准的弹道诊断。用户报「豌豆炮直接在种植位置爆炸」。
 * 打印每行的地面 y、炮口 y、以及炮弹创建瞬间是否已经满足落地判定
 * (b->y >= b->target_y)。若成立，update_lob 第一帧就会判落地 ——
 * 炮弹还没飞出去就在炮口炸了。 */
static void run_cannon_aim(void) {
    int t = type_by_name("PlantPeaCannon");
    if (!t) { printf("ERR no PlantPeaCannon\n"); return; }
    printf("ROWY\t");
    for (int r = 0; r < 5; r++) printf("r%d=%.0f ", r, cell_shot_y(r));
    printf("\n");
    static const int targets[] = { 4, 2, 1, 0 };
    for (unsigned k = 0; k < sizeof(targets) / sizeof(targets[0]); k++) {
        int trow = targets[k];
        memset(&g, 0, sizeof g);
        g.rows = 5;
        g.zombie_sequence = 128;
        Plant *p = &g.plants[2][1][TD_SLOT_GROUND];
        p->used = 1; p->type = t; p->row = 2; p->col = 1;
        p->hp = p->max_hp = 4000; p->armed = 1;
        p->act_timer = pb_cannon_reload(t) + 1.0f;
        const BattlePlantEffects fx = { rnd, rndf, damage_zombie, damage_zombie_body, spawn_zombie };
        int fired = battle_plants_cannon_fire(&g, 2, 1, TD_SLOT_GROUND, trow, 5);
        float sy = 0.0f, ty = 0.0f, vy0 = 0.0f, vx0 = 0.0f, x0 = 0.0f;
        int idx = -1;
        for (int step = 0; step < 300 && idx < 0; step++) {
            for (int i = 0; i < BULLET_COUNT; i++)
                if (g.bullets[i].used && g.bullets[i].lob) { idx = i; break; }
            if (idx < 0) battle_plants_update(&g, 0.02f, &fx);
        }
        if (idx < 0) { printf("AIM\ttrow=%d\tNO-SHELL\n", trow); continue; }
        const Bullet *b = &g.bullets[idx];
        sy = b->y; ty = b->target_y; vy0 = b->vy; vx0 = b->vx; x0 = b->x;
        float tx0 = b->target_x;
        /* 真跑一遍弹道：落地后弹体会被回收（used=0），用最后一帧的位置
         * 判断"炸在炮口"还是"炸在目标格"。 */
        const BattleProjectileEffects pe = { bullet_hit, bullet_damage, bullet_damage_body,
                                             0, 0, damage_zombie, 0, 0 };
        float lx = x0, ly = sy;
        int steps = 0;
        while (g.bullets[idx].used && steps < 600) {
            battle_projectiles_update(battle_projectile_world(g.bullets, g.zombies), 0.02f, &pe);
            /* 落地帧 used 会被清零，但坐标仍然留在槽里 —— 必须无条件记录，
             * 否则读到的是"落地前一步"的位置，看不出插值修正有没有生效。 */
            lx = g.bullets[idx].x; ly = g.bullets[idx].y;
            steps++;
        }
        printf("AIM\ttrow=%d\tfired=%d\tair=%.2fs\tstart_y=%.1f\ttarget_y=%.1f\tstart>=target=%d\tvy0=%.1f\tx0=%.1f\ttx=%.1f\tland_x=%.1f\terr=%.1f\tcol0=%d\tcolL=%d\n",
               trow, fired, steps * 0.02f, sy, ty, sy >= ty, vy0, x0, tx0, lx, lx - tx0,
               zombie_grid_col(x0), zombie_grid_col(lx));
    }
}

int main(int argc, char **argv) {
    g.rows = 5;
    if (getenv("PROBE_ZHP")) z_probe_hp = (float)atof(getenv("PROBE_ZHP"));
    /* aux <name>：打印单株的「附带效果」判定，验证 v72 那三条
     * （爆炸魅惑 / 跳砸冻结 / 冰冻炮弹）挂到了正确的植物上。 */
    /* v79 两格占位 + 点燃：固定场景，输出可断言的事实数字 */
    if (!strcmp(argv[1], "span"))   { run_span();   return 0; }
    if (!strcmp(argv[1], "peacannon")) { run_pea_cannon(); return 0; }
    if (!strcmp(argv[1], "cannons")) { run_cannons(); return 0; }
    if (!strcmp(argv[1], "cannonaim")) { run_cannon_aim(); return 0; }
    if (!strcmp(argv[1], "ignite")) { run_ignite(); return 0; }
    if (!strcmp(argv[1], "orig"))   { run_orig();   return 0; }
    if (argc >= 3 && !strcmp(argv[1], "aux")) {
        int t = type_by_name(argv[2]);
        if (!t) { printf("ERR\tunknown %s\n", argv[2]); return 2; }
        PbCannonSpec sp;
        int has_spec = pb_cannon_spec(t, &sp);
        printf("AUX\t%s\thypno=%d\tice_squash=%d\tcannon_land=%d\n",
               argv[2], pb_explode_hypno(t), pb_is_ice_squash(t),
               has_spec ? sp.land : -1);
        return 0;
    }
    /* v76 全息卡牌投影降费：把纯计算函数直接拿来核对叠加/钻石卡/下限 */
    if (!strcmp(argv[1], "cost")) {
        printf("COST\tbase=100\tn0=%d\tn1=%d\tn2=%d\tn5=%d\tdiamond_n2=%d\tfree=%d\n",
               card_cost_after_discount(100, 0, 0),
               card_cost_after_discount(100, 1, 0),
               card_cost_after_discount(100, 2, 0),
               card_cost_after_discount(100, 5, 0),
               card_cost_after_discount(100, 2, 1),
               card_cost_after_discount(0, 1, 0));
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "relife")) { run_relife((float)atof(argv[2])); return 0; }
    if (argc >= 3 && !strcmp(argv[1], "shot")) {
        int t = type_by_name(argv[2]);
        if (!t) { printf("ERR\tunknown %s\n", argv[2]); return 2; }
        dump_shot(t); return 0;
    }
    if (argc >= 4 && !strcmp(argv[1], "grow")) { run_grow(argv[2], (float)atof(argv[3])); return 0; }
    if (argc < 2) { fprintf(stderr, "usage: fixcheck field [name] | scene <name> <rows..>\n"); return 2; }
    if (!strcmp(argv[1], "field")) {
        if (argc >= 3) { int t = type_by_name(argv[2]); if (!t) { printf("ERR\tunknown %s\n", argv[2]); return 2; } dump_field(t); }
        else for (int t = 1; t <= TD_PLANT_COUNT; t++) dump_field(t);
        return 0;
    }
    if (!strcmp(argv[1], "scene")) {
        if (argc < 5) { fprintf(stderr, "scene needs name + col + rows\n"); return 2; }
        int zcol = atoi(argv[3]);
        int rows[MAX_ROWS]; int n = 0;   /* 定长：ROWS 是 g.rows（运行时值），VLA 在 MSVC/C11 下不可用 */
        for (int i = 4; i < argc && n < ROWS; i++) rows[n++] = atoi(argv[i]);
        run_scene(argv[2], zcol, rows, n, getenv("PVZ_SCENE_TICKS") ? atoi(getenv("PVZ_SCENE_TICKS")) : 200);
        return 0;
    }
    fprintf(stderr, "unknown mode %s\n", argv[1]);
    return 2;
}
