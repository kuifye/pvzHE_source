/* 自动生成，勿手改 —— 由 tools/gen_levels.py 从 pck 内关卡 json 生成
 * 范围：Chapter1~Chapter10 主线（排除 _D 难度变体）
 */
#ifndef TD_LEVELS_DATA_H
#define TD_LEVELS_DATA_H
#include "td_level.h"

/* ---- Ch1 Level1_1 : Sun=300/6s/50 Wave=5 Map=FrontlawnEmpty Bank=Choose Lines=0x04 --*/
static const TowerDefenseLevelSpawnConfig L1_1_W1[] = { { "ZombieNormal", 3, 2 } };
static const TowerDefenseLevelSpawnConfig L1_1_W2[] = { { "ZombieNormal", 3, 3 } };
static const TowerDefenseLevelSpawnConfig L1_1_W3[] = { { "ZombieNormal", 3, 3 } };
static const TowerDefenseLevelSpawnConfig L1_1_W4[] = { { "ZombieNormal", 3, 4 } };
static const TowerDefenseLevelSpawnConfig L1_1_W5[] = { { "ZombieNormal", 3, 6 } };
static const TowerDefenseLevelWaveConfig L1_1_WAVES[] = {
	{ L1_1_W1, 1, 0 },
	{ L1_1_W2, 1, 0 },
	{ L1_1_W3, 1, 0 },
	{ L1_1_W4, 1, 0 },
	{ L1_1_W5, 1, 0 },
};

