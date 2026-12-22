"""Capture actual crater draw coordinates, then check the game's own tile lookup."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
battle = src / "battle"
render = (battle / "battle_render.c").read_text()
start = render.index("static void draw_craters(const Game *world, const TowerDefenseLevelConfig *level) {")
draw = render[start:render.index("\n}", start)+2]
probe = r'''
#include <assert.h>
#include <stdio.h>
#include "vita2d.h"
#include "battle_geometry.h"
#include "battle_map.h"
#include "battle_world.h"
Game g={.rows=5,.cols=9,.is_roof=1};
const TowerDefenseLevelConfig *g_level;
float GRID_X=260,GRID_Y=107,CELL_W=80,CELL_H=82,CAM_X=90.6f,CAM_Y=0;
int battle_grid_cols(void){return 9;}
static int height,frames,drawn;
static float cx,cy;
static vita2d_texture *png_sprite_steady_page(const char *path,int n,int i,int *local,int *count){
    assert(n==2 && i==frames);
    int left=g.craters[0].col<5;
    assert(strstr(path,left?"crater_roof_left.png":"crater_roof_center.png"));
    *count=2;*local=i;height=left?87:77;
    return (vita2d_texture *)(void *)&g;
}
int vita2d_texture_get_height(const vita2d_texture *p){return height;}
int vita2d_texture_get_width(const vita2d_texture *p){return 150;}
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *p,float x,float y,
        float u,float v,float w,float h,float sx,float sy,unsigned int color){
    assert(u==75*frames && w==75 && h==height);
    cx=x+w*sx*.5f;cy=y+h*sy*.5f;drawn++;
}
''' + draw + r'''
int main(void){
    for(int night=0;night<2;night++){
        TowerDefenseLevelConfig level={.map=night?"RoofNight":"Roof"};
        g_level=&level;g.is_day=!night;
        for(int c=0;c<9;c++)g.roof_dy[c]=battle_map_ground_dy_col(&level,c);
        for(int r=0;r<5;r++)for(int c=0;c<9;c++){
            assert(battle_world_add_crater(&g,r,c));
            for(int stage=0;stage<=3;stage++){
                g.craters[0].age=(float[]){0,90,179.9f,180}[stage];
                frames=stage>0;drawn=0;
                draw_craters(&g,&level);
                assert(drawn==(stage!=3) && battle_world_crater_at(&g,r,c)==drawn);
                if(!drawn)continue;
                int rr=-1,cc=-1;
                assert(grid_cell_at_screen(&g,lroundf(cx),lroundf(cy),&rr,&cc) && rr==r && cc==c);
                assert(fabsf(cx-cell_cx(c))<.001f);
                assert(fabsf(cy-W2SY(GRID_Y+(r+.5f)*CELL_H+g.roof_dy[c]))<.001f);
            }
            g.craters[0].used=0;
        }
    }
    puts("PASS 270 centred roof crater draws and 90 expirations");
}
'''
with tempfile.TemporaryDirectory() as folder:
    exe=Path(folder)/"crater"
    inc=[src,native/"pc/perf/platform/include"]+[x for x in src.iterdir() if x.is_dir()]
    subprocess.run([os.getenv("CC","cc"),"-std=gnu11","-O1","-ffunction-sections","-fdata-sections",
                    "-Wno-comment","-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections",
                    *["-I"+str(x) for x in inc],"-x","c","-",battle/"battle_world.c",battle/"battle_map.c",
                    "-lm","-o",exe],input=probe,text=True,check=True)
    subprocess.run([exe],check=True,cwd=folder)
