#include <stdio.h>
#include <string.h>
#include <math.h>
#include "conveyor_rules.h"
#include "orig/td_plant.h"
#include "orig/td_conveyor_config.h"
#include "orig/td_challenge_special.h"   /* 挑战页 16 关传送带 */
#include "orig/td_minigame_special.h"    /* 小游戏 19 关传送带 */
#include "challenge_balance.h"            /* v245：挑战卡池补底座植物 */
#include "plant_sources.h"                /* v317：卡池成员合法性（获取途径 ∪ 底座） */
/* 小游戏 19 关传送带配置由 td_minigame_special.h 提供，
 * 从 pck 的 PacketBank.ConveyorPreset 生成（不再手写复用主线卡组）。 */

/* ---- v211：1-5 卡池改写（维护者 2026-11-11）--------------------------
 * 用户：「这关出的滚动坚果卡能不能改一改，改成原版的那三种？」
 * 杂交版原数据（CONVEYOR_PACKETS_1）是火 / 冰 / 磁三种变体保龄球，
 * 那是杂交版自己的设计；原版 PvZ1「坚果保龄球」给的是
 *   坚果墙 / 爆炸坚果 / 巨型坚果
 * 三件套。杂交版数据里没有后两株独立的保龄球植物，所以按行为就近取等价物：
 *   · 坚果墙   -> PlantWallnutBowling           标准撞击（也是唯一有独立立绘的）
 *   · 爆炸坚果 -> PlantBowlingWallnutShooterBoom  PB_BOWL_EXPLODE：命中即爆 + 自毁
 *                                              （最接近 Explode-o-nut）
 *   · 巨型坚果 -> PlantWallnutSquashBowling      PB_BOWL_CRUSH：沿同一行连续秒杀
 *                                              （最接近「碾到就死」的巨型坚果）
 * 权重沿用原版手感：坚果墙最常见，爆炸次之，巨型稀有。
 *
 * 为什么写在这里而不是改 td_conveyor_config.h：那份头文件是
 * tools/extract_all_packet_cfg.py 从 pck 生成的（文件头写着「do not edit」），
 * 直接改会在下次重生成时被覆盖。此处用一张覆盖表接在查表最前面，
 * 原始数据保持可追溯，想回退删掉这几行即可。
 * ⚠️ 只覆盖 1-5。小游戏「坚果保龄球 1/2/3」那三关是杂交版自己的保龄球关卡，
 *    卡组是刻意设计的，不动。 */
static const RainPacketConfig CONVEYOR_PACKETS_1_CLASSIC[] = {
    { "PlantWallnutBowling",            55, -1, 0, -1, 0 },
    { "PlantBowlingWallnutShooterBoom", 30, -1, 0, -1, 0 },
    { "PlantWallnutSquashBowling",      15, -1, 0, -1, 0 },
};
static const char *const CONVEYOR_PRIORITY_1_5[] = {"PlantWallnutBowling"};
static const ConveyorLevelConfig CONVEYOR_LEVEL_1_5_CLASSIC = {
    "Level1_5", "Default", 2, 2, 0.5, 10,
    CONVEYOR_PACKETS_1_CLASSIC,
    (int)(sizeof(CONVEYOR_PACKETS_1_CLASSIC)/sizeof(CONVEYOR_PACKETS_1_CLASSIC[0])),
    CONVEYOR_PRIORITY_1_5, 1, 0, 0,
};

/* v245：挑战传送带卡池里若有「必须种在别的植物身上」的植物，把底座
 * （原始植物）补进权重池，否则传送带永远发不出底座、那些卡种不下去。
 * 返回静态副本：ConveyorState.config 会长期持有这个指针；按 level 缓存，
 * 同一关反复查表不重建（同一时刻只有一场战斗）。生成表一字未动。 */
