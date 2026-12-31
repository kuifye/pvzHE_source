#!/usr/bin/env python3
"""Host regression for actual zombie priority dispatchers and phase wiring.

Compiles the two production helper bodies against call-order mocks. Structural
checks cover their placement in zombie_update_one; this is NOT a full battle or
PS Vita build.
"""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "native/src/battle/battle_zombies.c"
MELEE = ROOT / "native/src/battle/battle_zombie_melee_attack.c"

def function(src, signature):
    start = src.find(signature)
    if start < 0:
        raise AssertionError("production symbol missing: " + signature)
    opening = src.find("{", start)
    depth = 0
    for i in range(opening, len(src)):
        if src[i] == "{": depth += 1
        if src[i] == "}":
            depth -= 1
            if depth == 0: return src[start:i+1]
    raise AssertionError("unbalanced production function")

def verify_source(src, melee_src):
    whole = function(src, "static int zombie_update_one(")
    early = function(src, "static int zombie_tick_early_visual_exit(")
    presentation = function(src, "static int zombie_tick_presentation_and_death(")
    contact = function(src, "static int zombie_contact_tick(")
    target = function(src, "static ZombieContactOutcome zombie_contact_prepare(")
    acquire = function(src, "static ZombieContactOutcome zombie_contact_acquire(")
    obstacle = function(src, "static ZombieContactOutcome zombie_contact_obstacle_actions(")
    choice = function(src, "static ZombieContactOutcome zombie_contact_attack_choice(")
    vehicle = function(src, "static ZombieContactOutcome zombie_contact_vehicle_move(")
    bite_adapter = function(src, "static int zombie_bite_plant(")
    bite = function(melee_src, "int battle_zombie_melee_bite_plant(")
    pre = function(src, "static int zombie_try_precontrol_exclusive(")
    post = function(src, "static int zombie_try_postcontrol_exclusive(")
    ordered = (
        "zombie_tick_early_visual_exit(ctx, z, dt)",
        "zombie_tick_presentation_and_death(ctx, z, dt)",
        "const unsigned passive_on_entry = zombie_tick_passive_clocks(z, dt);",
        "zombie_tick_status_phase(ctx, z, dt, 0)",
        "zombie_try_precontrol_exclusive(ctx, z, dt, control_held_on_entry)",
        "if (status_blocked) return 0;",
        "zombie_try_postcontrol_exclusive(ctx, z, dt, &spd)",
        "zombie_try_vehicle_fire(ctx,z,dt)",
        "zombie_contact_tick(ctx, z, dt, spd, zscale)",
    )
    positions = [whole.index(item) for item in ordered]
    assert positions == sorted(positions), "production update order must remain monotonic"
    assert whole.count("zombie_tick_status_phase(ctx, z, dt, 0)") == 1
    assert whole.count("zombie_tick_status_phase(ctx, z, dt, 1)") == 1
    assert "zombie_tick_status_phase(ctx, z, dt, z->dizziness_t > 0.0f)" in early
    assert "if (!z->used || z->dying) return 0;" in whole
    assert "zombie_update_debuffs(ctx, z, dt)" not in whole
    assert whole.count("zombie_tick_passive_clocks(z, dt)") == 1  # regular
    assert early.count("zombie_tick_passive_clocks(z, dt)") == 1  # angel slide
    assert whole.index("const int control_held_on_entry") < whole.index("const unsigned passive_on_entry")
    assert "zombie_try_selfdestruct(ctx, z, dt, control_held_on_entry)" in pre
    assert "zombie_try_bungee(ctx, z, dt, control_held_on_entry)" in pre
    fuse = function(src, "static int zombie_try_selfdestruct(")
    assert "if (z->dying || control_held_on_entry) return 0;" in fuse
    assert "if (z->blowing)" in early
    assert "zombie_try_death(ctx, z, dt)" in presentation
    # The contact-stage return distinction preserves previous full-tick semantics:
    # STOP -> 0, HOUSE -> 1; pogo and vehicle can terminate the whole tick.
    assert "outcome == ZCONTACT_HOUSE" in contact
    assert "zombie_contact_acquire(ctx, z, dt, &state)" in target
    assert "zombie_contact_obstacle_actions(ctx, z, dt, zscale, &state, &special)" in target
    assert "zombie_contact_attack_choice(ctx, z, dt, &state)" in target
    assert "zombie_contact_vehicle_move(ctx, z, dt, zscale, &state)" in target
    assert obstacle.count("return zombie_check_house(ctx, z) ? ZCONTACT_HOUSE : ZCONTACT_CONSUMED;") == 1
    assert vehicle.count("return zombie_check_house(ctx, z) ? ZCONTACT_HOUSE : ZCONTACT_CONSUMED;") == 1
    assert "if (zombie_bite_plant(ctx, z, target, tcol, foe, dt)) return 0;" in contact
    assert "battle_zombie_melee_bite_plant(&melee, z, target, tcol, foe, dt)" in bite_adapter
    assert "zombie_smash_resolve(ctx, z, hurt, cell_cx(tcol), foe, 1)" in bite
    assert "ctx->hypno_reaction(ctx->reaction_ctx, z, target)" in bite
    assert "zombie_update_crush(ctx, z, &target)" in acquire
    pre_order = ("zombie_try_tp_fade","zombie_try_boss","zombie_try_airdrop","zombie_try_bungee",
                 "zombie_try_selfdestruct","zombie_try_coldfield","zombie_try_gene")
    assert [pre.index(x+"(") for x in pre_order] == sorted(pre.index(x+"(") for x in pre_order)
    post_order = ("zombie_try_garlic","zombie_try_garg_throw","zombie_try_gasp",
                  "zombie_try_rising","zombie_try_necro_ability",
                  "zombie_try_ability","zombie_special_tick")
    assert [post.index(x+"(") for x in post_order] == sorted(post.index(x+"(") for x in post_order)
    assert "zombie_special_tick(ctx, z, spd, dt)" in post
    assert "zombie_special_tick(ctx, z, &spd, dt)" not in post
    return pre, post

