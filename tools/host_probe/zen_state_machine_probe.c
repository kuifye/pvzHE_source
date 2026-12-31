/* zen_state_machine_probe.c —— 禅境花园 FULL 植物跨天需求刷新（v117）
 *
 * 编译（仓库根）：
 *   cc -std=c11 -I native/src -o /tmp/zen_sm \
 *      tools/host_probe/zen_state_machine_probe.c native/src/zen/zen_model.c
 *
 * 背景：原版 ZenGardenUpdate()（ZenGarden.cpp:1766）每帧调 UpdatePlantNeeds()，
 * 移植版以前只在 6 个事件点调 zen_refresh_needs()。FULL 植物喂满水、
 * 虫剂/留声机需求未满足就跨天时，should_refresh_need() 会让 zen_get_need()
 * 直接返回 NONE，而 times_fed 仍是满的 -> 没气泡、不发光、不产币、工具全被拒。
 *
 * 本探针真编译 zen_model.c，用假时钟把同一个初始状态跑两遍：
 *   OLD = 只 zen_tick()                （修复前，应卡死）
 *   NEW = zen_refresh_needs(); zen_tick() （修复后 scene_zen.c::zen_update）
 * 并验证 NEW 之后能重新浇水 -> 出现虫剂/音乐需求 -> 满足后重新发光产币，
 * 且每帧刷新不会把刚浇的水计数反复清零。
 */
#include <stdio.h>
#include <string.h>
#include "zen/zen_garden.h"
#include "orig/td_plant.h"

static int64_t T;
static int64_t fake_time(void) { return T; }

/* v122：掉币改为「实体币入队、点击才入账」，探针只关心总收益，
 * 把已入账 + 队列里未拾取的一起算。 */
static int total_coins(void) { return zen.earned_coins + zen_pending_coin_value(); }

static const char *need_name(int n) {
    switch (n) {
    case ZEN_NEED_NONE:       return "NONE";
    case ZEN_NEED_WATER:      return "WATER";
    case ZEN_NEED_FERTILIZER: return "FERT";
    case ZEN_NEED_BUGSPRAY:   return "BUG";
    case ZEN_NEED_PHONOGRAPH: return "PHONO";
    }
    return "?";
}
static int tool_of(int n) {
    switch (n) {
    case ZEN_NEED_WATER:      return ZEN_TOOL_WATER;
    case ZEN_NEED_FERTILIZER: return ZEN_TOOL_FERTILIZER;
    case ZEN_NEED_BUGSPRAY:   return ZEN_TOOL_BUGSPRAY;
    case ZEN_NEED_PHONOGRAPH: return ZEN_TOOL_PHONOGRAPH;
    }
    return -1;
}

/* 修复后 scene_zen.c::zen_update() 的每帧顺序：先刷新需求，再产币 */
static void frame_new(void) { zen_refresh_needs(); zen_tick(); }
/* 修复前：只有产币 */
static void frame_old(void) { zen_tick(); }

/* 构造「FULL + 已喂满水 + 虫剂/留声机需求待满足」的初始状态 */
static int setup_pending(void) {
    T = 1700000000LL;
    zen_init();
    int seed = -1;
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (!zen_is_nocturnal(i) && !zen_is_aquatic(i)) { seed = i; break; }
    if (seed < 0) return -1;
    int x = zen_place(seed, ZEN_GARDEN_MAIN);
    if (x < 0) return -1;

    /* 一路按需求提示用工具，推到 FULL */
    for (int s = 0; s < 60; s++) {
        int n = zen_get_need(&zen.plants[x]);
        if (n == ZEN_NEED_NONE) { T += 3601; continue; }   /* 施肥后的 1h 冷却 */
        zen_apply_tool(x, tool_of(n));
        T += 20;                                            /* >15s 才再次口渴 */
        if (zen.plants[x].age == ZEN_AGE_FULL) break;
    }
    /* FULL 之后继续浇水喂满，但故意不满足虫剂/音乐需求 */
    for (int s = 0; s < 30; s++) {
        int n = zen_get_need(&zen.plants[x]);
        if (n == ZEN_NEED_NONE) { T += 3601; continue; }
        if (n != ZEN_NEED_WATER) break;
        zen_apply_tool(x, ZEN_TOOL_WATER);
        T += 20;
        if (zen.plants[x].times_fed >= zen.plants[x].feedings_per_grow) { T += 20; break; }
    }
    return x;
}

