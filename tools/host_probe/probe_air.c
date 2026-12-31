#include <stdio.h>
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;
#include <string.h>
#include "battle_internal.h"
#include "battle_common.h"
#include "plant_behavior.h"
#include "orig/td_plant.h"
#include "orig/td_zombie.h"

/* host probe：battle_common.c 里 line_ok 会调 battle_map_row_count；
 * 这里给个桩，避免把整条地图链拉进来。 */
int battle_map_row_count(const TowerDefenseLevelConfig *level) { (void)level; return 5; }

static int type_of(const char *name) {
    for (int k = 0; k < TD_PLANT_COUNT; ++k)
        if (!strcmp(TD_PLANTS[k].saveName, name)) return k + 1;
    return 0;
}

int main(void) {
    const char *names[] = {
        "PlantPeaShooterSingle", "PlantSunPeashooter", "PlantRepeater",
        "PlantCactusBlover", "PlantReCactus", "PlantIceCactus", "PlantSunCactus",
        "PlantCatPot", "PlantCatFlower", "PlantGatlingCat", "PlantPeaCat",
        "PlantMelonpultSpike", "PlantCornpultM", "PlantGloomShroom",
        "PlantFumeShroom", "PlantWinterMelonX", "PlantButterGloomShroom",
        "PlantSquidGloomShroom", "PlantGloomSquash", "PlantGloompult"
    };
    printf("%-24s %-14s %-8s %-6s %-6s %-6s\n", "plant", "projectile", "traj", "air_res", "air_shot", "air_melee");
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        int t = type_of(names[i]);
        if (!t) { printf("%-24s NOT FOUND\n", names[i]); continue; }
        int pj = TD_PLANTS[t - 1].projectile;
        const char *pn = (pj > 0 && pj < TD_PROJECTILE_COUNT) ? TD_PROJECTILES[pj].name : "-";
        int tj = pb_trajectory(t);
        printf("%-24s %-14s %-8d %-6d %-6d %-6d\n", names[i], pn, tj,
               pb_can_hit_air(t), pb_shot_can_hit_air(t), pb_melee_can_hit_air(t));
    }

    printf("\n-- underground hidden --\n");
    Zombie z;
    memset(&z, 0, sizeof(z));
    z.used = 1;
    z.zbh = TD_ZBF_DIGGER;
    z.dig = 1;
    printf("digger dig=1              -> %d (want 1)\n", zombie_underground_hidden(&z));
    z.dig = 2; z.dig_t = 0.5f;
    printf("digger dig=2 t=0.50 Drill -> %d (want 1)\n", zombie_underground_hidden(&z));
    z.dig_t = 1.2f;
    printf("digger dig=2 t=1.20 Land  -> %d (want 0)\n", zombie_underground_hidden(&z));
    z.zbh = 0; z.dig = 1;
    printf("normal zbh=0  dig=1       -> %d (want 0)\n", zombie_underground_hidden(&z));
    return 0;
}
