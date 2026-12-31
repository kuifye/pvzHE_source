/* ice_sun_probe.c —— v147 宿主探针：寒光菇（PlantIceSunShroom）冰冻时产阳光。
 *
 * 用户 2026-11-09 问：「寒光菇现在冻结僵尸能正确给阳光了吗？」
 * 答：改之前完全没有——移植版把它和冰菇王塞进同一个 comp_freezer_try
 * 分支，只做 cold_effect_all()（冰冻 3s + 20 伤害）就销毁。
 *
 * 原作数据（pck 场景资源，不是 C# 字段）：
 *   TowerDefensePlantIceSunShroom.scn -> local://Resource_vlst4
 *   TowerDefenseCharacterEventSunCreate { num=15, mustForzen=true, byCamp=true }
 * CreateColdEffect(6629) 遍历敌方目标，对每只依次执行
 *   [EventForzen 3s, EventHurt 20, ...eventList]
 * （CreateSnowEventList:6402 把这两条 Insert(0) 到队首，所以 Frozen 先挂上）
 * 于是 mustForzen 恒真 —— 但气球飞行时 unUseBuffFlags 含 FROZEN 免疫，
 * 冻不上就不给阳光；byCamp 只影响阳光外观（目标为植物阵营时改 BrainSun）。
 *
 * 也就是：**每只被冻住的僵尸各掉 15 阳光**，冰菇王/雪花寒冰菇/寒冰菇没有
 * eventList，仍是 0 阳光 —— 探针用冰菇王做对照。
 *
 * 编译见 tools/pvztool/tests/test_ice_sun_v147.py。
 */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main

#include <stdio.h>
#include "battle_plants.h"
#include "battle_zombies.h"
#include "plant_behavior.h"
#include "orig/td_plant.h"

/* battle_geometry 的坐标常量在正式工程里定义在 battle.c；探针必须自己给。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, GRID_X = 260.0f;
float CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;

/* 音效：只关心有没有触发，不关心播放。 */
void audio_sfx_play(const char *name) { (void)name; }
void audio_sfx_play_pick(const char *base, int count) { (void)base; (void)count; }
void audio_sfx_play_names(const char *const *names, int count) { (void)names; (void)count; }
const char *audio_sfx_explode_for(const char *plant, int fire_method) {
    (void)plant; (void)fire_method; return "";
}
void battle_actions_preplant(Game *w, int type, int row, int col) {
    (void)w; (void)type; (void)row; (void)col;
}

/* zombies_probe.c 的差分 main 会调它，探针用不到实体残肢。 */
void legacy_zombies_throw_part(Zombie *z, int which) { (void)z; (void)which; }

/* 精灵层：探针不读动画时长/事件，全部返回 0。 */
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

static int plant_type_of(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i].saveName, name)) return i + 1;
    return 0;
}

static int zombie_type_of(const char *name) {
    const TowerDefenseZombieDef *d = td_zombie_find(name);
    return d ? (int)(d - TD_ZOMBIE_DEFS) : -1;
}

static int count_sun(int *total) {
    int n = 0; *total = 0;
    for (int i = 0; i < SUN_POOL_MAX; i++)
        if (g.suns[i].used) { n++; *total += g.suns[i].value; }
    return n;
}

/* 摆一株冰冻菇 + 3 只普通僵尸（0/1/2 行）+ 1 只气球（3 行），
 * 把 act_timer 顶到 1.19s，再走一帧让 1.2s 的收尾触发。 */
static int run_case(const char *plant_name, const char *tag) {
    memset(&g, 0, sizeof g);
    g.state = ST_PLAY;
    g.rows = 5;
    g.zombie_sequence = 128;
    for (int r = 0; r < 5; r++) g.mower_alive[r] = 1;
    active = &g;

    int pt = plant_type_of(plant_name);
    if (!pt) { printf("%s MISSING\n", plant_name); return 0; }
    int zt = zombie_type_of("ZombieNormal");
    int bt = zombie_type_of("ZombieBalloon");
    if (!zt || bt < 0) { printf("zombie MISSING\n"); return 0; }

    for (int r = 0; r < 3; r++) {
        int i = battle_zombies_spawn(&g, rndf, zt, r, cell_cx(7));
        assert(i >= 0);
    }
    int bi = battle_zombies_spawn(&g, rndf, bt, 3, cell_cx(7));
    assert(bi >= 0);
    assert(g.zombies[bi].air);

    Plant *p = &g.plants[2][3][TD_SLOT_GROUND];
    p->used = 1;
    p->type = pt;
    p->row = 2;
    p->col = 3;
    p->slot = TD_SLOT_GROUND;
    p->hp = p->max_hp = TD_PLANTS[pt - 1].hitpoints;
    p->act_timer = 1.19f;

    battle_plants_update(&g, 0.05f, &plants);

    int n, tot; n = count_sun(&tot);
    int frozen = 0;
    for (int r = 0; r < 3; r++) {
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &g.zombies[i];
            if (z->used && z->row == r && z->freeze > 0.0f) frozen++;
        }
    }
    printf("%-8s plant_used=%d frozen=%d balloon_freeze=%.1f suns=%d total=%d\n",
           tag, p->used, frozen, g.zombies[bi].freeze, n, tot);
    return n * 1000 + tot;   /* 便于断言 */
}

