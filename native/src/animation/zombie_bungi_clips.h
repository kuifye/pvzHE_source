/* 蹦极系（Bungi / BungiBin / BungiSP / Hypnotist）的动作表 —— v152 手工维护
 *
 * 这四只是同一套骨架（Hypnotist 就是蹦极换皮，只是抓完之后改成「催眠」）。
 * `.res` 里的 clip：
 *   Idle  0..19  挂在绳上晃
 *   Drop  20..28 倒挂着往下探
 *   Grab  29..43 俯身去抱植物
 *   Hold  44..53 蹲住抱稳
 *   Raise 54..66 抱着往上升
 *   （BungiBin 另有 Down 29..43 / DownIdle 44..63 —— 垃圾箱版会在地上停一段）
 *
 * ZSPR 里这几只只有一个槽（Idle），之前运行时靠 bungi_t/bungi_z 插高度、
 * 姿势一直停在 Idle。这份表把另外四条登记出来，配合 ZS_BUNGI_* 显示态
 * 让整套动作真正播出来。素材由 tools/bake_bungi_clips.py 烘。
 *
 * 所有条与各自的 Idle **同 cell、同 origin**，运行时直接用 ZSPR 的
 * ref_cx / foot_y / ref_h 定位即可。
 */
#ifndef ZOMBIE_BUNGI_CLIPS_H
#define ZOMBIE_BUNGI_CLIPS_H

typedef struct {
	const char *file;
	int frames;
	float fps;
} ZBungiClip;

typedef struct {
	const char *folder;
	ZBungiClip drop;
	ZBungiClip grab;
	ZBungiClip hold;
	ZBungiClip raise;
} ZBungiSet;

#define ZBUNGI_COUNT 4

static const ZBungiSet ZBUNGI[ZBUNGI_COUNT] = {
	{ "ZombieBungi",
	  { "zombies/ZombieBungi/ZombieBungi_Drop.png",   9, 12.0f },
	  { "zombies/ZombieBungi/ZombieBungi_Grab.png",  15, 12.0f },
	  { "zombies/ZombieBungi/ZombieBungi_Hold.png",  10, 12.0f },
	  { "zombies/ZombieBungi/ZombieBungi_Raise.png", 13, 12.0f } },

	{ "ZombieBungiBin",
	  { "zombies/ZombieBungiBin/ZombieBungiBin_Drop.png",   9, 12.0f },
	  { "zombies/ZombieBungiBin/ZombieBungiBin_Grab.png",  15, 12.0f },
	  { "zombies/ZombieBungiBin/ZombieBungiBin_Hold.png",  10, 12.0f },
	  { "zombies/ZombieBungiBin/ZombieBungiBin_Raise.png", 13, 12.0f } },

	{ "ZombieBungiSP",
	  { "zombies/ZombieBungiSP/ZombieBungiSP_Drop.png",   9, 12.0f },
	  { "zombies/ZombieBungiSP/ZombieBungiSP_Grab.png",  15, 12.0f },
	  { "zombies/ZombieBungiSP/ZombieBungiSP_Hold.png",  10, 12.0f },
	  { "zombies/ZombieBungiSP/ZombieBungiSP_Raise.png", 13, 12.0f } },

	{ "ZombieHypnotist",
	  { "zombies/ZombieHypnotist/ZombieHypnotist_Drop.png",   9, 12.0f },
	  { "zombies/ZombieHypnotist/ZombieHypnotist_Grab.png",  15, 12.0f },
	  { "zombies/ZombieHypnotist/ZombieHypnotist_Hold.png",  10, 12.0f },
	  { "zombies/ZombieHypnotist/ZombieHypnotist_Raise.png", 13, 12.0f } },
};

#endif
