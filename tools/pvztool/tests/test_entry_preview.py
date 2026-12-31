"""Entry previews include wave types and do not advance the battle RNG."""
import shutil, subprocess, tempfile, unittest
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'tools'))
from pvztool.export_entry_preview import pools
class EntryPreviewTest(unittest.TestCase):
 def test_export_current_difficulty_and_wave_pools(self):
  manager={'Dynamic':[{'ZombiePool':['wrong']},{},{},{'ZombiePool':['default']}],
           'Wave':[{'Dynamic':{'ZombiePool':['wave','wave']}},{}]}
  self.assertEqual(pools({'WaveManager':manager}),['default','wave','wave'])
  self.assertEqual(pools({'Feature':[{'Name':'Wave','Data':manager}]}),['default','wave','wave'])
  self.assertEqual(pools({'WaveManager':{'Dynamic':[{}], 'Wave':[]}}),[])
 def test_source_selection_and_capacity(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as td:
   d=Path(td);p=d/'probe.c';p.write_text(r'''#include <assert.h>
#include <string.h>
#include "battle_entry_preview.h"
#include "battle_wave_spawn_rules.h"
#include "orig/td_zombie.h"
const TowerDefenseLevelWaveManagerConfig *level_wave_manager(const TowerDefenseLevelConfig *lv) {
 return &lv->waveManager;
}
int battle_wave_source_index(int wave) { return wave; }
int main(void){
 TowerDefenseLevelSpawnConfig spawns[16]={0};TowerDefenseLevelWaveConfig wave={0};
 TowerDefenseLevelConfig level={0};level.name="LevelTest";level.waveManager.wave=&wave;level.waveManager.waveCount=1;
 for (int i=0;i<16;++i) spawns[i].num=1;
 wave.spawn=spawns;wave.spawnCount=2;spawns[0].zombie=TD_ZOMBIE_DEFS[1].name;spawns[1].zombie=TD_ZOMBIE_DEFS[2].name;
 BattleEntryPreview a[BATTLE_ENTRY_PREVIEW_MAX],b[BATTLE_ENTRY_PREVIEW_MAX];
 int n=battle_entry_preview(&level,5,a);assert(n==8);assert(battle_entry_preview(&level,5,b)==n);
 int seen[2]={0},used[20]={0};for(int i=0;i<n;i++){
  assert(a[i].type==b[i].type && a[i].row==b[i].row && a[i].column==b[i].column);
  assert(a[i].row>=0 && a[i].row<5 && a[i].column>=0 && a[i].column<4);
  int slot=a[i].column*5+a[i].row;assert(!used[slot]++);
  if(a[i].type==1)seen[0]++;if(a[i].type==2)seen[1]++;
 }assert(seen[0] && seen[1]);
 for(int i=0;i<12;i++)spawns[i].zombie=TD_ZOMBIE_DEFS[i].name;
 wave.spawnCount=12;n=battle_entry_preview(&level,5,a);assert(n==12);
 for(int i=0;i<12;i++)assert(a[i].type==i);
 spawns[0].zombie="missing-zombie";wave.spawnCount=1;
 n=battle_entry_preview(&level,5,a);assert(n==8);
 for (int i=0;i<n;++i) assert(!strcmp(TD_ZOMBIE_DEFS[a[i].type].name,"ZombieNormal"));
 /* A runtime dynamic wave supplies its own candidate types. */
 TowerDefenseLevelWaveConfig dynamic_waves[7]={0};
 level.name="MiniGames_Level1_2";
 level.waveManager.wave=dynamic_waves;level.waveManager.waveCount=7;
 n=battle_entry_preview(&level,5,a);assert(n>0);
 for (int i=0;i<n;++i) assert(a[i].type==a[0].type);
 level.waveManager.wave=&wave;level.waveManager.waveCount=1;
 /* Bosses are allowed once as distinct types, but preview=false forbids
  * selecting them again when filling the lineup. */
 level.name="LevelTest";spawns[0].zombie="ZombieBoss";wave.spawnCount=1;
 n=battle_entry_preview(&level,5,a);assert(n==1);
 int bungee=-1,normal_type=-1;for(int i=0;i<TD_ZOMBIE_DEF_COUNT;i++){
  if(!strcmp(TD_ZOMBIE_DEFS[i].name,"ZombieBungi"))bungee=i;
  if(!strcmp(TD_ZOMBIE_DEFS[i].name,"ZombieNormal"))normal_type=i;
 }assert(bungee>=0 && normal_type>=0);
 BattleEntryPreview order[]={{normal_type,4,0},{bungee,0,0},{normal_type,1,0},{normal_type,1,1},{bungee,3,0}};
 battle_entry_preview_sort(order,5);
 assert(order[0].row==1 && order[0].column==0 && order[1].row==1 && order[1].column==1);
 assert(order[2].row==4 && order[3].type==bungee && order[4].type==bungee);
 /* Chapter six replaces bungee in the preview and introduces frozen arrivals at 6-2. */
 level.name="Dave6_21";spawns[0].zombie="ZombieBungi";spawns[1].zombie="ZombieNormal";
 wave.spawnCount=2;spawns[0].num=2;
 for(int intro=0;intro<2;++intro) {
  level.name=intro ? "Dave6_21" : "Dave6_22";
  spawns[2]=(TowerDefenseLevelSpawnConfig){"ZombieNormal",WAVE_SPAWN_LINE_FROZEN,4};
  spawns[3]=(TowerDefenseLevelSpawnConfig){"ZombieImp",WAVE_SPAWN_LINE_FROZEN,4};
  wave.spawnCount=intro ? 2 : 4;
  n=battle_entry_preview(&level,5,a);
  int saw_witch=0,saw_member=0,saw_normal=0,saw_imp=0;
  for(int i=0;i<n;i++){
   const char *name=TD_ZOMBIE_DEFS[a[i].type].name;
   assert(!(TD_ZOMBIE_DEFS[a[i].type].behave & TD_ZBF_BUNGEE));
   saw_witch |= !strcmp(name,"ZombieWitch");
   saw_member |= !strcmp(name,"ZombieBobsledMember");
   saw_normal |= !strcmp(name,"ZombieNormal");
   saw_imp |= !strcmp(name,"ZombieImp");
  }
  assert(saw_witch && saw_member && saw_normal==!intro && saw_imp==!intro);
 }
 return 0;
}''')
   paths=[ROOT/'native/src',ROOT/'native/src/battle'];cmd=[cc,'-std=c11']+['-I'+str(x) for x in paths]+[str(p),str(ROOT/'native/src/battle/battle_entry_preview.c'),str(ROOT/'native/src/gameplay/challenge_wave.c'),'-o',str(d/'probe')]
   subprocess.run(cmd,check=True);subprocess.run([str(d/'probe')],check=True)
if __name__=='__main__':unittest.main()