static RainPacketConfig g_chb_packets[CONVEYOR_MAX_POOL];
static ConveyorLevelConfig g_chb_cfg;
static const char *g_chb_cfg_level;
static const ConveyorLevelConfig *chb_conveyor_cfg(const ConveyorLevelConfig *src){
 if(!src)return 0;
 if(g_chb_cfg_level && src->level && !strcmp(g_chb_cfg_level,src->level))
  return &g_chb_cfg;
 int n=chb_augment_packets(src->packets,src->packet_count,
                           g_chb_packets,CONVEYOR_MAX_POOL);
 /* 财神金盏花挑战 2（Challenge_Level_Diamond3_2，Frontlawn 陆地）卡池里有
  * 玉米卷香蒲，但它的底座是莲叶类（睡莲/骄阳莲叶/豌豆莲叶）—— 陆地没有水，
  * 莲叶种不下去，香蒲于是永远是一张「抽到也放不了」的废卡。补一张盛水陶盆
  * （PlantWaterPot）：陶盆 -> 本格变水 -> 莲叶 -> 玉米卷香蒲，链条才通。
  * 概率与「还没种下的玉米卷香蒲」完全一致：weight/min/max 整行照抄池里
  * 香蒲那一项，只换 name，将来调香蒲数值时两张卡自动跟上。 */
 if(src->level && !strcmp(src->level,"Challenge_Level_Diamond3_2")){
  int kabbage=-1, has_pot=0;
  for(int i=0;i<n;++i){
   if(!strcmp(g_chb_packets[i].name,"PlantKabbageTail"))kabbage=i;
   if(!strcmp(g_chb_packets[i].name,"PlantWaterPot"))has_pot=1;
  }
  if(kabbage>=0 && !has_pot && n<CONVEYOR_MAX_POOL){
   g_chb_packets[n]=g_chb_packets[kabbage];
   g_chb_packets[n].name="PlantWaterPot";
   ++n;
  }
 }
 g_chb_cfg=*src;
 g_chb_cfg.packets=g_chb_packets;
 g_chb_cfg.packet_count=n;
 g_chb_cfg_level=src->level;
 return &g_chb_cfg;
}

/* ---- v249：2-15（第二章最后一关）传送带补普通大喷菇 -------------------
 * 用户 2026-11-13：「第二章最后一关，传送带，随机出普通大喷菇」。
 * 生成表 CONVEYOR_PACKETS_4 里根本没有 PlantFumeShroom，只有冰瓜大喷菇
 * （PlantWinterMelonShroom）；而忧郁菇投手是紫卡、必须有底座才种得下去，
 * 于是这关常常「抽到投手也放不下」。这里在原始 9 项后面追加普通大喷菇，
 * 权重 25 与投手同档，min_count=5 / ×2 沿用同池底座卡的写法（带子上不足
 * 5 张时权重翻倍，先补底座）。节奏参数（interval / increase_every /
 * magnification / max_count）全部照抄 CONVEYOR_LEVELS 里 Level2_15 那一行，
 * 只加卡不改节奏。生成文件 td_conveyor_config.h 一字未动。 */
static const RainPacketConfig CONVEYOR_PACKETS_4_FUME[] = {
    { "PlantPuffPot",           25,  5, 2, -1, 0 },
    { "PlantGloompult",         20,  5, 2, -1, 0 },
    { "PlantCatPot",            10,  5, 2, -1, 0 },
    { "PlantWinterMelonShroom", 10,  5, 3, -1, 0 },
    { "PlantMagnetMine",         5,  1, 2, -1, 0 },
    { "PlantIcenut",            15,  5, 2, -1, 0 },
    { "PlantSnowShroom",         5,  1, 2, -1, 0 },
    { "PlantGraveMine",          5,  1, 2, -1, 0 },
    { "PlantTabooDoomShroom",    5,  1, 3, -1, 0 },
    { "PlantFumeShroom",        25,  5, 2, -1, 0 },
};
static const ConveyorLevelConfig CONVEYOR_LEVEL_2_15_FUME = {
    "Level2_15", "Default", 4, 2, 0.5, 10,
    CONVEYOR_PACKETS_4_FUME,
    (int)(sizeof(CONVEYOR_PACKETS_4_FUME)/sizeof(CONVEYOR_PACKETS_4_FUME[0])),
    0, 0, 0, 0,
};

/* v386 曾在这里放一份剔除 PlantPinata 的 Level7_5 专用卡池（当时移植层
 * 没实现它的爆炸，种下即摆设）。v387 已按原作 TowerDefensePlantPinata.
 * Explode 完整移植（3x3 无伤害、只清护甲 + 摧毁墓碑/弹坑/梯子架，见
 * battle_plants.c 的 pinata_settle），恢复走生成表 CONVEYOR_PACKETS_18
 * 原池，Pinata 回归出卡。 */

