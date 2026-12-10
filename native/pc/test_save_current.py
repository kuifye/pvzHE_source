from pathlib import Path
import tempfile,subprocess
r=Path(__file__).resolve().parents[2];s=(r/'native/src/app.c').read_text()
a=s.index('/* Current progress schema:');z=s.index('/* Transaction uses',a);part=s[a:z]
a=s.index('static int progress_record_valid');z=s.index('void app_remember_cards(',a);part+=s[a:z]
a=s.index('typedef struct {int counts[3]');z=s.index('void app_save_card_group(',a);part+=s[a:z]
text=(r/'native/src/app.c').read_text();start=text.index('static const char *app_completion_key(');begin=text.index('{',start);depth=1;end=begin+1
while depth:
 depth+=(text[end]=='{')-(text[end]=='}');end+=1
part+=text[start:end]+'\n'
for name in ['app_level_completed','app_shop_unlocked','app_shovel_unlocked']:
 text=(r/'native/src/app.c').read_text();start=text.index('int '+name+'(');begin=text.index('{',start);depth=1;end=begin+1
 while depth:
  depth+=(text[end]=='{')-(text[end]=='}');end+=1
 part+=text[start:end]+'\n'
code=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "orig/td_level_order.h"
#include "orig/td_survival_levels.h"
#include "save_record.h"
static int battle_perf_active(void){return 0;}
App app;static char paths[2][512];
const char *profile_path(int kind){return paths[kind];}
BODY
int main(int argc,char **argv){
 assert(argc==2);snprintf(paths[0],512,"%s/progress.dat",argv[1]);snprintf(paths[1],512,"%s/cards.dat",argv[1]);
 app_progress_retry_tick(0);
 app_load_progress();assert(app.coins==0 && app.seed_slot_capacity==7 && app.completed_count==0);
 app.max_unlocked=5;app.adventure_clear_count=3;app.coins=12345;app.seed_slot_capacity=10;app.previous_count=16;app.completed_count=300;
 for(int i=0;i<300;i++)snprintf(app.completed_levels[i],APP_LEVEL_NAME_SIZE,"Level_%d",i);
 for(int i=0;i<16;i++)snprintf(app.previous_cards[i],64,"Plant_%d",i);
 app.shop_features=31;app.shop_custom_owned[63]=1;app.shop_packet_owned[63]=1;app.shop_orig_owned[39]=3;app.rake_stock[1]=2;app.chocolate=12;app.shop_marigold_day[2]=100;
 app_save_progress();memset(&app,0,sizeof(app));app_load_progress();
 assert(app.max_unlocked==5 && app.adventure_clear_count==3 && app.coins==12345 && app.seed_slot_capacity==10 && app.completed_count==300 && !strcmp(app.completed_levels[299],"Level_299") && app.previous_count==16 && !strcmp(app.previous_cards[15],"Plant_15"));
 assert(app.shop_features==31 && app.shop_custom_owned[63] && app.shop_packet_owned[63] && app.shop_orig_owned[39]==3 && app.rake_stock[1]==2 && app.chocolate==12 && app.shop_marigold_day[2]==100);
 app.coins=999;app_save_progress();FILE *f=fopen(paths[0],"wb");fputs("partial",f);fclose(f);
 app_load_progress();assert(app.coins==12345 && app.completed_count==300);
 app.coins=777;app_save_progress();app_load_progress();assert(app.coins==777);
 char backup[540];snprintf(backup,sizeof(backup),"%s.bak",paths[0]);remove(backup);
 f=fopen(paths[0],"r+b");assert(f);uint32_t future=2;fseek(f,4,SEEK_SET);fwrite(&future,4,1,f);fclose(f);
 app_load_progress();assert(app.coins==0 && app.max_unlocked==0 && app.completed_count==0);
 ProgressRecord legacy;app_progress_snapshot(&legacy);
 legacy.order_version=4;legacy.max_unlocked=TD_ORDER_V4_REMOVED[0];legacy.coins=222;
 legacy.completed_count=1;strcpy(legacy.completed_levels[0],"Level2_8");
 assert(save_record_write(paths[0],PROGRESS_MAGIC,&legacy,sizeof(legacy)));
 app_load_progress();assert(app.coins==222 && app_level_completed("Level2_8"));
 assert(!strcmp(TD_MAIN_ORDER[app.max_unlocked],"Level2_9"));
 legacy.max_unlocked=TD_MAIN_ORDER_COUNT-TD_ORDER_V7_APPENDED_COUNT+TD_ORDER_V4_REMOVED_COUNT+TD_ORDER_V5_REMOVED_COUNT-1;
 assert(save_record_write(paths[0],PROGRESS_MAGIC,&legacy,sizeof(legacy)));
 app_load_progress();assert(app.max_unlocked==TD_MAIN_ORDER_COUNT-TD_ORDER_V7_APPENDED_COUNT-1);
 legacy.order_version=5;legacy.max_unlocked=TD_ORDER_V5_REMOVED[0];
 legacy.completed_count=1;strcpy(legacy.completed_levels[0],"Dave6_23");
 assert(save_record_write(paths[0],PROGRESS_MAGIC,&legacy,sizeof(legacy)));
 app_load_progress();assert(app_level_completed("Dave6_23"));
 assert(!strcmp(TD_MAIN_ORDER[app.max_unlocked],"Dave6_24"));
 legacy.max_unlocked=TD_MAIN_ORDER_COUNT-TD_ORDER_V7_APPENDED_COUNT+TD_ORDER_V5_REMOVED_COUNT-1;
 assert(save_record_write(paths[0],PROGRESS_MAGIC,&legacy,sizeof(legacy)));
 app_load_progress();assert(app.max_unlocked==TD_MAIN_ORDER_COUNT-TD_ORDER_V7_APPENDED_COUNT-1);
 legacy.order_version=8;legacy.max_unlocked=TD_MAIN_ORDER_COUNT-1;legacy.adventure_clear_count=0;
 legacy.completed_count=1;strcpy(legacy.completed_levels[0],"Level10_20");
 assert(save_record_write(paths[0],PROGRESS_MAGIC,&legacy,sizeof(legacy)));
 app_load_progress();assert(app.adventure_clear_count==1);
 CardGroupRecord cards;memset(&cards,0,sizeof(cards));cards.counts[2]=16;strcpy(cards.cards[2][15],"Plant_Last");assert(save_record_write(paths[1],0x33504743u,&cards,sizeof(cards)));
 app_read_card_groups();assert(app.card_group_count[2]==16 && !strcmp(app.card_groups[2][15],"Plant_Last"));
 app.max_unlocked=999;assert(!app_shop_unlocked() && !app_shovel_unlocked());
 app.completed_count=2;strcpy(app.completed_levels[0],"SeenDaveShop");strcpy(app.completed_levels[1],"Level1_4");assert(app_shop_unlocked() && app_shovel_unlocked());
 puts("PASS explicit unlock gates; current progress roundtrip, complete win list, full card groups, shop inventory, checksum recovery, unknown version rejection");
}
'''.replace('BODY',part)
with tempfile.TemporaryDirectory(prefix='pvz-save-test-') as td:
 p=Path(td);(p/'test.c').write_text(code);subprocess.run(['gcc','-std=gnu11','-Wall','-Wextra','-Werror','-I'+str(r/'native/src'),str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test'),td],check=True)
