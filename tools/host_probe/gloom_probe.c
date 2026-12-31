
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

int main(void) {
    const char *names[] = {
        "PlantGloomShroom","PlantButterGloomShroom","PlantGloomSquash",
        "PlantGloompult","PlantSquidGloomShroom","PlantFumeShroom", NULL
    };
    printf("%-26s %-4s %-3s %-8s %-8s %-6s %-6s %-6s %-5s %-6s\n",
           "saveName","type","ml","cols","rows","checkL","width","height","dmg","splat");
    for (int k = 0; names[k]; k++) {
        int t = 0;
        for (int i = 1; i <= TD_PLANT_COUNT; i++)
            if (strcmp(TD_PLANTS[i-1].saveName, names[k]) == 0) { t = i; break; }
        if (!t) { printf("%-26s NOT FOUND\n", names[k]); continue; }
        PbMelee ml;
        int ok = pb_melee(t, &ml);
        if (!ok) printf("%-26s %-4d 0  (no MELEE flag)  splat=%d flags=0x%X\n",
                        names[k], t, pb_is_splat(t), 0);
        else
            printf("%-26s %-4d 1   %-8d %-8d %-6d %-6.0f %-6.0f %-5d %-6d\n",
                   names[k], t, ml.gridCols, ml.gridRows, ml.checkLine,
                   ml.width, ml.height, ml.damage, pb_is_splat(t));
    }
    return 0;
}
