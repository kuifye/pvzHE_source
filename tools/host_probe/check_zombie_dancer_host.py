#!/usr/bin/env python3
"""T33: compile the production Dancer state machine on host and execute phases.

The source is compiled unchanged apart from removing Vita-project includes.
This validates phase timing and callback ordering; VitaSDK remains separate.
"""
from pathlib import Path
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = (ROOT / "native/src/battle/battle_zombie_dancer.c").read_text(encoding="utf-8")
SOURCE = re.sub(r'^#include "[^"]+"\s*$', "", SOURCE, flags=re.MULTILINE)
MOCKS = r"""
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#define TD_ZBF_DANCER 1
#define ZOMBIE_COUNT 8
#define CELL_W 80.0f
#define LAWN_RIGHT_S 800.0f
#define S(x) (x)
#define TD_DANCER_COUNT 2

typedef struct { int index, generation; } ZombieHandle;
typedef struct { int used; } Plant;
typedef struct {
    int used, generation, zbh, type, dance_state, dance_intro_inside;
    int spawn_done, dancer_hold, dying, eating, attacking;
    float x, dance_intro_x, dance_t, anim, rise_t;
    ZombieHandle dancer_slots[4];
} Zombie;
typedef struct { Zombie zombies[ZOMBIE_COUNT]; } Game;
typedef struct { const char *name; } TowerDefenseZombieDef;
typedef struct {
    const char *owner;
    float walk_sec, spawn_sec, point_sec, dance_sec;
} TowerDefenseDancerDef;
typedef struct {
    Game *world;
    void *opaque;
    Plant *(*find_plant)(void *, Zombie *, int, int *);
    int (*has_vacancy)(void *, Zombie *);
    void (*spawn_backups)(void *, Zombie *, const TowerDefenseDancerDef *);
} BattleZombieDancerContext;
static const TowerDefenseDancerDef TD_DANCER_DEFS[TD_DANCER_COUNT] = {
    {"ZombieDisco", 1.0f, 0.4f, 1.0f, 1.0f},
    {"ZombiePogoJackson", 1.0f, 0.4f, 1.0f, 1.0f},
};
static const TowerDefenseZombieDef defs[] = {
    {"ZombieDisco"}, {"ZombiePogoJackson"}, {"ZombieNormal"}
};
static const TowerDefenseZombieDef *zdef(const Zombie *z) { return &defs[z->type]; }
static int zombie_col(float x) { return (int)(x / CELL_W); }
static Zombie *battle_zombie_resolve(Zombie zombies[ZOMBIE_COUNT], ZombieHandle h) {
    if (h.index < 0 || h.index >= ZOMBIE_COUNT) return NULL;
    Zombie *z = &zombies[h.index];
    return z->used && z->generation == h.generation ? z : NULL;
}
typedef struct { int plant, vacancy, spawns; } Callbacks;
static Plant *find_plant(void *opaque, Zombie *z, int col, int *out_col) {
    (void)z;
    if (out_col) *out_col = col;
    static Plant p = {1};
    return ((Callbacks *)opaque)->plant ? &p : NULL;
}
static int has_vacancy(void *opaque, Zombie *z) {
    (void)z;
    return ((Callbacks *)opaque)->vacancy;
}
static void spawn_backups(void *opaque, Zombie *z, const TowerDefenseDancerDef *dd) {
    (void)z; (void)dd;
    ++((Callbacks *)opaque)->spawns;
}
"""
CASES = r"""
int main(void) {
    Game g = {0};
    Callbacks callbacks = {0};
    BattleZombieDancerContext ctx = {
        &g, &callbacks, find_plant, has_vacancy, spawn_backups
    };
    Zombie *z = &g.zombies[0];
    z->used = 1; z->generation = 1; z->zbh = TD_ZBF_DANCER;

    /* Disco moonwalk transition consumes entry frame. */
    z->type = 0; z->dance_state = 3; z->x = 550.0f;
    assert(battle_zombie_dancer_tick(&ctx, z, 0.1f) == 1);
    assert(z->dance_state == 1 && z->dance_t == 0.0f && !z->spawn_done);

    /* Point spawns exactly once, then returns to Walk. */
    assert(battle_zombie_dancer_tick(&ctx, z, 0.2f) == 1);
    assert(callbacks.spawns == 0);
    assert(battle_zombie_dancer_tick(&ctx, z, 0.3f) == 1);
    assert(callbacks.spawns == 1 && z->spawn_done == 1);
    assert(battle_zombie_dancer_tick(&ctx, z, 0.2f) == 1);
    assert(callbacks.spawns == 1);
    assert(battle_zombie_dancer_tick(&ctx, z, 0.4f) == 1);
    assert(z->dance_state == 0 && callbacks.spawns == 1);
    assert(battle_zombie_dancer_tick(&ctx, z, 1.1f) == 0);
    assert(z->dance_state == 2);

    /* Plant collision yields control without advancing dance clock. */
    callbacks.plant = 1;
    float held_t = z->dance_t;
    assert(battle_zombie_dancer_tick(&ctx, z, 0.5f) == 0);
    assert(z->dance_t == held_t);
    callbacks.plant = 0;

    /* Dance expires to Walk if no backup vacancy. */
    assert(battle_zombie_dancer_tick(&ctx, z, 1.1f) == 1);
    assert(z->dance_state == 0);

    /* A live attacking backup pauses formation with no nearby plant. */
    Zombie *child = &g.zombies[1];
    child->used = 1; child->generation = 42; child->attacking = 1;
    z->dancer_slots[0] = (ZombieHandle){1, 42};
    float before = z->dance_t;
    assert(battle_zombie_dancer_tick(&ctx, z, 0.1f) == 1);
    assert(z->dancer_hold == 1 && z->dance_t == before);

    /* Reused slot with different generation must not block the owner. */
    child->generation = 43;
    callbacks.vacancy = 1;
    assert(battle_zombie_dancer_tick(&ctx, z, 1.1f) == 0);
    assert(z->dancer_hold == 0 && z->dance_state == 1);
    assert(battle_zombie_dancer_tick(&ctx, z, 0.5f) == 1);
    assert(callbacks.spawns == 2);

    /* Ordinary zombies cannot enter dancer actions. */
    z->zbh = 0;
    assert(battle_zombie_dancer_tick(&ctx, z, 0.1f) == 0);
    puts("T33 real Dancer C11 host transitions: PASS");
    return 0;
}
"""
with tempfile.TemporaryDirectory(prefix="pvzh_dancer_") as td:
    tmp = Path(td)
    src, exe = tmp / "dancer.c", tmp / "dancer"
    src.write_text(MOCKS + "\n" + SOURCE + "\n" + CASES, encoding="utf-8")
    subprocess.run(
        [os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall", "-Wextra",
         "-Werror", "-pedantic", str(src), "-lm", "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
