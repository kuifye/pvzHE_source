"""Compare the live fire/chest/rebound code against the pre-index implementation."""
from pathlib import Path
import os
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "native/src"
BATTLE = SRC / "battle"
BASE = "27b1ab0b2c473d405b2e5516cc2e7dc9f050c166"


def original(name):
    return sp.check_output(
        ["git", "show", f"{BASE}:native/src/battle/{name}"], cwd=ROOT, text=True
    )


def rebound(source):
    start = source.index("static void battle_rebound_scan(")
    return source[start:source.index("\n}", start) + 2]


probe = r'''
#include <assert.h>
#include <stdio.h>
#include "battle_rebound.h"
#include "battle_projectile_change.h"
#include "battle_richwood.h"
#include "audio_sfx.h"

Game g;
const TowerDefenseLevelConfig *g_level;
float CAM_X, CAM_Y, GRID_X=248, GRID_Y=75, CELL_W=80, CELL_H=98;
int battle_grid_cols(void) { return g.cols; }
static int fire_sounds, chest_sounds;
void audio_sfx_play(const char *s) { assert(!strcmp(s,"FireHit")); ++fire_sounds; }
void audio_sfx_play_pick(const char *s, int n) {
    assert(!strcmp(s,"ProjectileThrow") && n==2); ++chest_sounds;
}
void old_change(Game *);
int old_change_ptype(int, int);
void old_richwood(Game *, float);
''' + rebound(original("battle.c")).replace("battle_rebound_scan", "old_rebound") + "\n" + rebound(
    (BATTLE / "battle.c").read_text()
) + r'''
static int type(const char *name) {
    for (int i=0;i<TD_PLANT_COUNT;++i)
        if (!strcmp(TD_PLANTS[i].saveName,name)) return i+1;
    assert(0); return 0;
}
static int shot(const char *name) {
    for (int i=1;i<TD_PROJECTILE_COUNT;++i)
        if (!strcmp(TD_PROJECTILES[i].name,name)) return i;
    assert(0); return 0;
}
static void setup(int rows,int cols) {
    memset(&g,0,sizeof g); g.rows=rows; g.cols=cols;
}
static void plant(int r,int c,int s,const char *name) {
    g.plants[r][c][s]=(Plant){.used=1,.type=type(name)};
}
static void pea(int i,int r,int c) {
    g.bullets[i]=(Bullet){.used=1,.row=r,.dir=1,.ptype=shot("Pea"),
                          .x=cell_cx(c),.y=cell_shot_y(r),.dmg=20.0f};
}
static int comparisons;
/* Saturation intentionally differs from the historical implementation:
 * owed shots now carry an explicit phase and retain their original fan index.
 * Exercise those retries directly, without treating a lost shot as the oracle. */
static void pressure_step(float dt) {
    BattleProjectileSlots active;
    battle_projectile_change_collect(&g,&active);
    battle_richwood_update(&g,dt,&active);
    battle_rebound_scan();
}
static void compare(float dt,int late_slot) {
    static Game before, expected;
    memcpy(&before,&g,sizeof g);
    fire_sounds=chest_sounds=0;
    old_change(&g); old_richwood(&g,dt);
    if (late_slot>=0) pea(late_slot,0,1);  /* callback reused or filled a slot */
    old_rebound();
    int nf=fire_sounds, nc=chest_sounds;
    memcpy(&expected,&g,sizeof g);
    memcpy(&g,&before,sizeof g);
    fire_sounds=chest_sounds=0;
    BattleProjectileSlots active;
    battle_projectile_change_collect(&g,&active);
    int n=0;
    for (int i=0;i<BULLET_COUNT;++i)
        if (g.bullets[i].used) { assert(n<active.count && active.slot[n]==i); ++n; }
    assert(n==active.count);
    battle_richwood_update(&g,dt,&active);
    if (late_slot>=0) pea(late_slot,0,1);
    battle_rebound_scan();
    assert(fire_sounds==nf && chest_sounds==nc);
    assert(!memcmp(&g,&expected,sizeof g));
    ++comparisons;
}
int main(void) {
    /* Both first lookup and warm lookup; include invalid type/projectile values. */
    for (int pass=0;pass<2;++pass)
        for (int t=0;t<=TD_PLANT_COUNT+1;++t)
            for (int p=0;p<=TD_PROJECTILE_COUNT;++p)
                assert(old_change_ptype(t,p)==battle_projectile_change_ptype(t,p));
    setup(5,9); compare(0,-1);
    plant(0,1,0,"PlantNutleaf");
    compare(0,511);
    assert(g.bullets[511].dir==-1 && g.bullets[511].rebound_cd==8);
    plant(1,3,0,"PlantTorchwood"); plant(1,3,1,"PlantPumpkinFireIce");
    plant(2,3,0,"PlantTorchwoodZ");
    pea(100,1,3); pea(130,2,3);
    g.bullets[130].ptype=shot("ZombiePea"); g.bullets[130].camp=BULLET_CAMP_ZOMBIE;
    pea(140,1,3); g.bullets[140].row=0; g.bullets[140].angle=1;
    compare(0,-1);
    assert(fire_sounds==1 && g.bullets[100].ptype==shot("IceFirePea"));
    assert(g.bullets[140].ptype==shot("IceFirePea"));
    assert(g.bullets[130].ptype==shot("WhiteFirePea"));

    /* Collection must see the ignited shots and re-check consumed/reused slots. */
    setup(5,9); plant(0,2,0,"PlantFirenut");
    plant(0,2,1,"PlantRichwood"); plant(0,2,2,"PlantRichwood");
    for(int i=0;i<12;i++) pea(i*35,0,2);
    g.zombies[2]=(Zombie){.used=1,.generation=1,.hp=150,.row=0,.x=cell_cx(6)};
    compare(0,-1);
    assert(chest_sounds==2 && g.bullets[0].chest_bullet && g.bullets[1].chest_bullet);
    assert(g.bullets[0].chest[0].ptype==shot("FirePeaS"));
    assert(g.bullets[0].has_target);
    ++g.zombies[2].generation;
    compare(0,-1);
    assert(!g.bullets[0].has_target);
    battle_richwood_on_hit(&g,&g.bullets[0],NULL);
    memset(g.plants,0,sizeof g.plants);
    memset(g.bullets,0,sizeof g.bullets);
    compare(.1f,-1); assert(!g.bullets[0].used);
    compare(.11f,-1); assert(g.bullets[2].chest_cd==-1 && !g.bullets[3].used);

    /* Full pool: neither pending bursts nor pre-filled trees may lose a shot. */
    setup(5,9);
    for (int i=0;i<BULLET_COUNT;i++) pea(i,3,4);
    plant(0,2,0,"PlantRichwood"); g.plants[0][2][0].chest_n=CHEST_MAX;
    RichwoodPending *q=&g.richwood_pending[0]; q->n=3; q->t=.01f;
    for (int i=0;i<3;i++) q->shot[i].ptype=shot("Pea");
    pressure_step(.02f); assert(q->n==3 && q->t>0 && g.plants[0][2][0].chest_n==CHEST_MAX);
    g.bullets[4].used=0; pressure_step(.02f); assert(q->n==2);
    assert(g.bullets[4].chest_cd==-1 && g.bullets[4].y==-S(6.f));
    g.bullets[6].used=g.bullets[9].used=g.bullets[11].used=0;
    pressure_step(.02f); assert(!q->n && g.bullets[11].chest_bullet);
    assert(g.bullets[6].chest_cd==-1 && g.bullets[6].y==0);
    assert(g.bullets[9].chest_cd==-1 && g.bullets[9].y==S(6.f));

    /* Sparse and crowded maps with all cells changing between steps. */
    for (int j=0;j<72;j++) {
        setup(j%3==0?GRID_MAX_ROWS:5,j%3==0?GRID_MAX_COLS:9);
        for (int r=0;r<g.rows;r++) {
            plant(r,(r+j)%g.cols,0,"PlantTorchwood");
            plant(r,g.cols-1,1,"PlantNutleaf");
            plant(r,(r+j+1)%g.cols,0,"PlantRichwood");
        }
        for(int i=0;i<BULLET_COUNT;i++) {
            if (i%(1+j%17)) continue;
            pea(i,i%g.rows,(i+j)%g.cols);
            Bullet *b=&g.bullets[i];
            b->pc_cd[0]=i%3; b->chest_cd=i%4-1; b->rebound_cd=i%7;
            b->camp=i%13==0; b->mote=i%17==0; b->angle=i%19==0;
            if (i%3==0) b->ptype=shot("SnowPea");
        }
        compare(1.0f/60.0f,j%2?121:-1);
    }
    printf("PASS %d plant/projectile mappings, %d complete-world A/B checks: "
           "ignition, chests, expiry, slot reuse, rebound\n",
           2*(TD_PLANT_COUNT+2)*(TD_PROJECTILE_COUNT+1), comparisons);
    return 0;
}
'''

