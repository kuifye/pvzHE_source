/* 玉米加农炮（占两格）点击取格的宿主探针。
 *
 * 用户反馈：点「后半格」能开火、点「前半格」不开火。
 * 这条链是 battle_actions_cannon_tap -> cannon_at -> grid_plant_at
 * （grid_plant_at 会把空格的输入反查回左邻的两格植物本体）。
 * 这里直接跑真函数，把两次点击的结果打出来，不靠推理。
 *
 * 编译（build machine）：
 *   cc -std=c11 -ffunction-sections -fdata-sections \
 *      -I native/src -I native/src/battle -I native/src/gameplay \
 *      tools/host_probe/cannon_probe.c native/src/battle/battle_actions.c \
 *      native/src/battle/battle_world.c -Wl,--gc-sections -lm -o /tmp/cannon_probe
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
void plant_shield_attach(Game *w, Plant *host, int shell_type, int hp) {
    (void)w; (void)host; (void)shell_type; (void)hp;
}
unsigned battle_map_cell_condition(const TowerDefenseLevelConfig *lv, int row, int col) {
    (void)lv; (void)row; (void)col; return 0;
}
int pb_can_place(int type, const PBCellState *cell) {
    (void)type; (void)cell; return 1;
}
int victory_collect(VictorySequence *v, float time) { (void)v; (void)time; return 0; }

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

int main(void) {
    static const BattleInputButtons no_btn;
    BattleInputButtons cross_btn; memset(&cross_btn, 0, sizeof(cross_btn));
    cross_btn.cross = 1u;  /* host stub 没有 SCE_CTRL_* 宏，用一个独立位即可 */
    BattleInputServices svc; memset(&svc, 0, sizeof(svc));
    svc.buttons = &no_btn; svc.repeat = input_repeat;
    BattleActionRules rules = {zero, one, one}; /* 阳光不足的用例必须走真实扣费判定 */
    svc.rules = rules;
    battle_actions_cannon_fire = fake_fire; /* 种不下时会回退到选炮路径 */
    TowerDefenseLevelConfig level; memset(&level, 0, sizeof(level));
    BattleInputFrame f;
    int pass = 1;

    /* 1) 拿着卡点草坪外：按下与抬起都不能丢焦点，也不能凭空种下 */
    setup(&g); g.card_focus = 1;
    memset(&f, 0, sizeof(f));
    f.tap = 1; f.tap_x = 20; f.tap_y = 538;
    run(&g, &level, &svc, &f);
    CHECK(g.card_focus == 1, "FOCUS_OFFGRID_PRESS");
    memset(&f, 0, sizeof(f));
    f.released = 1; f.rel_x = 20; f.rel_y = 538;
    run(&g, &level, &svc, &f);
    CHECK(g.card_focus == 1 && !any_planted(), "FOCUS_OFFGRID_RELEASE");

    /* 2) 落点本身种不下（阳光不足）：也要保留选中 */
    setup(&g); g.card_focus = 1; g.sun = 0.0f;
    memset(&f, 0, sizeof(f));
    f.tap = 1; f.tap_x = (int)cell_cx(3); f.tap_y = (int)cell_cy(2);
    run(&g, &level, &svc, &f);
    memset(&f, 0, sizeof(f));
    f.released = 1; f.rel_x = (int)cell_cx(3); f.rel_y = (int)cell_cy(2);
    run(&g, &level, &svc, &f);
    CHECK(g.card_focus == 1 && !any_planted(), "FOCUS_CANNOT_PLANT");

    /* 3) 老玩法：点一下卡、再点草坪，仍然种得下 */
    setup(&g); g.card_focus = 1;
    memset(&f, 0, sizeof(f));
    f.tap = 1; f.tap_x = (int)cell_cx(2); f.tap_y = (int)cell_cy(1);
    run(&g, &level, &svc, &f);
    memset(&f, 0, sizeof(f));
    f.released = 1; f.rel_x = (int)cell_cx(2); f.rel_y = (int)cell_cy(1);
    run(&g, &level, &svc, &f);
    CHECK(planted_at(1, 2) && g.card_focus == 0, "CLICK_CLICK_PLANT");

    /* 4) 从卡槽拖到草坪：抬起即种下 */
    setup(&g);
    memset(&f, 0, sizeof(f));
    f.tap = 1; f.tap_x = 50; f.tap_y = 20;
    run(&g, &level, &svc, &f);
    memset(&f, 0, sizeof(f));
    f.holding = 1; f.hold_x = (int)cell_cx(3); f.hold_y = (int)cell_cy(2);
    run(&g, &level, &svc, &f);
    memset(&f, 0, sizeof(f));
    f.released = 1; f.rel_x = (int)cell_cx(3); f.rel_y = (int)cell_cy(2);
    run(&g, &level, &svc, &f);
    CHECK(planted_at(2, 3) && g.card_focus == 0, "DRAG_FROM_CARD");

    /* 5) 新玩法：从草坪起手拖到另一格，只在抬起的那一格种下 */
    setup(&g); g.card_focus = 1;
    memset(&f, 0, sizeof(f));
    f.tap = 1; f.tap_x = (int)cell_cx(2); f.tap_y = (int)cell_cy(1);
    run(&g, &level, &svc, &f);
    CHECK(!planted_at(1, 2), "DRAG_FIELD_NO_EARLY_PLANT");
    memset(&f, 0, sizeof(f));
    f.holding = 1; f.hold_x = (int)cell_cx(4); f.hold_y = (int)cell_cy(3);
    run(&g, &level, &svc, &f);
    memset(&f, 0, sizeof(f));
    f.released = 1; f.rel_x = (int)cell_cx(4); f.rel_y = (int)cell_cy(3);
    run(&g, &level, &svc, &f);
    CHECK(planted_at(3, 4) && !planted_at(1, 2) && g.card_focus == 0,
          "DRAG_FROM_FIELD");

    /* 6) 从草坪起手但抬到草坪外：不种、不丢选中 */
    setup(&g); g.card_focus = 1;
    memset(&f, 0, sizeof(f));
    f.tap = 1; f.tap_x = (int)cell_cx(2); f.tap_y = (int)cell_cy(1);
    run(&g, &level, &svc, &f);
    memset(&f, 0, sizeof(f));
    f.released = 1; f.rel_x = 20; f.rel_y = 538;
    run(&g, &level, &svc, &f);
    CHECK(g.card_focus == 1 && !any_planted(), "DRAG_RELEASE_OFFGRID");

    /* 7) 手柄 ✕ 在种不下的格确认，也不该丢选中 */
    svc.buttons = &cross_btn;
    setup(&g); g.card_focus = 1; g.sun = 0.0f;
    g.cursor_row = 2; g.cursor_col = 3;
    memset(&f, 0, sizeof(f));
    f.pressed = 1u;
    run(&g, &level, &svc, &f);
    CHECK(g.card_focus == 1, "CROSS_KEEP_FOCUS");
    svc.buttons = &no_btn;

    /* 8) 指针位置从输入帧透传到 Game，供渲染层画影子 */
    setup(&g); g.card_focus = 1;
    memset(&f, 0, sizeof(f));
    f.pointer_x = 333; f.pointer_y = 222; f.pointer_valid = 1;
    run(&g, &level, &svc, &f);
    CHECK(g.pointer_x == 333 && g.pointer_y == 222 && g.pointer_valid == 1,
          "POINTER_PASSTHROUGH");

    printf("RESULT %s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
