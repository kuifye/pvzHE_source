# -*- coding: utf-8 -*-
"""Roof + pot + cactus vs balloon probe: does the ice cactus hit a balloon?"""
from pathlib import Path
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
probe = r'''
#include <stdio.h>
#include <assert.h>
#include <math.h>
#include "battle_plants.c"
#include "battle_projectiles.c"
uint64_t battle_plant_mote_ensure_identity(Game*w,Plant*p){abort();}
void audio_sfx_play(const char*s){}
void audio_sfx_play_pick(const char *s,int n){}
static int hits;
static void hit_test(Bullet*b,Zombie*z){hits=(int)(z-g.zombies)+1;b->used=0;}
static float rf(float a,float b){return b;}
static unsigned rn(void){return 1;}
Game g={.rows=5,.cols=9};
const TowerDefenseLevelConfig *g_level;
float GRID_X=260,GRID_Y=107,CELL_W=80,CELL_H=82,CAM_X=90.6f,CAM_Y=0;
int battle_grid_cols(void){return 9;}
float zombie_sprite_world_h(int type){return 140;}
static TowerDefenseLevelConfig lv;

static int zrow=2;
static void roof_case(const char *shooter,int col,float dx,int air){
    lv.map="Roof";g_level=&lv;g.is_roof=1;
    for(int c=0;c<9;c++)g.roof_dy[c]=battle_map_ground_dy_col(&lv,c);
    memset(g.bullets,0,8*sizeof(Bullet));memset(g.zombies,0,4*sizeof(Zombie));
    memset(g.plants,0,sizeof(g.plants));
    int type=pb_type_of_name(shooter);
    BattlePlantEffects fx={.rndf=rf,.rnd=rn};
    BattlePlantsContext ctx={.world=&g,.effects=&fx};
    int r=2;
    Plant p={.used=1,.row=r,.col=col,.type=type,.burst_left=1};
    g.plants[r][col][TD_SLOT_POT]=(Plant){.used=1,.type=pb_type_of_name("PlantPot")};
    g.zombies[0]=(Zombie){.used=1,.hp=200,.x=terrain_cell_cx(r,col)+dx,.row=zrow,
        .air=air,.type=ztype_by_name(air?"ZombieBalloon":"ZombieNormal"),
        .generation=1};
    PlantShotLayout l=plant_shot_layout(type,r);
    PlantShotTargets t=plant_shot_targets(&ctx,type,r,col,&l);
    printf("%-14s col=%d dx=%4.0f air=%d | front=%d air_only=%d raised=%d",
           shooter,col,dx,air,t.front,t.air_only,battle_cactus_is_raised(&g,&p));
    if(!t.front){printf("  -> PLANT NEVER FIRES\n");return;}
    plant_shooting_emit_burst(&ctx,&p,r,col,pdef(type),&l,t,0,0,1.f/60);
    BattleProjectileWorld w=battle_projectile_world(g.bullets,g.zombies);w.map=&g;
    BattleProjectileEffects eff={.hit=hit_test};
    int nbul=3, fired=0;
    for(int lane=0;lane<nbul;lane++){
        Bullet *b=&g.bullets[lane];
        if(!b->used)continue;
        fired++;
        if(lane==(nbul-1)/2 || lane==0)
            printf(" | b%d air_first=%d row=%d y=%.1f spread=%d",
                   lane,b->air_first,b->row,b->y,b->spread);
        int f=0;
        for(f=0;b->used && f<60*6;f++){
            battle_projectile_advance_spread(b,1.f/60);
            update_straight(&w,b,1.f/60,&eff);
        }
        if(hits)printf(" | b%d hit z%d after %d frames (b.x=%.0f b.y=%.0f z.x=%.0f air=%d)",
                       lane,hits-1,f,b->x,b->y,g.zombies[hits-1].x,g.zombies[hits-1].air);
        else printf(" | b%d NO HIT after %d frames (expired x=%.0f y=%.0f)",
                    lane,f,b->x,b->y);
        hits=0;
    }
    printf(" | fired=%d\n",fired);
}

int main(void){
    int col=3;
    for(int zr=0;zr<5;zr++)
        for(float dx=100.0f;dx<=500.0f;dx+=133.0f){
            zrow=zr;
            roof_case("PlantIceCactus",col,dx,1);
        }
    return 0;
}
'''

tmp = tempfile.mkdtemp()
inc = [src, native / "pc/perf/platform/include"] + [src / x for x in
      "battle animation rendering gameplay scenes audio debug platform zen".split()]
sources = [src / "gameplay/plant_behavior.c", src / "animation/plant_visual_action.c"]
sources += [src / "battle" / ("battle_" + n + ".c") for n in
            ("common", "zombie_row_index", "map", "projectile_policy", "entities",
             "world", "collision", "zombie_vehicle")]
subprocess.run(["cc", "-std=gnu11", "-Wno-comment", "-O1", "-ffunction-sections",
                "-fdata-sections", "-Wl,--gc-sections",
                *["-I" + str(x) for x in inc], "-x", "c", "-",
                *[str(x) for x in sources], "-lm", "-o", str(Path(tmp) / "probe")],
               input=probe, text=True, check=True)
subprocess.run([str(Path(tmp) / "probe")], check=True)
