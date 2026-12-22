"""IceCactus return from above the top margin, close overlap, and retargeting."""
import os
from pathlib import Path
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
Game g={.rows=5,.cols=9};
static TowerDefenseLevelConfig lv={.map="DaveHighlandDay"};
const TowerDefenseLevelConfig *g_level=&lv;
float GRID_X=248,GRID_Y=70,CELL_W=81.1f,CELL_H=99.45f,CAM_X=90.6f,CAM_Y=0;
int battle_grid_cols(void){return 9;}
float zombie_sprite_world_h(int type){return 140;}
uint64_t battle_plant_mote_ensure_identity(Game *w,Plant *p){abort();}
void audio_sfx_play(const char *s){}
void audio_sfx_play_pick(const char *s,int n){}
static float high(float a,float b){return b;}
static unsigned one(void){return 1;}
static int contacted;
static void hit(Bullet *b,Zombie *z){
    assert(!contacted && b->used && z->used && b->row==z->row);
    float y=cell_bottom(z->row)+S(terrain_surface_dy_x(&g,z->row,z->x)-59-(z->air?54:0));
    assert(hypotf(z->x-b->x,y-b->y)<=b->hit_radius+.01f);
    contacted=1+(int)(z-g.zombies);
    b->used=0;
}
static const BattleProjectileEffects effects={.hit=hit};
static Bullet launch(int r,int c,int zr,float x,int pot){
    memset(g.zombies,0,2*sizeof(Zombie));memset(g.bullets,0,4*sizeof(Bullet));
    int type=pb_type_of_name("PlantIceCactus");
    BattlePlantEffects fx={.rndf=high,.rnd=one};
    BattlePlantsContext ctx={.world=&g,.effects=&fx};
    Plant p={.used=1,.row=r,.col=c,.type=type,.burst_left=1};
    if(pot){
        PBCellState cell={.layers=battle_map_cell_layers(&lv,r,c),
                          .cond=battle_map_cell_condition(&lv,r,c)};
        assert(!battle_map_cell_plant_locked(&lv,r,c));
        assert(pb_can_place(pb_type_of_name("PlantPot"),&cell));
        cell.occupied=1u<<TD_SLOT_POT;assert(pb_can_place(type,&cell));
        g.plants[r][c][TD_SLOT_POT]=(Plant){.used=1,.type=pb_type_of_name("PlantPot")};
    }
    g.zombies[0]=(Zombie){.used=1,.hp=200,.x=x,.row=zr,.air=1,.generation=2,
                          .type=ztype_by_name("ZombieBalloon")};
    PlantShotLayout l=plant_shot_layout(type,r);
    PlantShotTargets t=plant_shot_targets(&ctx,type,r,c,&l);
    assert(t.front && t.air_only);
    plant_shooting_emit_burst(&ctx,&p,r,c,pdef(type),&l,t,0,0,.016f);
    g.plants[r][c][TD_SLOT_POT]=(Plant){0};
    Bullet b=g.bullets[zr-r+1];
    assert(b.used && b.air_first==AIR_FIRST_ICE_ARC && b.row==zr);
    contacted=0;
    return b;
}
static void step(Bullet *b,float dt){
    BattleProjectileWorld w=battle_projectile_world(g.bullets,g.zombies);w.map=&g;
    float px=b->x,py=b->y;
    battle_projectile_advance_spread(b,dt);
    assert(b->y==py);
    update_straight(&w,b,dt,&effects);
    assert(isfinite(b->x) && isfinite(b->y) && isfinite(battle_projectile_visual_angle(b)));
    assert(b->x>=px-.001f && b->x<=px+dt*b->speed+.001f);
}
int main(void){
    int close=0,top=0,loss=0;
    for(int fps=10;fps<=60;fps+=10){
        float dt=1.f/fps;
        for(int zr=0;zr<3;++zr)for(int moving=0;moving<=1;++moving)
            for(int dist=-18;dist<=60;++dist){
                float origin=cell_cx(2)+S(3.85f);
                Bullet b=launch(1,2,zr,origin+dist,0);
                for(int i=0;b.used && i<fps*2;++i){
                    g.zombies[0].x-=S(17.f*moving)*dt;
                    step(&b,dt);
                }
                assert(!b.used && contacted==1);++close;
            }
        for(int c=4;c<=7;++c)for(int zr=0;zr<=1;++zr){
            Bullet b=launch(0,c,zr,W2SX(1000),1);
            assert(b.y+S(15)<W2SY(0));
            for(int i=0;b.used && i<fps*3;++i)step(&b,dt);
            assert(!b.used && contacted==1);++top;
        }
        for(int zr=0;zr<3;++zr){
            Bullet b=launch(1,2,zr,W2SX(900),0);step(&b,dt);
            g.zombies[0].used=0;
            g.zombies[1]=(Zombie){.used=1,.generation=3,.hp=200,.row=zr,
                                 .type=ztype_by_name("ZombieNormal"),.x=b.x+S(30)};
            for(int i=0;b.used && i<fps*2;++i)step(&b,dt);
            assert(!b.used && contacted==2);++loss;
        }
        Bullet empty=launch(0,4,1,W2SX(1000),1);
        g.zombies[0].used=0;
        for(int i=0;empty.used && i<fps*6;++i)step(&empty,dt);
        assert(!empty.used && !contacted && empty.x>W2SX(WORLD_W));
    }
    printf("PASS IceCactus 10..60 Hz: %d overlaps, %d raised top, %d retargets, 6 exits\n",close,top,loss);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    inc = [src, native/"pc/perf/platform/include"]
    inc += [src/x for x in "battle animation rendering gameplay scenes audio debug platform zen".split()]
    sources = [src/"gameplay/plant_behavior.c", src/"animation/plant_visual_action.c"]
    sources += [src/"battle"/("battle_"+n+".c") for n in
                ("common","zombie_row_index","map","projectile_policy","entities","world","collision","zombie_vehicle")]
    exe = Path(tmp) / "limits"
    flags = ["-fsanitize=address,undefined","-fno-omit-frame-pointer"] if os.environ.get("SANITIZE") else []
    subprocess.run([os.getenv("CC","cc"),"-std=gnu11","-Wno-comment","-O1","-ffunction-sections","-fdata-sections",
                    "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections",
                    *flags,*["-I"+str(x) for x in inc],"-x","c","-",*sources,"-lm","-o",exe],
                   input=probe,text=True,check=True)
    subprocess.run([exe],cwd=tmp,check=True,timeout=30)
