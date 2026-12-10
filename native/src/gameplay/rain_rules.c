#include <stdio.h>
#include <string.h>
#include "rain_rules.h"
#include "orig/td_plant.h"
#include "orig/td_rain_config.h"
#include "orig/td_challenge_special.h"   /* 挑战页 1 关种子雨 */
#include "orig/td_minigame_special.h"    /* 小游戏 3 关种子雨 */
#include "challenge_balance.h"            /* v245：挑战卡池补底座植物 */
#include "plant_sources.h"                /* v317：卡池成员合法性（获取途径 ∪ 底座） */
int rain_effective_weight(const RainPacketConfig *entry, int character_count) {
    if (!entry) return 0;
    double value=entry->weight;
    if (entry->max_count!=-1 && character_count>=entry->max_count) value*=entry->max_multiplier;
    if (entry->min_count!=-1 && character_count<entry->min_count) value*=entry->min_multiplier;
    return value>0 ? (int)value : 0;
}
int rain_select_packet(const RainPacketConfig *entries, const int *counts, int count, uint32_t random_value) {
    if (!entries || !counts || count<=0) return -1;
    unsigned total=0;
    for (int i=0;i<count;++i) total+=(unsigned)rain_effective_weight(&entries[i],counts[i]);
    if (!total) return -1;
    unsigned selected=random_value%total;
    for (int i=0;i<count;++i) {
        unsigned weight=(unsigned)rain_effective_weight(&entries[i],counts[i]);
        if (selected<weight) return i;
        selected-=weight;
    }
    return -1;
}
/* v245：挑战种子雨卡池补底座植物。当前只有 1 关、池里没有需底座植物，
 * 但仍走同一路径 —— 将来生成器往这关加升级植物会自动生效。
 * 返回静态副本并按 level 缓存；生成表一字未动。 */
static RainPacketConfig g_chb_packets[RAIN_MAX_PACKETS];
static RainLevelConfig g_chb_cfg;
static const char *g_chb_cfg_level;
static const RainLevelConfig *chb_rain_cfg(const RainLevelConfig *src){
    if(!src) return 0;
    if(g_chb_cfg_level && src->level && !strcmp(g_chb_cfg_level,src->level))
        return &g_chb_cfg;
    int n=chb_augment_packets(src->packets,src->count,
                              g_chb_packets,RAIN_MAX_PACKETS);
    g_chb_cfg=*src;
    g_chb_cfg.packets=g_chb_packets;
    g_chb_cfg.count=n;
    g_chb_cfg_level=src->level;
    return &g_chb_cfg;
}

/* ---- v317：卡池过滤 --------------------------------------------------
 * 用户口径（2026-11-15）：「让种子雨、传送带之类的池子，限定在只可能拿到
 * 能在冒险、挑战或者商店里买到的植物。」「猫砂盆之类底座可以留着。」
 *
 * 底座（花盆 / 莲叶 / 陶盆…）不是收藏卡，是种植载体，池子可以直接发；
 * Zombie* 是魅惑僵尸卡，不是植物。两者都由 pool_plant_allowed() 放行。
 *
 * 为什么不直接改生成表：td_rain_config.h 等是 tools 从 pck 生成的
 * （文件头写着 do not edit），直接改会被下次重生成覆盖，且 count 要跟着
 * 手改。这里返回静态副本，手法与 v245 的 chb_rain_cfg 一致。
 *
 * 兜底：若过滤后一条都不剩（整池都是玩法专属卡），原样返回 —— 那说明
 * 这关的池子本来就是为该玩法准备的，删空会把关卡抽死。 */
/* 4 槽缓存，理由同 conveyor_rules.c：RainLevelConfig 指针由 battle_world
 * 在整场战斗里持有，单槽会被另一次查表覆盖。 */
#define RAIN_FILTER_SLOTS 4
typedef struct {
    RainPacketConfig pool[RAIN_MAX_PACKETS];
    RainLevelConfig cfg;
} RainFilterSlot;
static RainFilterSlot g_slots[RAIN_FILTER_SLOTS];
static int g_slot_next;

static const RainLevelConfig *rain_pool_filtered(const RainLevelConfig *src) {
    if (!src || !src->packets || src->count <= 0 || src->count > RAIN_MAX_PACKETS) return src;
    if (!src->level) return src;   /* 无关卡名：不缓存、不过滤 */
    for (int s=0;s<RAIN_FILTER_SLOTS;++s)
        if (g_slots[s].cfg.level && !strcmp(g_slots[s].cfg.level, src->level))
            return &g_slots[s].cfg;
    RainFilterSlot *slot=&g_slots[g_slot_next];
    int n=0;
    for (int i=0;i<src->count;++i)
        if (pool_plant_allowed(src->packets[i].name)) slot->pool[n++]=src->packets[i];
    if (n==src->count || n==0) return src;   /* 无需过滤 / 玩法专属池 */
    slot->cfg=*src;
    slot->cfg.packets=slot->pool;
    slot->cfg.count=n;
    g_slot_next=(g_slot_next+1)%RAIN_FILTER_SLOTS;
    return &slot->cfg;
}

const RainLevelConfig *rain_level_config(const char *level) {
    if (!level) return 0;
    for (unsigned i=0;i<sizeof(RAIN_LEVELS)/sizeof(RAIN_LEVELS[0]);++i)
        if (!strcmp(level,RAIN_LEVELS[i].level)) return rain_pool_filtered(&RAIN_LEVELS[i]);   /* v317 */
    for (int i=0;i<CHALLENGE_RAIN_COUNT;++i)
        if (!strcmp(level,CHALLENGE_RAIN[i].level))
            return rain_pool_filtered(chb_rain_cfg(&CHALLENGE_RAIN[i]));   /* v245 / v317 */
    for (int i=0;i<MINIGAME_RAIN_COUNT;++i)
        if (!strcmp(level,MINIGAME_RAIN[i].level)) return rain_pool_filtered(&MINIGAME_RAIN[i]);   /* v317 */
    return 0;
}

int rain_level_supported(const RainLevelConfig *config) {
    if (!config || config->count<=0 || config->count>RAIN_MAX_PACKETS || strcmp(config->type,"Default")) return 0;
    for(int i=0;i<config->count;++i) {
        int found=0;
        for(int j=0;j<TD_PLANT_COUNT;++j)
            if(!strcmp(config->packets[i].name,TD_PLANTS[j].saveName)){found=1;break;}
        /* v129：Zombie* 是魅惑僵尸卡，由 battle_world 解码成友军单位。 */
        if(!found && !(config->packets[i].name && config->packets[i].name[0]=='Z'))return 0;
    }
    return 1;
}
