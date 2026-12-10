/* sfx_plant_table.h —— 生成物，勿手改
 * 来源：tools/gen_plant_sfx.py（读 pck 里的 ExplodeDefinition.res）
 * 语义：植物的「爆炸音」显式覆盖表。表里没有 = 用默认 ExplodeCherrybomb；
 *       火焰型（整行/整列/十字/斜线）由 audio_sfx_explode_for() 判成 ExplodeJalapeno。
 */
#ifndef SFX_PLANT_TABLE_H
#define SFX_PLANT_TABLE_H

typedef struct {
	const char *plant;   /* TD_PLANTS[].saveName */
	const char *sfx;     /* 音频逻辑名 */
} SfxPlantSound;

#define SFX_PLANT_SOUND_COUNT 10u

static const SfxPlantSound SFX_PLANT_SOUND[SFX_PLANT_SOUND_COUNT] = {
	{ "PlantDoomShroom", "ExplodeDoomShroom" },
	{ "PlantDoomShroomF", "ExplodeDoomShroom" },
	{ "PlantDoomShroomGar", "ExplodeDoomShroom" },
	{ "PlantDoomTanglekelp", "ExplodeDoomShroom" },
	{ "PlantHypnoDoomShroom", "ExplodeDoomShroom" },
	{ "PlantIceSunMine", "MineExplosion" },
	{ "PlantMagnetMine", "MineExplosion" },
	{ "PlantPotatoMine", "MineExplosion" },
	{ "PlantSunMine", "MineExplosion" },
	{ "PlantTabooDoomShroom", "ExplodeDoomShroom" },
};

#endif /* SFX_PLANT_TABLE_H */
