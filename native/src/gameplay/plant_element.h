#ifndef PLANT_ELEMENT_H
#define PLANT_ELEMENT_H

#include <string.h>

/* Sorted stable IDs. Display names are independent of elemental behavior. */
static inline int plant_element_contains(const char *name, const char *const *ids, size_t count) {
    if (!name) return 0;
    size_t first = 0;
    while (first < count) {
        size_t mid = first + (count - first) / 2;
        int order = strcmp(name, ids[mid]);
        if (!order) return 1;
        if (order < 0) count = mid;
        else first = mid + 1;
    }
    return 0;
}

static inline int plant_is_solar_sleeper(const char *name) {
    return name && (!strcmp(name, "PlantSunPeashooter") ||
                    !strcmp(name, "PlantSunCactus"));
}

static inline int plant_is_fire_element(const char *name) {
    static const char *const ids[] = {
        "PlantDoomShroomF",
        "PlantFeverStar",
        "PlantFireSnowPea",
        "PlantFireSnowPeaG",
        "PlantFirenut",
        "PlantFirenutBowling",
        "PlantGarlicJalapeno",
        "PlantGarlicWood",
        "PlantJalaCherryBomb",
        "PlantJalaGhost",
        "PlantJalaJoker",
        "PlantJalaNut",
        "PlantJalaNutBowling",
        /* v346（用户 2026-12-13）：辣椒小喷菇确实是火系 —— 它能给四邻供暖
         * （battle_night_rules.h::battle_night_heat_plant），却因为不在本名单里
         * 自己会结霜、在图鉴上没有「火焰类」标签、第六章没有火系光晕、
         * 种在阳光垫上照样吃烧灼。注意本表 plant_element_contains() 是二分
         * 查找，插入位置必须保持字典序。 */
        "PlantJalaPuffShroom",
        "PlantJalaPurify",
        "PlantJalaSunShroom",
        "PlantJalaTorch",
        "PlantJalapeno",
        "PlantJalapenopepe",
        "PlantJalapult",
        "PlantPotatoMineR",
        "PlantPowShroom",
        "PlantPumpkinFire",
        "PlantQueenSunFlower",
        "PlantSunCactus",
        "PlantSunPad",
        "PlantSunPeashooter",
        "PlantThreePeaterU",
        "PlantTorchwood",
        "PlantTorchwoodStar",
        "PlantTorchwoodZ",
        "PlantUmbrellaTorch",
    };
    return plant_element_contains(name, ids, sizeof(ids) / sizeof(ids[0]));
}

static inline int plant_is_ice_element(const char *name) {
    static const char *const ids[] = {
        "PlantCaltropSnow",
        "PlantFireSnowPea",
        "PlantFireSnowPeaG",
        "PlantFireTallnut",
        "PlantHypnoShroomIce",
        "PlantIceBomb",
        "PlantIceCactus",
        "PlantIceCobCannon",
        "PlantIceKelp",
        "PlantIceKing",
        "PlantIceSeaShroom",
        "PlantIceShroom",
        "PlantIceShroomGene",
        "PlantIceSpearPea",
        "PlantIceSquash",
        "PlantIceStinky",
        "PlantIceSunMine",
        "PlantIceSunShroom",
        "PlantIceTallnut",
        "PlantIcenut",
        "PlantIcenutBowling",
        "PlantMagnetShroomIce",
        "PlantPlanternSix",
        "PlantPumpkinFireIce",
        "PlantSeaStar",
        "PlantSnowBlover",
        "PlantSnowCornpult",
        "PlantSnowManPea",
        "PlantSnowPea",
        "PlantSnowPeaCat",
        "PlantSnowShroom",
        "PlantSnowwood",
        "PlantSpringFumeShroomIceCold",
        "PlantWinterMelon",
        "PlantWinterMelonCat",
        "PlantWinterMelonShroom",
        "PlantWinterMelonX",
    };
    return plant_element_contains(name, ids, sizeof(ids) / sizeof(ids[0]));
}

#endif
