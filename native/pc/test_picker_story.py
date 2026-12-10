from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','scenes','rendering','gameplay','platform','audio','debug','zen']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'picker.c').write_text('''#include <assert.h>
#include "scene_pick.c"
App app;static TowerDefenseLevelConfig level={.name="Dave3_01",.packetBankType="GeneralPlant"};
static int mode,imit_owned;
const TowerDefenseLevelConfig *app_level(void){return &level;}
int app_imitater_owned(void){return imit_owned;}
int app_level_is_survival(void){return 0;}
int app_plant_unlock_rank(const char*n){(void)n;return 0;}
int app_plant_unlocked(const char*n){if(!mode)return 0;if(!strcmp(n,"PlantPuffShroom")||!strcmp(n,"PlantCactus"))return 1;if(mode>1&&!strcmp(n,"PlantSunFlower"))return 1;return mode>2&&!strcmp(n,"PlantGloompult");}
int main(void){
 assert(category_matches(0,"Original","PlantCactus")&&!category_matches(1,"Original","PlantCactus"));
 assert(category_matches(0,"Original","PlantPuffShroom")&&!category_matches(1,"Original","PlantPuffShroom"));
 mode=0;rebuild_category();assert(!tab_count&&!visible_count&&tab_slot[5]<0);
 assert(!category_sidebar_visible());mode=1;category=3;rebuild_category();assert(category==0&&visible_count==2&&tab_count==1&&tab_slot[0]==0&&tab_slot[1]<0&&tab_slot[2]<0&&tab_slot[3]<0&&tab_slot[5]<0);
 assert(!category_sidebar_visible());cycle_category(1);assert(category==0);cycle_category(-1);assert(category==0);
 mode=2;rebuild_category();assert(tab_count==2&&tab_slot[0]==0&&tab_slot[1]==1);cycle_category(1);assert(category==1);cycle_category(1);assert(category==0);
 mode=3;imit_owned=1;rebuild_category();assert(tab_count==4&&tab_slot[0]==0&&tab_slot[1]==1&&tab_slot[2]==2&&tab_slot[3]<0&&tab_slot[5]==5);assert(tab_center(5)==SORT_SLOT_CY[5]);assert(category_sidebar_visible());
 mode=1;imit_owned=0;level.name="Level2_14";category=0;rebuild_category();assert(tab_slot[2]<0&&!category_sidebar_visible());
 mode=3;rebuild_category();assert(tab_slot[2]==2&&category_sidebar_visible());category=2;rebuild_category();assert(visible_count==1&&!strcmp(TD_PLANTS[visible[0]].saveName,"PlantGloompult"));
 int found=0;for(unsigned i=0;i<sizeof(LEVEL_SEEDBANK_META)/sizeof(LEVEL_SEEDBANK_META[0]);i++){const LevelSeedBankMeta*m=&LEVEL_SEEDBANK_META[i];if(!strcmp(m->level,"Dave3_02")){assert(m->count==1&&!strcmp(m->cards[0],"PlantCactus"));found=1;}}assert(found);
 assert(sizeof(dave_original_seed_lines)/sizeof(dave_original_seed_lines[0])==5);
 assert(!strcmp(dave_original_seed_lines[0],"我捡到了一包来自特殊时空的种子。"));
 puts("PASS intact fixed-slot sidebar, hybrid-only hidden, nonempty tabs, input cycling, imitater visibility, hybrid cactus/puff, 3-2 mandatory metadata and dialogue text");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'picker.c'),str(R/'native/src/gameplay/plant_behavior.c'),'-Wl,--gc-sections','-lm','-o',str(d/'picker')],check=True);subprocess.run([str(d/'picker')],check=True)
 (d/'award.c').write_text('''#include <assert.h>
#include "scene_award.c"
App app;static TowerDefenseLevelConfig level={.name="Dave3_09"};
const TowerDefenseLevelConfig *app_level(void){return &level;}
int main(void){strcpy(app.award_plant,"PlantSunFlower");assert(!strcmp(description(),"你解锁了所有原版植物。"));level.name="Level1_1";assert(strcmp(description(),"你解锁了所有原版植物。"));puts("PASS sunflower token uses special description only for original-bundle reward");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'award.c'),'-Wl,--gc-sections','-lm','-o',str(d/'award')],check=True);subprocess.run([str(d/'award')],check=True)
