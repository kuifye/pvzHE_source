/* hypno_buff_probe.c —— v146 宿主探针：冰炬 / 阳光 / 荧光 三株魅惑菇。
 *
 * 用户 2026-11-09 报：「这三株要补的话是个小功能，补一下吧」。
 * 背景：`pb_hypno_oneshot()` 早就把它们列进「一次性魅惑植物」名单，
 * 但 `pb_is_hypno()` 只查覆盖表的 PBOV_HYPNO，而覆盖表里只有
 * PlantHypnoShroom 带这一位 —— 于是三株被啃时**根本不魅惑**，是纯摆设。
 *
 * 原作各自还带一份 buff（TowerDefensePlantHypnoShroom*.cs 的 Hypnoses 参数）：
 *   Ice   : enableTorchwood(IceFire) + enableDeathFreeze
 *           deathFreezeTime=3.0 / deathSlowTime=15.0 / deathDamage=1800（Line）
 *   Sun   : enableSunProduce / sunProduceInterval=5.0 / sunProduceNum=25
 *   Light : BuffAdd(TowerDefenseCharacterBuffRadiance) —— 只有光照与
 *           死亡同格 5s 眩晕，移植版没有对应状态机，未复刻。
 * 探针锁住前两条，并顺带确认普通魅惑菇不会误挂附魔。
 *
 * 编译/复用桩集合见 tools/pvztool/tests/test_hypno_buff_v146.py。
 */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main

#include <stdio.h>
#include "plant_behavior.h"
#include "battle_plant_life.h"   /* plant_apply_damage / plant_destroy 签名 */
#include "battle_world.h"

/* 附魔位（battle_zombies.c 里的文件局部宏，探针照抄数值）。 */
#define PROBE_HYPNO_SUN       (1 << 0)
#define PROBE_HYPNO_ICE_DEATH (1 << 1)

/* ---- zombies_probe.c 桩集合缺的符号 ---- */
float GRID_X = 260.0f;

void audio_sfx_play_names(const char *const *names, int count) {
    (void)names; (void)count;
}
unsigned int zombie_sprite_global_visual(void) { return 0; }
int zombie_sprite_has_balloon_flight(int type) { (void)type; return 0; }
float zombie_sprite_balloon_pop_sec(int type) { (void)type; return 0.0f; }
int zombie_sprite_native_event_time(int type, int st, int var, const char *command,
                                    double *time, double *duration) {
    (void)type; (void)st; (void)var; (void)command; (void)time; (void)duration;
    return 0;
}
int zombie_sprite_native_events(int type, int st, int var, double from, double to,
                                int start, const char *command, uint64_t *count,
                                double *duration) {
    (void)type; (void)st; (void)var; (void)from; (void)to; (void)start;
    (void)command; (void)count; (void)duration;
    return 0;
}

static const char *last_sfx;
void audio_sfx_play(const char *name) { last_sfx = name; }
const char *audio_sfx_explode_for(const char *plant, int fire_method) {
    (void)plant; (void)fire_method; return "";
}

float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f;
float CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;

void legacy_zombies_throw_part(Zombie *z, int which) { (void)z; (void)which; }

/* 只置 used=0：探针不需要亡语，也不希望 NULL fx 进真实现。 */
void plant_destroy(Game *w, Plant *p, PlantDeathCause cause,
                   const BattlePlantEffects *fx) {
    (void)w; (void)cause; (void)fx;
    if (p && p->used) p->used = 0;
}
float plant_apply_damage(Game *w, Plant *p, float dmg, PlantHurtKind kind,
                         const BattlePlantEffects *fx) {
    (void)kind;
    if (!w || !p || !p->used || dmg <= 0.0f) return 0.0f;
    p->hp -= dmg;
    if (p->hp > 0.0f) return dmg;
    plant_destroy(w, p, PLANT_DIE_EATEN, fx);
    return dmg;
}

static int plant_type(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i].saveName, name)) return i + 1;
    return 0;
}

/* ROWS 是 `#define ROWS g.rows`，battle_zombies.c 里读的是**全局 g**，
 * 不是本探针的 production —— 两个都要设，否则行列循环直接不跑。 */
static void reset_world(void) {
    memset(&production, 0, sizeof production);
    memset(&g, 0, sizeof g);
    production.state = ST_PLAY;
    production.rows = 5;
    g.rows = 5;
    production.zombie_sequence = 128;
    for (int r = 0; r < 5; r++) production.mower_alive[r] = 1;
    active = &production;
}

static void step_world(void) {
    TowerDefenseLevelConfig level = {0};
    level.lineMask = 31;
    const BattleZombieEffects effects = {&plants, zombie_start_death, zombie_land};
    battle_zombies_update(&production, &level, 0.1f, &effects);
}

/* 摆一株植物，让一只普通僵尸贴上走一帧。 */
static Zombie *bite_plant(int ztype, int row, int col, int ptype, Plant **out) {
    int i = battle_zombies_spawn(active, rndf, ztype, row, cell_cx(col));
    assert(i >= 0);
    Zombie *z = &production.zombies[i];
    Plant *p = &production.plants[row][col][TD_SLOT_GROUND];
    p->used = 1;
    p->type = ptype;
    p->row = row;
    p->col = col;
    p->slot = TD_SLOT_GROUND;
    p->hp = p->max_hp = 300.0f;
    z->x = cell_cx(col);
    step_world();
    if (out) *out = p;
    return z;
}

