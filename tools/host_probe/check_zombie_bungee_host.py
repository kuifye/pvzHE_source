#!/usr/bin/env python3
"""T35: compile the real Bungee state-machine C body with minimal host stubs.

Exercises Drop/Wait/HypnoHold/Grab/Rise, umbrella interception, hypnosis
interrupt, and overlapping sleep claims. Not a VitaSDK/full-game build.
"""
from pathlib import Path
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = (ROOT / "native/src/battle/battle_zombie_bungee.c").read_text(encoding="utf-8")
SOURCE = re.sub(r'^#include "[^"]+"\s*$', "", SOURCE, flags=re.MULTILINE)

MOCKS = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define ROWS 2
#define COLS 2
#define ZOMBIE_COUNT 8
#define TD_SLOT_COUNT 6
#define TD_SLOT_GROUND 0
#define TD_SLOT_WATER 1
#define TD_SLOT_AIR 2
#define TD_SLOT_POT 3
#define TD_SLOT_LILYPAD 4
#define TD_SLOT_SURROUND 5
#define TD_ZBF_BUNGEE 1
#define TD_ZP_NONE 0
#define TD_ZP_SMALL 1
#define TD_ZP_NORMAL 2
#define TD_ZP_HUGE 4
#define TD_ZP_VEHICLE 5
#define TD_ZP_BOSS 6
#define TD_ZBF_HYPNO 2
#define ZS_BUNGI_GRAB 8
#define ZS_BUNGI_HOLD 9
#define BUNGI_TOP_Z 600.0f
#define BUNGI_DROP_SEC 1.0f
#define BUNGI_WAIT_SEC 3.0f
#define BUNGI_RISE_SEC 1.5f
#define BUNGI_HYPNO_HOLD_SEC 10.0f

typedef struct {
    int used, type, hypno_sleep;
} Plant;
typedef struct {
    int used, dying, hypno, zbh, type, row, bungi_row, bungi_col;
    int bungi_state, bungi_all, bungi_plant, bungi_grabbed;
    int bungi_carry, bungi_payload_type;
    int eating, attacking;
    float x, bungi_t, bungi_z, anim;
} Zombie;
typedef struct {
    Plant plants[ROWS][COLS][TD_SLOT_COUNT];
    Zombie zombies[ZOMBIE_COUNT];
} Game;
typedef struct { Game *world; } BattleZombieBungeeContext;
typedef struct { int physique; } TowerDefenseZombieDef;
static const TowerDefenseZombieDef mock_payload_def = { 2 };
static const TowerDefenseZombieDef *zdef_of(int type) {
    (void)type; return &mock_payload_def;
}
static float zombie_sprite_world_h(int type) { (void)type; return 0.0f; }
typedef struct { const char *saveName; } TowerDefensePlantRow;

