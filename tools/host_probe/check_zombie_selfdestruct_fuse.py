#!/usr/bin/env python3
"""Compile the real zombie selfdestruct handler with control-entry snapshot stubs.

Uses production function body, not a rewritten simulation of its fuse logic.
Covers freeze/butter/seal holding, the expiry edge, genes and one-shot death.
No VitaSDK/full battle compilation is implied by this test.
"""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "native/src/battle/battle_zombies.c"

def function(src, signature):
    start = src.find(signature)
    if start < 0: raise AssertionError("missing " + signature)
    opening = src.find("{", start)
    depth = 0
    for i in range(opening, len(src)):
        if src[i] == "{": depth += 1
        if src[i] == "}":
            depth -= 1
            if not depth: return src[start:i+1]
    raise AssertionError("unbalanced definition")

HOST = r"""
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define TD_ZBF_SELFDESTRUCT 1
#define TD_ZBF_GENE 2
#define IMPACT_POOL_MAX 8
#define S(x) (x)
typedef struct {
 float x, y, t; int kind; float duration;
} ImpactVisual;
typedef struct {
 int used, dying, self_done, jack_warn, zbh, row;
 float x, self_t;
} Zombie;
typedef struct { ImpactVisual impacts[IMPACT_POOL_MAX]; } Game;
typedef struct {Game *world;} BattleZombiesContext;
typedef struct {int timed;} ZombieSelfdestructDef;
static unsigned warnings,explosions,genes,sounds;
static const ZombieSelfdestructDef timed={1};
static const ZombieSelfdestructDef *zombie_selfdestruct_def(const Zombie *z) {
 return z->zbh & TD_ZBF_SELFDESTRUCT ? &timed : NULL;
}
static void zombie_gene_payload(BattleZombiesContext *ctx,Zombie *z){
 (void)ctx;(void)z;genes++;
}
static void zombie_selfdestruct_explode(BattleZombiesContext *ctx,Zombie *z){
 (void)ctx;(void)z;explosions++;
}
static float cell_foot(int row){return 100.0f*(float)row;}
static float roof_dy_x(Game *w,float x){(void)w;(void)x;return 0.0f;}
static void audio_sfx_play(const char *name){
 sounds++;
 if(!strcmp(name,"JackSurprise")) warnings++;
}
"""
TESTS = r"""
int main(void){
 Game game={0};BattleZombiesContext ctx={&game};
 Zombie z={0};z.used=1;z.zbh=TD_ZBF_SELFDESTRUCT;z.self_t=1.0f;
 /* Freeze/butter/seal at frame start hold the fuse even when expiry is
  * processed earlier in the new continuous-effect stage. */
 assert(!zombie_try_selfdestruct(&ctx,&z,.2f,1));
 assert(z.self_t==1.0f&&!z.jack_warn&&warnings==0u);
 assert(!zombie_try_selfdestruct(&ctx,&z,.25f,0));
 assert(z.self_t==.75f&&z.jack_warn&&warnings==1u);
 assert(!zombie_try_selfdestruct(&ctx,&z,.5f,0));
 assert(z.used&&z.self_t==.25f&&explosions==0u);
 assert(zombie_try_selfdestruct(&ctx,&z,.3f,0));
 assert(!z.used&&z.self_t==0.0f&&explosions==1u);
 assert(game.impacts[0].kind==13);
 /* A caller normally skips unused zombies, but self_done still forbids repeats. */
 z.self_done=1;
 assert(!zombie_try_selfdestruct(&ctx,&z,.2f,0));
 assert(explosions==1u);
 z=(Zombie){.used=1,.zbh=TD_ZBF_SELFDESTRUCT|TD_ZBF_GENE,
            .self_t=.1f,.row=2,.x=120.0f};
 assert(zombie_try_selfdestruct(&ctx,&z,.2f,0));
 assert(!z.used&&explosions==2u&&genes==1u);
 z=(Zombie){.used=1,.zbh=TD_ZBF_SELFDESTRUCT,
            .self_t=.1f,.dying=1};
 assert(!zombie_try_selfdestruct(&ctx,&z,.2f,0));
 assert(explosions==2u&&genes==1u);
 assert(warnings==2u&&sounds==4u);
 puts("Production selfdestruct fuse-entry snapshot PASS");
 return 0;
}
"""
def main():
    src=SOURCE.read_text(encoding="utf-8")
    production=function(src,"static int zombie_try_selfdestruct(")
    assert "if (z->dying || control_held_on_entry) return 0;" in production
    priority=function(src,"static int zombie_try_precontrol_exclusive(")
    assert "zombie_try_selfdestruct(ctx, z, dt, control_held_on_entry)" in priority
    update=function(src,"static int zombie_update_one(")
    assert update.index("const int control_held_on_entry") < update.index("zombie_tick_status_phase(ctx, z, dt, 0)")
    with tempfile.TemporaryDirectory(prefix="pvzh_fuse_") as td:
        root=Path(td);c=root/"fuse.c";exe=root/"fuse"
        c.write_text(HOST+"\n"+production+"\n"+TESTS,encoding="utf-8")
        subprocess.run([os.environ.get("CC","cc"),"-std=c11","-O2",
                        "-Wall","-Wextra","-Werror","-pedantic",
                        str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
if __name__=="__main__":
    main()
