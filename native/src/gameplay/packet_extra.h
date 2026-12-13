#ifndef PACKET_EXTRA_H
#define PACKET_EXTRA_H

/* v247：卡池分类表的运行期叠加层。
 *
 * orig/td_packet_categories.h 是 PacketBankResource.json 的逆向产物
 * （头注释 "Generated ...; do not edit."），手工新增的植物没法往表里加行；
 * 而选卡界面的网格、侧栏分类、available_in_bank()、自动铺卡全都只遍历这张表
 * （不是 TD_PLANTS）。所以只往 TD_PLANTS 表尾追加植物时，会出现
 * 「战场能种、图鉴有、选卡里却一张也看不到」——卡池里查不到这株。
 *
 * 这里不改生成表，只在其后叠一小段手工条目；读取端统一走
 * PACKET_ALL_COUNT / packet_entry_at(i)，生成表的原有顺序与下标完全不变。
 *
 * 使用前提：包含本文件时，当前翻译单元必须已经 typedef 过
 * PacketCategoryEntry 并 include 了 orig/td_packet_categories.h。 */
static const PacketCategoryEntry PACKET_EXTRA_ENTRIES[] = {
    /* 小喷菇丛（v246 手工追加植物）：白卡，归「杂交」页。
     * 只登记主线通用卡池及其三个变体池 —— 选卡界面 bank_name() 取的就是
     * 关卡 packetBankType（第二章全是 GeneralPlant）。
     * 刻意不进 Total（随机卡包池）：那里由 battle_plants.c 的掉落表直接遍历
     * 生成表，属于另一条玩法，不在本次「选卡里看不到」的修复范围内。 */
    {"GeneralPlant",            "White", "PlantPuffShroomCluster"},
    {"GeneralPlantNoSun",       "White", "PlantPuffShroomCluster"},
    {"GeneralPlantNoLeaf",      "White", "PlantPuffShroomCluster"},
    {"GeneralPlantNoOriginal",  "White", "PlantPuffShroomCluster"},
    /* v267（用户 2026-11-13）：盛水陶盆 —— 与上面小喷菇丛同一条路子：
     * 手工追加植物，生成表里没有它，加在这里选卡界面才看得见。
     * 4 个 bank 与 PlantPuffShroomCluster 完全对齐；同样不限 Total
     * （那是随机卡包池，属于另一条玩法）。 */
    {"GeneralPlant",            "White", "PlantWaterPot"},
    {"GeneralPlantNoSun",       "White", "PlantWaterPot"},
    {"GeneralPlantNoLeaf",      "White", "PlantWaterPot"},
    {"GeneralPlantNoOriginal",  "White", "PlantWaterPot"},
    /* v340：辣椒小喷菇（v316 原创植物）—— 与上面两档同一条路子。
     * v316 忘了这一步：图鉴有、战场能种，但选卡网格遍历卡池表时查不到它，
     * 一张卡也不显示。4 个 bank 与前两档完全对齐；同样不限 Total。 */
    {"GeneralPlant",            "White", "PlantJalaPuffShroom"},
    {"GeneralPlantNoSun",       "White", "PlantJalaPuffShroom"},
    {"GeneralPlantNoLeaf",      "White", "PlantJalaPuffShroom"},
    {"GeneralPlantNoOriginal",  "White", "PlantJalaPuffShroom"},
};

#define PACKET_BASE_COUNT  ((int)(sizeof(PACKET_CATEGORY_ENTRIES) / sizeof(PACKET_CATEGORY_ENTRIES[0])))
#define PACKET_EXTRA_COUNT ((int)(sizeof(PACKET_EXTRA_ENTRIES)   / sizeof(PACKET_EXTRA_ENTRIES[0])))
#define PACKET_ALL_COUNT   (PACKET_BASE_COUNT + PACKET_EXTRA_COUNT)

/* 越界返回 0 而不是读越界：调用方都是 for(i<PACKET_ALL_COUNT) 的写法。 */
static inline const PacketCategoryEntry *packet_entry_at(int i) {
    if (i < 0 || i >= PACKET_ALL_COUNT) return 0;
    return i < PACKET_BASE_COUNT ? &PACKET_CATEGORY_ENTRIES[i]
                                 : &PACKET_EXTRA_ENTRIES[i - PACKET_BASE_COUNT];
}

#endif /* PACKET_EXTRA_H */
