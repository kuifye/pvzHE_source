#!/usr/bin/env python3
"""T10 host integration: actual battle pool iterator + T07 action C +
actual death-state advancement; host callbacks stand in for world spawn/hurt.

This tests the real production scheduling/action/death functions, not a
re-written scheduler. It is NOT a substitute for linking 6k-line
zombie_update_one() and all plants/world/vita2d dependencies.
"""
from __future__ import annotations

import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
BATTLE_DAMAGE = ROOT / "native/src/battle/battle_damage.c"
BATTLE_ZOMBIES = ROOT / "native/src/battle/battle_zombies.c"

def function(src: str, signature: str) -> str:
    start = src.find(signature)
    # A newer stage may forward-declare the function before its definition.
    while start >= 0:
        brace = src.find("{", start)
        semicolon = src.find(";", start)
        if brace >= 0 and (semicolon < 0 or brace < semicolon):
            break
        start = src.find(signature, start + len(signature))
    if start < 0:
        raise AssertionError(f"missing production function {signature}")
    depth = 0
    for at in range(brace, len(src)):
        if src[at] == "{": depth += 1
        elif src[at] == "}":
            depth -= 1
            if depth == 0: return src[start:at+1]
    raise AssertionError(f"unbalanced production function {signature}")

def main() -> None:
    source = BATTLE_ZOMBIES.read_text(encoding="utf-8")
    if "int house = zombie_pool_tick(world, ZOMBIE_COUNT, dt, &ctx," not in source:
        raise AssertionError("production battle_zombies_update does not run pool kernel")
    death = function(BATTLE_DAMAGE.read_text(encoding="utf-8"),
                     "int battle_damage_update_death(")
    # Host executes real T09 Frozen/Butter/Dizziness and DoT functions,
    # not the old hand-written poison countdown in the simulated tick.
    status = "\n".join(function(source, sig) for sig in (
        "static int zombie_try_frozen(",
        "static int zombie_try_butter(",
        "static unsigned zombie_tick_passive_clocks(",
        "static void zombie_update_debuffs(",
        "static void zombie_update_cherry(",
        "static void zombie_try_hypno_sun_buff(",
        "static int zombie_tick_status_phase(",
    ))

    mocks = r"""
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#define BATTLE_INTERNAL_H
#define GARLIC_POISON_DPS 20.0f
#define FREEZE_SLOW_SEC 15.0f
#define HYPNO_BUFF_SUN 1
enum { ZPASSIVE_SLOW=1u, ZPASSIVE_WEAK_SLOW=2u };
enum { ZOMBIE_COUNT = 320 };
typedef struct { int phase; } GarlicState;
static inline int garlic_active(const GarlicState *g){return g&&g->phase!=0;}
typedef struct {
 int used,dying,ash_die,squashed,kind,throw_pending,throwing,imp_thrown;
 int eating,attacking,slot_marker,butter,hypno,hypno_buff,row;
 float hp,freeze,butter_time,seal_t,dizziness_t,weak_freeze;
 float cherry,hypno_t,hypno_sun_t,x;
 float throw_t,necro_cast_t,necro_spawn_t,hit_flash_t,time_scale;
 float poison_t,weaken_t,slow,red_heat_t,burn_t,frost_t;
 float die_dur,die_t,ash_t;
 double atk_t;
 GarlicState garlic;
} Zombie;
typedef struct {Zombie zombies[ZOMBIE_COUNT];} Game;
typedef struct {void (*damage_zombie)(Zombie *,float);} HostPlants;
typedef struct {HostPlants *plants;} HostEffects;
typedef struct {Game *world;HostEffects *effects;} BattleZombiesContext;
static unsigned cherry_explosions,sun_spawns;
static inline void zombie_cherry_explode(BattleZombiesContext *c,Zombie *z){
 (void)c;(void)z;cherry_explosions++;
}
static inline float cell_cy(int row){return (float)row;}
static inline void battle_world_spawn_sun(Game *w,float x,float y,int amount){
 (void)w;(void)x;(void)y;assert(amount==25);sun_spawns++;
}
static inline float zombie_burn_step(Zombie *z, float dt) {
 float step=dt<z->burn_t?dt:z->burn_t;
 z->burn_t-=dt;if(z->burn_t<0)z->burn_t=0;
 return 40.0f*step;
}
static inline float zombie_frost_step(Zombie *z, float dt) {
 float step=dt<z->frost_t?dt:z->frost_t;
 z->frost_t-=dt;if(z->frost_t<0)z->frost_t=0;
 return 10.0f*step;
}
"""
    tests = r"""
#include "zombie_pool_tick.h"
#include "zombie_special_action.h"
enum { KIND_GARG=1, KIND_NECRO=2, KIND_IMP=3, KIND_SKELETON=4, KIND_POISON=5, KIND_STOP=6, KIND_SPAWN_EARLY=7 };
static unsigned garg_releases, cast_entries, future_updates, lethal_deaths;
static unsigned long long visits[ZOMBIE_COUNT];
static void parts(Zombie *z,float dt){(void)z;(void)dt;}
static void hurt(Zombie *z,float dmg) {
 if (!z->used || z->dying) return;
 z->hp-=dmg;
 if (z->hp <= 0.0f) {
   z->dying=1;
   zombie_special_abort(z);
   z->die_dur=.4f;
   ++lethal_deaths;
 }
}
static HostPlants host_plants={hurt};
static HostEffects host_effects={&host_plants};
static BattleZombiesContext host_ctx={NULL,&host_effects};
static int tick(void *context,Zombie *z,float dt) {
 Game *game=(Game *)context;
 int index=(int)(z-game->zombies);
 assert(index>=0 && index<ZOMBIE_COUNT);
 visits[index]++;
 if(z->dying) {
   (void)battle_damage_update_death(z,dt,parts);
   return 0;
 }
 /* T13: lifetime clocks and passive effects also advance on this pool path.
  * The real production entity passes the control-entry snapshot to special
  * actions; the host tick only exercises shared status and pool scheduling. */
 (void)zombie_tick_passive_clocks(z,dt);
 if(zombie_tick_status_phase(&host_ctx,z,dt,z->dizziness_t>0.0f)) return 0;
 if(z->kind==KIND_GARG) {
   ZombieSpecialStep s=zombie_special_step_garg(z,dt,1,2.0f,2.8f);
   if(s.events & ZSPECIAL_EVENT_RELEASE_IMP) {
     assert(!z->imp_thrown);
     z->imp_thrown=1;++garg_releases;
     game->zombies[200]=(Zombie){.used=1,.hp=100.0f,.kind=KIND_IMP};
   }
 }
 if(z->kind==KIND_NECRO) {
   ZombieSpecialStep s=zombie_special_step_necro(z,dt,10.0f,1.4f);
   if(s.events & ZSPECIAL_EVENT_CAST_ENTRY) {
     ++cast_entries;
     game->zombies[201]=(Zombie){.used=1,.hp=50.0f,.kind=KIND_SKELETON};
     game->zombies[202]=(Zombie){.used=1,.hp=50.0f,.kind=KIND_SKELETON};
   }
 }
 if(z->kind==KIND_SPAWN_EARLY && !z->slot_marker) {
   z->slot_marker=1;
   game->zombies[0]=(Zombie){.used=1,.hp=80.0f,.kind=KIND_IMP};
 }
 if(z->kind==KIND_IMP || z->kind==KIND_SKELETON) ++future_updates;
 return z->kind == KIND_STOP;
}
static Zombie normal(int kind) {
 Zombie z={0};z.used=1;z.hp=1000.0f;z.kind=kind;
 return z;
}
int main(void) {
 Game game={0};
 game.zombies[1]=normal(KIND_GARG);
 game.zombies[1].throw_pending=1;
 game.zombies[2]=normal(KIND_NECRO);
 game.zombies[2].necro_spawn_t=9.8f;
 game.zombies[3]=normal(KIND_POISON);
 game.zombies[3].hp=15.0f;
 game.zombies[3].poison_t=3.0f;
 game.zombies[3].hit_flash_t=.2f;
 game.zombies[3].time_scale=2.0f;
 assert(!zombie_pool_tick(&game,ZOMBIE_COUNT,.5f,&game,tick));
 assert(cast_entries==1u && garg_releases==0u);
 assert(visits[201]==1u && visits[202]==1u);
 assert(lethal_deaths==1u && game.zombies[3].dying);
 assert(game.zombies[3].used && game.zombies[3].hit_flash_t==0.0f);
 /* A dead zombie's actual death animation clock moves under time_scale. */
 assert(!zombie_pool_tick(&game,ZOMBIE_COUNT,.6f,&game,tick));
 assert(!game.zombies[3].used);
 assert(cast_entries==1u && garg_releases==0u);
 assert(!zombie_pool_tick(&game,ZOMBIE_COUNT,1.2f,&game,tick));
 assert(garg_releases==1u && game.zombies[200].used);
 assert(visits[200]==1u); /* future slot updated in spawn frame */
 assert(cast_entries==1u);
 assert(!zombie_pool_tick(&game,ZOMBIE_COUNT,.4f,&game,tick));
 assert(garg_releases==1u);
 assert(future_updates>=6u);
 /* Spawns placed in an already visited slot cannot tick until next frame. */
 game.zombies[310]=normal(KIND_SPAWN_EARLY);
 assert(!zombie_pool_tick(&game,ZOMBIE_COUNT,.1f,&game,tick));
 assert(game.zombies[0].used && visits[0]==0u);
 assert(!zombie_pool_tick(&game,ZOMBIE_COUNT,.1f,&game,tick));
 assert(visits[0]==1u);
 /* Early win/house return prevents any later pool slots from being updated. */
 game.zombies[10]=normal(KIND_STOP);
 unsigned long long after=visits[200];
 assert(zombie_pool_tick(&game,ZOMBIE_COUNT,.1f,&game,tick)==1);
 assert(visits[200]==after);
 /* Only inactive slots are skipped, all 320 slots are safe. */
 assert(!zombie_pool_tick(NULL,ZOMBIE_COUNT,.1f,&game,tick));
 assert(!zombie_pool_tick(&game,ZOMBIE_COUNT,.1f,&game,NULL));
 /* Freeze/Butter gate production special clocks while status control time
  * still advances on a real entity-pool pass. Thaw resumes exactly once. */
 Game control={0};
 control.zombies[5]=normal(KIND_GARG);
 control.zombies[5].throw_pending=1;
 control.zombies[5].freeze=.6f;
 control.zombies[6]=normal(KIND_NECRO);
 control.zombies[6].necro_spawn_t=9.9f;
 control.zombies[6].butter_time=.6f;
 unsigned old_casts=cast_entries, old_releases=garg_releases;
 assert(!zombie_pool_tick(&control,ZOMBIE_COUNT,.2f,&control,tick));
 assert(control.zombies[5].freeze>.39f && !control.zombies[5].throwing);
 assert(control.zombies[6].butter_time>.39f &&
        control.zombies[6].necro_spawn_t==9.9f);
 assert(cast_entries==old_casts && garg_releases==old_releases);
 control.zombies[5].freeze=0.0f;
 control.zombies[6].butter_time=0.0f;
 assert(!zombie_pool_tick(&control,ZOMBIE_COUNT,.2f,&control,tick));
 assert(control.zombies[5].throwing && control.zombies[5].throw_t>.19f);
 assert(cast_entries==old_casts+1 && garg_releases==old_releases);
 control.zombies[6].dying=1;
 zombie_special_abort(&control.zombies[6]);
 control.zombies[6].die_dur=.1f;
 assert(!zombie_pool_tick(&control,ZOMBIE_COUNT,.2f,&control,tick));
 assert(!control.zombies[6].used && cast_entries==old_casts+1);
 /* Cherry under hard control: real extracted code must not pause the fuse. */
 Game effects_world={0};
 host_ctx.world=&effects_world;
 Game buffs={0};
 buffs.zombies[8]=normal(KIND_POISON);
 buffs.zombies[8].freeze=.4f;buffs.zombies[8].cherry=.15f;
 cherry_explosions=0;
 assert(!zombie_pool_tick(&buffs,ZOMBIE_COUNT,.2f,&buffs,tick));
 assert(cherry_explosions==1u&&buffs.zombies[8].cherry==0.0f);
 assert(!zombie_pool_tick(&buffs,ZOMBIE_COUNT,.1f,&buffs,tick));
 assert(cherry_explosions==1u);
 puts("T13 / T10 real pool scheduler, passive status, specials and death PASS");
 return 0;
}
"""
    with tempfile.TemporaryDirectory(prefix="pvzh_t10_") as td:
        root = Path(td)
        generated = root / "integration.c"
        exe = root / "integration"
        # Both production C units use the same host-only Zombie / Game types.
        # The platform's battle_internal.h is suppressed by its include guard.
        stub = root / "headless_stub.h"
        stub.write_text(mocks, encoding="utf-8")
        generated.write_text(
            '#include "zombie_pool_tick.h"\n'
            '#include "zombie_special_action.h"\n'
            + death + "\n" + status + "\n" + tests, encoding="utf-8")
        cmd = [os.environ.get("CC", "cc"), "-std=c11", "-O2",
               "-Wall", "-Wextra", "-Werror", "-pedantic",
               "-I", str(ROOT / "native/src/battle"),
               "-include", str(stub),
               str(ROOT / "native/src/battle/zombie_special_action.c"),
               str(generated), "-lm", "-o", str(exe)]
        subprocess.run(cmd,check=True)
        subprocess.run([str(exe)],check=True)

if __name__ == "__main__":
    main()
