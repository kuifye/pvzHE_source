#ifndef HIGHLAND_COLD_RULES_H
#define HIGHLAND_COLD_RULES_H
#include <string.h>
#include "gameplay/plant_element.h"
#include "orig/td_plant.h"
/* T18：冻结的稳定 saveName 白名单。基线为 2026-11-21 TD_PLANTS 的
 * cnName 包含「火/冰/辣椒/川菜」的 47 株，逐条迁移，
 * 运行时不再根据翻译名/文字子串决定机制。新增植物需显式维护本表。
 * 数组只在首次调用构建一次 type->immune，更新不再多次 strcmp。 */
static inline int highland_cold_immune_type(int type) {
    if (type < 1 || type > TD_PLANT_COUNT) return 0;
    static unsigned char by_type[TD_PLANT_COUNT + 1];
    static int initialized;
    if (!initialized) {
        static const char *const names[] = {
            "PlantFireSnowPea",
            "PlantFireTallnut",
            "PlantFirenut",
            "PlantGarlicJalapeno",
            "PlantIceCactus",
            "PlantIceCobCannon",
            "PlantIceKing",
            "PlantIceSeaShroom",
            "PlantIceSpearPea",
            "PlantIceSquash",
            "PlantIceTallnut",
            "PlantIcenut",
            "PlantJalaCherryBomb",
            "PlantJalaGhost",
            "PlantJalaNut",
            "PlantJalaPuffShroom",
            "PlantJalaSunShroom",
            "PlantJalapult",
            "PlantMagnetShroomIce",
            "PlantPowShroom",
            "PlantPumpkinFire",
            "PlantPumpkinFireIce",
            "PlantSnowBlover",
            "PlantSnowCornpult",
            "PlantSnowPeaCat",
            "PlantSnowShroom",
            "PlantUmbrellaTorch",
            "PlantWinterMelonCat",
            "PlantWinterMelonShroom",
            "PlantWinterMelonX",
            "PlantSnowwood",
            "PlantFireSnowPeaG",
            "PlantHypnoShroomIce",
            "PlantIceShroom",
            "PlantJalapeno",
            "PlantSnowPea",
            "PlantSpringFumeShroomIceCold",
            "PlantTorchwood",
            "PlantCaltropSnow",
            "PlantGarlicWood",
            "PlantIceBomb",
            "PlantIceKelp",
            "PlantIceShroomGene",
            "PlantJalaPurify",
            "PlantJalaTorch",
            "PlantPotatoMineR",
            "PlantThreePeaterU",
            "PlantTorchwoodZ",
        };
        for (int i = 1; i <= TD_PLANT_COUNT; ++i) {
            const char *name = TD_PLANTS[i - 1].saveName;
            if (plant_is_solar_sleeper(name)) { by_type[i] = 1; continue; }
            for (unsigned j = 0; j < sizeof(names)/sizeof(names[0]); ++j)
                if (!strcmp(name, names[j])) { by_type[i] = 1; break; }
        }
        initialized = 1;
    }
    return by_type[type] != 0;
}
#endif
