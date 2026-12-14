import sys
from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','rendering','gameplay','scenes','audio']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'waves.c').write_text('''#include <assert.h>
#include <stdio.h>
#include "battle_wave.c"
static int enemies,allies,gatlings;
static int spawn(int type,int row,float x){(void)row;(void)x;enemies++;if(type>=1&&type<=4)gatlings++;return enemies-1;}
static int spawn_ex(int type,int row,float x,int hypno){if(hypno){allies++;return 0;}return spawn(type,row,x);}
static void begin(WaveSpawnGate *g,int halve,const BattleWaveEffects *base){memset(g,0,sizeof(*g));g->base=base;g->policy.halve=halve;for(int i=0;i<4;i++)g->policy.gatling_types[i]=i+1;g_wave_spawn_gate=g;enemies=allies=gatlings=0;}
int main(void){
 for(int i=1;i<=25;i++){char name[12];snprintf(name,sizeof(name),"Dave6_%02d",i);TowerDefenseLevelConfig lv={.name=name};assert(battle_is_dave_chapter_six(&lv));}
 TowerDefenseLevelConfig other={.name="Level6_01"};assert(!battle_is_dave_chapter_six(&other));
 TowerDefenseLevelSpawnConfig authored = {"ZombieBungi", 3, 2};
 TowerDefenseLevelWaveConfig raw = {.spawn=&authored,.spawnCount=1};
 TowerDefenseLevelConfig intro={.name="Dave6_21",.waveManager={.wave=&raw,.waveCount=1}};
 TowerDefenseLevelConfig later={.name="Dave6_01",.waveManager={.wave=&raw,.waveCount=1}};
 assert(wave_with_frozen_arrivals(&intro,&intro.waveManager)==&intro.waveManager);
 const TowerDefenseLevelWaveManagerConfig *actual=wave_with_frozen_arrivals(&later,&later.waveManager);
 assert(actual->waveCount==1 && actual->wave[0].spawnCount==3);
 const TowerDefenseLevelSpawnConfig *groups=actual->wave[0].spawn;
 /* v355 (69bf40a): eight frozen normals, still four frozen imps. */
 assert(!strcmp(groups[0].zombie,"ZombieNormal") && groups[0].num==8 && groups[0].line==WAVE_SPAWN_LINE_FROZEN);
 assert(!strcmp(groups[1].zombie,"ZombieImp") && groups[1].num==4 && groups[1].line==WAVE_SPAWN_LINE_FROZEN);
 assert(!strcmp(groups[2].zombie,authored.zombie) && groups[2].line==authored.line);
 assert(battle_night_warmth_reaches(2,4,1,3));
 assert(battle_night_warmth_reaches(2,4,3,5));
 assert(!battle_night_warmth_reaches(2,4,4,4));
 assert(!battle_night_warmth_reaches(2,4,2,6));
 assert(battle_night_arrival_depth(0.0f)<1);
 assert(battle_night_arrival_depth(0.75f)==3);
 assert(battle_night_arrival_depth(1.0f)==4.5f);
 Zombie weather={.used=1,.night_frozen=1};
 Zombie arrival={.used=1,.night_frozen_arrival=1};
 Zombie plant_ice={.used=1,.freeze=10.0f};
 assert(!wave_counts_enemy(&weather,1) && !wave_counts_enemy(&arrival,1));
 assert(wave_counts_enemy(&plant_ice,1) && wave_counts_enemy(&weather,0));
 BattleWaveEffects base={.spawn_zombie=spawn,.spawn_zombie_ex=spawn_ex};WaveSpawnGate gate;
 begin(&gate,0,&base);for(int i=1;i<=4;i++)wave_spawn_filtered(i,0,0);assert(gatlings==1&&enemies==1);
 wave_spawn_filtered_ex(2,0,0,1);assert(allies==1&&gatlings==1);wave_spawn_filtered(1,0,0);assert(gatlings==1);
 /* A new wave has a fresh quota, independent of surviving/dead previous actors. */
 begin(&gate,0,&base);assert(wave_spawn_filtered(4,0,0)>=0&&gatlings==1);
 begin(&gate,1,&base);for(int i=0;i<10;i++){if(i<3)wave_spawn_filtered_ex(10,0,0,0);else wave_spawn_filtered(10,0,0);}assert(enemies==5);
 begin(&gate,1,&base);for(int i=0;i<7;i++)wave_spawn_filtered(10,0,0);assert(enemies==4);
 begin(&gate,1,&base);for(int i=0;i<8;i++)wave_spawn_filtered(i%4+1,0,0);assert(enemies==1&&gatlings==1);
 begin(&gate,1,&base);for(int i=0;i<3;i++)wave_spawn_filtered_ex(1,0,0,1);for(int i=0;i<4;i++)wave_spawn_filtered(10,0,0);assert(allies==3&&enemies==2);
 g_wave_spawn_gate=NULL;puts("PASS actual wave callback gate: all Gatling variants share one quota; half across spawn sources; odd rounding; new-wave reset; friendly scripts preserved");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'waves.c'),str(R/'native/src/battle/battle_common.c'),'-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections','-lm','-o',str(d/'waves')],check=True)
 subprocess.run([str(d/'waves')],check=True)
