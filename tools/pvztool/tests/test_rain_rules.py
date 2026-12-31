"""Host verification against original rain weight and configuration rules."""
import shutil,subprocess,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
class RainRulesTest(unittest.TestCase):
 def test_weights_config_and_selection(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as tmp:
   root=Path(tmp);source=root/'probe.c';source.write_text(r'''#include <assert.h>
#include <string.h>
#include "rain_rules.h"
int main(void) {
 const RainLevelConfig *cfg=rain_level_config("Level3_5");
 assert(cfg && cfg->count==14 && cfg->interval==6 && cfg->lifetime==30);
 assert(!strcmp(cfg->type,"Default"));
 const RainPacketConfig *e=cfg->packets;
 assert(!strcmp(e[0].name,"PlantSunflowerPea"));
 assert(rain_effective_weight(&e[0],1)==5);
 assert(rain_effective_weight(&e[0],2)==0); /* int(5 * .1) */
 assert(!strcmp(e[12].name,"PlantSeaNut"));
 assert(rain_effective_weight(&e[12],1)==30); /* 10 * 3 */
 assert(rain_effective_weight(&e[12],2)==10);
 RainPacketConfig test[]={{"A",5,-1,0,-1,0},{"B",10,-1,0,-1,0}};
 int counts[]={0,0};
 assert(rain_select_packet(test,counts,2,0)==0);
 assert(rain_select_packet(test,counts,2,4)==0);
 assert(rain_select_packet(test,counts,2,5)==1);
 assert(rain_select_packet(test,counts,2,14)==1);
 assert(rain_select_packet(test,counts,2,15)==0);
 test[0].weight=0;test[1].weight=0;
 assert(rain_select_packet(test,counts,2,0)==-1);
 return 0;
}''')
   exe=root/'probe';subprocess.run([cc,'-std=c11','-I'+str(ROOT/'native/src'),'-I'+str(ROOT/'native/src/gameplay'),str(source),str(ROOT/'native/src/gameplay/rain_rules.c'),str(ROOT/'native/src/gameplay/plant_sources.c'),str(ROOT/'native/src/gameplay/shop_rules.c'),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
 def test_runtime_spawn_fall_and_restart(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as tmp:
   root=Path(tmp);source=root/'probe.c';source.write_text('#include <assert.h>\n#include <string.h>\n#include "battle_world.h"\n#include "rain_rules.h"\n#include "orig/td_plant.h"\nGame g;\nfloat CELL_W=80.0f,CELL_H=98.0f,GRID_Y=75.0f,CAM_X=90.0f,MOWER_WORLD_X=230.0f,GRID_X=260.0f;\nvoid audio_sfx_play(const char*n){(void)n;}\nvoid audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}\nstatic unsigned int rnd(void){return 0;}\nstatic float rndf(float a,float b){(void)b;return a;}\nint main(void) {\n TowerDefenseLevelConfig level={0};level.name="Level3_5";g.rows=5;\n const RainLevelConfig *cfg=rain_level_config(level.name);assert(rain_level_supported(cfg));\n battle_world_update_rain(&g,&level,5.0f,rnd,rndf);assert(!g.packets[0].used);\n battle_world_update_rain(&g,&level,1.0f,rnd,rndf);\n assert(g.packets[0].used && !strcmp(TD_PLANTS[g.packets[0].plant_type-1].saveName,"PlantSunflowerPea"));\n assert(g.packets[0].life==30.0f && g.packets[0].fall_speed>0);\n float y=g.packets[0].y;battle_world_update_pickups(&g,1.0f);assert(g.packets[0].y>y && g.packets[0].life==29);\n memset(&g,0,sizeof(g));g.rows=5;battle_world_update_rain(&g,&level,1.0f,rnd,rndf);assert(!g.packets[0].used);\n level.name="Level1_1";battle_world_update_rain(&g,&level,100.0f,rnd,rndf);assert(!g.packets[0].used);\n return 0;\n}\n')
   paths=[ROOT/'native/src'/p for p in ('','battle','animation','gameplay','rendering','audio','zen')]
   cmd=[cc,'-std=c11','-ffunction-sections','-fdata-sections']+['-I'+str(p) for p in paths]
   cmd += [str(source),str(ROOT/'native/src/battle/battle_world.c'),str(ROOT/'native/src/gameplay/rain_rules.c'),str(ROOT/'native/src/gameplay/plant_sources.c'),str(ROOT/'native/src/gameplay/shop_rules.c'),'-Wl,--gc-sections','-lm','-o',str(root/'probe')]
   subprocess.run(cmd,check=True);subprocess.run([str(root/'probe')],check=True)
if __name__=='__main__':unittest.main()
