#!/usr/bin/env python3
"""T38: compile and run the actual aquatic production C on a minimal C11 host.

This links the real battle_zombie_aquatic.c logic with stubs only for
non-aquatic world IO, art metadata, geometry and SFX. No VitaSDK or Actions.
"""
from pathlib import Path
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = (ROOT / "native/src/battle/battle_zombie_aquatic.c").read_text(
    encoding="utf-8")
SOURCE = re.sub(r'^#include "[^"]+"\s*$', "", SOURCE, flags=re.MULTILINE)

MOCKS = r"""
#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

#define ROWS 6
#define COLS 10
#define TD_SLOT_COUNT 2
#define LAWN_LEFT_S 0.0f
#define LAWN_RIGHT_S 800.0f
#define S(x) (x)
#define IMPACT_POOL_MAX 8
#define IMPACT_SPLASH 40
#define WATER_SPLASH_SEC 0.74f
#define TD_ZBF_BUNGEE 1
#define ZS_DOLPHIN_JUMP_IN 40
#define ZS_DOLPHIN_JUMP 41
#define ZS_DOLPHIN_UP_EAT 42
typedef struct { int col, type, used, floating; float hp; } Plant;
typedef struct { const char *name; } TowerDefenseZombieDef;
typedef struct { int unused; } TowerDefenseLevelConfig;
typedef struct {
    float x, y, age;
    int kind;
    float life;
} ImpactVisual;
typedef struct {
    int type, row, used, dying, dolphin, in_pool, eating, attacking;
    int zbh, imp_fly;
    float x, dolphin_jt, dolphin_in_t, dolphin_hi, pool_sink;
    int air, hypno;
    float dolphin_eat_t, anim, balloon_pop_t, drop_z;
} Zombie;
static int battle_zombie_above_water(const Zombie *z) {
    return z->air || z->balloon_pop_t > 0.0f || z->imp_fly || z->drop_z > 0.0f ||
           (z->zbh & TD_ZBF_BUNGEE);
}
typedef struct { ImpactVisual impacts[IMPACT_POOL_MAX]; Plant plants[ROWS][COLS][TD_SLOT_COUNT]; } Game;
static const TowerDefenseZombieDef defs[] = {
    {"ZombieDolphinrider"}, {"ZombieDolphiSN"}, {"ZombieSnorkle"}, {"ZombieBalloon"}
};
static const TowerDefenseZombieDef *zdef(const Zombie *z) {
    return &defs[z->type];
}
static int zombie_is_snorkel(const Zombie *z) { return z->type == 2; }
static int zombie_is_dolphi_sn(const Zombie *z) { return z->type == 1; }
static int terrain_point_grid_col(int row, float x) { (void)row; return (int)floorf(x / 80.0f); }
static float cell_foot(int row) { return (float)row * 80.0f; }
static float terrain_cell_cx(int row, int col) { (void)row; return (float)col * 80.0f + 40.0f; }
static int battle_map_cell_is_water(const TowerDefenseLevelConfig *lv,
                                     int row, int col) {
    (void)lv;
    return row == 2 && col >= 0 && col < 10;
}
static float zombie_sprite_dolphin_sec(int type, int state) {
    (void)type;
    return state == ZS_DOLPHIN_UP_EAT ? 0.5f : 1.0f;
}
static float zombie_sprite_snorkel_rise_sec(int type) {
    (void)type; return 0.5f;
}
static int pb_is_tall(int type) { return type == 5; }
static int bonks, splashes;
static void audio_sfx_play(const char *name) {
    if (!strcmp(name, "Bonk")) ++bonks;
    if (!strcmp(name, "ZombieEnteringWater")) ++splashes;
}
"""

