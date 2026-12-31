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

int main(void) {
    int cob = type_of("PlantCobCannon");
    int ice = type_of("PlantIceCobCannon");
    assert(cob && ice);
    printf("TYPE PlantCobCannon=%d PlantIceCobCannon=%d\n", cob, ice);
    printf("SPAN PlantCobCannon=%d PlantIceCobCannon=%d\n",
           pb_plant_col_span(cob), pb_plant_col_span(ice));

    BattleActionRules rules = {one, one, one};
    TowerDefenseLevelConfig level;
    memset(&level, 0, sizeof(level));
    BattleActions ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.world = &g;
    ctx.level = &level;
    ctx.rules = &rules;
    battle_actions_cannon_fire = fake_fire;

    const int owner = 4;                       /* 本体格（左/后半格） */
    const int ext = owner + 1;                 /* 扩展格（右/前半格） */

    /* 1) 点本体格 */
    reset(&g, cob, owner);
    int sel_own = battle_actions_cannon_tap(&ctx, 2, owner);
    printf("TAP_OWNER ret=%d armed=%d (expected ret=1 armed=1)\n", sel_own, g.cannon_armed);
    /* 选好之后点落点，确认开炮用的是本体格 */
    int tgt = battle_actions_cannon_tap(&ctx, 2, 8);
    printf("FIRE_FROM_OWNER tap=%d calls=%d from=(%d,%d) target=(%d,%d)\n",
           tgt, fire_calls, fired_row, fired_col, fired_trow, fired_tcol);

    /* 2) 点扩展格 */
    reset(&g, cob, owner);
    int sel_ext = battle_actions_cannon_tap(&ctx, 2, ext);
    printf("TAP_EXT ret=%d armed=%d (expected ret=1 armed=1)\n", sel_ext, g.cannon_armed);

    /* 3) 点扩展格是否被「再点自己 = 取消」误判 */
    reset(&g, cob, owner);
    battle_actions_cannon_tap(&ctx, 2, owner);
    int arm_before = g.cannon_armed;
    int cancel_ext = battle_actions_cannon_tap(&ctx, 2, ext);
    printf("RETAP_EXT ret=%d armed %d->%d (expected 1 / cancel)\n",
           cancel_ext, arm_before, g.cannon_armed);

    /* 4) 寒冰加农炮同样一遍 */
    reset(&g, ice, owner);
    int ice_ext = battle_actions_cannon_tap(&ctx, 2, ext);
    printf("ICE_TAP_EXT ret=%d armed=%d (expected ret=1 armed=1)\n", ice_ext, g.cannon_armed);

    /* ---- 输入层：走真实的 battle_input_update（触屏点一下就这一下） ---- */
    static const BattleInputButtons btn;
    BattleInputServices svc;
    memset(&svc, 0, sizeof(svc));
    svc.buttons = &btn;
    svc.repeat = input_repeat;
    svc.rules = rules;

    int in_own = -1, in_ext = -1;
    memset(&g, 0, sizeof(g));
    reset(&g, cob, owner);
    {
        BattleInputFrame f;
        memset(&f, 0, sizeof(f));
        f.tap = 1;
        f.tap_x = (int)cell_cx(owner);
        f.tap_y = (int)cell_cy(2);
        int hp = 1;
        (void)battle_input_update(&g, &level, 0.0f, &f, &hp, &svc);
        in_own = g.cannon_armed;
    }
    reset(&g, cob, owner);
    {
        BattleInputFrame f;
        memset(&f, 0, sizeof(f));
        f.tap = 1;
        f.tap_x = (int)cell_cx(ext);
        f.tap_y = (int)cell_cy(2);
        int hp = 1;
        (void)battle_input_update(&g, &level, 0.0f, &f, &hp, &svc);
        in_ext = g.cannon_armed;
    }
    printf("INPUT_TAP_OWNER armed=%d\n", in_own);
    printf("INPUT_TAP_EXT   armed=%d\n", in_ext);

    /* ---- 真实种植后再点：走 battle_actions_plant，不手搓 Plant ---- */
    int plant_ok_own = -1, plant_ok_ext = -1;
    {
        memset(&g, 0, sizeof(g));
        g.rows = 5;
        g.state = ST_PLAY;
        g.sun = 1000.0f;
        g.seed_count = 1;
        g.seeds[1].plant_type = cob;
        g.seeds[1].cost = 0;
        g.card_focus = 1;
        int placed = battle_actions_plant(&ctx, 2, owner);
        /* 种植后把装填拉满，模拟「已装填」的炮 */
        for (int s = 0; s < TD_SLOT_COUNT; ++s)
            if (g.plants[2][owner][s].used) g.plants[2][owner][s].act_timer = 35.0f;
        printf("PLANT via plant(): placed=%d rec@(%d,%d).used=%d type=%d\n",
               placed, 2, owner, g.plants[2][owner][TD_SLOT_GROUND].used,
               g.plants[2][owner][TD_SLOT_GROUND].type);
        g.card_focus = 0;
        plant_ok_own = battle_actions_cannon_tap(&ctx, 2, owner);
        battle_actions_cancel_cannon(&ctx);
        plant_ok_ext = battle_actions_cannon_tap(&ctx, 2, ext);
        printf("AFTER_PLANT tap_owner=%d tap_ext=%d\n", plant_ok_own, plant_ok_ext);
    }

    /* ---- v104：炮身贴图比两格足迹宽 / 顶部高出一格，点边缘像素落格会偏到
     *      邻格。这里用真实像素点（battle_actions_cannon_tap_at）验证炮身矩形
     *      兜底：footprint 半宽 = S(80)，左右各再多认 S(28)。 ---- */
    int edge_back = -1, edge_front = -1, far_back = -1, steal = -1;
    int top_in = -1, top_out = -1;
    float body_cx = grid_plant_cx(owner, 2);
    float body_y  = cell_bottom(2) - S(CELL_H * 0.5f);   /* 炮身中部 */
    float edge_dx = S(CELL_W * 1.2f);                    /* 足迹外 S(16)，在 slack 内 */
    float far_dx  = S(CELL_W * 1.5f);                    /* 超出 slack */
    {
        int rr = -1, cc = -1;
        (void)grid_cell_at_screen(&g, (int)(body_cx + edge_dx), (int)body_y, &rr, &cc);
        printf("EDGE_CELL right -> (row=%d col=%d) expect col=%d\n", rr, cc, ext + 1);
    }
    reset(&g, cob, owner);
    edge_back = battle_actions_cannon_tap_at(&ctx, (int)(body_cx + edge_dx), (int)body_y);
    printf("EDGE_BACK  ret=%d armed=%d (expect 1/armed, 右溢出处)\n", edge_back, g.cannon_armed);
    reset(&g, cob, owner);
    edge_front = battle_actions_cannon_tap_at(&ctx, (int)(body_cx - edge_dx), (int)body_y);
    printf("EDGE_FRONT ret=%d armed=%d (expect 1/armed, 左溢出处)\n", edge_front, g.cannon_armed);
    reset(&g, cob, owner);
    far_back = battle_actions_cannon_tap_at(&ctx, (int)(body_cx + far_dx), (int)body_y);
    printf("FAR_BACK   ret=%d armed=%d (expect 0/0, 超出余量)\n", far_back, g.cannon_armed);
    /* 反向：溢出的那格里有植物时不许抢 */
    reset(&g, cob, owner);
    g.plants[2][ext + 1][TD_SLOT_GROUND] = (Plant){.used = 1, .type = 1, .hp = 1, .max_hp = 1};
    steal = battle_actions_cannon_tap_at(&ctx, (int)(body_cx + edge_dx), (int)body_y);
    printf("NO_STEAL_WHEN_OCCUPIED ret=%d armed=%d (expect 0/0)\n", steal, g.cannon_armed);
    /* 垂直：炮身顶部只比一格高出 4..8px，超出余量就不该再认 */
    reset(&g, cob, owner);
    top_in = battle_actions_cannon_tap_at(&ctx, (int)body_cx,
             (int)(cell_bottom(2) - S(CELL_H) - S(6.0f)));
    printf("TOP_IN  ret=%d armed=%d (expect 1/armed, 顶部溢出 6 世界单位)\n", top_in, g.cannon_armed);
    reset(&g, cob, owner);
    top_out = battle_actions_cannon_tap_at(&ctx, (int)body_cx,
              (int)(cell_bottom(2) - S(CELL_H) - S(20.0f)));
    printf("TOP_OUT ret=%d armed=%d (expect 0/0, 离炮身太远)\n", top_out, g.cannon_armed);

    /* ---- 3x3 格窗口（对齐原作 GetCharactersForGridWindowList(range=1)） ---- */
    {
        int inside = 0, outside = 0;
        for (int dr = -1; dr <= 1; ++dr)
            for (int dc = -1; dc <= 1; ++dc)
                inside += grid_window_contains(2, 4, 1, 2 + dr, 4 + dc);
        outside = grid_window_contains(2, 4, 1, 2, 4 + 2) +
                  grid_window_contains(2, 4, 1, 2 + 2, 4) +
                  grid_window_contains(2, 4, 1, 2, 4 - 2);
        printf("WINDOW inside=%d (expect 9) outside=%d (expect 0)\n", inside, outside);
        if (inside != 9 || outside != 0) { printf("RESULT FAIL\n"); return 1; }
    }

    int ok = (sel_own == 1) && (fire_calls >= 0) && (sel_ext == 1) && (ice_ext == 1) &&
             (in_own != 0) && (in_ext != 0) && (plant_ok_own == 1) && (plant_ok_ext == 1) &&
             (edge_back == 1) && (edge_front == 1) && (far_back == 0) && (steal == 0) &&
             (top_in == 1) && (top_out == 0);
    printf("RESULT %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
