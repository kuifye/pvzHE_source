/* td_zombie_alias.h —— 挑战关引用的「护甲/皮肤变体」名 -> 已实现僵尸
 *
 * 杂交版 0.30 的挑战关里刷出一批 td_zombie.h（199 种配置全集）没有收录的
 * 名字，绝大多数是「基础僵尸 + 头盔/路障/铁桶/铁门」的临时变体。
 * 旧行为是 td_zombie_find() 一律回退 ZombieNormal，于是橄榄球/气球/巨人
 * 全部变成普通僵尸。这里按「剥掉装饰后缀、保留本体」映射到最接近的
 * 已实现类型；护甲数值本就属于装饰层，映射后不再单独叠加。
 *
 * 本表由 tools/gen_challenge_level.py 的 alias 审计生成后固定，属手写层，
 * 不与 TD_ZOMBIE_DEFS（自动生成）混在一起。 */
#ifndef TD_ZOMBIE_ALIAS_H
#define TD_ZOMBIE_ALIAS_H

typedef struct { const char *from; const char *to; } TDZombieAlias;
static const TDZombieAlias TD_ZOMBIE_ALIASES[] = {
	{ "ZombieBalloonColourBlackHelmet", "ZombieBalloonColour" },
	{ "ZombieBalloonColourBucket", "ZombieBalloonColour" },
	{ "ZombieBalloonColourCone", "ZombieBalloonColour" },
	{ "ZombieBalloonColourSpecialHelmet", "ZombieBalloonColour" },
	{ "ZombieDolphiSNHelmet", "ZombieDolphinrider" },
	{ "ZombieDolphinriderHelmet", "ZombieDolphinrider" },
	{ "ZombieDuckBucket", "ZombieDuck" },
	{ "ZombieDuckCone", "ZombieDuck" },
	{ "ZombieDuckHelmet", "ZombieDuck" },
	{ "ZombieFlagBucket", "ZombieFlag" },
	{ "ZombieFootballSpecial", "ZombieFootball" },
	{ "ZombieGargantuarBucket", "ZombieGargantuar" },
	{ "ZombieGargantuarRedEyesSpecialHelmet", "ZombieGargantuarRedEyes" },
	{ "ZombieGargantuarScreendoor", "ZombieGargantuar" },
	{ "ZombieImpBucket", "ZombieImp" },
	{ "ZombieImpCone", "ZombieImp" },
	{ "ZombieImpHelmet", "ZombieImp" },
	{ "ZombieImphacker", "ZombieImp" },
	{ "ZombieJackboxSpecialHelmet", "ZombieJackbox" },
	{ "ZombieJacksonBlackHelmet", "ZombieJackson" },
	{ "ZombieJacksonHelmet", "ZombieJackson" },
	{ "ZombieJacksonXBlackHelmet", "ZombieJackson" },
	{ "ZombieNormalSpecialHelmet", "ZombieNormal" },
	{ "ZombiePogoBucket", "ZombiePogo" },
	{ "ZombiePogoCone", "ZombiePogo" },
	{ "ZombiePogoballHelmet", "ZombiePogoball" },
	{ "ZombiePolevaulterBlackHelmet", "ZombiePolevaulter" },
	{ "ZombiePolevaulterCone", "ZombiePolevaulter" },
};
#define TD_ZOMBIE_ALIAS_COUNT ((int)(sizeof(TD_ZOMBIE_ALIASES)/sizeof(TD_ZOMBIE_ALIASES[0])))

static const char *td_zombie_alias(const char *name) {
	if (!name) return 0;
	for (int i = 0; i < TD_ZOMBIE_ALIAS_COUNT; i++)
		if (strcmp(TD_ZOMBIE_ALIASES[i].from, name) == 0) return TD_ZOMBIE_ALIASES[i].to;
	return 0;
}

#endif /* TD_ZOMBIE_ALIAS_H */
