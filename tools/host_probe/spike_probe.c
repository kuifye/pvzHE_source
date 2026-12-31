
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

int main(void) {
    int n = 0;
    printf("%-24s %-10s %-6s %-6s %-6s %-5s %-6s %-6s\n",
           "saveName", "cn", "phys", "ivl", "w", "h", "dmg", "eaten");
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *p = &TD_PLANTS[i-1];
        PbSpike sk;
        int is_spike = pb_spike(i, &sk);
        int phys = pb_is_spike(i);
        if (!is_spike && !phys) continue;
        n++;
        if (is_spike)
            printf("%-24s %-10s 0x%02x   %-6.2f %-6.0f %-6.0f %-5d %-6d\n",
                   p->saveName, p->cnName, (unsigned)p->physiqueTypeFlags,
                   sk.interval, sk.width, sk.height, sk.damage, pb_can_be_eaten(i));
        else
            printf("%-24s %-10s 0x%02x   %-6s %-6s %-6s %-5s %-6d\n",
                   p->saveName, p->cnName, (unsigned)p->physiqueTypeFlags,
                   "-", "-", "-", "-", pb_can_be_eaten(i));
    }
    printf("spike/phys total = %d\n", n);
    return 0;
}