HOST = r"""
#include <assert.h>
#include <stdio.h>
typedef struct { int eating; float seal_t; } Zombie;
typedef struct { int placeholder; } BattleZombiesContext;
enum { TP=1,BOSS,AIRDROP,BUNGEE,SELF,COLD,GENE,GARLIC,GARG,GASP,RISE,NECRO,ABILITY,SPECIAL };
static int events[32], n, trigger;
static int record(int id) { assert(n<32);events[n++]=id;return id==trigger; }
static int zombie_try_tp_fade(Zombie *z,float dt){(void)z;(void)dt;return record(TP);}
static int zombie_try_boss(BattleZombiesContext *c,Zombie *z,float dt){(void)c;(void)z;(void)dt;return record(BOSS);}
static int zombie_try_airdrop(Zombie *z,float dt){(void)z;(void)dt;return record(AIRDROP);}
static int last_bungee_held;
static int zombie_try_bungee(BattleZombiesContext *c,Zombie *z,float dt,int held){(void)c;(void)z;(void)dt;last_bungee_held=held;return record(BUNGEE);}
static int last_fuse;
static int zombie_try_selfdestruct(BattleZombiesContext *c,Zombie *z,float dt,int fuse_held){
 (void)c;(void)z;(void)dt;last_fuse=fuse_held;return record(SELF);
}
static int zombie_try_coldfield(BattleZombiesContext *c,Zombie *z,float dt){(void)c;(void)z;(void)dt;return record(COLD);}
static int zombie_try_gene(BattleZombiesContext *c,Zombie *z,float dt){(void)c;(void)z;(void)dt;return record(GENE);}
static int zombie_try_garlic(Zombie *z,float dt,float spd){(void)z;(void)dt;(void)spd;return record(GARLIC);}
static int zombie_try_garg_throw(BattleZombiesContext *c,Zombie *z,float dt){(void)c;(void)z;(void)dt;return record(GARG);}
static int zombie_try_gasp(BattleZombiesContext *c,Zombie *z,float dt){(void)c;(void)z;(void)dt;return record(GASP);}
static int zombie_try_rising(Zombie *z,float dt){(void)z;(void)dt;return record(RISE);}
static int zombie_try_necro_ability(BattleZombiesContext *c,Zombie *z,float dt){(void)c;(void)z;(void)dt;return record(NECRO);}
static int zombie_try_ability(BattleZombiesContext *c,Zombie *z,float dt){(void)c;(void)z;(void)dt;return record(ABILITY);}
static int zombie_special_tick(BattleZombiesContext *c,Zombie *z,float *spd,float dt){(void)c;(void)z;(void)dt;*spd+=7.0f;return record(SPECIAL);}
"""
CASES = r"""
int main(void) {
    BattleZombiesContext ctx={0};
    Zombie z={.eating=1};float spd=12.0f;
    trigger=BOSS;n=0;
    assert(zombie_try_precontrol_exclusive(&ctx,&z,.1f,0));
    assert(n==2&&events[0]==TP&&events[1]==BOSS);
    trigger=AIRDROP;n=0;
    assert(zombie_try_precontrol_exclusive(&ctx,&z,.1f,0));
    assert(n==3&&events[2]==AIRDROP);
    trigger=0;n=0;
    assert(!zombie_try_precontrol_exclusive(&ctx,&z,.1f,0));
    assert(n==7&&events[6]==GENE);
    n=0;assert(!zombie_try_precontrol_exclusive(&ctx,&z,.1f,1));
    assert(last_fuse==1&&last_bungee_held==1);  /* hard-control snapshot reaches fuse and bungee */
    z.seal_t=.5f;z.eating=1;n=0;
    assert(zombie_try_postcontrol_exclusive(&ctx,&z,.1f,&spd));
    assert(n==1&&events[0]==GARLIC&&!z.eating);
    z.seal_t=0.0f;trigger=NECRO;n=0;
    assert(zombie_try_postcontrol_exclusive(&ctx,&z,.1f,&spd));
    assert(n==5&&events[0]==GARLIC&&events[4]==NECRO);
    trigger=0;n=0;
    assert(!zombie_try_postcontrol_exclusive(&ctx,&z,.1f,&spd));
    assert(n==7&&events[6]==SPECIAL&&spd==19.0f);
    puts("Zombie production priority helpers PASS");
    return 0;
}
"""

def main():
    pre, post = verify_source(SOURCE.read_text(encoding="utf-8"),
                              MELEE.read_text(encoding="utf-8"))
    with tempfile.TemporaryDirectory(prefix="pvzh_priority_") as td:
        root = Path(td)
        file = root / "priority.c"
        exe = root / "priority"
        file.write_text(HOST + "\n" + pre + "\n" + post + "\n" + CASES, encoding="utf-8")
        subprocess.run([os.environ.get("CC","cc"), "-std=c11", "-O2",
                        "-Wall", "-Wextra", "-Werror", "-pedantic",
                        str(file), "-o", str(exe)], check=True)
        subprocess.run([str(exe)],check=True)

if __name__ == "__main__":
    main()