with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    for name in ("battle_projectile_change", "battle_richwood"):
        for ext in (".h", ".c"):
            source = original(name + ext)
            for key, replacement in (
                ("battle_projectile_change_update", "old_change"),
                ("battle_projectile_change_ptype", "old_change_ptype"),
                ("battle_projectile_change_is_fire", "old_is_fire"),
                ("battle_richwood_update", "old_richwood"),
                ("battle_richwood_on_hit", "old_on_hit"),
            ):
                source = source.replace(key, replacement)
            (work / (name + ext)).write_text(source)
    # Old headers live next to the old units, but the probe needs the new API.
    (work / "host").mkdir()
    (work / "host/probe.c").write_text(probe)
    includes = [ROOT / "native/pc/perf/platform/include", SRC] + [
        SRC / d for d in ("battle", "animation", "rendering", "gameplay", "scenes",
                          "audio", "debug", "platform", "zen")
    ]
    sources = [work / "host/probe.c", work / "battle_projectile_change.c",
               work / "battle_richwood.c", SRC / "gameplay/plant_behavior.c"]
    sources += [BATTLE / f for f in ("battle_projectile_change.c", "battle_richwood.c",
                                      "battle_entities.c", "battle_projectile_policy.c")]
    exe = work / "probe"
    sp.run([os.getenv("CC", "cc"), "-std=gnu11", "-O2", "-ffunction-sections",
            "-fdata-sections", *["-I" + str(path) for path in includes], *sources,
            "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections",
            "-lm", "-o", exe], check=True)
    sp.run([exe], check=True)