static int mock_umbrella, mock_block_count;
static TowerDefensePlantRow spike = {"PlantSpikeRock"};
static TowerDefensePlantRow ordinary = {"PlantPeashooter"};
static const TowerDefensePlantRow *pdef(int type) {
    return type == 99 ? &spike : &ordinary;
}
static Plant *battle_umbrella_cover(Game *world, int row, int col) {
    (void)world; (void)row; (void)col;
    static Plant dummy;
    return mock_umbrella ? &dummy : NULL;
}
static void battle_umbrella_block_anim(Plant *p) {
    (void)p;
    ++mock_block_count;
}
static float zombie_sprite_bungi_sec(int type, int state) {
    (void)type; (void)state;
    return 0.0f;
}
static int zombie_sprite_native_event_time(int type, int state, int variant,
                                           const char *event, double *at, double *duration) {
    (void)type; (void)variant;
    if (state != ZS_BUNGI_GRAB || strcmp(event, "grab")) return 0;
    *at = 1.0; *duration = 1.25;
    return 1;
}
static float cell_cx(int col) { return (float)(col * 80 + 40); }
"""

CASES = r"""
static void reset_game(Game *g) {
    memset(g, 0, sizeof(*g));
    mock_umbrella = mock_block_count = 0;
}
static Zombie *spawn_bungee(Game *g, int index, int ability_flags) {
    Zombie *z = &g->zombies[index];
    *z = (Zombie){0};
    z->used = 1;
    z->zbh = TD_ZBF_BUNGEE | ability_flags;
    z->bungi_row = 0;
    z->bungi_col = 0;
    z->bungi_z = BUNGI_TOP_Z;
    return z;
}
int main(void) {
    Game g = {0};
    BattleZombieBungeeContext ctx = {&g};
    Plant *base = &g.plants[0][0][TD_SLOT_GROUND];
    Plant *extra = &g.plants[0][0][TD_SLOT_POT];

    /* Normal sequence: drop, wait, steal first occupied plant, rise. */
    reset_game(&g);
    base->used = extra->used = 1;
    base->type = 10; extra->type = 11;
    Zombie *a = spawn_bungee(&g, 0, 0);
    assert(battle_zombie_bungee_tick(&ctx, a, 1.0f, 0) == 1);
    assert(a->bungi_state == 1 && a->bungi_z == 0.0f);
    battle_zombie_bungee_tick(&ctx, a, 3.0f, 0);
    assert(a->bungi_state == 2);
    battle_zombie_bungee_tick(&ctx, a, 0.6f, 0);
    assert(a->bungi_grabbed == 1 && !base->used && extra->used);
    battle_zombie_bungee_tick(&ctx, a, 0.025f, 0);
    assert(a->bungi_state == 3);
    battle_zombie_bungee_tick(&ctx, a, 1.5f, 0);
    assert(!a->used);

    /* Umbrella skips Wait/Grab and never deletes the plant. */
    reset_game(&g);
    base->used = 1;
    a = spawn_bungee(&g, 0, 0);
    mock_umbrella = 1;
    battle_zombie_bungee_tick(&ctx, a, BUNGI_DROP_SEC * 0.90f, 0);
    assert(a->bungi_state == 0 && mock_block_count == 0);
    battle_zombie_bungee_tick(&ctx, a, BUNGI_DROP_SEC * 0.05f, 0);
    assert(a->bungi_state == 3 && base->used && mock_block_count == 1);
    assert(a->bungi_z > 0.0f && a->bungi_z <= 40.0f);

    /* HypnoHold locks the plant for 10 seconds, then permits Grab. */
    reset_game(&g);
    base->used = 1;
    a = spawn_bungee(&g, 0, TD_ZBF_HYPNO);
    a->bungi_state = 1; a->bungi_z = 0.0f;
    battle_zombie_bungee_tick(&ctx, a, 3.0f, 0);
    assert(a->bungi_state == 4 && base->hypno_sleep);
    battle_zombie_bungee_tick(&ctx, a, 9.9f, 0);
    assert(a->bungi_state == 4 && base->used);
    battle_zombie_bungee_tick(&ctx, a, 0.2f, 0);
    assert(a->bungi_state == 2);

    /* Cancellation preserves current altitude and wakes a lone claim. */
    reset_game(&g);
    base->used = base->hypno_sleep = 1;
    a = spawn_bungee(&g, 0, TD_ZBF_HYPNO);
    a->bungi_state = 4; a->bungi_z = 300.0f; a->hypno = 1;
    battle_zombie_bungee_tick(&ctx, a, 0.0f, 0);
    assert(a->bungi_state == 3 && a->bungi_t == 0.75f);
    assert(a->bungi_z == 300.0f && base->used && !base->hypno_sleep);

    /* Two active overlapping claims: cancel one without waking the other. */
    reset_game(&g);
    base->used = extra->used = 1;
    base->hypno_sleep = extra->hypno_sleep = 1;
    a = spawn_bungee(&g, 0, TD_ZBF_HYPNO);
    Zombie *b = spawn_bungee(&g, 1, TD_ZBF_HYPNO);
    a->bungi_state = b->bungi_state = 4;
    a->bungi_z = b->bungi_z = 0.0f;
    a->bungi_all = 1; b->bungi_all = 0;
    a->hypno = 1;
    battle_zombie_bungee_tick(&ctx, a, 0.0f, 0);
    assert(base->hypno_sleep == 1 && extra->hypno_sleep == 0);
    b->hypno = 1;
    battle_zombie_bungee_tick(&ctx, b, 0.0f, 0);
    assert(base->hypno_sleep == 0 && extra->hypno_sleep == 0);

    /* v383: freeze/butter hold pauses the entire bungee state machine. */
    reset_game(&g);
    base->used = 1;
    a = spawn_bungee(&g, 0, 0);
    battle_zombie_bungee_tick(&ctx, a, 1.0f, 0);   /* drop finishes -> Wait */
    assert(a->bungi_state == 1 && a->bungi_t == 0.0f);
    battle_zombie_bungee_tick(&ctx, a, 2.0f, 1);   /* held 2 s: clock frozen */
    assert(a->bungi_state == 1 && a->bungi_t == 0.0f && base->used);
    battle_zombie_bungee_tick(&ctx, a, 1.0f, 0);   /* only active wait counts */
    assert(a->bungi_state == 1 && a->bungi_t == 1.0f && base->used);
    battle_zombie_bungee_tick(&ctx, a, 2.0f, 0);
    assert(a->bungi_state == 2);                   /* 3 s active wait -> Grab */
    battle_zombie_bungee_tick(&ctx, a, 0.5f, 1);   /* frozen during Grab: no steal */
    assert(a->bungi_state == 2 && a->bungi_grabbed == 0 && base->used);
    battle_zombie_bungee_tick(&ctx, a, 0.6f, 0);
    assert(a->bungi_grabbed == 1 && !base->used);

    puts("T35 real Bungee C11 host transitions: PASS");
    return 0;
}
"""

with tempfile.TemporaryDirectory(prefix="pvzh_bungee_") as td:
    tmp = Path(td)
    src = tmp / "bungee_host.c"
    exe = tmp / "bungee_host"
    src.write_text(MOCKS + "\n" + SOURCE + "\n" + CASES, encoding="utf-8")
    subprocess.run(
        [os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall", "-Wextra",
         "-Werror", "-pedantic", str(src), "-o", str(exe)],
        check=True,
    )
    subprocess.run([str(exe)], check=True)
