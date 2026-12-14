"""Exercise production seed indexing, wave planning, save batches and GPU fences."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
inc = [native/"pc/perf/platform/include", src]
inc.extend(src/p for p in "battle animation rendering gameplay scenes audio debug platform zen".split())

def probe(code):
    with tempfile.TemporaryDirectory() as td:
        flags = ["-std=gnu11", "-O1", "-ffunction-sections", "-fdata-sections",
                 "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections"]
        if os.environ.get("SANITIZE"):
            flags.extend(["-fsanitize=address,undefined","-fno-omit-frame-pointer"])
        exe = Path(td) / "test"
        subprocess.run([os.getenv("CC","cc"), *flags, *["-I"+str(d) for d in inc],
                        "-x","c","-","-lm","-o",exe], input=code, text=True, check=True)
        subprocess.run([exe], cwd=td, check=True)

battle = (src/"battle/battle.c").read_text()
costs = battle[battle.index("typedef struct { const char *bank, *category, *name; }"):
               battle.index("void battle_tech_discount_spend(",
                            battle.index("static void battle_refresh_seed_costs("))]
probe(r'''
#include <assert.h>
#include <stdio.h>
#include "battle_internal.h"
#include "battle_common.h"
#include "battle_wave_warm.h"
#include "png_warm_budget.h"
Game g;
const TowerDefenseLevelConfig *g_level;
static int ignore;
int battle_grid_cols(void){return 9;}
const TowerDefensePlantRow *pdef(int t){return &TD_PLANTS[t-1];}
const TowerDefenseZombieDef *zdef(const Zombie *z){return &TD_ZOMBIE_DEFS[z->type];}
int battle_map_ignores_cost_growth(const TowerDefenseLevelConfig *lv,int gold){return ignore && gold;}
int battle_map_row_is_water(const TowerDefenseLevelConfig *lv,int row){return row==2;}
const TowerDefenseLevelWaveManagerConfig *level_wave_manager(const TowerDefenseLevelConfig *lv){
 return &lv->waveManager;
}
''' + costs + r'''
int main(void){
 int diamond=0, discount=0, ordinary=0;
 assert(!seed_is_diamond(0) && !seed_is_diamond(-1) && !seed_is_diamond(TD_PLANT_COUNT+1));
 for(int t=1;t<=TD_PLANT_COUNT;++t){
  int expected=0;
  for(size_t j=0;j<sizeof(PACKET_CATEGORY_ENTRIES)/sizeof(*PACKET_CATEGORY_ENTRIES);++j){
   const PacketCategoryEntry *e=&PACKET_CATEGORY_ENTRIES[j];
   if(!strcmp(e->bank,"GeneralPlant") && !strcmp(e->category,"Diamond") &&
      !strcmp(pdef(t)->saveName,e->name))expected=1;
  }
  assert(seed_is_diamond(t)==expected);
  if(expected)diamond=t;else ordinary=t;
  if(!strcmp(pdef(t)->saveName,"PlantCardless"))discount=t;
 }
 assert(ordinary && discount && diamond);
 g.rows=5;g.seed_count=3;
 g.seeds[1]=(Seed){.plant_type=ordinary,.base_cost=100};
 g.seeds[2]=(Seed){.plant_type=diamond,.base_cost=100};
 g.seeds[3]=(Seed){.plant_type=ordinary,.base_cost=0};
 g.plants[0][0][0]=(Plant){.used=1,.type=discount};
 battle_refresh_seed_costs();
 assert(g.seeds[1].cost==75 && g.seeds[2].cost==100 && !g.seeds[3].cost);
 g.zombies[0]=(Zombie){.used=1,.type=td_zombie_find("ZombieMerchant")-TD_ZOMBIE_DEFS};
 g.tech_discount=10;battle_refresh_seed_costs();
 assert(g.seeds[1].cost==90 && g.seeds[2].cost==140);
 g.zombies[0].hypno=1;g.seeds[1].gold=1;ignore=1;battle_refresh_seed_costs();
 assert(g.seeds[1].cost==90 && g.seeds[2].cost==90 && !g.seeds[3].cost);
 g.plants[0][0][0].used=0;ignore=g.tech_discount=0;battle_refresh_seed_costs();
 assert(g.seeds[1].cost==100);
 printf("PASS %d seed types, discounts, merchant, hypnosis, gold and conveyor\n",TD_PLANT_COUNT);
 TowerDefenseLevelSpawnConfig s[]={{"ZombieNormal",1,10},{"ZombieNormal",1,1},
  {"ZombieSwanRider",3,2},{"ZombieFlagCone",2,0},{"ZombieFlag",3,1}};
 TowerDefenseLevelWaveConfig w[]={{s,3,0},{s,5,0},{0,0,0},{0,0,0}};
 TowerDefenseLevelConfig lv={.waveManager={.flagZombie="ZombieFlagCone",
  .flagWaveInterval=2,.wave=w,.waveCount=4}};
 WaveWarmPlan q={0}; WaveWarmPage p;
 assert(!wave_warm_next(&q,&lv,0,5,4,1,&p) && q.count==3);
 assert(wave_warm_next(&q,&lv,0,5,5,1,&p) && !p.flight);
 assert(!wave_warm_next(&q,&lv,0,5,5.01f,1,&p));
 assert(wave_warm_next(&q,&lv,0,5,5.2f,1,&p) && p.water);
 assert(wave_warm_next(&q,&lv,0,5,5.4f,1,&p) && p.flight);
 assert(!wave_warm_next(&q,&lv,1,5,6,8,&p));
 assert(wave_warm_next(&q,&lv,1,5,8,3,&p) && q.count==4);
 assert(!strcmp(TD_ZOMBIE_DEFS[p.type].name,"ZombieFlagCone"));
 assert(!wave_warm_next(&q,&lv,2,5,9,2,&p));
 assert(wave_warm_next(&q,&lv,3,5,10,2,&p) &&
        !strcmp(TD_ZOMBIE_DEFS[p.type].name,"ZombieFlag"));
 assert(!wave_warm_next(&q,&lv,4,5,11,1,&p));
 assert(!wave_warm_next(&q,&lv,0,5,0,0,&p) && !q.cursor);
 assert(wave_warm_next(&q,&lv,0,5,5,0,&p));
 assert(!wave_warm_next(&q,&lv,0,5,0,0,&p) && !q.cursor);
 assert(png_warm_can_admit(70,10,8,96,8) && !png_warm_can_admit(70,10,9,96,8));
 puts("PASS wave pacing, dedup, swan, authored/automatic flags, restart, reserve");
}
''')

probe(r'''
#include <assert.h>
#include "achievements.c"
int battle_perf_active(void){return 0;}
const char *profile_path(int k){assert(k==4);return "achievement.dat";}
int main(void){
 achievements_load();
 achievements_batch_begin();achievements_unlock(1);achievements_batch_begin();
 achievements_unlock(2);achievements_batch_end();
 assert(!generation && achievements_count()==2 && notify==6);
 achievements_batch_end();assert(generation==1 && !dirty);
 achievements_batch_begin();achievements_unlock(1);achievements_batch_end();
 assert(generation==1);
 achievements_unlock(3);assert(generation==2);
 achievements_load();assert(achievements_count()==3 && generation==2);
 FILE *f=fopen(profile_path(4),"r+b");assert(f);fputc(0,f);fclose(f);
 achievements_load();assert(achievements_count()==2 && generation==1);
 puts("PASS achievement batch, no duplicate save, profile reload and older slot recovery");
}
''')

probe(r'''
#include <assert.h>
#include <stdio.h>
#include "texture_retire.c"
static int waits,frees,fenced;
TextureMemory texture_memory_allocation(const vita2d_texture *t){return (TextureMemory){0};}
void texture_ledger_observe(const vita2d_texture *t,int k){assert(k==TEX_LEDGER_RETIRING);}
void vita2d_wait_rendering_done(void){++waits;fenced=1;}
void vita2d_free_texture(vita2d_texture *t){assert(fenced&&t);++frees;}
int main(void){
 char tokens[10];
 assert(texture_retire((void*)tokens,1));
 for(int i=0;i<29;++i){texture_retire_before_draw();texture_retire_finish_frame();}
 assert(!waits && !frees);
 texture_retire_before_draw();assert(waits==1 && frees==1);
 texture_retire_finish_frame();assert(waits==1);fenced=0;
 for(int i=1;i<9;++i)assert(texture_retire((void*)(tokens+i),1));
 texture_retire_before_draw();assert(waits==2 && frees==9);fenced=0;
 assert(texture_retire((void*)(tokens+9),4u*1024u*1024u));
 texture_retire_finish_frame();assert(waits==3 && frees==10 && !texture_retire_pending_bytes());
 puts("PASS age, count, byte thresholds, pre-draw and post-draw fences");
}
''')