/* ---- v317：卡池过滤 --------------------------------------------------
 * 用户口径（2026-11-15）：「把所有种子雨、传送带关卡里面可能出现的
 * 坚果保龄球之类的植物都去掉。让种子雨、传送带之类的池子，限定在只可能
 * 拿到能在冒险、挑战或者商店里买到的植物。」
 * 底座（花盆/莲叶/陶盆…）与 Zombie* 魅惑僵尸卡由 pool_plant_allowed() 放行。
 *
 * 包含三个数组：packets（权重池）、priority（固定开局卡）、events（大波
 * 追加卡）—— 三者都是「可能出现的卡」，只过滤 packets 会从追加池里漏出来。
 *
 * 关卡级例外（用户 2026-11-15 原话：「1-5 和小游戏里的坚果保龄球关，
 * 本来就是特殊关卡，除外。」）：这四关的卡组本身就是保龄球，过滤就没玩法
 * 了。名单写在这里而不是散在生成表里，因为它们是「玩法类型」的例外，
 * 不是「卡是否合法」的例外。 */
static const char *const CONVEYOR_BOWLING_LEVELS[] = {
    "Level1_5",            /* 1-5 滚坚果 */
    "MiniGames_Level2_1",  /* 坚果保龄球 1 */
    "MiniGames_Level2_2",  /* 坚果保龄球 2 */
    "MiniGames_Level2_3",  /* 坚果保龄球 3 */
};
static int conveyor_is_bowling_level(const char *level) {
    if (!level) return 0;
    for (unsigned i=0;i<sizeof(CONVEYOR_BOWLING_LEVELS)/sizeof(CONVEYOR_BOWLING_LEVELS[0]);++i)
        if (!strcmp(level,CONVEYOR_BOWLING_LEVELS[i])) return 1;
    return 0;
}

/* 4 槽缓存：ConveyorState.config 长期持有返回的指针，单槽会在「同一帧内
 * 查了另一关」时被覆盖（选卡界面与战场初始化都会查表）。4 槽足够覆盖
 * 同屏可能出现的关卡数，互不干扰。 */
#define CONVEYOR_FILTER_SLOTS 4
typedef struct {
    RainPacketConfig pool[CONVEYOR_MAX_POOL];
    const char *prio[CONVEYOR_MAX_POOL];
    ConveyorWaveEvent ev[CONVEYOR_MAX_POOL];
    ConveyorLevelConfig cfg;
} ConveyorFilterSlot;
static ConveyorFilterSlot g_slots[CONVEYOR_FILTER_SLOTS];
static int g_slot_next;

static const ConveyorLevelConfig *conveyor_pool_filtered(const ConveyorLevelConfig *src) {
    if (!src) return src;
    if (conveyor_is_bowling_level(src->level)) return src;   /* 用户明确除外的四关 */
    if (src->packet_count <= 0 || src->packet_count > CONVEYOR_MAX_POOL) return src;
    if (src->priority_count < 0 || src->priority_count > CONVEYOR_MAX_POOL) return src;
    if (src->event_count < 0 || src->event_count > CONVEYOR_MAX_POOL) return src;
    if (!src->level) return src;   /* 手造配置（无关卡名）：不缓存、不过滤 */
    for (int s=0;s<CONVEYOR_FILTER_SLOTS;++s)
        if (g_slots[s].cfg.level && !strcmp(g_slots[s].cfg.level, src->level))
            return &g_slots[s].cfg;
    RainPacketConfig *pool = g_slots[g_slot_next].pool;
    const char **prio = g_slots[g_slot_next].prio;
    ConveyorWaveEvent *ev = g_slots[g_slot_next].ev;
    ConveyorFilterSlot *slot = &g_slots[g_slot_next];
    int np=0;
    for (int i=0;i<src->packet_count;++i)
        if (pool_plant_allowed(src->packets[i].name)) pool[np++]=src->packets[i];
    if (np==0) return src;   /* 整池皆不合法：玩法专属池兜底 */
    int npr=0;
    for (int i=0;i<src->priority_count;++i)
        if (pool_plant_allowed(src->priority[i])) prio[npr++]=src->priority[i];
    int ne=0;
    for (int i=0;i<src->event_count;++i)
        if (pool_plant_allowed(src->events[i].packet.name)) ev[ne++]=src->events[i];
    /* Upgrade bases must also be supplied in mainline/event conveyor pools. */
    int needs_fume=0, has_fume=0, added_base=0;
    for(int i=0;i<np;++i){
        needs_fume |= !strcmp(pool[i].name,"PlantGloompult");
        has_fume |= !strcmp(pool[i].name,"PlantFumeShroom");
    }
    for(int i=0;i<npr;++i) needs_fume |= !strcmp(prio[i],"PlantGloompult");
    for(int i=0;i<ne;++i) needs_fume |= !strcmp(ev[i].packet.name,"PlantGloompult");
    if(needs_fume && !has_fume && np<CONVEYOR_MAX_POOL){
        pool[np++]=(RainPacketConfig){"PlantFumeShroom",25,5,2,-1,0};
        added_base=1;
    }
    if (!added_base && np==src->packet_count && npr==src->priority_count && ne==src->event_count) return src;
    slot->cfg=*src;
    slot->cfg.packets=pool;         slot->cfg.packet_count=np;
    slot->cfg.priority=npr?prio:0;  slot->cfg.priority_count=npr;
    slot->cfg.events=ne?ev:0;       slot->cfg.event_count=ne;
    g_slot_next=(g_slot_next+1)%CONVEYOR_FILTER_SLOTS;
    return &slot->cfg;
}

