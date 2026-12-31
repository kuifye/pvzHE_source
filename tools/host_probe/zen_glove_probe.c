/* zen_glove_probe.c —— v161 禅境花园「手套移栽」逻辑探针（纯 C，不依赖 Vita）
 *
 * 编译（仓库根）：
 *   cc -std=c11 -I native/src -o /tmp/zen_glove_probe \
 *      tools/host_probe/zen_glove_probe.c native/src/zen/zen_model.c
 *
 * 验证的是 zen_move 与原版 ZenGarden::MovePlant 同口径：
 *   - 只能搬到本花园的合法空格（原作断言 TOPPLANT_ANY == nullptr，不交换）
 *   - 搬完格坐标变了，而年龄/需求/喂养计数/生产倒计时等盆栽状态必须原样保留
 *   - 同格 / 目标格有植物 / 非网格坐标 / 跨花园 一律失败且不改任何状态
 */
#include <stdio.h>
#include <string.h>
#include "zen/zen_garden.h"

static int failures;
#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); failures++; } \
    else printf("ok:   %s\n", msg); \
} while (0)

static int64_t fake_now = 1000000;
static int64_t fake_time(void) { return fake_now; }

/* 找当前花园里第一个空着的网格格；找不到返回 0 */
static int find_free_cell(int skip_gx, int skip_gy, int *gx, int *gy) {
    int count;
    const ZenGrid *t = zen_grid_table(&count);
    for (int i = 0; i < count; i++) {
        if (t[i].gx == skip_gx && t[i].gy == skip_gy) continue;
        if (zen_find_at(t[i].gx, t[i].gy) < 0) { *gx = t[i].gx; *gy = t[i].gy; return 1; }
    }
    return 0;
}

int main(void) {
    zen_set_time_source(fake_time);
    zen_set_save_path("/tmp/zen_glove_probe.dat");

    /* ---- 1) 搬到本花园的空格：坐标变了，状态不变 ---- */
    zen_init();
    int i0 = zen_place(0, ZEN_GARDEN_MAIN);
    CHECK(i0 == 0, "place one plant in greenhouse");
    ZenPotted *p = &zen.plants[0];
    p->age = ZEN_AGE_MEDIUM;
    p->times_fed = 2;
    p->feedings_per_grow = 4;
    p->need = ZEN_NEED_BUGSPRAY;
    p->launch_counter = 1234;
    int old_x = p->x, old_y = p->y;
    int gx = -1, gy = -1;
    CHECK(find_free_cell(old_x, old_y, &gx, &gy), "found a free cell");

    CHECK(zen_move(0, gx, gy) == 1, "move to free cell succeeds");
    CHECK(zen.plants[0].x == gx && zen.plants[0].y == gy, "grid coords updated");
    CHECK(zen.plants[0].age == ZEN_AGE_MEDIUM, "age survives move");
    CHECK(zen.plants[0].times_fed == 2 && zen.plants[0].feedings_per_grow == 4,
          "feeding counters survive move");
    CHECK(zen.plants[0].need == ZEN_NEED_BUGSPRAY, "need survives move");
    CHECK(zen.plants[0].launch_counter == 1234, "production counter survives move");
    CHECK(zen.count == 1, "plant count unchanged");

    /* 搬走后原位变空、新位置能查到同一株 */
    CHECK(zen_find_at(old_x, old_y) < 0, "old cell is now empty");
    CHECK(zen_find_at(gx, gy) == 0, "new cell resolves to the same plant");

    /* ---- 2) 同格 -> 失败（轻点原格的语义） ---- */
    CHECK(zen_move(0, gx, gy) == 0, "move to same cell rejected");
    CHECK(zen.plants[0].x == gx && zen.plants[0].y == gy, "same-cell move leaves coords");

    /* ---- 3) 目标格已被别的植物占着 -> 失败，且不交换 ---- */
    int i1 = zen_place(1, ZEN_GARDEN_MAIN);
    CHECK(i1 == 1, "place second plant");
    int a_x = zen.plants[0].x, a_y = zen.plants[0].y;
    int b_x = zen.plants[1].x, b_y = zen.plants[1].y;
    CHECK(zen_move(0, b_x, b_y) == 0, "move onto occupied cell rejected");
    CHECK(zen.plants[0].x == a_x && zen.plants[0].y == a_y, "source plant not moved");
    CHECK(zen.plants[1].x == b_x && zen.plants[1].y == b_y, "target plant not swapped");

    /* ---- 4) 非网格坐标 -> 失败 ---- */
    CHECK(zen_move(0, 99, 99) == 0, "invalid grid rejected");
    CHECK(zen.plants[0].x == a_x && zen.plants[0].y == a_y, "invalid move leaves coords");

    /* ---- 5) 越界下标 -> 失败 ---- */
    CHECK(zen_move(-1, a_x, a_y) == 0, "negative index rejected");
    CHECK(zen_move(999, a_x, a_y) == 0, "out-of-range index rejected");

    /* ---- 6) 不是当前花园的盆栽 -> 失败 ---- */
    int shroom = zen_place(0, ZEN_GARDEN_MUSHROOM);
    CHECK(shroom >= 0, "place plant in mushroom garden");
    CHECK(zen.garden == ZEN_GARDEN_MAIN, "camera still on greenhouse");
    int free_gx = -1, free_gy = -1;
    CHECK(find_free_cell(a_x, a_y, &free_gx, &free_gy), "found a free greenhouse cell");
    /* 当前花园是温室，搬到蘑菇园的网格坐标必须被拒（zen_move 先夹 p->garden == zen.garden） */
    CHECK(zen_move(shroom, free_gx, free_gy) == 0, "other garden's plant rejected");

    /* ---- 7) 切到蘑菇园后可以搬自己花园的那株 ---- */
    zen.garden = ZEN_GARDEN_MUSHROOM;
    int m_count;
    const ZenGrid *mt = zen_grid_table(&m_count);
    int mx = -1, my = -1;
    for (int i = 0; i < m_count; i++)
        if (zen_find_at(mt[i].gx, mt[i].gy) < 0) { mx = mt[i].gx; my = mt[i].gy; break; }
    CHECK(mx >= 0, "found a free mushroom cell");
    int m_oldx = zen.plants[shroom].x, m_oldy = zen.plants[shroom].y;
    CHECK(zen_move(shroom, mx, my) == 1, "move inside mushroom garden succeeds");
    CHECK(zen.plants[shroom].x == mx && zen.plants[shroom].y == my, "mushroom coords updated");
    CHECK(!(m_oldx == mx && m_oldy == my), "mushroom move actually changed cell");

    /* ---- 8) 移动会置脏，存档能记住新坐标 ---- */
    zen.dirty = 0;
    zen.garden = ZEN_GARDEN_MAIN;
    int save_gx = -1, save_gy = -1;
    CHECK(find_free_cell(zen.plants[0].x, zen.plants[0].y, &save_gx, &save_gy), "free cell for save test");
    CHECK(zen_move(0, save_gx, save_gy) == 1, "move for save test");
    CHECK(zen.dirty == 1, "move marks state dirty");
    CHECK(zen_save() == 1, "save after move");
    int want_x = zen.plants[0].x, want_y = zen.plants[0].y;
    zen_init();
    CHECK(zen_load() == 1, "load after move");
    CHECK(zen.plants[0].x == want_x && zen.plants[0].y == want_y, "saved grid coords restored");

    printf("\n%s (%d failure%s)\n", failures ? "FAILED" : "ALL PASS",
           failures, failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
