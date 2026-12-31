
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

/* 这几个常量正式工程里定义在 battle.c（会拖进整条战斗链），探针只需要
 * pb_slot_of / pb_death_event 两条纯数据查询，所以在这里就地给出同值定义。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f;
float GRID_X = 260.0f, CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;

int main(void) {
    printf("%-24s %-12s %-6s %-6s %-6s %-6s %-6s %-5s\n",
           "saveName", "cn", "phys", "mask", "coll", "gridM", "slot", "eaten");
    int n = 0;
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *p = &TD_PLANTS[i-1];
        if (!(p->physiqueTypeFlags & 0x008)) continue;   /* COFFEE */
        n++;
        printf("%-24s %-12s 0x%03x  0x%03x  0x%03x  0x%05x %-6d %-5d\n",
               p->saveName, p->cnName, (unsigned)p->physiqueTypeFlags,
               (unsigned)p->maskFlags, (unsigned)p->collisionFlags,
               (unsigned)p->gridMask, pb_slot_of(i), pb_can_be_eaten(i));
    }
    printf("COFFEE total = %d\n\n", n);

    /* 本体是否存在 */
    const char *probe[] = {"PlantCoffeebean","PlantCoffeeleaf","PlantCoffeebeanSale",
                           "PlantCoffeeSheild","PlantMoonGodBean","PlantTabooBean",
                           "PlantSunGodBean",NULL};
    for (int k = 0; probe[k]; k++) {
        int t = -1;
        for (int i = 1; i <= TD_PLANT_COUNT; i++)
            if (!strcmp(TD_PLANTS[i-1].saveName, probe[k])) { t = i; break; }
        if (t < 0) { printf("%-24s NOT IN TABLE\n", probe[k]); continue; }
        const TowerDefensePlantRow *p = &TD_PLANTS[t-1];
        printf("%-24s type=%-4d phys=0x%03x mask=0x%03x slot=%d eaten=%d\n",
               probe[k], t, (unsigned)p->physiqueTypeFlags, (unsigned)p->maskFlags,
               pb_slot_of(t), pb_can_be_eaten(t));
    }
    printf("\nTD_PLANT_COUNT = %d\n", TD_PLANT_COUNT);

    /* v140：太阳神咖啡豆的唤醒链是「数据驱动」的三段，探针把它们逐段打出来：
     *   1) 名字能解析成下标（pb_wake_rule / DEATH_EVENTS 全靠它）
     *   2) 槽位必须是 AIR —— 原作就是「叠在睡着的蘑菇上面种」，不是主位
     *   3) 亡语必须是 PB_DEATH_SUN_ALL（全场 WakeUp + 产阳光植物立即结算）
     * 崩解时长表在 battle_plants.c 是 static，探针不重复它的常量，
     * 只在这里对「类型 ↔ 亡语」这条数据链做断言式输出。 */
    printf("\n=== v140 太阳神咖啡豆链路 ===\n");
    int god = pb_type_of_name("PlantSunGodBean");
    printf("pb_type_of_name(\"PlantSunGodBean\") = %d\n", god);
    /* TD_SLOT_AIR = 1（battle_internal.h），这里不引那张头文件，直接写字面量 */
    printf("pb_slot_of = %d (AIR 槽 = 1)\n", pb_slot_of(god));
    PbDeathEvent ev;
    if (pb_death_event(god, &ev)) {
        printf("pb_death_event: kind=%d (PB_DEATH_SUN_ALL = %d) amount=%d arg=%s\n",
               ev.kind, PB_DEATH_SUN_ALL, ev.amount, ev.arg ? ev.arg : "-");
    } else {
        printf("pb_death_event: NONE  <-- 唤醒会丢！\n");
    }
    int bad = 0;
    if (god <= 0) bad++;
    if (pb_slot_of(god) != 1) bad++;
    if (!pb_death_event(god, &ev) || ev.kind != PB_DEATH_SUN_ALL) bad++;
    printf("RESULT: %s\n", bad ? "FAIL" : "PASS");
    return bad ? 1 : 0;
}
