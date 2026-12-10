#!/usr/bin/env python3
"""Host-only regression for the ladder transfer and high-density HUD pool.

Run: python3 native/pc/test_ladder_ui_pool.py
No VitaSDK, device or GitHub Actions required.
"""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
contact = (root / "native/src/battle/battle_zombie_contact_special.c").read_text(encoding="utf-8")
sprite = (root / "native/src/animation/zombie_sprite.c").read_text(encoding="utf-8")
main = (root / "native/src/main.c").read_text(encoding="utf-8")

# Test the actual gameplay function and armor-transfer helper, not a copy.
start = contact.index("static void zombie_ladder_placed(Zombie *z) {")
end = contact.index("\n}\n", start) + 2
helper = contact[start:end]
start = contact.index("void battle_zombie_contact_obstacles(")
end = contact.index("\nint battle_zombie_contact_dancer(", start)
obstacles = contact[start:end]

# Source-level contracts for other layer/scene modules.
assert "history->last_drawn.valid = 0;" in sprite
assert 'strncmp(ZSPR[type].folder, "ZombieLadder", 12)' in sprite
assert "vita2d_init_advanced(PVZ_VITA2D_TEMP_POOL_BYTES)" in main
assert "#define PVZ_VITA2D_TEMP_POOL_BYTES (4u * 1024u * 1024u)" in main
assert "vita2d_pool_free_space()" in main

prefix = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define ROWS 2
#define COLS 2
#define TD_SLOT_COUNT 3
#define TD_SLOT_SURROUND 2
#define CELL_W 80.0f
#define S(x) ((float)(x))
#define PLANT_DIE_REPLACE 1
typedef struct {
    int used, floating, row, col, slot, type, shield, ladder;
} Plant;
typedef struct {
    int type, steal_done, ladder_used, zvar, armor;
    float armor_hp, hp, max_hp, x;
} Zombie;
typedef struct { Plant plants[ROWS][COLS][TD_SLOT_COUNT]; } Game;
typedef struct { int plants; } Effects;
typedef struct { Game *world; Effects *effects; } BattleZombieContactSpecialContext;
typedef struct { const char *name; } ZombieDef;
typedef struct { const char *saveName; } PlantDef;
static const ZombieDef zombie_defs[] = {{"ZombieLadder"}, {"ZombieGardener"}, {"ZombieNormal"}};
static const PlantDef plant_defs[] = {{"PlantPeaShooter"}, {"PlantWallnut"}};
static const ZombieDef *zdef(const Zombie *z) { return &zombie_defs[z->type]; }
static const PlantDef *pdef(int type) { return &plant_defs[type]; }
static int pb_plant_height(int type) { return type == 1 ? 3 : 1; }
static int sound_count;
static void audio_sfx_play(const char *name) { (void)name; ++sound_count; }
static void plant_destroy(Game *world, Plant *p, int mode, int effects) {
    (void)world;(void)mode;(void)effects;p->used=0;
}
"""
suffix = r"""
int main(void) {
    Game world = {0};
    Effects effects = {0};
    BattleZombieContactSpecialContext ctx = {&world, &effects};
    Plant *wall = &world.plants[0][0][0];
    *wall = (Plant){.used=1,.row=0,.col=0,.slot=0,.type=1};
    Plant *inner = &world.plants[0][0][1];
    *inner = (Plant){.used=1,.row=0,.col=0,.slot=1,.type=0};
    Plant *floating = &world.plants[0][0][2];
    *floating = (Plant){.used=1,.floating=1,.row=0,.col=0,.slot=2,.type=0};
    Zombie z = {.type=0,.armor=1,.armor_hp=100.0f,
                .hp=220.0f,.max_hp=300.0f,.x=400.0f};
    Plant *target = wall;
    battle_zombie_contact_obstacles(&ctx,&z,&target);
    assert(target == NULL && wall->ladder == 1 && inner->ladder == 1);
    assert(floating->ladder == 0);
    assert(z.ladder_used == 1 && z.zvar == 1 && z.armor == 0);
    assert(z.armor_hp == 0.0f && z.hp == 120.0f && z.max_hp == 200.0f);
    assert(z.x == 400.0f && sound_count == 1); /* no snap upon placing ladder */
    /* A second contact cannot spawn or remove another ladder. */
    target = wall;
    battle_zombie_contact_obstacles(&ctx,&z,&target);
    assert(target == wall && z.hp == 120.0f && sound_count == 1);
    /* A zombie already missing its held ladder cannot place one. */
    Zombie no_armor = {.type=0,.armor_hp=0.0f,.hp=90.0f,.max_hp=90.0f,.x=400.0f};
    wall->ladder=0;
    target = wall;
    battle_zombie_contact_obstacles(&ctx,&no_armor,&target);
    assert(target == wall && wall->ladder == 0 && no_armor.x == 400.0f);
    /* A regular zombie cannot place a ladder. */
    Zombie ordinary = {.type=2,.armor_hp=90.0f,.hp=190.0f,.max_hp=190.0f,.x=400.0f};
    target = wall;
    battle_zombie_contact_obstacles(&ctx,&ordinary,&target);
    assert(target == wall && ordinary.armor_hp == 90.0f);
    puts("PASS ladder transfer removes armor HP, blocks repeats and keeps plant ladder");
    return 0;
}
"""
with tempfile.TemporaryDirectory() as directory:
    cfile = Path(directory) / "ladder_probe.c"
    binary = Path(directory) / "ladder_probe"
    cfile.write_text(prefix + helper + "\n" + obstacles + "\n" + suffix, encoding="utf-8")
    cc = shlex.split(os.environ.get("CC", "cc"))
    if not cc:
        raise RuntimeError("CC cannot be empty")
    subprocess.run(cc + ["-std=c11", "-Wall", "-Wextra", "-Werror",
                         str(cfile), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS visual replay guard and Vita2D 4 MiB pool telemetry contracts")
