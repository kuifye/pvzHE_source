#!/usr/bin/env python3
"""T34: compile production Pole Run/Jump code on C11 host and run transitions.

Covers non-blocking Run, early-return on Jump entry, tall blocker Bonk,
event-driven landing, and jump animation fallbacks. Not a VitaSDK build.
"""
from pathlib import Path
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = (ROOT / "native/src/battle/battle_zombie_pole.c").read_text(encoding="utf-8")
SOURCE = re.sub(r'^#include "[^"]+"\s*$', "", SOURCE, flags=re.MULTILINE)
MOCKS = r"""
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#define TD_ZBF_POLE 1
#define ZS_JUMP 7
#define POLE_JUMP_ADVANCE 148.0f
#define S(x) (x)
typedef struct { int type; } Plant;
typedef struct {
    int zbh, pole_done, pole_state, eating, attacking, type;
    float pole_jt, anim, x, speed;
} Zombie;
typedef struct { float speed; } TowerDefenseZombieDef;
typedef struct {
    void *opaque;
    Plant *(*lookahead)(void *, const Zombie *, int, int *);
} BattleZombiePoleContext;

static int mock_bonk, mock_native, mock_no_jump;
static const TowerDefenseZombieDef def = {1.25f};
static const TowerDefenseZombieDef *zdef(const Zombie *z) {
    (void)z;
    return &def;
}
static float cell_cx(int col) { return col * 80.0f + 40.0f; }
static int pb_is_tall(int type) { return type == 2; }
static void audio_sfx_play(const char *name) {
    if (!strcmp(name, "Bonk")) ++mock_bonk;
}
static int zombie_sprite_anim_ev(int type, int state, int variant,
                                 int *frames, float *fps, int *event) {
    (void)type; (void)state; (void)variant;
    if (mock_no_jump) return 0;
    if (frames) *frames = 43;
    if (fps) *fps = 12.0f;
    if (event) *event = 21;
    return 1;
}
static int zombie_sprite_native_event_time(int type, int state, int variant,
                                           const char *name,
                                           double *time, double *duration) {
    (void)type; (void)state; (void)variant;
    if (!mock_native) return 0;
    if (!strcmp(name, "check")) *time = 0.4;
    else if (!strcmp(name, "jumpOver")) *time = 0.6;
    else return 0;
    *duration = 2.0;
    return 1;
}
typedef struct { int has_target, tall, target_col; } Callbacks;
static Plant *lookahead(void *opaque, const Zombie *z, int col, int *out_col) {
    (void)z; (void)col;
    Callbacks *c = (Callbacks *)opaque;
    static Plant p;
    if (!c->has_target) return NULL;
    if (out_col) *out_col = c->target_col;
    p.type = c->tall ? 2 : 1;
    return &p;
}
"""
CASES = r"""
int main(void) {
    Callbacks cb = {0};
    BattleZombiePoleContext ctx = {&cb, lookahead};
    Zombie z = {0};
    z.zbh = TD_ZBF_POLE;
    z.pole_state = 1;
    z.x = 400.0f; z.speed = 3.0f;
    Plant fake = {0};
    Plant *target = &fake;

    /* Run without a plant doesn't consume ordinary movement. */
    assert(battle_zombie_pole_tick(&ctx, &z, 0.1f, 4, &target) == 0);
    assert(target == NULL && z.pole_state == 1 && z.anim == 0.2f);

    /* Acquiring a blocker switches to Jump and consumes this tick. */
    cb.has_target = 1; cb.target_col = 4;
    target = &fake;
    assert(battle_zombie_pole_tick(&ctx, &z, 0.1f, 4, &target) == 1);
    assert(z.pole_state == 2 && z.pole_jt == 0.0f && z.x == 400.0f);

    /* Full Jump advances x once at landing, not on intermediate frames. */
    cb.has_target = 0;
    assert(battle_zombie_pole_tick(&ctx, &z, 0.3f, 4, &target) == 1);
    assert(z.x == 400.0f && z.pole_state == 2);
    assert(battle_zombie_pole_tick(&ctx, &z, 1.6f, 4, &target) == 1);
    assert(z.pole_state == 0 && z.pole_done && z.x == 252.0f);
    assert(z.speed == 1.25f);

    /* A tall blocker in check phase stops at blocker center + 40. */
    z.pole_done = 0; z.pole_state = 2; z.pole_jt = 0.0f;
    z.x = 400.0f; z.speed = 3.0f; cb.has_target = cb.tall = 1;
    cb.target_col = 2;
    assert(battle_zombie_pole_tick(&ctx, &z, 0.95f, 4, &target) == 1);
    assert(z.pole_state == 0 && z.pole_done && z.x == 240.0f);
    assert(mock_bonk == 1 && z.speed == 1.25f);

    /* When native events exist, jumpOver latches the flag before landing. */
    z.pole_done = 0; z.pole_state = 2; z.pole_jt = 0.0f;
    cb.has_target = 0; mock_native = 1;
    assert(battle_zombie_pole_tick(&ctx, &z, 0.31f, 4, &target) == 1);
    assert(z.pole_done == 1 && z.pole_state == 2);
    assert(battle_zombie_pole_tick(&ctx, &z, 0.7f, 4, &target) == 1);
    assert(z.pole_state == 0);

    /* T38: an unregistered Jump (Raker) must never teleport past a plant. */
    mock_native = 0; mock_no_jump = 1;
    cb.has_target = 1; cb.tall = 0;
    z.pole_done = 0; z.pole_state = 1; z.pole_jt = 0.0f;
    z.x = 400.0f; z.speed = 3.0f; target = &fake;
    assert(battle_zombie_pole_tick(&ctx, &z, .1f, 4, &target) == 0);
    assert(z.pole_done && z.pole_state == 0 && z.x == 400.0f);
    assert(z.speed == 1.25f);
    mock_no_jump = 0;

    /* T38: a tall plant introduced AFTER the one-shot check event
     * must not retroactively bonk an already-airborne polevaulter. */
    cb.has_target = 0; cb.tall = 0;
    z.pole_done = 0; z.pole_state = 2; z.pole_jt = 0.0f;
    z.x = 400.0f; z.speed = 3.0f;
    int previous_bonks = mock_bonk;
    assert(battle_zombie_pole_tick(&ctx, &z, 1.0f, 4, &target) == 1);
    assert(z.x == 400.0f && z.pole_state == 2);
    cb.has_target = 1; cb.tall = 1;
    assert(battle_zombie_pole_tick(&ctx, &z, 1.0f, 4, &target) == 1);
    assert(z.x == 252.0f && z.pole_done && z.pole_state == 0);
    assert(mock_bonk == previous_bonks);
    puts("T34/T38 real Pole C11 host transitions: PASS");
    return 0;
}
"""
with tempfile.TemporaryDirectory(prefix="pvzh_pole_") as td:
    tmp = Path(td)
    src, exe = tmp / "pole.c", tmp / "pole"
    src.write_text(MOCKS + "\n" + SOURCE + "\n" + CASES, encoding="utf-8")
    subprocess.run(
        [os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall", "-Wextra",
         "-Werror", "-pedantic", str(src), "-lm", "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