/* ---- Ch1 Level1_2 : Sun=500/12s/50 Wave=7 Map=FrontlawnEmpty Bank=Choose Lines=0x0E --*/
/* v238: W3 drop conehead -> 2 normal; W4=2n+1cone; W5=4n+1cone; W6=3n+2cone; W7=2n+3cone. W1/W2 unchanged. */
static const TowerDefenseLevelSpawnConfig L1_2_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_2_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_2_W3[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_2_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_2_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_2_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_2_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelWaveConfig L1_2_WAVES[] = {
	{ L1_2_W1, 1, 0 },
	{ L1_2_W2, 1, 0 },
	{ L1_2_W3, 1, 0 },
	{ L1_2_W4, 2, 0 },
	{ L1_2_W5, 2, 0 },
	{ L1_2_W6, 2, 0 },
	{ L1_2_W7, 2, 0 },
};

/* ---- Ch1 Level1_3 : Sun=500/12s/50 Wave=7 Map=FrontlawnEmpty Bank=Choose Lines=0x0E --*/
/* v233：应维护者要求调易：W3~W6 路障全删；每波梦游僵尸压到 1 只；仅 W7 保留 1 个路障。 */
static const TowerDefenseLevelSpawnConfig L1_3_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_3_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_3_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_3_W4[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L1_3_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_3_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_3_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelWaveConfig L1_3_WAVES[] = {
	{ L1_3_W1, 1, 0 },
	{ L1_3_W2, 1, 0 },
	{ L1_3_W3, 1, 0 },
	{ L1_3_W4, 1, 0 },
	{ L1_3_W5, 2, 0 },
	{ L1_3_W6, 2, 0 },
	{ L1_3_W7, 3, 0 },
};

/* ---- Ch1 Level1_4 : Sun=300/12s/50 Wave=9 Map=FrontlawnEmpty Bank=Choose Lines=0x1F --*/
/* v233：维护者要求砍到 9 波。路障分布 [0,0,0,1,0,1,1,2,3]（W4/W6/W7 各 1、W8=2、W9=3），
 * 普通僵尸与梦游僵尸随波数线性递增（终波 6 普通 + 2 梦游）。W10-12 删除。
 * v240（用户 2026-11-12）：1-4 加怪 —— W4 +1 普通(→4)、W5 +1 路障(→1,首现)、W7 +1 路障(→2)、
 *   W8 +2 路障(→4)、W9 +1 路障(→4)；新路障分布 [0,0,0,1,1,1,2,4,4]。 */
static const TowerDefenseLevelSpawnConfig L1_4_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_4_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_4_W3[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_4_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_4_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_4_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_4_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_4_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_4_W9[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelWaveConfig L1_4_WAVES[] = {
	{ L1_4_W1, 1, 0 },
	{ L1_4_W2, 1, 0 },
	{ L1_4_W3, 1, 0 },
	{ L1_4_W4, 2, 0 },
	{ L1_4_W5, 3, 0 },
	{ L1_4_W6, 3, 0 },
	{ L1_4_W7, 3, 0 },
	{ L1_4_W8, 3, 0 },
	{ L1_4_W9, 3, 0 },
};
/* ---- Ch1 Level1_5 : Sun=300/12s/50 Wave=12 Map=Frontlawn Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L1_5_W1[] = { { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig L1_5_W2[] = { { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig L1_5_W3[] = { { "ZombieNormal", -1, 6 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_5_W4[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_5_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_5_W6[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L1_5_W7[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L1_5_W8[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L1_5_W9[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L1_5_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_5_W11[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L1_5_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 9 } };
static const TowerDefenseLevelWaveConfig L1_5_WAVES[] = {
	{ L1_5_W1, 1, 0 },
	{ L1_5_W2, 1, 0 },
	{ L1_5_W3, 2, 0 },
	{ L1_5_W4, 4, 0 },
	{ L1_5_W5, 4, 0 },
	{ L1_5_W6, 5, 0 },
	{ L1_5_W7, 5, 0 },
	{ L1_5_W8, 5, 0 },
	{ L1_5_W9, 5, 0 },
	{ L1_5_W10, 5, 0 },
	{ L1_5_W11, 5, 0 },
	{ L1_5_W12, 5, 0 },
};
/* ---- Ch1 Level1_6 : Sun=300/12s/50 Wave=12 Map=Frontlawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L1_6_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_6_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_6_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_6_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_6_W5[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_6_W6[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_6_W7[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_6_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_6_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelWaveConfig L1_6_WAVES[] = {
	{ L1_6_W1, 1, 0 },
	{ L1_6_W2, 1, 0 },
	{ L1_6_W3, 2, 0 },
	{ L1_6_W4, 2, 0 },
	{ L1_6_W5, 2, 0 },
	{ L1_6_W6, 3, 0 },
	{ L1_6_W7, 2, 0 },
	{ L1_6_W8, 3, 0 },
	{ L1_6_W9, 3, 0 },
};
/* ---- Ch1 Level1_7 : Sun=300/12s/25 Wave=12 Map=FrontlawnAfternoon Bank=Choose Lines=0x1F --*/
/* v233：L1_7 出怪数量整体 ×0.75（floor, 下限1），且前五波（W1-W5）移除所有路障(ZombieNormalCone)。 */
static const TowerDefenseLevelSpawnConfig L1_7_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W5[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_7_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W8[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_7_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelWaveConfig L1_7_WAVES[] = {
	{ L1_7_W1, 1, 0 },
	{ L1_7_W2, 1, 0 },
	{ L1_7_W3, 1, 0 },
	{ L1_7_W4, 2, 0 },
	{ L1_7_W5, 1, 0 },
	{ L1_7_W6, 4, 0 },
	{ L1_7_W7, 3, 0 },
	{ L1_7_W8, 5, 0 },
	{ L1_7_W9, 5, 0 },
	{ L1_7_W10, 5, 0 },
	{ L1_7_W11, 3, 0 },
	{ L1_7_W12, 5, 0 },
};
/* ---- Ch1 Level1_8 : Sun=300/12s/25 Wave=15 Map=FrontlawnAfternoon Bank=Choose Lines=0x1F --*/
/* v233：L1_8 砍到 9 波（维护者要求：从 v227 运行期裁剪摘除，改直接手改源表）；
 * W3 普通僵尸 -2（3→1）；每波路障(ZombieNormalCone) -1（原0保持0）；
 * 9 波前每波多彩气球(ZombieBalloonColour) ≤1，W9 出 2 个多彩气球。 */
static const TowerDefenseLevelSpawnConfig L1_8_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_8_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_8_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_8_W4[] = { { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L1_8_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_8_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_8_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_8_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloon", -1, 4 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_8_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelWaveConfig L1_8_WAVES[] = {
	{ L1_8_W1, 1, 0 },
	{ L1_8_W2, 1, 0 },
	{ L1_8_W3, 1, 0 },
	{ L1_8_W4, 1, 0 },
	{ L1_8_W5, 3, 0 },
	{ L1_8_W6, 3, 0 },
	{ L1_8_W7, 3, 0 },
	{ L1_8_W8, 4, 0 },
	{ L1_8_W9, 4, 0 },
};
/* ---- Ch1 Level1_9 : Sun=300/12s/25 Wave=12 Map=FrontlawnAfternoon Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L1_9_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_9_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_9_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_9_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_9_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_9_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_9_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_9_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_9_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_9_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_9_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_9_W12[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelWaveConfig L1_9_WAVES[] = {
	{ L1_9_W1, 1, 0 },
	{ L1_9_W2, 1, 0 },
	{ L1_9_W3, 2, 0 },
	{ L1_9_W4, 2, 0 },
	{ L1_9_W5, 3, 0 },
	{ L1_9_W6, 4, 0 },
	{ L1_9_W7, 5, 0 },
	{ L1_9_W8, 4, 0 },
	{ L1_9_W9, 5, 0 },
	{ L1_9_W10, 5, 0 },
	{ L1_9_W11, 4, 0 },
	{ L1_9_W12, 5, 0 },
};
/* ---- Ch1 Level1_10 : Sun=300/12s/50 Wave=14 Map=FrontlawnAfternoon Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L1_10_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_10_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W9[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W10[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W11[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_10_W12[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 7 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_10_W13[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_10_W14[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieBalloon", -1, 5 } };
static const TowerDefenseLevelWaveConfig L1_10_WAVES[] = {
	{ L1_10_W1, 2, 0 },
	{ L1_10_W2, 2, 0 },
	{ L1_10_W3, 2, 0 },
	{ L1_10_W4, 2, 0 },
	{ L1_10_W5, 3, 0 },
	{ L1_10_W6, 3, 0 },
	{ L1_10_W7, 4, 0 },
	{ L1_10_W8, 5, 0 },
	{ L1_10_W9, 5, 0 },
	{ L1_10_W10, 5, 0 },
	{ L1_10_W11, 6, 0 },
	{ L1_10_W12, 6, 0 },
	{ L1_10_W13, 6, 0 },
	{ L1_10_W14, 6, 0 },
};
/* ---- Ch1 Level1_11 : Sun=300/12s/50 Wave=12 Map=FrontlawnEmpty Bank=Choose Lines=0x1F --*/
/* v234：1-11~1-15 出怪量减少 1/4，沿用 v233 的 L1_7 口径 ——
 * 每个 spawn 条目 num = max(1, floor(num*0.75))，条目数 / 波数均不变。 */
static const TowerDefenseLevelSpawnConfig L1_11_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W8[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W10[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_11_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_11_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelWaveConfig L1_11_WAVES[] = {
	{ L1_11_W1, 1, 0 },
	{ L1_11_W2, 1, 0 },
	{ L1_11_W3, 2, 0 },
	{ L1_11_W4, 2, 0 },
	{ L1_11_W5, 2, 0 },
	{ L1_11_W6, 3, 0 },
	{ L1_11_W7, 4, 0 },
	{ L1_11_W8, 4, 0 },
	{ L1_11_W9, 5, 0 },
	{ L1_11_W10, 4, 0 },
	{ L1_11_W11, 5, 0 },
	{ L1_11_W12, 5, 0 },
};
/* ---- Ch1 Level1_12 : Sun=300/12s/50 Wave=15 Map=FrontlawnEmpty Bank=Choose Lines=0x1F --*/
/* v234：1-11~1-15 出怪量减少 1/4，沿用 v233 的 L1_7 口径 ——
 * 每个 spawn 条目 num = max(1, floor(num*0.75))，条目数 / 波数均不变。 */
static const TowerDefenseLevelSpawnConfig L1_12_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_12_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_12_W15[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelWaveConfig L1_12_WAVES[] = {
	{ L1_12_W1, 1, 0 },
	{ L1_12_W2, 2, 0 },
	{ L1_12_W3, 2, 0 },
	{ L1_12_W4, 3, 0 },
	{ L1_12_W5, 4, 0 },
	{ L1_12_W6, 3, 0 },
	{ L1_12_W7, 5, 0 },
	{ L1_12_W8, 4, 0 },
	{ L1_12_W9, 5, 0 },
	{ L1_12_W10, 3, 0 },
	{ L1_12_W11, 5, 0 },
	{ L1_12_W12, 4, 0 },
	{ L1_12_W13, 5, 0 },
	{ L1_12_W14, 5, 0 },
	{ L1_12_W15, 5, 0 },
};
/* ---- Ch1 Level1_13 : Sun=300/12s/50 Wave=12 Map=FrontlawnEmpty Bank=Choose Lines=0x1F --*/
/* v234：1-11~1-15 出怪量减少 1/4，沿用 v233 的 L1_7 口径 ——
 * 每个 spawn 条目 num = max(1, floor(num*0.75))，条目数 / 波数均不变。 */
static const TowerDefenseLevelSpawnConfig L1_13_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W10[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_13_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieBed", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelWaveConfig L1_13_WAVES[] = {
	{ L1_13_W1, 1, 0 },
	{ L1_13_W2, 1, 0 },
	{ L1_13_W3, 2, 0 },
	{ L1_13_W4, 3, 0 },
	{ L1_13_W5, 3, 0 },
	{ L1_13_W6, 3, 0 },
	{ L1_13_W7, 4, 0 },
	{ L1_13_W8, 5, 0 },
	{ L1_13_W9, 6, 0 },
	{ L1_13_W10, 6, 0 },
	{ L1_13_W11, 6, 0 },
	{ L1_13_W12, 6, 0 },
};
/* ---- Ch1 Level1_14 : Sun=300/12s/50 Wave=15 Map=FrontlawnEmpty Bank=Choose Lines=0x1F --*/
/* v234：1-11~1-15 出怪量减少 1/4，沿用 v233 的 L1_7 口径 ——
 * 每个 spawn 条目 num = max(1, floor(num*0.75))，条目数 / 波数均不变。 */
static const TowerDefenseLevelSpawnConfig L1_14_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_14_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_14_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_14_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_14_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBed", -1, 3 }, { "ZombieNormalSunflower", -1, 3 } };
static const TowerDefenseLevelWaveConfig L1_14_WAVES[] = {
	{ L1_14_W1, 1, 0 },
	{ L1_14_W2, 2, 0 },
	{ L1_14_W3, 2, 0 },
	{ L1_14_W4, 2, 0 },
	{ L1_14_W5, 4, 0 },
	{ L1_14_W6, 3, 0 },
	{ L1_14_W7, 6, 0 },
	{ L1_14_W8, 4, 0 },
	{ L1_14_W9, 6, 0 },
	{ L1_14_W10, 5, 0 },
	{ L1_14_W11, 6, 0 },
	{ L1_14_W12, 5, 0 },
	{ L1_14_W13, 5, 0 },
	{ L1_14_W14, 6, 0 },
	{ L1_14_W15, 6, 0 },
};
/* ---- Ch1 Level1_15 : Sun=300/12s/50 Wave=18 Map=FrontlawnEmpty Bank=Choose Lines=0x1F --*/
/* v234：1-11~1-15 出怪量减少 1/4，沿用 v233 的 L1_7 口径 ——
 * 每个 spawn 条目 num = max(1, floor(num*0.75))，条目数 / 波数均不变。 */
static const TowerDefenseLevelSpawnConfig L1_15_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W6[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W7[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W8[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W9[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W10[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W11[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W12[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W13[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L1_15_W14[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalJalapeno", -1, 4 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_15_W15[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalJalapeno", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L1_15_W16[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_15_W17[] = { { "ZombieNormalPeaShooterSingle", -1, 6 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L1_15_W18[] = { { "ZombieNormalPeaShooterSingle", -1, 6 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieNormalJalapeno", -1, 3 }, { "ZombieNormalWallnut", -1, 5 } };
static const TowerDefenseLevelWaveConfig L1_15_WAVES[] = {
	{ L1_15_W1, 1, 0 },
	{ L1_15_W2, 1, 0 },
	{ L1_15_W3, 2, 0 },
	{ L1_15_W4, 2, 0 },
	{ L1_15_W5, 3, 0 },
	{ L1_15_W6, 3, 0 },
	{ L1_15_W7, 5, 0 },
	{ L1_15_W8, 5, 0 },
	{ L1_15_W9, 6, 0 },
	{ L1_15_W10, 5, 0 },
	{ L1_15_W11, 5, 0 },
	{ L1_15_W12, 6, 0 },
	{ L1_15_W13, 6, 0 },
	{ L1_15_W14, 5, 0 },
	{ L1_15_W15, 5, 0 },
	{ L1_15_W16, 6, 0 },
	{ L1_15_W17, 6, 0 },
	{ L1_15_W18, 5, 0 },
};
/* ---- Ch2 Level2_1 : Sun=300/12s/25 Wave=10 Map=FrontlawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_1_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_1_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_1_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_1_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_1_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_1_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_1_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_1_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_1_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_1_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 6 } };
static const TowerDefenseLevelWaveConfig L2_1_WAVES[] = {
	{ L2_1_W1, 1, 0 },
	{ L2_1_W2, 1, 0 },
	{ L2_1_W3, 2, 0 },
	{ L2_1_W4, 2, 0 },
	{ L2_1_W5, 2, 0 },
	{ L2_1_W6, 2, 0 },
	{ L2_1_W7, 3, 0 },
	{ L2_1_W8, 2, 0 },
	{ L2_1_W9, 3, 0 },
	{ L2_1_W10, 3, 0 },
};

/* ---- Ch2 Level2_2 : Sun=300/12s/25 Wave=14 Map=FrontlawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_2_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_2_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_2_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_2_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_2_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_2_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieJackson", -1, 4 } };
static const TowerDefenseLevelWaveConfig L2_2_WAVES[] = {
	{ L2_2_W1, 1, 0 },
	{ L2_2_W2, 2, 0 },
	{ L2_2_W3, 2, 0 },
	{ L2_2_W4, 2, 0 },
	{ L2_2_W5, 2, 0 },
	{ L2_2_W6, 4, 0 },
	{ L2_2_W7, 3, 0 },
	{ L2_2_W8, 5, 0 },
	{ L2_2_W9, 5, 0 },
	{ L2_2_W10, 5, 0 },
	{ L2_2_W11, 5, 0 },
	{ L2_2_W12, 5, 0 },
	{ L2_2_W13, 5, 0 },
	{ L2_2_W14, 5, 0 },
};
/* ---- Ch2 Level2_3 : Sun=300/12s/25 Wave=14 Map=FrontlawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_3_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_3_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_3_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_3_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_3_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 6 }, { "ZombieFootball", -1, 5 }, { "ZombieJackson", -1, 4 } };
static const TowerDefenseLevelWaveConfig L2_3_WAVES[] = {
	{ L2_3_W1, 1, 0 },
	{ L2_3_W2, 2, 0 },
	{ L2_3_W3, 2, 0 },
	{ L2_3_W4, 3, 0 },
	{ L2_3_W5, 3, 0 },
	{ L2_3_W6, 4, 0 },
	{ L2_3_W7, 3, 0 },
	{ L2_3_W8, 5, 0 },
	{ L2_3_W9, 5, 0 },
	{ L2_3_W10, 5, 0 },
	{ L2_3_W11, 5, 0 },
	{ L2_3_W12, 5, 0 },
	{ L2_3_W13, 5, 0 },
	{ L2_3_W14, 5, 0 },
};
/* ---- Ch2 Level2_4 : Sun=300/12s/25 Wave=14 Map=FrontlawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_4_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_4_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_4_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_4_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_4_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_4_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_4_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_4_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_4_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_4_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSleeper", -1, 3 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelWaveConfig L2_4_WAVES[] = {
	{ L2_4_W1, 1, 0 },
	{ L2_4_W2, 2, 0 },
	{ L2_4_W3, 2, 0 },
	{ L2_4_W4, 2, 0 },
	{ L2_4_W5, 2, 0 },
	{ L2_4_W6, 4, 0 },
	{ L2_4_W7, 5, 0 },
	{ L2_4_W8, 5, 0 },
	{ L2_4_W9, 5, 0 },
	{ L2_4_W10, 5, 0 },
};
/* ---- Ch2 Level2_5 : Sun=0/13s/25 Wave=20 Map=FrontlawnNight Bank=Preset Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_5_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W4[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W5[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W6[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W7[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W8[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W9[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_5_W10[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelWaveConfig L2_5_WAVES[] = {
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
	{ L2_5_W1, 0, 0 },
};
/* ---- Ch2 Level2_6 : Sun=300/13s/15 Wave=14 Map=FrontlawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_6_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_6_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_6_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_6_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_6_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_6_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_6_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_6_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_6_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_6_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelWaveConfig L2_6_WAVES[] = {
	{ L2_6_W1, 1, 0 },
	{ L2_6_W2, 2, 0 },
	{ L2_6_W3, 2, 0 },
	{ L2_6_W4, 2, 0 },
	{ L2_6_W5, 2, 0 },
	{ L2_6_W6, 4, 0 },
	{ L2_6_W7, 4, 0 },
	{ L2_6_W8, 5, 0 },
	{ L2_6_W9, 5, 0 },
	{ L2_6_W10, 5, 0 },
};
/* ---- Ch2 Level2_7 : Sun=300/13s/15 Wave=18 Map=FrontlawnNightDeep Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_7_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_7_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_7_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_7_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_7_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_7_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_7_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_7_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_7_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_7_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePaper", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_7_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePaper", -1, 5 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_7_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 5 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_7_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_7_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 5 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_7_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 5 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_7_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieShadow", -1, 5 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L2_7_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 6 }, { "ZombieShadow", -1, 5 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L2_7_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootball", -1, 10 } };
static const TowerDefenseLevelWaveConfig L2_7_WAVES[] = {
	{ L2_7_W1, 1, 0 },
	{ L2_7_W2, 2, 0 },
	{ L2_7_W3, 2, 0 },
	{ L2_7_W4, 2, 0 },
	{ L2_7_W5, 3, 0 },
	{ L2_7_W6, 5, 0 },
	{ L2_7_W7, 6, 0 },
	{ L2_7_W8, 6, 0 },
	{ L2_7_W9, 6, 0 },
	{ L2_7_W10, 6, 0 },
	{ L2_7_W11, 6, 0 },
	{ L2_7_W12, 6, 0 },
	{ L2_7_W13, 6, 0 },
	{ L2_7_W14, 6, 0 },
	{ L2_7_W15, 6, 0 },
	{ L2_7_W16, 6, 0 },
	{ L2_7_W17, 6, 0 },
	{ L2_7_W18, 6, 0 },
};
/* ---- Ch2 Level2_8 : Sun=300/13s/15 Wave=14 Map=FrontlawnNightDeep Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_8_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_8_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_8_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_8_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_8_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_8_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_8_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_8_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_8_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_8_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_8_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_8_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_8_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_8_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelWaveConfig L2_8_WAVES[] = {
	{ L2_8_W1, 1, 0 },
	{ L2_8_W2, 2, 0 },
	{ L2_8_W3, 2, 0 },
	{ L2_8_W4, 2, 0 },
	{ L2_8_W5, 2, 0 },
	{ L2_8_W6, 4, 0 },
	{ L2_8_W7, 4, 0 },
	{ L2_8_W8, 6, 0 },
	{ L2_8_W9, 6, 0 },
	{ L2_8_W10, 6, 0 },
	{ L2_8_W11, 6, 0 },
	{ L2_8_W12, 6, 0 },
	{ L2_8_W13, 6, 0 },
	{ L2_8_W14, 6, 0 },
};
/* ---- Ch2 Level2_9 : Sun=300/13s/15 Wave=14 Map=FrontlawnNightDeep Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_9_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_9_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_9_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_9_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_9_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_9_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_9_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_9_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 6 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_9_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_9_W10[] = { { "ZombieNormal", -1, 5 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_9_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_9_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_9_W13[] = { { "ZombieNormal", -1, 5 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_9_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 5 }, { "ZombiePolestriker", -1, 4 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelWaveConfig L2_9_WAVES[] = {
	{ L2_9_W1, 1, 0 },
	{ L2_9_W2, 2, 0 },
	{ L2_9_W3, 2, 0 },
	{ L2_9_W4, 2, 0 },
	{ L2_9_W5, 2, 0 },
	{ L2_9_W6, 4, 0 },
	{ L2_9_W7, 4, 0 },
	{ L2_9_W8, 5, 0 },
	{ L2_9_W9, 5, 0 },
	{ L2_9_W10, 5, 0 },
	{ L2_9_W11, 5, 0 },
	{ L2_9_W12, 5, 0 },
	{ L2_9_W13, 5, 0 },
	{ L2_9_W14, 5, 0 },
};
/* ---- Ch2 Level2_10 : Sun=300/12s/50 Wave=14 Map=FrontlawnNightDeep Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_10_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_10_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_10_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_10_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_10_W5[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_10_W6[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombieLadder", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_10_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieLadder", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_10_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_10_W9[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombiePaper", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_10_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_10_W11[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 3 }, { "ZombieJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_10_W12[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 7 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieLadder", -1, 6 }, { "ZombiePaper", -1, 2 }, { "ZombieShadow", -1, 5 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_10_W13[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieJackson", -1, 5 }, { "ZombieLadder", -1, 5 }, { "ZombieShadow", -1, 4 }, { "ZombiePolestriker", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_10_W14[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieJackson", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombiePaper", -1, 5 }, { "ZombieShadow", -1, 5 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelWaveConfig L2_10_WAVES[] = {
	{ L2_10_W1, 2, 0 },
	{ L2_10_W2, 3, 0 },
	{ L2_10_W3, 2, 0 },
	{ L2_10_W4, 4, 0 },
	{ L2_10_W5, 5, 0 },
	{ L2_10_W6, 5, 0 },
	{ L2_10_W7, 5, 0 },
	{ L2_10_W8, 7, 0 },
	{ L2_10_W9, 7, 0 },
	{ L2_10_W10, 7, 0 },
	{ L2_10_W11, 8, 0 },
	{ L2_10_W12, 8, 0 },
	{ L2_10_W13, 8, 0 },
	{ L2_10_W14, 8, 0 },
};
/* ---- Ch2 Level2_11 : Sun=300/12s/25 Wave=14 Map=FrontlawnNightEmpty Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_11_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_11_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_11_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_11_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_11_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_11_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieJackson", -1, 4 } };
static const TowerDefenseLevelWaveConfig L2_11_WAVES[] = {
	{ L2_11_W1, 1, 0 },
	{ L2_11_W2, 2, 0 },
	{ L2_11_W3, 2, 0 },
	{ L2_11_W4, 2, 0 },
	{ L2_11_W5, 2, 0 },
	{ L2_11_W6, 4, 0 },
	{ L2_11_W7, 3, 0 },
	{ L2_11_W8, 5, 0 },
	{ L2_11_W9, 5, 0 },
	{ L2_11_W10, 5, 0 },
	{ L2_11_W11, 5, 0 },
	{ L2_11_W12, 5, 0 },
	{ L2_11_W13, 5, 0 },
	{ L2_11_W14, 5, 0 },
};
/* ---- Ch2 Level2_12 : Sun=300/12s/25 Wave=14 Map=FrontlawnNightEmpty Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_12_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_12_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_12_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_12_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_12_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_12_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_12_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_12_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_12_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_12_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_12_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_12_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_12_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_12_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDigger", -1, 4 }, { "ZombieShadow", -1, 4 } };
static const TowerDefenseLevelWaveConfig L2_12_WAVES[] = {
	{ L2_12_W1, 1, 0 },
	{ L2_12_W2, 3, 0 },
	{ L2_12_W3, 4, 0 },
	{ L2_12_W4, 4, 0 },
	{ L2_12_W5, 3, 0 },
	{ L2_12_W6, 5, 0 },
	{ L2_12_W7, 4, 0 },
	{ L2_12_W8, 6, 0 },
	{ L2_12_W9, 6, 0 },
	{ L2_12_W10, 6, 0 },
	{ L2_12_W11, 6, 0 },
	{ L2_12_W12, 6, 0 },
	{ L2_12_W13, 6, 0 },
	{ L2_12_W14, 6, 0 },
};
/* ---- Ch2 Level2_13 : Sun=300/12s/25 Wave=18 Map=FrontlawnNightEmpty Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_13_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_13_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelWaveConfig L2_13_WAVES[] = {
	{ L2_13_W1, 1, 0 },
	{ L2_13_W2, 2, 0 },
	{ L2_13_W3, 4, 0 },
	{ L2_13_W4, 3, 0 },
	{ L2_13_W5, 4, 0 },
	{ L2_13_W6, 6, 0 },
	{ L2_13_W7, 8, 0 },
	{ L2_13_W8, 6, 0 },
	{ L2_13_W9, 7, 0 },
	{ L2_13_W10, 8, 0 },
	{ L2_13_W11, 6, 0 },
	{ L2_13_W12, 8, 0 },
	{ L2_13_W13, 8, 0 },
	{ L2_13_W14, 8, 0 },
	{ L2_13_W15, 8, 0 },
	{ L2_13_W16, 8, 0 },
	{ L2_13_W17, 8, 0 },
	{ L2_13_W18, 8, 0 },
};
/* ---- Ch2 Level2_14 : Sun=300/12s/25 Wave=20 Map=FrontlawnNightEmpty Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_14_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_14_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_14_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_14_W4[] = { { "ZombieNormal", -1, 5 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_14_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 3 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_14_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieSleeper", -1, 3 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_14_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieSleeper", -1, 3 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W9[] = { { "ZombieNormal", -1, 6 }, { "ZombieSleeper", -1, 3 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_14_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 5 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 5 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalGatlingPea", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_14_W11[] = { { "ZombieNormal", -1, 5 }, { "ZombieSleeper", -1, 5 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieSleeper", -1, 6 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W13[] = { { "ZombieNormal", -1, 6 }, { "ZombieSleeper", -1, 6 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W14[] = { { "ZombieNormal", -1, 7 }, { "ZombieSleeper", -1, 6 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W15[] = { { "ZombieNormal", -1, 6 }, { "ZombieSleeper", -1, 6 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootball", -1, 6 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_14_W16[] = { { "ZombieNormal", -1, 6 }, { "ZombieSleeper", -1, 6 }, { "ZombieJackbox", -1, 4 }, { "ZombieFootball", -1, 6 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W17[] = { { "ZombieNormal", -1, 7 }, { "ZombieSleeper", -1, 6 }, { "ZombieJackbox", -1, 4 }, { "ZombieFootball", -1, 6 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W18[] = { { "ZombieNormal", -1, 7 }, { "ZombieSleeper", -1, 7 }, { "ZombieJackbox", -1, 4 }, { "ZombieFootball", -1, 6 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W19[] = { { "ZombieNormal", -1, 7 }, { "ZombieSleeper", -1, 7 }, { "ZombieJackbox", -1, 4 }, { "ZombieFootball", -1, 7 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_14_W20[] = { { "ZombieNormal", -1, 6 }, { "ZombieSleeper", -1, 9 }, { "ZombieJackbox", -1, 6 }, { "ZombieFootball", -1, 11 }, { "ZombiePolestriker", -1, 5 }, { "ZombieNormalGatlingPea", -1, 6 } };
static const TowerDefenseLevelWaveConfig L2_14_WAVES[] = {
	{ L2_14_W1, 2, 0 },
	{ L2_14_W2, 3, 0 },
	{ L2_14_W3, 3, 0 },
	{ L2_14_W4, 3, 0 },
	{ L2_14_W5, 6, 0 },
	{ L2_14_W6, 6, 0 },
	{ L2_14_W7, 6, 0 },
	{ L2_14_W8, 6, 0 },
	{ L2_14_W9, 6, 0 },
	{ L2_14_W10, 6, 0 },
	{ L2_14_W11, 6, 0 },
	{ L2_14_W12, 6, 0 },
	{ L2_14_W13, 6, 0 },
	{ L2_14_W14, 6, 0 },
	{ L2_14_W15, 6, 0 },
	{ L2_14_W16, 6, 0 },
	{ L2_14_W17, 6, 0 },
	{ L2_14_W18, 6, 0 },
	{ L2_14_W19, 6, 0 },
	{ L2_14_W20, 6, 0 },
};
/* ---- Ch2 Level2_15 : Sun=300/12s/25 Wave=18 Map=FrontlawnNightEmpty Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L2_15_W1[] = { { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_15_W2[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L2_15_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 7 } };
static const TowerDefenseLevelSpawnConfig L2_15_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W6[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_15_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_15_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_15_W10[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L2_15_W11[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalWallnut", -1, 6 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L2_15_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W13[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W14[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W15[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W17[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L2_15_W18[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 6 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig L2_15_WAVES[] = {
	{ L2_15_W1, 1, 0 },
	{ L2_15_W2, 2, 0 },
	{ L2_15_W3, 2, 0 },
	{ L2_15_W4, 2, 0 },
	{ L2_15_W5, 4, 0 },
	{ L2_15_W6, 7, 0 },
	{ L2_15_W7, 8, 0 },
	{ L2_15_W8, 7, 0 },
	{ L2_15_W9, 8, 0 },
	{ L2_15_W10, 8, 0 },
	{ L2_15_W11, 7, 0 },
	{ L2_15_W12, 8, 0 },
	{ L2_15_W13, 8, 0 },
	{ L2_15_W14, 8, 0 },
	{ L2_15_W15, 8, 0 },
	{ L2_15_W16, 8, 0 },
	{ L2_15_W17, 8, 0 },
	{ L2_15_W18, 8, 0 },
};
/* ---- Ch3 Level3_1 : Sun=300/12s/50 Wave=14 Map=Backyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_1_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W2[] = { { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_1_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_1_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_1_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_1_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_1_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelWaveConfig L3_1_WAVES[] = {
	{ L3_1_W1, 1, 0 },
	{ L3_1_W2, 1, 0 },
	{ L3_1_W3, 2, 0 },
	{ L3_1_W4, 2, 0 },
	{ L3_1_W5, 3, 0 },
	{ L3_1_W6, 2, 0 },
	{ L3_1_W7, 4, 0 },
	{ L3_1_W8, 4, 0 },
	{ L3_1_W9, 5, 0 },
	{ L3_1_W10, 5, 0 },
	{ L3_1_W11, 5, 0 },
	{ L3_1_W12, 5, 0 },
	{ L3_1_W13, 3, 0 },
	{ L3_1_W14, 5, 0 },
};

/* ---- Ch3 Level3_2 : Sun=300/12s/50 Wave=14 Map=Backyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_2_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_2_W2[] = { { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_2_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_2_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_2_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_2_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_2_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_2_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_2_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_2_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_2_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_2_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_2_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_2_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelWaveConfig L3_2_WAVES[] = {
	{ L3_2_W1, 1, 0 },
	{ L3_2_W2, 1, 0 },
	{ L3_2_W3, 2, 0 },
	{ L3_2_W4, 2, 0 },
	{ L3_2_W5, 3, 0 },
	{ L3_2_W6, 2, 0 },
	{ L3_2_W7, 5, 0 },
	{ L3_2_W8, 5, 0 },
	{ L3_2_W9, 6, 0 },
	{ L3_2_W10, 6, 0 },
	{ L3_2_W11, 6, 0 },
	{ L3_2_W12, 6, 0 },
	{ L3_2_W13, 4, 0 },
	{ L3_2_W14, 6, 0 },
};

/* ---- Ch3 Level3_3 : Sun=300/12s/50 Wave=14 Map=Backyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_3_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_3_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_3_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_3_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_3_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 4 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieSleeper", -1, 4 }, { "ZombieSnorkle", -1, 4 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelWaveConfig L3_3_WAVES[] = {
	{ L3_3_W1, 1, 0 },
	{ L3_3_W2, 1, 0 },
	{ L3_3_W3, 2, 0 },
	{ L3_3_W4, 2, 0 },
	{ L3_3_W5, 3, 0 },
	{ L3_3_W6, 3, 0 },
	{ L3_3_W7, 6, 0 },
	{ L3_3_W8, 6, 0 },
	{ L3_3_W9, 6, 0 },
	{ L3_3_W10, 6, 0 },
	{ L3_3_W11, 6, 0 },
	{ L3_3_W12, 6, 0 },
	{ L3_3_W13, 5, 0 },
	{ L3_3_W14, 6, 0 },
};

/* ---- Ch3 Level3_4 : Sun=300/12s/50 Wave=21 Map=Backyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_4_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_4_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_4_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_4_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalScreendoor", -1, 6 }, { "ZombieDuck", -1, 6 } };
static const TowerDefenseLevelWaveConfig L3_4_WAVES[] = {
	{ L3_4_W1, 1, 0 },
	{ L3_4_W2, 1, 0 },
	{ L3_4_W3, 2, 0 },
	{ L3_4_W4, 2, 0 },
	{ L3_4_W5, 3, 0 },
	{ L3_4_W6, 3, 0 },
	{ L3_4_W7, 6, 0 },
	{ L3_4_W8, 6, 0 },
	{ L3_4_W9, 6, 0 },
	{ L3_4_W10, 6, 0 },
	{ L3_4_W11, 6, 0 },
	{ L3_4_W12, 6, 0 },
	{ L3_4_W13, 5, 0 },
	{ L3_4_W14, 6, 0 },
	{ L3_4_W15, 5, 0 },
	{ L3_4_W16, 5, 0 },
	{ L3_4_W17, 5, 0 },
	{ L3_4_W18, 5, 0 },
	{ L3_4_W19, 5, 0 },
	{ L3_4_W20, 5, 0 },
	{ L3_4_W21, 6, 0 },
};

/* ---- Ch3 Level3_5 : Sun=300/12s/50 Wave=21 Map=Backyard Bank=Rain Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_5_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_5_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_5_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_5_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_5_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_5_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_5_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_5_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_5_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieDuck", -1, 6 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelWaveConfig L3_5_WAVES[] = {
	{ L3_5_W1, 1, 0 },
	{ L3_5_W2, 2, 0 },
	{ L3_5_W3, 2, 0 },
	{ L3_5_W4, 3, 0 },
	{ L3_5_W5, 3, 0 },
	{ L3_5_W6, 4, 0 },
	{ L3_5_W7, 7, 0 },
	{ L3_5_W8, 7, 0 },
	{ L3_5_W9, 6, 0 },
	{ L3_5_W10, 7, 0 },
	{ L3_5_W11, 6, 0 },
	{ L3_5_W12, 7, 0 },
	{ L3_5_W13, 5, 0 },
	{ L3_5_W14, 7, 0 },
	{ L3_5_W15, 5, 0 },
	{ L3_5_W16, 6, 0 },
	{ L3_5_W17, 5, 0 },
	{ L3_5_W18, 6, 0 },
	{ L3_5_W19, 5, 0 },
	{ L3_5_W20, 6, 0 },
	{ L3_5_W21, 7, 0 },
};

/* ---- Ch3 Level3_6 : Sun=300/12s/50 Wave=21 Map=Backyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_6_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_6_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_6_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieSleeper", -1, 6 }, { "ZombieZamboni", -1, 4 } };
static const TowerDefenseLevelWaveConfig L3_6_WAVES[] = {
	{ L3_6_W1, 1, 0 },
	{ L3_6_W2, 1, 0 },
	{ L3_6_W3, 2, 0 },
	{ L3_6_W4, 2, 0 },
	{ L3_6_W5, 3, 0 },
	{ L3_6_W6, 2, 0 },
	{ L3_6_W7, 6, 0 },
	{ L3_6_W8, 5, 0 },
	{ L3_6_W9, 6, 0 },
	{ L3_6_W10, 5, 0 },
	{ L3_6_W11, 6, 0 },
	{ L3_6_W12, 6, 0 },
	{ L3_6_W13, 6, 0 },
	{ L3_6_W14, 7, 0 },
	{ L3_6_W15, 6, 0 },
	{ L3_6_W16, 6, 0 },
	{ L3_6_W17, 5, 0 },
	{ L3_6_W18, 6, 0 },
	{ L3_6_W19, 6, 0 },
	{ L3_6_W20, 6, 0 },
	{ L3_6_W21, 6, 0 },
};

/* ---- Ch3 Level3_7 : Sun=300/12s/50 Wave=21 Map=Backyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_7_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBed", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_7_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_7_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_7_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieZamboni", -1, 4 }, { "ZombieBed", -1, 2 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelWaveConfig L3_7_WAVES[] = {
	{ L3_7_W1, 1, 0 },
	{ L3_7_W2, 1, 0 },
	{ L3_7_W3, 2, 0 },
	{ L3_7_W4, 2, 0 },
	{ L3_7_W5, 2, 0 },
	{ L3_7_W6, 2, 0 },
	{ L3_7_W7, 6, 0 },
	{ L3_7_W8, 6, 0 },
	{ L3_7_W9, 6, 0 },
	{ L3_7_W10, 6, 0 },
	{ L3_7_W11, 6, 0 },
	{ L3_7_W12, 7, 0 },
	{ L3_7_W13, 7, 0 },
	{ L3_7_W14, 9, 0 },
	{ L3_7_W15, 8, 0 },
	{ L3_7_W16, 8, 0 },
	{ L3_7_W17, 7, 0 },
	{ L3_7_W18, 8, 0 },
	{ L3_7_W19, 8, 0 },
	{ L3_7_W20, 8, 0 },
	{ L3_7_W21, 8, 0 },
};

/* ---- Ch3 Level3_8 : Sun=300/12s/50 Wave=14 Map=Backyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_8_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_8_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_8_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_8_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelWaveConfig L3_8_WAVES[] = {
	{ L3_8_W1, 1, 0 },
	{ L3_8_W2, 1, 0 },
	{ L3_8_W3, 2, 0 },
	{ L3_8_W4, 2, 0 },
	{ L3_8_W5, 3, 0 },
	{ L3_8_W6, 2, 0 },
	{ L3_8_W7, 4, 0 },
	{ L3_8_W8, 6, 0 },
	{ L3_8_W9, 7, 0 },
	{ L3_8_W10, 6, 0 },
	{ L3_8_W11, 6, 0 },
	{ L3_8_W12, 7, 0 },
	{ L3_8_W13, 8, 0 },
	{ L3_8_W14, 8, 0 },
};

/* ---- Ch3 Level3_9 : Sun=300/12s/50 Wave=21 Map=Backyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_9_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_9_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_9_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieDuck", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_9_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_9_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_9_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieDuck", -1, 6 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelWaveConfig L3_9_WAVES[] = {
	{ L3_9_W1, 1, 0 },
	{ L3_9_W2, 1, 0 },
	{ L3_9_W3, 2, 0 },
	{ L3_9_W4, 2, 0 },
	{ L3_9_W5, 2, 0 },
	{ L3_9_W6, 2, 0 },
	{ L3_9_W7, 4, 0 },
	{ L3_9_W8, 5, 0 },
	{ L3_9_W9, 4, 0 },
	{ L3_9_W10, 5, 0 },
	{ L3_9_W11, 5, 0 },
	{ L3_9_W12, 6, 0 },
	{ L3_9_W13, 6, 0 },
	{ L3_9_W14, 6, 0 },
	{ L3_9_W15, 6, 0 },
	{ L3_9_W16, 6, 0 },
	{ L3_9_W17, 5, 0 },
	{ L3_9_W18, 6, 0 },
	{ L3_9_W19, 7, 0 },
	{ L3_9_W20, 6, 0 },
	{ L3_9_W21, 7, 0 },
};

/* ---- Ch3 Level3_10 : Sun=300/12s/50 Wave=21 Map=Backyard Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_10_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_10_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_10_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDuck", -1, 5 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig L3_10_WAVES[] = {
	{ L3_10_W1, 1, 0 },
	{ L3_10_W2, 2, 0 },
	{ L3_10_W3, 3, 0 },
	{ L3_10_W4, 3, 0 },
	{ L3_10_W5, 3, 0 },
	{ L3_10_W6, 3, 0 },
	{ L3_10_W7, 9, 0 },
	{ L3_10_W8, 7, 0 },
	{ L3_10_W9, 8, 0 },
	{ L3_10_W10, 7, 0 },
	{ L3_10_W11, 7, 0 },
	{ L3_10_W12, 9, 0 },
	{ L3_10_W13, 8, 0 },
	{ L3_10_W14, 9, 0 },
	{ L3_10_W15, 10, 0 },
	{ L3_10_W16, 9, 0 },
	{ L3_10_W17, 9, 0 },
	{ L3_10_W18, 9, 0 },
	{ L3_10_W19, 10, 0 },
	{ L3_10_W20, 10, 0 },
	{ L3_10_W21, 10, 0 },
};

/* ---- Ch3 Level3_11 : Sun=300/12s/50 Wave=14 Map=BackyardFull Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_11_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_11_W2[] = { { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_11_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_11_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_11_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_11_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_11_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_11_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_11_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_11_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_11_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_11_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_11_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L3_11_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSnorkleTanglekelp", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkle", -1, 6 } };
static const TowerDefenseLevelWaveConfig L3_11_WAVES[] = {
	{ L3_11_W1, 1, 0 },
	{ L3_11_W2, 1, 0 },
	{ L3_11_W3, 2, 0 },
	{ L3_11_W4, 2, 0 },
	{ L3_11_W5, 4, 0 },
	{ L3_11_W6, 3, 0 },
	{ L3_11_W7, 5, 0 },
	{ L3_11_W8, 5, 0 },
	{ L3_11_W9, 6, 0 },
	{ L3_11_W10, 6, 0 },
	{ L3_11_W11, 6, 0 },
	{ L3_11_W12, 6, 0 },
	{ L3_11_W13, 4, 0 },
	{ L3_11_W14, 6, 0 },
};

/* ---- Ch3 Level3_12 : Sun=300/12s/50 Wave=14 Map=BackyardFull Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_12_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_12_W2[] = { { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_12_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_12_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_12_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_12_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_12_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_12_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_12_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_12_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_12_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_12_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_12_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L3_12_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieSnorkleTanglekelp", -1, 3 }, { "ZombieCat", -1, 1 }, { "ZombieDuck", -1, 6 } };
static const TowerDefenseLevelWaveConfig L3_12_WAVES[] = {
	{ L3_12_W1, 1, 0 },
	{ L3_12_W2, 1, 0 },
	{ L3_12_W3, 2, 0 },
	{ L3_12_W4, 2, 0 },
	{ L3_12_W5, 4, 0 },
	{ L3_12_W6, 3, 0 },
	{ L3_12_W7, 5, 0 },
	{ L3_12_W8, 5, 0 },
	{ L3_12_W9, 5, 0 },
	{ L3_12_W10, 6, 0 },
	{ L3_12_W11, 5, 0 },
	{ L3_12_W12, 6, 0 },
	{ L3_12_W13, 4, 0 },
	{ L3_12_W14, 6, 0 },
};

/* ---- Ch3 Level3_13 : Sun=300/12s/50 Wave=21 Map=BackyardFull Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_13_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_13_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_13_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieBalloon", -1, 6 }, { "ZombieCat", -1, 2 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelWaveConfig L3_13_WAVES[] = {
	{ L3_13_W1, 1, 0 },
	{ L3_13_W2, 1, 0 },
	{ L3_13_W3, 2, 0 },
	{ L3_13_W4, 2, 0 },
	{ L3_13_W5, 3, 0 },
	{ L3_13_W6, 4, 0 },
	{ L3_13_W7, 7, 0 },
	{ L3_13_W8, 7, 0 },
	{ L3_13_W9, 6, 0 },
	{ L3_13_W10, 8, 0 },
	{ L3_13_W11, 7, 0 },
	{ L3_13_W12, 8, 0 },
	{ L3_13_W13, 6, 0 },
	{ L3_13_W14, 7, 0 },
	{ L3_13_W15, 6, 0 },
	{ L3_13_W16, 6, 0 },
	{ L3_13_W17, 6, 0 },
	{ L3_13_W18, 6, 0 },
	{ L3_13_W19, 6, 0 },
	{ L3_13_W20, 6, 0 },
	{ L3_13_W21, 8, 0 },
};

/* ---- Ch3 Level3_14 : Sun=300/12s/50 Wave=21 Map=BackyardFull Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_14_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_14_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_14_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_14_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_14_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_14_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_14_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_14_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L3_14_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieDuckRider", -1, 3 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelWaveConfig L3_14_WAVES[] = {
	{ L3_14_W1, 1, 0 },
	{ L3_14_W2, 1, 0 },
	{ L3_14_W3, 2, 0 },
	{ L3_14_W4, 2, 0 },
	{ L3_14_W5, 3, 0 },
	{ L3_14_W6, 4, 0 },
	{ L3_14_W7, 8, 0 },
	{ L3_14_W8, 8, 0 },
	{ L3_14_W9, 7, 0 },
	{ L3_14_W10, 9, 0 },
	{ L3_14_W11, 7, 0 },
	{ L3_14_W12, 9, 0 },
	{ L3_14_W13, 6, 0 },
	{ L3_14_W14, 8, 0 },
	{ L3_14_W15, 7, 0 },
	{ L3_14_W16, 7, 0 },
	{ L3_14_W17, 7, 0 },
	{ L3_14_W18, 7, 0 },
	{ L3_14_W19, 7, 0 },
	{ L3_14_W20, 7, 0 },
	{ L3_14_W21, 9, 0 },
};

/* ---- Ch3 Level3_15 : Sun=300/12s/50 Wave=28 Map=BackyardFull Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L3_15_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L3_15_W22[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L3_15_W28[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig L3_15_WAVES[] = {
	{ L3_15_W1, 1, 0 },
	{ L3_15_W2, 2, 0 },
	{ L3_15_W3, 2, 0 },
	{ L3_15_W4, 3, 0 },
	{ L3_15_W5, 3, 0 },
	{ L3_15_W6, 3, 0 },
	{ L3_15_W7, 6, 0 },
	{ L3_15_W8, 7, 0 },
	{ L3_15_W9, 7, 0 },
	{ L3_15_W10, 7, 0 },
	{ L3_15_W11, 7, 0 },
	{ L3_15_W12, 8, 0 },
	{ L3_15_W13, 7, 0 },
	{ L3_15_W14, 8, 0 },
	{ L3_15_W15, 9, 0 },
	{ L3_15_W16, 7, 0 },
	{ L3_15_W17, 7, 0 },
	{ L3_15_W18, 7, 0 },
	{ L3_15_W19, 9, 0 },
	{ L3_15_W20, 9, 0 },
	{ L3_15_W21, 9, 0 },
	{ L3_15_W22, 8, 0 },
	{ L3_15_W23, 9, 0 },
	{ L3_15_W24, 8, 0 },
	{ L3_15_W25, 9, 0 },
	{ L3_15_W26, 8, 0 },
	{ L3_15_W27, 9, 0 },
	{ L3_15_W28, 9, 0 },
};

/* ---- Ch4 Level4_1 : Sun=300/12s/50 Wave=14 Map=BackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_1_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_1_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_1_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_1_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelWaveConfig L4_1_WAVES[] = {
	{ L4_1_W1, 1, 0 },
	{ L4_1_W2, 1, 0 },
	{ L4_1_W3, 2, 0 },
	{ L4_1_W4, 3, 0 },
	{ L4_1_W5, 3, 0 },
	{ L4_1_W6, 2, 0 },
	{ L4_1_W7, 5, 0 },
	{ L4_1_W8, 6, 0 },
	{ L4_1_W9, 6, 0 },
	{ L4_1_W10, 7, 0 },
	{ L4_1_W11, 6, 0 },
	{ L4_1_W12, 6, 0 },
	{ L4_1_W13, 5, 0 },
	{ L4_1_W14, 7, 0 },
};

/* ---- Ch4 Level4_2 : Sun=300/12s/50 Wave=14 Map=BackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_2_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_2_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_2_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSleeper", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelWaveConfig L4_2_WAVES[] = {
	{ L4_2_W1, 1, 0 },
	{ L4_2_W2, 1, 0 },
	{ L4_2_W3, 2, 0 },
	{ L4_2_W4, 3, 0 },
	{ L4_2_W5, 3, 0 },
	{ L4_2_W6, 2, 0 },
	{ L4_2_W7, 6, 0 },
	{ L4_2_W8, 7, 0 },
	{ L4_2_W9, 7, 0 },
	{ L4_2_W10, 8, 0 },
	{ L4_2_W11, 7, 0 },
	{ L4_2_W12, 8, 0 },
	{ L4_2_W13, 6, 0 },
	{ L4_2_W14, 9, 0 },
};

/* ---- Ch4 Level4_3 : Sun=300/12s/50 Wave=21 Map=BackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_3_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_3_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_3_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombieJackson", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_3_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_3_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_3_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombieJackson", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_3_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_3_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombieJackson", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_3_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_3_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieJackson", -1, 3 }, { "ZombieDolphinrider", -1, 4 } };
static const TowerDefenseLevelWaveConfig L4_3_WAVES[] = {
	{ L4_3_W1, 1, 0 },
	{ L4_3_W2, 1, 0 },
	{ L4_3_W3, 2, 0 },
	{ L4_3_W4, 3, 0 },
	{ L4_3_W5, 3, 0 },
	{ L4_3_W6, 2, 0 },
	{ L4_3_W7, 6, 0 },
	{ L4_3_W8, 7, 0 },
	{ L4_3_W9, 7, 0 },
	{ L4_3_W10, 8, 0 },
	{ L4_3_W11, 7, 0 },
	{ L4_3_W12, 8, 0 },
	{ L4_3_W13, 6, 0 },
	{ L4_3_W14, 9, 0 },
	{ L4_3_W15, 9, 0 },
	{ L4_3_W16, 9, 0 },
	{ L4_3_W17, 9, 0 },
	{ L4_3_W18, 9, 0 },
	{ L4_3_W19, 9, 0 },
	{ L4_3_W20, 9, 0 },
	{ L4_3_W21, 9, 0 },
};

/* ---- Ch4 Level4_4 : Sun=300/12s/50 Wave=21 Map=BackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_4_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_4_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_4_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombiePogo", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_4_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_4_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_4_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombiePogo", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_4_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_4_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombiePogo", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_4_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_4_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombiePogo", -1, 3 }, { "ZombieDigger", -1, 4 } };
static const TowerDefenseLevelWaveConfig L4_4_WAVES[] = {
	{ L4_4_W1, 1, 0 },
	{ L4_4_W2, 1, 0 },
	{ L4_4_W3, 2, 0 },
	{ L4_4_W4, 3, 0 },
	{ L4_4_W5, 3, 0 },
	{ L4_4_W6, 2, 0 },
	{ L4_4_W7, 6, 0 },
	{ L4_4_W8, 7, 0 },
	{ L4_4_W9, 7, 0 },
	{ L4_4_W10, 8, 0 },
	{ L4_4_W11, 7, 0 },
	{ L4_4_W12, 8, 0 },
	{ L4_4_W13, 6, 0 },
	{ L4_4_W14, 9, 0 },
	{ L4_4_W15, 9, 0 },
	{ L4_4_W16, 9, 0 },
	{ L4_4_W17, 9, 0 },
	{ L4_4_W18, 9, 0 },
	{ L4_4_W19, 9, 0 },
	{ L4_4_W20, 9, 0 },
	{ L4_4_W21, 9, 0 },
};

/* ---- Ch4 Level4_5 : Sun=300/12s/50 Wave=14 Map=BackyardNight Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_5_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_5_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_5_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelWaveConfig L4_5_WAVES[] = {
	{ L4_5_W1, 1, 0 },
	{ L4_5_W2, 1, 0 },
	{ L4_5_W3, 2, 0 },
	{ L4_5_W4, 2, 0 },
	{ L4_5_W5, 3, 0 },
	{ L4_5_W6, 2, 0 },
	{ L4_5_W7, 5, 0 },
	{ L4_5_W8, 6, 0 },
	{ L4_5_W9, 5, 0 },
	{ L4_5_W10, 6, 0 },
	{ L4_5_W11, 5, 0 },
	{ L4_5_W12, 6, 0 },
	{ L4_5_W13, 5, 0 },
	{ L4_5_W14, 7, 0 },
};

/* ---- Ch4 Level4_6 : Sun=300/12s/50 Wave=14 Map=BackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_6_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_6_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_6_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieShark", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_6_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_6_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelWaveConfig L4_6_WAVES[] = {
	{ L4_6_W1, 1, 0 },
	{ L4_6_W2, 1, 0 },
	{ L4_6_W3, 2, 0 },
	{ L4_6_W4, 2, 0 },
	{ L4_6_W5, 3, 0 },
	{ L4_6_W6, 2, 0 },
	{ L4_6_W7, 4, 0 },
	{ L4_6_W8, 5, 0 },
	{ L4_6_W9, 6, 0 },
	{ L4_6_W10, 6, 0 },
	{ L4_6_W11, 5, 0 },
	{ L4_6_W12, 6, 0 },
	{ L4_6_W13, 4, 0 },
	{ L4_6_W14, 6, 0 },
};

/* ---- Ch4 Level4_7 : Sun=300/12s/50 Wave=21 Map=BackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_7_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_7_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieShark", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShark", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieBalloon", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_7_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloon", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_7_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_7_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 3 }, { "ZombieZamboni", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloon", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_7_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 3 }, { "ZombieZamboni", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_7_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieSnorkle", -1, 4 }, { "ZombieZamboni", -1, 3 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig L4_7_WAVES[] = {
	{ L4_7_W1, 1, 0 },
	{ L4_7_W2, 1, 0 },
	{ L4_7_W3, 2, 0 },
	{ L4_7_W4, 3, 0 },
	{ L4_7_W5, 3, 0 },
	{ L4_7_W6, 2, 0 },
	{ L4_7_W7, 5, 0 },
	{ L4_7_W8, 6, 0 },
	{ L4_7_W9, 7, 0 },
	{ L4_7_W10, 7, 0 },
	{ L4_7_W11, 7, 0 },
	{ L4_7_W12, 7, 0 },
	{ L4_7_W13, 5, 0 },
	{ L4_7_W14, 8, 0 },
	{ L4_7_W15, 8, 0 },
	{ L4_7_W16, 9, 0 },
	{ L4_7_W17, 8, 0 },
	{ L4_7_W18, 9, 0 },
	{ L4_7_W19, 10, 0 },
	{ L4_7_W20, 10, 0 },
	{ L4_7_W21, 10, 0 },
};

/* ---- Ch4 Level4_8 : Sun=300/12s/50 Wave=21 Map=BackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_8_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_8_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_8_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieBalloon", -1, 4 }, { "ZombieAngel", -1, 3 }, { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelWaveConfig L4_8_WAVES[] = {
	{ L4_8_W1, 1, 0 },
	{ L4_8_W2, 1, 0 },
	{ L4_8_W3, 2, 0 },
	{ L4_8_W4, 3, 0 },
	{ L4_8_W5, 3, 0 },
	{ L4_8_W6, 2, 0 },
	{ L4_8_W7, 6, 0 },
	{ L4_8_W8, 6, 0 },
	{ L4_8_W9, 6, 0 },
	{ L4_8_W10, 7, 0 },
	{ L4_8_W11, 6, 0 },
	{ L4_8_W12, 8, 0 },
	{ L4_8_W13, 4, 0 },
	{ L4_8_W14, 8, 0 },
	{ L4_8_W15, 7, 0 },
	{ L4_8_W16, 8, 0 },
	{ L4_8_W17, 8, 0 },
	{ L4_8_W18, 8, 0 },
	{ L4_8_W19, 9, 0 },
	{ L4_8_W20, 9, 0 },
	{ L4_8_W21, 9, 0 },
};

/* ---- Ch4 Level4_9 : Sun=300/12s/50 Wave=28 Map=BackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_9_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_9_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieZamboni", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieZamboni", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieZamboni", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieSnorkle", -1, 4 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_9_W22[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_9_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_9_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_9_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_9_W28[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuckRider", -1, 3 }, { "ZombieZamboni", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 5 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelWaveConfig L4_9_WAVES[] = {
	{ L4_9_W1, 1, 0 },
	{ L4_9_W2, 1, 0 },
	{ L4_9_W3, 2, 0 },
	{ L4_9_W4, 3, 0 },
	{ L4_9_W5, 3, 0 },
	{ L4_9_W6, 2, 0 },
	{ L4_9_W7, 6, 0 },
	{ L4_9_W8, 5, 0 },
	{ L4_9_W9, 7, 0 },
	{ L4_9_W10, 6, 0 },
	{ L4_9_W11, 6, 0 },
	{ L4_9_W12, 7, 0 },
	{ L4_9_W13, 4, 0 },
	{ L4_9_W14, 8, 0 },
	{ L4_9_W15, 7, 0 },
	{ L4_9_W16, 8, 0 },
	{ L4_9_W17, 7, 0 },
	{ L4_9_W18, 8, 0 },
	{ L4_9_W19, 8, 0 },
	{ L4_9_W20, 8, 0 },
	{ L4_9_W21, 9, 0 },
	{ L4_9_W22, 7, 0 },
	{ L4_9_W23, 9, 0 },
	{ L4_9_W24, 8, 0 },
	{ L4_9_W25, 9, 0 },
	{ L4_9_W26, 8, 0 },
	{ L4_9_W27, 9, 0 },
	{ L4_9_W28, 10, 0 },
};

/* ---- Ch4 Level4_10 : Sun=300/12s/50 Wave=21 Map=BackyardNight Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_10_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_10_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_10_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_10_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_10_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_10_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_10_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 3 }, { "ZombieAngel", -1, 3 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_10_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieShadow", -1, 5 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 5 }, { "ZombieAngel", -1, 3 }, { "ZombieDolphiSN", -1, 4 } };
static const TowerDefenseLevelWaveConfig L4_10_WAVES[] = {
	{ L4_10_W1, 1, 0 },
	{ L4_10_W2, 2, 0 },
	{ L4_10_W3, 2, 0 },
	{ L4_10_W4, 2, 0 },
	{ L4_10_W5, 4, 0 },
	{ L4_10_W6, 3, 0 },
	{ L4_10_W7, 6, 0 },
	{ L4_10_W8, 8, 0 },
	{ L4_10_W9, 6, 0 },
	{ L4_10_W10, 8, 0 },
	{ L4_10_W11, 7, 0 },
	{ L4_10_W12, 7, 0 },
	{ L4_10_W13, 5, 0 },
	{ L4_10_W14, 7, 0 },
	{ L4_10_W15, 7, 0 },
	{ L4_10_W16, 7, 0 },
	{ L4_10_W17, 7, 0 },
	{ L4_10_W18, 7, 0 },
	{ L4_10_W19, 7, 0 },
	{ L4_10_W20, 7, 0 },
	{ L4_10_W21, 7, 0 },
};

/* ---- Ch4 Level4_11 : Sun=300/12s/50 Wave=14 Map=BackyardNightFull Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_11_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_11_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_11_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_11_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieBalloon", -1, 4 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelWaveConfig L4_11_WAVES[] = {
	{ L4_11_W1, 1, 0 },
	{ L4_11_W2, 1, 0 },
	{ L4_11_W3, 2, 0 },
	{ L4_11_W4, 2, 0 },
	{ L4_11_W5, 3, 0 },
	{ L4_11_W6, 2, 0 },
	{ L4_11_W7, 3, 0 },
	{ L4_11_W8, 5, 0 },
	{ L4_11_W9, 4, 0 },
	{ L4_11_W10, 6, 0 },
	{ L4_11_W11, 4, 0 },
	{ L4_11_W12, 6, 0 },
	{ L4_11_W13, 4, 0 },
	{ L4_11_W14, 7, 0 },
};

/* ---- Ch4 Level4_12 : Sun=300/12s/50 Wave=21 Map=BackyardNightFull Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_12_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_12_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_12_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_12_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_12_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_12_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_12_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_12_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieDuck", -1, 4 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 } };
static const TowerDefenseLevelWaveConfig L4_12_WAVES[] = {
	{ L4_12_W1, 1, 0 },
	{ L4_12_W2, 1, 0 },
	{ L4_12_W3, 2, 0 },
	{ L4_12_W4, 2, 0 },
	{ L4_12_W5, 3, 0 },
	{ L4_12_W6, 2, 0 },
	{ L4_12_W7, 3, 0 },
	{ L4_12_W8, 5, 0 },
	{ L4_12_W9, 4, 0 },
	{ L4_12_W10, 6, 0 },
	{ L4_12_W11, 4, 0 },
	{ L4_12_W12, 6, 0 },
	{ L4_12_W13, 4, 0 },
	{ L4_12_W14, 7, 0 },
	{ L4_12_W15, 5, 0 },
	{ L4_12_W16, 5, 0 },
	{ L4_12_W17, 6, 0 },
	{ L4_12_W18, 6, 0 },
	{ L4_12_W19, 7, 0 },
	{ L4_12_W20, 6, 0 },
	{ L4_12_W21, 7, 0 },
};

/* ---- Ch4 Level4_13 : Sun=300/12s/50 Wave=28 Map=BackyardNightFull Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_13_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_13_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_13_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_13_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W22[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_13_W28[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelWaveConfig L4_13_WAVES[] = {
	{ L4_13_W1, 1, 0 },
	{ L4_13_W2, 1, 0 },
	{ L4_13_W3, 2, 0 },
	{ L4_13_W4, 2, 0 },
	{ L4_13_W5, 3, 0 },
	{ L4_13_W6, 2, 0 },
	{ L4_13_W7, 3, 0 },
	{ L4_13_W8, 5, 0 },
	{ L4_13_W9, 4, 0 },
	{ L4_13_W10, 7, 0 },
	{ L4_13_W11, 5, 0 },
	{ L4_13_W12, 6, 0 },
	{ L4_13_W13, 5, 0 },
	{ L4_13_W14, 8, 0 },
	{ L4_13_W15, 5, 0 },
	{ L4_13_W16, 6, 0 },
	{ L4_13_W17, 7, 0 },
	{ L4_13_W18, 7, 0 },
	{ L4_13_W19, 8, 0 },
	{ L4_13_W20, 8, 0 },
	{ L4_13_W21, 9, 0 },
	{ L4_13_W22, 8, 0 },
	{ L4_13_W23, 9, 0 },
	{ L4_13_W24, 8, 0 },
	{ L4_13_W25, 8, 0 },
	{ L4_13_W26, 9, 0 },
	{ L4_13_W27, 8, 0 },
	{ L4_13_W28, 9, 0 },
};

/* ---- Ch4 Level4_14 : Sun=300/12s/50 Wave=21 Map=BackyardNightFull Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_14_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_14_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_14_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_14_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_14_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieNormalSunflower", -1, 4 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelWaveConfig L4_14_WAVES[] = {
	{ L4_14_W1, 1, 0 },
	{ L4_14_W2, 1, 0 },
	{ L4_14_W3, 2, 0 },
	{ L4_14_W4, 2, 0 },
	{ L4_14_W5, 3, 0 },
	{ L4_14_W6, 2, 0 },
	{ L4_14_W7, 3, 0 },
	{ L4_14_W8, 4, 0 },
	{ L4_14_W9, 4, 0 },
	{ L4_14_W10, 7, 0 },
	{ L4_14_W11, 5, 0 },
	{ L4_14_W12, 5, 0 },
	{ L4_14_W13, 5, 0 },
	{ L4_14_W14, 7, 0 },
	{ L4_14_W15, 5, 0 },
	{ L4_14_W16, 6, 0 },
	{ L4_14_W17, 7, 0 },
	{ L4_14_W18, 6, 0 },
	{ L4_14_W19, 8, 0 },
	{ L4_14_W20, 8, 0 },
	{ L4_14_W21, 9, 0 },
};

/* ---- Ch4 Level4_15 : Sun=300/12s/50 Wave=21 Map=BackyardNightFull Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L4_15_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_15_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_15_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_15_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_15_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_15_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_15_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_15_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 3 }, { "ZombieBalloonColour", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L4_15_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDolphinMJ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L4_15_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L4_15_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieBalloon", -1, 4 }, { "ZombieSnorkle", -1, 5 }, { "ZombieGargantuar", -1, 2 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelWaveConfig L4_15_WAVES[] = {
	{ L4_15_W1, 1, 0 },
	{ L4_15_W2, 2, 0 },
	{ L4_15_W3, 2, 0 },
	{ L4_15_W4, 2, 0 },
	{ L4_15_W5, 4, 0 },
	{ L4_15_W6, 3, 0 },
	{ L4_15_W7, 6, 0 },
	{ L4_15_W8, 8, 0 },
	{ L4_15_W9, 6, 0 },
	{ L4_15_W10, 8, 0 },
	{ L4_15_W11, 7, 0 },
	{ L4_15_W12, 6, 0 },
	{ L4_15_W13, 6, 0 },
	{ L4_15_W14, 6, 0 },
	{ L4_15_W15, 7, 0 },
	{ L4_15_W16, 6, 0 },
	{ L4_15_W17, 8, 0 },
	{ L4_15_W18, 6, 0 },
	{ L4_15_W19, 7, 0 },
	{ L4_15_W20, 7, 0 },
	{ L4_15_W21, 8, 0 },
};

/* ---- Ch5 Level5_1 : Sun=300/12s/50 Wave=14 Map=Roof Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_1_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_1_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_1_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_1_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_1_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_1_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_1_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_1_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBungi", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_1_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_1_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_1_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_1_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBungi", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_1_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_1_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBungi", -1, 4 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelWaveConfig L5_1_WAVES[] = {
	{ L5_1_W1, 1, 0 },
	{ L5_1_W2, 1, 0 },
	{ L5_1_W3, 2, 0 },
	{ L5_1_W4, 2, 0 },
	{ L5_1_W5, 3, 0 },
	{ L5_1_W6, 2, 0 },
	{ L5_1_W7, 4, 0 },
	{ L5_1_W8, 4, 0 },
	{ L5_1_W9, 5, 0 },
	{ L5_1_W10, 5, 0 },
	{ L5_1_W11, 4, 0 },
	{ L5_1_W12, 5, 0 },
	{ L5_1_W13, 4, 0 },
	{ L5_1_W14, 5, 0 },
};

/* ---- Ch5 Level5_2 : Sun=300/12s/50 Wave=14 Map=Roof Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_2_W1[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_2_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieJackbox", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieJackbox", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieBungi", -1, 1 }, { "ZombieJackbox", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieJackbox", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieJackbox", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieJackbox", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBungi", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieJackbox", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_2_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_2_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBungi", -1, 4 }, { "ZombieJackbox", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelWaveConfig L5_2_WAVES[] = {
	{ L5_2_W1, 1, 0 },
	{ L5_2_W2, 1, 0 },
	{ L5_2_W3, 2, 0 },
	{ L5_2_W4, 2, 0 },
	{ L5_2_W5, 4, 0 },
	{ L5_2_W6, 3, 0 },
	{ L5_2_W7, 5, 0 },
	{ L5_2_W8, 6, 0 },
	{ L5_2_W9, 8, 0 },
	{ L5_2_W10, 7, 0 },
	{ L5_2_W11, 7, 0 },
	{ L5_2_W12, 7, 0 },
	{ L5_2_W13, 7, 0 },
	{ L5_2_W14, 8, 0 },
};

/* ---- Ch5 Level5_3 : Sun=300/12s/50 Wave=14 Map=Roof Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_3_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_3_W2[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_3_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieJackson", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieCatapult", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieJackson", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_3_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieJackson", -1, 4 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieCatapult", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelWaveConfig L5_3_WAVES[] = {
	{ L5_3_W1, 1, 0 },
	{ L5_3_W2, 1, 0 },
	{ L5_3_W3, 2, 0 },
	{ L5_3_W4, 2, 0 },
	{ L5_3_W5, 3, 0 },
	{ L5_3_W6, 2, 0 },
	{ L5_3_W7, 4, 0 },
	{ L5_3_W8, 4, 0 },
	{ L5_3_W9, 6, 0 },
	{ L5_3_W10, 6, 0 },
	{ L5_3_W11, 7, 0 },
	{ L5_3_W12, 7, 0 },
	{ L5_3_W13, 7, 0 },
	{ L5_3_W14, 8, 0 },
};

/* ---- Ch5 Level5_4 : Sun=300/12s/50 Wave=21 Map=Roof Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_4_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_4_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_4_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_4_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieCatapult", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_4_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_4_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_4_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_4_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieCatapult", -1, 5 }, { "ZombiePolestriker", -1, 5 }, { "ZombieBalloonpult", -1, 5 } };
static const TowerDefenseLevelWaveConfig L5_4_WAVES[] = {
	{ L5_4_W1, 1, 0 },
	{ L5_4_W2, 1, 0 },
	{ L5_4_W3, 2, 0 },
	{ L5_4_W4, 2, 0 },
	{ L5_4_W5, 3, 0 },
	{ L5_4_W6, 2, 0 },
	{ L5_4_W7, 4, 0 },
	{ L5_4_W8, 4, 0 },
	{ L5_4_W9, 6, 0 },
	{ L5_4_W10, 6, 0 },
	{ L5_4_W11, 7, 0 },
	{ L5_4_W12, 7, 0 },
	{ L5_4_W13, 7, 0 },
	{ L5_4_W14, 8, 0 },
	{ L5_4_W15, 8, 0 },
	{ L5_4_W16, 8, 0 },
	{ L5_4_W17, 8, 0 },
	{ L5_4_W18, 8, 0 },
	{ L5_4_W19, 8, 0 },
	{ L5_4_W20, 8, 0 },
	{ L5_4_W21, 8, 0 },
};

/* ---- Ch5 Level5_5 : Sun=300/12s/50 Wave=16 Map=Roof Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_5_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W2[] = { { "ZombieBungi", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W4[] = { { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_5_W5[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W6[] = { { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_5_W7[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W8[] = { { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_5_W9[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W10[] = { { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_5_W11[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W12[] = { { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_5_W13[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W14[] = { { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_5_W15[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_5_W16[] = { { "ZombieBungi", -1, 4 } };
static const TowerDefenseLevelWaveConfig L5_5_WAVES[] = {
	{ L5_5_W1, 1, 0 },
	{ L5_5_W2, 1, 0 },
	{ L5_5_W3, 1, 0 },
	{ L5_5_W4, 1, 0 },
	{ L5_5_W5, 1, 0 },
	{ L5_5_W6, 1, 0 },
	{ L5_5_W7, 1, 0 },
	{ L5_5_W8, 1, 0 },
	{ L5_5_W9, 1, 0 },
	{ L5_5_W10, 1, 0 },
	{ L5_5_W11, 1, 0 },
	{ L5_5_W12, 1, 0 },
	{ L5_5_W13, 1, 0 },
	{ L5_5_W14, 1, 0 },
	{ L5_5_W15, 1, 0 },
	{ L5_5_W16, 1, 0 },
};

/* ---- Ch5 Level5_6 : Sun=300/12s/50 Wave=14 Map=Roof Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_6_W1[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_6_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_6_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieBungi", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBungi", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_6_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_6_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieBungi", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieCatapult", -1, 3 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelWaveConfig L5_6_WAVES[] = {
	{ L5_6_W1, 1, 0 },
	{ L5_6_W2, 1, 0 },
	{ L5_6_W3, 2, 0 },
	{ L5_6_W4, 2, 0 },
	{ L5_6_W5, 3, 0 },
	{ L5_6_W6, 2, 0 },
	{ L5_6_W7, 5, 0 },
	{ L5_6_W8, 5, 0 },
	{ L5_6_W9, 8, 0 },
	{ L5_6_W10, 6, 0 },
	{ L5_6_W11, 7, 0 },
	{ L5_6_W12, 7, 0 },
	{ L5_6_W13, 7, 0 },
	{ L5_6_W14, 8, 0 },
};

/* ---- Ch5 Level5_7 : Sun=300/12s/50 Wave=21 Map=Roof Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_7_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_7_W2[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_7_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBalloon", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieAngel", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_7_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_7_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieAngel", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_7_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 5 }, { "ZombieBalloon", -1, 5 }, { "ZombiePogoJackson", -1, 5 }, { "ZombieAngel", -1, 5 }, { "ZombiePolestriker", -1, 5 }, { "ZombieBalloonpult", -1, 5 } };
static const TowerDefenseLevelWaveConfig L5_7_WAVES[] = {
	{ L5_7_W1, 1, 0 },
	{ L5_7_W2, 1, 0 },
	{ L5_7_W3, 2, 0 },
	{ L5_7_W4, 2, 0 },
	{ L5_7_W5, 2, 0 },
	{ L5_7_W6, 2, 0 },
	{ L5_7_W7, 4, 0 },
	{ L5_7_W8, 3, 0 },
	{ L5_7_W9, 5, 0 },
	{ L5_7_W10, 5, 0 },
	{ L5_7_W11, 7, 0 },
	{ L5_7_W12, 6, 0 },
	{ L5_7_W13, 7, 0 },
	{ L5_7_W14, 8, 0 },
	{ L5_7_W15, 8, 0 },
	{ L5_7_W16, 8, 0 },
	{ L5_7_W17, 8, 0 },
	{ L5_7_W18, 8, 0 },
	{ L5_7_W19, 8, 0 },
	{ L5_7_W20, 8, 0 },
	{ L5_7_W21, 8, 0 },
};

/* ---- Ch5 Level5_8 : Sun=300/12s/50 Wave=14 Map=Roof Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_8_W1[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W2[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_8_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieBungi", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBungi", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieZamboni", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_8_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieBungi", -1, 4 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieZamboni", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelWaveConfig L5_8_WAVES[] = {
	{ L5_8_W1, 1, 0 },
	{ L5_8_W2, 1, 0 },
	{ L5_8_W3, 2, 0 },
	{ L5_8_W4, 2, 0 },
	{ L5_8_W5, 3, 0 },
	{ L5_8_W6, 2, 0 },
	{ L5_8_W7, 4, 0 },
	{ L5_8_W8, 4, 0 },
	{ L5_8_W9, 6, 0 },
	{ L5_8_W10, 6, 0 },
	{ L5_8_W11, 7, 0 },
	{ L5_8_W12, 7, 0 },
	{ L5_8_W13, 7, 0 },
	{ L5_8_W14, 8, 0 },
};

/* ---- Ch5 Level5_9 : Sun=300/12s/50 Wave=21 Map=Roof Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_9_W1[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_9_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_9_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieZamboni", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieZamboni", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieZamboni", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieImppult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_9_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieImppult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_9_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_9_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombiePogoJackson", -1, 5 }, { "ZombieZamboni", -1, 5 }, { "ZombieLadder", -1, 5 }, { "ZombieImppult", -1, 5 } };
static const TowerDefenseLevelWaveConfig L5_9_WAVES[] = {
	{ L5_9_W1, 1, 0 },
	{ L5_9_W2, 1, 0 },
	{ L5_9_W3, 2, 0 },
	{ L5_9_W4, 2, 0 },
	{ L5_9_W5, 2, 0 },
	{ L5_9_W6, 2, 0 },
	{ L5_9_W7, 4, 0 },
	{ L5_9_W8, 3, 0 },
	{ L5_9_W9, 5, 0 },
	{ L5_9_W10, 5, 0 },
	{ L5_9_W11, 7, 0 },
	{ L5_9_W12, 6, 0 },
	{ L5_9_W13, 7, 0 },
	{ L5_9_W14, 8, 0 },
	{ L5_9_W15, 8, 0 },
	{ L5_9_W16, 8, 0 },
	{ L5_9_W17, 8, 0 },
	{ L5_9_W18, 8, 0 },
	{ L5_9_W19, 8, 0 },
	{ L5_9_W20, 8, 0 },
	{ L5_9_W21, 8, 0 },
};

/* ---- Ch5 Level5_10 : Sun=300/12s/50 Wave=21 Map=Roof Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_10_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_10_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_10_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_10_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBungi", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBungi", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_10_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_10_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_10_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_10_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_10_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBungi", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_10_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieBungi", -1, 5 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieBalloonpult", -1, 3 }, { "ZombieAngel", -1, 2 }, { "ZombieImppult", -1, 3 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelWaveConfig L5_10_WAVES[] = {
	{ L5_10_W1, 1, 0 },
	{ L5_10_W2, 1, 0 },
	{ L5_10_W3, 2, 0 },
	{ L5_10_W4, 2, 0 },
	{ L5_10_W5, 2, 0 },
	{ L5_10_W6, 2, 0 },
	{ L5_10_W7, 4, 0 },
	{ L5_10_W8, 3, 0 },
	{ L5_10_W9, 6, 0 },
	{ L5_10_W10, 5, 0 },
	{ L5_10_W11, 7, 0 },
	{ L5_10_W12, 6, 0 },
	{ L5_10_W13, 7, 0 },
	{ L5_10_W14, 8, 0 },
	{ L5_10_W15, 8, 0 },
	{ L5_10_W16, 9, 0 },
	{ L5_10_W17, 8, 0 },
	{ L5_10_W18, 9, 0 },
	{ L5_10_W19, 8, 0 },
	{ L5_10_W20, 9, 0 },
	{ L5_10_W21, 9, 0 },
};

/* ---- Ch5 Level5_11 : Sun=500/12s/50 Wave=14 Map=FrontlawnThreePart Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_11_W1[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_11_W2[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_11_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieBungi", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBungi", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_11_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBungi", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelWaveConfig L5_11_WAVES[] = {
	{ L5_11_W1, 1, 0 },
	{ L5_11_W2, 1, 0 },
	{ L5_11_W3, 2, 0 },
	{ L5_11_W4, 2, 0 },
	{ L5_11_W5, 4, 0 },
	{ L5_11_W6, 3, 0 },
	{ L5_11_W7, 4, 0 },
	{ L5_11_W8, 5, 0 },
	{ L5_11_W9, 6, 0 },
	{ L5_11_W10, 6, 0 },
	{ L5_11_W11, 6, 0 },
	{ L5_11_W12, 7, 0 },
	{ L5_11_W13, 6, 0 },
	{ L5_11_W14, 7, 0 },
};

/* ---- Ch5 Level5_12 : Sun=500/12s/50 Wave=21 Map=FrontlawnThreePart Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_12_W1[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_12_W2[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_12_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_12_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloon", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieCatapult", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_12_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieCatapult", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_12_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieCatapult", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_12_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieBalloon", -1, 5 }, { "ZombieGargantuar", -1, 5 }, { "ZombieCatapult", -1, 5 }, { "ZombieDuckRider", -1, 5 }, { "ZombieYetiFootball", -1, 5 } };
static const TowerDefenseLevelWaveConfig L5_12_WAVES[] = {
	{ L5_12_W1, 1, 0 },
	{ L5_12_W2, 1, 0 },
	{ L5_12_W3, 2, 0 },
	{ L5_12_W4, 2, 0 },
	{ L5_12_W5, 2, 0 },
	{ L5_12_W6, 2, 0 },
	{ L5_12_W7, 4, 0 },
	{ L5_12_W8, 3, 0 },
	{ L5_12_W9, 5, 0 },
	{ L5_12_W10, 5, 0 },
	{ L5_12_W11, 7, 0 },
	{ L5_12_W12, 6, 0 },
	{ L5_12_W13, 7, 0 },
	{ L5_12_W14, 8, 0 },
	{ L5_12_W15, 8, 0 },
	{ L5_12_W16, 8, 0 },
	{ L5_12_W17, 8, 0 },
	{ L5_12_W18, 8, 0 },
	{ L5_12_W19, 8, 0 },
	{ L5_12_W20, 8, 0 },
	{ L5_12_W21, 8, 0 },
};

/* ---- Ch5 Level5_13 : Sun=500/12s/50 Wave=21 Map=FrontlawnThreePart Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_13_W1[] = { { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_13_W2[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_13_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_13_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_13_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_13_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_13_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_13_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_13_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_13_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_13_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_13_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_13_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_13_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 4 }, { "ZombieJackson", -1, 1 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_13_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_13_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_13_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_13_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_13_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_13_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieJackson", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_13_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieDuck", -1, 5 }, { "ZombieJackson", -1, 5 }, { "ZombieDiscopaper", -1, 5 }, { "ZombieDuckRider", -1, 5 }, { "ZombieChess", -1, 5 } };
static const TowerDefenseLevelWaveConfig L5_13_WAVES[] = {
	{ L5_13_W1, 1, 0 },
	{ L5_13_W2, 1, 0 },
	{ L5_13_W3, 2, 0 },
	{ L5_13_W4, 2, 0 },
	{ L5_13_W5, 2, 0 },
	{ L5_13_W6, 2, 0 },
	{ L5_13_W7, 4, 0 },
	{ L5_13_W8, 3, 0 },
	{ L5_13_W9, 5, 0 },
	{ L5_13_W10, 5, 0 },
	{ L5_13_W11, 7, 0 },
	{ L5_13_W12, 7, 0 },
	{ L5_13_W13, 7, 0 },
	{ L5_13_W14, 8, 0 },
	{ L5_13_W15, 8, 0 },
	{ L5_13_W16, 8, 0 },
	{ L5_13_W17, 8, 0 },
	{ L5_13_W18, 8, 0 },
	{ L5_13_W19, 8, 0 },
	{ L5_13_W20, 8, 0 },
	{ L5_13_W21, 8, 0 },
};

/* ---- Ch5 Level5_14 : Sun=500/12s/50 Wave=21 Map=FrontlawnThreePart Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_14_W1[] = { { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_14_W2[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_14_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_14_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_14_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_14_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_14_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_14_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_14_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_14_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_14_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_14_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieImppult", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_14_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_14_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_14_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_14_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_14_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_14_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_14_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_14_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieImppult", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_14_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieImppult", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieBalloonpult", -1, 5 }, { "ZombieZamboni", -1, 5 }, { "ZombieChess", -1, 5 } };
static const TowerDefenseLevelWaveConfig L5_14_WAVES[] = {
	{ L5_14_W1, 1, 0 },
	{ L5_14_W2, 1, 0 },
	{ L5_14_W3, 2, 0 },
	{ L5_14_W4, 2, 0 },
	{ L5_14_W5, 3, 0 },
	{ L5_14_W6, 2, 0 },
	{ L5_14_W7, 4, 0 },
	{ L5_14_W8, 3, 0 },
	{ L5_14_W9, 5, 0 },
	{ L5_14_W10, 5, 0 },
	{ L5_14_W11, 6, 0 },
	{ L5_14_W12, 7, 0 },
	{ L5_14_W13, 7, 0 },
	{ L5_14_W14, 8, 0 },
	{ L5_14_W15, 8, 0 },
	{ L5_14_W16, 8, 0 },
	{ L5_14_W17, 8, 0 },
	{ L5_14_W18, 8, 0 },
	{ L5_14_W19, 8, 0 },
	{ L5_14_W20, 8, 0 },
	{ L5_14_W21, 8, 0 },
};

/* ---- Ch5 Level5_15 : Sun=500/12s/50 Wave=21 Map=FrontlawnThreePart Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L5_15_W1[] = { { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_15_W2[] = { { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L5_15_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_15_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_15_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_15_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_15_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_15_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_15_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_15_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L5_15_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_15_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_15_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_15_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L5_15_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_15_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_15_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_15_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_15_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_15_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieAngel", -1, 2 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L5_15_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieAngel", -1, 5 }, { "ZombieYetiFootball", -1, 5 }, { "ZombieBalloonpult", -1, 5 }, { "ZombiePogoJackson", -1, 5 }, { "ZombieChess", -1, 5 } };
static const TowerDefenseLevelWaveConfig L5_15_WAVES[] = {
	{ L5_15_W1, 1, 0 },
	{ L5_15_W2, 1, 0 },
	{ L5_15_W3, 3, 0 },
	{ L5_15_W4, 2, 0 },
	{ L5_15_W5, 3, 0 },
	{ L5_15_W6, 2, 0 },
	{ L5_15_W7, 4, 0 },
	{ L5_15_W8, 3, 0 },
	{ L5_15_W9, 5, 0 },
	{ L5_15_W10, 5, 0 },
	{ L5_15_W11, 6, 0 },
	{ L5_15_W12, 7, 0 },
	{ L5_15_W13, 7, 0 },
	{ L5_15_W14, 8, 0 },
	{ L5_15_W15, 8, 0 },
	{ L5_15_W16, 8, 0 },
	{ L5_15_W17, 8, 0 },
	{ L5_15_W18, 8, 0 },
	{ L5_15_W19, 8, 0 },
	{ L5_15_W20, 8, 0 },
	{ L5_15_W21, 8, 0 },
};

/* ---- Ch6 Level6_1 : Sun=300/12s/50 Wave=14 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_1_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_1_W2[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_1_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_1_W4[] = { { "ZombiePaper", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_1_W5[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_1_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_1_W7[] = { { "ZombieVampire", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_1_W8[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_1_W9[] = { { "ZombieVampire", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_1_W10[] = { { "ZombieVampire", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_1_W11[] = { { "ZombieVampire", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_1_W12[] = { { "ZombieVampire", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_1_W13[] = { { "ZombieVampire", -1, 2 }, { "ZombieDiscopaper", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_1_W14[] = { { "ZombieVampire", -1, 1 }, { "ZombieDiscopaper", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelWaveConfig L6_1_WAVES[] = {
	{ L6_1_W1, 1, 0 },
	{ L6_1_W2, 2, 0 },
	{ L6_1_W3, 2, 0 },
	{ L6_1_W4, 4, 0 },
	{ L6_1_W5, 3, 0 },
	{ L6_1_W6, 3, 0 },
	{ L6_1_W7, 5, 0 },
	{ L6_1_W8, 5, 0 },
	{ L6_1_W9, 4, 0 },
	{ L6_1_W10, 5, 0 },
	{ L6_1_W11, 4, 0 },
	{ L6_1_W12, 5, 0 },
	{ L6_1_W13, 5, 0 },
	{ L6_1_W14, 6, 0 },
};

/* ---- Ch6 Level6_2 : Sun=300/12s/50 Wave=21 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_2_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_2_W2[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_2_W3[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_2_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_2_W6[] = { { "ZombieFootball", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_2_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_2_W8[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W9[] = { { "ZombieLadder", -1, 2 }, { "ZombieCatapult", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W10[] = { { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W11[] = { { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W12[] = { { "ZombieCatapult", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_2_W13[] = { { "ZombieVampire", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W14[] = { { "ZombieCatapult", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_2_W15[] = { { "ZombieVampire", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W16[] = { { "ZombieLadder", -1, 2 }, { "ZombieCatapult", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_2_W17[] = { { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W18[] = { { "ZombieVampire", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieCatapult", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_2_W19[] = { { "ZombieVampire", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieCatapult", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W20[] = { { "ZombieVampire", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_2_W21[] = { { "ZombieVampire", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieCatapult", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelWaveConfig L6_2_WAVES[] = {
	{ L6_2_W1, 3, 0 },
	{ L6_2_W2, 2, 0 },
	{ L6_2_W3, 3, 0 },
	{ L6_2_W4, 3, 0 },
	{ L6_2_W5, 3, 0 },
	{ L6_2_W6, 5, 0 },
	{ L6_2_W7, 4, 0 },
	{ L6_2_W8, 4, 0 },
	{ L6_2_W9, 5, 0 },
	{ L6_2_W10, 5, 0 },
	{ L6_2_W11, 5, 0 },
	{ L6_2_W12, 6, 0 },
	{ L6_2_W13, 6, 0 },
	{ L6_2_W14, 6, 0 },
	{ L6_2_W15, 5, 0 },
	{ L6_2_W16, 6, 0 },
	{ L6_2_W17, 5, 0 },
	{ L6_2_W18, 7, 0 },
	{ L6_2_W19, 6, 0 },
	{ L6_2_W20, 6, 0 },
	{ L6_2_W21, 5, 0 },
};

/* ---- Ch6 Level6_3 : Sun=300/12s/50 Wave=14 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_3_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_3_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_3_W3[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_3_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_3_W5[] = { { "ZombiePaper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieJackbox", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_3_W6[] = { { "ZombiePogo", -1, 1 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieJackbox", -1, 1 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_3_W7[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_3_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_3_W9[] = { { "ZombieImpSnail", -1, 1 }, { "ZombieDiscopaper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieJackbox", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_3_W10[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_3_W11[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombiePogo", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_3_W12[] = { { "ZombieImpSnail", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 4 }, { "ZombieJackbox", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_3_W13[] = { { "ZombieJackbox", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormal", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieImpSnail", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_3_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 4 }, { "ZombiePogo", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieImpSnail", -1, 3 }, { "ZombieJackbox", -1, 3 } };
static const TowerDefenseLevelWaveConfig L6_3_WAVES[] = {
	{ L6_3_W1, 2, 0 },
	{ L6_3_W2, 2, 0 },
	{ L6_3_W3, 3, 0 },
	{ L6_3_W4, 5, 0 },
	{ L6_3_W5, 5, 0 },
	{ L6_3_W6, 6, 0 },
	{ L6_3_W7, 7, 0 },
	{ L6_3_W8, 6, 0 },
	{ L6_3_W9, 6, 0 },
	{ L6_3_W10, 7, 0 },
	{ L6_3_W11, 5, 0 },
	{ L6_3_W12, 6, 0 },
	{ L6_3_W13, 6, 0 },
	{ L6_3_W14, 7, 0 },
};

/* ---- Ch6 Level6_4 : Sun=300/12s/50 Wave=21 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_4_W1[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_4_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_4_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W5[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W6[] = { { "ZombieJackson", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_4_W7[] = { { "ZombieBalloon", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_4_W8[] = { { "ZombieBalloon", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombiePaper", -1, 4 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W9[] = { { "ZombieBalloonpult", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_4_W10[] = { { "ZombieImpSnail", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieMagnetic", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W11[] = { { "ZombieImpSnail", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W12[] = { { "ZombieBalloonpult", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W13[] = { { "ZombieAngel", -1, 1 }, { "ZombieImpSnail", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W14[] = { { "ZombieMagnetic", -1, 2 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W15[] = { { "ZombieBalloon", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_4_W16[] = { { "ZombieJackson", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieImpSnail", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_4_W17[] = { { "ZombieMagnetic", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieImpSnail", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieBalloon", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_4_W18[] = { { "ZombieJackson", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W19[] = { { "ZombieBalloonpult", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloon", -1, 3 }, { "ZombieJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_4_W20[] = { { "ZombieImpSnail", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_4_W21[] = { { "ZombieBalloonpult", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelWaveConfig L6_4_WAVES[] = {
	{ L6_4_W1, 1, 0 },
	{ L6_4_W2, 2, 0 },
	{ L6_4_W3, 3, 0 },
	{ L6_4_W4, 3, 0 },
	{ L6_4_W5, 4, 0 },
	{ L6_4_W6, 5, 0 },
	{ L6_4_W7, 4, 0 },
	{ L6_4_W8, 4, 0 },
	{ L6_4_W9, 5, 0 },
	{ L6_4_W10, 6, 0 },
	{ L6_4_W11, 4, 0 },
	{ L6_4_W12, 5, 0 },
	{ L6_4_W13, 5, 0 },
	{ L6_4_W14, 5, 0 },
	{ L6_4_W15, 5, 0 },
	{ L6_4_W16, 5, 0 },
	{ L6_4_W17, 6, 0 },
	{ L6_4_W18, 5, 0 },
	{ L6_4_W19, 4, 0 },
	{ L6_4_W20, 5, 0 },
	{ L6_4_W21, 6, 0 },
};

/* ---- Ch6 Level6_5 : Sun=300/12s/50 Wave=21 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_5_W1[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_5_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W5[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W7[] = { { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W8[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_5_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_5_W10[] = { { "ZombieFootball", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieLadder", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_5_W11[] = { { "ZombieFootball", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W12[] = { { "ZombieImpSnail", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W13[] = { { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W14[] = { { "ZombieVampire", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W15[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W16[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W17[] = { { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_5_W18[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieImpSnail", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_5_W19[] = { { "ZombieFootball", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_5_W20[] = { { "ZombieImpSnail", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_5_W21[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelWaveConfig L6_5_WAVES[] = {
	{ L6_5_W1, 1, 0 },
	{ L6_5_W2, 2, 0 },
	{ L6_5_W3, 2, 0 },
	{ L6_5_W4, 2, 0 },
	{ L6_5_W5, 3, 0 },
	{ L6_5_W6, 3, 0 },
	{ L6_5_W7, 4, 0 },
	{ L6_5_W8, 5, 0 },
	{ L6_5_W9, 4, 0 },
	{ L6_5_W10, 5, 0 },
	{ L6_5_W11, 5, 0 },
	{ L6_5_W12, 5, 0 },
	{ L6_5_W13, 5, 0 },
	{ L6_5_W14, 6, 0 },
	{ L6_5_W15, 6, 0 },
	{ L6_5_W16, 6, 0 },
	{ L6_5_W17, 5, 0 },
	{ L6_5_W18, 6, 0 },
	{ L6_5_W19, 6, 0 },
	{ L6_5_W20, 7, 0 },
	{ L6_5_W21, 7, 0 },
};

/* ---- Ch6 Level6_6 : Sun=300/12s/50 Wave=16 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_6_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_6_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_6_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_6_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_6_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBungi", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_6_W6[] = { { "ZombieShadow", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_6_W7[] = { { "ZombieShadow", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_6_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_6_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_6_W10[] = { { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZambonipult", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_6_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieZambonipult", -1, 1 }, { "ZombieHypnotist", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_6_W12[] = { { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieZambonipult", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_6_W13[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieHypnotist", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_6_W14[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieHypnotist", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_6_W15[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieZambonipult", -1, 2 }, { "ZombieHypnotist", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_6_W16[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieZambonipult", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelWaveConfig L6_6_WAVES[] = {
	{ L6_6_W1, 2, 0 },
	{ L6_6_W2, 2, 0 },
	{ L6_6_W3, 3, 0 },
	{ L6_6_W4, 3, 0 },
	{ L6_6_W5, 4, 0 },
	{ L6_6_W6, 4, 0 },
	{ L6_6_W7, 5, 0 },
	{ L6_6_W8, 5, 0 },
	{ L6_6_W9, 5, 0 },
	{ L6_6_W10, 5, 0 },
	{ L6_6_W11, 6, 0 },
	{ L6_6_W12, 5, 0 },
	{ L6_6_W13, 6, 0 },
	{ L6_6_W14, 5, 0 },
	{ L6_6_W15, 6, 0 },
	{ L6_6_W16, 6, 0 },
};

/* ---- Ch6 Level6_7 : Sun=300/12s/50 Wave=21 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_7_W1[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_7_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_7_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_7_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_7_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_7_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_7_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_7_W8[] = { { "ZombieDiscopaper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_7_W9[] = { { "ZombieFootball", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_7_W10[] = { { "ZombiePogoJackson", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_7_W11[] = { { "ZombiePogoJackson", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_7_W12[] = { { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_7_W13[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_7_W14[] = { { "ZombieVampire", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_7_W15[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_7_W16[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_7_W17[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_7_W18[] = { { "ZombieZambonipult", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_7_W19[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L6_7_W20[] = { { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_7_W21[] = { { "ZombieZambonipult", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelWaveConfig L6_7_WAVES[] = {
	{ L6_7_W1, 1, 0 },
	{ L6_7_W2, 2, 0 },
	{ L6_7_W3, 2, 0 },
	{ L6_7_W4, 3, 0 },
	{ L6_7_W5, 3, 0 },
	{ L6_7_W6, 3, 0 },
	{ L6_7_W7, 4, 0 },
	{ L6_7_W8, 6, 0 },
	{ L6_7_W9, 5, 0 },
	{ L6_7_W10, 4, 0 },
	{ L6_7_W11, 5, 0 },
	{ L6_7_W12, 4, 0 },
	{ L6_7_W13, 6, 0 },
	{ L6_7_W14, 6, 0 },
	{ L6_7_W15, 7, 0 },
	{ L6_7_W16, 5, 0 },
	{ L6_7_W17, 5, 0 },
	{ L6_7_W18, 6, 0 },
	{ L6_7_W19, 6, 0 },
	{ L6_7_W20, 6, 0 },
	{ L6_7_W21, 6, 0 },
};

/* ---- Ch6 Level6_8 : Sun=300/12s/50 Wave=21 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_8_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_8_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_8_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_8_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_8_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImpSnail", -1, 3 }, { "ZombieAngel", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieAngel", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_8_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieAngel", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_8_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_8_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieImpSnail", -1, 1 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_8_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDiscopaper", -1, 4 }, { "ZombieImpSnail", -1, 2 }, { "ZombieAngel", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_8_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieImpSnail", -1, 3 }, { "ZombieAngel", -1, 4 }, { "ZombieFootballGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig L6_8_WAVES[] = {
	{ L6_8_W1, 1, 0 },
	{ L6_8_W2, 2, 0 },
	{ L6_8_W3, 2, 0 },
	{ L6_8_W4, 3, 0 },
	{ L6_8_W5, 4, 0 },
	{ L6_8_W6, 4, 0 },
	{ L6_8_W7, 5, 0 },
	{ L6_8_W8, 5, 0 },
	{ L6_8_W9, 5, 0 },
	{ L6_8_W10, 5, 0 },
	{ L6_8_W11, 6, 0 },
	{ L6_8_W12, 6, 0 },
	{ L6_8_W13, 6, 0 },
	{ L6_8_W14, 7, 0 },
	{ L6_8_W15, 5, 0 },
	{ L6_8_W16, 7, 0 },
	{ L6_8_W17, 5, 0 },
	{ L6_8_W18, 7, 0 },
	{ L6_8_W19, 6, 0 },
	{ L6_8_W20, 7, 0 },
	{ L6_8_W21, 7, 0 },
};

/* ---- Ch6 Level6_9 : Sun=300/12s/50 Wave=28 Map=RoofNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_9_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_9_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_9_W4[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W5[] = { { "ZombieVampire", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_9_W7[] = { { "ZombieBungi", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W8[] = { { "ZombieVampire", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W10[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_9_W11[] = { { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W12[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W13[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieZambonipult", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieBungi", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W14[] = { { "ZombieBungi", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZambonipult", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_9_W15[] = { { "ZombieBungi", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieZambonipult", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_9_W16[] = { { "ZombieFootballGargantuar", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W17[] = { { "ZombieCatapult", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_9_W19[] = { { "ZombieVampire", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W20[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W21[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieZambonipult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W22[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieZambonipult", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W23[] = { { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_9_W24[] = { { "ZombieNormal", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieBungi", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_9_W25[] = { { "ZombieVampire", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_9_W26[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieVampire", -1, 3 }, { "ZombieZambonipult", -1, 2 }, { "ZombieCatapult", -1, 3 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_9_W27[] = { { "ZombieVampire", -1, 2 }, { "ZombieZambonipult", -1, 2 }, { "ZombieCatapult", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_9_W28[] = { { "ZombieVampire", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieCatapult", -1, 3 }, { "ZombieZambonipult", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieBungi", -1, 3 } };
static const TowerDefenseLevelWaveConfig L6_9_WAVES[] = {
	{ L6_9_W1, 1, 0 },
	{ L6_9_W2, 1, 0 },
	{ L6_9_W3, 3, 0 },
	{ L6_9_W4, 3, 0 },
	{ L6_9_W5, 4, 0 },
	{ L6_9_W6, 4, 0 },
	{ L6_9_W7, 5, 0 },
	{ L6_9_W8, 6, 0 },
	{ L6_9_W9, 6, 0 },
	{ L6_9_W10, 6, 0 },
	{ L6_9_W11, 5, 0 },
	{ L6_9_W12, 6, 0 },
	{ L6_9_W13, 8, 0 },
	{ L6_9_W14, 7, 0 },
	{ L6_9_W15, 7, 0 },
	{ L6_9_W16, 6, 0 },
	{ L6_9_W17, 6, 0 },
	{ L6_9_W18, 6, 0 },
	{ L6_9_W19, 7, 0 },
	{ L6_9_W20, 6, 0 },
	{ L6_9_W21, 7, 0 },
	{ L6_9_W22, 7, 0 },
	{ L6_9_W23, 7, 0 },
	{ L6_9_W24, 7, 0 },
	{ L6_9_W25, 7, 0 },
	{ L6_9_W26, 6, 0 },
	{ L6_9_W27, 7, 0 },
	{ L6_9_W28, 7, 0 },
};

/* ---- Ch6 Level6_10 : Sun=500/12s/50 Wave=1 Map=RoofNight Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_10_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelWaveConfig L6_10_WAVES[] = {
	{ L6_10_W1, 1, 0 },
};

/* ---- Ch6 Level6_11 : Sun=500/12s/50 Wave=20 Map=FrontlawnNightThreePart Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_11_W1[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W4[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W8[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_11_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_11_W11[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_11_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W13[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 5 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_11_W15[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_11_W16[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalLmitater", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L6_11_W18[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 6 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W19[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_11_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 6 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelWaveConfig L6_11_WAVES[] = {
	{ L6_11_W1, 1, 0 },
	{ L6_11_W2, 2, 0 },
	{ L6_11_W3, 2, 0 },
	{ L6_11_W4, 4, 0 },
	{ L6_11_W5, 2, 0 },
	{ L6_11_W6, 3, 0 },
	{ L6_11_W7, 3, 0 },
	{ L6_11_W8, 5, 0 },
	{ L6_11_W9, 4, 0 },
	{ L6_11_W10, 5, 0 },
	{ L6_11_W11, 6, 0 },
	{ L6_11_W12, 7, 0 },
	{ L6_11_W13, 6, 0 },
	{ L6_11_W14, 7, 0 },
	{ L6_11_W15, 7, 0 },
	{ L6_11_W16, 7, 0 },
	{ L6_11_W17, 7, 0 },
	{ L6_11_W18, 6, 0 },
	{ L6_11_W19, 6, 0 },
	{ L6_11_W20, 7, 0 },
};

/* ---- Ch6 Level6_12 : Sun=500/12s/50 Wave=18 Map=FrontlawnNightThreePart Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_12_W1[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_12_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_12_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_12_W4[] = { { "ZombieDuck", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_12_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_12_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_12_W7[] = { { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_12_W8[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig L6_12_W9[] = { { "ZombieNormal", -1, 5 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_12_W10[] = { { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_12_W11[] = { { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_12_W12[] = { { "ZombieNormalLmitater", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalLmitater", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_12_W13[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_12_W14[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_12_W15[] = { { "ZombieNormalLmitater", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_12_W16[] = { { "ZombieDuck", -1, 5 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalWallnut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_12_W17[] = { { "ZombieNormalLmitater", -1, 5 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L6_12_W18[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieVampire", -1, 3 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelWaveConfig L6_12_WAVES[] = {
	{ L6_12_W1, 1, 0 },
	{ L6_12_W2, 2, 0 },
	{ L6_12_W3, 2, 0 },
	{ L6_12_W4, 2, 0 },
	{ L6_12_W5, 2, 0 },
	{ L6_12_W6, 4, 0 },
	{ L6_12_W7, 3, 0 },
	{ L6_12_W8, 2, 0 },
	{ L6_12_W9, 2, 0 },
	{ L6_12_W10, 3, 0 },
	{ L6_12_W11, 4, 0 },
	{ L6_12_W12, 4, 0 },
	{ L6_12_W13, 3, 0 },
	{ L6_12_W14, 3, 0 },
	{ L6_12_W15, 3, 0 },
	{ L6_12_W16, 3, 0 },
	{ L6_12_W17, 3, 0 },
	{ L6_12_W18, 6, 0 },
};

/* ---- Ch6 Level6_13 : Sun=500/12s/50 Wave=24 Map=FrontlawnNightThreePart Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_13_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_13_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_13_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_13_W8[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W10[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W11[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W12[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W13[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W14[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieDigger", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W17[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombieJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_13_W18[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W19[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_13_W20[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieBalloon", -1, 4 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W22[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_13_W23[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_13_W24[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelWaveConfig L6_13_WAVES[] = {
	{ L6_13_W1, 1, 0 },
	{ L6_13_W2, 2, 0 },
	{ L6_13_W3, 2, 0 },
	{ L6_13_W4, 3, 0 },
	{ L6_13_W5, 4, 0 },
	{ L6_13_W6, 4, 0 },
	{ L6_13_W7, 5, 0 },
	{ L6_13_W8, 4, 0 },
	{ L6_13_W9, 6, 0 },
	{ L6_13_W10, 7, 0 },
	{ L6_13_W11, 7, 0 },
	{ L6_13_W12, 8, 0 },
	{ L6_13_W13, 7, 0 },
	{ L6_13_W14, 7, 0 },
	{ L6_13_W15, 7, 0 },
	{ L6_13_W16, 8, 0 },
	{ L6_13_W17, 8, 0 },
	{ L6_13_W18, 8, 0 },
	{ L6_13_W19, 9, 0 },
	{ L6_13_W20, 8, 0 },
	{ L6_13_W21, 7, 0 },
	{ L6_13_W22, 9, 0 },
	{ L6_13_W23, 8, 0 },
	{ L6_13_W24, 9, 0 },
};

/* ---- Ch6 Level6_14 : Sun=500/12s/50 Wave=28 Map=FrontlawnNightThreePart Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_14_W1[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W2[] = { { "ZombieNormalLmitater", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W5[] = { { "ZombieBalloon", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W6[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W7[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W8[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W9[] = { { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W10[] = { { "ZombieDigger", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W11[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W12[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieBalloon", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_14_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W15[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W17[] = { { "ZombieDigger", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W18[] = { { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W19[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W20[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W21[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_14_W22[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W23[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W24[] = { { "ZombieBalloon", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W25[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_14_W26[] = { { "ZombieBalloon", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_14_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_14_W28[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieDiscoGargantuar", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelWaveConfig L6_14_WAVES[] = {
	{ L6_14_W1, 3, 0 },
	{ L6_14_W2, 4, 0 },
	{ L6_14_W3, 5, 0 },
	{ L6_14_W4, 5, 0 },
	{ L6_14_W5, 7, 0 },
	{ L6_14_W6, 6, 0 },
	{ L6_14_W7, 8, 0 },
	{ L6_14_W8, 5, 0 },
	{ L6_14_W9, 7, 0 },
	{ L6_14_W10, 8, 0 },
	{ L6_14_W11, 6, 0 },
	{ L6_14_W12, 5, 0 },
	{ L6_14_W13, 7, 0 },
	{ L6_14_W14, 7, 0 },
	{ L6_14_W15, 5, 0 },
	{ L6_14_W16, 5, 0 },
	{ L6_14_W17, 6, 0 },
	{ L6_14_W18, 8, 0 },
	{ L6_14_W19, 6, 0 },
	{ L6_14_W20, 6, 0 },
	{ L6_14_W21, 6, 0 },
	{ L6_14_W22, 6, 0 },
	{ L6_14_W23, 7, 0 },
	{ L6_14_W24, 8, 0 },
	{ L6_14_W25, 6, 0 },
	{ L6_14_W26, 5, 0 },
	{ L6_14_W27, 6, 0 },
	{ L6_14_W28, 8, 0 },
};

/* ---- Ch6 Level6_15 : Sun=500/12s/50 Wave=28 Map=FrontlawnNightThreePart Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L6_15_W1[] = { { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L6_15_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W6[] = { { "ZombieBalloon", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_15_W7[] = { { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W8[] = { { "ZombieBalloonColour", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W9[] = { { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L6_15_W10[] = { { "ZombieBalloonColour", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W11[] = { { "ZombieJackson", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W12[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieBalloon", -1, 5 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W14[] = { { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W15[] = { { "ZombieJackson", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L6_15_W17[] = { { "ZombieJackson", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieBalloon", -1, 4 }, { "ZombieBalloonColour", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W18[] = { { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieJackson", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieBalloon", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L6_15_W20[] = { { "ZombieJackson", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W21[] = { { "ZombieDiscoGargantuar", -1, 2 }, { "ZombieJackson", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W22[] = { { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalTallnut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W24[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieJackson", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W25[] = { { "ZombieDiscoGargantuar", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L6_15_W26[] = { { "ZombieJackson", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W27[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieBalloon", -1, 5 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieNormalWallnut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L6_15_W28[] = { { "ZombieDiscoGargantuar", -1, 2 }, { "ZombieJackson", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelWaveConfig L6_15_WAVES[] = {
	{ L6_15_W1, 1, 0 },
	{ L6_15_W2, 2, 0 },
	{ L6_15_W3, 2, 0 },
	{ L6_15_W4, 2, 0 },
	{ L6_15_W5, 3, 0 },
	{ L6_15_W6, 4, 0 },
	{ L6_15_W7, 4, 0 },
	{ L6_15_W8, 4, 0 },
	{ L6_15_W9, 4, 0 },
	{ L6_15_W10, 6, 0 },
	{ L6_15_W11, 5, 0 },
	{ L6_15_W12, 6, 0 },
	{ L6_15_W13, 4, 0 },
	{ L6_15_W14, 5, 0 },
	{ L6_15_W15, 6, 0 },
	{ L6_15_W16, 5, 0 },
	{ L6_15_W17, 6, 0 },
	{ L6_15_W18, 5, 0 },
	{ L6_15_W19, 5, 0 },
	{ L6_15_W20, 5, 0 },
	{ L6_15_W21, 6, 0 },
	{ L6_15_W22, 7, 0 },
	{ L6_15_W23, 5, 0 },
	{ L6_15_W24, 6, 0 },
	{ L6_15_W25, 6, 0 },
	{ L6_15_W26, 6, 0 },
	{ L6_15_W27, 6, 0 },
	{ L6_15_W28, 7, 0 },
};

/* ---- Ch7 Level7_1 : Sun=300/12s/50 Wave=14 Map=TreasureIslandFrontLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_1_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_1_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_1_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_1_W7[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_1_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_1_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_1_WAVES[] = {
	{ L7_1_W1, 1, 0 },
	{ L7_1_W2, 2, 0 },
	{ L7_1_W3, 2, 0 },
	{ L7_1_W4, 3, 0 },
	{ L7_1_W5, 3, 0 },
	{ L7_1_W6, 2, 0 },
	{ L7_1_W7, 4, 0 },
	{ L7_1_W8, 4, 0 },
	{ L7_1_W9, 4, 0 },
	{ L7_1_W10, 5, 0 },
	{ L7_1_W11, 5, 0 },
	{ L7_1_W12, 3, 0 },
	{ L7_1_W13, 4, 0 },
	{ L7_1_W14, 5, 0 },
};

/* ---- Ch7 Level7_2 : Sun=300/12s/50 Wave=21 Map=TreasureIslandFrontLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_2_W1[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_2_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W7[] = { { "ZombieNormal", -1, 6 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieImpSnail", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieHypnotist", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieHypnotist", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieHypnotist", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_2_W15[] = { { "ZombieNormal", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_2_W16[] = { { "ZombieNormal", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieImpSnail", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_2_W17[] = { { "ZombieNormal", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieImpSnail", -1, 1 }, { "ZombieHypnotist", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_2_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieHypnotist", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieHypnotist", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_2_W20[] = { { "ZombieNormal", -1, 7 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieImpSnail", -1, 1 }, { "ZombieHypnotist", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFarmer", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_2_W21[] = { { "ZombieNormal", -1, 6 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_2_WAVES[] = {
	{ L7_2_W1, 1, 0 },
	{ L7_2_W2, 2, 0 },
	{ L7_2_W3, 3, 0 },
	{ L7_2_W4, 2, 0 },
	{ L7_2_W5, 3, 0 },
	{ L7_2_W6, 3, 0 },
	{ L7_2_W7, 4, 0 },
	{ L7_2_W8, 4, 0 },
	{ L7_2_W9, 4, 0 },
	{ L7_2_W10, 5, 0 },
	{ L7_2_W11, 5, 0 },
	{ L7_2_W12, 5, 0 },
	{ L7_2_W13, 6, 0 },
	{ L7_2_W14, 7, 0 },
	{ L7_2_W15, 5, 0 },
	{ L7_2_W16, 6, 0 },
	{ L7_2_W17, 6, 0 },
	{ L7_2_W18, 6, 0 },
	{ L7_2_W19, 7, 0 },
	{ L7_2_W20, 6, 0 },
	{ L7_2_W21, 7, 0 },
};

/* ---- Ch7 Level7_3 : Sun=300/12s/50 Wave=14 Map=TreasureIslandFrontLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_3_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_3_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_3_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_3_W4[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_3_W5[] = { { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_3_W6[] = { { "ZombieCat", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_3_W7[] = { { "ZombieFatGold", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_3_W8[] = { { "ZombieFatGold", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_3_W9[] = { { "ZombieFatGold", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_3_W10[] = { { "ZombieFatGold", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieDigger", -1, 4 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_3_W11[] = { { "ZombieFatGold", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieDigger", -1, 5 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_3_W12[] = { { "ZombieFatGold", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieDigger", -1, 6 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_3_W13[] = { { "ZombieFatGold", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieDigger", -1, 7 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieBalloon", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_3_W14[] = { { "ZombieFatGold", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieDigger", -1, 8 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieBalloon", -1, 3 } };
static const TowerDefenseLevelWaveConfig L7_3_WAVES[] = {
	{ L7_3_W1, 1, 0 },
	{ L7_3_W2, 1, 0 },
	{ L7_3_W3, 1, 0 },
	{ L7_3_W4, 1, 0 },
	{ L7_3_W5, 1, 0 },
	{ L7_3_W6, 2, 0 },
	{ L7_3_W7, 5, 0 },
	{ L7_3_W8, 6, 0 },
	{ L7_3_W9, 6, 0 },
	{ L7_3_W10, 6, 0 },
	{ L7_3_W11, 6, 0 },
	{ L7_3_W12, 6, 0 },
	{ L7_3_W13, 6, 0 },
	{ L7_3_W14, 6, 0 },
};

/* ---- Ch7 Level7_4 : Sun=300/12s/50 Wave=21 Map=TreasureIslandFrontLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_4_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W3[] = { { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W4[] = { { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W5[] = { { "ZombieFootball", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W6[] = { { "ZombieDigger", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W7[] = { { "ZombieDigger", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W8[] = { { "ZombieDigger", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W9[] = { { "ZombieDigger", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_4_W10[] = { { "ZombieFarmer", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_4_W11[] = { { "ZombieFarmer", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_4_W12[] = { { "ZombieFarmer", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_4_W13[] = { { "ZombieFarmer", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_4_W14[] = { { "ZombieFarmer", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_4_W15[] = { { "ZombieFarmer", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieDigger", -1, 4 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieYetiDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L7_4_W16[] = { { "ZombieFarmer", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieDigger", -1, 4 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieYetiDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L7_4_W17[] = { { "ZombieFarmer", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieDigger", -1, 5 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_4_W18[] = { { "ZombieFarmer", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieDigger", -1, 5 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieFatGold", -1, 2 }, { "ZombieYetiDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L7_4_W19[] = { { "ZombieFarmer", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieDigger", -1, 5 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_4_W20[] = { { "ZombieFarmer", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieDigger", -1, 4 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieFatGold", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_4_W21[] = { { "ZombieFarmer", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieFatGold", -1, 2 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelWaveConfig L7_4_WAVES[] = {
	{ L7_4_W1, 1, 0 },
	{ L7_4_W2, 1, 0 },
	{ L7_4_W3, 1, 0 },
	{ L7_4_W4, 1, 0 },
	{ L7_4_W5, 2, 0 },
	{ L7_4_W6, 3, 0 },
	{ L7_4_W7, 6, 0 },
	{ L7_4_W8, 5, 0 },
	{ L7_4_W9, 6, 0 },
	{ L7_4_W10, 6, 0 },
	{ L7_4_W11, 7, 0 },
	{ L7_4_W12, 6, 0 },
	{ L7_4_W13, 8, 0 },
	{ L7_4_W14, 7, 0 },
	{ L7_4_W15, 7, 0 },
	{ L7_4_W16, 7, 0 },
	{ L7_4_W17, 7, 0 },
	{ L7_4_W18, 7, 0 },
	{ L7_4_W19, 7, 0 },
	{ L7_4_W20, 7, 0 },
	{ L7_4_W21, 7, 0 },
};

/* ---- Ch7 Level7_5 : Sun=500/12s/50 Wave=21 Map=TreasureIslandFrontLawn Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_5_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_5_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_5_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_5_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_5_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_5_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_5_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_5_W21[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelWaveConfig L7_5_WAVES[] = {
	{ L7_5_W1, 2, 0 },
	{ L7_5_W2, 2, 0 },
	{ L7_5_W3, 3, 0 },
	{ L7_5_W4, 4, 0 },
	{ L7_5_W5, 4, 0 },
	{ L7_5_W6, 5, 0 },
	{ L7_5_W7, 5, 0 },
	{ L7_5_W8, 6, 0 },
	{ L7_5_W9, 8, 0 },
	{ L7_5_W10, 7, 0 },
	{ L7_5_W11, 9, 0 },
	{ L7_5_W12, 9, 0 },
	{ L7_5_W13, 10, 0 },
	{ L7_5_W14, 9, 0 },
	{ L7_5_W15, 11, 0 },
	{ L7_5_W16, 9, 0 },
	{ L7_5_W17, 11, 0 },
	{ L7_5_W18, 9, 0 },
	{ L7_5_W19, 11, 0 },
	{ L7_5_W20, 11, 0 },
	{ L7_5_W21, 11, 0 },
};

/* ---- Ch7 Level7_6 : Sun=300/6s/50 Wave=14 Map=TreasureIslandFrontLawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_6_W1[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_6_W2[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_6_W3[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_6_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_6_W5[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_6_W6[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_6_W7[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_6_W8[] = { { "ZombieCaptain", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_6_W9[] = { { "ZombieCaptain", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_6_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_6_W11[] = { { "ZombieCaptain", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_6_W12[] = { { "ZombieAngel", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_6_W13[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_6_W14[] = { { "ZombieAngel", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_6_WAVES[] = {
	{ L7_6_W1, 1, 0 },
	{ L7_6_W2, 2, 0 },
	{ L7_6_W3, 2, 0 },
	{ L7_6_W4, 3, 0 },
	{ L7_6_W5, 4, 0 },
	{ L7_6_W6, 3, 0 },
	{ L7_6_W7, 4, 0 },
	{ L7_6_W8, 4, 0 },
	{ L7_6_W9, 4, 0 },
	{ L7_6_W10, 4, 0 },
	{ L7_6_W11, 5, 0 },
	{ L7_6_W12, 4, 0 },
	{ L7_6_W13, 4, 0 },
	{ L7_6_W14, 6, 0 },
};

/* ---- Ch7 Level7_7 : Sun=300/12s/50 Wave=21 Map=TreasureIslandFrontLawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_7_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_7_W3[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_7_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFatGold", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_7_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_7_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFatGold", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_7_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieImpSnail", -1, 2 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_7_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieImpSnail", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W14[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W15[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieCaptain", -1, 3 }, { "ZombieImpSnail", -1, 3 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W16[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieImpSnail", -1, 3 }, { "ZombieFatGold", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieCaptain", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieCaptain", -1, 3 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFatGold", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombieCaptain", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_7_W21[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieCaptain", -1, 3 }, { "ZombieChess", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_7_WAVES[] = {
	{ L7_7_W1, 1, 0 },
	{ L7_7_W2, 2, 0 },
	{ L7_7_W3, 1, 0 },
	{ L7_7_W4, 2, 0 },
	{ L7_7_W5, 2, 0 },
	{ L7_7_W6, 3, 0 },
	{ L7_7_W7, 5, 0 },
	{ L7_7_W8, 6, 0 },
	{ L7_7_W9, 5, 0 },
	{ L7_7_W10, 6, 0 },
	{ L7_7_W11, 6, 0 },
	{ L7_7_W12, 6, 0 },
	{ L7_7_W13, 5, 0 },
	{ L7_7_W14, 6, 0 },
	{ L7_7_W15, 5, 0 },
	{ L7_7_W16, 5, 0 },
	{ L7_7_W17, 4, 0 },
	{ L7_7_W18, 5, 0 },
	{ L7_7_W19, 4, 0 },
	{ L7_7_W20, 5, 0 },
	{ L7_7_W21, 6, 0 },
};

/* ---- Ch7 Level7_8 : Sun=300/12s/50 Wave=21 Map=TreasureIslandFrontLawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_8_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_8_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_8_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieFarmer", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieCatapult", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W11[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieAxe", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieCatapult", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieChess", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_8_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W15[] = { { "ZombieFarmer", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieChess", -1, 2 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W16[] = { { "ZombieCaptain", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W17[] = { { "ZombieAxe", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieCatapult", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_8_W18[] = { { "ZombieImppult", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieAxe", -1, 3 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_8_W19[] = { { "ZombieCaptain", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieAxe", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_8_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieGargantuar", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_8_W21[] = { { "ZombieChess", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieCatapult", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieCaptain", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_8_WAVES[] = {
	{ L7_8_W1, 1, 0 },
	{ L7_8_W2, 2, 0 },
	{ L7_8_W3, 2, 0 },
	{ L7_8_W4, 2, 0 },
	{ L7_8_W5, 3, 0 },
	{ L7_8_W6, 3, 0 },
	{ L7_8_W7, 4, 0 },
	{ L7_8_W8, 3, 0 },
	{ L7_8_W9, 4, 0 },
	{ L7_8_W10, 4, 0 },
	{ L7_8_W11, 5, 0 },
	{ L7_8_W12, 6, 0 },
	{ L7_8_W13, 6, 0 },
	{ L7_8_W14, 7, 0 },
	{ L7_8_W15, 6, 0 },
	{ L7_8_W16, 7, 0 },
	{ L7_8_W17, 6, 0 },
	{ L7_8_W18, 6, 0 },
	{ L7_8_W19, 6, 0 },
	{ L7_8_W20, 7, 0 },
	{ L7_8_W21, 8, 0 },
};

/* ---- Ch7 Level7_9 : Sun=300/12s/50 Wave=28 Map=TreasureIslandFrontLawnNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_9_W1[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_9_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W14[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W15[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W16[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieImppult", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W21[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W22[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieImppult", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieCaptain", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W25[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieCaptain", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_9_W26[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieImppult", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W27[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieImppult", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_9_W28[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 4 }, { "ZombieCaptain", -1, 2 }, { "ZombieImppult", -1, 3 }, { "ZombieDiscoGargantuar", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_9_WAVES[] = {
	{ L7_9_W1, 2, 0 },
	{ L7_9_W2, 3, 0 },
	{ L7_9_W3, 3, 0 },
	{ L7_9_W4, 4, 0 },
	{ L7_9_W5, 4, 0 },
	{ L7_9_W6, 4, 0 },
	{ L7_9_W7, 6, 0 },
	{ L7_9_W8, 7, 0 },
	{ L7_9_W9, 6, 0 },
	{ L7_9_W10, 8, 0 },
	{ L7_9_W11, 6, 0 },
	{ L7_9_W12, 8, 0 },
	{ L7_9_W13, 8, 0 },
	{ L7_9_W14, 8, 0 },
	{ L7_9_W15, 8, 0 },
	{ L7_9_W16, 8, 0 },
	{ L7_9_W17, 7, 0 },
	{ L7_9_W18, 9, 0 },
	{ L7_9_W19, 8, 0 },
	{ L7_9_W20, 7, 0 },
	{ L7_9_W21, 9, 0 },
	{ L7_9_W22, 8, 0 },
	{ L7_9_W23, 7, 0 },
	{ L7_9_W24, 8, 0 },
	{ L7_9_W25, 9, 0 },
	{ L7_9_W26, 7, 0 },
	{ L7_9_W27, 6, 0 },
	{ L7_9_W28, 9, 0 },
};

/* ---- Ch7 Level7_10 : Sun=300/12s/50 Wave=28 Map=TreasureIslandFrontLawnNight Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_10_W1[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W6[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieAxe", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W16[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieAxe", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieAxe", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W19[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 2 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W20[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieAxe", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_10_W21[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 5 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 4 }, { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W22[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieFatGold", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_10_W23[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieFarmer", -1, 3 }, { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W24[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieFatGold", -1, 3 }, { "ZombieCaptain", -1, 3 }, { "ZombieAxe", -1, 3 }, { "ZombieDiamond", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_10_W26[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieFatGold", -1, 3 }, { "ZombieCaptain", -1, 3 }, { "ZombieDiamond", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W27[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieFatGold", -1, 3 }, { "ZombieCaptain", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieDiamond", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_10_W28[] = { { "ZombieNormalBucket", -1, 6 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFarmer", -1, 1 }, { "ZombieFatGold", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 3 }, { "ZombieDiamond", -1, 3 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_10_WAVES[] = {
	{ L7_10_W1, 2, 0 },
	{ L7_10_W2, 2, 0 },
	{ L7_10_W3, 3, 0 },
	{ L7_10_W4, 3, 0 },
	{ L7_10_W5, 5, 0 },
	{ L7_10_W6, 4, 0 },
	{ L7_10_W7, 7, 0 },
	{ L7_10_W8, 7, 0 },
	{ L7_10_W9, 7, 0 },
	{ L7_10_W10, 5, 0 },
	{ L7_10_W11, 8, 0 },
	{ L7_10_W12, 8, 0 },
	{ L7_10_W13, 8, 0 },
	{ L7_10_W14, 8, 0 },
	{ L7_10_W15, 9, 0 },
	{ L7_10_W16, 6, 0 },
	{ L7_10_W17, 10, 0 },
	{ L7_10_W18, 9, 0 },
	{ L7_10_W19, 9, 0 },
	{ L7_10_W20, 6, 0 },
	{ L7_10_W21, 11, 0 },
	{ L7_10_W22, 8, 0 },
	{ L7_10_W23, 10, 0 },
	{ L7_10_W24, 10, 0 },
	{ L7_10_W25, 10, 0 },
	{ L7_10_W26, 8, 0 },
	{ L7_10_W27, 8, 0 },
	{ L7_10_W28, 9, 0 },
};

/* ---- Ch7 Level7_11 : Sun=300/12s/50 Wave=14 Map=TreasureIslandBackyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_11_W1[] = { { "ZombieNormalPeaShooter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_11_W2[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_11_W3[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalFirenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_11_W4[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalFirenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_11_W5[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_11_W6[] = { { "ZombieNormalPeaShooter", -1, 4 }, { "ZombieNormalThreePeater", -1, 4 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_11_W7[] = { { "ZombieNormalPeaShooter", -1, 4 }, { "ZombieNormalThreePeater", -1, 4 }, { "ZombieFarmer", -1, 1 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_11_W8[] = { { "ZombieNormalPeaShooter", -1, 4 }, { "ZombieNormalThreePeater", -1, 4 }, { "ZombieFarmer", -1, 1 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalFirenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_11_W9[] = { { "ZombieNormalPeaShooter", -1, 5 }, { "ZombieNormalThreePeater", -1, 5 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_11_W10[] = { { "ZombieNormalPeaShooter", -1, 5 }, { "ZombieNormalThreePeater", -1, 5 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalFirenut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_11_W11[] = { { "ZombieNormalPeaShooter", -1, 6 }, { "ZombieNormalThreePeater", -1, 6 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_11_W12[] = { { "ZombieNormalPeaShooter", -1, 6 }, { "ZombieNormalThreePeater", -1, 6 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieNormalFirenut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_11_W13[] = { { "ZombieNormalPeaShooter", -1, 7 }, { "ZombieNormalThreePeater", -1, 7 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_11_W14[] = { { "ZombieNormalPeaShooter", -1, 10 }, { "ZombieNormalThreePeater", -1, 10 }, { "ZombieFarmer", -1, 3 }, { "ZombieNormalSquash", -1, 10 }, { "ZombieNormalFirenut", -1, 5 }, { "ZombieDiscoFire", -1, 3 } };
static const TowerDefenseLevelWaveConfig L7_11_WAVES[] = {
	{ L7_11_W1, 1, 0 },
	{ L7_11_W2, 2, 0 },
	{ L7_11_W3, 3, 0 },
	{ L7_11_W4, 3, 0 },
	{ L7_11_W5, 4, 0 },
	{ L7_11_W6, 5, 0 },
	{ L7_11_W7, 6, 0 },
	{ L7_11_W8, 5, 0 },
	{ L7_11_W9, 6, 0 },
	{ L7_11_W10, 5, 0 },
	{ L7_11_W11, 6, 0 },
	{ L7_11_W12, 5, 0 },
	{ L7_11_W13, 6, 0 },
	{ L7_11_W14, 6, 0 },
};

/* ---- Ch7 Level7_12 : Sun=300/12s/50 Wave=21 Map=TreasureIslandBackyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_12_W1[] = { { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_12_W2[] = { { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_12_W3[] = { { "ZombieNormalStarfruit", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_12_W4[] = { { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalStarfruit", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_12_W5[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_12_W6[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_12_W7[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W8[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W9[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W10[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W11[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W12[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W13[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_12_W14[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W15[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W16[] = { { "ZombieNormalThreePeater", -1, 5 }, { "ZombieNormalStarfruit", -1, 5 }, { "ZombieFatGold", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_12_W17[] = { { "ZombieNormalThreePeater", -1, 5 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieFatGold", -1, 3 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_12_W18[] = { { "ZombieNormalThreePeater", -1, 4 }, { "ZombieNormalStarfruit", -1, 5 }, { "ZombieFatGold", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_12_W19[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieFatGold", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieCaptain", -1, 3 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_12_W20[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieFatGold", -1, 3 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieImppult", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_12_W21[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieFatGold", -1, 3 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieImppult", -1, 4 }, { "ZombieCaptain", -1, 4 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_12_WAVES[] = {
	{ L7_12_W1, 1, 0 },
	{ L7_12_W2, 1, 0 },
	{ L7_12_W3, 1, 0 },
	{ L7_12_W4, 2, 0 },
	{ L7_12_W5, 2, 0 },
	{ L7_12_W6, 2, 0 },
	{ L7_12_W7, 3, 0 },
	{ L7_12_W8, 3, 0 },
	{ L7_12_W9, 3, 0 },
	{ L7_12_W10, 4, 0 },
	{ L7_12_W11, 5, 0 },
	{ L7_12_W12, 4, 0 },
	{ L7_12_W13, 6, 0 },
	{ L7_12_W14, 6, 0 },
	{ L7_12_W15, 7, 0 },
	{ L7_12_W16, 7, 0 },
	{ L7_12_W17, 7, 0 },
	{ L7_12_W18, 7, 0 },
	{ L7_12_W19, 6, 0 },
	{ L7_12_W20, 7, 0 },
	{ L7_12_W21, 7, 0 },
};

/* ---- Ch7 Level7_13 : Sun=300/12s/50 Wave=28 Map=TreasureIslandBackyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_13_W1[] = { { "ZombieNormalCabbagepult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W2[] = { { "ZombieNormalCabbagepult", -1, 1 }, { "ZombieNormalMelonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W3[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W4[] = { { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieNormalCabbagepult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W5[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieNormalMelonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W6[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W7[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W8[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W9[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W10[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieNormalCabbagepult", -1, 1 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W11[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W12[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W13[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W14[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_13_W15[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W16[] = { { "ZombieNormalMelonpult", -1, 3 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_13_W17[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W18[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W19[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W20[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W21[] = { { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W22[] = { { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W23[] = { { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W24[] = { { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W25[] = { { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W26[] = { { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieGargantuarDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W27[] = { { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_13_W28[] = { { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieGargantuarDigger", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_13_WAVES[] = {
	{ L7_13_W1, 1, 0 },
	{ L7_13_W2, 2, 0 },
	{ L7_13_W3, 2, 0 },
	{ L7_13_W4, 2, 0 },
	{ L7_13_W5, 3, 0 },
	{ L7_13_W6, 3, 0 },
	{ L7_13_W7, 4, 0 },
	{ L7_13_W8, 5, 0 },
	{ L7_13_W9, 4, 0 },
	{ L7_13_W10, 5, 0 },
	{ L7_13_W11, 5, 0 },
	{ L7_13_W12, 5, 0 },
	{ L7_13_W13, 5, 0 },
	{ L7_13_W14, 5, 0 },
	{ L7_13_W15, 4, 0 },
	{ L7_13_W16, 4, 0 },
	{ L7_13_W17, 4, 0 },
	{ L7_13_W18, 5, 0 },
	{ L7_13_W19, 4, 0 },
	{ L7_13_W20, 5, 0 },
	{ L7_13_W21, 5, 0 },
	{ L7_13_W22, 5, 0 },
	{ L7_13_W23, 5, 0 },
	{ L7_13_W24, 5, 0 },
	{ L7_13_W25, 5, 0 },
	{ L7_13_W26, 5, 0 },
	{ L7_13_W27, 5, 0 },
	{ L7_13_W28, 7, 0 },
};

/* ---- Ch7 Level7_14 : Sun=300/12s/50 Wave=28 Map=TreasureIslandBackyard Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_14_W1[] = { { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W2[] = { { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_14_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_14_W6[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W7[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W8[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_14_W9[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W10[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_14_W11[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W12[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W13[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W14[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W15[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W16[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W17[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W18[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W19[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W20[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W21[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W22[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W23[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W24[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W25[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W26[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_14_W27[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_14_W28[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieGargantuarDigger", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_14_WAVES[] = {
	{ L7_14_W1, 1, 0 },
	{ L7_14_W2, 1, 0 },
	{ L7_14_W3, 2, 0 },
	{ L7_14_W4, 2, 0 },
	{ L7_14_W5, 3, 0 },
	{ L7_14_W6, 4, 0 },
	{ L7_14_W7, 5, 0 },
	{ L7_14_W8, 5, 0 },
	{ L7_14_W9, 6, 0 },
	{ L7_14_W10, 5, 0 },
	{ L7_14_W11, 7, 0 },
	{ L7_14_W12, 7, 0 },
	{ L7_14_W13, 7, 0 },
	{ L7_14_W14, 8, 0 },
	{ L7_14_W15, 8, 0 },
	{ L7_14_W16, 9, 0 },
	{ L7_14_W17, 9, 0 },
	{ L7_14_W18, 9, 0 },
	{ L7_14_W19, 8, 0 },
	{ L7_14_W20, 9, 0 },
	{ L7_14_W21, 9, 0 },
	{ L7_14_W22, 9, 0 },
	{ L7_14_W23, 8, 0 },
	{ L7_14_W24, 9, 0 },
	{ L7_14_W25, 10, 0 },
	{ L7_14_W26, 8, 0 },
	{ L7_14_W27, 7, 0 },
	{ L7_14_W28, 10, 0 },
};

/* ---- Ch7 Level7_15 : Sun=300/12s/50 Wave=28 Map=TreasureIslandBackyard Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_15_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalThreePeater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W6[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W7[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_15_W8[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W9[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 4 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W10[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W11[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W12[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W13[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieDigger", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W14[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieJackson", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W15[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 5 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieDigger", -1, 2 }, { "ZombieJackson", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W16[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W17[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieJackson", -1, 2 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W18[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalThreePeater", -1, 5 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieJackson", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W19[] = { { "ZombieJackson", -1, 2 }, { "ZombieDiscoGargantuar", -1, 2 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W20[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W21[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W22[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieJackson", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_15_W23[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W24[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W25[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W26[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W27[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_15_W28[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalThreePeater", -1, 4 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieJackson", -1, 3 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieBalloonpult", -1, 3 } };
static const TowerDefenseLevelWaveConfig L7_15_WAVES[] = {
	{ L7_15_W1, 2, 0 },
	{ L7_15_W2, 2, 0 },
	{ L7_15_W3, 3, 0 },
	{ L7_15_W4, 4, 0 },
	{ L7_15_W5, 4, 0 },
	{ L7_15_W6, 5, 0 },
	{ L7_15_W7, 4, 0 },
	{ L7_15_W8, 7, 0 },
	{ L7_15_W9, 7, 0 },
	{ L7_15_W10, 8, 0 },
	{ L7_15_W11, 8, 0 },
	{ L7_15_W12, 8, 0 },
	{ L7_15_W13, 8, 0 },
	{ L7_15_W14, 8, 0 },
	{ L7_15_W15, 9, 0 },
	{ L7_15_W16, 9, 0 },
	{ L7_15_W17, 5, 0 },
	{ L7_15_W18, 7, 0 },
	{ L7_15_W19, 3, 0 },
	{ L7_15_W20, 8, 0 },
	{ L7_15_W21, 8, 0 },
	{ L7_15_W22, 6, 0 },
	{ L7_15_W23, 7, 0 },
	{ L7_15_W24, 6, 0 },
	{ L7_15_W25, 7, 0 },
	{ L7_15_W26, 10, 0 },
	{ L7_15_W27, 9, 0 },
	{ L7_15_W28, 11, 0 },
};

/* ---- Ch7 Level7_16 : Sun=300/12s/50 Wave=14 Map=TreasureIslandBackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_16_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W4[] = { { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W5[] = { { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W6[] = { { "ZombieShadow", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W7[] = { { "ZombieShadow", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W8[] = { { "ZombieShadow", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W9[] = { { "ZombieFatGold", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W10[] = { { "ZombieShadow", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_16_W11[] = { { "ZombieShadow", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieDiamond", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_16_W12[] = { { "ZombieShadow", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieDiamond", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_16_W13[] = { { "ZombieFatGold", -1, 1 }, { "ZombieShadow", -1, 4 }, { "ZombieFarmer", -1, 3 }, { "ZombieDiamond", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_16_W14[] = { { "ZombieFatGold", -1, 1 }, { "ZombieShadow", -1, 5 }, { "ZombieFarmer", -1, 3 }, { "ZombieDiamond", -1, 3 } };
static const TowerDefenseLevelWaveConfig L7_16_WAVES[] = {
	{ L7_16_W1, 1, 0 },
	{ L7_16_W2, 1, 0 },
	{ L7_16_W3, 1, 0 },
	{ L7_16_W4, 1, 0 },
	{ L7_16_W5, 1, 0 },
	{ L7_16_W6, 2, 0 },
	{ L7_16_W7, 2, 0 },
	{ L7_16_W8, 3, 0 },
	{ L7_16_W9, 4, 0 },
	{ L7_16_W10, 3, 0 },
	{ L7_16_W11, 3, 0 },
	{ L7_16_W12, 3, 0 },
	{ L7_16_W13, 4, 0 },
	{ L7_16_W14, 4, 0 },
};

/* ---- Ch7 Level7_17 : Sun=300/12s/50 Wave=21 Map=TreasureIslandBackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_17_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_17_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_17_W3[] = { { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_17_W4[] = { { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_17_W5[] = { { "ZombieFootball", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_17_W6[] = { { "ZombieFootball", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_17_W7[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_17_W8[] = { { "ZombieFootball", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_17_W9[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W10[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W11[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W12[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieDiamond", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W13[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_17_W14[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_17_W15[] = { { "ZombieCat", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_17_W16[] = { { "ZombieFootball", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W17[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W18[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W19[] = { { "ZombieCat", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W20[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_17_W21[] = { { "ZombieCat", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieDiamond", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelWaveConfig L7_17_WAVES[] = {
	{ L7_17_W1, 1, 0 },
	{ L7_17_W2, 1, 0 },
	{ L7_17_W3, 1, 0 },
	{ L7_17_W4, 1, 0 },
	{ L7_17_W5, 2, 0 },
	{ L7_17_W6, 3, 0 },
	{ L7_17_W7, 4, 0 },
	{ L7_17_W8, 3, 0 },
	{ L7_17_W9, 6, 0 },
	{ L7_17_W10, 5, 0 },
	{ L7_17_W11, 6, 0 },
	{ L7_17_W12, 5, 0 },
	{ L7_17_W13, 5, 0 },
	{ L7_17_W14, 5, 0 },
	{ L7_17_W15, 5, 0 },
	{ L7_17_W16, 4, 0 },
	{ L7_17_W17, 5, 0 },
	{ L7_17_W18, 5, 0 },
	{ L7_17_W19, 5, 0 },
	{ L7_17_W20, 5, 0 },
	{ L7_17_W21, 5, 0 },
};

/* ---- Ch7 Level7_18 : Sun=300/12s/50 Wave=21 Map=TreasureIslandBackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_18_W1[] = { { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W3[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W4[] = { { "ZombieDuck", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_18_W5[] = { { "ZombieBungi", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_18_W6[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFatGold", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_18_W7[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_18_W8[] = { { "ZombieDuck", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_18_W9[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieFatGold", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W10[] = { { "ZombieNormalThreePeater", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W11[] = { { "ZombieDuck", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W12[] = { { "ZombieMerchant", -1, 1 }, { "ZombieFatGold", -1, 2 }, { "ZombieAxe", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W13[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W14[] = { { "ZombieFatGold", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieMerchant", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W15[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieBungi", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W16[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W17[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W18[] = { { "ZombieDuck", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieMerchant", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W19[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W20[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDuck", -1, 4 }, { "ZombieFatGold", -1, 2 }, { "ZombieMerchant", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_18_W21[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieMerchant", -1, 1 }, { "ZombieFatGold", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_18_WAVES[] = {
	{ L7_18_W1, 1, 0 },
	{ L7_18_W2, 2, 0 },
	{ L7_18_W3, 2, 0 },
	{ L7_18_W4, 3, 0 },
	{ L7_18_W5, 3, 0 },
	{ L7_18_W6, 3, 0 },
	{ L7_18_W7, 5, 0 },
	{ L7_18_W8, 5, 0 },
	{ L7_18_W9, 5, 0 },
	{ L7_18_W10, 5, 0 },
	{ L7_18_W11, 3, 0 },
	{ L7_18_W12, 4, 0 },
	{ L7_18_W13, 4, 0 },
	{ L7_18_W14, 4, 0 },
	{ L7_18_W15, 4, 0 },
	{ L7_18_W16, 4, 0 },
	{ L7_18_W17, 4, 0 },
	{ L7_18_W18, 5, 0 },
	{ L7_18_W19, 4, 0 },
	{ L7_18_W20, 5, 0 },
	{ L7_18_W21, 6, 0 },
};

/* ---- Ch7 Level7_19 : Sun=300/12s/50 Wave=28 Map=TreasureIslandBackyardNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_19_W1[] = { { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_19_W2[] = { { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_19_W3[] = { { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W4[] = { { "ZombieShadow", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W5[] = { { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_19_W6[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_19_W7[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_19_W8[] = { { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W9[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_19_W10[] = { { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_19_W11[] = { { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W12[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_19_W13[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W14[] = { { "ZombieMerchant", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W15[] = { { "ZombieDiamond", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W16[] = { { "ZombieShadow", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_19_W17[] = { { "ZombieSeaDemon", -1, 1 }, { "ZombieDiamond", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W18[] = { { "ZombieDiamond", -1, 3 }, { "ZombieMerchant", -1, 1 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W19[] = { { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieDiamond", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W20[] = { { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDiamond", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_19_W21[] = { { "ZombieSeaDemon", -1, 1 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_19_W22[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_19_W23[] = { { "ZombieNormalGatlingPea", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieDiamond", -1, 3 }, { "ZombieNormalStarfruit", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L7_19_W24[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDiamond", -1, 3 }, { "ZombieMerchant", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_19_W25[] = { { "ZombieMerchant", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDiamond", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombiePolevaulter", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L7_19_W26[] = { { "ZombieSeaDemon", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombieShadow", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieMerchant", -1, 1 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_19_W27[] = { { "ZombieDiamond", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_19_W28[] = { { "ZombieNormalGatlingPea", -1, 4 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieDiamond", -1, 3 }, { "ZombiePolevaulter", -1, 5 } };
static const TowerDefenseLevelWaveConfig L7_19_WAVES[] = {
	{ L7_19_W1, 1, 0 },
	{ L7_19_W2, 2, 0 },
	{ L7_19_W3, 1, 0 },
	{ L7_19_W4, 2, 0 },
	{ L7_19_W5, 2, 0 },
	{ L7_19_W6, 3, 0 },
	{ L7_19_W7, 2, 0 },
	{ L7_19_W8, 2, 0 },
	{ L7_19_W9, 2, 0 },
	{ L7_19_W10, 4, 0 },
	{ L7_19_W11, 3, 0 },
	{ L7_19_W12, 3, 0 },
	{ L7_19_W13, 4, 0 },
	{ L7_19_W14, 6, 0 },
	{ L7_19_W15, 5, 0 },
	{ L7_19_W16, 5, 0 },
	{ L7_19_W17, 6, 0 },
	{ L7_19_W18, 6, 0 },
	{ L7_19_W19, 5, 0 },
	{ L7_19_W20, 6, 0 },
	{ L7_19_W21, 7, 0 },
	{ L7_19_W22, 7, 0 },
	{ L7_19_W23, 6, 0 },
	{ L7_19_W24, 8, 0 },
	{ L7_19_W25, 7, 0 },
	{ L7_19_W26, 8, 0 },
	{ L7_19_W27, 8, 0 },
	{ L7_19_W28, 7, 0 },
};

/* ---- Ch7 Level7_20 : Sun=2500/12s/50 Wave=24 Map=TreasureIslandBackyardNight Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L7_20_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W3[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W4[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W6[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W7[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W8[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W10[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W11[] = { { "ZombieDiamond", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W12[] = { { "ZombieFarmer", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W13[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W14[] = { { "ZombieFarmer", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W16[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieAxe", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L7_20_W18[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W19[] = { { "ZombieFatGold", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L7_20_W20[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiamond", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W21[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W22[] = { { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W23[] = { { "ZombieAxe", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L7_20_W24[] = { { "ZombieMerchant", -1, 1 }, { "ZombieFatGold", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelWaveConfig L7_20_WAVES[] = {
	{ L7_20_W1, 1, 0 },
	{ L7_20_W2, 1, 0 },
	{ L7_20_W3, 1, 0 },
	{ L7_20_W4, 2, 0 },
	{ L7_20_W5, 2, 0 },
	{ L7_20_W6, 3, 0 },
	{ L7_20_W7, 3, 0 },
	{ L7_20_W8, 4, 0 },
	{ L7_20_W9, 2, 0 },
	{ L7_20_W10, 2, 0 },
	{ L7_20_W11, 3, 0 },
	{ L7_20_W12, 4, 0 },
	{ L7_20_W13, 3, 0 },
	{ L7_20_W14, 2, 0 },
	{ L7_20_W15, 3, 0 },
	{ L7_20_W16, 4, 0 },
	{ L7_20_W17, 3, 0 },
	{ L7_20_W18, 2, 0 },
	{ L7_20_W19, 2, 0 },
	{ L7_20_W20, 3, 0 },
	{ L7_20_W21, 2, 0 },
	{ L7_20_W22, 2, 0 },
	{ L7_20_W23, 3, 0 },
	{ L7_20_W24, 5, 0 },
};

/* ---- Ch8 Level8_1 : Sun=300/12s/50 Wave=14 Map=UndeadVillageLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_1_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_1_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_1_W3[] = { { "ZombieSkeleton", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_1_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_1_W5[] = { { "ZombieSkeleton", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_1_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_1_W7[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_1_W8[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_1_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_1_W10[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_1_W11[] = { { "ZombiePaper", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L8_1_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_1_W13[] = { { "ZombieFootball", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieSkeleton", -1, 5 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L8_1_W14[] = { { "ZombieSkeleton", -1, 4 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelWaveConfig L8_1_WAVES[] = {
	{ L8_1_W1, 1, 0 },
	{ L8_1_W2, 1, 0 },
	{ L8_1_W3, 3, 0 },
	{ L8_1_W4, 2, 0 },
	{ L8_1_W5, 3, 0 },
	{ L8_1_W6, 2, 0 },
	{ L8_1_W7, 4, 0 },
	{ L8_1_W8, 3, 0 },
	{ L8_1_W9, 3, 0 },
	{ L8_1_W10, 4, 0 },
	{ L8_1_W11, 3, 0 },
	{ L8_1_W12, 3, 0 },
	{ L8_1_W13, 4, 0 },
	{ L8_1_W14, 6, 0 },
};

/* ---- Ch8 Level8_2 : Sun=300/12s/50 Wave=15 Map=UndeadVillageLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_2_W1[] = { { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_2_W2[] = { { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_2_W3[] = { { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_2_W4[] = { { "ZombieSkeleton", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_2_W5[] = { { "ZombiePogo", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieSkeleton", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_2_W6[] = { { "ZombieChess", -1, 2 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_2_W7[] = { { "ZombieDigger", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_2_W8[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieSkeleton", -1, 4 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_2_W9[] = { { "ZombieChess", -1, 2 }, { "ZombiePogo", -1, 4 }, { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_2_W10[] = { { "ZombieSkeleton", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieJackson", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_2_W11[] = { { "ZombieDigger", -1, 1 }, { "ZombieChess", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_2_W12[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieChess", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_2_W13[] = { { "ZombieSkeleton", -1, 4 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_2_W14[] = { { "ZombieShadow", -1, 4 }, { "ZombieJackson", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_2_W15[] = { { "ZombieChess", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelWaveConfig L8_2_WAVES[] = {
	{ L8_2_W1, 1, 0 },
	{ L8_2_W2, 1, 0 },
	{ L8_2_W3, 1, 0 },
	{ L8_2_W4, 3, 0 },
	{ L8_2_W5, 4, 0 },
	{ L8_2_W6, 2, 0 },
	{ L8_2_W7, 4, 0 },
	{ L8_2_W8, 3, 0 },
	{ L8_2_W9, 3, 0 },
	{ L8_2_W10, 5, 0 },
	{ L8_2_W11, 3, 0 },
	{ L8_2_W12, 5, 0 },
	{ L8_2_W13, 2, 0 },
	{ L8_2_W14, 3, 0 },
	{ L8_2_W15, 5, 0 },
};

/* ---- Ch8 Level8_3 : Sun=300/12s/50 Wave=20 Map=UndeadVillageLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_3_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_3_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_3_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_3_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_3_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_3_W6[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_3_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_3_W8[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L8_3_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_3_W10[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_3_W11[] = { { "ZombieNecromancer", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_3_W12[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_3_W13[] = { { "ZombieNecromancer", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_3_W14[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_3_W15[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieVampire", -1, 2 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_3_W16[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 6 }, { "ZombieFootball", -1, 3 }, { "ZombieNecromancer", -1, 2 }, { "ZombiePaper", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L8_3_W17[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 4 }, { "ZombieVampire", -1, 4 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_3_W18[] = { { "ZombieNormalCone", -1, 6 }, { "ZombiePaper", -1, 5 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_3_W19[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 6 }, { "ZombieVampire", -1, 3 }, { "ZombieNecromancer", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_3_W20[] = { { "ZombieNormal", -1, 10 }, { "ZombieNormalCone", -1, 8 }, { "ZombiePaper", -1, 4 }, { "ZombieVampire", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieNecromancer", -1, 3 } };
static const TowerDefenseLevelWaveConfig L8_3_WAVES[] = {
	{ L8_3_W1, 1, 0 },
	{ L8_3_W2, 1, 0 },
	{ L8_3_W3, 2, 0 },
	{ L8_3_W4, 2, 0 },
	{ L8_3_W5, 3, 0 },
	{ L8_3_W6, 3, 0 },
	{ L8_3_W7, 3, 0 },
	{ L8_3_W8, 3, 0 },
	{ L8_3_W9, 3, 0 },
	{ L8_3_W10, 4, 0 },
	{ L8_3_W11, 3, 0 },
	{ L8_3_W12, 4, 0 },
	{ L8_3_W13, 4, 0 },
	{ L8_3_W14, 3, 0 },
	{ L8_3_W15, 5, 0 },
	{ L8_3_W16, 5, 0 },
	{ L8_3_W17, 4, 0 },
	{ L8_3_W18, 4, 0 },
	{ L8_3_W19, 4, 0 },
	{ L8_3_W20, 6, 0 },
};

/* ---- Ch8 Level8_4 : Sun=300/12s/50 Wave=21 Map=UndeadVillageLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_4_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieShadowCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieShadowBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadowCone", -1, 2 }, { "ZombieShadowBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombiePaper", -1, 3 }, { "ZombieBalloonCone", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W9[] = { { "ZombieNormal", -1, 5 }, { "ZombieShadow", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadowBucket", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadowCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W10[] = { { "ZombieNormal", -1, 5 }, { "ZombieShadow", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W11[] = { { "ZombieNormal", -1, 5 }, { "ZombiePaper", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonCone", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombieBalloonCone", -1, 2 }, { "ZombieShadowCone", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShadowBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W13[] = { { "ZombieNormal", -1, 6 }, { "ZombieBalloonBucket", -1, 2 }, { "ZombieBalloonCone", -1, 4 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombieBalloon", -1, 4 }, { "ZombieBalloonBucket", -1, 2 }, { "ZombieBalloonCone", -1, 2 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W15[] = { { "ZombieNormal", -1, 6 }, { "ZombieShadow", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieShadowCone", -1, 2 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_4_W16[] = { { "ZombieNormal", -1, 5 }, { "ZombieShadow", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonCone", -1, 2 }, { "ZombieShadowCone", -1, 2 }, { "ZombieYetiDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_4_W17[] = { { "ZombieNormal", -1, 8 }, { "ZombiePaper", -1, 5 }, { "ZombieShadowBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNecromancer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W18[] = { { "ZombieNormal", -1, 8 }, { "ZombieShadow", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonCone", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNecromancer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W19[] = { { "ZombieNormal", -1, 7 }, { "ZombieShadow", -1, 6 }, { "ZombieBalloonCone", -1, 4 }, { "ZombieShadowCone", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_4_W20[] = { { "ZombieNormal", -1, 7 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 5 }, { "ZombieBalloon", -1, 5 }, { "ZombieShadowBucket", -1, 4 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_4_W21[] = { { "ZombieNormal", -1, 8 }, { "ZombieShadow", -1, 5 }, { "ZombieBalloonCone", -1, 5 }, { "ZombieShadowBucket", -1, 4 }, { "ZombieYetiDigger", -1, 5 }, { "ZombieNormalWallnutABC", -1, 5 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieNecromancer", -1, 3 }, { "ZombieShadowCone", -1, 4 } };
static const TowerDefenseLevelWaveConfig L8_4_WAVES[] = {
	{ L8_4_W1, 1, 0 },
	{ L8_4_W2, 1, 0 },
	{ L8_4_W3, 2, 0 },
	{ L8_4_W4, 3, 0 },
	{ L8_4_W5, 3, 0 },
	{ L8_4_W6, 3, 0 },
	{ L8_4_W7, 6, 0 },
	{ L8_4_W8, 4, 0 },
	{ L8_4_W9, 6, 0 },
	{ L8_4_W10, 5, 0 },
	{ L8_4_W11, 6, 0 },
	{ L8_4_W12, 6, 0 },
	{ L8_4_W13, 5, 0 },
	{ L8_4_W14, 8, 0 },
	{ L8_4_W15, 5, 0 },
	{ L8_4_W16, 6, 0 },
	{ L8_4_W17, 5, 0 },
	{ L8_4_W18, 7, 0 },
	{ L8_4_W19, 6, 0 },
	{ L8_4_W20, 6, 0 },
	{ L8_4_W21, 9, 0 },
};

/* ---- Ch8 Level8_5 : Sun=300/12s/50 Wave=21 Map=UndeadVillageLawn Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_5_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_5_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W6[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W9[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_5_W10[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSkeleton", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_5_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieSkeleton", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieSkeleton", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_5_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_5_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_5_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_5_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_5_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieSkeleton", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelWaveConfig L8_5_WAVES[] = {
	{ L8_5_W1, 1, 0 },
	{ L8_5_W2, 1, 0 },
	{ L8_5_W3, 2, 0 },
	{ L8_5_W4, 2, 0 },
	{ L8_5_W5, 3, 0 },
	{ L8_5_W6, 3, 0 },
	{ L8_5_W7, 2, 0 },
	{ L8_5_W8, 3, 0 },
	{ L8_5_W9, 3, 0 },
	{ L8_5_W10, 4, 0 },
	{ L8_5_W11, 4, 0 },
	{ L8_5_W12, 3, 0 },
	{ L8_5_W13, 5, 0 },
	{ L8_5_W14, 4, 0 },
	{ L8_5_W15, 4, 0 },
	{ L8_5_W16, 4, 0 },
	{ L8_5_W17, 5, 0 },
	{ L8_5_W18, 5, 0 },
	{ L8_5_W19, 5, 0 },
	{ L8_5_W20, 4, 0 },
	{ L8_5_W21, 4, 0 },
};

/* ---- Ch8 Level8_6 : Sun=300/12s/50 Wave=14 Map=UndeadVillageHalfLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_6_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W4[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W5[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W6[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W7[] = { { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W8[] = { { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W9[] = { { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W10[] = { { "ZombieGhost", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W11[] = { { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_6_W12[] = { { "ZombieGhost", -1, 3 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W13[] = { { "ZombieGhost", -1, 4 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_6_W14[] = { { "ZombieGhost", -1, 4 }, { "ZombieHypnotist", -1, 2 } };
static const TowerDefenseLevelWaveConfig L8_6_WAVES[] = {
	{ L8_6_W1, 1, 0 },
	{ L8_6_W2, 1, 0 },
	{ L8_6_W3, 1, 0 },
	{ L8_6_W4, 1, 0 },
	{ L8_6_W5, 1, 0 },
	{ L8_6_W6, 1, 0 },
	{ L8_6_W7, 1, 0 },
	{ L8_6_W8, 1, 0 },
	{ L8_6_W9, 1, 0 },
	{ L8_6_W10, 2, 0 },
	{ L8_6_W11, 1, 0 },
	{ L8_6_W12, 2, 0 },
	{ L8_6_W13, 2, 0 },
	{ L8_6_W14, 2, 0 },
};

/* ---- Ch8 Level8_7 : Sun=300/12s/50 Wave=21 Map=UndeadVillageHalfLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_7_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W3[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieGhost", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W11[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieGhost", -1, 2 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W12[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W13[] = { { "ZombieImpSnail", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieVampire", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_7_W14[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieGhost", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W16[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W17[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_7_W18[] = { { "ZombieGhost", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieVampire", -1, 3 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W19[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieGhost", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_7_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieVampire", -1, 3 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_7_W21[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieImpSnail", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieGhost", -1, 4 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelWaveConfig L8_7_WAVES[] = {
	{ L8_7_W1, 1, 0 },
	{ L8_7_W2, 1, 0 },
	{ L8_7_W3, 1, 0 },
	{ L8_7_W4, 2, 0 },
	{ L8_7_W5, 3, 0 },
	{ L8_7_W6, 3, 0 },
	{ L8_7_W7, 4, 0 },
	{ L8_7_W8, 3, 0 },
	{ L8_7_W9, 3, 0 },
	{ L8_7_W10, 4, 0 },
	{ L8_7_W11, 5, 0 },
	{ L8_7_W12, 4, 0 },
	{ L8_7_W13, 5, 0 },
	{ L8_7_W14, 4, 0 },
	{ L8_7_W15, 4, 0 },
	{ L8_7_W16, 3, 0 },
	{ L8_7_W17, 3, 0 },
	{ L8_7_W18, 4, 0 },
	{ L8_7_W19, 4, 0 },
	{ L8_7_W20, 4, 0 },
	{ L8_7_W21, 6, 0 },
};

/* ---- Ch8 Level8_8 : Sun=500/12s/50 Wave=14 Map=UndeadVillageHalfLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_8_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_8_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_8_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_8_W4[] = { { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_8_W5[] = { { "ZombieImppult", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_8_W6[] = { { "ZombieFarmer", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieImppult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_8_W7[] = { { "ZombieFarmer", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_8_W8[] = { { "ZombieFarmer", -1, 3 }, { "ZombieImppult", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_8_W9[] = { { "ZombieFarmer", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_8_W10[] = { { "ZombieFarmer", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieImpDiggerSpike", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_8_W11[] = { { "ZombieFarmer", -1, 3 }, { "ZombieImppult", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieImpDiggerSpike", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_8_W12[] = { { "ZombieFarmer", -1, 3 }, { "ZombieImppult", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieImpDiggerSpike", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_8_W13[] = { { "ZombieFarmer", -1, 3 }, { "ZombieImppult", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieImpDiggerSpike", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_8_W14[] = { { "ZombieFarmer", -1, 5 }, { "ZombieImppult", -1, 5 }, { "ZombieDigger", -1, 3 }, { "ZombieImpDiggerSpike", -1, 4 } };
static const TowerDefenseLevelWaveConfig L8_8_WAVES[] = {
	{ L8_8_W1, 1, 0 },
	{ L8_8_W2, 1, 0 },
	{ L8_8_W3, 1, 0 },
	{ L8_8_W4, 1, 0 },
	{ L8_8_W5, 2, 0 },
	{ L8_8_W6, 3, 0 },
	{ L8_8_W7, 3, 0 },
	{ L8_8_W8, 4, 0 },
	{ L8_8_W9, 3, 0 },
	{ L8_8_W10, 4, 0 },
	{ L8_8_W11, 4, 0 },
	{ L8_8_W12, 4, 0 },
	{ L8_8_W13, 4, 0 },
	{ L8_8_W14, 4, 0 },
};

/* ---- Ch8 Level8_9 : Sun=300/12s/50 Wave=28 Map=UndeadVillageHalfLawn Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_9_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W4[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W5[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W6[] = { { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W7[] = { { "ZombieGhost", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W9[] = { { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W10[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W11[] = { { "ZombieNecromancer", -1, 1 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W12[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W14[] = { { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W15[] = { { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieGhost", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W16[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W17[] = { { "ZombieFarmer", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W18[] = { { "ZombieNecromancer", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieSkeleton", -1, 1 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W19[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_9_W20[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W21[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieNecromancer", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W22[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W23[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieNecromancer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W24[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W25[] = { { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W26[] = { { "ZombieFarmer", -1, 2 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_9_W27[] = { { "ZombieFarmer", -1, 2 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_9_W28[] = { { "ZombieFarmer", -1, 2 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelWaveConfig L8_9_WAVES[] = {
	{ L8_9_W1, 1, 0 },
	{ L8_9_W2, 1, 0 },
	{ L8_9_W3, 1, 0 },
	{ L8_9_W4, 1, 0 },
	{ L8_9_W5, 1, 0 },
	{ L8_9_W6, 1, 0 },
	{ L8_9_W7, 3, 0 },
	{ L8_9_W8, 2, 0 },
	{ L8_9_W9, 1, 0 },
	{ L8_9_W10, 3, 0 },
	{ L8_9_W11, 2, 0 },
	{ L8_9_W12, 3, 0 },
	{ L8_9_W13, 2, 0 },
	{ L8_9_W14, 2, 0 },
	{ L8_9_W15, 4, 0 },
	{ L8_9_W16, 2, 0 },
	{ L8_9_W17, 4, 0 },
	{ L8_9_W18, 4, 0 },
	{ L8_9_W19, 2, 0 },
	{ L8_9_W20, 3, 0 },
	{ L8_9_W21, 4, 0 },
	{ L8_9_W22, 2, 0 },
	{ L8_9_W23, 3, 0 },
	{ L8_9_W24, 4, 0 },
	{ L8_9_W25, 3, 0 },
	{ L8_9_W26, 5, 0 },
	{ L8_9_W27, 3, 0 },
	{ L8_9_W28, 6, 0 },
};

/* ---- Ch8 Level8_10 : Sun=300/12s/50 Wave=21 Map=UndeadVillageHalfLawn Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_10_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_10_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_10_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieSkeleton", -1, 3 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancer", -1, 1 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_10_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 5 }, { "ZombiePaper", -1, 4 }, { "ZombieSkeleton", -1, 4 }, { "ZombieGhost", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieSkeleton", -1, 4 }, { "ZombieNecromancer", -1, 1 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_10_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieSkeleton", -1, 4 }, { "ZombieNecromancer", -1, 1 }, { "ZombieGhost", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W14[] = { { "ZombieNormal", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieSkeleton", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieGhost", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_10_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieSkeleton", -1, 3 }, { "ZombieNormal", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_10_W16[] = { { "ZombieNormal", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieSkeleton", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieSkeleton", -1, 4 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieGhost", -1, 4 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieSkeleton", -1, 4 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieGhost", -1, 4 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_10_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieSkeleton", -1, 4 }, { "ZombieNormal", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieGhost", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_10_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieSkeleton", -1, 3 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieGhost", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_10_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePaper", -1, 5 }, { "ZombieSkeleton", -1, 4 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig L8_10_WAVES[] = {
	{ L8_10_W1, 2, 0 },
	{ L8_10_W2, 3, 0 },
	{ L8_10_W3, 3, 0 },
	{ L8_10_W4, 3, 0 },
	{ L8_10_W5, 4, 0 },
	{ L8_10_W6, 4, 0 },
	{ L8_10_W7, 4, 0 },
	{ L8_10_W8, 5, 0 },
	{ L8_10_W9, 5, 0 },
	{ L8_10_W10, 6, 0 },
	{ L8_10_W11, 6, 0 },
	{ L8_10_W12, 6, 0 },
	{ L8_10_W13, 7, 0 },
	{ L8_10_W14, 8, 0 },
	{ L8_10_W15, 7, 0 },
	{ L8_10_W16, 7, 0 },
	{ L8_10_W17, 8, 0 },
	{ L8_10_W18, 9, 0 },
	{ L8_10_W19, 7, 0 },
	{ L8_10_W20, 7, 0 },
	{ L8_10_W21, 9, 0 },
};

/* ---- Ch8 Level8_11 : Sun=300/12s/50 Wave=14 Map=UndeadVillageEmpty Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_11_W1[] = { { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_11_W2[] = { { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_11_W3[] = { { "ZombieImpPeashooterZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_11_W4[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieImpPeashooterZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_11_W5[] = { { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_11_W6[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieImpPeashooterZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_11_W7[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_11_W8[] = { { "ZombieFootballBlackFumeShroom", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_11_W9[] = { { "ZombieSkeleton", -1, 6 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_11_W10[] = { { "ZombieSkeleton", -1, 4 }, { "ZombieFootballBlackFumeShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_11_W11[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_11_W12[] = { { "ZombieImpPeashooterZ", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieSkeleton", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L8_11_W13[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 2 }, { "ZombieSkeleton", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_11_W14[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 2 }, { "ZombieImpPeashooterZ", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelWaveConfig L8_11_WAVES[] = {
	{ L8_11_W1, 1, 0 },
	{ L8_11_W2, 1, 0 },
	{ L8_11_W3, 1, 0 },
	{ L8_11_W4, 2, 0 },
	{ L8_11_W5, 1, 0 },
	{ L8_11_W6, 2, 0 },
	{ L8_11_W7, 3, 0 },
	{ L8_11_W8, 2, 0 },
	{ L8_11_W9, 3, 0 },
	{ L8_11_W10, 2, 0 },
	{ L8_11_W11, 3, 0 },
	{ L8_11_W12, 3, 0 },
	{ L8_11_W13, 4, 0 },
	{ L8_11_W14, 6, 0 },
};

/* ---- Ch8 Level8_12 : Sun=300/12s/50 Wave=21 Map=UndeadVillageEmpty Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_12_W1[] = { { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_12_W2[] = { { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_12_W3[] = { { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_12_W4[] = { { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieSkeleton", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_12_W5[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieSkeleton", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_12_W6[] = { { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_12_W7[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W8[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W9[] = { { "ZombieGhost", -1, 2 }, { "ZombieSkeleton", -1, 5 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_12_W10[] = { { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W11[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieGhost", -1, 3 }, { "ZombieImpDiggerSpike", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_12_W12[] = { { "ZombieGhost", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W13[] = { { "ZombieSkeleton", -1, 5 }, { "ZombieImpDiggerSpike", -1, 3 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_12_W14[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieImpDiggerSpike", -1, 3 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_12_W15[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieImpDiggerSpike", -1, 3 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W16[] = { { "ZombieGhost", -1, 3 }, { "ZombieImpPeashooterZ", -1, 4 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W17[] = { { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W18[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W19[] = { { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieImpDiggerSpike", -1, 3 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_12_W20[] = { { "ZombieGhost", -1, 3 }, { "ZombieSkeleton", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_12_W21[] = { { "ZombieGhost", -1, 3 }, { "ZombieSkeleton", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelWaveConfig L8_12_WAVES[] = {
	{ L8_12_W1, 1, 0 },
	{ L8_12_W2, 1, 0 },
	{ L8_12_W3, 1, 0 },
	{ L8_12_W4, 2, 0 },
	{ L8_12_W5, 2, 0 },
	{ L8_12_W6, 1, 0 },
	{ L8_12_W7, 2, 0 },
	{ L8_12_W8, 2, 0 },
	{ L8_12_W9, 3, 0 },
	{ L8_12_W10, 2, 0 },
	{ L8_12_W11, 3, 0 },
	{ L8_12_W12, 3, 0 },
	{ L8_12_W13, 4, 0 },
	{ L8_12_W14, 3, 0 },
	{ L8_12_W15, 3, 0 },
	{ L8_12_W16, 4, 0 },
	{ L8_12_W17, 4, 0 },
	{ L8_12_W18, 4, 0 },
	{ L8_12_W19, 4, 0 },
	{ L8_12_W20, 5, 0 },
	{ L8_12_W21, 5, 0 },
};

/* ---- Ch8 Level8_13 : Sun=300/12s/50 Wave=21 Map=UndeadVillageEmpty Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_13_W1[] = { { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W2[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W3[] = { { "ZombieNormalSunflower", -1, 1 }, { "ZombieImpPeashooterZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W4[] = { { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W5[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W6[] = { { "ZombieImpPeashooterZ", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W7[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W8[] = { { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_13_W9[] = { { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalSunflower", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_13_W10[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_13_W11[] = { { "ZombieNormalWallnut", -1, 4 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_13_W12[] = { { "ZombieNecromancerG", 5, 2 }, { "ZombieGargantuarWallnutZ", 5, 1 }, { "ZombieNormalLmitater", 5, 2 }, { "ZombieImpPeashooterZ", 5, 2 } };
static const TowerDefenseLevelSpawnConfig L8_13_W13[] = { { "ZombieNormalWallnut", -1, 5 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_13_W14[] = { { "ZombieNormalWallnut", -1, 5 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieGargantuarWallnutZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W15[] = { { "ZombieNormalLmitater", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_13_W16[] = { { "ZombieNormalWallnut", -1, 5 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieGargantuarWallnutZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W17[] = { { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_13_W18[] = { { "ZombieNormalWallnut", -1, 4 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieGargantuarWallnutZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W19[] = { { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_13_W20[] = { { "ZombieNormalWallnut", -1, 5 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieGargantuarWallnutZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_13_W21[] = { { "ZombieNormalWallnut", -1, 6 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelWaveConfig L8_13_WAVES[] = {
	{ L8_13_W1, 1, 0 },
	{ L8_13_W2, 2, 0 },
	{ L8_13_W3, 2, 0 },
	{ L8_13_W4, 2, 0 },
	{ L8_13_W5, 3, 0 },
	{ L8_13_W6, 2, 0 },
	{ L8_13_W7, 5, 0 },
	{ L8_13_W8, 4, 0 },
	{ L8_13_W9, 4, 0 },
	{ L8_13_W10, 3, 0 },
	{ L8_13_W11, 3, 0 },
	{ L8_13_W12, 4, 0 },
	{ L8_13_W13, 4, 0 },
	{ L8_13_W14, 4, 0 },
	{ L8_13_W15, 3, 0 },
	{ L8_13_W16, 4, 0 },
	{ L8_13_W17, 3, 0 },
	{ L8_13_W18, 3, 0 },
	{ L8_13_W19, 4, 0 },
	{ L8_13_W20, 3, 0 },
	{ L8_13_W21, 7, 0 },
};

/* ---- Ch8 Level8_14 : Sun=300/12s/50 Wave=28 Map=UndeadVillageEmpty Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_14_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_14_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_14_W3[] = { { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_14_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_14_W5[] = { { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_14_W6[] = { { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_14_W7[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_14_W8[] = { { "ZombieGhost", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_14_W9[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_14_W10[] = { { "ZombieZamboni", -1, 1 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_14_W11[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_14_W12[] = { { "ZombieGhost", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_14_W13[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_14_W14[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_14_W15[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalWallnut", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_14_W16[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieImppult", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_14_W17[] = { { "ZombieGhost", -1, 2 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_14_W18[] = { { "ZombieImppult", -1, 1 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalWallnut", -1, 6 }, { "ZombieNormalFirenut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_14_W19[] = { { "ZombieZamboni", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_14_W20[] = { { "ZombieNecromancerG", -1, 1 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_14_W21[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieImppult", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_14_W22[] = { { "ZombieZamboni", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalStarfruit", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_14_W23[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalStarfruit", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_14_W24[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNecromancerG", -1, 3 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_14_W25[] = { { "ZombieGhost", -1, 3 }, { "ZombieZamboni", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_14_W26[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieImppult", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalWallnut", -1, 6 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_14_W27[] = { { "ZombieImppult", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalStarfruit", -1, 6 } };
static const TowerDefenseLevelSpawnConfig L8_14_W28[] = { { "ZombieZamboni", -1, 5 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieImppult", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieZambonipult", -1, 2 }, { "ZombieNormalWallnut", -1, 3 } };
static const TowerDefenseLevelWaveConfig L8_14_WAVES[] = {
	{ L8_14_W1, 1, 0 },
	{ L8_14_W2, 1, 0 },
	{ L8_14_W3, 1, 0 },
	{ L8_14_W4, 1, 0 },
	{ L8_14_W5, 2, 0 },
	{ L8_14_W6, 1, 0 },
	{ L8_14_W7, 3, 0 },
	{ L8_14_W8, 3, 0 },
	{ L8_14_W9, 3, 0 },
	{ L8_14_W10, 3, 0 },
	{ L8_14_W11, 3, 0 },
	{ L8_14_W12, 3, 0 },
	{ L8_14_W13, 4, 0 },
	{ L8_14_W14, 4, 0 },
	{ L8_14_W15, 3, 0 },
	{ L8_14_W16, 4, 0 },
	{ L8_14_W17, 4, 0 },
	{ L8_14_W18, 5, 0 },
	{ L8_14_W19, 4, 0 },
	{ L8_14_W20, 4, 0 },
	{ L8_14_W21, 5, 0 },
	{ L8_14_W22, 3, 0 },
	{ L8_14_W23, 4, 0 },
	{ L8_14_W24, 5, 0 },
	{ L8_14_W25, 3, 0 },
	{ L8_14_W26, 6, 0 },
	{ L8_14_W27, 5, 0 },
	{ L8_14_W28, 7, 0 },
};

/* ---- Ch8 Level8_15 : Sun=300/12s/50 Wave=21 Map=UndeadVillageEmpty Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_15_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpPeashooterZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieImpPeashooterZ", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieZamboni", -1, 1 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_15_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_15_W21[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieGargantuarWallnutZ", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieHypno", -1, 3 } };
static const TowerDefenseLevelWaveConfig L8_15_WAVES[] = {
	{ L8_15_W1, 2, 0 },
	{ L8_15_W2, 2, 0 },
	{ L8_15_W3, 4, 0 },
	{ L8_15_W4, 3, 0 },
	{ L8_15_W5, 5, 0 },
	{ L8_15_W6, 5, 0 },
	{ L8_15_W7, 6, 0 },
	{ L8_15_W8, 5, 0 },
	{ L8_15_W9, 7, 0 },
	{ L8_15_W10, 5, 0 },
	{ L8_15_W11, 7, 0 },
	{ L8_15_W12, 7, 0 },
	{ L8_15_W13, 6, 0 },
	{ L8_15_W14, 9, 0 },
	{ L8_15_W15, 8, 0 },
	{ L8_15_W16, 7, 0 },
	{ L8_15_W17, 8, 0 },
	{ L8_15_W18, 8, 0 },
	{ L8_15_W19, 9, 0 },
	{ L8_15_W20, 9, 0 },
	{ L8_15_W21, 10, 0 },
};

/* ---- Ch8 Level8_16 : Sun=500/12s/50 Wave=14 Map=UndeadVillageBroken Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_16_W1[] = { { "ZombieNormal", -1, 2 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_16_W2[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_16_W3[] = { { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_16_W4[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_16_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieHypno", -1, 1 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_16_W6[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNecromancer", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_16_W7[] = { { "ZombieSkeleton", -1, 5 }, { "ZombieNecromancer", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_16_W8[] = { { "ZombieGhost", -1, 3 }, { "ZombieSkeleton", -1, 5 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_16_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieHypno", -1, 1 }, { "ZombieSkeleton", -1, 4 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_16_W10[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieGhost", -1, 3 }, { "ZombieHypno", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_16_W11[] = { { "ZombieGhost", -1, 3 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombieSkeleton", -1, 4 }, { "ZombieNecromancer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_16_W12[] = { { "ZombieSkeleton", -1, 5 }, { "ZombieNecromancer", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_16_W13[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNormal", -1, 6 }, { "ZombieNecromancer", -1, 1 }, { "ZombieImpSnail", -1, 3 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_16_W14[] = { { "ZombieGhost", -1, 3 }, { "ZombieHypno", -1, 2 }, { "ZombieNecromancer", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieSkeleton", -1, 7 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieImpSnail", -1, 3 } };
static const TowerDefenseLevelWaveConfig L8_16_WAVES[] = {
	{ L8_16_W1, 2, 0 },
	{ L8_16_W2, 3, 0 },
	{ L8_16_W3, 1, 0 },
	{ L8_16_W4, 2, 0 },
	{ L8_16_W5, 3, 0 },
	{ L8_16_W6, 4, 0 },
	{ L8_16_W7, 5, 0 },
	{ L8_16_W8, 3, 0 },
	{ L8_16_W9, 5, 0 },
	{ L8_16_W10, 5, 0 },
	{ L8_16_W11, 5, 0 },
	{ L8_16_W12, 4, 0 },
	{ L8_16_W13, 5, 0 },
	{ L8_16_W14, 7, 0 },
};

/* ---- Ch8 Level8_17 : Sun=300/12s/50 Wave=14 Map=UndeadVillageBroken Bank=Preset Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_17_W1[] = { { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_17_W2[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_17_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_17_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_17_W5[] = { { "ZombieBalloonColour", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_17_W6[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_17_W7[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_17_W8[] = { { "ZombieBalloonColour", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_17_W9[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_17_W10[] = { { "ZombieBalloonColour", -1, 4 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_17_W11[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_17_W12[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_17_W13[] = { { "ZombieBalloonColour", -1, 4 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_17_W14[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieImpCloud", -1, 1 } };
static const TowerDefenseLevelWaveConfig L8_17_WAVES[] = {
	{ L8_17_W1, 1, 0 },
	{ L8_17_W2, 1, 0 },
	{ L8_17_W3, 3, 0 },
	{ L8_17_W4, 3, 0 },
	{ L8_17_W5, 4, 0 },
	{ L8_17_W6, 2, 0 },
	{ L8_17_W7, 4, 0 },
	{ L8_17_W8, 5, 0 },
	{ L8_17_W9, 3, 0 },
	{ L8_17_W10, 4, 0 },
	{ L8_17_W11, 5, 0 },
	{ L8_17_W12, 5, 0 },
	{ L8_17_W13, 4, 0 },
	{ L8_17_W14, 6, 0 },
};

/* ---- Ch8 Level8_18 : Sun=500/12s/50 Wave=21 Map=UndeadVillageBroken Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_18_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_18_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_18_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W5[] = { { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_18_W6[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_18_W7[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W8[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W9[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W10[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W11[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W12[] = { { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W13[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W14[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieHypnotist", -1, 2 }, { "ZombieHypno", -1, 1 }, { "ZombieImpCloud", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W15[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieHypno", -1, 1 }, { "ZombieImpCloud", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W16[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W17[] = { { "ZombieHypnotist", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieHypno", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieImpCloud", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_18_W18[] = { { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieHypnotist", -1, 2 }, { "ZombieImpCloud", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_18_W19[] = { { "ZombieNecromancerG", -1, 2 }, { "ZombieHypnotist", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieHypno", -1, 1 }, { "ZombieImpCloud", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_18_W20[] = { { "ZombieNormalSunflower", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieHypno", -1, 2 }, { "ZombieImpCloud", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_18_W21[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieHypno", -1, 1 }, { "ZombieImpCloud", -1, 3 } };
static const TowerDefenseLevelWaveConfig L8_18_WAVES[] = {
	{ L8_18_W1, 1, 0 },
	{ L8_18_W2, 1, 0 },
	{ L8_18_W3, 2, 0 },
	{ L8_18_W4, 2, 0 },
	{ L8_18_W5, 2, 0 },
	{ L8_18_W6, 2, 0 },
	{ L8_18_W7, 3, 0 },
	{ L8_18_W8, 3, 0 },
	{ L8_18_W9, 3, 0 },
	{ L8_18_W10, 5, 0 },
	{ L8_18_W11, 4, 0 },
	{ L8_18_W12, 4, 0 },
	{ L8_18_W13, 5, 0 },
	{ L8_18_W14, 6, 0 },
	{ L8_18_W15, 7, 0 },
	{ L8_18_W16, 5, 0 },
	{ L8_18_W17, 7, 0 },
	{ L8_18_W18, 4, 0 },
	{ L8_18_W19, 5, 0 },
	{ L8_18_W20, 5, 0 },
	{ L8_18_W21, 7, 0 },
};

/* ---- Ch8 Level8_19 : Sun=500/12s/50 Wave=21 Map=UndeadVillageBroken Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_19_W1[] = { { "ZombieNormalCone", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W2[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_19_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W4[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_19_W5[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W6[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W7[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_19_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulterHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W10[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W11[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNecromancer", -1, 2 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W12[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNecromancer", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombiePolevaulterHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W13[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombiePolevaulterHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W14[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W15[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W16[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W17[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNecromancer", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulterHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W18[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W19[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W20[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNecromancer", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_19_W21[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancerB", -1, 1 }, { "ZombiePolevaulterHelmet", -1, 1 } };
static const TowerDefenseLevelWaveConfig L8_19_WAVES[] = {
	{ L8_19_W1, 1, 0 },
	{ L8_19_W2, 1, 0 },
	{ L8_19_W3, 2, 0 },
	{ L8_19_W4, 2, 0 },
	{ L8_19_W5, 2, 0 },
	{ L8_19_W6, 2, 0 },
	{ L8_19_W7, 2, 0 },
	{ L8_19_W8, 3, 0 },
	{ L8_19_W9, 3, 0 },
	{ L8_19_W10, 3, 0 },
	{ L8_19_W11, 4, 0 },
	{ L8_19_W12, 5, 0 },
	{ L8_19_W13, 4, 0 },
	{ L8_19_W14, 4, 0 },
	{ L8_19_W15, 4, 0 },
	{ L8_19_W16, 5, 0 },
	{ L8_19_W17, 5, 0 },
	{ L8_19_W18, 4, 0 },
	{ L8_19_W19, 5, 0 },
	{ L8_19_W20, 5, 0 },
	{ L8_19_W21, 6, 0 },
};

/* ---- Ch8 Level8_20 : Sun=300/12s/50 Wave=28 Map=UndeadVillageBroken Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L8_20_W1[] = { { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W2[] = { { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W3[] = { { "ZombieSkeleton", -1, 1 }, { "ZombieImpPeashooterZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W4[] = { { "ZombieNecromancer", -1, 1 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_20_W5[] = { { "ZombieImpPeashooterZ", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W6[] = { { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieSkeleton", -1, 1 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_20_W7[] = { { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieNecromancer", -1, 1 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W8[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieGhost", -1, 1 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_20_W9[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieImpPeashooterZ", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_20_W10[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W11[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieGhost", -1, 1 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W12[] = { { "ZombieGhost", -1, 2 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieImpPeashooterZ", -1, 4 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W13[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieImpPeashooterZ", -1, 4 }, { "ZombieHypno", -1, 2 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W14[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieImpPeashooterZ", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_20_W15[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieGhost", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieImpCloud", -1, 1 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_20_W16[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieImpCloud", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieHypno", -1, 1 }, { "ZombieImpPeashooterZ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_20_W17[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W18[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W19[] = { { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W20[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieImpCloud", -1, 2 }, { "ZombieImpPeashooterZ", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L8_20_W21[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieGhost", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_20_W22[] = { { "ZombieGhost", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieGargantuarWallnutZ", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W23[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieImpDiggerSpike", -1, 1 }, { "ZombieImpCloud", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieNecromancer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L8_20_W24[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieGhost", -1, 1 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W25[] = { { "ZombieNecromancerG", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieHypno", -1, 1 }, { "ZombieNecromancer", -1, 2 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L8_20_W26[] = { { "ZombieSkeleton", -1, 4 }, { "ZombieNecromancer", -1, 1 }, { "ZombieGargantuarWallnutZ", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieImpCloud", -1, 1 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W27[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieGhost", -1, 2 }, { "ZombieImpCloud", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieHypno", -1, 2 }, { "ZombieImpPeashooterZ", -1, 3 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L8_20_W28[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieImpPeashooterZ", -1, 4 }, { "ZombieGargantuarWallnutZ", -1, 2 }, { "ZombieImpCloud", -1, 2 } };
static const TowerDefenseLevelWaveConfig L8_20_WAVES[] = {
	{ L8_20_W1, 1, 0 },
	{ L8_20_W2, 1, 0 },
	{ L8_20_W3, 2, 0 },
	{ L8_20_W4, 2, 0 },
	{ L8_20_W5, 3, 0 },
	{ L8_20_W6, 3, 0 },
	{ L8_20_W7, 3, 0 },
	{ L8_20_W8, 4, 0 },
	{ L8_20_W9, 4, 0 },
	{ L8_20_W10, 4, 0 },
	{ L8_20_W11, 5, 0 },
	{ L8_20_W12, 5, 0 },
	{ L8_20_W13, 4, 0 },
	{ L8_20_W14, 5, 0 },
	{ L8_20_W15, 5, 0 },
	{ L8_20_W16, 6, 0 },
	{ L8_20_W17, 6, 0 },
	{ L8_20_W18, 5, 0 },
	{ L8_20_W19, 4, 0 },
	{ L8_20_W20, 5, 0 },
	{ L8_20_W21, 6, 0 },
	{ L8_20_W22, 5, 0 },
	{ L8_20_W23, 6, 0 },
	{ L8_20_W24, 5, 0 },
	{ L8_20_W25, 6, 0 },
	{ L8_20_W26, 6, 0 },
	{ L8_20_W27, 7, 0 },
	{ L8_20_W28, 7, 0 },
};

/* ---- Ch9 Level9_1 : Sun=200/12s/15 Wave=14 Map=Laboratory Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_1_W1[] = { { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_1_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_1_W3[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_1_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_1_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_1_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_1_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_1_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_1_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_1_W10[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_1_W11[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_1_W12[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieImphacker", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_1_W13[] = { { "ZombieImphacker", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_1_W14[] = { { "ZombieImphacker", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelWaveConfig L9_1_WAVES[] = {
	{ L9_1_W1, 1, 0 },
	{ L9_1_W2, 1, 0 },
	{ L9_1_W3, 1, 0 },
	{ L9_1_W4, 2, 0 },
	{ L9_1_W5, 2, 0 },
	{ L9_1_W6, 2, 0 },
	{ L9_1_W7, 3, 0 },
	{ L9_1_W8, 3, 0 },
	{ L9_1_W9, 3, 0 },
	{ L9_1_W10, 4, 0 },
	{ L9_1_W11, 4, 0 },
	{ L9_1_W12, 3, 0 },
	{ L9_1_W13, 4, 0 },
	{ L9_1_W14, 4, 0 },
};

/* ---- Ch9 Level9_2 : Sun=200/12s/15 Wave=21 Map=Laboratory Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_2_W1[] = { { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_2_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_2_W3[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_2_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_2_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W8[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_2_W9[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W10[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W11[] = { { "ZombiePolestriker", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_2_W12[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_2_W13[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W14[] = { { "ZombiePolestriker", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_2_W15[] = { { "ZombieImphacker", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_2_W16[] = { { "ZombieImphacker", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W17[] = { { "ZombieImphacker", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W18[] = { { "ZombieImphacker", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W19[] = { { "ZombieImphacker", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W20[] = { { "ZombieImphacker", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_2_W21[] = { { "ZombieImphacker", -1, 4 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelWaveConfig L9_2_WAVES[] = {
	{ L9_2_W1, 1, 0 },
	{ L9_2_W2, 1, 0 },
	{ L9_2_W3, 1, 0 },
	{ L9_2_W4, 2, 0 },
	{ L9_2_W5, 2, 0 },
	{ L9_2_W6, 3, 0 },
	{ L9_2_W7, 3, 0 },
	{ L9_2_W8, 3, 0 },
	{ L9_2_W9, 3, 0 },
	{ L9_2_W10, 2, 0 },
	{ L9_2_W11, 4, 0 },
	{ L9_2_W12, 4, 0 },
	{ L9_2_W13, 3, 0 },
	{ L9_2_W14, 3, 0 },
	{ L9_2_W15, 3, 0 },
	{ L9_2_W16, 3, 0 },
	{ L9_2_W17, 4, 0 },
	{ L9_2_W18, 4, 0 },
	{ L9_2_W19, 4, 0 },
	{ L9_2_W20, 4, 0 },
	{ L9_2_W21, 4, 0 },
};

/* ---- Ch9 Level9_3 : Sun=200/12s/15 Wave=14 Map=Laboratory Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_3_W1[] = { { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_3_W2[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_3_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_3_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_3_W5[] = { { "ZombiePortal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_3_W6[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_3_W7[] = { { "ZombiePortal", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_3_W8[] = { { "ZombieMagnetic", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_3_W9[] = { { "ZombiePortal", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_3_W10[] = { { "ZombiePortal", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_3_W11[] = { { "ZombiePortal", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_3_W12[] = { { "ZombieMagnetic", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_3_W13[] = { { "ZombiePortal", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_3_W14[] = { { "ZombiePortal", -1, 3 }, { "ZombieMagnetic", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelWaveConfig L9_3_WAVES[] = {
	{ L9_3_W1, 1, 0 },
	{ L9_3_W2, 1, 0 },
	{ L9_3_W3, 2, 0 },
	{ L9_3_W4, 2, 0 },
	{ L9_3_W5, 2, 0 },
	{ L9_3_W6, 2, 0 },
	{ L9_3_W7, 4, 0 },
	{ L9_3_W8, 3, 0 },
	{ L9_3_W9, 3, 0 },
	{ L9_3_W10, 2, 0 },
	{ L9_3_W11, 3, 0 },
	{ L9_3_W12, 3, 0 },
	{ L9_3_W13, 4, 0 },
	{ L9_3_W14, 4, 0 },
};

/* ---- Ch9 Level9_4 : Sun=500/12s/15 Wave=21 Map=Laboratory Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_4_W1[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_4_W4[] = { { "ZombiePortal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W6[] = { { "ZombiePortal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_4_W8[] = { { "ZombieImphacker", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_4_W9[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombiePortal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W10[] = { { "ZombieFootball", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_4_W11[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W12[] = { { "ZombieImppult", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W13[] = { { "ZombiePortal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W14[] = { { "ZombieImppult", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_4_W15[] = { { "ZombiePortal", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_4_W16[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W17[] = { { "ZombiePortal", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_4_W18[] = { { "ZombieFootball", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W19[] = { { "ZombieImppult", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_4_W20[] = { { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_4_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelWaveConfig L9_4_WAVES[] = {
	{ L9_4_W1, 1, 0 },
	{ L9_4_W2, 2, 0 },
	{ L9_4_W3, 2, 0 },
	{ L9_4_W4, 2, 0 },
	{ L9_4_W5, 3, 0 },
	{ L9_4_W6, 3, 0 },
	{ L9_4_W7, 4, 0 },
	{ L9_4_W8, 3, 0 },
	{ L9_4_W9, 4, 0 },
	{ L9_4_W10, 4, 0 },
	{ L9_4_W11, 4, 0 },
	{ L9_4_W12, 5, 0 },
	{ L9_4_W13, 4, 0 },
	{ L9_4_W14, 6, 0 },
	{ L9_4_W15, 5, 0 },
	{ L9_4_W16, 5, 0 },
	{ L9_4_W17, 5, 0 },
	{ L9_4_W18, 6, 0 },
	{ L9_4_W19, 6, 0 },
	{ L9_4_W20, 7, 0 },
	{ L9_4_W21, 7, 0 },
};

/* ---- Ch9 Level9_5 : Sun=200/12s/50 Wave=21 Map=Laboratory Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_5_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_5_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_5_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W4[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_5_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W7[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_5_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_5_W10[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W11[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W12[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_5_W13[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_5_W14[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W15[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W16[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_5_W17[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W18[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_5_W19[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieGargantuar", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W20[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormal", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_5_W21[] = { { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelWaveConfig L9_5_WAVES[] = {
	{ L9_5_W1, 1, 0 },
	{ L9_5_W2, 2, 0 },
	{ L9_5_W3, 3, 0 },
	{ L9_5_W4, 2, 0 },
	{ L9_5_W5, 4, 0 },
	{ L9_5_W6, 4, 0 },
	{ L9_5_W7, 5, 0 },
	{ L9_5_W8, 4, 0 },
	{ L9_5_W9, 4, 0 },
	{ L9_5_W10, 5, 0 },
	{ L9_5_W11, 5, 0 },
	{ L9_5_W12, 5, 0 },
	{ L9_5_W13, 5, 0 },
	{ L9_5_W14, 5, 0 },
	{ L9_5_W15, 6, 0 },
	{ L9_5_W16, 6, 0 },
	{ L9_5_W17, 6, 0 },
	{ L9_5_W18, 6, 0 },
	{ L9_5_W19, 5, 0 },
	{ L9_5_W20, 6, 0 },
	{ L9_5_W21, 6, 0 },
};

/* ---- Ch9 Level9_6 : Sun=200/12s/25 Wave=14 Map=LaboratoryAlert Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_6_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_6_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_6_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_6_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_6_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombiePogo", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_6_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNano", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_6_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_6_W8[] = { { "ZombieNano", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_6_W9[] = { { "ZombieNano", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_6_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_6_W11[] = { { "ZombieNano", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_6_W12[] = { { "ZombieNano", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_6_W13[] = { { "ZombieNano", -1, 2 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_6_W14[] = { { "ZombieNano", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelWaveConfig L9_6_WAVES[] = {
	{ L9_6_W1, 1, 0 },
	{ L9_6_W2, 2, 0 },
	{ L9_6_W3, 3, 0 },
	{ L9_6_W4, 4, 0 },
	{ L9_6_W5, 4, 0 },
	{ L9_6_W6, 4, 0 },
	{ L9_6_W7, 4, 0 },
	{ L9_6_W8, 4, 0 },
	{ L9_6_W9, 5, 0 },
	{ L9_6_W10, 4, 0 },
	{ L9_6_W11, 5, 0 },
	{ L9_6_W12, 4, 0 },
	{ L9_6_W13, 5, 0 },
	{ L9_6_W14, 5, 0 },
};

/* ---- Ch9 Level9_7 : Sun=200/12s/25 Wave=21 Map=LaboratoryAlert Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_7_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W9[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W10[] = { { "ZombiePortal", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W11[] = { { "ZombiePortal", -1, 1 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W12[] = { { "ZombiePortal", -1, 1 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W13[] = { { "ZombiePortal", -1, 1 }, { "ZombieNano", -1, 1 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W14[] = { { "ZombiePortal", -1, 1 }, { "ZombieNano", -1, 1 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W15[] = { { "ZombiePortal", -1, 1 }, { "ZombieNano", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W16[] = { { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_7_W17[] = { { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_7_W18[] = { { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 6 }, { "ZombieSleeper", -1, 3 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_7_W19[] = { { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieNormal", -1, 9 }, { "ZombieNormalCone", -1, 7 }, { "ZombieSleeper", -1, 3 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_7_W20[] = { { "ZombiePortal", -1, 3 }, { "ZombieNano", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_7_W21[] = { { "ZombiePortal", -1, 3 }, { "ZombieNano", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 4 }, { "ZombieBalloon", -1, 3 } };
static const TowerDefenseLevelWaveConfig L9_7_WAVES[] = {
	{ L9_7_W1, 1, 0 },
	{ L9_7_W2, 2, 0 },
	{ L9_7_W3, 2, 0 },
	{ L9_7_W4, 2, 0 },
	{ L9_7_W5, 3, 0 },
	{ L9_7_W6, 3, 0 },
	{ L9_7_W7, 4, 0 },
	{ L9_7_W8, 4, 0 },
	{ L9_7_W9, 4, 0 },
	{ L9_7_W10, 5, 0 },
	{ L9_7_W11, 5, 0 },
	{ L9_7_W12, 5, 0 },
	{ L9_7_W13, 6, 0 },
	{ L9_7_W14, 6, 0 },
	{ L9_7_W15, 6, 0 },
	{ L9_7_W16, 6, 0 },
	{ L9_7_W17, 6, 0 },
	{ L9_7_W18, 6, 0 },
	{ L9_7_W19, 6, 0 },
	{ L9_7_W20, 6, 0 },
	{ L9_7_W21, 6, 0 },
};

/* ---- Ch9 Level9_8 : Sun=200/12s/25 Wave=21 Map=LaboratoryAlert Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_8_W1[] = { { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_8_W2[] = { { "ZombieImp", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieImpCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_8_W3[] = { { "ZombieImp", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieImpCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_8_W4[] = { { "ZombieImp", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_8_W5[] = { { "ZombieImp", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_8_W6[] = { { "ZombieImp", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieImpCone", -1, 3 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_8_W7[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_8_W8[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_8_W9[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_8_W10[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_8_W11[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormal", -1, 3 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_8_W12[] = { { "ZombieUfo", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_8_W13[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_8_W14[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombiePortal", -1, 3 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_8_W15[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_8_W16[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_8_W17[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombiePortal", -1, 1 }, { "ZombieUfo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_8_W18[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_8_W19[] = { { "ZombieJackson", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieUfo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_8_W20[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_8_W21[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieZamboni", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieUfo", -1, 2 } };
static const TowerDefenseLevelWaveConfig L9_8_WAVES[] = {
	{ L9_8_W1, 1, 0 },
	{ L9_8_W2, 3, 0 },
	{ L9_8_W3, 3, 0 },
	{ L9_8_W4, 3, 0 },
	{ L9_8_W5, 4, 0 },
	{ L9_8_W6, 4, 0 },
	{ L9_8_W7, 4, 0 },
	{ L9_8_W8, 6, 0 },
	{ L9_8_W9, 6, 0 },
	{ L9_8_W10, 6, 0 },
	{ L9_8_W11, 6, 0 },
	{ L9_8_W12, 7, 0 },
	{ L9_8_W13, 6, 0 },
	{ L9_8_W14, 7, 0 },
	{ L9_8_W15, 6, 0 },
	{ L9_8_W16, 6, 0 },
	{ L9_8_W17, 7, 0 },
	{ L9_8_W18, 6, 0 },
	{ L9_8_W19, 7, 0 },
	{ L9_8_W20, 6, 0 },
	{ L9_8_W21, 7, 0 },
};

/* ---- Ch9 Level9_9 : Sun=500/12s/25 Wave=28 Map=LaboratoryAlert Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_9_W1[] = { { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W2[] = { { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W3[] = { { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_9_W4[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieJackbox", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W5[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieJackbox", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W6[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieJackbox", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W7[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W8[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieImphacker", -1, 1 }, { "ZombieJackbox", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W9[] = { { "ZombieNormalBucket", -1, 5 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W10[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieImphacker", -1, 1 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W11[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePortal", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W12[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePortal", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W13[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombiePortal", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W14[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePortal", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W15[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePortal", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W16[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieJackbox", -1, 1 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W17[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieUfo", -1, 1 }, { "ZombiePortal", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 1 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W18[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieUfo", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieJackbox", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W19[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W20[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieUfo", -1, 1 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_9_W21[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieUfo", -1, 1 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W22[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W23[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieUfo", -1, 1 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W24[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W25[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieUfo", -1, 1 }, { "ZombiePortal", -1, 3 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_9_W26[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_9_W27[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieUfo", -1, 1 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 4 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_9_W28[] = { { "ZombieNormalBucket", -1, 5 }, { "ZombieUfo", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootballBlack", -1, 4 } };
static const TowerDefenseLevelWaveConfig L9_9_WAVES[] = {
	{ L9_9_W1, 1, 0 },
	{ L9_9_W2, 1, 0 },
	{ L9_9_W3, 1, 0 },
	{ L9_9_W4, 2, 0 },
	{ L9_9_W5, 2, 0 },
	{ L9_9_W6, 3, 0 },
	{ L9_9_W7, 3, 0 },
	{ L9_9_W8, 4, 0 },
	{ L9_9_W9, 3, 0 },
	{ L9_9_W10, 4, 0 },
	{ L9_9_W11, 5, 0 },
	{ L9_9_W12, 5, 0 },
	{ L9_9_W13, 4, 0 },
	{ L9_9_W14, 5, 0 },
	{ L9_9_W15, 5, 0 },
	{ L9_9_W16, 6, 0 },
	{ L9_9_W17, 6, 0 },
	{ L9_9_W18, 6, 0 },
	{ L9_9_W19, 6, 0 },
	{ L9_9_W20, 7, 0 },
	{ L9_9_W21, 7, 0 },
	{ L9_9_W22, 6, 0 },
	{ L9_9_W23, 7, 0 },
	{ L9_9_W24, 6, 0 },
	{ L9_9_W25, 7, 0 },
	{ L9_9_W26, 6, 0 },
	{ L9_9_W27, 7, 0 },
	{ L9_9_W28, 7, 0 },
};

/* ---- Ch9 Level9_10 : Sun=300/12s/50 Wave=28 Map=LaboratoryAlert Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_10_W1[] = { { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W2[] = { { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W3[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W4[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W5[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W6[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W7[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBossDave", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W8[] = { { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W10[] = { { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W11[] = { { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W12[] = { { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W13[] = { { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W14[] = { { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W15[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W16[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W17[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W18[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W19[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W20[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W21[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W22[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W23[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W24[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W25[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W26[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W27[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_10_W28[] = { { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieUfo", -1, 2 } };
static const TowerDefenseLevelWaveConfig L9_10_WAVES[] = {
	{ L9_10_W1, 2, 0 },
	{ L9_10_W2, 4, 0 },
	{ L9_10_W3, 4, 0 },
	{ L9_10_W4, 5, 0 },
	{ L9_10_W5, 5, 0 },
	{ L9_10_W6, 9, 0 },
	{ L9_10_W7, 8, 0 },
	{ L9_10_W8, 10, 0 },
	{ L9_10_W9, 10, 0 },
	{ L9_10_W10, 12, 0 },
	{ L9_10_W11, 17, 0 },
	{ L9_10_W12, 22, 0 },
	{ L9_10_W13, 21, 0 },
	{ L9_10_W14, 25, 0 },
	{ L9_10_W15, 25, 0 },
	{ L9_10_W16, 23, 0 },
	{ L9_10_W17, 19, 0 },
	{ L9_10_W18, 27, 0 },
	{ L9_10_W19, 26, 0 },
	{ L9_10_W20, 23, 0 },
	{ L9_10_W21, 28, 0 },
	{ L9_10_W22, 26, 0 },
	{ L9_10_W23, 27, 0 },
	{ L9_10_W24, 26, 0 },
	{ L9_10_W25, 27, 0 },
	{ L9_10_W26, 26, 0 },
	{ L9_10_W27, 27, 0 },
	{ L9_10_W28, 27, 0 },
};

/* ---- Ch9 Level9_11 : Sun=200/12s/15 Wave=14 Map=LaboratoryRuins Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_11_W1[] = { { "ZombieRobot", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_11_W2[] = { { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W3[] = { { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W4[] = { { "ZombieRobot", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W5[] = { { "ZombieImp", -1, 1 }, { "ZombieImpCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W6[] = { { "ZombieRobot", -1, 2 }, { "ZombieImp", -1, 1 }, { "ZombieImpCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W7[] = { { "ZombieRobot", -1, 2 }, { "ZombieImp", -1, 1 }, { "ZombieImpCone", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W8[] = { { "ZombieImphacker", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNano", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W9[] = { { "ZombieRobot", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W10[] = { { "ZombieNormalLmitater", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W11[] = { { "ZombieRobot", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W12[] = { { "ZombieNormalLmitater", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImp", -1, 2 }, { "ZombieImphacker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W13[] = { { "ZombieRobot", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImp", -1, 2 }, { "ZombieImphacker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_11_W14[] = { { "ZombieRobot", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImp", -1, 2 }, { "ZombieImphacker", -1, 2 } };
static const TowerDefenseLevelWaveConfig L9_11_WAVES[] = {
	{ L9_11_W1, 1, 0 },
	{ L9_11_W2, 1, 0 },
	{ L9_11_W3, 1, 0 },
	{ L9_11_W4, 1, 0 },
	{ L9_11_W5, 3, 0 },
	{ L9_11_W6, 4, 0 },
	{ L9_11_W7, 5, 0 },
	{ L9_11_W8, 3, 0 },
	{ L9_11_W9, 3, 0 },
	{ L9_11_W10, 4, 0 },
	{ L9_11_W11, 4, 0 },
	{ L9_11_W12, 5, 0 },
	{ L9_11_W13, 5, 0 },
	{ L9_11_W14, 6, 0 },
};

/* ---- Ch9 Level9_12 : Sun=200/12s/15 Wave=21 Map=LaboratoryRuins Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_12_W1[] = { { "ZombieImp", 1, 1 }, { "ZombieImpCone", 1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W2[] = { { "ZombieImphacker", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W3[] = { { "ZombieImpCone", 2, 1 }, { "ZombieImpCone", 1, 1 }, { "ZombieImpCone", 3, 1 }, { "ZombieNormal", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W4[] = { { "ZombieRobot", 4, 1 }, { "ZombieImpCone", 2, 2 }, { "ZombieImpCone", 1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W5[] = { { "ZombieImphacker", 3, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImpCone", 2, 1 }, { "ZombieNormal", 1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_12_W6[] = { { "ZombieImpCone", -1, 2 }, { "ZombieImp", -1, 2 }, { "ZombieRobot", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W7[] = { { "ZombieImpCone", -1, 3 }, { "ZombieImp", -1, 2 }, { "ZombieRobot", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W8[] = { { "ZombieImp", -1, 2 }, { "ZombieImpCone", -1, 1 }, { "ZombieRobot", -1, 1 }, { "ZombieImpCone", 5, 1 }, { "ZombieGargantuar", 1, 1 }, { "ZombieImpCone", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W9[] = { { "ZombieImpCone", -1, 4 }, { "ZombieImp", -1, 3 }, { "ZombieRobot", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_12_W10[] = { { "ZombieImpCone", -1, 4 }, { "ZombieImp", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieFootballBlack", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W11[] = { { "ZombieFootballBlack", 2, 1 }, { "ZombieImp", -1, 1 }, { "ZombieImpCone", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieImpCone", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieImpCone", -1, 5 }, { "ZombieImphacker", 3, 1 }, { "ZombieImphacker", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieImpCone", -1, 4 }, { "ZombieRobot", 2, 1 }, { "ZombieFootballBlack", 2, 1 }, { "ZombieNormalBucket", 1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieImpCone", -1, 5 }, { "ZombieRobot", 2, 2 }, { "ZombieNormalBucket", 3, 1 }, { "ZombieFootballBlack", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W15[] = { { "ZombieGargantuar", 1, 1 }, { "ZombieImpCone", 3, 3 }, { "ZombieRobot", 1, 1 }, { "ZombieImpCone", -1, 1 }, { "ZombieRobot", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W16[] = { { "ZombieImpCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieRobot", -1, 2 }, { "ZombieGargantuar", 2, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W17[] = { { "ZombieImpCone", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W18[] = { { "ZombieImpCone", -1, 3 }, { "ZombieRobot", -1, 3 }, { "ZombieImp", -1, 2 }, { "ZombieGargantuar", 1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W19[] = { { "ZombieRobot", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieGargantuar", 2, 1 }, { "ZombieImphacker", 3, 1 }, { "ZombieImpCone", 4, 1 }, { "ZombieImpCone", 5, 1 }, { "ZombieImpCone", 1, 1 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_12_W20[] = { { "ZombieImpCone", -1, 3 }, { "ZombieRobot", -1, 2 }, { "ZombieGargantuar", 2, 1 }, { "ZombieFootballBlack", 3, 1 }, { "ZombieImp", 4, 2 } };
static const TowerDefenseLevelSpawnConfig L9_12_W21[] = { { "ZombieImpCone", -1, 2 }, { "ZombieGargantuar", 2, 1 }, { "ZombieImp", 4, 2 }, { "ZombieGargantuar", 3, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieFootballBlack", 3, 1 } };
static const TowerDefenseLevelWaveConfig L9_12_WAVES[] = {
	{ L9_12_W1, 2, 0 },
	{ L9_12_W2, 1, 0 },
	{ L9_12_W3, 4, 0 },
	{ L9_12_W4, 3, 0 },
	{ L9_12_W5, 4, 0 },
	{ L9_12_W6, 3, 0 },
	{ L9_12_W7, 3, 0 },
	{ L9_12_W8, 6, 0 },
	{ L9_12_W9, 3, 0 },
	{ L9_12_W10, 4, 0 },
	{ L9_12_W11, 5, 0 },
	{ L9_12_W12, 4, 0 },
	{ L9_12_W13, 6, 0 },
	{ L9_12_W14, 5, 0 },
	{ L9_12_W15, 5, 0 },
	{ L9_12_W16, 5, 0 },
	{ L9_12_W17, 4, 0 },
	{ L9_12_W18, 4, 0 },
	{ L9_12_W19, 8, 0 },
	{ L9_12_W20, 5, 0 },
	{ L9_12_W21, 6, 0 },
};

/* ---- Ch9 Level9_13 : Sun=200/12s/15 Wave=21 Map=LaboratoryRuins Bank=CHOOSE Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_13_W1[] = { { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_13_W2[] = { { "ZombieImpCone", -1, 1 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W3[] = { { "ZombieImp", -1, 2 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_13_W4[] = { { "ZombiePortal", -1, 1 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W5[] = { { "ZombieImp", -1, 2 }, { "ZombieImpCone", -1, 1 }, { "ZombieJackGene", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W6[] = { { "ZombiePortal", -1, 1 }, { "ZombieImpCone", -1, 2 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W7[] = { { "ZombieImp", -1, 3 }, { "ZombieImpCone", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_13_W8[] = { { "ZombieJackGene", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_13_W9[] = { { "ZombieJackbox", -1, 1 }, { "ZombieImp", -1, 3 }, { "ZombiePortal", -1, 1 }, { "ZombieImpCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W10[] = { { "ZombiePaperball", -1, 1 }, { "ZombieJackGene", -1, 1 }, { "ZombieImpCone", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W11[] = { { "ZombieLadder", -1, 1 }, { "ZombieImpCone", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W12[] = { { "ZombieJackbox", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieImpCone", -1, 3 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W13[] = { { "ZombiePortal", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieImpCone", -1, 2 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W14[] = { { "ZombieJackbox", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieImp", -1, 4 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_13_W15[] = { { "ZombiePortal", -1, 1 }, { "ZombieJackGene", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieImpCone", -1, 3 }, { "ZombieUfo", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_13_W16[] = { { "ZombieLadder", -1, 1 }, { "ZombieJackbox", -1, 1 }, { "ZombieImpCone", -1, 3 }, { "ZombieJackGene", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W17[] = { { "ZombiePortal", -1, 3 }, { "ZombieJackbox", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieUfo", -1, 1 }, { "ZombieImpCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_13_W18[] = { { "ZombiePaperball", -1, 2 }, { "ZombieJackbox", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieImp", -1, 3 }, { "ZombieImpCone", -1, 2 }, { "ZombieJackGene", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W19[] = { { "ZombieJackbox", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieImp", -1, 5 }, { "ZombieImpCone", -1, 2 }, { "ZombieJackGene", -1, 1 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_13_W20[] = { { "ZombieJackbox", -1, 1 }, { "ZombiePaperball", -1, 3 }, { "ZombieLadder", -1, 1 }, { "ZombieImp", -1, 3 }, { "ZombieImpCone", -1, 2 }, { "ZombieJackGene", -1, 2 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_13_W21[] = { { "ZombieImp", -1, 4 }, { "ZombieImpCone", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieUfo", -1, 1 }, { "ZombiePaperball", -1, 4 }, { "ZombieLadder", -1, 2 }, { "ZombieJackGene", -1, 1 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelWaveConfig L9_13_WAVES[] = {
	{ L9_13_W1, 1, 0 },
	{ L9_13_W2, 2, 0 },
	{ L9_13_W3, 2, 0 },
	{ L9_13_W4, 2, 0 },
	{ L9_13_W5, 3, 0 },
	{ L9_13_W6, 3, 0 },
	{ L9_13_W7, 4, 0 },
	{ L9_13_W8, 3, 0 },
	{ L9_13_W9, 4, 0 },
	{ L9_13_W10, 5, 0 },
	{ L9_13_W11, 4, 0 },
	{ L9_13_W12, 5, 0 },
	{ L9_13_W13, 4, 0 },
	{ L9_13_W14, 6, 0 },
	{ L9_13_W15, 6, 0 },
	{ L9_13_W16, 5, 0 },
	{ L9_13_W17, 6, 0 },
	{ L9_13_W18, 6, 0 },
	{ L9_13_W19, 6, 0 },
	{ L9_13_W20, 7, 0 },
	{ L9_13_W21, 8, 0 },
};

/* ---- Ch9 Level9_14 : Sun=500/12s/15 Wave=28 Map=LaboratoryRuins Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_14_W1[] = { { "ZombieRobot", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_14_W3[] = { { "ZombieRobot", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_14_W4[] = { { "ZombieImphacker", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W5[] = { { "ZombieRobot", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_14_W6[] = { { "ZombieRobot", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W7[] = { { "ZombieRobot", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W8[] = { { "ZombieJackGene", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W9[] = { { "ZombieRobot", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W10[] = { { "ZombieJackGene", -1, 1 }, { "ZombieRobot", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W11[] = { { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W12[] = { { "ZombieJackGene", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W13[] = { { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W14[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W15[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W16[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W17[] = { { "ZombieRobot", -1, 1 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W18[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloon", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_14_W19[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_14_W20[] = { { "ZombieJackGene", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W21[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W22[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloon", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_14_W23[] = { { "ZombieJackGene", -1, 3 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_14_W24[] = { { "ZombieJackGene", -1, 3 }, { "ZombieRobot", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_14_W25[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W26[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W27[] = { { "ZombieJackGene", -1, 2 }, { "ZombieRobot", -1, 3 }, { "ZombieNano", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_14_W28[] = { { "ZombieJackGene", -1, 3 }, { "ZombieRobot", -1, 3 }, { "ZombieNano", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieBalloon", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelWaveConfig L9_14_WAVES[] = {
	{ L9_14_W1, 2, 0 },
	{ L9_14_W2, 2, 0 },
	{ L9_14_W3, 3, 0 },
	{ L9_14_W4, 2, 0 },
	{ L9_14_W5, 3, 0 },
	{ L9_14_W6, 2, 0 },
	{ L9_14_W7, 4, 0 },
	{ L9_14_W8, 4, 0 },
	{ L9_14_W9, 5, 0 },
	{ L9_14_W10, 5, 0 },
	{ L9_14_W11, 5, 0 },
	{ L9_14_W12, 6, 0 },
	{ L9_14_W13, 5, 0 },
	{ L9_14_W14, 8, 0 },
	{ L9_14_W15, 7, 0 },
	{ L9_14_W16, 8, 0 },
	{ L9_14_W17, 6, 0 },
	{ L9_14_W18, 8, 0 },
	{ L9_14_W19, 7, 0 },
	{ L9_14_W20, 7, 0 },
	{ L9_14_W21, 8, 0 },
	{ L9_14_W22, 5, 0 },
	{ L9_14_W23, 8, 0 },
	{ L9_14_W24, 7, 0 },
	{ L9_14_W25, 8, 0 },
	{ L9_14_W26, 8, 0 },
	{ L9_14_W27, 8, 0 },
	{ L9_14_W28, 8, 0 },
};

/* ---- Ch9 Level9_15 : Sun=200/12s/15 Wave=21 Map=LaboratoryRuins Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_15_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W4[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W5[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W6[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W7[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W8[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W9[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W10[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W11[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W12[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W13[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W14[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W15[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W16[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W17[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W18[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W19[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W20[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_15_W21[] = { { "ZombieBungiSP", -1, 1 }, { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelWaveConfig L9_15_WAVES[] = {
	{ L9_15_W1, 1, 0 },
	{ L9_15_W2, 1, 0 },
	{ L9_15_W3, 1, 0 },
	{ L9_15_W4, 1, 0 },
	{ L9_15_W5, 1, 0 },
	{ L9_15_W6, 1, 0 },
	{ L9_15_W7, 1, 0 },
	{ L9_15_W8, 1, 0 },
	{ L9_15_W9, 1, 0 },
	{ L9_15_W10, 1, 0 },
	{ L9_15_W11, 1, 0 },
	{ L9_15_W12, 1, 0 },
	{ L9_15_W13, 1, 0 },
	{ L9_15_W14, 1, 0 },
	{ L9_15_W15, 1, 0 },
	{ L9_15_W16, 1, 0 },
	{ L9_15_W17, 1, 0 },
	{ L9_15_W18, 1, 0 },
	{ L9_15_W19, 1, 0 },
	{ L9_15_W20, 1, 0 },
	{ L9_15_W21, 2, 0 },
};

/* ---- Ch9 Level9_16 : Sun=200/12s/25 Wave=21 Map=LaboratoryAlertRuins Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_16_W1[] = { { "ZombieJackGene", 5, 1 }, { "ZombieImp", 3, 2 } };
static const TowerDefenseLevelSpawnConfig L9_16_W2[] = { { "ZombieImp", 2, 1 }, { "ZombieNormalBucket", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W3[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W5[] = { { "ZombieImp", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieRobot", 1, 1 }, { "ZombieNormalBucket", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", 1, 1 }, { "ZombieRobot", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W7[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieJackGene", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W8[] = { { "ZombieFootball", 3, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombieRobot", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_16_W9[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombieRobot", -1, 1 }, { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W10[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieJackGene", 5, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W11[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_16_W12[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNano", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_16_W13[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieImp", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W14[] = { { "ZombieBungiSP", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieJackGene", 5, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_16_W15[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieNano", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombieFootballGargantuar", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W16[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJackGene", 3, 1 }, { "ZombieFootball", 1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W17[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombieBungiSP", -1, 1 }, { "ZombieJackGene", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W18[] = { { "ZombieBungiSP", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieJackGene", 1, 1 }, { "ZombieFootballGargantuar", 2, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W19[] = { { "ZombieRobot", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieNano", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W20[] = { { "ZombieBungiSP", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 3 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieNano", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_16_W21[] = { { "ZombieBungiSP", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieJackGene", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelWaveConfig L9_16_WAVES[] = {
	{ L9_16_W1, 2, 0 },
	{ L9_16_W2, 2, 0 },
	{ L9_16_W3, 2, 0 },
	{ L9_16_W4, 2, 0 },
	{ L9_16_W5, 4, 0 },
	{ L9_16_W6, 3, 0 },
	{ L9_16_W7, 4, 0 },
	{ L9_16_W8, 4, 0 },
	{ L9_16_W9, 4, 0 },
	{ L9_16_W10, 4, 0 },
	{ L9_16_W11, 5, 0 },
	{ L9_16_W12, 5, 0 },
	{ L9_16_W13, 5, 0 },
	{ L9_16_W14, 6, 0 },
	{ L9_16_W15, 6, 0 },
	{ L9_16_W16, 6, 0 },
	{ L9_16_W17, 7, 0 },
	{ L9_16_W18, 7, 0 },
	{ L9_16_W19, 5, 0 },
	{ L9_16_W20, 7, 0 },
	{ L9_16_W21, 6, 0 },
};

/* ---- Ch9 Level9_17 : Sun=200/12s/25 Wave=28 Map=LaboratoryAlertRuins Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_17_W1[] = { { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W2[] = { { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W3[] = { { "ZombieImp", -1, 1 }, { "ZombieImpCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W4[] = { { "ZombieImpCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W5[] = { { "ZombieImpBucket", -1, 1 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W6[] = { { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_17_W7[] = { { "ZombieImp", -1, 4 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W8[] = { { "ZombieRobot", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W9[] = { { "ZombieImpCone", -1, 2 }, { "ZombieRobot", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W10[] = { { "ZombiePortal", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W11[] = { { "ZombieImpCone", -1, 2 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W12[] = { { "ZombieRobot", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_17_W13[] = { { "ZombieImpBucket", -1, 1 }, { "ZombieRobot", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W14[] = { { "ZombieRobot", -1, 2 }, { "ZombiePortal", -1, 1 }, { "ZombieImp", -1, 3 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W15[] = { { "ZombieJackGene", -1, 1 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W16[] = { { "ZombieQX", -1, 1 }, { "ZombieRobot", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W17[] = { { "ZombieImpBucket", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W18[] = { { "ZombieJackGene", -1, 2 }, { "ZombieImp", -1, 3 }, { "ZombieRobot", -1, 2 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W19[] = { { "ZombieQX", -1, 2 }, { "ZombieImpCone", -1, 3 }, { "ZombieRobot", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W20[] = { { "ZombieRobot", -1, 2 }, { "ZombieImpCone", -1, 3 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W21[] = { { "ZombieJackGene", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieImp", -1, 3 }, { "ZombieImpCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_17_W22[] = { { "ZombieImpBucket", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W23[] = { { "ZombieRobot", -1, 3 }, { "ZombieImpCone", -1, 3 }, { "ZombieQX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_17_W24[] = { { "ZombieQX", -1, 2 }, { "ZombieImpBucket", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_17_W25[] = { { "ZombiePortal", -1, 2 }, { "ZombieImpCone", -1, 3 }, { "ZombieImp", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_17_W26[] = { { "ZombieAngel", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieImp", -1, 4 }, { "ZombieImpCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_17_W27[] = { { "ZombieImp", -1, 3 }, { "ZombieImpCone", -1, 3 }, { "ZombieImpBucket", -1, 2 }, { "ZombieUfo", -1, 1 }, { "ZombieRobot", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_17_W28[] = { { "ZombieRobot", -1, 5 }, { "ZombieImpCone", -1, 5 }, { "ZombieQX", -1, 3 }, { "ZombieJackGene", -1, 3 } };
static const TowerDefenseLevelWaveConfig L9_17_WAVES[] = {
	{ L9_17_W1, 1, 0 },
	{ L9_17_W2, 1, 0 },
	{ L9_17_W3, 2, 0 },
	{ L9_17_W4, 1, 0 },
	{ L9_17_W5, 2, 0 },
	{ L9_17_W6, 1, 0 },
	{ L9_17_W7, 2, 0 },
	{ L9_17_W8, 2, 0 },
	{ L9_17_W9, 2, 0 },
	{ L9_17_W10, 2, 0 },
	{ L9_17_W11, 2, 0 },
	{ L9_17_W12, 1, 0 },
	{ L9_17_W13, 2, 0 },
	{ L9_17_W14, 4, 0 },
	{ L9_17_W15, 2, 0 },
	{ L9_17_W16, 2, 0 },
	{ L9_17_W17, 3, 0 },
	{ L9_17_W18, 4, 0 },
	{ L9_17_W19, 3, 0 },
	{ L9_17_W20, 3, 0 },
	{ L9_17_W21, 4, 0 },
	{ L9_17_W22, 3, 0 },
	{ L9_17_W23, 3, 0 },
	{ L9_17_W24, 4, 0 },
	{ L9_17_W25, 3, 0 },
	{ L9_17_W26, 4, 0 },
	{ L9_17_W27, 5, 0 },
	{ L9_17_W28, 4, 0 },
};

/* ---- Ch9 Level9_18 : Sun=200/12s/25 Wave=28 Map=LaboratoryAlertRuins Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_18_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_18_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_18_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_18_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_18_W5[] = { { "ZombieQX", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_18_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_18_W7[] = { { "ZombieQX", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_18_W8[] = { { "ZombieImphacker", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_18_W9[] = { { "ZombieQX", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_18_W10[] = { { "ZombieImphacker", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_18_W11[] = { { "ZombieQX", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_18_W12[] = { { "ZombieQX", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_18_W13[] = { { "ZombieQX", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_18_W14[] = { { "ZombieQX", -1, 2 }, { "ZombieBungiSP", -1, 1 }, { "ZombieImphacker", -1, 3 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieChess", 1, 1 }, { "ZombieChess", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L9_18_W15[] = { { "ZombieQX", -1, 3 }, { "ZombieImphacker", -1, 3 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_18_W16[] = { { "ZombieQX", -1, 3 }, { "ZombieBungiSP", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_18_W17[] = { { "ZombieQX", -1, 2 }, { "ZombieImphacker", -1, 3 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_18_W18[] = { { "ZombieQX", -1, 3 }, { "ZombieBungiSP", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_18_W19[] = { { "ZombieQX", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieChess", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_18_W20[] = { { "ZombieQX", -1, 1 }, { "ZombieBungiSP", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_18_W21[] = { { "ZombieQX", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieChess", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L9_18_W22[] = { { "ZombieQX", -1, 2 }, { "ZombieBungiSP", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_18_W23[] = { { "ZombieImphacker", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_18_W24[] = { { "ZombieBungiSP", -1, 1 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 1 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L9_18_W25[] = { { "ZombieBungiSP", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L9_18_W26[] = { { "ZombieImphacker", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L9_18_W27[] = { { "ZombieQX", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalBucket", -1, 6 } };
static const TowerDefenseLevelSpawnConfig L9_18_W28[] = { { "ZombieBungiSP", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieChess", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelWaveConfig L9_18_WAVES[] = {
	{ L9_18_W1, 1, 0 },
	{ L9_18_W2, 2, 0 },
	{ L9_18_W3, 2, 0 },
	{ L9_18_W4, 3, 0 },
	{ L9_18_W5, 2, 0 },
	{ L9_18_W6, 2, 0 },
	{ L9_18_W7, 3, 0 },
	{ L9_18_W8, 3, 0 },
	{ L9_18_W9, 6, 0 },
	{ L9_18_W10, 4, 0 },
	{ L9_18_W11, 4, 0 },
	{ L9_18_W12, 5, 0 },
	{ L9_18_W13, 5, 0 },
	{ L9_18_W14, 8, 0 },
	{ L9_18_W15, 5, 0 },
	{ L9_18_W16, 6, 0 },
	{ L9_18_W17, 6, 0 },
	{ L9_18_W18, 5, 0 },
	{ L9_18_W19, 6, 0 },
	{ L9_18_W20, 5, 0 },
	{ L9_18_W21, 7, 0 },
	{ L9_18_W22, 5, 0 },
	{ L9_18_W23, 4, 0 },
	{ L9_18_W24, 5, 0 },
	{ L9_18_W25, 6, 0 },
	{ L9_18_W26, 4, 0 },
	{ L9_18_W27, 5, 0 },
	{ L9_18_W28, 5, 0 },
};

/* ---- Ch9 Level9_19 : Sun=500/12s/25 Wave=35 Map=LaboratoryAlertRuins Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_19_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W2[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieQX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W7[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieQX", -1, 1 }, { "ZombieJackGene", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJackGene", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieQX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W10[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJackGene", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W11[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieJackGene", -1, 1 }, { "ZombieQX", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W12[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieQX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W13[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieJackGene", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W14[] = { { "ZombieMagnetron", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieQX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W15[] = { { "ZombieMagnetron", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieJackGene", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W16[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieQX", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W17[] = { { "ZombieMagnetron", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieQX", -1, 2 }, { "ZombieJackGene", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W19[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieQX", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W20[] = { { "ZombieMagnetron", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJackGene", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W21[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieMagnetron", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieQX", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_19_W22[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieJackGene", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W23[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieMagnetron", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieQX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W24[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieQX", -1, 2 }, { "ZombieJackGene", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W25[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W26[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieQX", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieJackGene", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W27[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieMagnetron", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieQX", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_19_W28[] = { { "ZombieGargantuarArmed", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieMagnetron", -1, 1 }, { "ZombieQX", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W29[] = { { "ZombieGargantuarArmed", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieQX", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W30[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieJackGene", -1, 3 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W31[] = { { "ZombieGargantuarArmed", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieMagnetron", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieJackGene", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W32[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieJackGene", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L9_19_W33[] = { { "ZombieGargantuarArmed", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieQX", -1, 3 }, { "ZombieMagnetron", -1, 1 }, { "ZombieJackGene", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W34[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieMagnetron", -1, 1 }, { "ZombieQX", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L9_19_W35[] = { { "ZombieGargantuarArmed", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieQX", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieJackGene", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelWaveConfig L9_19_WAVES[] = {
	{ L9_19_W1, 1, 0 },
	{ L9_19_W2, 1, 0 },
	{ L9_19_W3, 2, 0 },
	{ L9_19_W4, 2, 0 },
	{ L9_19_W5, 3, 0 },
	{ L9_19_W6, 4, 0 },
	{ L9_19_W7, 5, 0 },
	{ L9_19_W8, 4, 0 },
	{ L9_19_W9, 4, 0 },
	{ L9_19_W10, 4, 0 },
	{ L9_19_W11, 5, 0 },
	{ L9_19_W12, 5, 0 },
	{ L9_19_W13, 4, 0 },
	{ L9_19_W14, 5, 0 },
	{ L9_19_W15, 5, 0 },
	{ L9_19_W16, 5, 0 },
	{ L9_19_W17, 5, 0 },
	{ L9_19_W18, 5, 0 },
	{ L9_19_W19, 5, 0 },
	{ L9_19_W20, 5, 0 },
	{ L9_19_W21, 6, 0 },
	{ L9_19_W22, 5, 0 },
	{ L9_19_W23, 5, 0 },
	{ L9_19_W24, 5, 0 },
	{ L9_19_W25, 5, 0 },
	{ L9_19_W26, 6, 0 },
	{ L9_19_W27, 6, 0 },
	{ L9_19_W28, 7, 0 },
	{ L9_19_W29, 7, 0 },
	{ L9_19_W30, 6, 0 },
	{ L9_19_W31, 6, 0 },
	{ L9_19_W32, 5, 0 },
	{ L9_19_W33, 7, 0 },
	{ L9_19_W34, 7, 0 },
	{ L9_19_W35, 7, 0 },
};

/* ---- Ch9 Level9_20 : Sun=200/5s/25 Wave=40 Map=LaboratoryAlertRuins Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L9_20_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W3[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W4[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W5[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W6[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W7[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W8[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W9[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W10[] = { { "ZombieBossEdgarII", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W11[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W12[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W13[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W14[] = { { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W15[] = { { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W16[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W17[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W18[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W19[] = { { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W20[] = { { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W21[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W22[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W23[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W24[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W25[] = { { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W26[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W27[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W28[] = { { "ZombieBungiSP", -1, 1 }, { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W29[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W30[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W31[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W32[] = { { "ZombieBungiSP", -1, 1 }, { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W33[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W34[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W35[] = { { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W36[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W37[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W38[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W39[] = { { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L9_20_W40[] = { { "ZombieUfo", -1, 1 }, { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelWaveConfig L9_20_WAVES[] = {
	{ L9_20_W1, 1, 0 },
	{ L9_20_W2, 1, 0 },
	{ L9_20_W3, 1, 0 },
	{ L9_20_W4, 1, 0 },
	{ L9_20_W5, 1, 0 },
	{ L9_20_W6, 1, 0 },
	{ L9_20_W7, 1, 0 },
	{ L9_20_W8, 1, 0 },
	{ L9_20_W9, 1, 0 },
	{ L9_20_W10, 1, 0 },
	{ L9_20_W11, 1, 0 },
	{ L9_20_W12, 1, 0 },
	{ L9_20_W13, 1, 0 },
	{ L9_20_W14, 1, 0 },
	{ L9_20_W15, 1, 0 },
	{ L9_20_W16, 1, 0 },
	{ L9_20_W17, 1, 0 },
	{ L9_20_W18, 1, 0 },
	{ L9_20_W19, 1, 0 },
	{ L9_20_W20, 1, 0 },
	{ L9_20_W21, 1, 0 },
	{ L9_20_W22, 1, 0 },
	{ L9_20_W23, 1, 0 },
	{ L9_20_W24, 1, 0 },
	{ L9_20_W25, 1, 0 },
	{ L9_20_W26, 1, 0 },
	{ L9_20_W27, 1, 0 },
	{ L9_20_W28, 2, 0 },
	{ L9_20_W29, 1, 0 },
	{ L9_20_W30, 1, 0 },
	{ L9_20_W31, 1, 0 },
	{ L9_20_W32, 2, 0 },
	{ L9_20_W33, 1, 0 },
	{ L9_20_W34, 1, 0 },
	{ L9_20_W35, 1, 0 },
	{ L9_20_W36, 1, 0 },
	{ L9_20_W37, 1, 0 },
	{ L9_20_W38, 1, 0 },
	{ L9_20_W39, 1, 0 },
	{ L9_20_W40, 2, 0 },
};

/* ---- Ch10 Level10_1 : Sun=300/12s/50 Wave=14 Map=MagicGarden Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_1_W1[] = { { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_1_W2[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_1_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_1_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_1_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_1_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_1_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_1_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_1_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_1_W10[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 5 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_1_W11[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_1_W12[] = { { "ZombieNormal", -1, 6 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_1_W13[] = { { "ZombieSleepMage", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L10_1_W14[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieSleepMage", -1, 4 }, { "ZombiePolevaulter", -1, 4 } };
static const TowerDefenseLevelWaveConfig L10_1_WAVES[] = {
	{ L10_1_W1, 1, 0 },
	{ L10_1_W2, 1, 0 },
	{ L10_1_W3, 2, 0 },
	{ L10_1_W4, 3, 0 },
	{ L10_1_W5, 2, 0 },
	{ L10_1_W6, 4, 0 },
	{ L10_1_W7, 4, 0 },
	{ L10_1_W8, 2, 0 },
	{ L10_1_W9, 3, 0 },
	{ L10_1_W10, 3, 0 },
	{ L10_1_W11, 5, 0 },
	{ L10_1_W12, 3, 0 },
	{ L10_1_W13, 3, 0 },
	{ L10_1_W14, 5, 0 },
};

/* ---- Ch10 Level10_2 : Sun=300/12s/50 Wave=21 Map=MagicGarden Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_2_W1[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_2_W2[] = { { "ZombieNormalCone", -1, 3 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_2_W3[] = { { "ZombieImp", -1, 2 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_2_W4[] = { { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_2_W5[] = { { "ZombiePogo", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_2_W6[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_2_W7[] = { { "ZombieNormalCone", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieImp", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_2_W8[] = { { "ZombieImp", -1, 4 }, { "ZombiePogo", -1, 3 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_2_W9[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePogo", -1, 5 }, { "ZombieBungi", -1, 2 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_2_W10[] = { { "ZombieImp", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieBungi", -1, 2 }, { "ZombiePogo", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L10_2_W11[] = { { "ZombieImp", -1, 5 }, { "ZombiePogo", -1, 5 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_2_W12[] = { { "ZombieNormalCone", -1, 6 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePogo", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L10_2_W13[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombiePogo", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L10_2_W14[] = { { "ZombieImp", -1, 6 }, { "ZombieNormalCone", -1, 7 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePogo", -1, 5 }, { "ZombieBungi", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_2_W15[] = { { "ZombieNormalCone", -1, 9 }, { "ZombiePogo", -1, 8 }, { "ZombieImp", -1, 6 } };
static const TowerDefenseLevelSpawnConfig L10_2_W16[] = { { "ZombieImp", -1, 12 }, { "ZombieGargantuar", -1, 2 }, { "ZombieBungi", -1, 3 }, { "ZombiePogo", -1, 6 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_2_W17[] = { { "ZombieNormalCone", -1, 8 }, { "ZombiePogo", -1, 7 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_2_W18[] = { { "ZombieImp", -1, 10 }, { "ZombieNormalCone", -1, 9 }, { "ZombiePogo", -1, 9 }, { "ZombieBungi", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_2_W19[] = { { "ZombieNormalCone", -1, 11 }, { "ZombieGargantuar", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombiePogo", -1, 9 } };
static const TowerDefenseLevelSpawnConfig L10_2_W20[] = { { "ZombieImp", -1, 11 }, { "ZombiePogo", -1, 9 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_2_W21[] = { { "ZombieImp", -1, 12 }, { "ZombieNormalCone", -1, 10 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePogo", -1, 9 }, { "ZombieBungi", -1, 3 }, { "ZombieSleepMage", -1, 3 } };
static const TowerDefenseLevelWaveConfig L10_2_WAVES[] = {
	{ L10_2_W1, 2, 0 },
	{ L10_2_W2, 2, 0 },
	{ L10_2_W3, 2, 0 },
	{ L10_2_W4, 1, 0 },
	{ L10_2_W5, 2, 0 },
	{ L10_2_W6, 3, 0 },
	{ L10_2_W7, 5, 0 },
	{ L10_2_W8, 3, 0 },
	{ L10_2_W9, 5, 0 },
	{ L10_2_W10, 4, 0 },
	{ L10_2_W11, 3, 0 },
	{ L10_2_W12, 3, 0 },
	{ L10_2_W13, 4, 0 },
	{ L10_2_W14, 5, 0 },
	{ L10_2_W15, 3, 0 },
	{ L10_2_W16, 5, 0 },
	{ L10_2_W17, 3, 0 },
	{ L10_2_W18, 4, 0 },
	{ L10_2_W19, 4, 0 },
	{ L10_2_W20, 3, 0 },
	{ L10_2_W21, 6, 0 },
};

/* ---- Ch10 Level10_3 : Sun=300/12s/50 Wave=14 Map=MagicGarden Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_3_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_3_W2[] = { { "ZombieTimeMage", 3, 1 }, { "ZombieNormal", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L10_3_W3[] = { { "ZombieBed", 3, 1 }, { "ZombieNormalCone", 4, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieNormal", 2, 1 } };
static const TowerDefenseLevelSpawnConfig L10_3_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_3_W5[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_3_W6[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_3_W7[] = { { "ZombieBed", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_3_W8[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieTimeMage", 3, 2 } };
static const TowerDefenseLevelSpawnConfig L10_3_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieBed", 3, 1 }, { "ZombieNormalBucket", 5, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_3_W10[] = { { "ZombieBed", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", 2, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombieVampire", 3, 2 }, { "ZombieTimeMage", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L10_3_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieVampire", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBed", 5, 1 }, { "ZombieTimeMage", 3, 1 }, { "ZombieNormalBucket", 2, 2 }, { "ZombieVampire", 1, 1 }, { "ZombieVampire", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_3_W12[] = { { "ZombieBed", -1, 1 }, { "ZombieTimeMage", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalBucket", 5, 1 }, { "ZombieNormalBucket", 3, 1 }, { "ZombieNormalBucket", 1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_3_W13[] = { { "ZombieBed", -1, 1 }, { "ZombieVampire", -1, 3 }, { "ZombieBed", 3, 1 }, { "ZombieTimeMage", 3, 2 }, { "ZombieTimeMage", -1, 1 }, { "ZombieNormalCone", 2, 1 }, { "ZombieNormalBucket", 2, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombieNormalCone", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_3_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieBed", 2, 1 }, { "ZombieBed", 4, 1 }, { "ZombieTimeMage", 3, 2 }, { "ZombieNormalCone", 1, 1 }, { "ZombieNormalCone", 5, 1 }, { "ZombieVampire", 2, 1 }, { "ZombieVampire", 4, 1 }, { "ZombieVampire", 5, 1 } };
static const TowerDefenseLevelWaveConfig L10_3_WAVES[] = {
	{ L10_3_W1, 1, 0 },
	{ L10_3_W2, 2, 0 },
	{ L10_3_W3, 4, 0 },
	{ L10_3_W4, 3, 0 },
	{ L10_3_W5, 4, 0 },
	{ L10_3_W6, 5, 0 },
	{ L10_3_W7, 5, 0 },
	{ L10_3_W8, 6, 0 },
	{ L10_3_W9, 7, 0 },
	{ L10_3_W10, 7, 0 },
	{ L10_3_W11, 8, 0 },
	{ L10_3_W12, 8, 0 },
	{ L10_3_W13, 9, 0 },
	{ L10_3_W14, 9, 0 },
};

/* ---- Ch10 Level10_4 : Sun=300/12s/50 Wave=24 Map=MagicGarden Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_4_W1[] = { { "ZombieTimeMage", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleepMage", -1, 1 }, { "ZombieTimeMage", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieLadder", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleepMage", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieTimeMage", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_4_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieTimeMage", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieSleepMage", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W13[] = { { "ZombieNormal", -1, 5 }, { "ZombieTimeMage", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_4_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombieSleepMage", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W15[] = { { "ZombieNormal", -1, 7 }, { "ZombieTimeMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_4_W16[] = { { "ZombieNormal", -1, 8 }, { "ZombieSleepMage", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_4_W17[] = { { "ZombieNormal", -1, 8 }, { "ZombieTimeMage", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_4_W18[] = { { "ZombieNormal", -1, 7 }, { "ZombieTimeMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieLadder", -1, 4 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_4_W19[] = { { "ZombieNormal", -1, 9 }, { "ZombieTimeMage", -1, 2 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_4_W20[] = { { "ZombieNormal", -1, 9 }, { "ZombieTimeMage", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_4_W21[] = { { "ZombieNormal", -1, 7 }, { "ZombieSleepMage", -1, 1 }, { "ZombieAngel", -1, 3 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L10_4_W22[] = { { "ZombieNormal", -1, 9 }, { "ZombieTimeMage", -1, 1 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_4_W23[] = { { "ZombieNormal", -1, 8 }, { "ZombieTimeMage", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_4_W24[] = { { "ZombieNormal", -1, 10 }, { "ZombieTimeMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieLadder", -1, 3 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelWaveConfig L10_4_WAVES[] = {
	{ L10_4_W1, 2, 0 },
	{ L10_4_W2, 2, 0 },
	{ L10_4_W3, 2, 0 },
	{ L10_4_W4, 3, 0 },
	{ L10_4_W5, 2, 0 },
	{ L10_4_W6, 4, 0 },
	{ L10_4_W7, 3, 0 },
	{ L10_4_W8, 4, 0 },
	{ L10_4_W9, 4, 0 },
	{ L10_4_W10, 4, 0 },
	{ L10_4_W11, 5, 0 },
	{ L10_4_W12, 6, 0 },
	{ L10_4_W13, 5, 0 },
	{ L10_4_W14, 5, 0 },
	{ L10_4_W15, 5, 0 },
	{ L10_4_W16, 4, 0 },
	{ L10_4_W17, 5, 0 },
	{ L10_4_W18, 7, 0 },
	{ L10_4_W19, 4, 0 },
	{ L10_4_W20, 4, 0 },
	{ L10_4_W21, 4, 0 },
	{ L10_4_W22, 4, 0 },
	{ L10_4_W23, 5, 0 },
	{ L10_4_W24, 7, 0 },
};

/* ---- Ch10 Level10_5 : Sun=300/12s/50 Wave=21 Map=MagicGarden Bank=Conveyor Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_5_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_5_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W3[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W5[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W6[] = { { "ZombieTimeMage", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W7[] = { { "ZombieTimeMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W8[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieTimeMage", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W9[] = { { "ZombieTimeMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W10[] = { { "ZombieTimeMage", -1, 1 }, { "ZombieTimeMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W11[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieTimeMage", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W12[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieTimeMage", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W13[] = { { "ZombieTimeMage", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombieTimeMage", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_5_W14[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieTimeMage", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombieTimeMage", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_5_W15[] = { { "ZombieSleepMage", -1, 2 }, { "ZombieTimeMage", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieTimeMage", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W16[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieTimeMage", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieSleepMage", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W17[] = { { "ZombieTimeMage", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieSleepMage", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W18[] = { { "ZombieTimeMage", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_5_W19[] = { { "ZombieTimeMage", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieTimeMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_5_W20[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieSleepMage", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieTimeMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_5_W21[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieTimeMage", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelWaveConfig L10_5_WAVES[] = {
	{ L10_5_W1, 1, 0 },
	{ L10_5_W2, 2, 0 },
	{ L10_5_W3, 3, 0 },
	{ L10_5_W4, 3, 0 },
	{ L10_5_W5, 4, 0 },
	{ L10_5_W6, 4, 0 },
	{ L10_5_W7, 6, 0 },
	{ L10_5_W8, 6, 0 },
	{ L10_5_W9, 7, 0 },
	{ L10_5_W10, 7, 0 },
	{ L10_5_W11, 6, 0 },
	{ L10_5_W12, 7, 0 },
	{ L10_5_W13, 7, 0 },
	{ L10_5_W14, 8, 0 },
	{ L10_5_W15, 7, 0 },
	{ L10_5_W16, 8, 0 },
	{ L10_5_W17, 8, 0 },
	{ L10_5_W18, 9, 0 },
	{ L10_5_W19, 8, 0 },
	{ L10_5_W20, 7, 0 },
	{ L10_5_W21, 8, 0 },
};

/* ---- Ch10 Level10_6 : Sun=300/12s/50 Wave=14 Map=MagicGardenNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_6_W1[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W2[] = { { "ZombiePaper", 2, 1 }, { "ZombieNormalCone", 4, 1 }, { "ZombieNormal", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W3[] = { { "ZombiePaper", 3, 1 }, { "ZombieNormal", 2, 1 }, { "ZombieNormal", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W4[] = { { "ZombiePaper", 1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", 2, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieNormalCone", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W5[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_6_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", 1, 1 }, { "ZombiePaper", 5, 1 }, { "ZombieMagicYeti", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W7[] = { { "ZombieNormalCone", 2, 1 }, { "ZombiePaper", 3, 1 }, { "ZombieNormal", 1, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieNormalCone", 5, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_6_W8[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", 3, 2 }, { "ZombiePaper", 2, 1 }, { "ZombiePaper", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W9[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", 4, 1 }, { "ZombieDigger", 2, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieMagicYeti", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W10[] = { { "ZombiePaper", 1, 1 }, { "ZombiePaper", 5, 2 }, { "ZombieNormalCone", 3, 2 }, { "ZombieNormalCone", 2, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieDigger", 1, 1 }, { "ZombieDigger", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W11[] = { { "ZombiePaper", 1, 1 }, { "ZombiePaper", 5, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieMagicYeti", 2, 1 }, { "ZombieMagicYeti", 5, 1 }, { "ZombieDigger", 2, 1 }, { "ZombieDigger", 3, 1 }, { "ZombieDigger", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W12[] = { { "ZombiePaper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieMagicYeti", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_6_W13[] = { { "ZombiePaper", -1, 2 }, { "ZombieDigger", 1, 1 }, { "ZombieDigger", 2, 1 }, { "ZombieDigger", 3, 1 }, { "ZombieDigger", 4, 1 }, { "ZombieDigger", 5, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_6_W14[] = { { "ZombiePaper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagicYeti", 1, 1 }, { "ZombieMagicYeti", 4, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelWaveConfig L10_6_WAVES[] = {
	{ L10_6_W1, 2, 0 },
	{ L10_6_W2, 3, 0 },
	{ L10_6_W3, 3, 0 },
	{ L10_6_W4, 5, 0 },
	{ L10_6_W5, 3, 0 },
	{ L10_6_W6, 5, 0 },
	{ L10_6_W7, 6, 0 },
	{ L10_6_W8, 6, 0 },
	{ L10_6_W9, 6, 0 },
	{ L10_6_W10, 7, 0 },
	{ L10_6_W11, 8, 0 },
	{ L10_6_W12, 4, 0 },
	{ L10_6_W13, 8, 0 },
	{ L10_6_W14, 5, 0 },
};

/* ---- Ch10 Level10_7 : Sun=300/12s/50 Wave=21 Map=MagicGardenNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_7_W1[] = { { "ZombieNormal", 1, 2 }, { "ZombieNormalCone", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleepMage", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_7_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleepMage", 3, 1 }, { "ZombieGhost", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleepMage", 3, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGhost", 2, 1 }, { "ZombieGhost", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W7[] = { { "ZombieGhost", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_7_W8[] = { { "ZombieMagicYeti", 1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleepMage", 5, 1 }, { "ZombieSleepMage", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W9[] = { { "ZombieGhost", 1, 2 }, { "ZombieGhost", 3, 1 }, { "ZombieGhost", 5, 1 }, { "ZombiePolestriker", 5, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_7_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieMagicYeti", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_7_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieGhost", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieMagicYeti", 3, 1 }, { "ZombieSleepMage", 2, 1 }, { "ZombieSleepMage", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W12[] = { { "ZombieGhost", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalCone", 2, 1 }, { "ZombieNormalCone", 4, 2 }, { "ZombieNormal", 2, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieSleepMage", 1, 1 }, { "ZombieSleepMage", 5, 1 }, { "ZombieNormal", 1, 1 }, { "ZombieNormal", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W13[] = { { "ZombieGhost", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieSleepMage", 3, 1 }, { "ZombieMagicYeti", 2, 1 }, { "ZombieMagicYeti", 4, 1 }, { "ZombieNormalCone", 1, 1 }, { "ZombieNormalCone", 3, 1 }, { "ZombieNormal", 2, 1 }, { "ZombieNormal", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W14[] = { { "ZombieSleepMage", 5, 1 }, { "ZombieGhost", 1, 1 }, { "ZombieGhost", 5, 2 }, { "ZombieSleepMage", 3, 1 }, { "ZombieMagicYeti", 3, 1 }, { "ZombieGhost", 3, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_7_W15[] = { { "ZombieGhost", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_7_W16[] = { { "ZombieGhost", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieMagicYeti", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_7_W17[] = { { "ZombieGhost", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieSleepMage", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_7_W18[] = { { "ZombieGhost", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieMagicYeti", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_7_W19[] = { { "ZombieGhost", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombiePolestriker", 2, 1 }, { "ZombiePolestriker", 4, 1 }, { "ZombieMagicYeti", 3, 1 }, { "ZombieSleepMage", 3, 1 }, { "ZombieGhost", 3, 3 } };
static const TowerDefenseLevelSpawnConfig L10_7_W20[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieSleepMage", 3, 1 }, { "ZombieGhost", 3, 1 }, { "ZombieMagicYeti", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_7_W21[] = { { "ZombieGhost", -1, 3 }, { "ZombieSleepMage", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieMagicYeti", 2, 1 }, { "ZombieMagicYeti", 4, 1 } };
static const TowerDefenseLevelWaveConfig L10_7_WAVES[] = {
	{ L10_7_W1, 2, 0 },
	{ L10_7_W2, 3, 0 },
	{ L10_7_W3, 2, 0 },
	{ L10_7_W4, 3, 0 },
	{ L10_7_W5, 4, 0 },
	{ L10_7_W6, 6, 0 },
	{ L10_7_W7, 5, 0 },
	{ L10_7_W8, 5, 0 },
	{ L10_7_W9, 8, 0 },
	{ L10_7_W10, 5, 0 },
	{ L10_7_W11, 7, 0 },
	{ L10_7_W12, 10, 0 },
	{ L10_7_W13, 9, 0 },
	{ L10_7_W14, 8, 0 },
	{ L10_7_W15, 5, 0 },
	{ L10_7_W16, 6, 0 },
	{ L10_7_W17, 5, 0 },
	{ L10_7_W18, 6, 0 },
	{ L10_7_W19, 9, 0 },
	{ L10_7_W20, 6, 0 },
	{ L10_7_W21, 7, 0 },
};

/* ---- Ch10 Level10_8 : Sun=300/12s/50 Wave=21 Map=MagicGardenNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_8_W1[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_8_W2[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W3[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_8_W4[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W6[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W7[] = { { "ZombieGargantuarGD", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_8_W8[] = { { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W9[] = { { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W10[] = { { "ZombieGargantuarGD", -1, 1 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W11[] = { { "ZombieNormalTallnut", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W12[] = { { "ZombieGargantuarGD", -1, 1 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W13[] = { { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W14[] = { { "ZombieGargantuarGD", -1, 2 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_8_W15[] = { { "ZombieGargantuarGD", -1, 2 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 4 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_8_W16[] = { { "ZombieGargantuarGD", -1, 3 }, { "ZombieNormalTallnut", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormal", -1, 5 }, { "ZombieShadow", -1, 5 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_8_W17[] = { { "ZombieGargantuarGD", -1, 2 }, { "ZombieNormalTallnut", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormal", -1, 5 }, { "ZombieShadow", -1, 5 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_8_W18[] = { { "ZombieGargantuarGD", -1, 3 }, { "ZombieNormalTallnut", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormal", -1, 7 }, { "ZombieShadow", -1, 6 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_8_W19[] = { { "ZombieGargantuarGD", -1, 2 }, { "ZombieNormalTallnut", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormal", -1, 7 }, { "ZombieShadow", -1, 6 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_8_W20[] = { { "ZombieGargantuarGD", -1, 3 }, { "ZombieNormalTallnut", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormal", -1, 7 }, { "ZombieShadow", -1, 6 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_8_W21[] = { { "ZombieGargantuarGD", -1, 4 }, { "ZombieNormalTallnut", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormal", -1, 7 }, { "ZombieShadow", -1, 6 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelWaveConfig L10_8_WAVES[] = {
	{ L10_8_W1, 1, 0 },
	{ L10_8_W2, 2, 0 },
	{ L10_8_W3, 2, 0 },
	{ L10_8_W4, 3, 0 },
	{ L10_8_W5, 2, 0 },
	{ L10_8_W6, 3, 0 },
	{ L10_8_W7, 2, 0 },
	{ L10_8_W8, 4, 0 },
	{ L10_8_W9, 4, 0 },
	{ L10_8_W10, 5, 0 },
	{ L10_8_W11, 4, 0 },
	{ L10_8_W12, 5, 0 },
	{ L10_8_W13, 4, 0 },
	{ L10_8_W14, 6, 0 },
	{ L10_8_W15, 6, 0 },
	{ L10_8_W16, 6, 0 },
	{ L10_8_W17, 6, 0 },
	{ L10_8_W18, 6, 0 },
	{ L10_8_W19, 6, 0 },
	{ L10_8_W20, 6, 0 },
	{ L10_8_W21, 6, 0 },
};

/* ---- Ch10 Level10_9 : Sun=500/12s/50 Wave=28 Map=MagicGardenNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_9_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieMagicYeti", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieTimeMage", -1, 1 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieMagicYeti", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieTimeMage", -1, 1 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieTimeMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieTimeMage", -1, 1 }, { "ZombieMagicYeti", -1, 1 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 1 }, { "ZombieTimeMage", -1, 1 }, { "ZombieMagicYeti", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieTimeMage", -1, 1 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 1 }, { "ZombieTimeMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieTimeMage", -1, 2 }, { "ZombieMagicYeti", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W19[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieTimeMage", -1, 1 }, { "ZombieMagicYeti", -1, 1 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieTimeMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFarmer", -1, 3 }, { "ZombieTimeMage", -1, 2 }, { "ZombieMagicYeti", -1, 2 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W22[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieTimeMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W23[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieTimeMage", -1, 2 }, { "ZombieMagicYeti", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieTimeMage", -1, 2 }, { "ZombieMagicYeti", -1, 1 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W25[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 4 }, { "ZombieTimeMage", -1, 3 }, { "ZombieGargantuarGD", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFarmer", -1, 4 }, { "ZombieTimeMage", -1, 3 }, { "ZombieMagicYeti", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_9_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFarmer", -1, 4 }, { "ZombieTimeMage", -1, 3 }, { "ZombieGargantuarGD", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_9_W28[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFarmer", -1, 4 }, { "ZombieTimeMage", -1, 3 }, { "ZombieMagicYeti", -1, 2 }, { "ZombieGargantuarGD", -1, 2 } };
static const TowerDefenseLevelWaveConfig L10_9_WAVES[] = {
	{ L10_9_W1, 2, 0 },
	{ L10_9_W2, 2, 0 },
	{ L10_9_W3, 2, 0 },
	{ L10_9_W4, 3, 0 },
	{ L10_9_W5, 3, 0 },
	{ L10_9_W6, 3, 0 },
	{ L10_9_W7, 4, 0 },
	{ L10_9_W8, 4, 0 },
	{ L10_9_W9, 4, 0 },
	{ L10_9_W10, 5, 0 },
	{ L10_9_W11, 5, 0 },
	{ L10_9_W12, 6, 0 },
	{ L10_9_W13, 4, 0 },
	{ L10_9_W14, 7, 0 },
	{ L10_9_W15, 6, 0 },
	{ L10_9_W16, 6, 0 },
	{ L10_9_W17, 5, 0 },
	{ L10_9_W18, 6, 0 },
	{ L10_9_W19, 7, 0 },
	{ L10_9_W20, 5, 0 },
	{ L10_9_W21, 7, 0 },
	{ L10_9_W22, 5, 0 },
	{ L10_9_W23, 6, 0 },
	{ L10_9_W24, 7, 0 },
	{ L10_9_W25, 6, 0 },
	{ L10_9_W26, 6, 0 },
	{ L10_9_W27, 6, 0 },
	{ L10_9_W28, 7, 0 },
};

/* ---- Ch10 Level10_10 : Sun=300/12s/50 Wave=21 Map=MagicGardenNight Bank=PRESET Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_10_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieTimeMage", -1, 1 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieTimeMage", -1, 1 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_10_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleepMage", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieTimeMage", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSleepMage", -1, 1 }, { "ZombieTimeMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_10_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSleepMage", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieGargantuarGD", -1, 1 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_10_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieGargantuarGD", -1, 1 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieGargantuarGD", -1, 1 }, { "ZombieTimeMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_10_W21[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieGargantuarGD", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelWaveConfig L10_10_WAVES[] = {
	{ L10_10_W1, 2, 0 },
	{ L10_10_W2, 2, 0 },
	{ L10_10_W3, 2, 0 },
	{ L10_10_W4, 3, 0 },
	{ L10_10_W5, 3, 0 },
	{ L10_10_W6, 3, 0 },
	{ L10_10_W7, 4, 0 },
	{ L10_10_W8, 4, 0 },
	{ L10_10_W9, 5, 0 },
	{ L10_10_W10, 5, 0 },
	{ L10_10_W11, 5, 0 },
	{ L10_10_W12, 5, 0 },
	{ L10_10_W13, 5, 0 },
	{ L10_10_W14, 5, 0 },
	{ L10_10_W15, 5, 0 },
	{ L10_10_W16, 5, 0 },
	{ L10_10_W17, 5, 0 },
	{ L10_10_W18, 5, 0 },
	{ L10_10_W19, 5, 0 },
	{ L10_10_W20, 5, 0 },
	{ L10_10_W21, 6, 0 },
};

/* ---- Ch10 Level10_11 : Sun=300/12s/50 Wave=14 Map=MagicPool Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_11_W1[] = { { "ZombieGuardMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_11_W2[] = { { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_11_W3[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieGuardMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_11_W4[] = { { "ZombieSnorkle", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_11_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieGuardMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_11_W6[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieGuardMage", -1, 1 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_11_W7[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieGuardMage", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_11_W8[] = { { "ZombieSnorkle", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDuck", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L10_11_W9[] = { { "ZombieGuardMage", -1, 2 }, { "ZombieSnorkle", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDuck", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L10_11_W10[] = { { "ZombieGuardMage", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDuck", -1, 5 } };
static const TowerDefenseLevelSpawnConfig L10_11_W11[] = { { "ZombieGuardMage", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_11_W12[] = { { "ZombieGuardMage", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 5 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_11_W13[] = { { "ZombieGuardMage", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_11_W14[] = { { "ZombieGuardMage", -1, 5 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDuck", -1, 5 }, { "ZombieSnorkle", -1, 5 } };
static const TowerDefenseLevelWaveConfig L10_11_WAVES[] = {
	{ L10_11_W1, 1, 0 },
	{ L10_11_W2, 1, 0 },
	{ L10_11_W3, 2, 0 },
	{ L10_11_W4, 3, 0 },
	{ L10_11_W5, 3, 0 },
	{ L10_11_W6, 5, 0 },
	{ L10_11_W7, 5, 0 },
	{ L10_11_W8, 3, 0 },
	{ L10_11_W9, 4, 0 },
	{ L10_11_W10, 4, 0 },
	{ L10_11_W11, 5, 0 },
	{ L10_11_W12, 5, 0 },
	{ L10_11_W13, 5, 0 },
	{ L10_11_W14, 5, 0 },
};

/* ---- Ch10 Level10_12 : Sun=300/12s/50 Wave=21 Map=MagicPool Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_12_W1[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_12_W2[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W3[] = { { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_12_W4[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieShark", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_12_W5[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W6[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieShark", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_12_W7[] = { { "ZombieSnorkleTanglekelp", -1, 4 }, { "ZombieShark", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W8[] = { { "ZombieSleepMage", -1, 2 }, { "ZombieGuardMage", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieShark", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_12_W10[] = { { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieSleepMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_12_W11[] = { { "ZombieNormal", -1, 5 }, { "ZombieSnorkleTanglekelp", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieGuardMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_12_W12[] = { { "ZombieShark", -1, 3 }, { "ZombieGuardMage", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W13[] = { { "ZombieShark", -1, 3 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_12_W14[] = { { "ZombieSleepMage", -1, 2 }, { "ZombieGuardMage", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShark", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W15[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 5 }, { "ZombieSnorkleTanglekelp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W16[] = { { "ZombieGuardMage", -1, 1 }, { "ZombieSleepMage", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShark", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W17[] = { { "ZombieShark", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombieGuardMage", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_12_W18[] = { { "ZombieSleepMage", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieGuardMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_12_W19[] = { { "ZombieSleepMage", -1, 2 }, { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieShark", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_12_W20[] = { { "ZombieSleepMage", -1, 1 }, { "ZombieGuardMage", -1, 2 }, { "ZombieShark", -1, 3 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_12_W21[] = { { "ZombieSnorkleTanglekelp", -1, 4 }, { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 6 }, { "ZombieShark", -1, 3 }, { "ZombieGuardMage", -1, 3 }, { "ZombieSleepMage", -1, 2 } };
static const TowerDefenseLevelWaveConfig L10_12_WAVES[] = {
	{ L10_12_W1, 1, 0 },
	{ L10_12_W2, 1, 0 },
	{ L10_12_W3, 2, 0 },
	{ L10_12_W4, 3, 0 },
	{ L10_12_W5, 3, 0 },
	{ L10_12_W6, 2, 0 },
	{ L10_12_W7, 4, 0 },
	{ L10_12_W8, 4, 0 },
	{ L10_12_W9, 3, 0 },
	{ L10_12_W10, 4, 0 },
	{ L10_12_W11, 4, 0 },
	{ L10_12_W12, 3, 0 },
	{ L10_12_W13, 3, 0 },
	{ L10_12_W14, 6, 0 },
	{ L10_12_W15, 3, 0 },
	{ L10_12_W16, 5, 0 },
	{ L10_12_W17, 5, 0 },
	{ L10_12_W18, 4, 0 },
	{ L10_12_W19, 5, 0 },
	{ L10_12_W20, 6, 0 },
	{ L10_12_W21, 6, 0 },
};

/* ---- Ch10 Level10_13 : Sun=300/12s/50 Wave=14 Map=MagicPool Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_13_W1[] = { { "ZombieDivineMage", 3, 1 }, { "ZombieNormalCone", 3, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W3[] = { { "ZombieDivineMage", -1, 1 }, { "ZombieNormal", 2, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieNormalCone", 2, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W5[] = { { "ZombieDivineMage", 3, 1 }, { "ZombieDolphiSN", 3, 2 }, { "ZombieNormalBucket", 2, 1 }, { "ZombieNormalCone", 2, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_13_W6[] = { { "ZombieDivineMage", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W7[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", 1, 1 }, { "ZombieNormalBucket", 2, 1 }, { "ZombieNormalBucket", 4, 2 }, { "ZombieDivineMage", 2, 1 }, { "ZombieDivineMage", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieDolphiSN", 1, 1 }, { "ZombieDolphiSN", 5, 2 }, { "ZombieDivineMage", 1, 1 }, { "ZombieDivineMage", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieDivineMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W10[] = { { "ZombieDivineMage", 2, 1 }, { "ZombieDivineMage", 3, 1 }, { "ZombieDivineMage", 4, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_13_W11[] = { { "ZombieDivineMage", -1, 3 }, { "ZombieNormalBucket", 3, 1 }, { "ZombieNormalCone", 3, 2 }, { "ZombieNormal", 2, 1 }, { "ZombieNormal", 4, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", 2, 1 } };
static const TowerDefenseLevelSpawnConfig L10_13_W12[] = { { "ZombieDivineMage", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphiSN", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_13_W13[] = { { "ZombieDivineMage", 3, 2 }, { "ZombieDolphiSN", 1, 1 }, { "ZombieDolphiSN", 2, 1 }, { "ZombieDolphiSN", 5, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_13_W14[] = { { "ZombieDivineMage", 2, 2 }, { "ZombieDivineMage", 4, 2 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelWaveConfig L10_13_WAVES[] = {
	{ L10_13_W1, 2, 0 },
	{ L10_13_W2, 3, 0 },
	{ L10_13_W3, 4, 0 },
	{ L10_13_W4, 4, 0 },
	{ L10_13_W5, 5, 0 },
	{ L10_13_W6, 5, 0 },
	{ L10_13_W7, 7, 0 },
	{ L10_13_W8, 6, 0 },
	{ L10_13_W9, 5, 0 },
	{ L10_13_W10, 6, 0 },
	{ L10_13_W11, 7, 0 },
	{ L10_13_W12, 5, 0 },
	{ L10_13_W13, 6, 0 },
	{ L10_13_W14, 6, 0 },
};

/* ---- Ch10 Level10_14 : Sun=300/12s/50 Wave=28 Map=MagicPool Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_14_W1[] = { { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W2[] = { { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W3[] = { { "ZombieImp", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W4[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W6[] = { { "ZombieImp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W7[] = { { "ZombieImp", -1, 2 }, { "ZombieImpCone", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W8[] = { { "ZombieImp", -1, 3 }, { "ZombieDivineMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W10[] = { { "ZombieImpCone", -1, 2 }, { "ZombieGuardMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W11[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W12[] = { { "ZombieImpBucket", -1, 4 }, { "ZombieDivineMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W13[] = { { "ZombieImpBucket", -1, 3 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDivineMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W14[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDivineMage", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_14_W15[] = { { "ZombieImpBucket", -1, 4 }, { "ZombieImp", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_14_W16[] = { { "ZombieDolphinMJ", -1, 2 }, { "ZombieGuardMage", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W17[] = { { "ZombieNormalSnowPea", -1, 2 }, { "ZombieGuardMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W18[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_14_W19[] = { { "ZombieImpCone", -1, 2 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieGuardMage", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_14_W20[] = { { "ZombieImpCone", -1, 4 }, { "ZombieNormalSnowPea", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_14_W21[] = { { "ZombieImpBucket", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGuardMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W22[] = { { "ZombieDuckRider", -1, 1 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_14_W23[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieDolphinMJ", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_14_W24[] = { { "ZombieGuardMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W25[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieGuardMage", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_14_W26[] = { { "ZombieImpBucket", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_14_W27[] = { { "ZombieDuckRider", -1, 3 }, { "ZombieGuardMage", -1, 2 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_14_W28[] = { { "ZombieDuckRider", -1, 2 }, { "ZombieGuardMage", -1, 2 }, { "ZombieImpBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelWaveConfig L10_14_WAVES[] = {
	{ L10_14_W1, 1, 0 },
	{ L10_14_W2, 1, 0 },
	{ L10_14_W3, 2, 0 },
	{ L10_14_W4, 1, 0 },
	{ L10_14_W5, 2, 0 },
	{ L10_14_W6, 3, 0 },
	{ L10_14_W7, 3, 0 },
	{ L10_14_W8, 2, 0 },
	{ L10_14_W9, 3, 0 },
	{ L10_14_W10, 2, 0 },
	{ L10_14_W11, 2, 0 },
	{ L10_14_W12, 2, 0 },
	{ L10_14_W13, 3, 0 },
	{ L10_14_W14, 3, 0 },
	{ L10_14_W15, 3, 0 },
	{ L10_14_W16, 3, 0 },
	{ L10_14_W17, 2, 0 },
	{ L10_14_W18, 2, 0 },
	{ L10_14_W19, 3, 0 },
	{ L10_14_W20, 2, 0 },
	{ L10_14_W21, 4, 0 },
	{ L10_14_W22, 3, 0 },
	{ L10_14_W23, 3, 0 },
	{ L10_14_W24, 1, 0 },
	{ L10_14_W25, 2, 0 },
	{ L10_14_W26, 2, 0 },
	{ L10_14_W27, 3, 0 },
	{ L10_14_W28, 4, 0 },
};

/* ---- Ch10 Level10_15 : Sun=500/12s/50 Wave=21 Map=MagicPoolNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_15_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W2[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W3[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_15_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W6[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_15_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_15_W9[] = { { "ZombieGuardMage", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_15_W10[] = { { "ZombieDivineMage", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W11[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W12[] = { { "ZombieGuardMage", -1, 2 }, { "ZombiePaperCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W13[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_15_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieDivineMage", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_15_W15[] = { { "ZombieDivineMage", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_15_W16[] = { { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieGuardMage", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_15_W17[] = { { "ZombieDivineMage", -1, 3 }, { "ZombiePaperBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_15_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_15_W19[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_15_W20[] = { { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_15_W21[] = { { "ZombieGuardMage", -1, 3 }, { "ZombieDivineMage", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelWaveConfig L10_15_WAVES[] = {
	{ L10_15_W1, 1, 0 },
	{ L10_15_W2, 1, 0 },
	{ L10_15_W3, 1, 0 },
	{ L10_15_W4, 2, 0 },
	{ L10_15_W5, 2, 0 },
	{ L10_15_W6, 1, 0 },
	{ L10_15_W7, 2, 0 },
	{ L10_15_W8, 2, 0 },
	{ L10_15_W9, 2, 0 },
	{ L10_15_W10, 3, 0 },
	{ L10_15_W11, 2, 0 },
	{ L10_15_W12, 2, 0 },
	{ L10_15_W13, 2, 0 },
	{ L10_15_W14, 4, 0 },
	{ L10_15_W15, 2, 0 },
	{ L10_15_W16, 3, 0 },
	{ L10_15_W17, 2, 0 },
	{ L10_15_W18, 3, 0 },
	{ L10_15_W19, 3, 0 },
	{ L10_15_W20, 1, 0 },
	{ L10_15_W21, 5, 0 },
};

/* ---- Ch10 Level10_16 : Sun=300/12s/50 Wave=21 Map=MagicPoolNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_16_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", 3, 1 }, { "ZombieMagnetic", 3, 1 }, { "ZombieSnorkle", 3, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDuck", 2, 1 }, { "ZombieDuck", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W5[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", 1, 1 }, { "ZombieSnorkle", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", 2, 1 }, { "ZombieSnorkle", 3, 1 }, { "ZombieSnorkle", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W7[] = { { "ZombieSiren", 3, 1 }, { "ZombieMagnetic", 2, 1 }, { "ZombieMagnetic", 4, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_16_W8[] = { { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", 3, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W9[] = { { "ZombieMagnetic", 2, 2 }, { "ZombieMagnetic", 4, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieSiren", -1, 1 }, { "ZombieSnorkle", 1, 1 }, { "ZombieSnorkle", 2, 1 }, { "ZombieSnorkle", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W10[] = { { "ZombieSiren", 3, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieFootball", 3, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieSiren", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_16_W12[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSiren", 2, 1 }, { "ZombieSiren", 4, 1 }, { "ZombieMagnetic", 2, 1 }, { "ZombieMagnetic", 4, 1 }, { "ZombieSnorkle", 3, 2 }, { "ZombieFootball", 3, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W13[] = { { "ZombieMagnetic", -1, 1 }, { "ZombieSiren", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_16_W14[] = { { "ZombieSiren", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieMagnetic", 1, 1 }, { "ZombieMagnetic", 3, 1 }, { "ZombieMagnetic", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W15[] = { { "ZombieFootball", 2, 1 }, { "ZombieFootball", 4, 1 }, { "ZombieSiren", 3, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieMagnetic", 3, 1 }, { "ZombieSnorkle", 3, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieMagnetic", 1, 1 }, { "ZombieMagnetic", 5, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W16[] = { { "ZombieMagnetic", -1, 3 }, { "ZombieSiren", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_16_W17[] = { { "ZombieMagnetic", -1, 3 }, { "ZombieSiren", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_16_W18[] = { { "ZombieMagnetic", -1, 2 }, { "ZombieSiren", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieNormalCone", 1, 2 }, { "ZombieNormalCone", 5, 2 }, { "ZombieSnorkle", 5, 2 }, { "ZombieSnorkle", 1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W19[] = { { "ZombieMagnetic", -1, 1 }, { "ZombieSiren", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieNormalCone", 1, 1 }, { "ZombieNormalCone", 5, 1 }, { "ZombieSnorkle", 1, 1 }, { "ZombieDuck", 2, 1 }, { "ZombieDuck", 3, 1 }, { "ZombieDuck", 4, 1 }, { "ZombieSnorkle", 3, 1 }, { "ZombieNormalCone", 2, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W20[] = { { "ZombieSiren", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormalCone", 1, 1 }, { "ZombieNormalCone", 5, 1 }, { "ZombieMagnetic", 2, 2 }, { "ZombieMagnetic", 4, 1 } };
static const TowerDefenseLevelSpawnConfig L10_16_W21[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieSnorkle", 5, 1 }, { "ZombieSnorkle", 1, 1 }, { "ZombieSiren", 3, 2 }, { "ZombieSiren", 2, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMagnetic", 3, 1 }, { "ZombieMagnetic", 2, 1 }, { "ZombieFootball", 2, 1 }, { "ZombieSiren", 4, 1 } };
static const TowerDefenseLevelWaveConfig L10_16_WAVES[] = {
	{ L10_16_W1, 2, 0 },
	{ L10_16_W2, 3, 0 },
	{ L10_16_W3, 6, 0 },
	{ L10_16_W4, 6, 0 },
	{ L10_16_W5, 6, 0 },
	{ L10_16_W6, 7, 0 },
	{ L10_16_W7, 7, 0 },
	{ L10_16_W8, 5, 0 },
	{ L10_16_W9, 8, 0 },
	{ L10_16_W10, 8, 0 },
	{ L10_16_W11, 7, 0 },
	{ L10_16_W12, 10, 0 },
	{ L10_16_W13, 3, 0 },
	{ L10_16_W14, 5, 0 },
	{ L10_16_W15, 10, 0 },
	{ L10_16_W16, 3, 0 },
	{ L10_16_W17, 3, 0 },
	{ L10_16_W18, 10, 0 },
	{ L10_16_W19, 12, 0 },
	{ L10_16_W20, 8, 0 },
	{ L10_16_W21, 12, 0 },
};

/* ---- Ch10 Level10_17 : Sun=300/12s/50 Wave=21 Map=MagicPoolNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_17_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_17_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_17_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_17_W4[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_17_W5[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_17_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_17_W7[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_17_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_17_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_17_W10[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_17_W11[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_17_W12[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieJackson", -1, 3 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_17_W13[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_17_W14[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_17_W15[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_17_W16[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieEvoker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_17_W17[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_17_W18[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieJackson", -1, 3 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_17_W19[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieEvoker", -1, 2 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_17_W20[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieJackson", -1, 3 }, { "ZombieEvoker", -1, 2 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_17_W21[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieJackson", -1, 3 }, { "ZombieEvoker", -1, 2 }, { "ZombieDolphinrider", -1, 3 } };
static const TowerDefenseLevelWaveConfig L10_17_WAVES[] = {
	{ L10_17_W1, 1, 0 },
	{ L10_17_W2, 2, 0 },
	{ L10_17_W3, 3, 0 },
	{ L10_17_W4, 3, 0 },
	{ L10_17_W5, 3, 0 },
	{ L10_17_W6, 3, 0 },
	{ L10_17_W7, 4, 0 },
	{ L10_17_W8, 4, 0 },
	{ L10_17_W9, 4, 0 },
	{ L10_17_W10, 4, 0 },
	{ L10_17_W11, 4, 0 },
	{ L10_17_W12, 4, 0 },
	{ L10_17_W13, 4, 0 },
	{ L10_17_W14, 5, 0 },
	{ L10_17_W15, 5, 0 },
	{ L10_17_W16, 5, 0 },
	{ L10_17_W17, 4, 0 },
	{ L10_17_W18, 5, 0 },
	{ L10_17_W19, 5, 0 },
	{ L10_17_W20, 5, 0 },
	{ L10_17_W21, 5, 0 },
};

/* ---- Ch10 Level10_18 : Sun=300/12s/50 Wave=21 Map=MagicPoolNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_18_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_18_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieWitch", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieWitch", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieWitch", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieWitch", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_18_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieWitch", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_18_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieWitch", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_18_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieWitch", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_18_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieWitch", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_18_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieWitch", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_18_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieWitch", -1, 4 } };
static const TowerDefenseLevelSpawnConfig L10_18_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieWitch", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_18_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieWitch", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_18_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 4 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieWitch", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_18_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDuck", -1, 5 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieDolphinMJ", -1, 3 }, { "ZombieWitch", -1, 4 } };
static const TowerDefenseLevelWaveConfig L10_18_WAVES[] = {
	{ L10_18_W1, 2, 0 },
	{ L10_18_W2, 2, 0 },
	{ L10_18_W3, 4, 0 },
	{ L10_18_W4, 4, 0 },
	{ L10_18_W5, 5, 0 },
	{ L10_18_W6, 4, 0 },
	{ L10_18_W7, 4, 0 },
	{ L10_18_W8, 5, 0 },
	{ L10_18_W9, 5, 0 },
	{ L10_18_W10, 5, 0 },
	{ L10_18_W11, 5, 0 },
	{ L10_18_W12, 6, 0 },
	{ L10_18_W13, 6, 0 },
	{ L10_18_W14, 5, 0 },
	{ L10_18_W15, 6, 0 },
	{ L10_18_W16, 6, 0 },
	{ L10_18_W17, 6, 0 },
	{ L10_18_W18, 6, 0 },
	{ L10_18_W19, 6, 0 },
	{ L10_18_W20, 6, 0 },
	{ L10_18_W21, 6, 0 },
};

/* ---- Ch10 Level10_19 : Sun=500/12s/50 Wave=28 Map=MagicPoolNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_19_W1[] = { { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W2[] = { { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W3[] = { { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_19_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_19_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_19_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_19_W11[] = { { "ZombieNormal", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_19_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig L10_19_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDuckCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieWitch", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig L10_19_W19[] = { { "ZombieNormal", -1, 5 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieWitch", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieWitch", -1, 1 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieEvoker", -1, 1 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W22[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieWitch", -1, 1 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W23[] = { { "ZombieNormal", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieWitch", -1, 1 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieWitch", -1, 1 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieWitch", -1, 1 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieWitch", -1, 1 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 4 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieWitch", -1, 2 }, { "ZombieEvoker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_19_W28[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieWitch", -1, 2 }, { "ZombieEvoker", -1, 2 } };
static const TowerDefenseLevelWaveConfig L10_19_WAVES[] = {
	{ L10_19_W1, 1, 0 },
	{ L10_19_W2, 1, 0 },
	{ L10_19_W3, 1, 0 },
	{ L10_19_W4, 3, 0 },
	{ L10_19_W5, 2, 0 },
	{ L10_19_W6, 4, 0 },
	{ L10_19_W7, 3, 0 },
	{ L10_19_W8, 4, 0 },
	{ L10_19_W9, 4, 0 },
	{ L10_19_W10, 4, 0 },
	{ L10_19_W11, 4, 0 },
	{ L10_19_W12, 5, 0 },
	{ L10_19_W13, 4, 0 },
	{ L10_19_W14, 6, 0 },
	{ L10_19_W15, 5, 0 },
	{ L10_19_W16, 5, 0 },
	{ L10_19_W17, 5, 0 },
	{ L10_19_W18, 4, 0 },
	{ L10_19_W19, 5, 0 },
	{ L10_19_W20, 6, 0 },
	{ L10_19_W21, 6, 0 },
	{ L10_19_W22, 6, 0 },
	{ L10_19_W23, 6, 0 },
	{ L10_19_W24, 6, 0 },
	{ L10_19_W25, 7, 0 },
	{ L10_19_W26, 7, 0 },
	{ L10_19_W27, 7, 0 },
	{ L10_19_W28, 7, 0 },
};

/* ---- Ch10 Level10_20 : Sun=300/12s/50 Wave=21 Map=MagicPoolNight Bank=Choose Lines=0x1F --*/
static const TowerDefenseLevelSpawnConfig L10_20_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W8[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W9[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W10[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W11[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W12[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W13[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieSiren", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W14[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W15[] = { { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSiren", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W16[] = { { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W17[] = { { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSiren", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W18[] = { { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W19[] = { { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSiren", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W20[] = { { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSiren", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig L10_20_W21[] = { { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSiren", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieSleepMage", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelWaveConfig L10_20_WAVES[] = {
	{ L10_20_W1, 4, 0 },
	{ L10_20_W2, 5, 0 },
	{ L10_20_W3, 6, 0 },
	{ L10_20_W4, 8, 0 },
	{ L10_20_W5, 8, 0 },
	{ L10_20_W6, 11, 0 },
	{ L10_20_W7, 12, 0 },
	{ L10_20_W8, 10, 0 },
	{ L10_20_W9, 10, 0 },
	{ L10_20_W10, 10, 0 },
	{ L10_20_W11, 13, 0 },
	{ L10_20_W12, 14, 0 },
	{ L10_20_W13, 16, 0 },
	{ L10_20_W14, 17, 0 },
	{ L10_20_W15, 14, 0 },
	{ L10_20_W16, 16, 0 },
	{ L10_20_W17, 16, 0 },
	{ L10_20_W18, 15, 0 },
	{ L10_20_W19, 18, 0 },
	{ L10_20_W20, 19, 0 },
	{ L10_20_W21, 25, 0 },
};

static const TowerDefenseLevelConfig TD_LEVEL_TABLE[] = {
	/* [0] Ch1 Level1_1   v318: 起始阳光 300 -> 200 */
	{ 1, 0x04, 0x04, "Level1_1", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 200.0000f, 6.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 5.0000f, 0.1500f, 0.1000f, 6.0000f, 10.0000f, 20.0000f,
	    L1_1_WAVES, 5 } },
	/* [1] Ch1 Level1_2   v318: 起始阳光 500 -> 250 */
	{ 1, 0x0E, 0x0E, "Level1_2", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 250.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.1500f, 0.1000f, 12.0000f, 10.0000f, 20.0000f,
	    L1_2_WAVES, 7 } },
	/* [2] Ch1 Level1_3   v318: 起始阳光 500 -> 250 */
	{ 1, 0x0E, 0x0E, "Level1_3", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 250.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 12.0000f, 10.0000f, 20.0000f,
	    L1_3_WAVES, 7 } },
	/* [3] Ch1 Level1_4   v318: 起始阳光 300 -> 150 */
	{ 1, 0x1F, 0x1F, "Level1_4", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 150.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L1_4_WAVES, 9 } },
	/* [4] Ch1 Level1_5   v318: 起始阳光 300 -> 200 */
	{ 1, 0x1F, 0x1F, "Level1_5", "Frontlawn", "Loonboon", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 6.0000f, 10.0000f, 20.0000f,
	    L1_5_WAVES, 12 } },
	/* [5] Ch1 Level1_6   v318: 起始阳光 300 -> 200 */
	{ 1, 0x1F, 0x1F, "Level1_6", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L1_6_WAVES, 9 } },
	/* [6] Ch1 Level1_7 */
	{ 1, 0x1F, 0x1F, "Level1_7", "FrontlawnAfternoon", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L1_7_WAVES, 12 } },
	/* [7] Ch1 Level1_8 */
	{ 1, 0x1F, 0x1F, "Level1_8", "FrontlawnAfternoon", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L1_8_WAVES, 9 } },
	/* [8] Ch1 Level1_9 */
	{ 1, 0x1F, 0x1F, "Level1_9", "FrontlawnAfternoon", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L1_9_WAVES, 12 } },
	/* [9] Ch1 Level1_10 */
	{ 1, 0x1F, 0x1F, "Level1_10", "FrontlawnAfternoon", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.3500f, 0.4500f, 9.0000f, 6.0000f, 15.0000f,
	    L1_10_WAVES, 14 } },
	/* [10] Ch1 Level1_11 */
	{ 1, 0x1F, 0x1F, "Level1_11", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L1_11_WAVES, 12 } },
	/* [11] Ch1 Level1_12 */
	{ 1, 0x1F, 0x1F, "Level1_12", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L1_12_WAVES, 15 } },
	/* [12] Ch1 Level1_13 */
	{ 1, 0x1F, 0x1F, "Level1_13", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    L1_13_WAVES, 12 } },
	/* [13] Ch1 Level1_14 */
	{ 1, 0x1F, 0x1F, "Level1_14", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    L1_14_WAVES, 15 } },
	/* [14] Ch1 Level1_15 */
	{ 1, 0x1F, 0x1F, "Level1_15", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.2000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    L1_15_WAVES, 18 } },
	/* [15] Ch2 Level2_1 */
	{ 2, 0x1F, 0x1F, "Level2_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_1_WAVES, 10 } },
	/* [16] Ch2 Level2_2 */
	{ 2, 0x1F, 0x1F, "Level2_2", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_2_WAVES, 14 } },
	/* [17] Ch2 Level2_3 */
	{ 2, 0x1F, 0x1F, "Level2_3", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_3_WAVES, 14 } },
	/* [18] Ch2 Level2_4 */
	{ 2, 0x1F, 0x1F, "Level2_4", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_4_WAVES, 10 } },
	/* [19] Ch2 Level2_5 */
	{ 2, 0x1F, 0x1F, "Level2_5", "FrontlawnNight", "Loonboon", "GeneralPlant",
	  { 1, 0.0000f, 13.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 20.0000f, 0.0000f, 0.0000f, 3.0000f, 3.0000f, 30.0000f,
	    L2_5_WAVES, 20 } },
	/* [20] Ch2 Level2_6 */
	{ 2, 0x1F, 0x1F, "Level2_6", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 13.0000f, 15.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_6_WAVES, 10 } },
	/* [21] Ch2 Level2_7 */
	{ 2, 0x1F, 0x1F, "Level2_7", "FrontlawnNightDeep", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 13.0000f, 15.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_7_WAVES, 18 } },
	/* [22] Ch2 Level2_8 */
	{ 2, 0x1F, 0x1F, "Level2_8", "FrontlawnNightDeep", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 13.0000f, 15.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_8_WAVES, 14 } },
	/* [23] Ch2 Level2_9 */
	{ 2, 0x1F, 0x1F, "Level2_9", "FrontlawnNightDeep", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 13.0000f, 15.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_9_WAVES, 14 } },
	/* [24] Ch2 Level2_10 */
	{ 2, 0x1F, 0x1F, "Level2_10", "FrontlawnNightDeep", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.3500f, 0.4500f, 9.0000f, 6.0000f, 15.0000f,
	    L2_10_WAVES, 14 } },
	/* [25] Ch2 Level2_11 */
	{ 2, 0x1F, 0x1F, "Level2_11", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_11_WAVES, 14 } },
	/* [26] Ch2 Level2_12 */
	{ 2, 0x1F, 0x1F, "Level2_12", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_12_WAVES, 14 } },
	/* [27] Ch2 Level2_13 */
	{ 2, 0x1F, 0x1F, "Level2_13", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_13_WAVES, 18 } },
	/* [28] Ch2 Level2_14 */
	{ 2, 0x1F, 0x1F, "Level2_14", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L2_14_WAVES, 20 } },
	/* [29] Ch2 Level2_15 */
	{ 2, 0x1F, 0x1F, "Level2_15", "FrontlawnNight", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlagCone", 10.0000f, 0.3500f, 0.4500f, 9.0000f, 6.0000f, 15.0000f,
	    L2_15_WAVES, 18 } },
	/* [30] Ch3 Level3_1 */
	{ 3, 0x1F, 0x1F, "Level3_1", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_1_WAVES, 14 } },
	/* [31] Ch3 Level3_2 */
	{ 3, 0x1F, 0x1F, "Level3_2", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_2_WAVES, 14 } },
	/* [32] Ch3 Level3_3 */
	{ 3, 0x1F, 0x1F, "Level3_3", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_3_WAVES, 14 } },
	/* [33] Ch3 Level3_4 */
	{ 3, 0x1F, 0x1F, "Level3_4", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_4_WAVES, 21 } },
	/* [34] Ch3 Level3_5 */
	{ 3, 0x1F, 0x1F, "Level3_5", "Backyard", "Backyard", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_5_WAVES, 21 } },
	/* [35] Ch3 Level3_6 */
	{ 3, 0x1F, 0x1F, "Level3_6", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_6_WAVES, 21 } },
	/* [36] Ch3 Level3_7 */
	{ 3, 0x1F, 0x1F, "Level3_7", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_7_WAVES, 21 } },
	/* [37] Ch3 Level3_8 */
	{ 3, 0x1F, 0x1F, "Level3_8", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_8_WAVES, 14 } },
	/* [38] Ch3 Level3_9 */
	{ 3, 0x1F, 0x1F, "Level3_9", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_9_WAVES, 21 } },
	/* [39] Ch3 Level3_10 */
	{ 3, 0x1F, 0x1F, "Level3_10", "Backyard", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 6.0000f, 10.0000f, 20.0000f,
	    L3_10_WAVES, 21 } },
	/* [40] Ch3 Level3_11 */
	{ 3, 0x1F, 0x1F, "Level3_11", "BackyardFull", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_11_WAVES, 14 } },
	/* [41] Ch3 Level3_12 */
	{ 3, 0x1F, 0x1F, "Level3_12", "BackyardFull", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_12_WAVES, 14 } },
	/* [42] Ch3 Level3_13 */
	{ 3, 0x1F, 0x1F, "Level3_13", "BackyardFull", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_13_WAVES, 21 } },
	/* [43] Ch3 Level3_14 */
	{ 3, 0x1F, 0x1F, "Level3_14", "BackyardFull", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L3_14_WAVES, 21 } },
	/* [44] Ch3 Level3_15 */
	{ 3, 0x1F, 0x1F, "Level3_15", "BackyardFull", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 6.0000f, 10.0000f, 20.0000f,
	    L3_15_WAVES, 28 } },
	/* [45] Ch4 Level4_1 */
	{ 4, 0x1F, 0x1F, "Level4_1", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_1_WAVES, 14 } },
	/* [46] Ch4 Level4_2 */
	{ 4, 0x1F, 0x1F, "Level4_2", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_2_WAVES, 14 } },
	/* [47] Ch4 Level4_3 */
	{ 4, 0x1F, 0x1F, "Level4_3", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_3_WAVES, 21 } },
	/* [48] Ch4 Level4_4 */
	{ 4, 0x1F, 0x1F, "Level4_4", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_4_WAVES, 21 } },
	/* [49] Ch4 Level4_5 */
	{ 4, 0x1F, 0x1F, "Level4_5", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_5_WAVES, 14 } },
	/* [50] Ch4 Level4_6 */
	{ 4, 0x1F, 0x1F, "Level4_6", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_6_WAVES, 14 } },
	/* [51] Ch4 Level4_7 */
	{ 4, 0x1F, 0x1F, "Level4_7", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_7_WAVES, 21 } },
	/* [52] Ch4 Level4_8 */
	{ 4, 0x1F, 0x1F, "Level4_8", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_8_WAVES, 21 } },
	/* [53] Ch4 Level4_9 */
	{ 4, 0x1F, 0x1F, "Level4_9", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_9_WAVES, 28 } },
	/* [54] Ch4 Level4_10 */
	{ 4, 0x1F, 0x1F, "Level4_10", "BackyardNight", "", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_10_WAVES, 21 } },
	/* [55] Ch4 Level4_11 */
	{ 4, 0x1F, 0x1F, "Level4_11", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_11_WAVES, 14 } },
	/* [56] Ch4 Level4_12 */
	{ 4, 0x1F, 0x1F, "Level4_12", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_12_WAVES, 21 } },
	/* [57] Ch4 Level4_13 */
	{ 4, 0x1F, 0x1F, "Level4_13", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_13_WAVES, 28 } },
	/* [58] Ch4 Level4_14 */
	{ 4, 0x1F, 0x1F, "Level4_14", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_14_WAVES, 21 } },
	/* [59] Ch4 Level4_15 */
	{ 4, 0x1F, 0x1F, "Level4_15", "BackyardNightFull", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L4_15_WAVES, 21 } },
	/* [60] Ch5 Level5_1 */
	{ 5, 0x1F, 0x1F, "Level5_1", "Roof", "Roof", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_1_WAVES, 14 } },
	/* [61] Ch5 Level5_2 */
	{ 5, 0x1F, 0x1F, "Level5_2", "Roof", "Roof", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_2_WAVES, 14 } },
	/* [62] Ch5 Level5_3 */
	{ 5, 0x1F, 0x1F, "Level5_3", "Roof", "Roof", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_3_WAVES, 14 } },
	/* [63] Ch5 Level5_4 */
	{ 5, 0x1F, 0x1F, "Level5_4", "Roof", "Roof", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_4_WAVES, 21 } },
	/* [64] Ch5 Level5_5 */
	{ 5, 0x1F, 0x1F, "Level5_5", "Roof", "Loonboon", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.0000f, 0.3000f, 9.0000f, 10.0000f, 20.0000f,
	    L5_5_WAVES, 16 } },
	/* [65] Ch5 Level5_6 */
	{ 5, 0x1F, 0x1F, "Level5_6", "Roof", "Roof", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_6_WAVES, 14 } },
	/* [66] Ch5 Level5_7 */
	{ 5, 0x1F, 0x1F, "Level5_7", "Roof", "Roof", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_7_WAVES, 21 } },
	/* [67] Ch5 Level5_8 */
	{ 5, 0x1F, 0x1F, "Level5_8", "Roof", "Roof", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_8_WAVES, 14 } },
	/* [68] Ch5 Level5_9 */
	{ 5, 0x1F, 0x1F, "Level5_9", "Roof", "Roof", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_9_WAVES, 21 } },
	/* [69] Ch5 Level5_10 */
	{ 5, 0x1F, 0x1F, "Level5_10", "Roof", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_10_WAVES, 21 } },
	/* [70] Ch5 Level5_11 */
	{ 5, 0x1F, 0x1F, "Level5_11", "FrontlawnThreePart", "Roof", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_11_WAVES, 14 } },
	/* [71] Ch5 Level5_12 */
	{ 5, 0x1F, 0x1F, "Level5_12", "FrontlawnThreePart", "Roof", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_12_WAVES, 21 } },
	/* [72] Ch5 Level5_13 */
	{ 5, 0x1F, 0x1F, "Level5_13", "FrontlawnThreePart", "Roof", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_13_WAVES, 21 } },
	/* [73] Ch5 Level5_14 */
	{ 5, 0x1F, 0x1F, "Level5_14", "FrontlawnThreePart", "Roof", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_14_WAVES, 21 } },
	/* [74] Ch5 Level5_15 */
	{ 5, 0x1F, 0x1F, "Level5_15", "FrontlawnThreePart", "UltimateBattle", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L5_15_WAVES, 21 } },
	/* [75] Ch6 Level6_1 */
	{ 6, 0x1F, 0x1F, "Level6_1", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_1_WAVES, 14 } },
	/* [76] Ch6 Level6_2 */
	{ 6, 0x1F, 0x1F, "Level6_2", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_2_WAVES, 21 } },
	/* [77] Ch6 Level6_3 */
	{ 6, 0x1F, 0x1F, "Level6_3", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_3_WAVES, 14 } },
	/* [78] Ch6 Level6_4 */
	{ 6, 0x1F, 0x1F, "Level6_4", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_4_WAVES, 21 } },
	/* [79] Ch6 Level6_5 */
	{ 6, 0x1F, 0x1F, "Level6_5", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_5_WAVES, 21 } },
	/* [80] Ch6 Level6_6 */
	{ 6, 0x1F, 0x1F, "Level6_6", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_6_WAVES, 16 } },
	/* [81] Ch6 Level6_7 */
	{ 6, 0x1F, 0x1F, "Level6_7", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_7_WAVES, 21 } },
	/* [82] Ch6 Level6_8 */
	{ 6, 0x1F, 0x1F, "Level6_8", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_8_WAVES, 21 } },
	/* [83] Ch6 Level6_9 */
	{ 6, 0x1F, 0x1F, "Level6_9", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_9_WAVES, 28 } },
	/* [84] Ch6 Level6_10 */
	{ 6, 0x1F, 0x1F, "Level6_10", "RoofNight", "BrainiacManiac", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "", 1.0000f, 0.1000f, 0.1500f, 1.0000f, 10.0000f, 20.0000f,
	    L6_10_WAVES, 1 } },
	/* [85] Ch6 Level6_11 */
	{ 6, 0x1F, 0x1F, "Level6_11", "FrontlawnNightThreePart", "RoofNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_11_WAVES, 20 } },
	/* [86] Ch6 Level6_12 */
	{ 6, 0x1F, 0x1F, "Level6_12", "FrontlawnNightThreePart", "RoofNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 6.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_12_WAVES, 18 } },
	/* [87] Ch6 Level6_13 */
	{ 6, 0x1F, 0x1F, "Level6_13", "FrontlawnNightThreePart", "RoofNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 6.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_13_WAVES, 24 } },
	/* [88] Ch6 Level6_14 */
	{ 6, 0x1F, 0x1F, "Level6_14", "FrontlawnNightThreePart", "RoofNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_14_WAVES, 28 } },
	/* [89] Ch6 Level6_15 */
	{ 6, 0x1F, 0x1F, "Level6_15", "FrontlawnNightThreePart", "RoofNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L6_15_WAVES, 28 } },
	/* [90] Ch7 Level7_1 */
	{ 7, 0x1F, 0x1F, "Level7_1", "TreasureIslandFrontLawn", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_1_WAVES, 14 } },
	/* [91] Ch7 Level7_2 */
	{ 7, 0x1F, 0x1F, "Level7_2", "TreasureIslandFrontLawn", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_2_WAVES, 21 } },
	/* [92] Ch7 Level7_3 */
	{ 7, 0x1F, 0x1F, "Level7_3", "TreasureIslandFrontLawn", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_3_WAVES, 14 } },
	/* [93] Ch7 Level7_4 */
	{ 7, 0x1F, 0x1F, "Level7_4", "TreasureIslandFrontLawn", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_4_WAVES, 21 } },
	/* [94] Ch7 Level7_5 */
	{ 7, 0x1F, 0x1F, "Level7_5", "TreasureIslandFrontLawn", "UltimateBattle", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_5_WAVES, 21 } },
	/* [95] Ch7 Level7_6 */
	{ 7, 0x1F, 0x1F, "Level7_6", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 6.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_6_WAVES, 14 } },
	/* [96] Ch7 Level7_7 */
	{ 7, 0x1F, 0x1F, "Level7_7", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_7_WAVES, 21 } },
	/* [97] Ch7 Level7_8 */
	{ 7, 0x1F, 0x1F, "Level7_8", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_8_WAVES, 21 } },
	/* [98] Ch7 Level7_9 */
	{ 7, 0x1F, 0x1F, "Level7_9", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_9_WAVES, 28 } },
	/* [99] Ch7 Level7_10 */
	{ 7, 0x1F, 0x1F, "Level7_10", "TreasureIslandFrontLawnNight", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_10_WAVES, 28 } },
	/* [100] Ch7 Level7_11 */
	{ 7, 0x1F, 0x1F, "Level7_11", "TreasureIslandBackyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_11_WAVES, 14 } },
	/* [101] Ch7 Level7_12 */
	{ 7, 0x1F, 0x1F, "Level7_12", "TreasureIslandBackyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_12_WAVES, 21 } },
	/* [102] Ch7 Level7_13 */
	{ 7, 0x1F, 0x1F, "Level7_13", "TreasureIslandBackyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_13_WAVES, 28 } },
	/* [103] Ch7 Level7_14 */
	{ 7, 0x1F, 0x1F, "Level7_14", "TreasureIslandBackyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_14_WAVES, 28 } },
	/* [104] Ch7 Level7_15 */
	{ 7, 0x1F, 0x1F, "Level7_15", "TreasureIslandBackyard", "UltimateBattle", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_15_WAVES, 28 } },
	/* [105] Ch7 Level7_16 */
	{ 7, 0x1F, 0x1F, "Level7_16", "TreasureIslandBackyardNight", "BackyardNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_16_WAVES, 14 } },
	/* [106] Ch7 Level7_17 */
	{ 7, 0x1F, 0x1F, "Level7_17", "TreasureIslandBackyardNight", "BackyardNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_17_WAVES, 21 } },
	/* [107] Ch7 Level7_18 */
	{ 7, 0x1F, 0x1F, "Level7_18", "TreasureIslandBackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_18_WAVES, 21 } },
	/* [108] Ch7 Level7_19 */
	{ 7, 0x1F, 0x1F, "Level7_19", "TreasureIslandBackyardNight", "BackyardNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L7_19_WAVES, 28 } },
	/* [109] Ch7 Level7_20 */
	{ 7, 0x1F, 0x1F, "Level7_20", "TreasureIslandBackyardNight", "UltimateBattle", "GeneralPlant",
	  { 1, 2500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.1500f, 0.3000f, 20.0000f, 18.0000f, 25.0000f,
	    L7_20_WAVES, 24 } },
	/* [110] Ch8 Level8_1 */
	{ 8, 0x1F, 0x1F, "Level8_1", "UndeadVillageLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_1_WAVES, 14 } },
	/* [111] Ch8 Level8_2 */
	{ 8, 0x1F, 0x1F, "Level8_2", "UndeadVillageLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 5.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_2_WAVES, 15 } },
	/* [112] Ch8 Level8_3 */
	{ 8, 0x1F, 0x1F, "Level8_3", "UndeadVillageLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_3_WAVES, 20 } },
	/* [113] Ch8 Level8_4 */
	{ 8, 0x1F, 0x1F, "Level8_4", "UndeadVillageLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_4_WAVES, 21 } },
	/* [114] Ch8 Level8_5 */
	{ 8, 0x1F, 0x1F, "Level8_5", "UndeadVillageLawn", "Loonboon", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_5_WAVES, 21 } },
	/* [115] Ch8 Level8_6 */
	{ 8, 0x1F, 0x1F, "Level8_6", "UndeadVillageHalfLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_6_WAVES, 14 } },
	/* [116] Ch8 Level8_7 */
	{ 8, 0x1F, 0x1F, "Level8_7", "UndeadVillageHalfLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_7_WAVES, 21 } },
	/* [117] Ch8 Level8_8 */
	{ 8, 0x1F, 0x1F, "Level8_8", "UndeadVillageHalfLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_8_WAVES, 14 } },
	/* [118] Ch8 Level8_9 */
	{ 8, 0x1F, 0x1F, "Level8_9", "UndeadVillageHalfLawn", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_9_WAVES, 28 } },
	/* [119] Ch8 Level8_10 */
	{ 8, 0x1F, 0x1F, "Level8_10", "UndeadVillageHalfLawn", "UltimateBattle", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_10_WAVES, 21 } },
	/* [120] Ch8 Level8_11 */
	{ 8, 0x1F, 0x1F, "Level8_11", "UndeadVillageEmpty", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_11_WAVES, 14 } },
	/* [121] Ch8 Level8_12 */
	{ 8, 0x1F, 0x1F, "Level8_12", "UndeadVillageEmpty", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_12_WAVES, 21 } },
	/* [122] Ch8 Level8_13 */
	{ 8, 0x1F, 0x1F, "Level8_13", "UndeadVillageEmpty", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_13_WAVES, 21 } },
	/* [123] Ch8 Level8_14 */
	{ 8, 0x1F, 0x1F, "Level8_14", "UndeadVillageEmpty", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_14_WAVES, 28 } },
	/* [124] Ch8 Level8_15 */
	{ 8, 0x1F, 0x1F, "Level8_15", "UndeadVillageEmpty", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2000f, 20.0000f, 10.0000f, 20.0000f,
	    L8_15_WAVES, 21 } },
	/* [125] Ch8 Level8_16 */
	{ 8, 0x1F, 0x1F, "Level8_16", "UndeadVillageBroken", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_16_WAVES, 14 } },
	/* [126] Ch8 Level8_17 */
	{ 8, 0x1F, 0x1F, "Level8_17", "UndeadVillageBroken", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_17_WAVES, 14 } },
	/* [127] Ch8 Level8_18 */
	{ 8, 0x1F, 0x1F, "Level8_18", "UndeadVillageBroken", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    L8_18_WAVES, 21 } },
	/* [128] Ch8 Level8_19 */
	{ 8, 0x1F, 0x1F, "Level8_19", "UndeadVillageBroken", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_19_WAVES, 21 } },
	/* [129] Ch8 Level8_20 */
	{ 8, 0x1F, 0x1F, "Level8_20", "UndeadVillageBroken", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L8_20_WAVES, 28 } },
	/* [130] Ch9 Level9_1 */
	{ 9, 0x1F, 0x1F, "Level9_1", "Laboratory", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    L9_1_WAVES, 14 } },
	/* [131] Ch9 Level9_2 */
	{ 9, 0x1F, 0x1F, "Level9_2", "Laboratory", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    L9_2_WAVES, 21 } },
	/* [132] Ch9 Level9_3 */
	{ 9, 0x1F, 0x1F, "Level9_3", "Laboratory", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_3_WAVES, 14 } },
	/* [133] Ch9 Level9_4 */
	{ 9, 0x1F, 0x1F, "Level9_4", "Laboratory", "RoofNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_4_WAVES, 21 } },
	/* [134] Ch9 Level9_5 */
	{ 9, 0x1F, 0x1F, "Level9_5", "Laboratory", "Loonboon", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_5_WAVES, 21 } },
	/* [135] Ch9 Level9_6 */
	{ 9, 0x1F, 0x1F, "Level9_6", "LaboratoryAlert", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_6_WAVES, 14 } },
	/* [136] Ch9 Level9_7 */
	{ 9, 0x1F, 0x1F, "Level9_7", "LaboratoryAlert", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_7_WAVES, 21 } },
	/* [137] Ch9 Level9_8 */
	{ 9, 0x1F, 0x1F, "Level9_8", "LaboratoryAlert", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_8_WAVES, 21 } },
	/* [138] Ch9 Level9_9 */
	{ 9, 0x1F, 0x1F, "Level9_9", "LaboratoryAlert", "RoofNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_9_WAVES, 28 } },
	/* [139] Ch9 Level9_10 */
	{ 9, 0x1F, 0x1F, "Level9_10", "LaboratoryAlert", "BrainiacManiac", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_10_WAVES, 28 } },
	/* [140] Ch9 Level9_11 */
	{ 9, 0x1F, 0x1F, "Level9_11", "LaboratoryRuins", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    L9_11_WAVES, 14 } },
	/* [141] Ch9 Level9_12 */
	{ 9, 0x1F, 0x1F, "Level9_12", "LaboratoryRuins", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_12_WAVES, 21 } },
	/* [142] Ch9 Level9_13 */
	{ 9, 0x1F, 0x1F, "Level9_13", "LaboratoryRuins", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_13_WAVES, 21 } },
	/* [143] Ch9 Level9_14 */
	{ 9, 0x1F, 0x1F, "Level9_14", "LaboratoryRuins", "RoofNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_14_WAVES, 28 } },
	/* [144] Ch9 Level9_15 */
	{ 9, 0x1F, 0x1F, "Level9_15", "LaboratoryRuins", "Loonboon", "GeneralPlantNoLeaf",
	  { 1, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_15_WAVES, 21 } },
	/* [145] Ch9 Level9_16 */
	{ 9, 0x1F, 0x1F, "Level9_16", "LaboratoryAlertRuins", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_16_WAVES, 21 } },
	/* [146] Ch9 Level9_17 */
	{ 9, 0x1F, 0x1F, "Level9_17", "LaboratoryAlertRuins", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_17_WAVES, 28 } },
	/* [147] Ch9 Level9_18 */
	{ 9, 0x1F, 0x1F, "Level9_18", "LaboratoryAlertRuins", "RoofNight", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_18_WAVES, 28 } },
	/* [148] Ch9 Level9_19 */
	{ 9, 0x1F, 0x1F, "Level9_19", "LaboratoryAlertRuins", "RoofNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L9_19_WAVES, 35 } },
	/* [149] Ch9 Level9_20 */
	{ 9, 0x1F, 0x1F, "Level9_20", "LaboratoryAlertRuins", "BrainiacManiac", "GeneralPlant",
	  { 1, 200.0000f, 5.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.3000f, 0.3000f, 20.0000f, 15.0000f, 15.0000f,
	    L9_20_WAVES, 40 } },
	/* [150] Ch10 Level10_1 */
	{ 10, 0x1F, 0x1F, "Level10_1", "MagicGarden", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    L10_1_WAVES, 14 } },
	/* [151] Ch10 Level10_2 */
	{ 10, 0x1F, 0x1F, "Level10_2", "MagicGarden", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_2_WAVES, 21 } },
	/* [152] Ch10 Level10_3 */
	{ 10, 0x1F, 0x1F, "Level10_3", "MagicGarden", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_3_WAVES, 14 } },
	/* [153] Ch10 Level10_4 */
	{ 10, 0x1F, 0x1F, "Level10_4", "MagicGarden", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 6.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    L10_4_WAVES, 24 } },
	/* [154] Ch10 Level10_5 */
	{ 10, 0x1F, 0x1F, "Level10_5", "MagicGarden", "Loonboon", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_5_WAVES, 21 } },
	/* [155] Ch10 Level10_6 */
	{ 10, 0x1F, 0x1F, "Level10_6", "MagicGardenNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_6_WAVES, 14 } },
	/* [156] Ch10 Level10_7 */
	{ 10, 0x1F, 0x1F, "Level10_7", "MagicGardenNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_7_WAVES, 21 } },
	/* [157] Ch10 Level10_8 */
	{ 10, 0x1F, 0x1F, "Level10_8", "MagicGardenNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_8_WAVES, 21 } },
	/* [158] Ch10 Level10_9 */
	{ 10, 0x1F, 0x1F, "Level10_9", "MagicGardenNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_9_WAVES, 28 } },
	/* [159] Ch10 Level10_10 */
	{ 10, 0x1F, 0x1F, "Level10_10", "MagicGardenNight", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_10_WAVES, 21 } },
	/* [160] Ch10 Level10_11 */
	{ 10, 0x1F, 0x1F, "Level10_11", "MagicPool", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    L10_11_WAVES, 14 } },
	/* [161] Ch10 Level10_12 */
	{ 10, 0x1F, 0x1F, "Level10_12", "MagicPool", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_12_WAVES, 21 } },
	/* [162] Ch10 Level10_13 */
	{ 10, 0x1F, 0x1F, "Level10_13", "MagicPool", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_13_WAVES, 14 } },
	/* [163] Ch10 Level10_14 */
	{ 10, 0x1F, 0x1F, "Level10_14", "MagicPool", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    L10_14_WAVES, 28 } },
	/* [164] Ch10 Level10_15 */
	{ 10, 0x1F, 0x1F, "Level10_15", "MagicPoolNight", "Loonboon", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    L10_15_WAVES, 21 } },
	/* [165] Ch10 Level10_16 */
	{ 10, 0x1F, 0x1F, "Level10_16", "MagicPoolNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_16_WAVES, 21 } },
	/* [166] Ch10 Level10_17 */
	{ 10, 0x1F, 0x1F, "Level10_17", "MagicPoolNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_17_WAVES, 21 } },
	/* [167] Ch10 Level10_18 */
	{ 10, 0x1F, 0x1F, "Level10_18", "MagicPoolNight", "BackyardNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_18_WAVES, 21 } },
	/* [168] Ch10 Level10_19 */
	{ 10, 0x1F, 0x1F, "Level10_19", "MagicPoolNight", "BackyardNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_19_WAVES, 28 } },
	/* [169] Ch10 Level10_20 */
	{ 10, 0x1F, 0x1F, "Level10_20", "MagicPoolNight", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    L10_20_WAVES, 21 } },
};

#define TD_LEVEL_TABLE_COUNT ((int)(sizeof(TD_LEVEL_TABLE)/sizeof(TD_LEVEL_TABLE[0])))

static const TowerDefenseChapterIndex TD_CHAPTER_INDEX[] = {
	{ 1, 0, 15 },
	{ 2, 15, 15 },
	{ 3, 30, 15 },
	{ 4, 45, 15 },
	{ 5, 60, 15 },
	{ 6, 75, 15 },
	{ 7, 90, 20 },
	{ 8, 110, 20 },
	{ 9, 130, 20 },
	{ 10, 150, 20 },
};
#define TD_CHAPTER_COUNT ((int)(sizeof(TD_CHAPTER_INDEX)/sizeof(TD_CHAPTER_INDEX[0])))

#endif /* TD_LEVELS_DATA_H */
