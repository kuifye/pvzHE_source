/* v142：胜利瞬间「一次性全收阳光 / 金币」的宿主探针（真跑游戏代码）。
 *
 * 用户口径（2026-11-08）：「胜利瞬间就飞，不要等我点奖励卡」。
 * 所以 collect-all 的调用点从 battle_input.c 的 accept 分支挪到了
 * battle.c 的胜利入口（victory_start 之后），本探针验证三件事：
 *
 *   1) 胜利那帧调用 battle_world_collect_end_pickups()，场上所有
 *      待拾取的阳光 / 金币立刻进入飞行，且**不瞬间改账户**（到达才入账）；
 *   2) 飞行落地后阳光进 sun、金币进 coin_balance，金额与面部值一致；
 *   3) 之后点奖励卡只拾取奖励本体，**不会重复收一遍**（币不二次加钱）。
 *
 * 编译（build machine，gcc）：
 *   gcc -std=c11 -w -ffunction-sections -fdata-sections \
 *      -I native/src -I native/src/battle -I native/src/gameplay \
 *      -I native/src/orig -I native/src/rendering -I native/src/animation \
 *      -I native/src/platform -I native/src/scenes -I native/src/audio \
 *      -I native/src/debug -I tools/host_probe/stub \
 *      tools/host_probe/victory_autocollect_probe.c \
 *      native/src/battle/battle_input.c native/src/battle/battle_world.c \
 *      native/src/battle/battle_actions.c native/src/battle/victory_sequence.c \
 *      -Wl,--gc-sections -lm -o /tmp/victory_autocollect_probe
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "battle_actions.h"
#include "battle_geometry.h"
#include "battle_input.h"
#include "battle_map.h"
#include "battle_render.h"
#include "battle_plant_life.h"  /* v111 plant_destroy / BattlePlantEffects */
#include "battle_world.h"
#include "plant_behavior.h"
#include "orig/td_plant.h"
#include "orig/td_plant_extend_grid.h"

Game g;
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, GRID_X = 260.0f,
      CAM_X = 90.0f, MOWER_WORLD_X = 230.0f;

/* ---- battle_actions.c 依赖的最小桩 ---- */
int battle_map_row_count(const TowerDefenseLevelConfig *l) { (void)l; return 5; }
int battle_map_cell_layers(const TowerDefenseLevelConfig *l, int r, int c) {
    (void)l; (void)r; (void)c; return MAP_LAYER_GROUND | MAP_LAYER_AIR;
}
float sun_visual_scale(int v) { (void)v; return 1.0f; }
int line_ok(const TowerDefenseLevelConfig *l, int r) { (void)l; (void)r; return 1; }
int pb_slot_of(int type) { (void)type; return TD_SLOT_GROUND; }
int pb_is_floating(int type) { (void)type; return 0; }
int pb_is_ally_spawn(int type) { (void)type; return 0; }
float pb_mine_arm_time(int type) { (void)type; return 0.0f; }
float pb_explode_fuse(int type) { (void)type; return 0.0f; }
const TowerDefensePlantRow *pdef(int type) { return &TD_PLANTS[type - 1]; }
int one(void) { return 1; }
int zero(void) { return 0; }
void audio_sfx_play(const char *name) { (void)name; }
void audio_sfx_explode_for(const char *name) { (void)name; }
void audio_sfx_play_pick(const char *base, int count) { (void)base; (void)count; }
const int BAT_PLANT_DRAW_LAYER[TD_SLOT_COUNT] = {0, 1, 2, 3, 4, 5};
int pb_is_gravebuster(int type) { (void)type; return 0; }

/* ---- v111 起 battle_actions.c / battle_input.c 新增的外部依赖。
 * 统一销毁 / 地形条件 / 结算收集都不在本探针的验证范围内，只补空桩让
 * --gc-sections 能链接起来；真实行为仍由各自的回归用例覆盖。 */
void plant_destroy(Game *w, Plant *p, PlantDeathCause cause,
                   const BattlePlantEffects *fx) {
    (void)w; (void)p; (void)cause; (void)fx;
}
void plant_shield_attach(Game *w, Plant *host, int shell_type, float hp) {
    (void)w; (void)host; (void)shell_type; (void)hp;
}
unsigned battle_map_cell_condition(const TowerDefenseLevelConfig *lv, int row, int col) {
    (void)lv; (void)row; (void)col; return 0;
}
int pb_can_place(int type, const PBCellState *cell) {
    (void)type; (void)cell; return 1;
}

