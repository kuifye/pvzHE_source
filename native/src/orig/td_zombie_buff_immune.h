/* td_zombie_buff_immune.h —— 由 tools/gen_zombie_buff_immune.py 生成，勿手改。
 *
 * 杂交版 TowerDefenseZombie*.res 的 unUseBuffFlags 原样搬运：位定义见
 * TowerDefenseEnum.cs 的 CHARACTER_BUFF_FLAGS，负数表示「按位取反后全免」，
 * 所以判定必须用 `flags & bit`（-1 & 2 == 2，-4097 & 4096 == 0）。
 *
 * 只收录配置里真的写了这个字段的 70 种；其余一律 0 = 什么都吃。
 * 数据源：Asset/Anime/Character/Zombie/<章节>/<种类>/Config/TowerDefenseZombie*.res
 */
#ifndef TD_ZOMBIE_BUFF_IMMUNE_H
#define TD_ZOMBIE_BUFF_IMMUNE_H

#include <string.h>

/* CHARACTER_BUFF_FLAGS（TowerDefenseEnum.cs:80），名字与游戏源码一致。 */
#define TD_BUF_ICESPEEDDOWN   1
#define TD_BUF_FROZEN         2
#define TD_BUF_BUTTER         4
#define TD_BUF_HYPNOSES       8
#define TD_BUF_REDHEAT       16
#define TD_BUF_DIZZINESS     32
#define TD_BUF_POISONING     64
#define TD_BUF_GARLIC       128
#define TD_BUF_SLEEP        256
#define TD_BUF_BLOW         512
#define TD_BUF_CHERRY      1024
#define TD_BUF_SQUID       2048
#define TD_BUF_EMP         4096
#define TD_BUF_MAGIC_IMMOBILIZE 8192
#define TD_BUF_ALL         (-1)

typedef struct {
	const char *name;
	int flags;
} TdBuffImmune;

#define TD_ZOMBIE_BUFF_IMMUNE_COUNT 70

static const TdBuffImmune TD_ZOMBIE_BUFF_IMMUNE[TD_ZOMBIE_BUFF_IMMUNE_COUNT] = {
	{ "ZombieAircraft", 6 },
	{ "ZombieAngel", 8198 },
	{ "ZombieBalloon", 6 },
	{ "ZombieBalloonBomb", 6 },
	{ "ZombieBalloonColour", 6 },
	{ "ZombieBalloonJackson", 6 },
	{ "ZombieBed", 7 },
	{ "ZombieBobsledTeam", 7 },
	{ "ZombieBoss", 1020 },
	{ "ZombieBossDave", 1020 },
	{ "ZombieBossEdgarII", -1 },
	{ "ZombieBungi", 640 },
	{ "ZombieBungiBin", 640 },
	{ "ZombieBungiSP", 640 },
	{ "ZombieCatWinterMelonCat", 3 },
	{ "ZombieChess", 6 },
	{ "ZombieChessHypnoShroomGhost", 6 },
	{ "ZombieDancerFire", 19 },
	{ "ZombieDigger", 6 },
	{ "ZombieDiggerGatlingPea", 6 },
	{ "ZombieDiggerPotatoMine", 6 },
	{ "ZombieDiscoFire", 19 },
	{ "ZombieDuckRider", 7 },
	{ "ZombieEvoker", -1 },
	{ "ZombieGargantuarGD", 8192 },
	{ "ZombieGargantuarZamboni", 135 },
	{ "ZombieGargantuarZamboniRedEyes", 135 },
	{ "ZombieHypnotist", 8832 },
	{ "ZombieImpCloud", 6 },
	{ "ZombieImpDiggerSpike", 6 },
	{ "ZombieImpSkeleton", -1 },
	{ "ZombieMagicSoul", -1 },
	{ "ZombieMagicYeti", 8192 },
	{ "ZombieMagnetron", 7 },
	{ "ZombieNecromancer", -1 },
	{ "ZombieNecromancerB", -1 },
	{ "ZombieNecromancerG", -1 },
	{ "ZombieNormalFireTallnut", 3 },
	{ "ZombieNormalFirenut", 19 },
	{ "ZombieNormalIceTallnut", 3 },
	{ "ZombieNormalIcenut", 3 },
	{ "ZombieNormalJalatorch", 19 },
	{ "ZombieNormalSnowPea", 3 },
	{ "ZombieNormalWinterMelon", 3 },
	{ "ZombiePaperYeti", 3 },
	{ "ZombiePogo", 38 },
	{ "ZombiePogoDancer", 38 },
	{ "ZombiePogoJackson", 38 },
	{ "ZombiePogoball", 38 },
	{ "ZombieQX", -4097 },
	{ "ZombieRobot", -4097 },
	{ "ZombieSeaDemon", -1 },
	{ "ZombieShadowBlack", 7 },
	{ "ZombieSiren", -1 },
	{ "ZombieSkeleton", -1 },
	{ "ZombieSkeletuar", -1 },
	{ "ZombieSleepMage", 8199 },
	{ "ZombieSnailShell", 143 },
	{ "ZombieSwanRider", 7 },
	{ "ZombieTimeMage", 8199 },
	{ "ZombieUfo", -4097 },
	{ "ZombieVampire", 8192 },
	{ "ZombieWorker", 6 },
	{ "ZombieYetiBobsledTeam", 2991 },
	{ "ZombieYetiDigger", 6 },
	{ "ZombieYetiFootball", 19 },
	{ "ZombieZamboni", 7 },
	{ "ZombieZamboniGatlingPea", 7 },
	{ "ZombieZamboniIceShroom", 7 },
	{ "ZombieZambonipult", 7 },
};

/* 名字 -> 免疫位；没收录返回 0（什么都吃）。 */
static inline int td_zombie_buff_flags(const char *name) {
	int i;
	if (!name) return 0;
	for (i = 0; i < TD_ZOMBIE_BUFF_IMMUNE_COUNT; ++i) {
		if (!strcmp(TD_ZOMBIE_BUFF_IMMUNE[i].name, name))
			return TD_ZOMBIE_BUFF_IMMUNE[i].flags;
	}
	return 0;
}

/* 单点判定：该僵尸是否免疫 bit 这一类 buff。 */
static inline int td_zombie_immune(const char *name, int bit) {
	return (td_zombie_buff_flags(name) & bit) != 0;
}

#endif
