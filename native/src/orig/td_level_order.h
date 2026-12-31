/* td_level_order.h —— v238：主线关卡顺序表（唯一手改顺序源）
 *
 * 为什么单独一张表：
 *   以前「第几关」被编码在四处 —— TD_LEVEL_TABLE[] 的物理顺序、
 *   scene_select.c::label() 解析关卡名、TD_CHAPTER_INDEX[] 的手写
 *   first/count、存档 max_unlocked 的裸下标。删一关要四处对齐，还要
 *   逐个核对 112 处按名配置。
 *
 * 现在：
 *   - TD_LEVEL_TABLE[] 退化为「关卡内容库」，一项都不删、名字永不改；
 *     名字只当稳定 ID（奖励 / 预置花盆 / 卡槽 / 删波裁剪 / 事件都按 ID 查）。
 *   - 本表的排列就是主线推进顺序，也是选关界面的卡片顺序。
 *   - 显示编号 = 章内位置 + 1（scene_select.c::label），不再解析名字。
 *   - 章节边界扫 TD_LEVEL_TABLE[].chapter 自动推导（app.c::order_prepare），
 *     TD_CHAPTER_INDEX[] 停用。
 *   - app.level_index / app.max_unlocked 统一为本表下标；当前存档记录
 *     TD_ORDER_VERSION；旧版档案按对应版本的删关下标逐步迁移。
 *
 * 改表操作：
 *   删一关   -> 删掉这一行
 *   插一关   -> 内容库加一项 + 这里插一行
 *   换顺序   -> 调两行
 *   改奖励   -> td_plant_unlocks.h 改一行
 *   v317 删关 -> 6 行同时删，并记下它们在旧表的下标（写进 TD_ORDER_V10_REMOVED）
 *   章节边界 / 显示编号 -> 自动推导；改顺序时提升 TD_ORDER_VERSION
 */
#ifndef TD_LEVEL_ORDER_H
#define TD_LEVEL_ORDER_H

/* Current order version. */
/* v13（2026-12-31）：本次提升不是关卡表变动，而是货架表重排迁移 ——
 * v384 插 OrigSlot、v389 插 BaseSlot 后 shop_orig_owned[] 首次按行号
 * 重排补零，见 app.c::progress_record_valid 的 v12->v13 步。 */
#define TD_ORDER_VERSION 13
#define TD_ORDER_V7_APPENDED_COUNT 4

static const char *const TD_MAIN_ORDER[] = {
    "Level1_1",
    "Level1_2",
    "Level1_3",
    "Level1_4",
    "Level1_5",
    "Level1_6",
    "Level1_7",
    "Level1_8",
    "Level1_9",
    "Level1_10",
    "Level1_13",
    "Level1_14",
    "Level1_15",
    "Level2_1",
    "Level2_2",
    "Level2_3",
    "Level2_4",
    "Level2_5",
    "Level2_6",
    "Level2_7",
    "Level2_9",
    "Level2_10",
    "Level2_11",
    "Level2_13",
    "Level2_14",
    "Level2_15",
    "Dave3_01",
    "Dave3_02",
    "Dave3_03",
    "Dave3_04",
    "Dave3_05",
    "Dave3_06",
    "Dave3_07",
    "Dave3_08",
    "Dave3_09",
    "Dave3_10",
    "Level3_1",
    "Level3_3",
    "Level3_9",
    "Level3_10",
    "Level3_11",
    "Level3_12",
    "Level3_14",
    "Level3_15",
    "Level4_1",
    "Level4_3",
    "Level4_4",
    "Level4_10",
    "Level4_11",
    "Level4_12",
    "Level4_13",
    "Level4_15",
    "Dave6_21",
    "Dave6_22",
    "Dave6_24",
    "Dave6_01",
    "Dave6_02",
    "Dave6_04",
    "Dave6_05",
    "Dave6_06",
    "Dave6_07",
    "Dave6_08",
    "Dave6_10",
    "Dave6_11",
    "Dave6_14",
    "Dave6_20",
    "Level5_1",
    "Level5_2",
    "Level5_3",
    "Level5_4",
    "Level5_5",
    "Level5_6",
    "Level5_7",
    "Level5_8",
    "Level5_9",
    "Level5_10",
    "Level5_11",
    "Level5_12",
    "Level5_13",
    "Level5_14",
    "Level5_15",
    "Level6_1",
    "Level6_2",
    "Level6_3",
    "Level6_4",
    "Level6_5",
    "Level6_6",
    "Level6_7",
    "Level6_8",
    "Level6_9",
    "Level6_11",
    "Level6_12",
    "Level6_13",
    "Level6_14",
    "Level6_15",
    "Level7_1",
    "Level7_2",
    "Level7_3",
    "Level7_4",
    "Level7_5",
    "Level7_6",
    "Level7_7",
    "Level8_1",
    "Level8_2",
    "Level8_3",
    "Level8_4",
    "Level8_5",
    "Level8_6",
    "Level8_7",
    "Level8_11",
    "Level8_12",
    "Level8_13",
    "Level8_14",
    "Level9_1",
    "Level9_2",
    "Level9_3",
    "Level9_4",
    "Level9_5",
    "Level9_6",
    "Level9_7",
    "Level9_8",
    "Level9_9",
    "Level9_10",
    "Level10_1",
    "Level10_2",
    "Level10_3",
    "Level10_4",
    "Level10_5",
    "Level10_6",
    "Level10_7",
    "Level10_8",
    "Level10_9",
    "Level10_17",
    "Level10_18",
    "Level10_19",
    "Level10_20",
};

