/* shovel_release_probe.c —— v148 宿主探针：铲子拖选「只选不铲，抬手才落铲」。
 *
 * 用户 2026-11-09 报：拖选被做成了「拖到哪里铲到哪里」，他要的是
 * 「只在松开手的一瞬间把选中的植物铲掉」。也就是一次手势 = 一次选目标，
 * 途中划过多少植物都不动，抬手那一格才结算。
 *
 * 探针直接驱动 battle_input_update() 的 tap / holding / released 三帧，
 * 只锁输入层的控制流（动作层 dig 语义另有测试），因此把 battle_actions_*
 * 换成最小替身：
 *   · battle_actions_shovel_plant_at —— 只认地面槽，够表达「有植物 / 空格」；
 *   · battle_actions_dig —— 把 used 清 0 并记一次 dig 次数；
 *   · 其余（种植 / 收阳光 / 炮）一律返回 0，不干扰这一手的判定。
 *
 * 编译见 tools/pvztool/tests/test_shovel_release_v148.py。
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "battle_input.h"
#include "battle_geometry.h"
#include "battle_common.h"
#include "orig/td_plant.h"

/* battle.c 里定义的坐标常量（宿主探针必须自己给一份）。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, GRID_X = 260.0f;
float CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;

Game g;
static TowerDefenseLevelConfig level;
static int dig_calls;

/* ---------------- 替身 ---------------- */
const TowerDefensePlantRow *pdef(int type) {
    if (type <= 0 || type > TD_PLANT_COUNT) return &TD_PLANTS[0];
    return &TD_PLANTS[type - 1];
}
void audio_sfx_play(const char *name) { (void)name; }
int victory_collect(VictorySequence *v, float time) { (void)v; (void)time; return 0; }

const Plant *battle_actions_shovel_plant_at(const Game *w, int r, int c) {
    if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return NULL;
    return w->plants[r][c][TD_SLOT_GROUND].used
               ? &w->plants[r][c][TD_SLOT_GROUND] : NULL;
}
int battle_actions_dig(BattleActions *a, int r, int c) {
    if (!battle_actions_shovel_plant_at(a->world, r, c)) return 0;
    a->world->plants[r][c][TD_SLOT_GROUND].used = 0;
    dig_calls++;
    return 1;
}
void battle_actions_clear_focus(Game *w) {
    if (!w) return;
    w->card_focus = 0; w->selected_packet = 0; w->drag_mode = 0;
}
int battle_actions_plant(BattleActions *a, int r, int c) { (void)a; (void)r; (void)c; return 0; }
int battle_actions_cursor(BattleActions *a) { (void)a; return 0; }
void battle_actions_collect_all(BattleActions *a) { (void)a; }
int battle_actions_collect_sun_point(BattleActions *a, int x, int y) { (void)a; (void)x; (void)y; return 0; }
int battle_actions_collect_packet_point(BattleActions *a, int x, int y) { (void)a; (void)x; (void)y; return 0; }
int battle_actions_collect_coin_point(BattleActions *a, int x, int y) { (void)a; (void)x; (void)y; return 0; }
int battle_actions_cannon_tap(BattleActions *a, int r, int c) { (void)a; (void)r; (void)c; return 0; }
int battle_actions_cannon_tap_at(BattleActions *a, int x, int y) { (void)a; (void)x; (void)y; return 0; }
void battle_actions_cancel_cannon(BattleActions *a) { (void)a; }
void battle_actions_preplant(Game *w, int t, int r, int c) { (void)w; (void)t; (void)r; (void)c; }
void battle_actions_apply_preplants(Game *w, const char *n) { (void)w; (void)n; }
int battle_actions_preplant_blocker(const char *n, float *hp, int *k) {
    (void)n; (void)hp; (void)k; return 0;
}

/* ---------------- 驱动 ---------------- */
static int cheat_no(void) { return 0; }
static int cheat_hp(void) { return 1; }
static int repeat_none(unsigned int m) { (void)m; return 0; }
static const BattleInputButtons no_buttons = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static const BattleInputServices services = {
    &no_buttons, repeat_none, {cheat_no, cheat_no, cheat_hp}
};

static void plant_put(int r, int c) {
    Plant *p = &g.plants[r][c][TD_SLOT_GROUND];
    p->used = 1; p->type = 1; p->row = r; p->col = c; p->slot = TD_SLOT_GROUND;
    p->hp = p->max_hp = 300.0f;
}
static int alive(int r, int c) { return g.plants[r][c][TD_SLOT_GROUND].used; }

static void reset(void) {
    memset(&g, 0, sizeof g);
    g.state = ST_PLAY;
    g.rows = 5;
    g.shovel = 1;                       /* 铲子已拿在手里 */
    for (int r = 0; r < 5; r++) g.mower_alive[r] = 1;
    plant_put(2, 3);
    plant_put(2, 4);
    dig_calls = 0;
}

