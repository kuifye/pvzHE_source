#include "battle_perf.h"
/* Original GOTY achievement order; permanent, per-player journal. */
#include "achievements.h"
#include "app.h"
#include "profile.h"
#include "audio_sfx.h"
#include "almanac_progress.h"
#include "orig/td_plant.h"
#include "zen/zen_garden.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

const char *const achievement_names[20]={
 "庭院保卫者","诺贝尔豌豆奖","死后更美好","瓷器店","土豆爆破！",
 "爆炸专家","植物收藏家","泳池无豆","滚动的坚果","脚踏实地",
 "僵尸学家","精打细算","阳光灿烂","爆米花派对","早安",
 "无菇之夜","超越坟墓","不朽","智慧参天","胡子模式"};
const char *const achievement_descriptions[20]={
 "完成冒险模式。","获得金向日葵奖章。","我是僵尸无尽完成首轮。",
 "砸罐子无尽完成首轮。","用土豆雷炸死一只僵尸。",
 "一颗樱桃炸弹炸死10只大型僵尸。","通关冒险模式，并买齐商店在售植物卡。",
 "不用任何豌豆类植物通过白天泳池关。","在坚果保龄球中用一颗坚果击杀5只僵尸。",
 "不用投手类植物通过普通屋顶关。","发现雪人僵尸。","单局连续收集30枚钱币，中途没有钱币消失。",
 "单局同时持有8000阳光。","单局用玉米加农炮击杀2只巨人。","白天仅种蘑菇和咖啡豆并通关。",
 "夜晚不种任何蘑菇并通关。","完成20个可正常进入的小游戏。\n不足20个时，完成全部。","通过生存无尽的首轮20波。",
 "将智慧树养到100英尺。","为部分僵尸添加胡子装饰，不影响属性。\n按□或点击底部开关，可随时关闭。"};

typedef struct { uint32_t magic,generation,bits,checksum; } Record;
static uint32_t bits,generation;
static int dirty;
static unsigned batch_depth;
static uint32_t batch_start;
static uint32_t notify;
static int toast=-1;
static float toast_time,retry_time,sync_time;
static uint32_t hash(const Record *r){
 const unsigned char *p=(const unsigned char*)r;uint32_t h=2166136261u;
 for(unsigned i=0;i<12;i++){h^=p[i];h*=16777619u;}return h;
}
static int valid(const Record *r){return r->magic==0x31484341u && r->checksum==hash(r)
 && !(r->bits & ~(0x80000000u|((1u<<20)-1)) );}
static void save(void){
 if(!dirty || generation==UINT32_MAX)return;
 const char *path=profile_path(4);FILE *f=fopen(path,"r+b");
 if(!f)f=fopen(path,"w+b");if(!f)return;
 Record r={0x31484341u,generation+1,bits,0};r.checksum=hash(&r);
 int ok=fseek(f,(long)((r.generation&1u)*sizeof(r)),SEEK_SET)==0
 && fwrite(&r,sizeof(r),1,f)==1 && fflush(f)==0;
 if(fclose(f)!=0)ok=0;
 if(ok){generation=r.generation;dirty=0;}
}
void achievements_load(void){
 batch_depth=0;
 bits=generation=notify=0;dirty=0;toast=-1;toast_time=retry_time=sync_time=0;
 FILE *f=fopen(profile_path(4),"rb");if(!f)return;
 for(int i=0;i<2;i++){Record r={0};if(fread(&r,sizeof(r),1,f)!=1)break;
  if(valid(&r)&&r.generation>=generation){bits=r.bits;generation=r.generation;}}
 fclose(f);
}
int achievements_earned(int id){return id>=0&&id<20&&(bits&(1u<<id))!=0;}
int achievements_count(void){int n=0;for(int i=0;i<20;i++)n+=achievements_earned(i);return n;}
void achievements_batch_begin(void){
 if(!batch_depth++)batch_start=bits;
}
void achievements_batch_end(void){
 if(batch_depth && !--batch_depth && bits!=batch_start)save();
}
void achievements_unlock(int id){
 if(battle_perf_active())return;
 if(id<0||id>=20||achievements_earned(id))return;
 bits|=1u<<id;notify|=1u<<id;dirty=1;
 if(!batch_depth)save();
}
int achievements_mustache(void){return (bits>>31)!=0;}
void achievements_toggle_mustache(void){
 bits^=0x80000000u;dirty=1;if(achievements_mustache())achievements_unlock(ACH_MUSTACHE);save();
}
void achievements_sync(void){
 achievements_batch_begin();
 if(!achievements_earned(ACH_ADVENTURE) && app_silver_sunflower())achievements_unlock(ACH_ADVENTURE);
 if(!achievements_earned(ACH_GOLD) && app_gold_sunflower())achievements_unlock(ACH_GOLD);
 if(zen.tree_height>=100)achievements_unlock(ACH_TREE);
 if(!achievements_earned(ACH_PLANTS) && app_plant_collection_complete())achievements_unlock(ACH_PLANTS);
 if(!achievements_earned(ACH_MINIGAMES)){
  int n=0,total=0;for(int i=0;i<mode_tab_real_count(0);i++){
   const char *k=app_mode_level_key(0,i);if(!k)continue;total++;if(app_level_completed(k))n++;
  }
  if(total>0 && n>=(total<20?total:20))achievements_unlock(ACH_MINIGAMES);
 }
 if(!achievements_earned(ACH_YETI) && almanac_zombie_defeated("ZombieYeti"))achievements_unlock(ACH_YETI);
 achievements_batch_end();
}
void achievements_endless_round(int kind,int cleared){
 if(kind==0 && cleared>=1)achievements_unlock(ACH_IZOMBIE);
 if(kind==1 && cleared>=1)achievements_unlock(ACH_VASE);
}
void achievements_update(float dt){
 if(battle_perf_active())return;
 if((sync_time-=dt)<=0){sync_time=1;achievements_sync();}
 if(dirty&&(retry_time-=dt)<=0){retry_time=2;save();}
 if(toast_time>0)toast_time-=dt;
 if(toast_time<=0&&notify){for(int i=0;i<20;i++)if(notify&(1u<<i)){
  notify&=~(1u<<i);toast=i;toast_time=4;audio_sfx_play("Prize");break;}}
}
/* Scene owns the font/texture drawing; core remains independent of vita2d. */
int achievements_toast(void){return toast_time>0?toast:-1;}
