#ifndef BATTLE_SLOT_H
#define BATTLE_SLOT_H
/* SlotMachine feature data from MiniGames_Level3_1/3_2 in the 0.30 PCK. */
#define SLOT_X 345.0f
#define SLOT_Y 76.0f
#define SLOT_W 284.0f
#define SLOT_H 106.0f
#define SLOT_DURATION 1.2f
#define SLOT_COST 25
static const char *const SLOT_PLANTS[2][4] = {
    {"PlantSunflowerPea", "PlantReCactus", "PlantFirenut", "PlantSunMine"},
    {"PlantScaredySunShroom", "PlantWinterMelonShroom", "PlantIcenut", "PlantMagnetMine"}
};
/* The second symbol keeps the reference pea-reel weighting. */
static inline int slot_choose(unsigned roll, int pea_count, int first, int second) {
    if (pea_count > 5) pea_count = 5;
    int weights[] = {100, 200 - 20 * pea_count, 100, 100, 100, 30};
    unsigned total = 0;
    for (int i = 0; i < 6; ++i) {
        if (i != 5 && (i == first || i == second)) weights[i] += weights[i] / 2;
        total += (unsigned)weights[i];
    }
    roll %= total;
    for (int i = 0; i < 5; ++i) {
        if (roll < (unsigned)weights[i]) return i;
        roll -= (unsigned)weights[i];
    }
    return 5;
}
static inline int slot_match(const int reels[3], int *symbol) {
    if (reels[0] == reels[1] && reels[1] == reels[2]) { *symbol = reels[0]; return 3; }
    if (reels[0] == reels[1] || reels[0] == reels[2]) { *symbol = reels[0]; return 1; }
    if (reels[1] == reels[2]) { *symbol = reels[1]; return 1; }
    *symbol = -1; return 0;
}
#endif
