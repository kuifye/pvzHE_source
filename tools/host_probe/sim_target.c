
/* sim_target.c —— 复刻 battle.c 里僵尸选啃食目标的那段（含 v27 新增的
 * 漂浮/AIR 槽跳过 + COFFEE 物理位排除），验证「僵尸会越过漂浮植物」。 */
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

#define TD_SLOT_GROUND 0
#define TD_SLOT_AIR    1

static int find(const char *n) {
    for (int i = 1; i <= TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i-1].saveName, n)) return i;
    return 0;
}

/* 与 battle.c 的 plant_is_zombie_target 同口径 */
static int is_target(int type) {
    const TowerDefensePlantRow *r = &TD_PLANTS[type-1];
    if (r->physiqueTypeFlags & 0x008) return 0;
    if (r->maskFlags == 0) return 1;
    return pb_can_be_eaten(type);
}

static void probe(const char *name) {
    int t = find(name);
    if (!t) { printf("%-22s (not in table)\n", name); return; }
    int slot = pb_slot_of(t);
    int floating = pb_is_floating(t);
    /* 单株占用该格：僵尸走到同格时会选到它吗？ */
    int picked;
    if (floating || slot == TD_SLOT_AIR) picked = 0;   /* 新增的两条跳过 */
    else picked = is_target(t);
    printf("%-22s slot=%d floating=%d canEat=%d -> 僵尸%s\n",
           name, slot, floating, pb_can_be_eaten(t),
           picked ? "停下啃" : "越过");
}

int main(void) {
    printf("== 单株占格时僵尸的行为 ==\n");
    probe("PlantCoffeeleaf");
    probe("PlantSunBean");
    printf("\n-- 对照（这些应该被啃）--\n");
    /* 用表里真实存在的普通植物名 */
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *r = &TD_PLANTS[i-1];
        if (strstr(r->cnName, "向日葵") == r->cnName) { probe(r->saveName); break; }
    }
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *r = &TD_PLANTS[i-1];
        if (strstr(r->cnName, "豌豆射手") == r->cnName) { probe(r->saveName); break; }
    }
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *r = &TD_PLANTS[i-1];
        if (strstr(r->cnName, "坚果墙") == r->cnName) { probe(r->saveName); break; }
    }
    return 0;
}
