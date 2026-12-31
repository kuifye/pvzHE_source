#include <string.h>
#include "shop_rules.h"
#include "orig/td_shop_config.h"
#include "orig/td_shop_original.h"
const ShopStage *shop_stage(int page,int item,int stage) {
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);++i)
  if(SHOP_STAGES[i].page==page && SHOP_STAGES[i].item==item && SHOP_STAGES[i].stage==stage)return &SHOP_STAGES[i];
 return 0;
}
int shop_page_count(void) {
 int pages=0;
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);++i)
  if(SHOP_STAGES[i].page>=pages)pages=SHOP_STAGES[i].page+1;
 return pages;
}
int shop_page_items(int page) {
 int count=0;
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);++i)
  if(SHOP_STAGES[i].page==page && SHOP_STAGES[i].item>=count)count=SHOP_STAGES[i].item+1;
 return count;
}
const ShopStage *shop_next_slot_stage(int capacity) {
 /* v384（用户）：扩展上限从 10 提到 11 格（多出 PacketSlot11 这一档）。 */
 if(capacity<7 || capacity>=11)return 0;
 const ShopStage *s=shop_stage(0,0,capacity-7);
 return s && !strcmp(s->currency,"Coin") ? s : 0;
}
int shop_buy_slot(int *capacity,int64_t *coins) {
 if(!capacity || !coins)return 0;
 const ShopStage *s=shop_next_slot_stage(*capacity);
 if(!s || s->cost<0 || *coins<s->cost || s->quantity!=1)return 0;
 *coins-=s->cost;*capacity+=1;return 1;
}
int shop_buy_feature(int item,uint32_t *features,int64_t *coins) {
 unsigned bit=item==1?SHOP_NUT_BANDAGE:item==2?SHOP_POT_REPLACEMENT:item==5?SHOP_SUN_COLLECT:item==6?SHOP_COIN_COLLECT:0;
 const ShopStage *s=shop_stage(0,item,0);
 if(!features || !coins || !bit || (*features&bit) || !s || strcmp(s->currency,"Coin") || s->cost<0 || *coins<s->cost)return 0;
 *coins-=s->cost;*features|=bit;return 1;
}
int shop_buy_rake(int item,int stock[2],int64_t *coins) {
 if(!stock || !coins || (item!=3 && item!=4))return 0;
 const ShopStage *s=shop_stage(0,item,0);int index=item-3;
 if(!s || strcmp(s->currency,"Coin") || stock[index]<s->min_owned || stock[index]>=s->max_owned ||
    s->cost<0 || *coins<s->cost || s->quantity!=3)return 0;
 *coins-=s->cost;stock[index]+=s->quantity;return 1;
}

/* ---------------- 原版 4 页货架（数据表见 orig/td_shop_original.h） ----------------
 * 访问器是刻意啰嗦的：那张 static const 表只在 shop_rules.c 里存在一份，
 * 别的 TU 通过这里取值，避免每个文件各拷一份表。 */
