"""Verify original conveyor source precedence, events, and timing."""
import shutil,subprocess,tempfile,unittest
from pathlib import Path
from pvztool.export_conveyor_config import extract
ROOT=Path(__file__).resolve().parents[3]
class ConveyorRulesTest(unittest.TestCase):
 def test_value_config_and_priority(self):
  d={'Name':'LevelTest','PacketBank':{'Method':'Conveyor','Value':[{'Interval':4,'Packet':[{'Name':'PlantA','Weight':5}],'PacketPrioritySpawnList':['PlantA','PlantA']}]}}
  x=extract(d);self.assertEqual(x['priority'],['PlantA','PlantA']);self.assertEqual(x['packets'][0][0],'PlantA')
 def test_preset_priority_and_wave_event(self):
  d={'Name':'LevelTest','PacketBank':{'Method':'Conveyor','Value':['PlantB'],'ConveyorPreset':{'Packet':[{'Name':'PlantA'}],'WaveEvent':[[],[{'EventName':'AddPacket','Value':{'Name':'PlantB','Weight':3}}]]}}}
  x=extract(d);self.assertEqual(x['priority'],['PlantB']);self.assertEqual(x['events'][0][0],1);self.assertEqual(x['events'][0][1][0],'PlantB')
 def test_feature_takes_precedence(self):
  d={'Name':'LevelTest','Feature':[{'Name':'SeedBank','Data':{'Method':'CONVEYOR'}},{'Name':'ConveyorBelt','Data':{'Interval':7,'Packet':[{'Name':'PlantA'}]}}]}
  self.assertEqual(extract(d)['interval'],7)
 def test_runtime_config_and_timing(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as td:
   root=Path(td);c=root/'probe.c';c.write_text(r'''#include <assert.h>
#include <string.h>
#include "conveyor_rules.h"
int main(void) {
 const ConveyorLevelConfig *a=conveyor_level_config("Level1_5");
 assert(a && a->packet_count==3 && a->max_count==10);
 assert(conveyor_spawn_interval(a,0)==4 && conveyor_spawn_interval(a,4)==4);
 assert(conveyor_spawn_interval(a,5)==4.25 && conveyor_spawn_interval(a,6)==4.25);
 assert(conveyor_spawn_interval(a,7)==5 && conveyor_spawn_interval(a,8)==5);
 assert(conveyor_spawn_interval(a,9)==10 && conveyor_spawn_interval(a,10)==10);
 assert(conveyor_spawn_interval(conveyor_level_config("MiniGames_Level11_1"),0)==12);
 assert(conveyor_spawn_interval(conveyor_level_config("MiniGames_Level17_1"),0)==3.5);
 const ConveyorLevelConfig *b=conveyor_level_config("Level5_15");
 assert(b && b->priority_count==6 && !strcmp(b->priority[0],"PlantPeaPot"));
 const ConveyorLevelConfig *c=conveyor_level_config("Level7_15");
 assert(c && c->event_count==6 && c->events[0].big_wave==1);
 assert(!conveyor_level_config("Level3_5"));
 ConveyorState state; int counts[CONVEYOR_MAX_POOL]={0};
 assert(conveyor_state_init(&state,b));
 assert(!conveyor_advance(&state,3.75,0,counts,0));
 assert(!strcmp(conveyor_advance(&state,0.25,0,counts,0),"PlantPeaPot"));
 assert(!conveyor_advance(&state,4,10,counts,0));
 assert(state.priority_index==1 && state.next_interval==10);
 assert(!conveyor_advance(&state,9,1,counts,0));
 assert(conveyor_advance(&state,1,1,counts,0));
 assert(state.next_interval==4);
 assert(conveyor_state_init(&state,a));
 assert(!strcmp(conveyor_advance(&state,.01,0,counts,0),"PlantWallnutBowling"));
 assert(conveyor_state_init(&state,c));
 int old=state.pool_count; assert(conveyor_add_wave(&state,1));
 assert(state.pool_count==old+3);
 assert(!strcmp(state.pool[old].name,"PlantFireSnowPea"));
 return 0;
}''')
   exe=root/'probe';subprocess.run([cc,'-std=c11','-I'+str(ROOT/'native/src'),'-I'+str(ROOT/'native/src/gameplay'),str(c),str(ROOT/'native/src/gameplay/conveyor_rules.c'),str(ROOT/'native/src/gameplay/rain_rules.c'),str(ROOT/'native/src/gameplay/plant_sources.c'),str(ROOT/'native/src/gameplay/shop_rules.c'),'-lm','-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
 def test_wave_additions_follow_original_big_wave_ids(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as td:
   root=Path(td);source=root/'probe.c';source.write_text(r'''#include <assert.h>
#include <string.h>
#include "battle_wave.h"
#include "conveyor_rules.h"
Game g;
float CELL_W=80,CELL_H=98,GRID_Y=75,CAM_X=90,MOWER_WORLD_X=230,GRID_X=260;\nvoid audio_sfx_play(const char*n){(void)n;}\nvoid audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}
int line_ok(const TowerDefenseLevelConfig *l,int row){(void)l;(void)row;return 1;}
static unsigned int rnd(void){return 0;}
static int typ(const char *s){(void)s;return 1;}
static int spawn(int t,int r,float x){(void)t;(void)r;(void)x;return 0;}
int main(void){
 RainPacketConfig base[]={ {"PlantPuffPot",1,-1,0,-1,0} };
 ConveyorWaveEvent ev[]={ {0,{"PlantGloompult",1,-1,0,-1,0}}, {1,{"PlantCatPot",1,-1,0,-1,0}} };
 ConveyorLevelConfig cfg={"Test","Default",3,2,0.5,14,base,1,0,0,ev,2};
 assert(conveyor_level_supported(&cfg));assert(conveyor_state_init(&g.conveyor,&cfg));g.conveyor_active=1;g.rows=5;g.t=10;
 TowerDefenseLevelWaveConfig waves[3]={{0}};TowerDefenseLevelConfig level={0};
 level.waveManager.wave=waves;level.waveManager.waveCount=3;level.waveManager.flagWaveInterval=2;
 level.waveManager.minNextWaveHealthPercentage=1;
 BattleWaveEffects fx={rnd,typ,spawn};
 battle_wave_update(&g,&level,1,&fx);assert(g.wave_idx==1 && g.conveyor.pool_count==2);
 assert(!strcmp(g.conveyor.pool[1].name,"PlantGloompult"));
 battle_wave_update(&g,&level,2,&fx);assert(g.wave_idx==2 && g.conveyor.pool_count==3);
 assert(!strcmp(g.conveyor.pool[2].name,"PlantCatPot"));
 battle_wave_update(&g,&level,2,&fx);assert(g.wave_idx==3 && g.conveyor.pool_count==3);
 ev[1].packet.name="PlantNotImplemented";assert(!conveyor_level_supported(&cfg));
 assert(!strcmp(conveyor_missing_plant(&cfg),"PlantNotImplemented"));
 return 0;
}''')
   paths=[ROOT/'native/src'/p for p in ('','battle','animation','gameplay','rendering','audio','zen')]
   cmd=[cc,'-std=c11','-ffunction-sections','-fdata-sections']+['-I'+str(p) for p in paths]
   cmd += [str(source),str(ROOT/'native/src/battle/battle_wave.c'),str(ROOT/'native/src/gameplay/conveyor_rules.c'),str(ROOT/'native/src/gameplay/rain_rules.c'),str(ROOT/'native/src/gameplay/plant_sources.c'),str(ROOT/'native/src/gameplay/shop_rules.c'),'-Wl,--gc-sections','-lm','-o',str(root/'probe')]
   subprocess.run(cmd,check=True);subprocess.run([str(root/'probe')],check=True)
 def test_game_runtime_spawn_and_capacity(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as td:
   root=Path(td);source=root/'probe.c';source.write_text('#include <assert.h>\n#include <string.h>\n#include "battle_world.h"\n#include "conveyor_rules.h"\n#include "orig/td_plant.h"\nGame g;\nfloat CELL_W=80.0f,CELL_H=98.0f,GRID_Y=75.0f,CAM_X=90.0f,MOWER_WORLD_X=230.0f,GRID_X=260.0f;\nvoid audio_sfx_play(const char*n){(void)n;}\nvoid audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}\nstatic unsigned int zero(void){return 0;}\nint main(void){\n const ConveyorLevelConfig *cfg=conveyor_level_config("Level2_15");\n assert(cfg && conveyor_level_supported(cfg));\n assert(!conveyor_level_supported(conveyor_level_config("Level1_5")));\n g.rows=5;g.conveyor_active=conveyor_state_init(&g.conveyor,cfg);\n battle_world_update_conveyor(&g,3.0f,zero);assert(g.seed_count==0);\n battle_world_update_conveyor(&g,1.0f,zero);assert(g.seed_count==1);\n assert(!strcmp(TD_PLANTS[g.seeds[1].plant_type-1].saveName,"PlantPuffPot"));\n assert(g.seeds[1].once && g.seeds[1].cost==0);\n ConveyorLevelConfig sun=*cfg;sun.type="Sun";assert(conveyor_level_supported(&sun));\n memset(&g,0,sizeof(g));g.rows=5;g.conveyor_active=conveyor_state_init(&g.conveyor,&sun);\n battle_world_update_conveyor(&g,4.0f,zero);assert(g.seed_count==1 && g.seeds[1].once && g.seeds[1].cost==100);\n float x=g.seeds[1].belt_x;battle_world_update_conveyor(&g,1.0f,zero);assert(g.seeds[1].belt_x<x);\n g.seed_count=cfg->max_count;double timer=g.conveyor.timer;\n battle_world_update_conveyor(&g,100,zero);assert(g.seed_count==cfg->max_count && g.conveyor.timer==timer);\n return 0;\n}\n')
   paths=[ROOT/'native/src'/p for p in ('','battle','animation','gameplay','rendering','audio','zen')]
   cmd=[cc,'-std=c11','-ffunction-sections','-fdata-sections']+['-I'+str(p) for p in paths]
   cmd += [str(source),str(ROOT/'native/src/battle/battle_world.c'),str(ROOT/'native/src/gameplay/conveyor_rules.c'),str(ROOT/'native/src/gameplay/rain_rules.c'),str(ROOT/'native/src/gameplay/plant_sources.c'),str(ROOT/'native/src/gameplay/shop_rules.c'),'-Wl,--gc-sections','-lm','-o',str(root/'probe')]
   subprocess.run(cmd,check=True);subprocess.run([str(root/'probe')],check=True)
if __name__=='__main__':unittest.main()