CASES = r"""
int main(void) {
    TowerDefenseLevelConfig level = {0};
    Game world = {0};
    Plant low = {.col=4,.type=1};
    Zombie z = {.used=1,.row=2,.x=824.0f,.dolphin=1};
    battle_zombie_aquatic_update(&world, &level, &z, .01f);
    assert(!z.in_pool && splashes == 0);
    z.x = 823.0f;
    battle_zombie_aquatic_update(&world, &level, &z, .01f);
    assert(z.in_pool && z.dolphin_in_t == .5f && z.x == 823.0f);
    assert(z.pool_sink == 0.0f && splashes == 1);
    assert(world.impacts[0].kind == IMPACT_SPLASH);
    assert(battle_zombie_aquatic_dolphin_contact(&world,&z,.25f,1,&low));
    assert(z.dolphin_in_t == .25f && z.x == 823.0f);
    assert(battle_zombie_aquatic_dolphin_contact(&world,&z,.25f,1,&low));
    assert(z.dolphin_in_t == 0.0f && z.x == 759.0f && z.dolphin);
    assert(!battle_zombie_aquatic_dolphin_contact(&world,&z,.1f,1,NULL));

    z.x = 400.0f;
    assert(battle_zombie_aquatic_dolphin_contact(&world,&z,.1f,1,&low));
    assert(z.dolphin_jt == 1.0f && z.x == 400.0f);
    assert(battle_zombie_aquatic_dolphin_contact(&world,&z,.25f,1,NULL));
    assert(z.x == 396.0f && z.dolphin_jt == .75f);
    assert(battle_zombie_aquatic_dolphin_contact(&world,&z,.75f,1,NULL));
    assert(!z.dolphin && !z.dolphin_jt && z.x == 280.0f && z.pool_sink == 48);
    assert(!battle_zombie_aquatic_dolphin_contact(&world,&z,.1f,1,NULL));

    z.type = 1; z.in_pool = 1; z.dolphin = 0; z.eating = 0;
    z.dolphin_eat_t = 0.0f; z.anim = 1.2f;
    assert(battle_zombie_aquatic_dolphin_contact(&world, &z, .1f, 1, &low) == 1);
    assert(z.eating == 1 && z.dolphin_eat_t > .39f && z.anim == 0.0f);
    assert(battle_zombie_aquatic_dolphin_contact(&world, &z, .4f, 1, &low) == 1);
    assert(z.dolphin_eat_t == -1.0f);
    /* If target survives, UpToEat is not restarted again. */
    assert(battle_zombie_aquatic_dolphin_contact(&world, &z, .1f, 1, &low) == 0);
    assert(z.dolphin_eat_t == -1.0f);
    assert(battle_zombie_aquatic_dolphin_contact(&world, &z, .1f, 1, NULL) == 0);
    assert(!z.eating && z.dolphin_eat_t == 0.0f);
    assert(battle_zombie_aquatic_dolphin_contact(&world, &z, .1f, 1, &low) == 1);

    z.type = 0; z.dolphin = 1; z.in_pool = 1;
    z.dolphin_jt = z.dolphin_in_t = 0.0f; z.x = 400.0f;
    world.plants[2][4][0] = (Plant){.col=4,.type=5,.used=1,.hp=100};
    assert(battle_zombie_aquatic_dolphin_contact(&world,&z,.1f,1,&world.plants[2][4][0]));
    assert(battle_zombie_aquatic_dolphin_contact(&world,&z,.25f,1,NULL));
    assert(z.dolphin && bonks == 0);
    assert(battle_zombie_aquatic_dolphin_contact(&world,&z,.35f,1,NULL));
    assert(!z.dolphin && !z.dolphin_jt && z.x == 400.0f && bonks == 1);

    z.type = 2; z.in_pool = 1; z.eating = 0;
    z.dolphin_eat_t = 0.0f;
    assert(battle_zombie_aquatic_snorkel_contact(&z, &low, .1f) == 1);
    assert(z.eating && z.dolphin_eat_t > 0.0f);
    assert(battle_zombie_aquatic_snorkel_contact(&z, &low, .5f) == 1);
    assert(z.dolphin_eat_t == 0.0f);
    assert(battle_zombie_aquatic_snorkel_contact(&z, &low, .1f) == 0);
    assert(battle_zombie_aquatic_snorkel_contact(&z, NULL, .1f) == 0);
    assert(!z.eating && z.dolphin_eat_t < 0.0f);
    int previous_splashes = splashes;
    z = (Zombie){.type = 3, .row = 2, .x = 400.0f, .air = 1};
    battle_zombie_aquatic_update(&world, &level, &z, .1f);
    assert(!z.in_pool && z.pool_sink == 0.0f);
    z.air = 0;
    z.balloon_pop_t = .25f;
    battle_zombie_aquatic_update(&world, &level, &z, .1f);
    assert(!z.in_pool && splashes == previous_splashes);
    z.balloon_pop_t = 0.0f;
    battle_zombie_aquatic_update(&world, &level, &z, .1f);
    assert(z.in_pool && z.pool_sink > 0.0f && splashes == previous_splashes + 1);
    battle_zombie_aquatic_update(&world, &level, &z, .1f);
    assert(splashes == previous_splashes + 1);
    z.x = 824.0f;
    battle_zombie_aquatic_update(&world, &level, &z, .3f);
    assert(!z.in_pool && z.pool_sink == 0.0f);
    puts("T38 real aquatic state-machine C11 host transitions: PASS");
    return 0;
}
"""

with tempfile.TemporaryDirectory(prefix="pvzh_aquatic_") as tmp:
    path = Path(tmp) / "aquatic.c"
    executable = Path(tmp) / "aquatic"
    path.write_text(MOCKS + "\n" + SOURCE + "\n" + CASES, encoding="utf-8")
    subprocess.run(
        [os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall",
         "-Wextra", "-Werror", "-pedantic", str(path), "-lm", "-o",
         str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
