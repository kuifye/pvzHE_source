#include <assert.h>
#include "zombie_armor_visual.h"
int main(void) {
    assert(zombie_armor_visual_stage(1.0f) == 0);
    assert(zombie_armor_visual_stage(0.667f) == 0);
    assert(zombie_armor_visual_stage(0.666f) == 1);
    assert(zombie_armor_visual_stage(0.334f) == 1);
    assert(zombie_armor_visual_stage(0.333f) == 2);
    assert(zombie_armor_visual_stage(0.01f) == 2);
    return 0;
}
