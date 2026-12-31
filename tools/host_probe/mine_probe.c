
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

int main(void) {
    int n = 0;
    printf("%-26s %-14s %-6s %-6s\n", "saveName", "cn", "mine", "arm");
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *p = &TD_PLANTS[i-1];
        int mine = pb_is_potato_mine(i);
        float arm = pb_mine_arm_time(i);
        if (!mine && arm <= 0.0f) continue;
        n++;
        printf("%-26s %-14s %-6d %-6.1f\n", p->saveName, p->cnName, mine, arm);
    }
    printf("total potato-mine = %d\n", n);

    /* 反例：确认忧郁菇家族 / 墓碑埋雷者 / 地刺 没被误判 */
    const char *no[] = {"PlantButterGloomShroom","PlantGloomSquash","PlantGloompult",
        "PlantSquidGloomShroom","PlantGloomShroom","PlantGraveMine",
        "PlantCorntrop","PlantPotSpike","PlantSpikeShroom","PlantIceTallnut", NULL};
    printf("\n-- 反例（应全为 0）--\n");
    for (int k = 0; no[k]; k++) {
        int t = 0;
        for (int i = 1; i <= TD_PLANT_COUNT; i++)
            if (!strcmp(TD_PLANTS[i-1].saveName, no[k])) { t = i; break; }
        if (!t) { printf("%-26s (not in table)\n", no[k]); continue; }
        printf("%-26s mine=%d\n", no[k], pb_is_potato_mine(t));
    }
    return 0;
}
