from pathlib import Path
import subprocess,sys,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','rendering','gameplay','scenes','audio','debug','platform','zen']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'anchors.c').write_text('''#include <assert.h>
#include <stdio.h>
#include "battle_plants.c"
const TowerDefenseLevelConfig *g_level;float GRID_X=248,GRID_Y=70,CELL_W=81.1f,CELL_H=99.45f,CAM_X=90.6f,CAM_Y=0;
Game g={.rows=5};int battle_grid_cols(void){return 9;}
static void closef(float a,float b){assert(fabsf(a-b)<.002f);}
int main(void){TowerDefenseLevelConfig lv={.map="DaveHighlandDay"};g_level=&lv;Game*w=calloc(1,sizeof(*w));assert(w);BattlePlantsContext ctx={.world=w};
 for(int row=0;row<5;row++)for(int col=0;col<9;col++){
  float dx=S(terrain_dx_cell(row,col)),dy=S(terrain_dy_cell(row,col));
  if(row>=3||col<4){closef(dx,0);closef(dy,0);}
  closef(terrain_cell_cx(row,col),cell_cx(col)+dx);
  /* Projectile/effect source shares the plant's terrain translation. */
  memset(w->impacts,0,sizeof(w->impacts));fume_puff_dir(&ctx,row,col,1,FUME_DIR_RIGHT);
  closef(w->impacts[0].x,cell_cx(col)+dx+FUME_PUFF_OFFX_PX);closef(w->impacts[0].y,cell_shot_y(row)+dy+FUME_PUFF_OFFY_PX);
  memset(w->impacts,0,sizeof(w->impacts));explosion_visual_cell(w,row,col,0,13);
  closef(w->impacts[0].x,cell_cx(col)+dx);closef(w->impacts[0].y,cell_foot(row)+dy+S(30));
  if(row<3&&col>=4){float x=terrain_cell_cx(row,col)+24;assert(terrain_zombie_col(row,x)==col);}
 }
 lv.map="Frontlawn";for(int row=0;row<5;row++)for(int col=0;col<9;col++){closef(terrain_cell_cx(row,col),cell_cx(col));float x=cell_cx(col)+24;assert(terrain_zombie_col(row,x)==zombie_col(x));}
 free(w);puts("PASS highland fume/explosion sources follow plant translation, zombie contact inverse, lower rows and ordinary maps unchanged");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'anchors.c'),'-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections','-lm','-o',str(d/'anchors')],check=True)
 subprocess.run([str(d/'anchors')],check=True)
