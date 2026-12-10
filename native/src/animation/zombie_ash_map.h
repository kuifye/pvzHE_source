/* 僵尸 type -> 灰烬场景套编号 —— 由 tools/bake_ash_clips.py 生成，勿手改。
 *
 * 下标 = TD_ZOMBIE_DEFS[type]，值 = ZASH_* 编号；-1 表示原作该配置
 * 没有 ashScene，仍走 EFFECT_ASH 纯黑剪影兜底（见 DestroyComponent.cs）。
 * 来源：pck 内每个 Config/TowerDefenseZombie*.res 的 ashScene 明文路径；
 * 变体先按 ZSPR.folder 回退，最后按体型关键字兜底。
 */
#ifndef ZOMBIE_ASH_MAP_H
#define ZOMBIE_ASH_MAP_H
#include "zombie_ash_clips.h"

#define ZASH_MAP_COUNT 199

static const signed char ZASH_MAP[ZASH_MAP_COUNT] = {
	 0,  0,  0,  0,  0,  3,  0,  0,  0,  0,  0,  0,
	 0,  4,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
	 0,  0,  0,  4,  4,  0,  0,  0,  0,  0,  0,  2,
	 2,  2,  0,  0,  3,  0,  0,  0,  0,  0,  0,  0,
	 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
	 3,  3,  3,  0,  1,  1,  1,  0,  3,  3,  3,  3,
	 3,  3,  3,  3,  3,  3,  3,  3,  3,  0,  0,  0,
	 0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,
	 1,  1,  1,  1,  1,  1,  0,  0,  0,  0,  0,  0,
	 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
	 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
	 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
	 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
	 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
	 0,  0,  0,  0,  0,  0,  0,  0,  0,  3,  0,  0,
	 0,  0,  0,  0,  0,  0,  0,  0,  1,  0,  0,  0,
	 0,  2,  0,  5,  5,  5,  4,
};

#endif /* ZOMBIE_ASH_MAP_H */
