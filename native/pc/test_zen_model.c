/* test_zen_model.c —— 禅境花园逻辑层 PC 单测（不依赖 Vita/SDL）
 *
 * 编译（在仓库根）：
 *   cc -std=c11 -I native/src -o /tmp/test_zen native/src/zen/zen_model.c native/pc/test_zen_model.c
 *   ./test_zen
 *
 * 验证的是从 ZenGarden.cpp 转写的规则：浇水窗口、成长链、每日需求刷新、
 * 巧克力、卖价、存档往返、网格命中。
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "zen/zen_garden.h"

static int64_t fake_now;
static int64_t fake_time(void) { return fake_now; }

static int failures;
#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); failures++; } \
    else printf("ok:   %s\n", msg); \
} while (0)

static int s_dummy_unused;  /* 保留占位，避免 -Wunused 噪音 */

/* v122：禅境掉币改成「实体币 + 点击拾取」，模型层只入队。单测关心的是
 * 「这一下到底该给多少钱」，所以把已经入账的和还在队列里的加在一起看。 */
static int total_coins(void) { return zen.earned_coins + zen_pending_coin_value(); }

/* v261：按属性挑一个种子（蘑菇 / 水生）。表里两类都有，找不到返回 -1。 */
static int find_seed(int want_nocturnal, int want_aquatic) {
    for (int i = 0; i < 400; i++) {
        if (zen_is_nocturnal(i) != want_nocturnal) continue;
        if (zen_is_aquatic(i) != want_aquatic) continue;
        return i;
    }
    return -1;
}

/* v261：在指定园子里找一个空格（zen_grid_table 取的是当前镜头园，先切过去）。 */
static int free_cell(int garden, int *gx, int *gy) {
    int count;
    zen.garden = garden;
    const ZenGrid *t = zen_grid_table(&count);
    for (int k = 0; k < count; k++)
        if (zen_find_at_in(garden, t[k].gx, t[k].gy) < 0) { *gx = t[k].gx; *gy = t[k].gy; return 1; }
    return 0;
}

