#!/usr/bin/env python3
"""Compile the real T09 controls and continuous damage functions with host stubs.

The actual function bodies are extracted from battle_zombies.c. Only the
platform/scene dependencies and damage sink are mocked. This deliberately
does not pretend to compile the 6k-line full battle loop.
"""
from __future__ import annotations
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "native/src/battle/battle_zombies.c"

def extract(source: str, signature: str) -> str:
    at = source.find(signature)
    # Skip forward declarations. Only return a real definition with a body.
    while at >= 0:
        opening = source.find("{", at)
        semicolon = source.find(";", at)
        if opening >= 0 and (semicolon < 0 or opening < semicolon):
            break
        at = source.find(signature, at + len(signature))
    if at < 0:
        raise AssertionError(f"missing real production function: {signature}")
    depth = 0
    for i in range(opening, len(source)):
        if source[i] == "{": depth += 1
        if source[i] == "}":
            depth -= 1
            if not depth:
                return source[at:i+1]
    raise AssertionError(f"unbalanced function: {signature}")

def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    signatures = (
        "static int zombie_try_frozen(",
        "static int zombie_try_butter(",
        "static unsigned zombie_tick_passive_clocks(",
        "static void zombie_update_debuffs(",
        "static void zombie_update_cherry(",
        "static void zombie_try_hypno_sun_buff(",
        "static int zombie_tick_status_phase(",
    )
    production = "\n".join(extract(source, fn) for fn in signatures)
    if source.count("zombie_tick_status_phase(ctx, z, dt, 1)") != 1:
        raise AssertionError("dizzy branch must use the unified status phase")
    if source.count("zombie_tick_status_phase(ctx, z, dt, 0)") != 1:
        raise AssertionError("normal branch must use the unified status phase")
    if source.count("zombie_update_debuffs(ctx, z, dt);") != 1:
        raise AssertionError("continuous effects must have one canonical tick")
    phase = extract(source, "static int zombie_tick_status_phase(")
    for effect in ("zombie_update_cherry(ctx, z, dt);",
                   "zombie_try_hypno_sun_buff(ctx, z, dt);"):
        if phase.count(effect) != 1:
            raise AssertionError("passive timed effects must tick once in status phase: " + effect)

    mocks = r"""
#include <assert.h>
#include <math.h>
#include <stdio.h>
#define FREEZE_SLOW_SEC 15.0f
#define GARLIC_POISON_DPS 20.0f
#define HYPNO_BUFF_SUN 1
enum { ZPASSIVE_SLOW=1u, ZPASSIVE_WEAK_SLOW=2u };
typedef struct {
 float freeze,slow,weak_freeze,butter_time,poison_t,weaken_t,seal_t;
 float burn_t,frost_t,red_heat_t,dizziness_t,cherry,hypno_t,hypno_sun_t;
 float hp,x;
 int used,dying,eating,butter,hypno,hypno_buff,row;
} Zombie;
typedef struct { int marker; } Game;
typedef struct {void (*damage_zombie)(Zombie *, float);} MockPlants;
typedef struct {MockPlants *plants;} MockEffects;
typedef struct {Game *world; MockEffects *effects;} BattleZombiesContext;
static unsigned damage_calls, cherry_explosions, sun_spawns;
static void zombie_cherry_explode(BattleZombiesContext *ctx,Zombie *z){
 (void)ctx;(void)z;cherry_explosions++;
}
static float cell_cy(int row){return (float)row;}
static void battle_world_spawn_sun(Game *w,float x,float y,int amount){
 (void)w;(void)x;(void)y;assert(amount==25);sun_spawns++;
}
static void damage_zombie(Zombie *z, float damage) {
 damage_calls++;
 z->hp -= damage;
 if(z->hp <= 0.0f) z->dying = 1;
}
/* Only the elemental tick helpers are mocked. Their behavior is trivial
 * for the purposes of testing whether status updates are skipped or doubled. */
static float zombie_burn_step(Zombie *z,float dt) {
 float consumed=z->burn_t<dt?z->burn_t:dt;
 z->burn_t-=dt;if(z->burn_t<0.0f)z->burn_t=0.0f;
 return 40.0f*consumed;
}
static float zombie_frost_step(Zombie *z,float dt) {
 float consumed=z->frost_t<dt?z->frost_t:dt;
 z->frost_t-=dt;if(z->frost_t<0.0f)z->frost_t=0.0f;
 return 10.0f*consumed;
}
static int near(float a,float b){return fabsf(a-b)<0.0001f;}
static Zombie live(void){ Zombie z={0};z.used=1;z.hp=1000.0f;return z; }
"""
    tests = r"""
int main(void) {
 MockPlants plants={damage_zombie};
 MockEffects effects={&plants};
 Game world={0};
 BattleZombiesContext ctx={&world,&effects};
 Zombie z=live();
 z.freeze=3.0f;z.poison_t=1.0f;z.burn_t=1.0f;z.frost_t=1.0f;
 damage_calls=0;
 assert(zombie_tick_status_phase(&ctx,&z,.5f,0));
 assert(near(z.freeze,2.5f));
 assert(near(z.poison_t,.5f) && near(z.burn_t,.5f) && near(z.frost_t,.5f));
 assert(damage_calls==3u);
 assert(near(z.hp,1000.0f-(20.0f+40.0f+10.0f)*.5f));
 assert(zombie_tick_status_phase(&ctx,&z,.5f,0));
 assert(damage_calls==6u && near(z.freeze,2.0f));
 assert(near(z.poison_t,0) && near(z.burn_t,0) && near(z.frost_t,0));
 /* An additional frozen frame with no active effect must not replay damage. */
 assert(zombie_tick_status_phase(&ctx,&z,.2f,0));
 assert(damage_calls==6u);
 z=live();z.butter_time=1.0f;z.poison_t=1.0f;damage_calls=0;
 assert(zombie_tick_status_phase(&ctx,&z,.5f,0));
 assert(near(z.butter_time,.5f) && near(z.poison_t,.5f));
 assert(damage_calls==1u);
 /* Control deadlines run concurrently, with one continuous-effect tick. */
 z=live();z.freeze=1.0f;z.butter_time=1.0f;z.burn_t=1.0f;
 assert(zombie_tick_status_phase(&ctx,&z,.5f,0));
 assert(near(z.freeze,.5f) && near(z.butter_time,.5f) &&
        near(z.burn_t,.5f));
 assert(!zombie_tick_status_phase(&ctx,&z,.5f,0));
 assert(near(z.freeze,0)&&near(z.butter_time,0)&&near(z.slow,FREEZE_SLOW_SEC));
 /* Dizziness continues to tick both control timers and effects once. */
 z=live();z.dizziness_t=1.0f;z.freeze=1.0f;z.butter_time=1.0f;
 z.frost_t=.8f;z.eating=1;damage_calls=0;
 assert(zombie_tick_status_phase(&ctx,&z,.5f,1));
 assert(near(z.dizziness_t,.5f) && near(z.freeze,.5f));
 assert(near(z.butter_time,.5f) && near(z.frost_t,.3f));
 assert(!z.eating && damage_calls==1u);
 /* A lethal poison tick cannot also invoke burn/frost damage. */
 z=live();z.hp=1.0f;z.freeze=3.0f;z.poison_t=1.0f;z.burn_t=1.0f;z.frost_t=1.0f;
 damage_calls=0;
 assert(zombie_tick_status_phase(&ctx,&z,.5f,0));
 assert(z.dying && damage_calls==1u && near(z.burn_t,1.0f) &&
        near(z.frost_t,1.0f));
 /* Uncontrolled zombie ticks effects then receives action permission. */
 z=live();z.poison_t=.3f;damage_calls=0;
 assert(!zombie_tick_status_phase(&ctx,&z,.1f,0));
 assert(damage_calls==1u && near(z.poison_t,.2f));
 /* Passive timers continue through control and special-action early returns.
  * Bit snapshots retain last-frame slowdown movement even if clock hits zero. */
 z=live();z.hypno=1;z.hypno_t=.2f;z.slow=.1f;z.weak_freeze=.4f;
 unsigned mask=zombie_tick_passive_clocks(&z,.2f);
 assert(mask==(ZPASSIVE_SLOW|ZPASSIVE_WEAK_SLOW));
 assert(!z.hypno&&near(z.hypno_t,0)&&near(z.slow,0)&&near(z.weak_freeze,.2f));
 z=live();z.hypno=1;z.freeze=2.0f;
 mask=zombie_tick_passive_clocks(&z,.1f);
 assert(mask==0&&near(z.freeze,0));
 /* Expiring Cherry fires once while frozen. Its counter never doubles. */
 z=live();z.freeze=1.0f;z.cherry=.4f;cherry_explosions=0;
 assert(zombie_tick_status_phase(&ctx,&z,.2f,0));
 assert(near(z.cherry,.2f)&&cherry_explosions==0);
 assert(zombie_tick_status_phase(&ctx,&z,.2f,0));
 assert(near(z.cherry,0)&&cherry_explosions==1);
 assert(zombie_tick_status_phase(&ctx,&z,.2f,0));
 assert(cherry_explosions==1);
 /* Ally sunlight buff also advances under Butter/Dizziness without movement. */
 z=live();z.butter_time=2.0f;z.hypno_buff=HYPNO_BUFF_SUN;
 z.hypno_sun_t=.1f;sun_spawns=0;
 assert(zombie_tick_status_phase(&ctx,&z,.2f,0));
 assert(sun_spawns==1&&near(z.hypno_sun_t,5.0f));
 z=live();z.dizziness_t=1.0f;z.cherry=.1f;
 assert(zombie_tick_status_phase(&ctx,&z,.2f,1));
 assert(cherry_explosions==2);
 /* Poison kills first: no Cherry explosion or Sun spawn after death. */
 z=live();z.hp=1.0f;z.poison_t=1.0f;z.cherry=.1f;
 z.hypno_buff=HYPNO_BUFF_SUN;z.hypno_sun_t=.1f;
 assert(zombie_tick_status_phase(&ctx,&z,.2f,0));
 assert(z.dying&&cherry_explosions==2&&sun_spawns==1);
 puts("T13 passive clocks / timed Cherry-Sun effects / T09 status phase PASS");
 return 0;
}
"""
    with tempfile.TemporaryDirectory(prefix="pvzh_t09_") as td:
        path = Path(td) / "phase.c"
        exe = Path(td) / "phase"
        path.write_text(mocks + "\n" + production + "\n" + tests,
                        encoding="utf-8")
        command = [os.environ.get("CC", "cc"), "-std=c11", "-O2",
                   "-Wall", "-Wextra", "-Werror", "-pedantic",
                   str(path), "-lm", "-o", str(exe)]
        subprocess.run(command, check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