/* 一帧：tap / holding / released 三个边沿各自独立置位，和真实采样一致。 */
static void frame(int tap, int tx, int ty, int holding, int hx, int hy,
                  int rel, int rx, int ry) {
    BattleInputFrame f;
    int hp = 1;
    memset(&f, 0, sizeof f);
    f.tap = tap;        f.tap_x = tx;   f.tap_y = ty;
    f.holding = holding; f.hold_x = hx; f.hold_y = hy;
    f.released = rel;   f.rel_x = rx;   f.rel_y = ry;
    f.pointer_x = holding ? hx : tx;
    f.pointer_y = holding ? hy : ty;
    (void)battle_input_update(&g, &level, 0.0f, &f, &hp, &services);
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    memset(&level, 0, sizeof level);
    level.lineMask = 31;
    level.plantMask = 31;

    /* ---- 1) 拖过 (2,3) 到 (2,4)：途中一格都不铲，松手只铲落点 ---------- */
    reset();
    frame(1, (int)cell_cx(3), (int)cell_cy(2), 1, (int)cell_cx(3), (int)cell_cy(2), 0, 0, 0);
    assert(alive(2, 3) && alive(2, 4));        /* 按下不落铲 */
    frame(0, 0, 0, 1, (int)cell_cx(4), (int)cell_cy(2), 0, 0, 0);
    assert(alive(2, 3) && alive(2, 4));        /* 划过 (2,4) 也不落铲 */
    printf("drag  press/keep: alive(2,3)=%d alive(2,4)=%d dig_calls=%d\n",
           alive(2, 3), alive(2, 4), dig_calls);
    assert(dig_calls == 0);

    frame(0, 0, 0, 0, 0, 0, 1, (int)cell_cx(4), (int)cell_cy(2));
    printf("drag  release@(2,4): alive(2,3)=%d alive(2,4)=%d dig_calls=%d shovel=%d\n",
           alive(2, 3), alive(2, 4), dig_calls, g.shovel);
    assert(!alive(2, 4));                      /* 落点被铲 */
    assert(alive(2, 3));                       /* 途中划过的不动 */
    assert(dig_calls == 1);                    /* 一手只铲一株 */
    assert(g.shovel == 0);                     /* 铲到就收铲子 */

    /* ---- 2) 划过植物、松手在空地：什么都不铲，铲子留在手里 -------------- */
    reset();
    frame(1, (int)cell_cx(1), (int)cell_cy(1), 1, (int)cell_cx(1), (int)cell_cy(1), 0, 0, 0);
    frame(0, 0, 0, 1, (int)cell_cx(3), (int)cell_cy(2), 0, 0, 0);   /* 从 (2,3) 上划过 */
    frame(0, 0, 0, 0, 0, 0, 1, (int)cell_cx(2), (int)cell_cy(1));   /* 抬在空地 */
    printf("pass  release@empty: alive(2,3)=%d dig_calls=%d shovel=%d\n",
           alive(2, 3), dig_calls, g.shovel);
    assert(alive(2, 3) && alive(2, 4));
    assert(dig_calls == 0);
    assert(g.shovel == 1);                     /* 没铲到，铲子继续拿着 */

    /* ---- 3) 原地按一下（点铲）：按下抬起同格，仍然要铲 ------------------ */
    reset();
    frame(1, (int)cell_cx(3), (int)cell_cy(2), 1, (int)cell_cx(3), (int)cell_cy(2), 0, 0, 0);
    assert(alive(2, 3));
    frame(0, 0, 0, 0, 0, 0, 1, (int)cell_cx(3), (int)cell_cy(2));
    printf("tap   release@same: alive(2,3)=%d dig_calls=%d shovel=%d\n",
           alive(2, 3), dig_calls, g.shovel);
    assert(!alive(2, 3) && dig_calls == 1 && g.shovel == 0);
    assert(alive(2, 4));                       /* 邻格不该被连累 */

    /* ---- 4) 松手在草坪外：不铲，铲子留在手里 ---------------------------- */
    reset();
    frame(1, (int)cell_cx(3), (int)cell_cy(2), 1, (int)cell_cx(3), (int)cell_cy(2), 0, 0, 0);
    frame(0, 0, 0, 0, 0, 0, 1, 600, 5);        /* y=5 是顶部 UI，不在草坪上 */
    printf("off   release@ui: alive(2,3)=%d dig_calls=%d shovel=%d\n",
           alive(2, 3), dig_calls, g.shovel);
    assert(alive(2, 3) && dig_calls == 0 && g.shovel == 1);

    puts("PASS v148 shovel drag only selects, release digs one cell, mid-path untouched");
    return 0;
}