/* 寒光土豆雷：引爆时原作 Explode() 先 CreateColdEffect(camp,gridPos,eventList)
 * —— 全屏冻 3s + 20 伤害 + 每只被冻僵尸 15 阳光，再扔自己那颗（项目定为
 * 两颗各 50）。GetCampTarget 还过滤 die/nearDie，所以**被自己 1800 炸死的
 * 触发者**既不再冻一次，也不掉阳光。 */
static int run_mine_case(void) {
    memset(&g, 0, sizeof g);
    g.state = ST_PLAY;
    g.rows = 5;
    g.zombie_sequence = 128;
    for (int r = 0; r < 5; r++) g.mower_alive[r] = 1;
    active = &g;

    int pt = plant_type_of("PlantIceSunMine");
    int zt = zombie_type_of("ZombieNormal");
    int bt = zombie_type_of("ZombieBalloon");
    assert(pt && zt && bt);

    /* 触发者踩在雷上（会被 1800 炸死，因此后续不给阳光） */
    assert(battle_zombies_spawn(&g, rndf, zt, 2, cell_cx(3)) >= 0);
    /* 远处三行：应被全屏冻住，各给 15 */
    const int rows[3] = { 0, 1, 4 };
    for (int k = 0; k < 3; k++)
        assert(battle_zombies_spawn(&g, rndf, zt, rows[k], cell_cx(7)) >= 0);
    /* 气球：冻不上，也不给 */
    int bi = battle_zombies_spawn(&g, rndf, bt, 3, cell_cx(7));
    assert(bi >= 0 && g.zombies[bi].air);

    Plant *p = &g.plants[2][3][TD_SLOT_GROUND];
    p->used = 1;
    p->type = pt;
    p->row = 2;
    p->col = 3;
    p->slot = TD_SLOT_GROUND;
    p->hp = p->max_hp = TD_PLANTS[pt - 1].hitpoints;
    p->armed = 1;
    p->arm_timer = 0.0f;

    /* 引爆可能被 Explode 演出推迟，循环到雷真的消失为止（上限 4s）。
     * 不能傻跑满 4s：freeze 只有 3s，跑满会把证据等过期。 */
    for (int i = 0; i < 80 && p->used; i++) battle_plants_update(&g, 0.05f, &plants);

    int n, tot; n = count_sun(&tot);
    int frozen = 0;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &g.zombies[i];
        if (z->used && !z->air && z->freeze > 0.0f) frozen++;
    }
    printf("icesunmine plant_used=%d frozen=%d balloon_freeze=%.1f suns=%d total=%d\n",
           p->used, frozen, g.zombies[bi].freeze, n, tot);
    assert(p->used == 0);
    assert(frozen == 3);                       /* 0/1/4 行；触发者已死不给 */
    assert(g.zombies[bi].freeze == 0.0f);
    assert(n == 5);                            /* 3 x 15 + 两颗 50 */
    assert(tot == 145);
    return 1;
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);

    /* 1) 寒光菇：3 只被冻住的僵尸 -> 3 颗 x 15 = 45；气球不冻也不给。 */
    int ice_sun = run_case("PlantIceSunShroom", "icesun");
    assert(ice_sun == 3 * 1000 + 45);

    /* 2) 冰菇王对照：同样冻 3 只，但 eventList 为空 -> 0 阳光。 */
    int ice_king = run_case("PlantIceKing", "iceking");
    assert(ice_king == 0);

    /* 3) 雪花寒冰菇：带 SNOWRAIN 前戏，走的是另一条收尾（25 波后才冻），
     *    这里只确认它不会因为共用 cold_effect_all() 而白给阳光。 */
    int snow = run_case("PlantSnowShroom", "snow");
    assert(snow == 0);

    /* 4) 寒光土豆雷：引爆 = 全屏冰冻 + 每只被冻僵尸 15 + 自身两颗 50。 */
    run_mine_case();

    puts("PASS v147 ice-sun shroom/mine drop 15 sun per frozen zombie; mine freezes full screen");
    return 0;
}
