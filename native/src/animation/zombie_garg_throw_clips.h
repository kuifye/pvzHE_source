/* 巨人投掷（Fire）素材登记表 —— v152 手工维护（不是自动生成）
 *
 * 名字叫 Fire，但**不是着火**。0.30.0 的 `ZombieGargantuar.res` 时间轴是
 *   Idle 0..21 / Walk 22..70 / Smash 71..103 / Fire 104..137 / Death 138..196
 * 而原版 PvZ1 的 `Zombie_gargantuar.reanim` 是
 *   anim_idle 0..22 / anim_walk 22..71 / anim_smash 71..104 /
 *   anim_throw 104..138 / anim_death 138..197
 * 段段对齐 —— `Fire` 就是当年的 `anim_throw`，改名的原因是这一段里有个
 * anime 事件叫 `fire`（绝对帧 129 = clip 内第 25 帧），场景里
 *   fireAnimeClip = Fire、impFireEvent = fire、impThrowDamagePointName = ThrowImp
 * 三条绑在一起，`fire` 事件触发时把小鬼抛出去。
 *
 * 普通僵尸（ZombieNormal / ZombieFootball）都没有 Fire clip，只有巨人系有。
 *
 * 运行时的投掷行为（ZS_GARG_THROW → 第 25 帧 spawn_imp）还没接，所以本文件
 * 现在的作用只有两个：
 *   1. 把四条的帧数告诉 native/package_data.py，让它按 4 帧一页切开；
 *   2. 留一张运行时将来查的表。
 *
 * v225（2026-11-12）已接上第 2 条：`battle_zombies.c::zombie_try_garg_throw()`
 * 用 ZS_GARG_THROW 状态播这条 Fire 剪辑，`zombie_sprite.c` 用
 * `zombie_garg_throw_clip()` 按 folder 查表取 file/frames/fps/event_frame，
 * 第 event_frame 帧（=25）才真正放出小鬼。**表的 frames 必须是该条 PNG
 * 的原始帧数**（页=4 帧，靠 frames 算页号），加条目时先核对宽高比。
 * 未登记进来的巨人变体（红眼 / 铲子 / 钻石…）的 Fire 素材尺寸与身体条
 * 不一致（例如 RedEyes 是 149px 格、身体条 377px），不能直接套用，暂时
 * 只抛小鬼不播动作表 —— 要补得先按身体 cell 重烘那一条。
 *
 * 格子：四条都是 377x391（与各自的身体条同 cell）；基础巨人那条落盘是
 * 342x355（它的身体条本身就烘到 342x355）。运行时按 ZSPR 的
 * ref_cx / foot_y / ref_h 定位即可，不需要单独记锚点。
 */
#ifndef ZOMBIE_GARG_THROW_CLIPS_H
#define ZOMBIE_GARG_THROW_CLIPS_H

#include <stdio.h>
#include <string.h>

typedef struct {
	const char *file;
	int frames;
	float fps;
	int loop;
	int event_frame;   /* 本地帧号：出 fire 事件、抛小鬼的那一帧 */
} ZGargThrowClip;

#define ZGARG_THROW_COUNT 4

static const ZGargThrowClip ZGARG_THROW[ZGARG_THROW_COUNT] = {
	{ "zombies/ZombieGargantuar/ZombieGargantuar_Fire.png", 34, 12.0f, 0, 25 },
	{ "zombies/ZombieGargantuarPresentBox/ZombieGargantuarPresentBox_Fire.png", 34, 12.0f, 0, 25 },
	{ "zombies/ZombieGargantuarWallnutZ/ZombieGargantuarWallnutZ_Fire.png", 34, 12.0f, 0, 25 },
	{ "zombies/ZombieGargantuarGloompult/ZombieGargantuarGloompult_Fire.png", 34, 12.0f, 0, 25 },
};

/* 按僵尸的 ZSPR folder 名查投掷条（folder = "ZombieGargantuar" 等）。
 * 约定素材路径 = zombies/<folder>/<folder>_Fire.png；表外的变体返回 NULL，
 * 调用方据此退回「不播动作、直接抛小鬼」。 */
static inline const ZGargThrowClip *zombie_garg_throw_clip(const char *folder) {
	char want[192];
	if (!folder || !folder[0]) return 0;
	int n = snprintf(want, sizeof(want), "zombies/%s/%s_Fire.png", folder, folder);
	if (n <= 0 || n >= (int)sizeof(want)) return 0;
	for (int i = 0; i < ZGARG_THROW_COUNT; ++i)
		if (!strcmp(ZGARG_THROW[i].file, want)) return &ZGARG_THROW[i];
	return 0;
}

#endif
