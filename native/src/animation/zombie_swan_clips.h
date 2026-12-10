/* v323：白天鹅（ZombieSwanRider）的升空姿态。
 *
 * 图鉴「白天鹅僵尸」第②条：「承载僵尸后 / 天鹅血量低于 1000 时，会升到
 * 空中，作为空中单位继续前行」。pck 里这只本来就有完整的 9 条 clip
 * （Walk / Idle / Fly / Jump / Rise / RiseWater / Swim / OutWater / Death），
 * 但移植版的 ZSPR 只登记了 Walk 与 Death 两条，于是 z->air 之后仍然播
 * 走路 —— 场上表现就是「一只站着走路的天鹅整体上移 54px 飘到半空」。
 *
 * 这里只登记 Fly 一条：升空后整条替换，不再叠地面 body。素材由
 * tools 侧的烘焙流程按 ZSPR 同名 cell（248x340）缩放写入
 * native/assets/game/zombies/ZombieSwanRider/ZombieSwanRider_Fly.png。
 *
 * 关键口径：**这条素材自带离地**。cell 340 高里 Walk 脚底 y=273、
 * Fly 脚底 y=203，相差 70px；所以 zombie_render_foot() 对这类角色
 * 必须跳过通用 54px 的 air 抬升，否则就是抬两次。
 *
 * 本头文件只被 zombie_sprite.c 包含，且必须排在 zombie_balloon_clips.h
 * 之后（复用它的 ZBClip 结构与绘制辅助）。
 */
#ifndef ZOMBIE_SWAN_CLIPS_H
#define ZOMBIE_SWAN_CLIPS_H

typedef struct {
	const char *folder;
	ZBClip fly;      /* 升空后的飞行循环 */
} ZSwanSet;

#define ZSWAN_COUNT 1

static const ZSwanSet ZSWAN[ZSWAN_COUNT] = {
	{ "ZombieSwanRider",
	  { "zombies/ZombieSwanRider/ZombieSwanRider_Fly.png", 19, 12.0f, 1 } },
};

static const ZSwanSet *zombie_swan_set(const char *folder) {
	if (!folder) return 0;
	for (int i = 0; i < ZSWAN_COUNT; ++i)
		if (ZSWAN[i].folder && !strcmp(ZSWAN[i].folder, folder))
			return &ZSWAN[i];
	return 0;
}

#endif
