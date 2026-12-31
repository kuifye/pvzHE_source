/* 自动生成，勿手改 —— tools/gen_plant_smash.py
 * 来源：work/plant_full.json（pck 内 Character Config 目录下各植物 .res）
 *
 * smashHurt : TowerDefenseCharacterConfig.cs:127 /
 *             TowerDefenseCharacterInstance.cs:1484 SmashHurtApply()
 *             -1 = 一锤必杀（100000 伤害不封顶），0 = 免砸，>0 = 单次伤害上限
 * spikeHurt : TowerDefenseZombieZamboni.cs:136-142 冰车碾地刺的 damageLimit
 * 两个字段独立；表外植物两个值都取默认 -1。
 */
#ifndef TD_PLANT_SMASH_H
#define TD_PLANT_SMASH_H

#include <string.h>

typedef struct { const char *name; float smash; float spike; } TdPlantSmashRow;

static const TdPlantSmashRow TD_PLANT_SMASH[] = {
	{ "PlantCaltrop",                    -1.0f,    300.0f },
	{ "PlantCaltropMelon",               -1.0f,    300.0f },
	{ "PlantCaltropSnow",                -1.0f,    300.0f },
	{ "PlantCaltropZ",                   -1.0f,    300.0f },
	{ "PlantCorntrop",                   -1.0f,    300.0f },
	{ "PlantGarlicTallnut",            2667.0f,     -1.0f },
	{ "PlantIceSquash",                   0.0f,     -1.0f },
	{ "PlantIceStinky",                 100.0f,    100.0f },
	{ "PlantIceTallnut",               1000.0f,   1000.0f },
	{ "PlantMelonpultSpike",             -1.0f,    300.0f },
	{ "PlantPotSpike",                   -1.0f,    300.0f },
	{ "PlantPrimalNut",                1000.0f,   1000.0f },
	{ "PlantRobot",                    1000.0f,   1000.0f },
	{ "PlantSpikeChomper",              500.0f,    500.0f },
	{ "PlantSpikeRock",                  50.0f,     50.0f },
	{ "PlantSpikeShroom",              1000.0f,   1000.0f },
	{ "PlantStarCaltrop",                -1.0f,    300.0f },
	{ "PlantTallnutArmed",               -1.0f,   8000.0f },
	{ "PlantTallnutPS",                1000.0f,   1000.0f },
	{ "PlantWallnutABC_A",               -1.0f,   4000.0f },
	{ "PlantWallnutABC_B",               -1.0f,   2000.0f },
};
#define TD_PLANT_SMASH_COUNT \
	((int)(sizeof(TD_PLANT_SMASH) / sizeof(TD_PLANT_SMASH[0])))

static inline const TdPlantSmashRow *td_plant_smash_row(const char *name) {
	if (!name) return 0;
	for (int i = 0; i < TD_PLANT_SMASH_COUNT; ++i)
		if (!strcmp(TD_PLANT_SMASH[i].name, name)) return &TD_PLANT_SMASH[i];
	return 0;
}

/* 单次砸击伤害上限；-1 = 无限（一锤必杀）。 */
static inline float td_plant_smash_hurt(const char *name) {
	const TdPlantSmashRow *r = td_plant_smash_row(name);
	return r ? r->smash : -1.0f;
}

/* 冰车单次碾压地刺伤害上限；-1 = 无限（一次碾碎）。 */
static inline float td_plant_spike_hurt(const char *name) {
	const TdPlantSmashRow *r = td_plant_smash_row(name);
	return r ? r->spike : -1.0f;
}

#endif /* TD_PLANT_SMASH_H */
