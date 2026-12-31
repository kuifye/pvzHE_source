"""Ground rake contact, animation timing, generation safety and sun drop."""
import shutil, subprocess, tempfile, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
class RakeTest(unittest.TestCase):
 def test_rake(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as td:
   d=Path(td);p=d/'probe.c';p.write_text(r'''#include <assert.h>
#include <string.h>
#include "battle_world.h"
#include "battle_geometry.h"
Game g;
float CELL_W=80,CELL_H=98,GRID_Y=75,CAM_X=90,MOWER_WORLD_X=230,GRID_X=260;
void audio_sfx_play(const char*n){(void)n;}
void audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}
static int hits;static void damage(Zombie*z,float n){assert(n==10000);hits++;z->hp-=n;}
static float random_mid(float a,float b){return (a+b)*.5f;}
int main(void){
 TowerDefenseLevelConfig level={0};level.sunManager.open=1;level.sunManager.spawnInterval=6;level.sunManager.spawnNum=25;
 battle_world_update_sky(&g,&level,5,&g.sky_timer,random_mid);assert(g.sky_timer==5);
 memset(&g,0,sizeof(g)); /* battle_start resets the world between games */
 battle_world_update_sky(&g,&level,2,&g.sky_timer,random_mid);assert(g.sky_timer==2 && !g.suns[0].used);
 memset(&g,0,sizeof(g));
 g.rows=5;assert(battle_world_spawn_rake(&g,2,4,1));assert(!battle_world_spawn_rake(&g,1,4,0));
 Zombie *z=&g.zombies[0];z->used=1;z->generation=7;z->row=2;z->x=cell_cx(4);z->hp=200;z->air=1;
 battle_world_update_rake(&g,.1f,damage);assert(g.rake.phase==0);
 z->air=0;battle_world_update_rake(&g,.1f,damage);assert(g.rake.phase==1 && !hits);
 battle_world_update_rake(&g,.39f,damage);assert(!hits && g.rake.active);
 battle_world_update_rake(&g,.02f,damage);assert(hits==1 && g.suns[0].used && g.suns[0].value==50);
 battle_world_update_rake(&g,.5f,damage);assert(!g.rake.active && hits==1);
 assert(battle_world_spawn_rake(&g,2,4,0));z->hp=200;battle_world_update_rake(&g,.1f,damage);
 z->generation++;battle_world_update_rake(&g,.4f,damage);assert(hits==1);
 return 0;
}''')
   paths=[ROOT/'native/src'/x for x in ('','battle','animation','gameplay','rendering','audio','zen')]
   cmd=[cc,'-std=c11','-ffunction-sections','-fdata-sections']+['-I'+str(x) for x in paths]+[str(p),str(ROOT/'native/src/battle/battle_world.c'),'-Wl,--gc-sections','-lm','-o',str(d/'probe')]
   subprocess.run(cmd,check=True);subprocess.run([str(d/'probe')],check=True)
if __name__=='__main__':unittest.main()