const ConveyorLevelConfig *conveyor_level_config(const char *level) {
 if(!level)return 0;
 if(!strcmp(level,"Level1_5"))return conveyor_pool_filtered(&CONVEYOR_LEVEL_1_5_CLASSIC);   /* v211 / v317 */
 if(!strcmp(level,"Level2_15"))return conveyor_pool_filtered(&CONVEYOR_LEVEL_2_15_FUME);   /* v249 / v317 */
 /* v387：Level7_5 恢复走生成表 CONVEYOR_PACKETS_18 原池（含消消乐糖果）。 */
 for(unsigned i=0;i<sizeof(CONVEYOR_LEVELS)/sizeof(CONVEYOR_LEVELS[0]);++i)
  if(!strcmp(level,CONVEYOR_LEVELS[i].level))return conveyor_pool_filtered(&CONVEYOR_LEVELS[i]);   /* v317 */
 for(int i=0;i<MINIGAME_CONVEYOR_COUNT;++i)
  if(!strcmp(level,MINIGAME_CONVEYOR[i].level))return conveyor_pool_filtered(&MINIGAME_CONVEYOR[i]);   /* v317 */
 for(int i=0;i<CHALLENGE_CONVEYOR_COUNT;++i)
  if(!strcmp(level,CHALLENGE_CONVEYOR[i].level))
   return conveyor_pool_filtered(chb_conveyor_cfg(&CHALLENGE_CONVEYOR[i]));   /* v245 / v317 */
 return 0;
}
/* Classic Challenge::UpdateConveyorBelt observes the belt count just
 * before AddSeed and latches the next countdown in 100 Hz ticks. */
double conveyor_spawn_interval(const ConveyorLevelConfig *cfg, int count) {
    double multiplier = 1.0;
    const char *level = cfg ? cfg->level : NULL;
    if (level) {
        if (!strncmp(level, "MiniGames_Level17_", sizeof("MiniGames_Level17_")-1))
            multiplier = 0.875;
        else if (!strncmp(level, "MiniGames_Level10_", sizeof("MiniGames_Level10_")-1))
            multiplier = 1.5;
        else if (!strncmp(level, "MiniGames_Level6_", sizeof("MiniGames_Level6_")-1))
            multiplier = 2.0;
        else if (!strncmp(level, "MiniGames_Level11_", sizeof("MiniGames_Level11_")-1))
            multiplier = 3.0;
    }
    int ticks = count > 8 ? 1000 : count > 6 ? 500 : count > 4 ? 425 : 400;
    return (int)(ticks * multiplier) * 0.01;
}

