/* 灰烬死亡动画表 —— 由 tools/bake_ash_clips.py 生成，勿手改。
 *
 * 原作 ashScene：爆炸致死时在僵尸位置实例化的一次性动画
 * （TowerDefenseManager.CreateCharacterAshEffect），播 "Idle"：
 * 焦黑身体 -> 身体化灰成堆 -> 只剩脑袋 -> 脑袋掉下来 -> 一地灰。
 * 共 6 套（General / Imp / Digger / Gargantuar / Catapult / Zamboni），
 * 同体型复用一套；Digger 另有 IdleNoAxe（镐已掉落）。
 *
 * 画布是原作舞台坐标系按 ASH_REF_H 降采样后的像素；
 * stage_w / stage_h 保存原作舞台尺寸，运行时用以还原烘焙比例。
 */
#ifndef ZOMBIE_ASH_CLIPS_H
#define ZOMBIE_ASH_CLIPS_H

#define ZASH_REF_H 150.0f
#define ZASH_GENERAL     0
#define ZASH_IMP         1
#define ZASH_DIGGER      2
#define ZASH_GARGANTUAR  3
#define ZASH_CATAPULT    4
#define ZASH_ZAMBONI     5
#define ZASH_COUNT       6

typedef struct {
	const char *file;
	int   frames;
	float fps;
	float cell_w, cell_h;
	float stage_w, stage_h, foot_y, ref_cx;
} ZAshClip;

typedef struct {
	ZAshClip idle;        /* 常规（含镐 / 载具） */
	ZAshClip idle_no_axe;/* Digger 专用：镐已掉落，frames=0 表示没有 */
} ZAshSet;

static const ZAshSet ZASH[ZASH_COUNT] = {
	{ { "effects/ash/ZombieGeneralAsh_Idle.png", 43, 15.000f, 117.0f, 158.0f, 88.0f, 119.0f, 151.36f, 55.84f },
	  { 0 } },
	{ { "effects/ash/ZombieImpAsh_Idle.png", 35, 15.000f, 120.0f, 180.0f, 63.0f, 95.0f, 151.58f, 61.90f },
	  { 0 } },
	{ { "effects/ash/ZombieDiggerAsh_Idle.png", 37, 15.000f, 126.0f, 157.0f, 102.0f, 127.0f, 149.58f, 70.41f },
	  { "effects/ash/ZombieDiggerAsh_IdleNoAxe.png", 37, 15.000f, 117.0f, 157.0f, 94.0f, 127.0f, 149.58f, 62.86f } },
	{ { "effects/ash/ZombieGargantuarAsh_Idle.png", 43, 12.000f, 124.0f, 154.0f, 165.0f, 206.0f, 150.26f, 66.76f },
	  { 0 } },
	{ { "effects/ash/ZombieCatapultAsh_Idle.png", 30, 12.000f, 194.0f, 173.0f, 189.0f, 168.0f, 151.37f, 98.03f },
	  { 0 } },
	{ { "effects/ash/ZombieZamboniAsh_Idle.png", 54, 15.000f, 211.0f, 155.0f, 234.0f, 172.0f, 149.59f, 84.76f },
	  { 0 } },
};

#endif /* ZOMBIE_ASH_CLIPS_H */
