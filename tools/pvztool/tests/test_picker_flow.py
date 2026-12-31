"""Exercise picker state changes and mandatory-card gate on the host."""
import shutil, subprocess, tempfile, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
class PickerFlowTest(unittest.TestCase):
 def test_picker_transitions(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as tmp:
   d=Path(tmp);(d/'psp2').mkdir()
   buttons=['CIRCLE','CROSS','SELECT','START','SQUARE','TRIANGLE','LTRIGGER','RTRIGGER','L2','R2','LEFT','RIGHT','UP','DOWN']
   (d/'psp2/ctrl.h').write_text('\n'.join('#define SCE_CTRL_%s (1u<<%d)'%(n,i) for i,n in enumerate(buttons)))
   (d/'vita2d.h').write_text('#define RGBA8(r,g,b,a) 0u\ntypedef struct vita2d_texture vita2d_texture;\nvita2d_texture *vita2d_load_PNG_file(const char*);\nint vita2d_texture_get_width(const vita2d_texture*);\nint vita2d_texture_get_height(const vita2d_texture*);\nvoid vita2d_draw_texture_scale();\nvoid vita2d_draw_texture_part_scale();\nvoid vita2d_draw_rectangle();\n')
   src=d/'probe.c';src.write_text(r'''#include <assert.h>
#include <string.h>
#include "scenes/scene_pick.c"
App app; InputState inp;
static TowerDefenseLevelConfig level;
static int cap=7, cheat=0, transitions=0;
static const char *extra;
const TowerDefenseLevelConfig *app_level(void){return &level;}
int app_seed_capacity(void){return cap;}
int cheat_all_plants(void){return cheat;}
int app_plant_unlocked(const char *name){return cheat || (extra && !strcmp(extra,name));}
int input_repeat(unsigned int mask){(void)mask;return 0;}
void app_goto(int scene){(void)scene;transitions++;}
void app_remember_cards(void){}
void app_restore_cards(void){}
void app_save_card_group(int n){(void)n;}
void app_load_card_group(int n){(void)n;}
int ui_hit_rect(int x,int y,float a,float b,float c,float d){return x>=a&&x<a+c&&y>=b&&y<b+d;}
int main(void){
 /* Source tweens start and end at the markers, with distinct easing curves. */
 assert(camera_ease(0,4)==0 && camera_ease(1,4)==1);
 assert(camera_ease(.25f,4)==.125f && camera_ease(.25f,3)==.03125f);
 assert(camera_ease(0,1)==0 && camera_ease(1,1)==1);
 assert(category_matches(1,"Original","PlantPeaShooter") && category_matches(0,"White") && category_matches(2,"Gold"));
 assert(category_matches(3,"Diamond") && category_matches(3,"Colour") && category_matches(3,"Star"));
 assert(!category_matches(3,"White") && !category_matches(1,"Gold"));
 /* v98/v98b：侧栏顺序是 杂交(0)/原版(1)；原版页只收狭义 49 株，
    GeneralPlant 里标 Original 的杂交植物归「杂交」页。 */
 assert(!category_matches(1,"Original","PlantFireTallnut") && category_matches(0,"Original","PlantFireTallnut"));
 assert(category_matches(1,"Original","PlantWallnutBowling"));
 {int n0=0,n1=0;for(unsigned i=0;i<sizeof(PACKET_CATEGORY_ENTRIES)/sizeof(PACKET_CATEGORY_ENTRIES[0]);i++){const PacketCategoryEntry *e=&PACKET_CATEGORY_ENTRIES[i];if(strcmp(e->bank,"GeneralPlant"))continue;if(category_matches(0,e->category,e->name))n0++;if(category_matches(1,e->category,e->name))n1++;}
  assert(n1==49 && n0==218);}
 level.name="Level1_1";level.packetBankType="GeneralPlant";
 /* An unlocked card absent from the port must prevent automatic skipping. */
 for(unsigned i=0;i<sizeof(PACKET_CATEGORY_ENTRIES)/sizeof(PACKET_CATEGORY_ENTRIES[0]);i++){
  const PacketCategoryEntry *e=&PACKET_CATEGORY_ENTRIES[i];int found=0;
  if(strcmp(e->bank,"GeneralPlant"))continue;
  for(int j=0;j<TD_PLANT_COUNT;j++)if(!strcmp(e->name,TD_PLANTS[j].saveName))found=1;
  if(!found){extra=e->name;break;}
 }
 assert(extra);missing_locked=0;preset_ready=0;setup_auto_choose();assert(!preset_ready);extra=0;
 phase=4;phase_time=0;last_unlock_cheat=0;last_capacity=7;cheat=1;
 pick_update(0);assert(phase==2 && !preset_ready && !transitions);
 level.name="Level1_11";cap=0;setup_locked_cards();assert(missing_locked>0);
 cap=7;app.picked_count=1;inp.pressed=SCE_CTRL_START;
 pick_update(0);assert(phase==2 && !transitions);
 inp.pressed=0;inp.tap=1;inp.tap_x=400;inp.tap_y=500;
 pick_update(0);assert(phase==2 && !transitions);
 /* Filtering retains later eligible cards, deduplicates and reserves locked cards. */
 level.name="Level1_1";cheat=1;cap=2;locked_count=1;missing_locked=0;
 int a=0,b=0,c=0;for(int t=1;t<=TD_PLANT_COUNT;t++)if(available_in_bank(t)){
  if(!a)a=t;else if(!b)b=t;else if(!c){c=t;break;}
 }
 assert(a && b && c);locked_cards[0]=a;
 app.picked_count=5;app.picked[0]=TD_PLANT_COUNT+1;app.picked[1]=b;
 app.picked[2]=b;app.picked[3]=a;app.picked[4]=c;
 filter_available();assert(app.picked_count==2 && app.picked[0]==a && app.picked[1]==b);
 inp.tap=0;missing_locked=0;inp.pressed=0;pick_update(.25f);inp.pressed=SCE_CTRL_START;
 pick_update(0);assert(phase==3 && !transitions);
 /* Camera reaches the right edge and opens the picker without moving back. */
 inp.pressed=0;phase=0;phase_time=0;preset_ready=0;last_unlock_cheat=cheat;last_capacity=cap;
 pick_update(1.5f);assert(phase==2 && entry_return_from==ENTRY_RIGHT_OFFSET);
 /* Opening panel ignores input until the source animation has completed. */
 inp.pressed=SCE_CTRL_START;pick_update(0);assert(phase==2);inp.pressed=0;pick_update(.25f);
 /* The chosen cards remain centered and touching them removes only unlocked cards. */
 for(int slots=7;slots<=16;slots++) {
  float left=pick_slot_x(slots,0),right=pick_slot_x(slots,slots-1)+38.0f;
  float bar_left=78.0f,bar_right=bar_left+pick_bar_width(slots);
  assert(fabsf((left+right)-(bar_left+bar_right))<.01f);
 }
 cap=2;last_capacity=2;locked_count=1;locked_cards[0]=a;
 app.picked_count=2;app.picked[0]=a;app.picked[1]=b;
 inp.tap=1;inp.tap_x=(int)pick_slot_x(cap,0)+2;inp.tap_y=20;
 pick_update(0);assert(app.picked_count==2 && app.picked[0]==a);
 inp.tap_x=(int)pick_slot_x(cap,1)+2;pick_update(0);
 assert(app.picked_count==1 && app.picked[0]==a);inp.tap=0;
 /* Empty tab does nothing; imitation displays a notice without selecting a fake card. */
 category=1;inp.tap=1;inp.tap_x=560;inp.tap_y=103+4*69+5;pick_update(0);assert(category==1);
 inp.tap_y=103+5*69+5;pick_update(0);assert(imitater_notice>0 && category==1 && app.picked_count==1);inp.tap=0;
 /* Pagination is 11 by 6 and both touch arrows change pages. */
 assert(PAGE_SIZE==66);visible_count=67;page=0;inp.tap=1;inp.tap_x=115;inp.tap_y=110;
 pick_update(0);assert(page==1);inp.tap_x=42;pick_update(0);assert(page==0);inp.tap=0;
 /* Viewing the lawn must preserve the selection and prevent placement input. */
 app.picked_count=1;app.picked[0]=a;inp.tap=1;inp.tap_x=50;inp.tap_y=500;
 pick_update(0);assert(view==1 && app.picked_count==1);inp.tap=0;
 pick_update(1.5f);assert(view==2 && phase==2);
 inp.pressed=SCE_CTRL_CIRCLE;pick_update(0);assert(view==3 && !transitions);inp.pressed=0;
 pick_update(1.5f);assert(view==0 && app.picked_count==1 && app.picked[0]==a);
 pick_update(.25f);
 app.picked_count=1;missing_locked=0;inp.pressed=SCE_CTRL_START;
 pick_update(0);assert(phase==3);inp.pressed=0;
 pick_update(.5f);assert(phase==5);pick_update(1.5f);assert(phase==4);
 pick_update(1.8f);assert(transitions==0);
 pick_update(.2f);assert(transitions==1);
 /* Fixed decks skip the picker but still travel home after exit delay. */
 transitions=0;phase=0;phase_time=0;preset_ready=1;
 pick_update(1.5f);assert(phase==3 && entry_return_from==ENTRY_RIGHT_OFFSET);
 pick_update(.5f);assert(phase==5);pick_update(1.5f);assert(phase==4);
 return 0;
}
''')
   paths=[d]+[ROOT/'native/src'/x for x in ('','platform','battle','animation','gameplay','debug','rendering','scenes')]
   cmd=[cc,'-std=c11','-ffunction-sections','-fdata-sections']+['-I'+str(x) for x in paths]+[str(src),'-Wl,--gc-sections','-lm','-o',str(d/'probe')]
   subprocess.run(cmd,check=True);subprocess.run([str(d/'probe')],check=True)
if __name__=='__main__':unittest.main()