/* ---- battle_input.c 依赖的最小桩 ---- */
void battle_tick(float dt) { (void)dt; }
void battle_start(const TowerDefenseLevelConfig *lv, const int *seeds, int n) {
    (void)lv; (void)seeds; (void)n;
}
int cheat_sun_free(void) { return 0; }
int cheat_no_cd(void) { return 0; }
int cheat_hp_multiplier(void) { return 1; }
int input_repeat(unsigned int mask) { (void)mask; return 0; }

/* 两格占位：与 plant_behavior.c 同一套查表口径（用真数据表，不抄数值）。 */
int pb_plant_col_span(int type) {
    const TowerDefensePlantRow *d =
        (type > 0 && type <= TD_PLANT_COUNT) ? &TD_PLANTS[type - 1] : NULL;
    if (!d || !d->saveName) return 1;
    for (int i = 0; i < TD_PLANT_EXTEND_GRID_COUNT; ++i) {
        const TowerDefenseExtendGridRow *e = &TD_PLANT_EXTEND_GRID[i];
        if (strcmp(e->name, d->saveName)) continue;
        if (e->dr == 0 && e->dc > 0) return e->dc + 1;
        return 1;
    }
    return 1;
}

/* 加农炮家族：与 plant_behavior_overrides.h 的 PBOV_CANNON 一行同源。 */
int pb_is_cannon(int type) {
    const char *n = (type > 0 && type <= TD_PLANT_COUNT) ? TD_PLANTS[type - 1].saveName : NULL;
    if (!n) return 0;
    return !strcmp(n, "PlantCobCannon") || !strcmp(n, "PlantIceCobCannon") ||
           !strcmp(n, "PlantDoomCobCannon") || !strcmp(n, "PlantGarCobCannon") ||
           !strcmp(n, "PlantPeaCannon") || !strcmp(n, "PlantPumpkinCannon");
}
float pb_cannon_reload(int type) { (void)type; return 35.0f; }

static int type_of(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; ++i)
        if (TD_PLANTS[i].saveName && !strcmp(TD_PLANTS[i].saveName, name)) return i + 1;
    return 0;
}

static int fired_row = -1, fired_col = -1, fired_trow = -1, fired_tcol = -1, fire_calls = 0;
static int fake_fire(Game *w, int row, int col, int slot, int trow, int tcol) {
    (void)w; (void)slot;
    fired_row = row; fired_col = col; fired_trow = trow; fired_tcol = tcol;
    ++fire_calls;
    return 1;
}

/* 清一遍世界，在 (2, owner_col) 放一门已装填的炮。 */
static void reset(Game *w, int type, int owner_col) {
    memset(w, 0, sizeof(*w));
    w->rows = 5;
    w->state = ST_PLAY;
    w->plants[2][owner_col][TD_SLOT_GROUND].used = 1;
    w->plants[2][owner_col][TD_SLOT_GROUND].type = type;
    w->plants[2][owner_col][TD_SLOT_GROUND].act_timer = 35.0f;
    w->plants[2][owner_col][TD_SLOT_GROUND].hp = 300.0f;
    w->plants[2][owner_col][TD_SLOT_GROUND].max_hp = 300.0f;
    fire_calls = 0;
    fired_row = fired_col = fired_trow = fired_tcol = -1;
}


/* plant() 路径比炮击多出来的外部符号 */
float battle_map_cd_multiplier(const TowerDefenseLevelConfig *lv, int gold) { (void)lv; (void)gold; return 1.0f; }
int pb_is_bowling(int type) { (void)type; return 0; }
void plant_shield_bind_cell(Game *w, int r, int c) { (void)w; (void)r; (void)c; }
void battle_plants_on_placed(Game *w, int r, int c, int slot, const Seed *sd) {
    (void)w; (void)r; (void)c; (void)slot; (void)sd;
}