static const ShopOrigItem *orig_at(int page,int slot) {
 if(page<0 || page>=SHOP_ORIG_PAGES || slot<0 || slot>=SHOP_ORIG_PER_PAGE)return 0;
 for(int i=0;i<SHOP_ORIG_COUNT;++i)
  if(SHOP_ORIG_ITEMS[i].page==page && SHOP_ORIG_ITEMS[i].slot==slot)return &SHOP_ORIG_ITEMS[i];
 return 0;
}
int shop_orig_index(int page,int slot) {
 const ShopOrigItem *it=orig_at(page,slot);
 return it?(int)(it-SHOP_ORIG_ITEMS):-1;
}
const char *shop_orig_key(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it?it->key:"";}
const char *shop_orig_name(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it?it->name:"";}
const char *shop_orig_plant(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it?it->plant:"";}
int shop_orig_icon(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it?it->icon:-1;}
int shop_orig_cost(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it?it->cost:0;}
int shop_orig_max_owned(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it?it->max_owned:0;}
int shop_orig_per_buy(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it?it->per_buy:0;}
int shop_orig_is_slot(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it && it->kind==SHOP_ORIG_SLOT;}
int shop_orig_is_origslot(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it && it->kind==SHOP_ORIG_ORIGSLOT;}
/* v389（用户）：底座卡槽（只收花盆/莲叶/盛水陶盆家族，3000 金币一份）。 */
int shop_orig_is_baseslot(int page,int slot){const ShopOrigItem *it=orig_at(page,slot);return it && it->kind==SHOP_ORIG_BASESLOT;}
int shop_orig_page_items(int page) {
 int count=0;
 for(int i=0;i<SHOP_ORIG_COUNT;++i)
  if(SHOP_ORIG_ITEMS[i].page==page && SHOP_ORIG_ITEMS[i].slot+1>count)count=SHOP_ORIG_ITEMS[i].slot+1;
 return count;
}
int shop_orig_key_index(const char *key) {
 if(!key || !key[0])return -1;
 for(int i=0;i<SHOP_ORIG_COUNT;++i)
  if(!strcmp(SHOP_ORIG_ITEMS[i].key,key))return i;
 return -1;
}
int shop_orig_max_owned_key(const char *key) {
 int idx = shop_orig_key_index(key);
 if (idx < 0) return 0;
 return SHOP_ORIG_ITEMS[idx].max_owned;
}
int shop_orig_is_potted_marigold(int page,int slot) {
 const ShopOrigItem *it=orig_at(page,slot);
 return it && !strncmp(it->key,"PottedMarigold",14);
}
int shop_orig_plant_index(const char *plant) {
 if(!plant || !plant[0])return -1;
 for(int i=0;i<SHOP_ORIG_COUNT;++i)
  if(SHOP_ORIG_ITEMS[i].kind==SHOP_ORIG_PLANT && SHOP_ORIG_ITEMS[i].plant[0] &&
     !strcmp(SHOP_ORIG_ITEMS[i].plant,plant))return i;
 return -1;
}
int shop_buy_orig(int index,int *owned,int64_t *coins) {
 if(!owned || !coins || index<0 || index>=SHOP_ORIG_COUNT)return 0;
 const ShopOrigItem *it=&SHOP_ORIG_ITEMS[index];
 if(it->cost<0 || it->per_buy<1 || it->max_owned<1)return 0;
 if(owned[index]+it->per_buy>it->max_owned)return 0;
 if(*coins<it->cost)return 0;
 *coins-=it->cost;owned[index]+=it->per_buy;return 1;
}

/* ---------------- 杂交版 Packet 货架（买断制植物卡） ----------------
 * 遍历 SHOP_STAGES 收集 kind=="Packet" 的货位，出现顺序即下标。
 * 购买是买断制（owned 只会从 0 变 1），不像原版货架那样记 / 上限次数。 */
static const ShopStage *packet_at(int index) {
 if(index<0)return 0;
 int n=0;
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);++i) {
  if(strcmp(SHOP_STAGES[i].kind,"Packet"))continue;
  if(n==index)return &SHOP_STAGES[i];
  ++n;
 }
 return 0;
}
int shop_packet_count(void) {
 int n=0;
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);++i)
  if(!strcmp(SHOP_STAGES[i].kind,"Packet"))++n;
 return n;
}
int shop_packet_plant_index(const char *plant) {
 if(!plant || !plant[0])return -1;
 for(int i=0;i<shop_packet_count();++i) {
  const ShopStage *s=packet_at(i);
  if(s && s->key && !strcmp(s->key,plant))return i;
 }
 return -1;
}
const char *shop_packet_plant_at(int index) {
 const ShopStage *s=packet_at(index);
 return s && s->key ? s->key : "";
}
int shop_packet_cost_at(int index) {
 const ShopStage *s=packet_at(index);
 return s ? s->cost : -1;
}
int shop_packet_index_of(int page,int item) {
 for(int i=0;i<shop_packet_count();++i) {
  const ShopStage *s=packet_at(i);
  if(s && s->page==page && s->item==item)return i;
 }
 return -1;
}
int shop_packet_is_owned(const unsigned char *owned,const char *plant) {
 int index=shop_packet_plant_index(plant);
 return owned && index>=0 && index<SHOP_PACKET_MAX && owned[index];
}
int shop_buy_packet(int index,unsigned char *owned,int64_t *coins) {
 const ShopStage *s=packet_at(index);
 if(!s || !owned || !coins || index<0 || index>=SHOP_PACKET_MAX)return 0;
 if(!s->currency || strcmp(s->currency,"Coin") || s->cost<0)return 0;
 if(owned[index])return 0;
 if(*coins<s->cost)return 0;
 *coins-=s->cost;owned[index]=1;return 1;
}

