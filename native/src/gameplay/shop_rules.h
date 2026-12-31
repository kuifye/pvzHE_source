#ifndef SHOP_RULES_H
#define SHOP_RULES_H
#include <stdint.h>
typedef struct { int page,item,stage; const char *kind,*key,*texture,*description,*dialogue,*currency; int cost,min_owned,max_owned,quantity; } ShopStage;
enum { SHOP_SUN_COLLECT=1u, SHOP_COIN_COLLECT=2u, SHOP_POT_REPLACEMENT=4u, SHOP_NUT_BANDAGE=8u };
/* 持久记录是否曾买过消耗品；低位功能标志保持不变。 */
#define SHOP_EVER_FERTILIZER (1u << 30)
#define SHOP_EVER_BUGSPRAY   (1u << 31)
const ShopStage *shop_stage(int page,int item,int stage);
int shop_page_count(void);
int shop_hybrid_page_hidden(int page);
int shop_hybrid_item_hidden(int page,int item,int adventure_done);
int shop_plant_card_available(const char *plant);
int shop_page_items(int page);
/* 普通卡槽阶梯：商店按当前格数取下一档，v383 起可买到 11 格（7..11）。 */
const ShopStage *shop_next_slot_stage(int current_capacity);
int shop_buy_slot(int *capacity,int64_t *coins);
int shop_buy_feature(int item,uint32_t *features,int64_t *coins);
int shop_buy_rake(int item,int stock[2],int64_t *coins);

/* ---- 原版 4 页货架 ----
 * 数据表在 orig/td_shop_original.h，只在本模块内可见；外面一律走访问器，
 * 免得那张 static const 表被每个 TU 各拷一份（-Wall 下还会报 unused）。
 * page = 「原版第几页 - 1」（0..3），slot = 货架格（0..7）。 */
int shop_orig_index(int page,int slot);              /* 表下标，-1 = 空格 */
const char *shop_orig_key(int page,int slot);        /* 存档唯一 ID，空格为 "" */
const char *shop_orig_name(int page,int slot);       /* 中文名 */
const char *shop_orig_plant(int page,int slot);      /* 植物表名，非植物为 "" */
int shop_orig_icon(int page,int slot);               /* orig_icons.png 格子，-1 = 用卡面 */
int shop_orig_cost(int page,int slot);               /* 原版金币价 */
int shop_orig_max_owned(int page,int slot);          /* 可购买次数上限（原版售罄条件） */
/* v304：按存档 ID 取上限 —— 战斗内发放消耗品（宝石炸弹掉树肥）时
 * 手里只有 key，没有 page/slot。查不到返回 0。 */
int shop_orig_max_owned_key(const char *key);
int shop_orig_per_buy(int page,int slot);            /* 每次购买增加的数量 */
int shop_orig_is_slot(int page,int slot);            /* 1 = 卡槽升级，走 shop_next_slot_stage 阶梯 */
int shop_orig_is_origslot(int page,int slot);        /* 1 = 原版卡槽（v383，最多两份） */
int shop_orig_is_baseslot(int page,int slot);        /* 1 = 底座卡槽（v389，3000 金币一份） */
int shop_orig_page_items(int page);                  /* 该页货位数量（1..8，0 = 空页） */
int shop_orig_plant_index(const char *plant);        /* 该植物在货架上的下标，-1 = 不在货架上 */
/* v196：这一格是不是盆栽金盏花（买下会真的在温室里种一株，售罄看温室空位）。 */
int shop_orig_is_potted_marigold(int page,int slot);
int shop_orig_key_index(const char *key);            /* 按存档 ID 查下标，-1 = 没有这件货 */
/* 扣钱并把 owned[index] 增加 per_buy；已达上限 / 钱不够 / 下标非法 -> 0。 */
int shop_buy_orig(int index,int *owned,int64_t *coins);

/* ---- 杂交版 Packet 货架（第 9 页起的植物卡，买断制）----
 * kind=="Packet" 的货位 key 直接就是植物表 saveName，不需要额外映射。
 * 它与 kind=="Custom"（植物换装 / 皮肤，走 CustomVisualComponent，不碰属性）
 * 是两回事 —— 只有 Packet 这排才是「买一张植物卡」。
 * 已购状态在 app.shop_packet_owned[]，下标 = Packet 货位在 SHOP_STAGES 里的
 * 出现顺序（与原版货架 shop_orig_owned 同一种耦合：新货只能往后追加）。 */
#define SHOP_PACKET_MAX 64
int shop_packet_count(void);                      /* Packet 货位总数 */
int shop_packet_plant_index(const char *plant);   /* 植物 -> 下标，-1 = 不在货架 */
const char *shop_packet_plant_at(int index);      /* 下标 -> 植物 saveName，越界为 "" */
int shop_packet_cost_at(int index);               /* 下标 -> 金币价，越界为 -1 */
int shop_packet_index_of(int page,int item);      /* 货位 -> 下标，-1 = 不是 Packet 货位 */
int shop_packet_is_owned(const unsigned char *owned,const char *plant);
/* 扣钱并置买断位；已拥有 / 钱不够 / 下标非法 -> 0。 */
int shop_buy_packet(int index,unsigned char *owned,int64_t *coins);

/* 杂交版 Custom 商品：下标遵循货架表中 Custom 商品的顺序。 */
#define SHOP_CUSTOM_MAX 64
int shop_custom_count(void);
int shop_custom_index_of(int page,int item);
const ShopStage *shop_custom_at(int index);
int shop_buy_custom(int index,unsigned char *owned,int64_t *coins);
#endif
