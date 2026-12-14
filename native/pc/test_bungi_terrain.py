"""Production squash placement, landing and damage on the two lawn grids."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

NATIVE = Path(__file__).resolve().parents[1]
SRC = NATIVE / "src"
RENDER = (SRC / "battle/battle_render.c").read_text()


def function(signature):
    start = RENDER.index(signature)
    return RENDER[start:RENDER.index("\n}", start) + 2] + "\n"


pose = "".join(function(name) for name in (
    "static float plant_visual_extra_dy(",
    "static float plant_base_visual_x(",
    "static void plant_visual_pose(",
))
code = r"""
#include <assert.h>
#include <stdio.h>
#include "battle_plants.c"

Game g;
const TowerDefenseLevelConfig *g_level;
float GRID_X=248, GRID_Y=70, CELL_W=81.1f, CELL_H=99.45f, CAM_X=90.6f, CAM_Y;
int battle_grid_cols(void){return 9;}
static int screams, thumps, hits, removed, old_misses;
void audio_sfx_play(const char *sound) {
    screams += !strcmp(sound, "BungeeScream");
    thumps += !strcmp(sound, "GargantuarThump");
}
void plant_destroy(Game *world, Plant *p, PlantDeathCause reason, const BattlePlantEffects *fx) {
    assert(world==&g && reason==PLANT_DIE_TIMEOUT && p->used);
    p->used=0; ++removed;
}
float plant_apply_damage(Game *world,Plant *p,float d,PlantHurtKind kind,const BattlePlantEffects *fx) {
    assert(!"ordinary squash must not hurt plants"); return 0;
}
static void damage(Zombie *z, float d) { z->hp-=d; ++hits; }
static const BattlePlantEffects effects={.damage_zombie=damage};
static BattlePlantsContext ctx={.world=&g,.effects=&effects};
""" + pose + r"""
/* Independent highland-grid geometry, not the helper under test. */
static float center(int r, int c) {
    if (terrain_is_dave_highland() && r<3 && c>=4)
        return W2SX(618.0f+(c-4)*83.4f+CELL_W*.5f);
    return cell_cx(c);
}
static void closef(float a, float b) { assert(fabsf(a-b)<.002f); }
static void check_pose(Plant *p, int r, int c, float ground_x, float ground_y) {
    const char *name=pdef(p->type)->saveName;
    const PlantVisualSize *vs=plant_visual_size(name);
    assert(vs);
    assert(pb_plant_col_span(p->type)==1);
    const float dx=plant_base_visual_x(name,vs,1),pad=S(vs->pad);
    float x,y,h,vh;
    plant_visual_pose(&g,p,r,c,-1,&x,&y,&h,&vh);
    closef(x-dx,ground_x);
    closef(y-pad,ground_y);
}
static Zombie *target(int i,int row,float x) {
    Zombie *z=&g.zombies[i];
    *z=(Zombie){.used=1,.generation=i+1,.row=row,.x=x,.hp=10000};
    return z;
}
static void check_bungi(int r, int c) {
    memset(g.zombies,0,sizeof(g.zombies));
    screams=thumps=hits=removed=0;
    Plant p={.type=pb_type_of_name("PlantBungiSquash"),.used=1,.row=r,.col=c,.slot=TD_SLOT_GROUND};
    assert(p.type>0);
    float x=center(r,c), y=cell_bottom(r)+S(g.roof_dy[c]+terrain_dy_cell(r,c));
    float rad=S(CELL_W*.625f);
    if (fabsf(x-cell_cx(c))>rad) ++old_misses;
    target(0,r,x); target(1,r,x+rad-.01f); target(2,r,x-rad+.01f);
    target(3,r,x+rad+.01f); target(4,r,x-rad-.01f);
    target(5,(r+1)%5,x); target(6,r,x)->air=1; target(7,r,x)->dying=1;
    target(8,r,x)->hypno=1; target(9,r,x)->zbh=TD_ZBF_DIGGER; g.zombies[9].dig=1;
    target(10,r,x)->blowing=1;
    bungi_squash_update(&ctx,&p,r,c,.01f);
    assert(screams==1 && !hits && p.squash_phase==3);
    check_pose(&p,r,c,x,y-S(600.f));
    bungi_squash_update(&ctx,&p,r,c,.59f);
    assert(!hits && !thumps);
    bungi_squash_update(&ctx,&p,r,c,.02f);
    assert(hits==3 && thumps==1 && p.squash_phase==4);
    check_pose(&p,r,c,x,y);
    for(int i=0;i<=10;++i)assert(g.zombies[i].hp==(i<3?6000:10000));
    bungi_squash_update(&ctx,&p,r,c,.79f);
    assert(p.used && !removed && hits==3 && thumps==1);
    bungi_squash_update(&ctx,&p,r,c,.02f);
    assert(!p.used && removed==1 && hits==3 && thumps==1);
}
static void check_leap(int r,int c,float landing) {
    memset(g.zombies,0,sizeof(g.zombies));
    Plant p={.type=pb_type_of_name("PlantSquash"),.used=1,.row=r,.col=c,.slot=TD_SLOT_GROUND};
    PbMelee ml={0}; assert(pb_melee(p.type,&ml) && ml.smash);
    float x=center(r,c);
    for (int sign=-1;sign<=1;sign+=2) {
        assert(melee_in_range(&ctx,&ml,r,c,target(0,r,x+sign*(ml.width*.5f-.01f))));
        assert(!melee_in_range(&ctx,&ml,r,c,target(0,r,x+sign*(ml.width*.5f+.01f))));
        if (r+sign>=0 && r+sign<5) {
            /* Projection makes an off-row zombie look close at a ledge.
             * A squash can only damage its own lane: do not waste the leap. */
            for(int dx=-105;dx<=105;dx+=5){
                target(0,r+sign,x+dx);
                assert(!melee_has_target(&ctx,&ml,r,c,0));
            }
            assert(!squash_begin(&ctx,&p,&ml,r,c,0));
        }
    }
    target(0,r,x-28); target(1,r,x+12);
    assert(squash_begin(&ctx,&p,&ml,r,c,0));
    assert(p.squash_target.slot_plus_one==2 && p.visual_action.kind==PLANT_VISUAL_LOOK_RIGHT);
    g.zombies[1].x=x-10;
    squash_update(&ctx,&p,r,c,.1f);
    assert(p.visual_action.kind==PLANT_VISUAL_LOOK_LEFT);
    check_pose(&p,r,c,x,cell_bottom(r)+S(g.roof_dy[c]+terrain_dy_cell(r,c)));
    g.zombies[0].used=0;
    g.zombies[1].x=landing;
    for(int i=0;i<150 && p.squash_phase!=2;++i)squash_update(&ctx,&p,r,c,.02f);
    assert(p.squash_phase==2 && g.zombies[1].hp==8200);
    check_pose(&p,r,c,landing,cell_bottom(r)+S(g.roof_dy[c]+terrain_dy_x(r,landing)));
}
int main(void) {
    const char *maps[]={"DaveHighlandDay","DaveHighlandNight","DaveHighlandSnow","Frontlawn","Roof"};
    g.rows=5;
    for(int i=0;i<5;++i){
        TowerDefenseLevelConfig level={.map=maps[i]};g_level=&level;
        CAM_X=90.6f+i*3;CAM_Y=i*2;
        GRID_X=battle_map_grid_x(g_level); GRID_Y=battle_map_grid_y(g_level);
        CELL_W=battle_map_cell_w(g_level); CELL_H=battle_map_cell_h(g_level);
        g.is_roof=battle_map_is_roof(g_level);
        for(int c=0;c<9;++c)g.roof_dy[c]=battle_map_ground_dy_col(g_level,c);
        for(int r=0;r<5;++r)for(int c=0;c<9;++c) {
            check_bungi(r,c);
            check_leap(r,c,center(r,c)+12);
        }
        if(i<3){
            check_leap(1,4,W2SX(600.f)); /* down the left slope */
            check_leap(1,3,W2SX(650.f)); /* up onto the platform */
        }
    }
    assert(old_misses==18); /* two rightmost columns x three rows x three maps */
    puts("PASS 225 bungee drops, 231 squash leaps; 18 former center misses, boundaries and eligibility");
}
"""

include = [NATIVE/"pc/perf/platform/include", SRC]
include.extend(SRC/d for d in "battle animation rendering gameplay scenes audio debug platform zen".split())
units = [SRC/p for p in ("battle/battle_common.c", "battle/battle_entities.c", "battle/battle_map.c",
                          "animation/plant_sprite.c", "animation/plant_visual_action.c",
                          "gameplay/plant_behavior.c")]
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/"probe"
    flags = ["-std=gnu11","-O2","-ffunction-sections","-fdata-sections",
             "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections"]
    if os.getenv("SANITIZE"):
        flags.extend(["-fsanitize=address,undefined","-fno-omit-frame-pointer"])
    subprocess.run([os.getenv("CC","cc"), *flags, *["-I"+str(d) for d in include],
                    "-x","c","-",*units,"-lm","-o",exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