#define TD_MAIN_ORDER_COUNT ((int)(sizeof(TD_MAIN_ORDER)/sizeof(TD_MAIN_ORDER[0])))

/* Version 4 indices of the stages removed in version 5. */
static const int TD_ORDER_V4_REMOVED[] = {
    20, 24, 39, 41, 42, 43, 44, 45, 50, 54, 57, 58, 59, 60, 61, 66
};
#define TD_ORDER_V4_REMOVED_COUNT ((int)(sizeof(TD_ORDER_V4_REMOVED)/sizeof(TD_ORDER_V4_REMOVED[0])))

/* Version 5 indices of the Chapter 6 stages removed in version 6. */
static const int TD_ORDER_V5_REMOVED[] = {54, 56, 59, 65, 75};
#define TD_ORDER_V5_REMOVED_COUNT ((int)(sizeof(TD_ORDER_V5_REMOVED)/sizeof(TD_ORDER_V5_REMOVED[0])))

/* Version 9 indices of the Chapter 10 stages removed in version 10.
 * 9-20（显示编号）= Level10_10：预选魔法树根 / 冰焰魅惑菇 / 咖啡豆 / 火爆坚果 的
 * Preset 关（LEVEL_SEED_16）。用户 2026-12-10 要求暂时下线，其后关卡整体前移一位。
 * 内容库 TD_LEVEL_TABLE[] 里的 Level10_10 原样保留 —— 恢复只需把这一行插回上面的表，
 * 并把 TD_ORDER_VERSION 加 1、迁移表镜像成 TD_ORDER_V10_REMOVED。 */
static const int TD_ORDER_V9_REMOVED[] = {139};
#define TD_ORDER_V9_REMOVED_COUNT ((int)(sizeof(TD_ORDER_V9_REMOVED)/sizeof(TD_ORDER_V9_REMOVED[0])))

/* Version 10 indices of the Chapter 6 snow-fog stages removed in version 11.
 * 用户 2026-12-12：雪雾段 9 关压到 3 关（原 6-12 / 6-15 / 6-20），
 * 中间 Dave6_12/13/15/16/17/18 下线，第六章 20 关 -> 14 关；
 * 其后显示编号前移，保留的三关变成 6-12 / 6-13 / 6-14。
 * 内容库 TD_LEVEL_TABLE[] 里的这 6 项原样保留（名字是稳定 ID，奖励/预置/裁剪仍按名查），
 * 恢复只需把对应行插回上面的表，并再加一层迁移。
 * 被删关的植物奖励已并入保留关，见 td_plant_unlocks.h 的 v317 段。
 * 下标是 **v10 表**（143 关）里的位置：64/65/67/68/69/70。 */
static const int TD_ORDER_V10_REMOVED[] = {64, 65, 67, 68, 69, 70};
#define TD_ORDER_V10_REMOVED_COUNT ((int)(sizeof(TD_ORDER_V10_REMOVED)/sizeof(TD_ORDER_V10_REMOVED[0])))

/* Version 11 indices of the Chapter 7 stage removed in version 12.
 * 用户 2026-12-31：游戏显示 7-25（Level6_10，屋顶·夜间传送带 + BrainiacManiac
 * BGM，预置表里有 ZombieBoss 但波次只刷 1 只普通僵尸，Boss 实际不登场）下线。
 * 内容库 TD_LEVEL_TABLE[] 里的 Level6_10 原样保留，植物奖励金盏吸金磁
 * 已移到前一关 7-24（Level6_9），见 td_plant_unlocks.h。
 * 下标是 **v11 表**（137 关）里的位置：90。 */
static const int TD_ORDER_V11_REMOVED[] = {90};
#define TD_ORDER_V11_REMOVED_COUNT ((int)(sizeof(TD_ORDER_V11_REMOVED)/sizeof(TD_ORDER_V11_REMOVED[0])))

#endif /* TD_LEVEL_ORDER_H */
