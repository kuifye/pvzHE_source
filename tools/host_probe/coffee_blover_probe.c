
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

static int find(const char *n) {
    for (int i = 1; i <= TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i-1].saveName, n)) return i;
    return 0;
}

int main(void) {
    printf("== 1. NOEAT 标记的植物（应全部 eaten=0）==\n");
    printf("%-24s %-12s %-10s %-5s\n", "saveName", "cn", "flags", "eaten");
    int bad = 0;
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *p = &TD_PLANTS[i-1];
        if (!(p->flags & TD_AF_NOEAT)) continue;
        int e = pb_can_be_eaten(i);
        printf("%-24s %-12s 0x%08x %-5d%s\n", p->saveName, p->cnName,
               (unsigned)p->flags, e, e ? "  <-- 异常" : "");
        if (e) bad++;
    }
    printf("NOEAT total bad = %d\n\n", bad);

    printf("== 2. 普通植物仍可被啃（回归）==\n");
    const char *ok[] = {"PlantPeashooter","PlantSunflower","PlantWallNut",
                        "PlantSnowPea","PlantRepeater",NULL};
    for (int k = 0; ok[k]; k++) {
        int t = find(ok[k]);
        if (!t) { printf("%-20s (not in table)\n", ok[k]); continue; }
        printf("%-20s eaten=%d  %s\n", ok[k], pb_can_be_eaten(t),
               pb_can_be_eaten(t) ? "OK" : "<-- 误伤");
    }

    printf("\n== 3. 漂浮类（COFFEE 物理）==\n");
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *p = &TD_PLANTS[i-1];
        if (!(p->physiqueTypeFlags & 0x008)) continue;
        printf("%-24s type=%-4d floating=%d slot=%d eaten=%d\n",
               p->saveName, i, pb_is_floating(i), pb_slot_of(i), pb_can_be_eaten(i));
    }

    printf("\n== 4. 三叶草参数 ==\n");
    printf("%-26s %-6s %-6s %-6s %-6s %-6s %-5s %-5s\n",
           "saveName", "len", "huge", "air", "time", "hugeOK", "out", "line");
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        if (!pb_is_blower(i)) continue;
        PbBlover b;
        pb_blover(i, &b);
        printf("%-26s %-6.2f %-6.2f %-6.2f %-6.2f %-6d %-5d %-5d\n",
               TD_PLANTS[i-1].saveName, b.length, b.hugeLength, b.airLength,
               b.time, b.hugeAllowed, b.airOut, b.checkLine);
    }
    return 0;
}