static int seed_type(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; ++i)
        if (TD_PLANTS[i].saveName && !strcmp(TD_PLANTS[i].saveName, name)) return i + 1;
    return 0;
}
static void setup(Game *w) {
    memset(w, 0, sizeof(*w));
    w->rows = 5; w->state = ST_PLAY; w->sun = 9999.0f;
    w->seed_count = 1;
    w->seeds[1].plant_type = seed_type("PlantPeaShooter");
    w->seeds[1].cost = 100; w->seeds[1].cd = 0; w->seeds[1].cd_max = 5;
    w->selected = 0;
}
static void run(Game *w, const TowerDefenseLevelConfig *lv,
                const BattleInputServices *svc, BattleInputFrame *f) {
    int hp = 1;
    (void)battle_input_update(w, lv, 0.016f, f, &hp, svc);
}
static int planted_at(int r, int c) {
    for (int s = 0; s < TD_SLOT_COUNT; ++s)
        if (g.plants[r][c][s].used) return 1;
    return 0;
}
static int any_planted(void) {
    for (int r = 0; r < ROWS; ++r) for (int c = 0; c < COLS; ++c)
        if (planted_at(r, c)) return 1;
    return 0;
}
#define CHECK(cond, tag) do { int v = (cond) ? 1 : 0; \
    printf("%s %d\n", tag, v); if (!v) pass = 0; } while (0)


/* ---------- v142：胜利瞬间全收 ---------- */
static void victory_setup(Game *w) {
    memset(w, 0, sizeof(*w));
    w->rows = 5;
    w->state = ST_WIN;
    w->sun = 100.0f;
    w->coin_balance = 77;
    w->coin_credit = 0;
    /* 奖励落在草坪中心（last_zombie 越界时的钳制点），带 4 个可用推车 */
    victory_start(&w->victory, 0x0Fu, 5, NULL, 600.0f, 280.0f);
    /* 场上留 2 颗阳光 + 2 枚金币（都还没被收） */
    w->suns[0].used = 1; w->suns[0].x = 300; w->suns[0].y = 300;
    w->suns[0].value = 25; w->suns[0].life = 8.0f; w->suns[0].auto_collect_timer = -1.0f;
    w->suns[1].used = 1; w->suns[1].x = 420; w->suns[1].y = 260;
    w->suns[1].value = 50; w->suns[1].life = 8.0f; w->suns[1].auto_collect_timer = -1.0f;
    w->coins[0].used = 1; w->coins[0].kind = COIN_KIND_GOLD; w->coins[0].value = 10;
    w->coins[0].x = 520; w->coins[0].y = 330; w->coins[0].life = 8.0f;
    w->coins[0].auto_collect_timer = -1.0f;
    w->coins[1].used = 1; w->coins[1].kind = COIN_KIND_DIAMOND; w->coins[1].value = 100;
    w->coins[1].x = 720; w->coins[1].y = 320; w->coins[1].life = 8.0f;
    w->coins[1].auto_collect_timer = -1.0f;
}
static int suns_flying(const Game *w) {
    int n = 0;
    for (unsigned i = 0; i < sizeof(w->suns)/sizeof(w->suns[0]); ++i)
        if (w->suns[i].used && w->suns[i].flying) ++n;
    return n;
}
static int coins_flying(const Game *w) {
    int n = 0;
    for (unsigned i = 0; i < sizeof(w->coins)/sizeof(w->coins[0]); ++i)
        if (w->coins[i].used && w->coins[i].flying) ++n;
    return n;
}
static int coins_used(const Game *w) {
    int n = 0;
    for (unsigned i = 0; i < sizeof(w->coins)/sizeof(w->coins[0]); ++i)
        if (w->coins[i].used) ++n;
    return n;
}

