
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

static int is_target(int type) {
    const TowerDefensePlantRow *r = &TD_PLANTS[type-1];
    if (r->physiqueTypeFlags & 0x008) return 0;
    if (r->maskFlags == 0) return 1;
    return pb_can_be_eaten(type);
}

int main(void) {
    int ground_eat = 0, ground_skip = 0, shown = 0;
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *r = &TD_PLANTS[i-1];
        int slot = pb_slot_of(i);
        int tgt = is_target(i);
        if (slot == 0) {          /* GROUND 槽 */
            if (tgt) {
                ground_eat++;
                if (shown < 6) { printf("  可啃: %-24s %s\n", r->saveName, r->cnName); shown++; }
            } else {
                ground_skip++;
            }
        }
    }
    printf("\nGROUND 槽：可啃 %d 株 / 不可啃 %d 株\n", ground_eat, ground_skip);
    if (ground_eat < 10) printf("  <-- 异常：可啃植物太少，可能是过滤过头\n");
    return 0;
}