static int count_sun(int *total) {
    int n = 0;
    *total = 0;
    for (int i = 0; i < SUN_POOL_MAX; i++)
        if (production.suns[i].used) { n++; *total += production.suns[i].value; }
    return n;
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);   /* assert 中断也不丢日志 */
    const TowerDefenseZombieDef *nd = td_zombie_find("ZombieNormal");
    assert(nd);
    int ztype = (int)(nd - TD_ZOMBIE_DEFS);
    const TowerDefenseZombieDef *gd = td_zombie_find("ZombieGargantuar");
    assert(gd);
    int gtype = (int)(gd - TD_ZOMBIE_DEFS);

    int sun_shroom   = plant_type("PlantHypnoShroomSun");
    int ice_shroom   = plant_type("PlantHypnoShroomIce");
    int light_shroom = plant_type("PlantHypnoShroomLight");
    int plain_shroom = plant_type("PlantHypnoShroom");
    assert(sun_shroom && ice_shroom && light_shroom && plain_shroom);

    /* ---- 1) 阳光魅惑菇：魅惑 + 每 5s 掉 25 阳光 ---------------------- */
    reset_world();
    Plant *p = NULL;
    Zombie *z = bite_plant(ztype, 2, 4, sun_shroom, &p);
    assert(z->hypno == 1);
    assert(!p->used);                               /* 一次性，咬完自毁 */
    assert((z->hypno_buff & PROBE_HYPNO_SUN) != 0);
    int n0, t0; n0 = count_sun(&t0);
    printf("case1 sun_shroom hypno=%d plant_used=%d buff=%d sun_before=%d\n",
           z->hypno, p->used, z->hypno_buff, n0);

    /* 附魔挂在僵尸身上，它一走出版面就不再产；探针把 x 钉住看纯节奏。 */
    for (int i = 0; i < 70; i++) { step_world(); z->x = cell_cx(4); }   /* 7 秒 */
    int n1, t1; n1 = count_sun(&t1);
    printf("case1 after7s suns=%d total=%d (first_at_5s)\n", n1, t1);
    assert(n1 >= 1 && t1 >= 25);

    for (int i = 0; i < 250; i++) { step_world(); z->x = cell_cx(4); } /* 再 25 秒 */
    int n2, t2; n2 = count_sun(&t2);
    printf("case1 after32s suns=%d total=%d\n", n2, t2);
    assert(n2 >= 6);                                 /* 5s 起每 5s 一颗 */

    /* ---- 2) 普通魅惑菇：只翻阵营，不挂附魔 --------------------------- */
    reset_world();
    z = bite_plant(ztype, 2, 4, plain_shroom, &p);
    assert(z->hypno == 1);
    assert(z->hypno_buff == 0);
    printf("case2 plain_shroom hypno=%d buff=%d\n", z->hypno, z->hypno_buff);

    /* ---- 3) 荧光魅惑菇：魅惑，无附魔（Radiance 未复刻）--------------- */
    reset_world();
    z = bite_plant(ztype, 2, 4, light_shroom, &p);
    assert(z->hypno == 1);
    assert(!p->used);
    assert(z->hypno_buff == 0);
    printf("case3 light_shroom hypno=%d plant_used=%d buff=%d\n",
           z->hypno, p->used, z->hypno_buff);

    /* ---- 4) 冰炬魅惑菇：魅惑者死亡 -> 整行 IceFire -------------------- */
    reset_world();
    z = bite_plant(ztype, 2, 4, ice_shroom, &p);
    assert(z->hypno == 1);
    assert(!p->used);
    assert((z->hypno_buff & PROBE_HYPNO_ICE_DEATH) != 0);

    int gi = battle_zombies_spawn(active, rndf, gtype, 2, cell_cx(7));
    assert(gi >= 0);
    Zombie *enemy = &production.zombies[gi];
    float hp0 = enemy->hp;
    enemy->hypno = 0;
    /* 相邻行留一只，验证「只烧整行」 */
    int oi = battle_zombies_spawn(active, rndf, gtype, 3, cell_cx(7));
    assert(oi >= 0);
    float other_hp0 = production.zombies[oi].hp;
    /* 同行的另一只**友军**：冰火只烧敌方阵营，它必须毫发无伤。 */
    int ai = battle_zombies_spawn(active, rndf, ztype, 2, cell_cx(1));
    assert(ai >= 0);
    Zombie *ally = &production.zombies[ai];
    zombie_hypnotize(ally);
    float ally_hp0 = ally->hp;

    z->hp = 0.0f;
    z->dying = 1;
    step_world();
    printf("case4 ice_death row2_hp %.0f->%.0f freeze=%.1f slow=%.1f "
           "row3_hp=%.0f ally_hp=%.0f\n",
           hp0, enemy->hp, enemy->freeze, enemy->slow,
           production.zombies[oi].hp, ally->hp);
    assert(enemy->hp < hp0);                        /* 1800 已结算 */
    /* 同一帧的 debuff 递减会先走一格，取 0.1s 容差而不是精确相等。 */
    assert(enemy->freeze > 2.8f && enemy->freeze <= 3.0f);
    assert(enemy->slow > 14.8f && enemy->slow <= 15.0f);
    assert(production.zombies[oi].hp == other_hp0); /* 别的行没被烧 */
    assert(ally->hp == ally_hp0);                   /* 同行友军也没被烧 */

    puts("PASS v146 hypno shrooms charm, sun/IceFire buffs land, Light is charm-only");
    return 0;
}