int main(void) {
    static const BattleInputButtons no_btn;
    BattleInputServices svc; memset(&svc, 0, sizeof(svc));
    svc.buttons = &no_btn; svc.repeat = input_repeat;
    BattleActionRules rules = {zero, one, one};
    svc.rules = rules;
    static TowerDefenseLevelConfig level;
    memset(&level, 0, sizeof(level));
    static BattleInputFrame f;
    int pass = 1;

    /* 0) 先确认「什么都不做」不会收集：胜利后站着不动 30 帧 */
    victory_setup(&g);
    memset(&f, 0, sizeof(f));
    for (int i = 0; i < 30; ++i) run(&g, &level, &svc, &f);
    CHECK(g.victory.collected == 0, "AWARD_NOT_AUTO_CLICKED");
    CHECK(suns_flying(&g) == 0 && coins_flying(&g) == 0, "NO_COLLECT_WITHOUT_TRIGGER");

    /* 1) 胜利那帧的全收：所有掉落物立刻起飞，但账户不动 */
    battle_world_collect_end_pickups(&g);
    printf("SUM victory frame: suns_flying=%d coins_flying=%d sun=%.0f balance=%d\n",
           suns_flying(&g), coins_flying(&g), g.sun, (int)g.coin_balance);
    CHECK(suns_flying(&g) == 2, "VICTORY_COLLECTS_ALL_SUN");
    CHECK(coins_flying(&g) == 0, "VICTORY_LEAVES_LOOSE_COINS");
    CHECK(g.sun == 100.0f, "SUN_NOT_CREDITED_INSTANTLY");
    CHECK(g.coin_balance == 77, "COIN_NOT_CREDITED_INSTANTLY");
    for(int i=0;i<2;i++){
        f.tap=1; f.tap_x=(int)g.coins[i].x; f.tap_y=(int)g.coins[i].y;
        run(&g,&level,&svc,&f);
    }

    /* 2) 飞行落地：按面部值入账，币与阳光都不重复加 */
    for (int i = 0; i < 40; ++i) battle_world_update_pickups(&g, 0.05f);
    printf("SUM after landing: sun=%.0f balance=%d coins_used=%d\n",
           g.sun, (int)g.coin_balance, coins_used(&g));
    CHECK(g.sun == 175.0f, "SUN_CREDITED_ON_ARRIVAL");
    CHECK(g.coin_balance == 187, "COIN_CREDITED_ON_ARRIVAL");

    /* 3) 之后再点奖励：只拾取奖励本体，不再收一遍 */
    memset(&f, 0, sizeof(f));
    f.tap = 1; f.tap_x = 600; f.tap_y = 280;
    run(&g, &level, &svc, &f);
    for (int i = 0; i < 40; ++i) battle_world_update_pickups(&g, 0.05f);
    printf("SUM after award tap: collected=%d sun=%.0f balance=%d coins_used=%d\n",
           g.victory.collected, g.sun, (int)g.coin_balance, coins_used(&g));
    CHECK(g.victory.collected == 1, "AWARD_TAP_COLLECTS_REWARD");
    /* 奖励钱袋本体 VICTORY_BAG_VALUE=50 照旧入账；场上的阳光 / 币一个都不许
     * 再加一次（阳光仍是 175，余额 = 187 + 50 = 237，场上无残留币）。 */
    CHECK(g.sun == 175.0f, "AWARD_TAP_KEEPS_SUN");
    CHECK(g.coin_balance == 187 && victory_bag_credit(&g.victory, g.end_timer + VICTORY_BAG_TOTAL_T + 0.1f) == VICTORY_BAG_VALUE, "AWARD_TAP_NO_DOUBLE_CREDIT");
    CHECK(coins_used(&g) == 0, "NO_COIN_LEFT_TO_RECOLLECT");

    victory_setup(&g);
    g.state = ST_LOSE; g.end_timer = 0.0f;
    battle_world_collect_end_pickups(&g);
    for(int i=0;i<2;i++){
        f.tap=1; f.tap_x=(int)g.coins[i].x; f.tap_y=(int)g.coins[i].y;
        run(&g,&level,&svc,&f);
    }
    for (int i = 0; i < 80; ++i) battle_world_update_pickups(&g, 0.05f);
    CHECK(g.sun == 175 && g.coin_balance == 187 && g.coin_credit == 110, "DEFEAT_PICKUPS_CREDITED");
    int hp = 1;
    memset(&f, 0, sizeof(f));
    f.pressed = 0x800u;
    int early = battle_input_update(&g, &level, 0.016f, &f, &hp, &svc);
    g.end_timer = LOSE_PRESENT_SEC;
    int ready = battle_input_update(&g, &level, 0.016f, &f, &hp, &svc);
    CHECK(early == BATTLE_RUNNING && ready == BATTLE_INPUT_RESTART, "DEFEAT_ANY_BUTTON_RESTARTS");

    printf("RESULT %s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
