/* sfx_splat_table.h —— 生成物，勿手改
 * 来源：tools/gen_splat_table.py（读 pck 内 Projectile/*.tres 的 splatAudio）
 *
 * 原作 BulletField.PlaySplatData() 命中时直接播这颗弹丸的 splatAudio。
 * 只有写了该字段的弹种才在表里；查不到 = 走 SplatNormal0..2 随机。
 *
 * 覆盖 13 / 46 个弹种（其余 .tres 没写 splatAudio，或该弹种 native 未接入）。
 */
#ifndef SFX_SPLAT_TABLE_H
#define SFX_SPLAT_TABLE_H

typedef struct {
	const char *ptype;   /* TD_PROJECTILES[].name */
	const char *sfx;     /* 逻辑音名（AudioResource.json 口径） */
} SfxSplatEntry;

#define SFX_SPLAT_COUNT 13u

static const SfxSplatEntry SFX_SPLAT_TABLE[SFX_SPLAT_COUNT] = {
	{ "CabbageCob", "ProjectileHit" },
	{ "FirePea", "Ignite" },
	{ "FirePeaS", "Ignite" },
	{ "GoldPea", "Ignite" },
	{ "IceFirePea", "Ignite" },
	{ "Melon", "MelonImpact" },
	{ "Nut", "MelonImpact" },
	{ "PowShroom", "ExplodeCherrybomb" },
	{ "SpikeMelon", "MelonImpact" },
	{ "Sun", "ExplodeCherrybomb" },
	{ "WhiteFirePea", "Ignite" },
	{ "WinterMelon", "MelonImpact" },
	{ "WinterMelonX", "MelonImpact" },
};

#endif /* SFX_SPLAT_TABLE_H */
