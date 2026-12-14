"""Check the production IceCactus emitter, fan motion, and lane/air eligibility."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
probe = r'''
#include <stdio.h>
#include <assert.h>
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
float GRID_X=248,GRID_Y=70,CELL_W=81.1f,CELL_H=99.45f,CAM_X=90.6f,CAM_Y=0;
int battle_grid_cols(void){return 9;}
float zombie_sprite_world_h(int type){return 140;}

static TowerDefenseLevelConfig lv;
static int cases;
static void eq(float a,float b){assert(fabsf(a-b)<.002f);}
static void volley(const char *map,int row,int col,int target_row,float enemy_x,int air,
                   int pot,int expect_up, float expected_lift){
    lv.map=map;g_level=&lv;
    g.is_roof=!strcmp(map,"Roof");
    for(int c=0;c<9;c++)g.roof_dy[c]=g.is_roof?fmaxf(0,90-20*c):0;
    memset(g.bullets,0,4*sizeof(Bullet));memset(g.zombies,0,2*sizeof(Zombie));
    int type=pb_type_of_name("PlantIceCactus");
    BattlePlantEffects fx={.rndf=rf,.rnd=rn};
    BattlePlantsContext ctx={.world=&g,.effects=&fx};
    Plant p={.used=1,.row=row,.col=col,.type=type,.burst_left=1};
    g.plants[row][col][TD_SLOT_POT]=(Plant){.used=pot,.type=pb_type_of_name("PlantPot")};
    g.zombies[0]=(Zombie){.used=1,.hp=200,.x=W2SX(enemy_x),.row=target_row,
        .air=air,.type=ztype_by_name(air?"ZombieBalloon":"ZombieNormal")};
    PlantShotLayout l=plant_shot_layout(type,row);
    assert(l.lanes==3 && l.per_lane==1);
    PlantShotTargets t=plant_shot_targets(&ctx,type,row,col,&l);
    assert(t.front && t.air_only==expect_up && battle_cactus_is_raised(&g,&p)==expect_up);
    plant_shooting_emit_burst(&ctx,&p,row,col,pdef(type),&l,t,0,0,.016f);
    assert(!g.bullets[3].used);
    float y=terrain_cell_shot_y(&g,row,col)-S(17.19f+24.0f*pot)-expected_lift;
    float x=g.bullets[1].x;
    for(int i=0;i<3;i++){
        Bullet *b=&g.bullets[i];
        int dest=row+i-1;
        if(dest<0 || dest>=g.rows)dest=row;
        assert(b->used && b->air_first && !b->track && b->row==dest);
        eq(b->y,y);eq(b->oy,y);eq(b->x,x);eq(b->fly_z,g.bullets[1].fly_z);
        for(int step=0;step<=4;step++){
            if(step)battle_projectile_advance_spread(b,BULLET_SPREAD_SEC/4);
            float u=1-step*.25f;
            eq(b->y,y+(1-u*u*u)*(cell_shot_y(dest)-cell_shot_y(row)));
        }
        assert(!b->spread);
        eq(b->y-cell_shot_y(dest),y-cell_shot_y(row));
    }
    g.plants[row][col][TD_SLOT_POT]=(Plant){0};
    ++cases;
}
static void contact(void){
    lv.map="Frontlawn";g.is_roof=0;
    int type=pb_type_of_name("PlantIceCactus");
    BattlePlantEffects fx={.rndf=rf,.rnd=rn};
    BattlePlantsContext ctx={.world=&g,.effects=&fx};
    memset(g.bullets,0,4*sizeof(Bullet));
    fire_bullet_proj_lift(&ctx,2,2,pdef(type),type,1,pdef(type)->projectile,20,0,1,0,1);
    Bullet b=g.bullets[0]; assert(b.spread && b.air_first);
    battle_projectile_advance_spread(&b,.001f);
    BattleProjectileWorld w=battle_projectile_world(g.bullets,g.zombies);w.map=&g;
    BattleProjectileEffects eff={.hit=hit_test};
    /* A high needle physically still in lane 2 must not hit a foe in lane 1. */
    g.zombies[0]=(Zombie){.used=1,.type=ztype_by_name("ZombieNormal"),.hp=100,.row=0,.x=b.x};
    g.zombies[1]=(Zombie){0};hits=0;update_straight(&w,&b,0,&eff);assert(!hits && b.used);
    g.zombies[0].row=1;
    g.zombies[1]=(Zombie){.used=1,.air=1,.type=ztype_by_name("ZombieBalloon"),.hp=100,.row=1,.x=b.x+150};
    update_straight(&w,&b,0,&eff);assert(!hits && b.used);
    g.zombies[1].air=0;update_straight(&w,&b,0,&eff);assert(hits==1);
}
int main(void){
    float lift=S(65.94f);
    for(int row=0;row<5;row++){
        volley("Frontlawn",row,2,row,720,0,0,0,0);
        volley("Frontlawn",row,2,row,720,1,0,1,lift);
        volley("Roof",row,2,row,720,1,1,1,lift);
    }
    for(int tr=0;tr<3;tr++){
        volley("DaveHighlandDay",1,2,tr,700,0,0,1,63);
        volley("DaveHighlandNight",1,2,tr,700,1,1,1,63);
        volley("DaveHighlandSnow",1,5,tr,870,1,0,1,lift);
    }
    volley("DaveHighlandDay",1,2,1,590,0,0,0,0);
    volley("DaveHighlandDay",3,2,3,720,0,0,0,0);
    volley("DaveHighlandDay",2,5,2,870,0,0,0,0);
    contact();
    printf("PASS %d IceCactus three-lane bursts, 5 samples per needle, lane collision and air priority\n",cases);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    inc=[src,native/"pc/perf/platform/include"]+[src/x for x in "battle animation rendering gameplay scenes audio debug platform zen".split()]
    sources=[src/"gameplay/plant_behavior.c",src/"animation/plant_visual_action.c"]
    sources += [src/"battle"/("battle_"+n+".c") for n in ("common","zombie_row_index","map","projectile_policy","entities","world","collision","zombie_vehicle")]
    exe=Path(tmp)/"probe"
    flags=["-fsanitize=address,undefined","-fno-omit-frame-pointer"] if os.environ.get("SANITIZE") else []
    subprocess.run([os.getenv("CC","cc"),"-std=gnu11","-Wno-comment","-O1","-ffunction-sections","-fdata-sections",
                    "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections",
                    *flags,*["-I"+str(x) for x in inc],"-x","c","-",*sources,"-lm","-o",exe],
                   input=probe,text=True,check=True)
    subprocess.run([exe],cwd=tmp,check=True)
