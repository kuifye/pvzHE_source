/* 小鬼抛掷动画的素材登记表 —— v152 手工维护（不是自动生成）
 *
 * 背景：巨人（ZombieGargantuar）自身**没有**投掷动作。它的 .res 只有
 * Idle / Walk / Smash / Fire / Death / WaterDeath 六个 clip；原作里
 * 「抛小鬼」是纯数据驱动的：ZombieGargantuarDamagePointThrowImp.res 是
 * 一个 damagePoint（damagePersontage 0.5，即半血），而且
 *   animeEffect            = None
 *   animeFliterClose       = Zombie_outerarm_lower
 * 也就是说触发时既不播额外动画、也不换整套姿势。
 *
 * 真正有动作的是小鬼自己：ZombieImp.res 里有
 *   Fly   16 帧（翻滚飞行）
 *   Land   6 帧（落地缓冲 -> 恢复站立）
 * 这两条之前从没烘进资源，所以现在「抛小鬼」的表现是：巨人背上那只原地
 * 消失（切 __noimp 条），前方一格凭空冒出一只站着走的小鬼，中间没有飞行。
 *
 * 本文件现在的作用只有一个：把这两条的帧数告诉 native/package_data.py，
 * 让打包器按 4 帧一页切开（否则它会把整条 PNG 当普通图片原样拷贝，运行时
 * 按 <stem>__partNNN.png 一页都找不到）。
 *
 * 运行时行为（ZS_IMP_FLY / ZS_IMP_LAND 显示态 + 抛物线位移）还没接，
 * 所以本头文件目前**没有被任何 .c include**，不影响编译。
 * 接的时候照 zombie_balloon_clips.h 的做法：include 进来，用下标查表，
 * 逐帧按 ZSPR[ZombieImp] 的 ref_cx / foot_y / ref_h 定位即可
 * —— Fly / Land 与 Walk 共用同一张符号画布，落盘后又都缩到同一格
 * （111x156），所以锚点可以直接复用，不需要单独记。
 */
#ifndef ZOMBIE_IMP_CLIPS_H
#define ZOMBIE_IMP_CLIPS_H

typedef struct {
	const char *file;
	int frames;
	float fps;
	int loop;
} ZImpClip;

/* 下标即将来的 ZS_IMP_* 值 */
#define ZIMP_FLY   0
#define ZIMP_LAND  1
#define ZIMP_COUNT 2

static const ZImpClip ZIMP_THROW[ZIMP_COUNT] = {
	{ "zombies/ZombieImp/ZombieImp_Fly.png", 16, 12.0f, 0 },
	{ "zombies/ZombieImp/ZombieImp_Land.png", 6, 12.0f, 0 },
};

#endif
