#include <stdio.h>
#include <string.h>
/* battle.c 里的全局坐标常量，链接期需要一份定义（host probe 用）。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;
#include "plant_behavior.h"
#include "orig/td_plant.h"
#include "orig/td_plant_meta.h"

static const char *traj_name(int t) {
    switch (t) {
        case TD_TRAJ_NONE: return "NONE";
        case TD_TRAJ_LINE: return "LINE";
        case TD_TRAJ_LOB: return "LOB";
        case TD_TRAJ_TRACK: return "TRACK";
        default: return "?";
    }
}

int main(void) {
    const char *names[] = {"PlantHamburger", "PlantMelonpult", "PlantWinterMelon",
                           "PlantCabbagepult", "PlantCornpult", "PlantPeaShooter",
                           "PlantCatPot", "PlantRobot"};
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        int type = 0;
        for (int k = 1; k < TD_PLANT_COUNT; ++k) {
            if (!strcmp(TD_PLANTS[k].saveName, names[i])) { type = k + 1; break; }
        }
        PbShot s;
        int ok = type ? pb_shot(type, &s) : 0;
        printf("%-20s type=%-4d ok=%d traj=%-5s lob=%d track=%d speed=%.1f height=%.1f\n",
               names[i], type, ok, traj_name(type ? pb_trajectory(type) : 0),
               ok ? s.lob : -1, ok ? s.track : -1, ok ? s.speed : 0.0f, ok ? s.height : 0.0f);
    }
    return 0;
}
