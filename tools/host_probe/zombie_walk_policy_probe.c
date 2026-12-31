#include <assert.h>
#include <math.h>
#include "zombie_walk_policy.h"
static float lower(float lo, float hi) {(void)hi; return lo;}
static float upper(float lo, float hi) {(void)lo; return hi;}
int main(void) {
    float football = zombie_initial_walk_speed("ZombieFootball", 17.0f);
    assert(fabsf(football - (17.0f * 0.67f / 0.275f)) < 0.001f);
    assert(football > zombie_initial_walk_speed("ZombieNormal", 17.0f));
    assert(fabsf(zombie_initial_walk_speed("ZombieFlag", 17.0f) - 17.0f * ZWALK_DANCE_MULT) < 0.001f);
    assert(fabsf(zombie_walk_animation_rate("ZombieFootball", 0) - 2.0f * football / ZFOOTBALL_CALIB) < 0.001f);
    assert(zombie_walk_animation_rate("ZombieNormal", 0) == 1.0f);
    assert(zombie_walk_animation_rate("ZombiePaper", 1) == 3.0f);
    assert(fabsf(zombie_pick_walk_var("ZombieNormal", lower) - .23f/.30f) < .0001f);
    assert(fabsf(zombie_pick_walk_var("ZombieNormal", upper) - .37f/.30f) < .0001f);
    assert(fabsf(zombie_pick_walk_var("ZombiePolevaulter", upper) - .68f/.67f) < .0001f);
    assert(zombie_pick_walk_var("ZombieDisco", lower) == 1.0f);
    assert(zombie_pick_walk_var("ZombieBackup", upper) == 1.0f);
    return 0;
}