const ShopStage *shop_custom_at(int index) {
 if(index<0)return 0;
 int n=0;
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);++i) {
  if(strcmp(SHOP_STAGES[i].kind,"Custom"))continue;
  if(n++==index)return &SHOP_STAGES[i];
 }
 return 0;
}
int shop_custom_count(void) {
 int n=0;
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);++i)
  if(!strcmp(SHOP_STAGES[i].kind,"Custom"))++n;
 return n;
}
int shop_custom_index_of(int page,int item) {
 int n=0;
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);++i) {
  const ShopStage *s=&SHOP_STAGES[i];
  if(strcmp(s->kind,"Custom"))continue;
  if(s->page==page && s->item==item)return n;
  ++n;
 }
 return -1;
}
int shop_buy_custom(int index,unsigned char *owned,int64_t *coins) {
 const ShopStage *s=shop_custom_at(index);
 if(!s || !owned || !coins || index<0 || index>=SHOP_CUSTOM_MAX)return 0;
 if(!s->currency || strcmp(s->currency,"Coin") || s->cost<0 || owned[index] || *coins<s->cost)return 0;
 *coins-=s->cost;owned[index]=1;return 1;
}

int shop_hybrid_page_hidden(int page){
 if(page==1)return 1;
 int count=shop_page_items(page);if(count<=0)return 1;
 for(int i=0;i<count;i++)if(shop_custom_index_of(page,i)<0)return 0;
 return 1;
}
int shop_hybrid_item_hidden(int page,int item,int adventure_done){
 if(page==0 && item==0)return 1; /* One canonical slot-upgrade product on the original shelf. */
 const ShopStage *s=shop_stage(page,item,0);if(!s || !s->key)return 0;
 if(page==0){
  if(!strcmp(s->key,"Pitchfork") || !strcmp(s->key,"PitchforkSun") || !strcmp(s->key,"CoinCollect"))return 1;
  if(!strcmp(s->key,"SunCollect") && !adventure_done)return 1;
 }
 return !strcmp(s->kind,"Packet") &&
        (shop_orig_plant_index(s->key)>=0 || !strcmp(s->key,"PlantHypnoShroomIce"));
}
int shop_plant_card_available(const char *plant){
 if(!plant || !*plant)return 0;
 for(int p=0;p<SHOP_ORIG_PAGES;p++)for(int i=0;i<shop_orig_page_items(p);i++)
  if(!strcmp(shop_orig_plant(p,i),plant) && shop_orig_cost(p,i)>=0 && shop_orig_max_owned(p,i)>0)return 1;
 for(unsigned i=0;i<sizeof(SHOP_STAGES)/sizeof(SHOP_STAGES[0]);i++){
  const ShopStage *s=&SHOP_STAGES[i];
  if(s->stage==0 && !strcmp(s->kind,"Packet") && !strcmp(s->key,plant) &&
     s->cost>=0 && s->max_owned>0 && !shop_hybrid_page_hidden(s->page) &&
     !shop_hybrid_item_hidden(s->page,s->item,1))return 1;
 }
 return 0;
}
