/* v324c：植物头僵尸（僵尸三线豌豆射手 ZombieNormalThreePeater）的
 * 待机与开火姿态。
 *
 * 为什么需要
 * ----------
 * 这只僵尸每 1.5s 朝植物射一发豌豆（zombie_fire_policy.h），但 ZSPR 只
 * 登记了 Walk1/Walk2/Eat/Death1/Death2 —— 站着不动时只能播走路循环，
 * 开火时三个豌豆头也不张嘴，玩家看到的是「三个头挂着走路、豌豆凭空飞出」。
 * pck 里这只本来就有 Idle1(29f) / Idle2(15f) / HeadFire1..3，合成脚本
 * （tools/compose_plant_zombies.py 的 ATTACK_SPECS）已经把它们烘成
 * <Variant>_Idle1.png 与 <Variant>_Attack.png（整帧条，头已画进帧里）。
 *
 * 为什么用整帧条而不是分层
 * ------------------------
 * 这只僵尸的 armor 是空串（没有护甲层），分层路径唯一的额外图层是
 * __planthead。整帧条少两次取页、少一次原子提交，缺页时也不会有
 * 「身体在、头没了」的中间态。分层仍然用于 Walk/Eat/Death。
 *
 * 时间轴：Attack 是 13 帧 @12fps = 1.083s 一次性；Idle1 是循环。
 * 计时字段 z->pea_atk_t 由 battle_zombie_fire.c 在发射那一帧置位，
 * 只影响表现，不参与移动/伤害（attacking 会停住僵尸，不能用）。
 */
#ifndef ZOMBIE_PEA_CLIPS_H
#define ZOMBIE_PEA_CLIPS_H

typedef struct {
	const char *folder;
	ZBClip idle;     /* 站立待机（循环） */
	ZBClip attack;   /* 开火：三个头同时张嘴（一次性） */
} ZPeaSet;

#define ZPEA_COUNT 1
#define ZPEA_ATTACK_FRAMES 13
#define ZPEA_ATTACK_FPS    12.0f
#define ZPEA_ATTACK_SEC    ((float)ZPEA_ATTACK_FRAMES / ZPEA_ATTACK_FPS)

static const ZPeaSet ZPEA[ZPEA_COUNT] = {
	{ "ZombieNormalThreePeater",
	  { "zombies/ZombieNormalThreePeater/ZombieNormalThreePeater_Idle1.png",
	    29, 12.0f, 1 },
	  { "zombies/ZombieNormalThreePeater/ZombieNormalThreePeater_Attack.png",
	    ZPEA_ATTACK_FRAMES, ZPEA_ATTACK_FPS, 0 } },
};

static const ZPeaSet *zombie_pea_set(const char *folder) {
	if (!folder) return 0;
	for (int i = 0; i < ZPEA_COUNT; ++i)
		if (ZPEA[i].folder && !strcmp(ZPEA[i].folder, folder))
			return &ZPEA[i];
	return 0;
}

#endif
