"""Run both angled launch paths and ignition at the same projected point."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
includes = [native/"pc/perf/platform/include", src]
includes += [src / p for p in "battle animation rendering gameplay scenes audio debug platform zen".split()]
probe = r'''
#include <assert.h>
#include <stdio.h>
#include "battle_plants.c"
#include "battle_projectile_change.h"
#include "battle_projectile_wall.h"
Game g = {.rows=5, .cols=9};
const TowerDefenseLevelConfig *g_level;
float CAM_X=90.6f, CAM_Y=0, GRID_X=248, GRID_Y=70, CELL_W=81.1f, CELL_H=99.45f;
int battle_grid_cols(void){return g.cols;}
uint64_t battle_plant_mote_ensure_identity(Game *w,Plant *p){abort();}
void audio_sfx_play(const char *s){assert(!strcmp(s,"FireHit"));}
static void eq(float a,float b){assert(fabsf(a-b)<0.002f);}
static void compare(int r,int c,float dx,float dy){
    const float x=cell_cx(c)+S(dx), y=cell_shot_y(r)+S(dy);
    const int pea=proj_by_name("Pea");
    assert(pea>0);
    eq(terrain_cell_cx(r,c),x);
    eq(terrain_cell_shot_y(&g,r,c),y);
    assert(terrain_point_grid_col(r,x)==c);
    assert(terrain_zombie_col(r,x+24.0f)==c);
    BattlePlantsContext ctx={.world=&g};
    PbVolley v={.count=1,.speed=300,.life=4,.hit_radius=20};
    memset(g.bullets,0,3*sizeof(*g.bullets));
    fire_volley_at(&ctx,x,y,r,&v,pea,20,0,0);
    Bullet *single=plant_spawn_bullet_angled(&ctx,x,y,r,pea,20,300,1,0,20,4,0);
    assert(single==&g.bullets[1]);
    for(int i=0;i<2;i++){
        Bullet *b=&g.bullets[i];
        eq(b->x,x);eq(b->y,y);eq(b->fly_z,CELL_H*0.42f-dy);
        eq(b->vx,300);eq(b->vy,0);
    }
    /* At the outer edge the original flat-centred torch missed both shots.
     * The shot one unit past the live box must remain an ordinary pea. */
    g.plants[r][c][0]=(Plant){.used=1,.type=pb_type_of_name("PlantFirenut")};
    g.bullets[0].x=x+S(52);g.bullets[1].x=x+S(54);
    battle_projectile_change_update(&g);
    assert(g.bullets[0].fire && g.bullets[1].ptype==pea);
    g.plants[r][c][0]=(Plant){0};
}
int main(void){
    TowerDefenseLevelConfig level={.map="Frontlawn"};
    g_level=&level;
    for(int r=0;r<5;r++)for(int c=0;c<9;c++)compare(r,c,0,0);
    level.map="DaveHighlandDay";
    for(int r=0;r<5;r++)for(int c=0;c<9;c++){
        int raised=r<3 && c>=4;
        compare(r,c,raised ? 618+(c-4)*83.4f-248-c*81.1f : 0,
                raised ? -43+r*7.55f : 0);
    }
    level.map="Roof";g.is_roof=1;
    for(int c=0;c<9;c++)g.roof_dy[c]=fmaxf(0,90-c*20);
    for(int r=0;r<5;r++)for(int c=0;c<9;c++)compare(r,c,0,g.roof_dy[c]);
    eq(terrain_shot_y_x(&g,1,cell_cx(1)),cell_shot_y(1)+S(60));
    /* A flat trajectory does not climb with the slope. Crossing roof height
     * blocks a low shot while a higher shot remains at its original Y. */
    Bullet b={.used=1,.x=cell_cx(4),.y=cell_shot_y(1)+S(70),.row=1,.fly_z=-25};
    assert(battle_projectile_ground_hit(&g,&b,cell_cx(3),b.y)&&!b.used);
    b.used=1;b.fly_z=10;
    assert(!battle_projectile_ground_hit(&g,&b,cell_cx(3),b.y)&&b.used);
    puts("PASS 135 projected cells, exact single/volley origins, torch edges, roof blocking");
}
'''
with tempfile.TemporaryDirectory() as td:
    exe=Path(td)/"projection"
    flags=["-std=gnu11","-O1","-ffunction-sections","-fdata-sections","-Wno-comment",
           "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections"]
    if os.environ.get("SANITIZE"):
        flags += ["-fsanitize=address,undefined","-fno-omit-frame-pointer"]
    subprocess.run([os.getenv("CC","cc"),*flags,*["-I"+str(d) for d in includes],
                    "-x","c","-",src/"battle/battle_projectile_change.c",
                    src/"gameplay/plant_behavior.c","-lm","-o",exe],input=probe,text=True,check=True)
    subprocess.run([exe],cwd=td,check=True)
