/* td_gravestone.h —— 占格障碍（墓碑 / 符文石 / 宝箱）总表
 *
 * 由 tools/gen_grave_tables.py 从 pck 生成，**不要手改**。
 *
 * 这些角色在 pck 里都落在 Asset/Anime/Character/GraveStone/ 下，
 * 脚本类同为 TowerDefenseGravestoneConfig（isChests / blocksPlanting /
 * hitpoints）。它们占住一个格子并挡住种植，被清掉之前那格种不了。
 *
 * hp 取自各自的 Config/TowerDefense<名字>.res 的 hitpoints。
 * look 只决定渲染外观，不影响占格语义。
 */
#ifndef TD_GRAVESTONE_H
#define TD_GRAVESTONE_H

#define TD_GRAVE_LOOK_STONE      0
#define TD_GRAVE_LOOK_RUNE       1
#define TD_GRAVE_LOOK_CHEST_COIN 2
#define TD_GRAVE_LOOK_CHEST_GOLD 3

typedef struct {
	const char *name;   /* 原作角色名（Prestige/PreSpawn 里用的名字） */
	float hp;           /* 原作 hitpoints */
	int look;           /* TD_GRAVE_LOOK_* */
} TDGravestoneInfo;

/* 按 name 升序，可二分；运行时用 td_gravestone_find() 取。 */
static const TDGravestoneInfo TD_GRAVESTONES[] = {
	{ "ChestCoin", 3000.0f, TD_GRAVE_LOOK_CHEST_COIN },
	{ "ChestCoinGold", 6000.0f, TD_GRAVE_LOOK_CHEST_GOLD },
	{ "GraveStoneDefault", 900.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTarget", 900.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetBomb", 900.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetCold", 900.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetGargantuar", 4000.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetGhost", 1000.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetHealth", 1000.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetMagnet", 2000.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetSheild", 2000.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetSkeleton", 1000.0f, TD_GRAVE_LOOK_STONE },
	{ "RuneStones", 1800.0f, TD_GRAVE_LOOK_RUNE },
	{ "RuneStonesD", 1800.0f, TD_GRAVE_LOOK_RUNE },
	{ "RuneStonesDLow", 1000.0f, TD_GRAVE_LOOK_RUNE },
	{ "RuneStonesLow", 1000.0f, TD_GRAVE_LOOK_RUNE },
};
#define TD_GRAVESTONE_COUNT ((int)(sizeof(TD_GRAVESTONES)/sizeof(TD_GRAVESTONES[0])))

#endif
