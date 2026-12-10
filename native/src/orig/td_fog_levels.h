/* td_fog_levels.h —— 哪些关卡有战场迷雾（v204 手写表）
 *
 * 数据来源（唯一权威，逐关核对过）：
 *   pck = resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck
 *   每关 json 的顶层字段 `FogManager = { Open: bool, BeginColumn: float, ... }`
 *   （类定义 resources/pvz_src/TowerDefenseLevelFogManagerConfig.cs）
 *
 * 全库扫描结果：340 个关卡 json 里只有下面这些 `Open == true`。
 *   · 冒险第四章：4-1~4-4(7) / 4-6~4-9(6) / 4-11~4-14(7)；4-5 / 4-10 / 4-15 关雾
 *   · 迷你游戏：植物僵尸4 / 种子雨2 / 种子雨3
 *   · 挑战：寒冰菇王 挑战4
 *   · 生存：浓雾生存三档 / 夏夜生存三档
 *   · 试用：路灯花（TryLevel_LightBean）
 *   括号里的数字是原配置的 BeginColumn，**1-based**：原作
 *   TowerDefenseBattleFeatureFog.GameInit() 用
 *   `GetMapCellPosCenter(new Vector2I(i, j))` 建雾节点，而
 *   TowerDefenseManager.GetMapCellPosCenter() 第一行就是 `gridPos -= Vector2I.One`
 *   —— 所以 BeginColumn=7 指「从第 7 列（0-based 6）起有雾」，
 *   BeginColumn=6 → 0-based 5，正好等于原版 Board::LeftFogColumn() 的常规值 5。
 *
 * 为什么不写进 TowerDefenseLevelConfig：
 *   td_levels_data.h / td_survival_levels.h 都是**生成文件**（生成器已停用、
 *   带「勿手改」头注），给结构体加字段就要改生成器与 300+ 条初始化列表。
 *   本工程对关卡特例的既有做法就是「按关卡名查表」
 *   （battle_internal.h 的 level_is_little_zombie / level_is_invisible_zombie /
 *   level_is_paishan_daohai 三例），这里沿用同一套：表在 orig/，判定在
 *   battle_fog.c::battle_fog_begin_col()。
 *
 * 维护提示：pck 换版本后要重扫一遍 —— 扫描脚本思路见本文件末尾注释。
 */
#ifndef TD_FOG_LEVELS_H
#define TD_FOG_LEVELS_H

typedef struct {
	const char *name;    /* 关卡 json 的 data.Name（生存关用移植版的中文名） */
	int begin_column;    /* FogManager.BeginColumn，1-based；0 = 从第 1 列起 */
} TdFogLevel;

static const TdFogLevel TD_FOG_LEVELS[] = {
	/* ---- 冒险第四章（BackyardNight / BackyardNightFull）---- */
	{ "Level4_1",  7 },
	{ "Level4_2",  7 },
	{ "Level4_3",  7 },
	{ "Level4_4",  7 },
	{ "Level4_6",  6 },
	{ "Level4_7",  6 },
	{ "Level4_8",  6 },
	{ "Level4_9",  6 },
	{ "Level4_11", 7 },
	{ "Level4_12", 7 },
	{ "Level4_13", 7 },
	{ "Level4_14", 7 },
	/* ---- 迷你游戏 ---- */
	{ "MiniGames_Level1_4", 5 },   /* [3]  植物僵尸 4 */
	{ "MiniGames_Level4_2", 6 },   /* [16] 种子雨 2   */
	{ "MiniGames_Level4_3", 7 },   /* [17] 种子雨 3   */
	/* ---- 挑战 ---- */
	{ "Challenge_Level_Diamond9_4", 7 },   /* [111] 寒冰菇王 挑战 4 */
	/* ---- 试用 ---- */
	{ "TryLevel_LightBean", 5 },
	/* ---- 生存（移植版的关卡名是中文；对应 pck 的 Survival_Level5_x / 8_x）---- */
	{ "浓雾生存（基础）", 6 },
	{ "浓雾生存（进阶）", 6 },
	{ "浓雾生存（无尽）", 6 },
	{ "夏夜生存（基础）", 6 },
	{ "夏夜生存（进阶）", 6 },
	{ "夏夜生存（无尽）", 6 }
};

/* 重扫方法（只读，不碰工程文件）：
 *   import sys, json; sys.path.insert(0, 'tools')
 *   from pck_tool import Pck
 *   p = Pck('resources/hybrid_game/...pck')
 *   遍历 work/pck_index.json 里 Level* / Survival* 的 .json，
 *   取 d['FogManager']，只留 Open == True 的，打印 d['Name'] 与 BeginColumn。
 */
#endif /* TD_FOG_LEVELS_H */