static void dump(const char *tag, int x) {
    ZenPotted *p = &zen.plants[x];
    printf("%-22s T=%-11ld age=%d stored=%-5s need=%-5s fed=%d/%d coins=%d vis=%d\n",
           tag, (long)T, p->age, need_name(p->need), need_name(zen_get_need(p)),
           p->times_fed, p->feedings_per_grow, zen.earned_coins, zen_effect_state(x));
}

int main(void) {
    zen_set_time_source(fake_time);
    int ok = 1;

    /* ---------- 对照 1：修复前（只 tick）应卡死 ---------- */
    int xo = setup_pending();
    if (xo < 0) { printf("SETUP FAILED\n"); return 1; }
    dump("OLD_PENDING", xo);
    int fpg_o = zen.plants[xo].feedings_per_grow;
    T += 86400 + 10;                                  /* 跨 1 天 */
    int coins_o = total_coins();
    for (int k = 0; k < 300; k++) frame_old();
    dump("OLD_CROSS_DAY", xo);
    int old_stuck = (zen_get_need(&zen.plants[xo]) == ZEN_NEED_NONE) &&
                    (zen.plants[xo].times_fed == fpg_o) &&
                    (total_coins() == coins_o);
    printf("OLD_STUCK %s (expect yes: no need / no coins / fed still full)\n",
           old_stuck ? "yes" : "NO");
    if (!old_stuck) ok = 0;

    /* ---------- 对照 2：修复后（每帧 refresh+tick）应恢复 ---------- */
    int xn = setup_pending();
    if (xn < 0) { printf("SETUP FAILED\n"); return 1; }
    dump("NEW_PENDING", xn);
    T += 86400 + 10;
    int coins_n = total_coins();
    for (int k = 0; k < 300; k++) frame_new();
    dump("NEW_CROSS_DAY", xn);
    int new_recovered = (zen_get_need(&zen.plants[xn]) == ZEN_NEED_WATER) &&
                        (zen.plants[xn].times_fed == 0) &&
                        (total_coins() == coins_n);
    printf("NEW_RECOVERED %s (expect yes: WATER / fed=0 / no stray coin)\n",
           new_recovered ? "yes" : "NO");
    if (!new_recovered) ok = 0;

    /* ---------- 恢复后：重新浇水 -> 虫剂/音乐需求 -> 满足 -> 再发光产币 ---------- */
    int watered = 0, reached_need = 0;
    for (int s = 0; s < 40; s++) {
        frame_new();                                   /* 每帧刷新，验证不会清掉刚浇的水 */
        int n = zen_get_need(&zen.plants[xn]);
        if (n == ZEN_NEED_WATER) {
            zen_apply_tool(xn, ZEN_TOOL_WATER);
            watered++;
            T += 20;
        } else if (n == ZEN_NEED_BUGSPRAY || n == ZEN_NEED_PHONOGRAPH) {
            reached_need = n;
            break;
        } else {
            T += 20;
        }
    }
    dump("NEW_REWATERED", xn);
    printf("REWATER watered=%d need=%s (expect >=3 and BUG/PHONO)\n",
           watered, reached_need ? need_name(reached_need) : "NONE");
    int ok_rewater = (watered >= 3) &&
                     (reached_need == ZEN_NEED_BUGSPRAY || reached_need == ZEN_NEED_PHONOGRAPH) &&
                     (zen.plants[xn].times_fed >= zen.plants[xn].feedings_per_grow);
    if (!ok_rewater) ok = 0;

    int ok_happy = 0, ok_produce = 0;
    if (reached_need) {
        zen_apply_tool(xn, reached_need == ZEN_NEED_BUGSPRAY
                            ? ZEN_TOOL_BUGSPRAY : ZEN_TOOL_PHONOGRAPH);
        frame_new();
        dump("NEW_REHAPPY", xn);
        ok_happy = (zen_effect_state(xn) == ZEN_VIS_HAPPY);
        printf("REHAPPY %s (expect yes)\n", ok_happy ? "yes" : "NO");
        if (!ok_happy) ok = 0;

        zen.plants[xn].launch_counter = 5;
        int c2 = total_coins();
        for (int k = 0; k < 20; k++) frame_new();
        ok_produce = (total_coins() > c2);
        printf("REPRODUCE delta=%d %s (expect >0)\n",
               total_coins() - c2, ok_produce ? "yes" : "NO");
        if (!ok_produce) ok = 0;
    }

    printf("RESULT %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
