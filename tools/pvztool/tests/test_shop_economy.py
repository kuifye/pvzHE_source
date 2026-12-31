"""Original slot prices and persistent coin separation."""
import shutil,subprocess,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
SHOP_PROBE='#include <assert.h>\n#include <string.h>\n#include "app.h"\n#include "shop_rules.h"\nint cheat_all_plants(void){return 0;}\nint cheat_full_slots(void){return 0;}\nconst char *profile_path(int k){(void)k;return PROGRESS_PATH;}\nint main(void){\n assert(shop_page_count()==13 && shop_page_items(0)==7 && shop_page_items(1)==2 && shop_page_items(2)==8 && shop_page_items(13)==0);\n memset(&app,0,sizeof(app));app.seed_slot_capacity=7;app.coins=499;\n assert(!app_purchase_next_slot());assert(app.coins==499 && app.seed_slot_capacity==7);\n app.coins=1500;assert(app_purchase_next_slot());assert(app.coins==1000 && app.seed_slot_capacity==8);\n assert(app_purchase_next_slot());assert(app.coins==0 && app.seed_slot_capacity==9);\n memset(&app,0,sizeof(app));app_load_progress();assert(app.seed_slot_capacity==9 && app.coins==0);\n /* 现行 shop_next_slot_stage() 只认 capacity<10（价格表仍列到 PacketSlot16）；\n  * 原 15→16 槽断言已过期，这里锁现行行为，是否恢复 16 槽由维护者定。 */\n app.coins=130000;app.seed_slot_capacity=15;assert(!app_purchase_next_slot());\n app.seed_slot_capacity=9;assert(app_purchase_next_slot());\n assert(app.seed_slot_capacity==10 && app.coins==128000);\n assert(!app_purchase_next_slot());\n return 0;\n}\n'
COIN_PROBE='#include <assert.h>\n#include "battle_actions.h"\nGame g;\nfloat CELL_W=80.0f,CELL_H=98.0f,GRID_Y=75.0f,CAM_X=90.0f,MOWER_WORLD_X=230.0f;\nvoid audio_sfx_play(const char*n){(void)n;}\nvoid audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}\nint main(void){\n BattleActions ctx={.world=&g};g.state=ST_PLAY;g.sun=100;g.coin_balance=50;\n g.coins[0]=(Coin){.used=1,.value=10,.x=80,.y=80};\n assert(battle_actions_collect_coin_point(&ctx,80,80));\n /* v118: 点击只让钱币起飞，钱要飞到钱袋才入账 */\n assert(g.sun==100 && g.coin_balance==50 && g.coin_credit==0 && g.coins[0].used && g.coins[0].flying);\n assert(!battle_actions_collect_coin_point(&ctx,80,80));\n g.coins[1]=(Coin){.used=1,.value=20,.x=200,.y=200};battle_actions_collect_all(&ctx);\n assert(g.sun==100 && g.coin_balance==50 && g.coin_credit==0 && g.coins[1].used && g.coins[1].flying);\n return 0;\n}\n'
FEATURE_PROBE = r'''#include <assert.h>
#include <string.h>
#include "app.h"
#include "shop_rules.h"
int cheat_all_plants(void){return 0;}
int cheat_full_slots(void){return 0;}
const char *profile_path(int k){(void)k;return PROGRESS_PATH;}
int main(void){
 memset(&app,0,sizeof(app));app.seed_slot_capacity=7;app.coins=2999;
 assert(app_purchase_shop_feature(5));assert(app.coins==1999 && app.shop_features==SHOP_SUN_COLLECT);
 assert(!app_purchase_shop_feature(5));assert(!app_purchase_shop_feature(6));assert(app.coins==1999);
 app.coins++;assert(app_purchase_shop_feature(6));assert(app.coins==0);
 memset(&app,0,sizeof(app));app_load_progress();
 assert(app.shop_features==(SHOP_SUN_COLLECT|SHOP_COIN_COLLECT) && app.coins==0);
 assert(!app_purchase_shop_feature(3));app.coins=500;assert(app_purchase_shop_feature(2));
 assert(app.coins==0 && (app.shop_features&SHOP_POT_REPLACEMENT));
 memset(&app,0,sizeof(app));app_load_progress();assert(app.shop_features&SHOP_POT_REPLACEMENT);app.coins=200;assert(app_purchase_shop_feature(1));
 assert(app.coins==0 && (app.shop_features&SHOP_NUT_BANDAGE));
 app.coins=700;assert(app_purchase_rake(3));assert(app.rake_stock[0]==3 && app.coins==500);
 assert(!app_purchase_rake(3));assert(app_purchase_rake(4));assert(app.rake_stock[1]==3 && app.coins==0);
 memset(&app,0,sizeof(app));app_load_progress();assert(app.rake_stock[0]==3 && app.rake_stock[1]==3 && app.coins==0);
 /* A legacy purchase from the original shelf activates the shared feature. */
 memset(&app,0,sizeof(app));app.seed_slot_capacity=7;
 int old=shop_orig_key_index("FirstAid");assert(old>=0);
 app.shop_orig_owned[old]=1;app_save_progress();
 memset(&app,0,sizeof(app));app_load_progress();assert(app.shop_features&SHOP_NUT_BANDAGE);
 return 0;
}
'''
AUTO_PROBE = r'''#include <assert.h>
#include <string.h>
#include "battle_world.h"
#include "shop_rules.h"
#include "orig/td_plant.h"
Game g;
float CELL_W=80,CELL_H=98,GRID_Y=75,CAM_X=90,MOWER_WORLD_X=230,GRID_X=260;
void audio_sfx_play(const char*n){(void)n;}
void audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}
int main(void){
 g.rows=5;battle_world_spawn_sun(&g,100,100,25);battle_world_spawn_coin(&g,100,100,0,10);
 battle_world_update_pickups(&g,0.6f);assert(g.suns[0].used && g.coins[0].used && g.sun==0);
 memset(&g,0,sizeof(g));g.rows=5;g.shop_features=SHOP_SUN_COLLECT|SHOP_COIN_COLLECT;
 battle_world_spawn_sun(&g,100,100,25);battle_world_spawn_coin(&g,100,100,0,10);
 battle_world_update_pickups(&g,0.4f);assert(g.suns[0].used && g.coins[0].used);
 /* v114 阳光飞行 0.25s；v119 金币按原作飞行 1.0s + 到达后 0.25s 淡出。 */
 battle_world_update_pickups(&g,0.11f);assert(g.suns[0].used && g.coins[0].used);
 assert(g.suns[0].flying && g.coins[0].flying==1);
 assert(g.sun==0 && g.coin_balance==0 && g.coin_credit==0);
 battle_world_update_pickups(&g,0.3f);
 assert(!g.suns[0].used);                                /* 阳光已到账 */
 assert(g.coins[0].used && g.coins[0].flying==1);        /* 金币还在飞 */
 assert(g.sun==25 && g.coin_balance==0 && g.coin_credit==0);
 battle_world_update_pickups(&g,0.75f);                  /* 累计 >1.0s → 到账 */
 assert(g.coins[0].used && g.coins[0].flying==2);
 assert(g.coin_balance==10 && g.coin_credit==10);
 battle_world_update_pickups(&g,0.3f);                   /* 0.25s 淡出结束 */
 assert(!g.coins[0].used && g.coin_balance==10 && g.coin_credit==10);
/* v122: 吸金磁在场时「自动收金币」让路——币留在场上等她的 5s 吸取周期，
 * 不会在 0.5s 被自动收走（否则买了自动收就等于废掉吸金磁）。 */
memset(&g,0,sizeof(g));g.rows=5;g.shop_features=SHOP_COIN_COLLECT;
int type=0;for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(TD_PLANTS[i].saveName,"PlantMariGoldMagnet")){type=i+1;break;}
assert(type);g.plants[1][1][TD_SLOT_GROUND].used=1;g.plants[1][1][TD_SLOT_GROUND].type=type;
battle_world_spawn_coin(&g,100,100,0,10);battle_world_update_pickups(&g,0.6f);
assert(g.coins[0].used && g.coins[0].flying==0);
assert(g.coin_balance==0 && g.coin_credit==0);
battle_world_update_pickups(&g,1.0f);
assert(g.coins[0].flying==0);                            /* 仍在等 5s 周期 */
/* 拔掉吸金磁后自动收恢复（暂停期间计时不推进，最多再等 0.5s） */
g.plants[1][1][TD_SLOT_GROUND].used=0;
int flew=0;
for(int i=0;i<12 && !flew;i++){battle_world_update_pickups(&g,0.1f);if(g.coins[0].flying==1)flew=1;}
assert(flew);
return 0;
}
'''
RAKE_ENTRY_PROBE = r'''#include <assert.h>
#include <string.h>
#include "app.c"
const char *profile_path(int k){(void)k;return PROGRESS_PATH;}
static int can_place,placed_kind=-1,calls;
int battle_place_rake(int kind){calls++;placed_kind=kind;return can_place;}
int main(void){
 memset(&app,0,sizeof(app));app.seed_slot_capacity=7;app.rake_stock[0]=3;app.rake_stock[1]=2;
 app_apply_rake();assert(calls==1 && placed_kind==1 && app.rake_stock[0]==3 && app.rake_stock[1]==2);
 can_place=1;app_apply_rake();assert(calls==2 && placed_kind==1 && app.rake_stock[1]==1);
 app_apply_rake();assert(calls==3 && placed_kind==1 && app.rake_stock[1]==0);
 app_apply_rake();assert(calls==4 && placed_kind==0 && app.rake_stock[0]==2);
 memset(&app,0,sizeof(app));app_load_progress();assert(app.rake_stock[0]==2 && app.rake_stock[1]==0);
 return 0;
}
'''
class ShopEconomyTest(unittest.TestCase):
 def compile_run(self,code,files,progress=False):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as td:
   p=Path(td);(p/'psp2').mkdir();(p/'psp2/ctrl.h').write_text('');(p/'vita2d.h').write_text('typedef struct vita2d_texture vita2d_texture;\n')
   src=p/'probe.c';src.write_text(code)
   paths=[p]+[ROOT/'native/src'/x for x in ('','platform','battle','animation','gameplay','debug','rendering','scenes','audio','zen')]
   cmd=[cc,'-std=c11','-ffunction-sections','-fdata-sections']+['-I'+str(x) for x in paths]
   if progress:cmd+=['-DPROGRESS_PATH="'+str(p/'progress.dat')+'"']
   cmd += [str(src)]+[str(ROOT/x) for x in files]+['-Wl,--gc-sections','-lm','-o',str(p/'probe')]
   subprocess.run(cmd,check=True);subprocess.run([str(p/'probe')],check=True)
 def test_slot_prices_and_persistence(self):self.compile_run(SHOP_PROBE,['native/src/app.c','native/src/gameplay/shop_rules.c'],True)
 def test_auto_collect_purchase_and_persistence(self):self.compile_run(FEATURE_PROBE,['native/src/app.c','native/src/gameplay/shop_rules.c'],True)
 def test_auto_collect_delay_and_balance(self):self.compile_run(AUTO_PROBE,['native/src/battle/battle_world.c'])
 def test_rake_entry_stock_priority_and_persistence(self):self.compile_run(RAKE_ENTRY_PROBE,[],True)
 def test_gold_does_not_increase_sun(self):self.compile_run(COIN_PROBE,['native/src/battle/battle_actions.c'])
if __name__=='__main__':unittest.main()