int conveyor_state_init(ConveyorState *state, const ConveyorLevelConfig *cfg) {
 if(!state || !cfg || cfg->packet_count<0 || cfg->packet_count>CONVEYOR_MAX_POOL)return 0;
 memset(state,0,sizeof(*state));state->config=cfg;state->pool_count=cfg->packet_count;
 if(cfg->packet_count)memcpy(state->pool,cfg->packets,(unsigned)cfg->packet_count*sizeof(state->pool[0]));
 state->next_interval=conveyor_spawn_interval(cfg,0);
 if (cfg->level && !strncmp(cfg->level, "MiniGames_Level11_", sizeof("MiniGames_Level11_") - 1)) {
  state->opening_cards_left = 4;
  state->timer = conveyor_pending_interval(state, 0);
 }
 /* The classic bowling opener gives one regular nut immediately. */
 if(cfg->level && !strcmp(cfg->level,"Level1_5"))state->timer=state->next_interval;
 return 1;
}
int conveyor_add_wave(ConveyorState *state, int wave) {
 if(!state || !state->config)return 0;
 int additions=0;
 for(int i=0;i<state->config->event_count;++i)if(state->config->events[i].big_wave==wave)++additions;
 /* Refuse atomically rather than silently discard a source event. */
 if(additions>CONVEYOR_MAX_POOL-state->pool_count)return 0;
 for(int i=0;i<state->config->event_count;++i)
  if(state->config->events[i].big_wave==wave)state->pool[state->pool_count++]=state->config->events[i].packet;
 return 1;
}
const char *conveyor_advance(ConveyorState *state, double dt, int belt_count,
                             const int *counts, unsigned random_value) {
 if(!state || !state->config)return 0;
 double interval=conveyor_pending_interval(state,belt_count);
 if(dt>0)state->timer+=dt;
 if(state->timer<interval)return 0;
 /* One attempt per expiry, even when a full belt declines the card. */
 state->timer=0.0;
 state->next_interval=conveyor_spawn_interval(state->config,belt_count);
 if(belt_count>=state->config->max_count)return 0;
 const char *name = NULL;
 if (state->priority_index < state->config->priority_count) {
  name = state->config->priority[state->priority_index++];
 } else if (counts) {
  int index = rain_select_packet(state->pool, counts, state->pool_count, random_value);
  if (index >= 0) name = state->pool[index].name;
 }
 if (name && state->opening_cards_left > 0) --state->opening_cards_left;
 return name;
}

static int conveyor_plant_exists(const char *name) {
 if(!name)return 0;
 for(int i=0;i<TD_PLANT_COUNT;++i)if(!strcmp(name,TD_PLANTS[i].saveName))return 1;
 /* v129：Zombie* 魅惑僵尸卡，不在 TD_PLANTS 但运行时能解码。 */
 if(name && name[0]=='Z')return 1;
 return 0;
}
int conveyor_is_pot_name(const char *name) {
 if(!name)return 0;
 return !strcmp(name,"PlantPot") || !strcmp(name,"PlantPuffPot") ||
        !strcmp(name,"PlantLilyPad");
}
const char *conveyor_missing_plant(const ConveyorLevelConfig *cfg) {
 if(!cfg)return 0;
 for(int i=0;i<cfg->packet_count;++i)if(!conveyor_plant_exists(cfg->packets[i].name))return cfg->packets[i].name;
 for(int i=0;i<cfg->priority_count;++i)if(!conveyor_plant_exists(cfg->priority[i]))return cfg->priority[i];
 for(int i=0;i<cfg->event_count;++i)if(!conveyor_plant_exists(cfg->events[i].packet.name))return cfg->events[i].packet.name;
 return 0;
}
int conveyor_level_supported(const ConveyorLevelConfig *cfg) {
 if(!cfg || !cfg->type || (strcmp(cfg->type,"Default") && strcmp(cfg->type,"Sun")) || cfg->max_count<1 || cfg->max_count>10 ||
    cfg->packet_count<1 || cfg->packet_count>CONVEYOR_MAX_POOL || cfg->event_count<0 ||
    cfg->event_count>CONVEYOR_MAX_POOL-cfg->packet_count || (cfg->event_count && !cfg->events)) return 0;
 for(int i=0;i<cfg->event_count;++i)
  if(cfg->events[i].big_wave<0)return 0;
 return conveyor_missing_plant(cfg)==0;
}
