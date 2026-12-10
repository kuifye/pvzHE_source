#ifndef BATTLE_NIGHT_LIGHT_H
#define BATTLE_NIGHT_LIGHT_H

#include <string.h>

/* Classification is shared by the cold mechanic and the night lighting.
 * Only the heat sources below protect nearby plants; other luminous plants
 * illuminate the scene without changing the temperature mechanic. */
enum { NIGHT_LIGHT_NONE = 0, NIGHT_LIGHT_HEAT = 1,
       NIGHT_LIGHT_LANTERN = 2, NIGHT_LIGHT_CAT = 3, NIGHT_LIGHT_FIRE = 4, NIGHT_LIGHT_HOUSE = 5 };

static inline int battle_night_light_kind(const char *name) {
    if (!name) return NIGHT_LIGHT_NONE;
    static const char *const heat[] = {
        "PlantTorchwood", "PlantTorchwoodStar", "PlantTorchwoodZ", "PlantGarlicWood",
        "PlantJalaTorch", "PlantFirenut", "PlantUmbrellaTorch", "PlantPumpkinFire",
        "PlantPumpkinFireIce", "PlantJalaSunShroom"
    };
    for (unsigned i = 0; i < sizeof(heat) / sizeof(heat[0]); ++i)
        if (!strcmp(name, heat[i])) return NIGHT_LIGHT_HEAT;
    if (!strcmp(name, "PlantCatFlower")) return NIGHT_LIGHT_CAT;
    if (strstr(name, "Plantern")) return NIGHT_LIGHT_LANTERN;
    if (!strcmp(name, "PlantFireSnowPea") || !strcmp(name, "PlantFireSnowPeaG") ||
        !strcmp(name, "PlantThreePeaterU")) return NIGHT_LIGHT_FIRE;
    return NIGHT_LIGHT_NONE;
}

#endif