int main(void) {
    zen_set_time_source(fake_time);
    zen_set_save_path("/tmp/zen_test.dat");
    fake_now = 1000000;

    /* --- 放置 --- */
    zen_init();
    CHECK(zen.count == 0, "init empty");
    int i0 = zen_place(0, ZEN_GARDEN_MAIN);
    CHECK(i0 == 0, "place first plant");
    CHECK(zen.plants[0].age == ZEN_AGE_SPROUT, "starts as sprout");
    CHECK(zen.plants[0].feedings_per_grow >= 3 && zen.plants[0].feedings_per_grow <= 5, "feedings 3..5");

    /* 温室满 32 格后拒绝 */
    int placed = 1;
    for (int s = 1; s < 40 && placed < ZEN_MAX_PLANTS; s++)
        if (zen_place(s % 40, ZEN_GARDEN_MAIN) >= 0) placed++;
    CHECK(zen.count == ZEN_MAX_PLANTS, "greenhouse fills to 32");
    CHECK(zen_place(5, ZEN_GARDEN_MAIN) == -1, "reject when full");

    /* 场景延迟发币：浇水生效，金币队列不在开始动画时增长。 */
    zen_init();
    int deferred = zen_place(0, ZEN_GARDEN_MAIN);
    zen.plants[deferred].age = ZEN_AGE_SMALL;
    zen.plants[deferred].last_watered = fake_now - 16;
    int before_deferred = total_coins();
    CHECK(zen_apply_water_deferred(deferred) == 1, "deferred water accepted");
    CHECK(zen.plants[deferred].times_fed == 1, "deferred water updates plant");
    CHECK(total_coins() == before_deferred, "deferred water does not pay before animation");
    CHECK(zen_apply_water_deferred(deferred) == 0, "second deferred water rejected");

    /* --- 浇水窗口 --- */
    zen_init();
    int p = zen_place(0, ZEN_GARDEN_MAIN);
    zen.plants[p].age = ZEN_AGE_SMALL;
    zen.plants[p].feedings_per_grow = 3;
    fake_now = 1000000;
    zen.plants[p].last_watered = fake_now;          /* 刚浇过 */
    CHECK(zen_get_need(&zen.plants[p]) == ZEN_NEED_NONE, "not thirsty right after watering");
    fake_now += 16;                                  /* >15s */
    CHECK(zen_get_need(&zen.plants[p]) == ZEN_NEED_WATER, "thirsty after 16s");
    CHECK(zen_apply_tool(p, ZEN_TOOL_FERTILIZER) == 0, "fertilizer rejected while need=water");
    CHECK(zen_apply_tool(p, ZEN_TOOL_WATER) == 1, "water accepted");
    CHECK(zen.plants[p].times_fed == 1, "times_fed incremented");
    zen.plants[p].times_fed = 3;                     /* 浇满 */
    fake_now += 16;
    CHECK(zen_get_need(&zen.plants[p]) == ZEN_NEED_FERTILIZER, "needs fertilizer after full watering");
    int coins_before = total_coins();
    CHECK(zen_apply_tool(p, ZEN_TOOL_FERTILIZER) == 1, "fertilizer accepted");
    CHECK(zen.plants[p].age == ZEN_AGE_MEDIUM, "age up to medium");
    CHECK(total_coins() == coins_before + 2 * ZEN_COIN_GOLD, "medium fertilize pays 2 gold");

    /* --- 每日需求刷新 + 满足（原版：满足后当日不再要，次日才重新要） --- */
    zen_init();
    p = zen_place(0, ZEN_GARDEN_MAIN);
    zen.plants[p].age = ZEN_AGE_FULL;
    zen.plants[p].last_watered = fake_now - 3601;    /* 1 小时前浇过 */
    zen.plants[p].last_fertilized = fake_now - 7200;
    zen.plants[p].last_fulfilled = fake_now - 90000; /* 上次满足在昨天 */
    zen_refresh_needs();
    CHECK(zen.plants[p].need == ZEN_NEED_NONE, "non-aquatic refresh clears need");
    fake_now += 16;
    CHECK(zen_get_need(&zen.plants[p]) == ZEN_NEED_WATER, "full plant wants water (fulfilled yesterday)");
    zen.plants[p].times_fed = zen.plants[p].feedings_per_grow;   /* 成株已浇满，浇水直接触发新需求 */
    CHECK(zen_apply_tool(p, ZEN_TOOL_WATER) == 1, "water full plant");
    CHECK(zen.plants[p].need == ZEN_NEED_BUGSPRAY || zen.plants[p].need == ZEN_NEED_PHONOGRAPH,
          "full plant gains bug/phonograph need");
    /* 原版 GetPlantsNeed：刚浇过 15s 内先返回 NONE，存的 need 稍后才浮现 */
    fake_now += 16;
    int need = zen_get_need(&zen.plants[p]);
    CHECK(need == ZEN_NEED_BUGSPRAY || need == ZEN_NEED_PHONOGRAPH, "stored need surfaces after 15s");
    CHECK(zen_apply_tool(p, need == ZEN_NEED_BUGSPRAY ? ZEN_TOOL_BUGSPRAY : ZEN_TOOL_PHONOGRAPH) == 1,
          "matching fulfill tool works");
    CHECK(zen.plants[p].need == ZEN_NEED_NONE, "need cleared after fulfill");
    CHECK(zen_effect_state(p) == ZEN_VIS_HAPPY, "happy visual state");
    fake_now += 10;
    CHECK(zen_get_need(&zen.plants[p]) == ZEN_NEED_NONE, "no new need same day");

    /* --- 巧克力 --- */
    CHECK(zen_apply_tool(p, ZEN_TOOL_CHOCOLATE) == 1, "chocolate on happy full plant");
    CHECK(zen.plants[p].launch_counter == 60, "chocolate resets launch counter");
    CHECK(zen_apply_tool(p, ZEN_TOOL_CHOCOLATE) == 0, "no double chocolate");
    fake_now += 301;
    /* 原版：巧克力 5 分钟高潮期过后，当日满足窗口内可以再喂 */
    CHECK(zen_apply_tool(p, ZEN_TOOL_CHOCOLATE) == 1, "chocolate re-appliable after 5min window");

    /* --- 生产 tick --- */
    zen_init();
    p = zen_place(0, ZEN_GARDEN_MAIN);
    zen.plants[p].age = ZEN_AGE_FULL;
    zen.plants[p].last_fulfilled = fake_now;
    zen.plants[p].launch_counter = 10;
    int coins0 = total_coins();
    for (int t = 0; t < 10; t++) zen_tick();
    CHECK(total_coins() > coins0, "production pays coins when counter hits 0");

    /* --- 夜间植物分类守卫 --- */
    CHECK(zen_is_nocturnal(-1) == 0, "nocturnal guard for bad seed");
    CHECK(zen_is_aquatic(-1) == 0, "aquatic guard for bad seed");

    /* --- 卖价 --- */
    zen_init();
    p = zen_place(0, ZEN_GARDEN_MAIN);
    zen.plants[p].age = ZEN_AGE_SPROUT;
    CHECK(zen_sell_price(&zen.plants[p]) == 150, "sprout sells 150");
    zen.plants[p].age = ZEN_AGE_SMALL;
    CHECK(zen_sell_price(&zen.plants[p]) == 300, "small sells 300");
    zen.plants[p].age = ZEN_AGE_MEDIUM;
    CHECK(zen_sell_price(&zen.plants[p]) == 500, "medium sells 500");
    zen.plants[p].age = ZEN_AGE_FULL;
    int price = zen_sell(p);
    CHECK(price == 800 || price == 1000, "full sells 800/1000");
    CHECK(zen.count == 0, "sell removes plant");

    /* --- 存档往返 --- */
    zen_init();
    zen_place(3, ZEN_GARDEN_MAIN);
    zen_place(7, ZEN_GARDEN_MUSHROOM);
    zen.plants[0].age = ZEN_AGE_FULL;
    zen.plants[0].last_watered = 123456789;
    zen.tree_height = 12;
    zen.snail_wake_until = 1000040;
    zen.snail_chocolate_until = 1003600;
    CHECK(zen_save() == 1, "save ok");
    zen_init();
    CHECK(zen_load() == 1, "load ok");
    CHECK(zen.count == 2, "loaded count 2");
    CHECK(zen.plants[0].age == ZEN_AGE_FULL && zen.plants[0].last_watered == 123456789, "fields survive roundtrip");
    CHECK(zen.plants[1].garden == ZEN_GARDEN_MUSHROOM, "garden field survives");
    CHECK(zen.tree_height == 12 && zen.snail_wake_until == 1000040 &&
          zen.snail_chocolate_until == 1003600, "tree and snail state survives");
    remove("/tmp/zen_test.dat");

    /* --- v163 朝向 / v260 朝向永久化 ---
     * v260（用户 2026-11-13）：「不希望点击能切换朝向，而是让朝向永久化，
     * 植物在得到的时候就决定了朝向，二分之一朝左、二分之一朝右，不能切换。」
     * 所以 zen_flip() 已删除，这里只验证两件事：
     *   ① 朝向在 zen_place() 那一刻就已经定好，且两个方向都会出现；
     *   ② 写进 zen.dat 之后能原样读回来，不会自己变。
     * 「点了也不会变」由源码测试锁住（scene_zen.c 里不许再出现 zen_flip）。 */
    zen_init();
    {
        int n_left = 0, n_right = 0;
        for (int k = 0; k < 64; k++) {
            p = zen_place(k % 8, ZEN_GARDEN_MAIN);
            if (p < 0) break;                       /* 温室只有 32 格 */
            if (zen.plants[p].facing_left == 1) n_left++;
            else if (zen.plants[p].facing_left == 0) n_right++;
            else { CHECK(0, "facing is 0 or 1"); break; }
        }
        CHECK(n_left + n_right == ZEN_MAX_PLANTS, "facing decided for every potted plant");
        CHECK(n_left >= 8 && n_right >= 8, "facing random at place time (half each)");
    }
    zen_init();
    p = zen_place(0, ZEN_GARDEN_MAIN);
    CHECK(zen.plants[p].facing_left == 0 || zen.plants[p].facing_left == 1,
          "facing decided when potted");
    zen.plants[p].facing_left = 1;
    CHECK(zen_save() == 1, "save with facing");
    zen_init();
    CHECK(zen_load() == 1, "load with facing");
    CHECK(zen.count == 1 && zen.plants[0].facing_left == 1, "facing survives roundtrip");

    /* Current format rejects historical files; recovery uses current backups only. */
    remove("/tmp/zen_test.dat.bak");
    {
        FILE *f=fopen("/tmp/zen_test.dat","wb");unsigned int old[4]={0x5A454E44u,1,0,0};
        if(f){fwrite(old,sizeof(old),1,f);fclose(f);}
        zen_init();CHECK(zen_load()==0,"old garden layout rejected");
    }
    zen_init();zen_place(0,ZEN_GARDEN_MAIN);zen.tree_height=123;
    CHECK(zen_save()==1,"save current garden checkpoint");
    zen.tree_height=456;CHECK(zen_save()==1,"save garden with backup");
    {FILE *f=fopen("/tmp/zen_test.dat","wb");if(f){fputs("broken",f);fclose(f);}}
    zen_init();CHECK(zen_load()==1 && zen.tree_height==123,"damaged current garden recovers prior checkpoint");
    remove("/tmp/zen_test.dat");remove("/tmp/zen_test.dat.bak");remove("/tmp/zen_test.dat.tmp");

    /* --- 网格命中（v183：坐标从网格表动态取，调整格子位置后不再误报） --- */
    zen_init();
    int gx, gy;
    int gcount = 0;
    const ZenGrid *gt = zen_grid_table(&gcount);
    const ZenGrid *first = NULL, *last = NULL;
    for (int i = 0; i < gcount; i++) {
        if (gt[i].gx == 0 && gt[i].gy == 0) first = &gt[i];
        if (gt[i].gx == 7 && gt[i].gy == 3) last = &gt[i];
    }
    CHECK(first && zen_hit_grid(first->px, first->py, &gx, &gy) && gx == 0 && gy == 0,
          "grid hit first cell origin");
    CHECK(first && zen_hit_grid(first->px + 77, first->py + 82, &gx, &gy) && gx == 0 && gy == 0,
          "grid hit first cell corner");
    CHECK(first && !zen_hit_grid(first->px - 1, first->py - 1, &gx, &gy),
          "point outside all cells misses");
    CHECK(last && zen_hit_grid(last->px, last->py, &gx, &gy) && gx == 7 && gy == 3,
          "grid hit last cell");

    /* --- 时间快进 --- */
    zen_init();
    p = zen_place(0, ZEN_GARDEN_MAIN);
    zen.plants[p].age = ZEN_AGE_SMALL;
    zen.plants[p].last_watered = fake_now;
    fake_now += 100;
    CHECK(zen_get_need(&zen.plants[p]) == ZEN_NEED_WATER, "thirsty after 100s");
    zen_add_time_offset(86400);                      /* +1 天 */
    zen_refresh_needs();
    CHECK(zen.time_offset == 86400, "time offset applied");
    zen.time_offset = 0;

    /* --- v261：温室里蘑菇/水生封顶二阶段，搬进对应园子才继续长 --- */
    {
        int shroom = find_seed(1, 0);
        CHECK(shroom >= 0, "found a nocturnal seed");
        zen_init();
        int s0 = zen_place(shroom, ZEN_GARDEN_MAIN);
        CHECK(s0 >= 0, "place shroom in greenhouse");

        /* 幼苗期不受限 —— 用户口径「幼苗阶段无所谓」 */
        zen.plants[s0].age = ZEN_AGE_SPROUT;
        CHECK(zen_grow_gate(&zen.plants[s0]) == 0, "greenhouse sprout is not gated");

        /* 二阶段起停苗：不催需求、施肥也顶不动 */
        zen.plants[s0].age = ZEN_AGE_SMALL;
        CHECK(zen_grow_gate(&zen.plants[s0]) == ZEN_GARDEN_MUSHROOM,
              "small shroom in greenhouse wants mushroom garden");
        zen.plants[s0].times_fed = 99;
        zen.plants[s0].last_watered = 0;
        zen.plants[s0].last_fertilized = 0;
        zen.plants[s0].last_fulfilled = 0;
        fake_now = 1000000;
        CHECK(zen_get_need(&zen.plants[s0]) == ZEN_NEED_NONE, "gated shroom has no needs");
        CHECK(zen_apply_tool(s0, ZEN_TOOL_FERTILIZER) == 0, "fertilizer rejected while gated");
        CHECK(zen.plants[s0].age == ZEN_AGE_SMALL, "shroom stays small in greenhouse");

        /* 搬进蘑菇园：跨园落位成功，闸门解除，能继续长 */
        int tx = 0, ty = 0;
        CHECK(free_cell(ZEN_GARDEN_MUSHROOM, &tx, &ty), "mushroom garden has a free cell");
        CHECK(zen_move_to(s0, ZEN_GARDEN_MUSHROOM, tx, ty) == 1, "move shroom into mushroom garden");
        CHECK(zen.plants[s0].garden == ZEN_GARDEN_MUSHROOM, "shroom now belongs to mushroom garden");
        CHECK(zen_grow_gate(&zen.plants[s0]) == 0, "no gate inside mushroom garden");
        fake_now += 100;
        CHECK(zen_get_need(&zen.plants[s0]) == ZEN_NEED_FERTILIZER, "shroom wants fertilizer again");
        CHECK(zen_apply_tool(s0, ZEN_TOOL_FERTILIZER) == 1, "fertilizer accepted in mushroom garden");
        CHECK(zen.plants[s0].age == ZEN_AGE_MEDIUM, "shroom grows after the move");

        /* 水族馆只收水生；目标格必须空着 */
        CHECK(zen_move_to(s0, ZEN_GARDEN_AQUARIUM, 0, 0) == 0, "aquarium rejects non-aquatic");
        int s1 = zen_place(shroom, ZEN_GARDEN_MUSHROOM);
        CHECK(s1 >= 0, "second shroom placed");
        CHECK(zen_move_to(s1, ZEN_GARDEN_MUSHROOM, zen.plants[s0].x, zen.plants[s0].y) == 0,
              "occupied cell rejected");
    }
    {
        int aqua = find_seed(0, 1);
        CHECK(aqua >= 0, "found an aquatic seed");
        zen_init();
        int a0 = zen_place(aqua, ZEN_GARDEN_MAIN);
        CHECK(a0 >= 0, "place aquatic in greenhouse");
        zen.plants[a0].age = ZEN_AGE_SMALL;
        CHECK(zen_grow_gate(&zen.plants[a0]) == ZEN_GARDEN_AQUARIUM,
              "small aquatic in greenhouse wants aquarium");

        int ax = 0, ay = 0;
        CHECK(free_cell(ZEN_GARDEN_AQUARIUM, &ax, &ay), "aquarium has a free cell");
        CHECK(zen_move_to(a0, ZEN_GARDEN_AQUARIUM, ax, ay) == 1, "move aquatic into aquarium");
        CHECK(zen_grow_gate(&zen.plants[a0]) == 0, "no gate inside aquarium");

        /* 再搬回温室：幼苗期不拦 */
        int mx = 0, my = 0;
        CHECK(free_cell(ZEN_GARDEN_MAIN, &mx, &my), "greenhouse has a free cell");
        CHECK(zen_move_to(a0, ZEN_GARDEN_MAIN, mx, my) == 1, "move aquatic back to greenhouse");
        zen.plants[a0].age = ZEN_AGE_SPROUT;
        CHECK(zen_grow_gate(&zen.plants[a0]) == 0, "aquatic sprout not gated");
    }

    /* --- v265：独轮车跨园搬运（手套不能跨园，车辆是唯一通道） --- */
    {
        int shroom = find_seed(1, 0);
        zen_init();
        int c0 = zen_place(shroom, ZEN_GARDEN_MAIN);
        CHECK(c0 >= 0, "place plant for wheelbarrow");
        CHECK(zen_wheelbarrow_slot() == -1, "wheelbarrow starts empty");
        CHECK(zen_wheelbarrow_load(c0) == 1, "load plant into wheelbarrow");
        CHECK(zen.plants[c0].garden == ZEN_GARDEN_WHEELBARROW, "plant belongs to wheelbarrow");
        CHECK(zen_wheelbarrow_slot() == c0, "wheelbarrow reports the plant");
        CHECK(zen_wheelbarrow_load(c0) == 0, "already in the wheelbarrow is rejected");

        /* 车上的株不占任何园子的格、不冒需求 */
        CHECK(zen_find_at_in(ZEN_GARDEN_MAIN, 0, 0) < 0, "cart plant is not in any grid");
        CHECK(zen_find_at_in(ZEN_GARDEN_MUSHROOM, 0, 0) < 0, "cart plant not in mushroom grid");
        CHECK(zen_get_need(&zen.plants[c0]) == ZEN_NEED_NONE, "cart plant has no needs");

        /* v265：手套（zen_move）只在本园 —— 源不在本园直接拒绝 */
        int gx0 = 0, gy0 = 0;
        CHECK(free_cell(ZEN_GARDEN_MUSHROOM, &gx0, &gy0), "mushroom free cell for glove check");
        CHECK(zen_move(c0, gx0, gy0) == 0, "glove cannot move a plant from another garden");

        /* 车一次只装一株 */
        int c1 = zen_place(shroom, ZEN_GARDEN_MAIN);
        CHECK(zen_wheelbarrow_load(c1) == 0, "wheelbarrow holds one plant only");

        /* 卸到蘑菇园（跨园落位） */
        int tx = 0, ty = 0;
        CHECK(free_cell(ZEN_GARDEN_MUSHROOM, &tx, &ty), "mushroom free cell for cart unload");
        CHECK(zen_move_to(c0, ZEN_GARDEN_MUSHROOM, tx, ty) == 1, "unload cart into mushroom garden");
        CHECK(zen_wheelbarrow_slot() == -1, "wheelbarrow empty after unload");
        CHECK(zen.plants[c0].garden == ZEN_GARDEN_MUSHROOM, "plant moved across gardens");

        /* 存档往返：车上的株原样保存，读档自愈不能把它搬回温室 */
        zen_init();
        int c2 = zen_place(shroom, ZEN_GARDEN_MAIN);
        CHECK(zen_wheelbarrow_load(c2) == 1, "load for save round trip");
        CHECK(zen_save() == 1, "save with a plant in the wheelbarrow");
        zen_init();
        CHECK(zen_load() == 1, "load save with a plant in the wheelbarrow");
        int cart = zen_wheelbarrow_slot();
        CHECK(cart >= 0 && zen.plants[cart].seed == shroom, "cart plant survives save/load");
        if (cart >= 0) {
            CHECK(zen.plants[cart].garden == ZEN_GARDEN_WHEELBARROW,
                  "cart plant is not repaired into a real garden");
        }
        remove("/tmp/zen_test.dat");
    }

    printf("\n%s (%d failures)\n", failures ? "FAILED" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
