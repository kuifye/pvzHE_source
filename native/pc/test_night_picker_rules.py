from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2];PC=R/'native/pc/perf/platform/include'
with tempfile.TemporaryDirectory() as td:
 d=Path(td);incs=['-I'+str(PC),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','scenes','platform','rendering','gameplay','debug','zen','audio']]
 (d/'rules.c').write_text('''#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle_map.h"
#include "battle_hammer.h"
#include "orig/td_levels_data.h"
int main(void){
 assert(hammer_is_mode("Level2_5"));assert(hammer_is_mode("MiniGames_Level14_1"));assert(!hammer_is_mode("Level2_4"));assert(!hammer_is_mode(NULL));
 const TowerDefenseLevelConfig *hammer=NULL;
 for(unsigned i=0;i<TD_LEVEL_TABLE_COUNT;i++){
  const TowerDefenseLevelConfig *lv=&TD_LEVEL_TABLE[i];
  if(battle_map_is_night(lv))assert(!battle_map_sun_fall(lv));
  if(!strcmp(lv->name,"Level2_5"))hammer=lv;
 }
 assert(hammer && hammer->waveManager.waveCount==20);
 for(int i=0;i<20;i++)assert(hammer->waveManager.wave[i].spawnCount==0);
 puts("PASS night sky-sun policy; 2-5 hammer with 20 grave-only waves");}
''')
 # Exercise the production app_scene_resolve_target routing policy; adapters record its destination.
 src=(R/'native/src/app_scene_flow.inc').read_text();start=src.index('    /* Route every level-picker exit');end=src.index('    /* v132',start);block=src[start:end]
 (d/'route.c').write_text('''#include <assert.h>
#include <stdio.h>
enum{SCENE_MENU,SCENE_SELECT,SCENE_PICK,SCENE_BATTLE,SCENE_MODES=7};
static int kind,requested,s_survival_resume;static void *s_level_override;
int app_level_is_survival(void){return kind==4;}int app_level_is_challenge(void){return kind==3;}
int app_level_is_vase(void){return kind==1;}int app_level_is_izm(void){return kind==5;}
int app_level_is_minigame(void){return kind>=0;}
void modes_request_tab(int t){requested=t;}void battle_survival_reset(void){}
int route(int scene){'''+block+'''return scene;}
int main(void){int expected[]={0,1,0,3,2,1};for(kind=0;kind<6;kind++){requested=-1;assert(route(SCENE_SELECT)==SCENE_MODES);assert(requested==expected[kind]);}kind=-1;assert(route(SCENE_SELECT)==SCENE_SELECT);assert(route(SCENE_MENU)==SCENE_MENU);puts("PASS picker returns to adventure/minigame/puzzle/challenge/survival tab");}
''')
 for name,sources in [('rules',['battle/battle_map.c','battle/battle_hammer.c']),('route',[])]:
  subprocess.run(['gcc','-std=gnu11','-ffunction-sections','-fdata-sections',*incs,str(d/(name+'.c')),*[str(R/'native/src'/s) for s in sources],'-Wl,--gc-sections','-lm','-o',str(d/name)],check=True);subprocess.run([str(d/name)],check=True)
