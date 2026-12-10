/* 自动生成，勿手改 —— 由 tools/gen_minigame_levels.py 从 pck 小游戏关卡 json 生成
 * 顺序 = MODE_LEVELS_TAB0，UI index 可直接传给 app_enter_minigame()。
 * 类型自带 Minigame* 前缀，不依赖 td_challenge_levels.h。
 * 小游戏页全部 58 关，顺序 = MODE_LEVELS_TAB0（按 pck 文件名自然排序）。
 * 数据源格式：旧格式顶层字段 54 关 + 新格式 Feature[] 4 关。
 * 统计：1361 波 / 方法 {"Choose": 33, "Conveyor": 19, "Preset": 3, "Rain": 3} / 动态池展开 0 波 / 空波补默认 0 /
 *        僵尸卡 0 张 / 僵尸卡池 0 项 / 占格障碍预置 2 个 / 降级 0 关。
 *        动态池 40 波 / 事件出怪 194 波 / 墓碑事件 38 条 / 其他事件 2 条。
 *        注：v132 起由 tools/gen_wave_events.py 单独编表并在运行时执行，不再是降级项。
 * 辅助数组去重：合并 486 个内容相同的只读数组（省 rodata，语义不变）。
 * 只写 td_minigame_levels.h + td_minigame_special.h，不产生中间文件。
 */
#ifndef TD_MINIGAME_LEVELS_H
#define TD_MINIGAME_LEVELS_H
#include "td_level.h"
#include "td_preplant.h"
#include "td_grave_events.h"

/* 卡组：Preset 是整副固定卡；Choose 的 Value 是必选(locked)卡；
 * Conveyor / Rain 的卡池见 td_minigame_special.h，这里 cards 可为空。 */
typedef struct {
    const char *level;
    const char *method;
    const char *const *cards;
    int count;
} MinigameDeck;

/* 首次通关奖励（pck Reward.RewardFirst）：Coin=金币 / Packet=解锁植物卡 */
typedef struct {
    const char *level;
    const char *type;
    int coin;
    const char *plant;
} MinigameReward;

/* ---- [0] 植物僵尸 1 | MiniGames_Level1_1 | Choose | Frontlawn | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L000_W1[] = { { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W6[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W7[] = { { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W8[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W9[] = { { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W10[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W11[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalPeaShooter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W12[] = { { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W13[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L000_W14[] = { { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalPeaShooter", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L000_WAVES[] = {
	{ MG_L000_W1, 1, 0 },
	{ MG_L000_W1, 1, 0 },
	{ MG_L000_W3, 1, 0 },
	{ MG_L000_W4, 2, 0 },
	{ MG_L000_W5, 2, 0 },
	{ MG_L000_W6, 2, 0 },
	{ MG_L000_W7, 5, 0 },
	{ MG_L000_W8, 5, 0 },
	{ MG_L000_W9, 5, 0 },
	{ MG_L000_W10, 6, 0 },
	{ MG_L000_W11, 4, 0 },
	{ MG_L000_W12, 7, 0 },
	{ MG_L000_W13, 5, 0 },
	{ MG_L000_W14, 6, 0 },
};
static const char *const MG_L000_CARDS[] = { "" };

/* ---- [1] 植物僵尸 2 | MiniGames_Level1_2 | Choose | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L001_W3[] = { { "ZombieImpPuffShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W4[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpPuffShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W5[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpSunShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W6[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W7[] = { { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W8[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W9[] = { { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W10[] = { { "ZombieNormalSnowPea", -1, 1 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W11[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieImpSunShroom", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W12[] = { { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W13[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W14[] = { { "ZombieNormalSnowPea", -1, 1 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W15[] = { { "ZombieImpSunShroom", -1, 3 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W16[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W17[] = { { "ZombieNormalSnowPea", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W18[] = { { "ZombieImpSunShroom", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W19[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W20[] = { { "ZombieNormalSnowPea", -1, 2 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieImpPuffShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L001_W21[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieImpPuffShroom", -1, 6 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L001_WAVES[] = {
	{ MG_L000_W1, 1, 0 },
	{ MG_L000_W1, 1, 0 },
	{ MG_L001_W3, 1, 0 },
	{ MG_L001_W4, 2, 0 },
	{ MG_L001_W5, 2, 0 },
	{ MG_L001_W6, 2, 0 },
	{ MG_L001_W7, 4, 0 },
	{ MG_L001_W8, 4, 0 },
	{ MG_L001_W9, 4, 0 },
	{ MG_L001_W10, 4, 0 },
	{ MG_L001_W11, 4, 0 },
	{ MG_L001_W12, 5, 0 },
	{ MG_L001_W13, 5, 0 },
	{ MG_L001_W14, 6, 0 },
	{ MG_L001_W15, 5, 0 },
	{ MG_L001_W16, 4, 0 },
	{ MG_L001_W17, 5, 0 },
	{ MG_L001_W18, 5, 0 },
	{ MG_L001_W19, 6, 0 },
	{ MG_L001_W20, 4, 0 },
	{ MG_L001_W21, 6, 0 },
};

/* ---- [2] 植物僵尸 3 | MiniGames_Level1_3 | Choose | Backyard | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L002_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W3[] = { { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W4[] = { { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W6[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W7[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W8[] = { { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalFirenut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W9[] = { { "ZombieSnorkleTanglekelp", -1, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W10[] = { { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W11[] = { { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W12[] = { { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieSnorkleTanglekelp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W13[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalFirenut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W14[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W15[] = { { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalFirenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W16[] = { { "ZombieSnorkleTanglekelp", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W17[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W18[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 3 }, { "ZombieNormalPeaShooter", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W19[] = { { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalSquash", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W20[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L002_W21[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 3 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L002_WAVES[] = {
	{ MG_L002_W1, 1, 0 },
	{ MG_L002_W2, 2, 0 },
	{ MG_L002_W3, 2, 0 },
	{ MG_L002_W4, 2, 0 },
	{ MG_L002_W5, 4, 0 },
	{ MG_L002_W6, 2, 0 },
	{ MG_L002_W7, 4, 0 },
	{ MG_L002_W8, 4, 0 },
	{ MG_L002_W9, 3, 0 },
	{ MG_L002_W10, 4, 0 },
	{ MG_L002_W11, 5, 0 },
	{ MG_L002_W12, 4, 0 },
	{ MG_L002_W13, 4, 0 },
	{ MG_L002_W14, 5, 0 },
	{ MG_L002_W15, 4, 0 },
	{ MG_L002_W16, 6, 0 },
	{ MG_L002_W17, 4, 0 },
	{ MG_L002_W18, 4, 0 },
	{ MG_L002_W19, 4, 0 },
	{ MG_L002_W20, 4, 0 },
	{ MG_L002_W21, 7, 0 },
};

/* ---- [3] 植物僵尸 4 | MiniGames_Level1_4 | Choose | BackyardNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L003_W1[] = { { "ZombieImpPuffShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W2[] = { { "ZombieImpPuffShroom", -1, 1 }, { "ZombieImpSeaShroom", 3, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W4[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSeaShroom", 4, 1 }, { "ZombieImpPuffShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W5[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpPuffShroom", -1, 1 }, { "ZombieImpSunShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W6[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSeaShroom", 4, 1 }, { "ZombieImpSeaShroom", 3, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W7[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSeaShroom", 4, 2 }, { "ZombieImpSeaShroom", 3, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W8[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSeaShroom", 3, 1 }, { "ZombieImpSeaShroom", 4, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W9[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSeaShroom", 3, 1 }, { "ZombieImpSunShroom", 4, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieImpSunShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W10[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSeaShroom", 3, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpSeaShroom", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W11[] = { { "ZombieImpSeaShroom", 3, 1 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W12[] = { { "ZombieImpSeaShroom", 3, 1 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpSeaShroom", 4, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W13[] = { { "ZombieImpSeaShroom", 3, 1 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieImpSeaShroom", 4, 1 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W14[] = { { "ZombieImpSeaShroom", 3, 2 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieImpSeaShroom", 4, 2 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W15[] = { { "ZombieImpSeaShroom", 3, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieImpSeaShroom", 4, 2 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W16[] = { { "ZombieImpSeaShroom", 3, 2 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieImpSeaShroom", 4, 2 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieImpSunShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W17[] = { { "ZombieImpSeaShroom", 3, 2 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieImpSeaShroom", 4, 1 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W18[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieImpSeaShroom", 3, 2 }, { "ZombieImpSeaShroom", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W19[] = { { "ZombieImpSeaShroom", 3, 2 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieImpSeaShroom", 4, 2 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieImpSunShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W20[] = { { "ZombieImpSeaShroom", 3, 2 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieImpSeaShroom", 4, 2 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W21[] = { { "ZombieImpSeaShroom", 3, 3 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieImpSeaShroom", 4, 2 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalIcenut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieImpSunShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W22[] = { { "ZombieImpSeaShroom", 3, 2 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieImpSeaShroom", 4, 3 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W23[] = { { "ZombieImpSeaShroom", 3, 3 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieImpSeaShroom", 4, 3 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalIcenut", -1, 2 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W24[] = { { "ZombieImpSeaShroom", 3, 3 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieImpSeaShroom", 4, 3 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalIcenut", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W25[] = { { "ZombieImpSeaShroom", 3, 3 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieImpSeaShroom", 4, 3 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalIcenut", -1, 2 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W26[] = { { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSeaShroom", 3, 3 }, { "ZombieImpSeaShroom", 4, 2 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalIcenut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W27[] = { { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSeaShroom", 3, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalIcenut", -1, 2 }, { "ZombieImpSeaShroom", 4, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L003_W28[] = { { "ZombieImpSeaShroom", 3, 4 }, { "ZombieImpPuffShroom", -1, 6 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieNormalPeaShooter", -1, 4 }, { "ZombieNormalIcenut", -1, 3 }, { "ZombieImpSeaShroom", 4, 3 }, { "ZombieImpSunShroom", -1, 6 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L003_WAVES[] = {
	{ MG_L003_W1, 1, 0 },
	{ MG_L003_W2, 2, 0 },
	{ MG_L001_W6, 2, 0 },
	{ MG_L003_W4, 3, 0 },
	{ MG_L003_W5, 3, 0 },
	{ MG_L003_W6, 4, 0 },
	{ MG_L003_W7, 5, 0 },
	{ MG_L003_W8, 4, 0 },
	{ MG_L003_W9, 5, 0 },
	{ MG_L003_W10, 5, 0 },
	{ MG_L003_W11, 5, 0 },
	{ MG_L003_W12, 5, 0 },
	{ MG_L003_W13, 7, 0 },
	{ MG_L003_W14, 7, 0 },
	{ MG_L003_W15, 7, 0 },
	{ MG_L003_W16, 7, 0 },
	{ MG_L003_W17, 6, 0 },
	{ MG_L003_W18, 6, 0 },
	{ MG_L003_W19, 8, 0 },
	{ MG_L003_W20, 7, 0 },
	{ MG_L003_W21, 8, 0 },
	{ MG_L003_W22, 8, 0 },
	{ MG_L003_W23, 8, 0 },
	{ MG_L003_W24, 8, 0 },
	{ MG_L003_W25, 9, 0 },
	{ MG_L003_W26, 9, 0 },
	{ MG_L003_W27, 9, 0 },
	{ MG_L003_W28, 9, 0 },
};

/* ---- [4] 植物僵尸 5 | MiniGames_Level1_5 | Choose | Roof | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L004_W1[] = { { "ZombieNormalCabbagepult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W2[] = { { "ZombieNormalCabbagepult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W3[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalCornpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W4[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalCornpult", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W5[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W6[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W7[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W8[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W9[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W10[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W11[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W12[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W13[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W14[] = { { "ZombieNormalCabbagepult", -1, 2 }, { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W15[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W16[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W17[] = { { "ZombieNormalCabbagepult", -1, 4 }, { "ZombieNormalCornpult", -1, 4 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W18[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalSquash", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W19[] = { { "ZombieNormalCabbagepult", -1, 3 }, { "ZombieNormalCornpult", -1, 4 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalSquash", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W20[] = { { "ZombieNormalCabbagepult", -1, 4 }, { "ZombieNormalCornpult", -1, 4 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalSquash", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L004_W21[] = { { "ZombieNormalCabbagepult", -1, 4 }, { "ZombieNormalCornpult", -1, 4 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalJalapeno", -1, 3 }, { "ZombieNormalSquash", -1, 3 } };
static const TowerDefenseLevelWaveConfig MG_L004_WAVES[] = {
	{ MG_L004_W1, 1, 0 },
	{ MG_L004_W2, 1, 0 },
	{ MG_L004_W3, 2, 0 },
	{ MG_L004_W4, 4, 0 },
	{ MG_L004_W5, 4, 0 },
	{ MG_L004_W6, 6, 0 },
	{ MG_L004_W7, 6, 0 },
	{ MG_L004_W8, 7, 0 },
	{ MG_L004_W9, 7, 0 },
	{ MG_L004_W10, 7, 0 },
	{ MG_L004_W11, 6, 0 },
	{ MG_L004_W12, 7, 0 },
	{ MG_L004_W13, 7, 0 },
	{ MG_L004_W14, 7, 0 },
	{ MG_L004_W15, 7, 0 },
	{ MG_L004_W16, 7, 0 },
	{ MG_L004_W17, 7, 0 },
	{ MG_L004_W18, 7, 0 },
	{ MG_L004_W19, 7, 0 },
	{ MG_L004_W20, 7, 0 },
	{ MG_L004_W21, 7, 0 },
};

/* ---- [5] 植物僵尸 6 | MiniGames_Level1_6 | Choose | RoofNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L005_W2[] = { { "ZombieImpPuffShroom", -1, 1 }, { "ZombieImpSunShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W3[] = { { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W4[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W5[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalMelonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W6[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieNormalMelonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W7[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalIcenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W8[] = { { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalMelonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W9[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W10[] = { { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W11[] = { { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 4 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFootballBlackFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W12[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 5 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormalIcenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W13[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 5 }, { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W14[] = { { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpPuffShroom", -1, 5 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W15[] = { { "ZombieImpSunpult", -1, 2 }, { "ZombieImpPuffShroom", -1, 6 }, { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W16[] = { { "ZombieImpSunpult", -1, 2 }, { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieImpPuffShroom", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W17[] = { { "ZombieImpSunpult", -1, 2 }, { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieImpPuffShroom", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W18[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieImpPuffShroom", -1, 6 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W19[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieImpPuffShroom", -1, 6 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W20[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieImpPuffShroom", -1, 6 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W21[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieImpPuffShroom", -1, 7 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W22[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieImpPuffShroom", -1, 7 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieImpSunpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W23[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieImpPuffShroom", -1, 8 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W24[] = { { "ZombieNormalMelonpult", -1, 5 }, { "ZombieNormalIcenut", -1, 1 }, { "ZombieImpPuffShroom", -1, 9 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W25[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieImpPuffShroom", -1, 10 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalIcenut", -1, 2 }, { "ZombieImpSunpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W26[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieImpPuffShroom", -1, 11 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieNormalIcenut", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W27[] = { { "ZombieNormalMelonpult", -1, 4 }, { "ZombieImpPuffShroom", -1, 10 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalIcenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L005_W28[] = { { "ZombieNormalMelonpult", -1, 5 }, { "ZombieImpPuffShroom", -1, 15 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieFootballBlackFumeShroom", -1, 2 }, { "ZombieNormalIcenut", -1, 2 }, { "ZombieFootballFumeShroom", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L005_WAVES[] = {
	{ MG_L001_W3, 1, 0 },
	{ MG_L005_W2, 2, 0 },
	{ MG_L005_W3, 2, 0 },
	{ MG_L005_W4, 3, 0 },
	{ MG_L005_W5, 4, 0 },
	{ MG_L005_W6, 4, 0 },
	{ MG_L005_W7, 5, 0 },
	{ MG_L005_W8, 4, 0 },
	{ MG_L005_W9, 5, 0 },
	{ MG_L005_W10, 4, 0 },
	{ MG_L005_W11, 5, 0 },
	{ MG_L005_W12, 6, 0 },
	{ MG_L005_W13, 5, 0 },
	{ MG_L005_W14, 7, 0 },
	{ MG_L005_W15, 4, 0 },
	{ MG_L005_W16, 5, 0 },
	{ MG_L005_W17, 5, 0 },
	{ MG_L005_W18, 5, 0 },
	{ MG_L005_W19, 5, 0 },
	{ MG_L005_W20, 4, 0 },
	{ MG_L005_W21, 7, 0 },
	{ MG_L005_W22, 6, 0 },
	{ MG_L005_W23, 6, 0 },
	{ MG_L005_W24, 6, 0 },
	{ MG_L005_W25, 5, 0 },
	{ MG_L005_W26, 5, 0 },
	{ MG_L005_W27, 6, 0 },
	{ MG_L005_W28, 7, 0 },
};

/* ---- [6] 植物僵尸 7 | MiniGames_Level1_7 | Choose | FrontlawnNightBig | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L006_W1[] = { { "ZombieNormal", -1, 0 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W3[] = { { "ZombieNormalMelonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W4[] = { { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W6[] = { { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W7[] = { { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W8[] = { { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W9[] = { { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W10[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W11[] = { { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W12[] = { { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W13[] = { { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W14[] = { { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W15[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W16[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W17[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W18[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalJalapeno", -1, 3 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalCobCannon", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W19[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalDoomShroom", -1, 3 }, { "ZombieNormalCobCannon", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W20[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieNormalJalapeno", -1, 3 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalCobCannon", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L006_W21[] = { { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalJalapeno", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalCobCannon", -1, 5 } };
static const TowerDefenseLevelWaveConfig MG_L006_WAVES[] = {
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W3, 1, 0 },
	{ MG_L006_W4, 2, 0 },
	{ MG_L006_W4, 2, 0 },
	{ MG_L006_W6, 3, 0 },
	{ MG_L006_W7, 3, 0 },
	{ MG_L006_W8, 4, 0 },
	{ MG_L006_W9, 4, 0 },
	{ MG_L006_W10, 6, 0 },
	{ MG_L006_W11, 6, 0 },
	{ MG_L006_W12, 6, 0 },
	{ MG_L006_W13, 8, 0 },
	{ MG_L006_W14, 10, 0 },
	{ MG_L006_W15, 8, 0 },
	{ MG_L006_W16, 9, 0 },
	{ MG_L006_W17, 9, 0 },
	{ MG_L006_W18, 11, 0 },
	{ MG_L006_W19, 11, 0 },
	{ MG_L006_W20, 11, 0 },
	{ MG_L006_W21, 11, 0 },
};

/* ---- [7] 植物僵尸 8 | MiniGames_Level1_8 | Choose | Vampire | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L007_W1[] = { { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W3[] = { { "ZombieFootballGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W4[] = { { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W5[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W6[] = { { "ZombieFootballBlackGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W7[] = { { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W8[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W9[] = { { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W10[] = { { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W11[] = { { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W12[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W13[] = { { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W14[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W15[] = { { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieGargantuarGloompult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W16[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W17[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W18[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W19[] = { { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieGargantuarGloompult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W20[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W21[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 }, { "ZombieGargantuarGloompult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W22[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 2 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W23[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieGargantuarGloompult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W24[] = { { "ZombieFootballGloomShroom", -1, 2 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieGargantuarGloompult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W25[] = { { "ZombieFootballGloomShroom", -1, 2 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W26[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballGloomShroom", -1, 2 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieFootballBlackFumeShroom", -1, 2 }, { "ZombieGargantuarGloompult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W27[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieFootballGloomShroom", -1, 2 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieGargantuarGloompult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L007_W28[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieFootballGloomShroom", -1, 2 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 2 }, { "ZombieNormalCobCannon", -1, 1 }, { "ZombieGargantuarGloompult", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L007_WAVES[] = {
	{ MG_L007_W1, 1, 0 },
	{ MG_L007_W1, 1, 0 },
	{ MG_L007_W3, 1, 0 },
	{ MG_L007_W4, 1, 0 },
	{ MG_L007_W5, 2, 0 },
	{ MG_L007_W6, 1, 0 },
	{ MG_L007_W7, 2, 0 },
	{ MG_L007_W8, 2, 0 },
	{ MG_L007_W9, 2, 0 },
	{ MG_L007_W10, 2, 0 },
	{ MG_L007_W11, 2, 0 },
	{ MG_L007_W12, 3, 0 },
	{ MG_L007_W13, 3, 0 },
	{ MG_L007_W14, 4, 0 },
	{ MG_L007_W15, 3, 0 },
	{ MG_L007_W16, 4, 0 },
	{ MG_L007_W17, 4, 0 },
	{ MG_L007_W18, 4, 0 },
	{ MG_L007_W19, 5, 0 },
	{ MG_L007_W20, 4, 0 },
	{ MG_L007_W21, 8, 0 },
	{ MG_L007_W22, 6, 0 },
	{ MG_L007_W23, 6, 0 },
	{ MG_L007_W24, 6, 0 },
	{ MG_L007_W25, 6, 0 },
	{ MG_L007_W26, 5, 0 },
	{ MG_L007_W27, 7, 0 },
	{ MG_L007_W28, 8, 0 },
};

/* ---- [8] 植物僵尸 9 | MiniGames_Level1_9 | Choose | TreasureIslandBackyard | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L008_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalChomper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalChomper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W6[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W7[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W8[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W9[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W10[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W11[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W12[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W13[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W14[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W15[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W16[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W17[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 4 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W18[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W19[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W20[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W21[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W22[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W23[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalChomper", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieDiggerPotatoMine", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W24[] = { { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalChomper", -1, 4 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieDiggerGatlingPea", -1, 3 }, { "ZombieDiggerPotatoMine", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W25[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalChomper", -1, 4 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 2 }, { "ZombieDiggerPotatoMine", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalCobCannon", -1, 1 }, { "ZombieNormalGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W26[] = { { "ZombieNormalPeaShooterSingle", -1, 6 }, { "ZombieNormalChomper", -1, 4 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieDiggerGatlingPea", -1, 3 }, { "ZombieDiggerPotatoMine", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W27[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalChomper", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieDiggerGatlingPea", -1, 3 }, { "ZombieDiggerPotatoMine", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalCobCannon", -1, 1 }, { "ZombieNormalGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L008_W28[] = { { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalChomper", -1, 5 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieNormalTallnut", -1, 4 }, { "ZombieDiggerGatlingPea", -1, 3 }, { "ZombieDiggerPotatoMine", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 5 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L008_WAVES[] = {
	{ MG_L008_W1, 1, 0 },
	{ MG_L008_W2, 2, 0 },
	{ MG_L008_W3, 2, 0 },
	{ MG_L008_W4, 3, 0 },
	{ MG_L008_W5, 3, 0 },
	{ MG_L008_W6, 4, 0 },
	{ MG_L008_W7, 5, 0 },
	{ MG_L008_W8, 5, 0 },
	{ MG_L008_W9, 7, 0 },
	{ MG_L008_W10, 7, 0 },
	{ MG_L008_W11, 8, 0 },
	{ MG_L008_W12, 6, 0 },
	{ MG_L008_W13, 8, 0 },
	{ MG_L008_W14, 10, 0 },
	{ MG_L008_W15, 9, 0 },
	{ MG_L008_W16, 9, 0 },
	{ MG_L008_W17, 10, 0 },
	{ MG_L008_W18, 10, 0 },
	{ MG_L008_W19, 12, 0 },
	{ MG_L008_W20, 11, 0 },
	{ MG_L008_W21, 12, 0 },
	{ MG_L008_W22, 11, 0 },
	{ MG_L008_W23, 11, 0 },
	{ MG_L008_W24, 11, 0 },
	{ MG_L008_W25, 13, 0 },
	{ MG_L008_W26, 12, 0 },
	{ MG_L008_W27, 13, 0 },
	{ MG_L008_W28, 12, 0 },
};

/* ---- [9] 植物僵尸 10 | MiniGames_Level1_10 | Choose | UndeadVillageHalfLawn | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L009_W3[] = { { "ZombieImpPuffShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W4[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W5[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpHypnoShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W6[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpHypnoShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W7[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieImpHypnoShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W8[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieImpHypnoShroom", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W9[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieImpHypnoShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W10[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieImpHypnoShroom", -1, 3 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W11[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieImpHypnoShroom", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W12[] = { { "ZombieImpPuffShroom", -1, 5 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W13[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballBlackGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W14[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 4 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W15[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W16[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W17[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 3 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W18[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieZamboniIceShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W19[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 2 }, { "ZombieImpHypnoShroom", -1, 2 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W20[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W21[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 4 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieZamboniIceShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W22[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W23[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 1 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieZamboniIceShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W24[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 3 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 4 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 2 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W25[] = { { "ZombieImpPuffShroom", -1, 3 }, { "ZombieImpSunShroom", -1, 4 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 5 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieZamboniIceShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W26[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 4 }, { "ZombieImpSunpult", -1, 3 }, { "ZombieImpHypnoShroom", -1, 3 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W27[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 4 }, { "ZombieImpSunpult", -1, 4 }, { "ZombieImpHypnoShroom", -1, 5 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 2 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L009_W28[] = { { "ZombieImpPuffShroom", -1, 4 }, { "ZombieImpSunShroom", -1, 5 }, { "ZombieImpSunpult", -1, 4 }, { "ZombieImpHypnoShroom", -1, 5 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieFootballBlackGloomShroom", -1, 3 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieGargantuarWallnutZ", -1, 2 }, { "ZombieZamboniIceShroom", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L009_WAVES[] = {
	{ MG_L001_W3, 1, 0 },
	{ MG_L001_W3, 1, 0 },
	{ MG_L009_W3, 1, 0 },
	{ MG_L009_W4, 2, 0 },
	{ MG_L009_W5, 3, 0 },
	{ MG_L009_W6, 3, 0 },
	{ MG_L009_W7, 4, 0 },
	{ MG_L009_W8, 5, 0 },
	{ MG_L009_W9, 4, 0 },
	{ MG_L009_W10, 5, 0 },
	{ MG_L009_W11, 5, 0 },
	{ MG_L009_W12, 4, 0 },
	{ MG_L009_W13, 5, 0 },
	{ MG_L009_W14, 6, 0 },
	{ MG_L009_W15, 6, 0 },
	{ MG_L009_W16, 6, 0 },
	{ MG_L009_W17, 7, 0 },
	{ MG_L009_W18, 6, 0 },
	{ MG_L009_W19, 6, 0 },
	{ MG_L009_W20, 7, 0 },
	{ MG_L009_W21, 8, 0 },
	{ MG_L009_W22, 7, 0 },
	{ MG_L009_W23, 8, 0 },
	{ MG_L009_W24, 7, 0 },
	{ MG_L009_W25, 8, 0 },
	{ MG_L009_W26, 7, 0 },
	{ MG_L009_W27, 7, 0 },
	{ MG_L009_W28, 9, 0 },
};

/* ---- [10] 坚果保龄球 1 | MiniGames_Level2_1 | Conveyor | Frontlawn | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L010_W1[] = { { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W2[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W4[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W5[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W7[] = { { "ZombieNormal", -1, 6 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W9[] = { { "ZombieNormal", -1, 6 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W10[] = { { "ZombieNormal", -1, 6 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W11[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W12[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W13[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L010_W14[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelWaveConfig MG_L010_WAVES[] = {
	{ MG_L010_W1, 1, 0 },
	{ MG_L010_W2, 2, 0 },
	{ MG_L010_W3, 3, 0 },
	{ MG_L010_W4, 3, 0 },
	{ MG_L010_W5, 4, 0 },
	{ MG_L010_W6, 3, 0 },
	{ MG_L010_W7, 4, 0 },
	{ MG_L010_W8, 3, 0 },
	{ MG_L010_W9, 4, 0 },
	{ MG_L010_W10, 5, 0 },
	{ MG_L010_W11, 5, 0 },
	{ MG_L010_W12, 6, 0 },
	{ MG_L010_W13, 5, 0 },
	{ MG_L010_W14, 7, 0 },
};

/* ---- [11] 坚果保龄球 2 | MiniGames_Level2_2 | Conveyor | FrontlawnNightDeep | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L011_W1[] = { { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W2[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W3[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W5[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W7[] = { { "ZombieShadow", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W9[] = { { "ZombieShadow", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W11[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W12[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W13[] = { { "ZombieShadow", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W14[] = { { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W15[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W16[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W17[] = { { "ZombieShadow", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W18[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W19[] = { { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W20[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L011_W21[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelWaveConfig MG_L011_WAVES[] = {
	{ MG_L011_W1, 1, 0 },
	{ MG_L011_W2, 2, 0 },
	{ MG_L011_W3, 2, 0 },
	{ MG_L011_W4, 3, 0 },
	{ MG_L011_W5, 3, 0 },
	{ MG_L011_W6, 3, 0 },
	{ MG_L011_W7, 4, 0 },
	{ MG_L011_W8, 4, 0 },
	{ MG_L011_W9, 5, 0 },
	{ MG_L011_W10, 5, 0 },
	{ MG_L011_W11, 5, 0 },
	{ MG_L011_W12, 5, 0 },
	{ MG_L011_W13, 5, 0 },
	{ MG_L011_W14, 5, 0 },
	{ MG_L011_W15, 7, 0 },
	{ MG_L011_W16, 5, 0 },
	{ MG_L011_W17, 6, 0 },
	{ MG_L011_W18, 6, 0 },
	{ MG_L011_W19, 6, 0 },
	{ MG_L011_W20, 6, 0 },
	{ MG_L011_W21, 7, 0 },
};

/* ---- [12] 坚果保龄球 3 | MiniGames_Level2_3 | Conveyor | FrontlawnBig | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L012_W2[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W3[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieYetiFootball", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W22[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W24[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W25[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W26[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W27[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieYetiFootball", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L012_W28[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L012_WAVES[] = {
	{ MG_L011_W1, 1, 0 },
	{ MG_L012_W2, 2, 0 },
	{ MG_L012_W3, 2, 0 },
	{ MG_L012_W4, 4, 0 },
	{ MG_L012_W5, 5, 0 },
	{ MG_L012_W6, 7, 0 },
	{ MG_L012_W7, 7, 0 },
	{ MG_L012_W8, 6, 0 },
	{ MG_L012_W9, 7, 0 },
	{ MG_L012_W10, 8, 0 },
	{ MG_L012_W11, 9, 0 },
	{ MG_L012_W12, 11, 0 },
	{ MG_L012_W13, 10, 0 },
	{ MG_L012_W14, 12, 0 },
	{ MG_L012_W15, 11, 0 },
	{ MG_L012_W16, 12, 0 },
	{ MG_L012_W17, 12, 0 },
	{ MG_L012_W18, 11, 0 },
	{ MG_L012_W19, 11, 0 },
	{ MG_L012_W20, 12, 0 },
	{ MG_L012_W21, 13, 0 },
	{ MG_L012_W22, 12, 0 },
	{ MG_L012_W23, 11, 0 },
	{ MG_L012_W24, 13, 0 },
	{ MG_L012_W25, 12, 0 },
	{ MG_L012_W26, 13, 0 },
	{ MG_L012_W27, 13, 0 },
	{ MG_L012_W28, 13, 0 },
};

/* ---- [13] 老虎机 1 | MiniGames_Level3_1 | Choose | Frontlawn | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L013_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W23[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W24[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W25[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W26[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W27[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L013_W28[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L013_WAVES[] = {
	{ MG_L013_W1, 1, 0 },
	{ MG_L013_W2, 2, 0 },
	{ MG_L013_W3, 2, 0 },
	{ MG_L013_W4, 2, 0 },
	{ MG_L013_W5, 2, 0 },
	{ MG_L013_W6, 3, 0 },
	{ MG_L013_W7, 3, 0 },
	{ MG_L013_W8, 3, 0 },
	{ MG_L013_W7, 3, 0 },
	{ MG_L013_W10, 3, 0 },
	{ MG_L013_W7, 3, 0 },
	{ MG_L013_W10, 3, 0 },
	{ MG_L013_W7, 3, 0 },
	{ MG_L013_W14, 4, 0 },
	{ MG_L013_W10, 3, 0 },
	{ MG_L013_W7, 3, 0 },
	{ MG_L013_W17, 3, 0 },
	{ MG_L013_W18, 4, 0 },
	{ MG_L013_W19, 3, 0 },
	{ MG_L013_W17, 3, 0 },
	{ MG_L013_W21, 4, 0 },
	{ MG_L013_W14, 4, 0 },
	{ MG_L013_W23, 3, 0 },
	{ MG_L013_W24, 3, 0 },
	{ MG_L013_W25, 4, 0 },
	{ MG_L013_W26, 4, 0 },
	{ MG_L013_W27, 4, 0 },
	{ MG_L013_W28, 4, 0 },
};

/* ---- [14] 老虎机 2 | MiniGames_Level3_2 | Choose | FrontlawnNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L014_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W22[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W23[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W26[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W27[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L014_W28[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelWaveConfig MG_L014_WAVES[] = {
	{ MG_L013_W1, 1, 0 },
	{ MG_L013_W2, 2, 0 },
	{ MG_L014_W3, 3, 0 },
	{ MG_L014_W4, 3, 0 },
	{ MG_L014_W5, 3, 0 },
	{ MG_L014_W6, 4, 0 },
	{ MG_L014_W7, 4, 0 },
	{ MG_L013_W8, 3, 0 },
	{ MG_L014_W7, 4, 0 },
	{ MG_L014_W10, 4, 0 },
	{ MG_L014_W11, 4, 0 },
	{ MG_L014_W10, 4, 0 },
	{ MG_L014_W13, 4, 0 },
	{ MG_L014_W14, 6, 0 },
	{ MG_L014_W15, 4, 0 },
	{ MG_L014_W16, 5, 0 },
	{ MG_L014_W17, 4, 0 },
	{ MG_L013_W18, 4, 0 },
	{ MG_L014_W16, 5, 0 },
	{ MG_L014_W20, 4, 0 },
	{ MG_L014_W21, 6, 0 },
	{ MG_L014_W22, 5, 0 },
	{ MG_L014_W23, 5, 0 },
	{ MG_L014_W22, 5, 0 },
	{ MG_L014_W21, 6, 0 },
	{ MG_L014_W26, 5, 0 },
	{ MG_L014_W27, 6, 0 },
	{ MG_L014_W28, 6, 0 },
};

/* ---- [15] 种子雨 1 | MiniGames_Level4_1 | Rain | Backyard | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L015_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W3[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W5[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W6[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W7[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W8[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W9[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W10[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W11[] = { { "ZombieSnorkle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W12[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W13[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W14[] = { { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W15[] = { { "ZombieDuck", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDuck", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W18[] = { { "ZombieDigger", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W19[] = { { "ZombieDigger", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W20[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L015_W21[] = { { "ZombieSnorkle", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L015_WAVES[] = {
	{ MG_L015_W1, 1, 0 },
	{ MG_L015_W1, 1, 0 },
	{ MG_L015_W3, 1, 0 },
	{ MG_L015_W4, 2, 0 },
	{ MG_L015_W5, 2, 0 },
	{ MG_L015_W6, 3, 0 },
	{ MG_L015_W7, 5, 0 },
	{ MG_L015_W8, 5, 0 },
	{ MG_L015_W9, 6, 0 },
	{ MG_L015_W10, 5, 0 },
	{ MG_L015_W11, 5, 0 },
	{ MG_L015_W12, 6, 0 },
	{ MG_L015_W13, 6, 0 },
	{ MG_L015_W14, 7, 0 },
	{ MG_L015_W15, 8, 0 },
	{ MG_L015_W16, 8, 0 },
	{ MG_L015_W17, 6, 0 },
	{ MG_L015_W18, 6, 0 },
	{ MG_L015_W19, 7, 0 },
	{ MG_L015_W20, 7, 0 },
	{ MG_L015_W21, 7, 0 },
};

/* ---- [16] 种子雨 2 | MiniGames_Level4_2 | Rain | BackyardNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L016_W4[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W5[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W7[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W8[] = { { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W9[] = { { "ZombieShadow", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W10[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W11[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W12[] = { { "ZombieDuck", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W13[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W14[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W15[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W16[] = { { "ZombieDuck", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", 3, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieYetiDigger", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W18[] = { { "ZombieShadow", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDolphinrider", 3, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W19[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDolphinrider", 3, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieDolphinrider", 3, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W21[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieDolphinrider", 3, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W22[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W23[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDolphinrider", 3, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W24[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W25[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieDolphinrider", 3, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W26[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieDolphinrider", 3, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W27[] = { { "ZombieDuck", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDolphinrider", 3, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L016_W28[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieDolphinrider", 3, 2 }, { "ZombieDolphinrider", 4, 2 } };
static const TowerDefenseLevelWaveConfig MG_L016_WAVES[] = {
	{ MG_L015_W1, 1, 0 },
	{ MG_L015_W1, 1, 0 },
	{ MG_L013_W1, 1, 0 },
	{ MG_L016_W4, 1, 0 },
	{ MG_L016_W5, 3, 0 },
	{ MG_L016_W6, 3, 0 },
	{ MG_L016_W7, 5, 0 },
	{ MG_L016_W8, 6, 0 },
	{ MG_L016_W9, 5, 0 },
	{ MG_L016_W10, 4, 0 },
	{ MG_L016_W11, 4, 0 },
	{ MG_L016_W12, 6, 0 },
	{ MG_L016_W13, 5, 0 },
	{ MG_L016_W14, 6, 0 },
	{ MG_L016_W15, 6, 0 },
	{ MG_L016_W16, 7, 0 },
	{ MG_L016_W17, 7, 0 },
	{ MG_L016_W18, 7, 0 },
	{ MG_L016_W19, 5, 0 },
	{ MG_L016_W20, 8, 0 },
	{ MG_L016_W21, 10, 0 },
	{ MG_L016_W22, 5, 0 },
	{ MG_L016_W23, 8, 0 },
	{ MG_L016_W24, 6, 0 },
	{ MG_L016_W25, 9, 0 },
	{ MG_L016_W26, 7, 0 },
	{ MG_L016_W27, 7, 0 },
	{ MG_L016_W28, 11, 0 },
};

/* ---- [17] 种子雨 3 | MiniGames_Level4_3 | Rain | TreasureIslandBackyardNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L017_W6[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W8[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W12[] = { { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W13[] = { { "ZombieLadder", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W14[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W15[] = { { "ZombieJackbox", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W16[] = { { "ZombiePaper", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W17[] = { { "ZombieJackbox", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W18[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W19[] = { { "ZombiePolevaulter", 6, 2 }, { "ZombieNormalCone", 6, 2 }, { "ZombieLadder", 6, 2 }, { "ZombieDolphinrider", 6, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W20[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieJackbox", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L017_W21[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelWaveConfig MG_L017_WAVES[] = {
	{ MG_L015_W1, 1, 0 },
	{ MG_L015_W1, 1, 0 },
	{ MG_L013_W1, 1, 0 },
	{ MG_L013_W1, 1, 0 },
	{ MG_L015_W3, 1, 0 },
	{ MG_L017_W6, 2, 0 },
	{ MG_L014_W5, 3, 0 },
	{ MG_L017_W8, 2, 0 },
	{ MG_L013_W4, 2, 0 },
	{ MG_L017_W10, 2, 0 },
	{ MG_L017_W11, 3, 0 },
	{ MG_L017_W12, 3, 0 },
	{ MG_L017_W13, 3, 0 },
	{ MG_L017_W14, 4, 0 },
	{ MG_L017_W15, 3, 0 },
	{ MG_L017_W16, 4, 0 },
	{ MG_L017_W17, 4, 0 },
	{ MG_L017_W18, 4, 0 },
	{ MG_L017_W19, 4, 0 },
	{ MG_L017_W20, 5, 0 },
	{ MG_L017_W21, 6, 0 },
};

/* ---- [18] 宝石迷阵 1 | MiniGames_Level5_1 | Choose | FrontlawnNight | 42 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L018_W2[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W22[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W23[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W24[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W25[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W26[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W27[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W28[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W29[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W30[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W31[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W32[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W33[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W34[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W35[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 5 }, { "ZombiePaper", -1, 1 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W36[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W37[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W38[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W39[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W40[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W41[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L018_W42[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 6 }, { "ZombiePaper", -1, 1 }, { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelWaveConfig MG_L018_WAVES[] = {
	{ MG_L013_W1, 1, 0 },
	{ MG_L018_W2, 1, 0 },
	{ MG_L013_W2, 2, 0 },
	{ MG_L013_W3, 2, 0 },
	{ MG_L013_W4, 2, 0 },
	{ MG_L018_W6, 3, 0 },
	{ MG_L018_W7, 3, 0 },
	{ MG_L018_W8, 3, 0 },
	{ MG_L018_W6, 3, 0 },
	{ MG_L018_W10, 4, 0 },
	{ MG_L018_W11, 3, 0 },
	{ MG_L018_W12, 4, 0 },
	{ MG_L018_W13, 4, 0 },
	{ MG_L018_W14, 5, 0 },
	{ MG_L018_W15, 4, 0 },
	{ MG_L018_W16, 4, 0 },
	{ MG_L018_W17, 4, 0 },
	{ MG_L018_W18, 4, 0 },
	{ MG_L018_W19, 5, 0 },
	{ MG_L018_W20, 5, 0 },
	{ MG_L018_W21, 7, 0 },
	{ MG_L018_W22, 4, 0 },
	{ MG_L018_W23, 5, 0 },
	{ MG_L018_W24, 5, 0 },
	{ MG_L018_W25, 6, 0 },
	{ MG_L018_W26, 5, 0 },
	{ MG_L018_W27, 7, 0 },
	{ MG_L018_W28, 7, 0 },
	{ MG_L018_W29, 7, 0 },
	{ MG_L018_W30, 7, 0 },
	{ MG_L018_W31, 7, 0 },
	{ MG_L018_W32, 7, 0 },
	{ MG_L018_W33, 7, 0 },
	{ MG_L018_W34, 7, 0 },
	{ MG_L018_W35, 7, 0 },
	{ MG_L018_W36, 7, 0 },
	{ MG_L018_W37, 7, 0 },
	{ MG_L018_W38, 7, 0 },
	{ MG_L018_W39, 7, 0 },
	{ MG_L018_W40, 7, 0 },
	{ MG_L018_W41, 7, 0 },
	{ MG_L018_W42, 7, 0 },
};

/* ---- [19] 宝石迷阵 2 | MiniGames_Level5_2 | Choose | FrontlawnNightBig | 42 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L019_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W13[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W17[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W19[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W21[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W22[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W23[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W24[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W25[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W26[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W27[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W28[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W29[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W31[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W33[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W34[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W35[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 6 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W36[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W37[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W38[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W39[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W40[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W41[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L019_W42[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 7 }, { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 7 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 4 } };
static const TowerDefenseLevelWaveConfig MG_L019_WAVES[] = {
	{ MG_L018_W2, 1, 0 },
	{ MG_L013_W3, 2, 0 },
	{ MG_L019_W3, 3, 0 },
	{ MG_L019_W4, 3, 0 },
	{ MG_L019_W5, 3, 0 },
	{ MG_L019_W6, 4, 0 },
	{ MG_L019_W7, 5, 0 },
	{ MG_L019_W8, 4, 0 },
	{ MG_L019_W9, 4, 0 },
	{ MG_L019_W10, 5, 0 },
	{ MG_L019_W11, 4, 0 },
	{ MG_L019_W12, 5, 0 },
	{ MG_L019_W13, 5, 0 },
	{ MG_L019_W14, 7, 0 },
	{ MG_L019_W15, 5, 0 },
	{ MG_L019_W16, 5, 0 },
	{ MG_L019_W17, 6, 0 },
	{ MG_L019_W18, 6, 0 },
	{ MG_L019_W19, 6, 0 },
	{ MG_L019_W20, 6, 0 },
	{ MG_L019_W21, 8, 0 },
	{ MG_L019_W22, 6, 0 },
	{ MG_L019_W23, 6, 0 },
	{ MG_L019_W24, 6, 0 },
	{ MG_L019_W25, 7, 0 },
	{ MG_L019_W26, 7, 0 },
	{ MG_L019_W27, 7, 0 },
	{ MG_L019_W28, 8, 0 },
	{ MG_L019_W29, 8, 0 },
	{ MG_L019_W21, 8, 0 },
	{ MG_L019_W31, 8, 0 },
	{ MG_L019_W31, 8, 0 },
	{ MG_L019_W33, 8, 0 },
	{ MG_L019_W34, 8, 0 },
	{ MG_L019_W35, 8, 0 },
	{ MG_L019_W36, 8, 0 },
	{ MG_L019_W37, 8, 0 },
	{ MG_L019_W38, 8, 0 },
	{ MG_L019_W39, 8, 0 },
	{ MG_L019_W40, 8, 0 },
	{ MG_L019_W41, 8, 0 },
	{ MG_L019_W42, 8, 0 },
};

/* ---- [20] 隐形食脑者 1 | MiniGames_Level6_1 | Conveyor | BackyardNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L020_W3[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W8[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W9[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W11[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W13[] = { { "ZombiePogo", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W14[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W15[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W16[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W17[] = { { "ZombieZamboni", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W19[] = { { "ZombieDuck", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePogo", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W20[] = { { "ZombieZamboni", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L020_W21[] = { { "ZombieZamboni", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L020_WAVES[] = {
	{ MG_L013_W1, 1, 0 },
	{ MG_L013_W2, 2, 0 },
	{ MG_L020_W3, 2, 0 },
	{ MG_L020_W4, 3, 0 },
	{ MG_L020_W5, 3, 0 },
	{ MG_L020_W6, 3, 0 },
	{ MG_L020_W7, 4, 0 },
	{ MG_L020_W8, 4, 0 },
	{ MG_L020_W9, 3, 0 },
	{ MG_L020_W10, 3, 0 },
	{ MG_L020_W11, 3, 0 },
	{ MG_L020_W12, 3, 0 },
	{ MG_L020_W13, 4, 0 },
	{ MG_L020_W14, 5, 0 },
	{ MG_L020_W15, 4, 0 },
	{ MG_L020_W16, 5, 0 },
	{ MG_L020_W17, 5, 0 },
	{ MG_L020_W18, 4, 0 },
	{ MG_L020_W19, 4, 0 },
	{ MG_L020_W20, 4, 0 },
	{ MG_L020_W21, 6, 0 },
};

/* ---- [21] 隐形食脑者 2 | MiniGames_Level6_2 | Conveyor | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L021_W4[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W6[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W7[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W9[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W10[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W11[] = { { "ZombieZamboni", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W12[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 3 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W13[] = { { "ZombieVampire", -1, 2 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W14[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 7 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W15[] = { { "ZombieVampire", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W16[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieZamboni", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W17[] = { { "ZombieVampire", -1, 3 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W18[] = { { "ZombieNormal", -1, 15 }, { "ZombieNormalScreendoor", -1, 8 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W19[] = { { "ZombieNormalCone", -1, 6 }, { "ZombieZamboni", -1, 3 }, { "ZombieVampire", -1, 4 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W20[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieVampire", -1, 2 }, { "ZombiePaper", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L021_W21[] = { { "ZombieVampire", -1, 5 }, { "ZombieZamboni", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 8 }, { "ZombiePaper", -1, 4 } };
static const TowerDefenseLevelWaveConfig MG_L021_WAVES[] = {
	{ MG_L015_W1, 1, 0 },
	{ MG_L013_W1, 1, 0 },
	{ MG_L013_W1, 1, 0 },
	{ MG_L021_W4, 2, 0 },
	{ MG_L021_W5, 2, 0 },
	{ MG_L021_W6, 2, 0 },
	{ MG_L021_W7, 4, 0 },
	{ MG_L013_W8, 3, 0 },
	{ MG_L021_W9, 2, 0 },
	{ MG_L021_W10, 3, 0 },
	{ MG_L021_W11, 3, 0 },
	{ MG_L021_W12, 4, 0 },
	{ MG_L021_W13, 4, 0 },
	{ MG_L021_W14, 5, 0 },
	{ MG_L021_W15, 4, 0 },
	{ MG_L021_W16, 4, 0 },
	{ MG_L021_W17, 3, 0 },
	{ MG_L021_W18, 2, 0 },
	{ MG_L021_W19, 4, 0 },
	{ MG_L021_W20, 5, 0 },
	{ MG_L021_W21, 7, 0 },
};

/* ---- [22] 隐形食脑者 3 | MiniGames_Level6_3 | Choose | FrontlawnNightBig | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L022_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W3[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W22[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W23[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L022_W28[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L022_WAVES[] = {
	{ MG_L015_W3, 1, 0 },
	{ MG_L022_W2, 3, 0 },
	{ MG_L022_W3, 4, 0 },
	{ MG_L022_W4, 5, 0 },
	{ MG_L022_W5, 4, 0 },
	{ MG_L022_W6, 5, 0 },
	{ MG_L022_W7, 5, 0 },
	{ MG_L022_W8, 6, 0 },
	{ MG_L022_W9, 6, 0 },
	{ MG_L022_W10, 7, 0 },
	{ MG_L022_W11, 7, 0 },
	{ MG_L022_W12, 8, 0 },
	{ MG_L022_W13, 8, 0 },
	{ MG_L022_W14, 9, 0 },
	{ MG_L022_W15, 9, 0 },
	{ MG_L022_W16, 9, 0 },
	{ MG_L022_W17, 8, 0 },
	{ MG_L022_W18, 9, 0 },
	{ MG_L022_W19, 9, 0 },
	{ MG_L022_W20, 9, 0 },
	{ MG_L022_W21, 9, 0 },
	{ MG_L022_W22, 9, 0 },
	{ MG_L022_W23, 9, 0 },
	{ MG_L022_W24, 9, 0 },
	{ MG_L022_W25, 9, 0 },
	{ MG_L022_W26, 9, 0 },
	{ MG_L022_W27, 9, 0 },
	{ MG_L022_W28, 9, 0 },
};

/* ---- [23] 观星 1 | MiniGames_Level7_1 | Choose | FrontlawnNight | 20 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L023_W3[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W7[] = { { "ZombieSleeper", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W8[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W9[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W10[] = { { "ZombieFootball", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W11[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W12[] = { { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W13[] = { { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W14[] = { { "ZombiePogoJackson", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W15[] = { { "ZombieGargantuar", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W16[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W17[] = { { "ZombieFootball", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W18[] = { { "ZombieGargantuar", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W19[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L023_W20[] = { { "ZombieDigger", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L023_WAVES[] = {
	{ MG_L010_W1, 1, 0 },
	{ MG_L013_W5, 2, 0 },
	{ MG_L023_W3, 3, 0 },
	{ MG_L023_W4, 3, 0 },
	{ MG_L023_W5, 4, 0 },
	{ MG_L023_W6, 4, 0 },
	{ MG_L023_W7, 4, 0 },
	{ MG_L023_W8, 6, 0 },
	{ MG_L023_W9, 5, 0 },
	{ MG_L023_W10, 6, 0 },
	{ MG_L023_W11, 5, 0 },
	{ MG_L023_W12, 6, 0 },
	{ MG_L023_W13, 6, 0 },
	{ MG_L023_W14, 6, 0 },
	{ MG_L023_W15, 6, 0 },
	{ MG_L023_W16, 6, 0 },
	{ MG_L023_W17, 6, 0 },
	{ MG_L023_W18, 6, 0 },
	{ MG_L023_W19, 6, 0 },
	{ MG_L023_W20, 9, 0 },
};
static const char *const MG_L023_CARDS[] = { "PlantStarfruit" };

/* ---- [24] 观星 2 | MiniGames_Level7_2 | Choose | BackyardNightFull | 20 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L024_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L024_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelWaveConfig MG_L024_WAVES[] = {
	{ MG_L015_W1, 1, 0 },
	{ MG_L015_W4, 2, 0 },
	{ MG_L024_W3, 3, 0 },
	{ MG_L013_W4, 2, 0 },
	{ MG_L024_W5, 4, 0 },
	{ MG_L024_W6, 4, 0 },
	{ MG_L024_W7, 6, 0 },
	{ MG_L024_W8, 6, 0 },
	{ MG_L024_W9, 7, 0 },
	{ MG_L024_W10, 6, 0 },
	{ MG_L024_W11, 7, 0 },
	{ MG_L024_W12, 8, 0 },
	{ MG_L024_W13, 7, 0 },
	{ MG_L024_W14, 8, 0 },
	{ MG_L024_W15, 7, 0 },
	{ MG_L024_W16, 8, 0 },
	{ MG_L024_W17, 7, 0 },
	{ MG_L024_W18, 8, 0 },
	{ MG_L024_W19, 7, 0 },
	{ MG_L024_W20, 9, 0 },
};
static const char *const MG_L024_CARDS[] = { "PlantSeaStar" };

/* ---- [25] 观星 3 | MiniGames_Level7_3 | Choose | TreasureIslandFrontLawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L025_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W5[] = { { "ZombieFarmer", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieAxe", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W8[] = { { "ZombieImppult", -1, 1 }, { "ZombieAxe", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieFatGold", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W10[] = { { "ZombieImppult", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W11[] = { { "ZombieCaptain", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieFatGold", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieCaptain", -1, 1 }, { "ZombieFatGold", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W15[] = { { "ZombieAxe", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W16[] = { { "ZombieCaptain", -1, 1 }, { "ZombieDiamond", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W17[] = { { "ZombieGargantuarDigger", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W18[] = { { "ZombieDiamond", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W20[] = { { "ZombieCaptain", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L025_W21[] = { { "ZombieGargantuarDigger", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieAxe", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L025_WAVES[] = {
	{ MG_L015_W1, 1, 0 },
	{ MG_L013_W1, 1, 0 },
	{ MG_L018_W2, 1, 0 },
	{ MG_L025_W4, 2, 0 },
	{ MG_L025_W5, 2, 0 },
	{ MG_L025_W6, 3, 0 },
	{ MG_L025_W7, 3, 0 },
	{ MG_L025_W8, 4, 0 },
	{ MG_L025_W9, 3, 0 },
	{ MG_L025_W10, 3, 0 },
	{ MG_L025_W11, 3, 0 },
	{ MG_L025_W12, 3, 0 },
	{ MG_L025_W13, 3, 0 },
	{ MG_L025_W14, 4, 0 },
	{ MG_L025_W15, 4, 0 },
	{ MG_L025_W16, 4, 0 },
	{ MG_L025_W17, 5, 0 },
	{ MG_L025_W18, 4, 0 },
	{ MG_L025_W19, 4, 0 },
	{ MG_L025_W20, 3, 0 },
	{ MG_L025_W21, 6, 0 },
};
static const char *const MG_L025_CARDS[] = { "PlantFeverStar" };

/* ---- [26] 观星 4 | MiniGames_Level7_4 | Choose | TreasureIslandFrontLawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L026_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W7[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W9[] = { { "ZombieVampire", -1, 2 }, { "ZombiePogoball", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W10[] = { { "ZombiePogoball", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieVampire", -1, 2 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W13[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieMerchant", -1, 2 }, { "ZombiePogoball", -1, 3 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W15[] = { { "ZombieVampire", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W16[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieMerchant", -1, 2 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W17[] = { { "ZombiePogoball", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieGargantuarWallnutZ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W18[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombieMerchant", -1, 1 }, { "ZombiePogoball", -1, 2 }, { "ZombieVampire", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W19[] = { { "ZombieVampire", -1, 5 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePogoball", -1, 1 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieVampire", -1, 3 }, { "ZombiePogoball", -1, 3 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L026_W21[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 7 }, { "ZombieGargantuarWallnutZ", -1, 1 }, { "ZombieMerchant", -1, 2 }, { "ZombieVampire", -1, 3 } };
static const TowerDefenseLevelWaveConfig MG_L026_WAVES[] = {
	{ MG_L013_W1, 1, 0 },
	{ MG_L013_W1, 1, 0 },
	{ MG_L013_W2, 2, 0 },
	{ MG_L020_W3, 2, 0 },
	{ MG_L026_W5, 2, 0 },
	{ MG_L026_W6, 3, 0 },
	{ MG_L026_W7, 4, 0 },
	{ MG_L026_W8, 3, 0 },
	{ MG_L026_W9, 4, 0 },
	{ MG_L026_W10, 4, 0 },
	{ MG_L026_W11, 4, 0 },
	{ MG_L026_W12, 4, 0 },
	{ MG_L026_W13, 3, 0 },
	{ MG_L026_W14, 5, 0 },
	{ MG_L026_W15, 4, 0 },
	{ MG_L026_W16, 4, 0 },
	{ MG_L026_W17, 4, 0 },
	{ MG_L026_W18, 5, 0 },
	{ MG_L026_W19, 6, 0 },
	{ MG_L026_W20, 5, 0 },
	{ MG_L026_W21, 6, 0 },
};
static const char *const MG_L026_CARDS[] = { "PlantPotatoStar" };

/* ---- [27] 观星 5 | MiniGames_Level7_5 | Choose | UndeadVillageLawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L027_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W4[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W6[] = { { "ZombieGhost", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W7[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W10[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombieGhost", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W11[] = { { "ZombieNecromancer", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W12[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieGhost", -1, 3 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W13[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W14[] = { { "ZombieNormal", -1, 6 }, { "ZombieFootball", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W15[] = { { "ZombieNecromancerB", -1, 1 }, { "ZombieSkeleton", -1, 5 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W16[] = { { "ZombieNormal", -1, 5 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W17[] = { { "ZombieGhost", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieFootball", -1, 2 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W18[] = { { "ZombieGhost", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNecromancerG", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W20[] = { { "ZombieGhost", -1, 4 }, { "ZombieNormal", -1, 5 }, { "ZombieFootball", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieNecromancer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L027_W21[] = { { "ZombieGhost", -1, 4 }, { "ZombieNormal", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNecromancerG", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L027_WAVES[] = {
	{ MG_L015_W1, 1, 0 },
	{ MG_L013_W1, 1, 0 },
	{ MG_L027_W3, 2, 0 },
	{ MG_L027_W4, 2, 0 },
	{ MG_L027_W5, 2, 0 },
	{ MG_L027_W6, 3, 0 },
	{ MG_L027_W7, 3, 0 },
	{ MG_L027_W8, 2, 0 },
	{ MG_L027_W9, 3, 0 },
	{ MG_L027_W10, 3, 0 },
	{ MG_L027_W11, 3, 0 },
	{ MG_L027_W12, 4, 0 },
	{ MG_L027_W13, 3, 0 },
	{ MG_L027_W14, 4, 0 },
	{ MG_L027_W15, 3, 0 },
	{ MG_L027_W16, 4, 0 },
	{ MG_L027_W17, 4, 0 },
	{ MG_L027_W18, 4, 0 },
	{ MG_L027_W19, 4, 0 },
	{ MG_L027_W20, 5, 0 },
	{ MG_L027_W21, 5, 0 },
};
static const char *const MG_L027_CARDS[] = { "PlantStarCaltrop" };

/* ---- [28] 观星 6 | MiniGames_Level7_6 | Choose | FrontlawnNightBig | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L028_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W11[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieHypno", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W12[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W13[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W14[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W15[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W16[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W17[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieCatapult", -1, 1 }, { "ZombieBalloonJackson", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W18[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieBalloonJackson", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W19[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieAngel", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W20[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieAngel", -1, 2 }, { "ZombieCatapult", -1, 1 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L028_W21[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieBalloonJackson", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L028_WAVES[] = {
	{ MG_L018_W2, 1, 0 },
	{ MG_L013_W3, 2, 0 },
	{ MG_L013_W5, 2, 0 },
	{ MG_L028_W4, 3, 0 },
	{ MG_L028_W5, 4, 0 },
	{ MG_L013_W6, 3, 0 },
	{ MG_L028_W7, 4, 0 },
	{ MG_L028_W8, 4, 0 },
	{ MG_L028_W9, 4, 0 },
	{ MG_L028_W10, 5, 0 },
	{ MG_L028_W11, 5, 0 },
	{ MG_L028_W12, 5, 0 },
	{ MG_L028_W13, 5, 0 },
	{ MG_L028_W14, 5, 0 },
	{ MG_L028_W15, 6, 0 },
	{ MG_L028_W16, 6, 0 },
	{ MG_L028_W17, 7, 0 },
	{ MG_L028_W18, 6, 0 },
	{ MG_L028_W19, 6, 0 },
	{ MG_L028_W20, 7, 0 },
	{ MG_L028_W21, 7, 0 },
};
static const char *const MG_L028_CARDS[] = { "PlantShootingStars", "PlantStarfruit", "PlantPotatoStar", "PlantStarCaltrop", "PlantSeaStar", "PlantFeverStar" };

/* ---- [29] 小僵尸大麻烦 1 | MiniGames_Level9_1 | Conveyor | Backyard | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L029_W1[] = { { "ZombieNormal", 1, 1 }, { "ZombieNormal", 2, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L029_W2[] = { { "ZombieNormalCone", 5, 1 }, { "ZombieNormal", 6, 1 }, { "ZombieNormal", 1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L029_W3[] = { { "ZombieNormal", 1, 2 }, { "ZombieNormal", 5, 2 }, { "ZombieNormalCone", 6, 1 }, { "ZombieNormal", 2, 2 }, { "ZombieNormal", 6, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L029_W6[] = { { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L029_W7[] = { { "ZombieSleeper", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L029_W9[] = { { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L029_W14[] = { { "ZombieDolphinrider", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L029_W17[] = { { "ZombieDolphinrider", -1, 4 } };
static const TowerDefenseLevelWaveConfig MG_L029_WAVES[] = {
	{ MG_L029_W1, 2, 0 },
	{ MG_L029_W2, 3, 0 },
	{ MG_L029_W3, 5, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L029_W6, 1, 0 },
	{ MG_L029_W7, 2, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L029_W9, 1, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L029_W9, 1, 0 },
	{ MG_L029_W14, 1, 0 },
	{ MG_L029_W9, 1, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L029_W17, 1, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L029_W17, 1, 0 },
};

/* ---- [30] 小僵尸大麻烦 2 | MiniGames_Level9_2 | Conveyor | FrontlawnBig | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L030_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W22[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W24[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieDiscopaper", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImpSnail", -1, 3 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L030_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieDiscopaper", -1, 4 }, { "ZombiePolestriker", -1, 3 }, { "ZombieShadow", -1, 4 }, { "ZombieImpSnail", -1, 3 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L030_WAVES[] = {
	{ MG_L013_W1, 1, 0 },
	{ MG_L030_W2, 3, 0 },
	{ MG_L030_W3, 3, 0 },
	{ MG_L030_W4, 5, 0 },
	{ MG_L030_W5, 6, 0 },
	{ MG_L030_W6, 7, 0 },
	{ MG_L030_W7, 8, 0 },
	{ MG_L030_W8, 9, 0 },
	{ MG_L030_W9, 9, 0 },
	{ MG_L030_W10, 9, 0 },
	{ MG_L030_W11, 9, 0 },
	{ MG_L030_W12, 10, 0 },
	{ MG_L030_W13, 10, 0 },
	{ MG_L030_W14, 11, 0 },
	{ MG_L030_W15, 9, 0 },
	{ MG_L030_W16, 11, 0 },
	{ MG_L030_W17, 9, 0 },
	{ MG_L030_W18, 11, 0 },
	{ MG_L030_W19, 9, 0 },
	{ MG_L030_W20, 10, 0 },
	{ MG_L030_W21, 11, 0 },
	{ MG_L030_W22, 10, 0 },
	{ MG_L030_W23, 11, 0 },
	{ MG_L030_W24, 11, 0 },
	{ MG_L030_W25, 10, 0 },
	{ MG_L030_W26, 11, 0 },
	{ MG_L030_W27, 11, 0 },
	{ MG_L030_W28, 11, 0 },
};

/* ---- [31] 小僵尸大麻烦 3 | MiniGames_Level9_3 | Conveyor | BackyardFull | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L031_W1[] = { { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W3[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W4[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W6[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W7[] = { { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W8[] = { { "ZombieDolphinrider", -1, 4 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 5 }, { "ZombieSnorkle", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W10[] = { { "ZombieDolphinrider", -1, 5 }, { "ZombieDuck", -1, 5 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W11[] = { { "ZombieSnorkle", -1, 4 }, { "ZombieDuck", -1, 4 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W12[] = { { "ZombieDolphiSN", -1, 4 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDuck", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieSnorkle", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W14[] = { { "ZombieDolphiSN", -1, 5 }, { "ZombieDuck", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W15[] = { { "ZombieDuck", -1, 4 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W16[] = { { "ZombieDuckRider", -1, 4 }, { "ZombieSnorkle", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDuck", -1, 6 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDolphiSN", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W17[] = { { "ZombieDuckRider", -1, 5 }, { "ZombieDolphinrider", -1, 7 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W18[] = { { "ZombieSnorkle", -1, 7 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieDuck", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W19[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 7 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieDuck", -1, 6 }, { "ZombieDuckRider", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W20[] = { { "ZombieDuckRider", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieSeaDemon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W21[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 7 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieDuck", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W22[] = { { "ZombieDuckRider", -1, 3 }, { "ZombieSnorkle", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormal", -1, 6 }, { "ZombieSeaDemon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W23[] = { { "ZombieDolphinrider", -1, 6 }, { "ZombieSnorkle", -1, 8 }, { "ZombieDuck", -1, 6 }, { "ZombieNormalBucket", -1, 7 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W24[] = { { "ZombieDuckRider", -1, 2 }, { "ZombieSeaDemon", -1, 3 }, { "ZombieSnorkle", -1, 4 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieDuck", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W25[] = { { "ZombieDolphinrider", -1, 4 }, { "ZombieSnorkle", -1, 6 }, { "ZombieDuckRider", -1, 3 }, { "ZombieNormalBucket", -1, 8 }, { "ZombieNormalCone", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W26[] = { { "ZombieSeaDemon", -1, 2 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieDuck", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 8 }, { "ZombieNormal", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W27[] = { { "ZombieDuckRider", -1, 3 }, { "ZombieSnorkle", -1, 5 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieNormalBucket", -1, 7 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieSeaDemon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W28[] = { { "ZombieSeaDemon", -1, 2 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieDuck", -1, 8 }, { "ZombieNormalBucket", -1, 7 }, { "ZombieNormalCone", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W29[] = { { "ZombieDuckRider", -1, 3 }, { "ZombieSnorkle", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormal", -1, 9 }, { "ZombieNormalBucket", -1, 8 }, { "ZombieDolphinrider", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L031_W30[] = { { "ZombieDuckRider", -1, 4 }, { "ZombieSeaDemon", -1, 3 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDuck", -1, 7 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelWaveConfig MG_L031_WAVES[] = {
	{ MG_L031_W1, 1, 0 },
	{ MG_L012_W2, 2, 0 },
	{ MG_L031_W3, 3, 0 },
	{ MG_L031_W4, 3, 0 },
	{ MG_L031_W5, 3, 0 },
	{ MG_L031_W6, 5, 0 },
	{ MG_L031_W7, 5, 0 },
	{ MG_L031_W8, 5, 0 },
	{ MG_L031_W9, 5, 0 },
	{ MG_L031_W10, 5, 0 },
	{ MG_L031_W11, 5, 0 },
	{ MG_L031_W12, 6, 0 },
	{ MG_L031_W13, 4, 0 },
	{ MG_L031_W14, 5, 0 },
	{ MG_L031_W15, 5, 0 },
	{ MG_L031_W16, 7, 0 },
	{ MG_L031_W17, 7, 0 },
	{ MG_L031_W18, 6, 0 },
	{ MG_L031_W19, 5, 0 },
	{ MG_L031_W20, 6, 0 },
	{ MG_L031_W21, 5, 0 },
	{ MG_L031_W22, 6, 0 },
	{ MG_L031_W23, 6, 0 },
	{ MG_L031_W24, 7, 0 },
	{ MG_L031_W25, 5, 0 },
	{ MG_L031_W26, 6, 0 },
	{ MG_L031_W27, 7, 0 },
	{ MG_L031_W28, 6, 0 },
	{ MG_L031_W29, 6, 0 },
	{ MG_L031_W30, 8, 0 },
};

/* ---- [32] 小僵尸大麻烦 4 | MiniGames_Level9_4 | Conveyor | RoofNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L032_W1[] = { { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W2[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W3[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W4[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W5[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W6[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W7[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W8[] = { { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W9[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W10[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W11[] = { { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W12[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W13[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W14[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W15[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W16[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W17[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W18[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W19[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieHypno", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W20[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieCat", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W21[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombiePaperball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W22[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieHypno", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W23[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W24[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W25[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieHypno", -1, 2 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W26[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieSkeletuar", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W27[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieSkeletuar", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L032_W28[] = { { "ZombiePaper", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieSkeletuar", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L032_WAVES[] = {
	{ MG_L032_W1, 1, 0 },
	{ MG_L032_W2, 2, 0 },
	{ MG_L032_W3, 2, 0 },
	{ MG_L032_W4, 3, 0 },
	{ MG_L032_W5, 3, 0 },
	{ MG_L032_W6, 3, 0 },
	{ MG_L032_W7, 4, 0 },
	{ MG_L032_W8, 4, 0 },
	{ MG_L032_W9, 4, 0 },
	{ MG_L032_W10, 5, 0 },
	{ MG_L032_W11, 5, 0 },
	{ MG_L032_W12, 4, 0 },
	{ MG_L032_W13, 4, 0 },
	{ MG_L032_W14, 5, 0 },
	{ MG_L032_W15, 5, 0 },
	{ MG_L032_W16, 5, 0 },
	{ MG_L032_W17, 4, 0 },
	{ MG_L032_W18, 6, 0 },
	{ MG_L032_W19, 6, 0 },
	{ MG_L032_W20, 5, 0 },
	{ MG_L032_W21, 5, 0 },
	{ MG_L032_W22, 6, 0 },
	{ MG_L032_W23, 6, 0 },
	{ MG_L032_W24, 7, 0 },
	{ MG_L032_W25, 6, 0 },
	{ MG_L032_W26, 6, 0 },
	{ MG_L032_W27, 6, 0 },
	{ MG_L032_W28, 7, 0 },
};

/* ---- [33] 小僵尸大麻烦 5 | MiniGames_Level9_5 | Choose | BackyardNightFull | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L033_W1[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSkeleton", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSkeleton", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGhost", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieSkeleton", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieSkeleton", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W21[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieSkeleton", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W22[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W23[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 5 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W24[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieSkeleton", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W25[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieSkeleton", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W26[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieSkeleton", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W27[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieSkeleton", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L033_W28[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieGhost", -1, 3 }, { "ZombieSkeleton", -1, 5 } };
static const TowerDefenseLevelWaveConfig MG_L033_WAVES[] = {
	{ MG_L033_W1, 3, 0 },
	{ MG_L033_W2, 3, 0 },
	{ MG_L033_W3, 3, 0 },
	{ MG_L033_W4, 4, 0 },
	{ MG_L033_W5, 5, 0 },
	{ MG_L033_W6, 4, 0 },
	{ MG_L033_W7, 5, 0 },
	{ MG_L033_W8, 6, 0 },
	{ MG_L033_W9, 4, 0 },
	{ MG_L033_W10, 6, 0 },
	{ MG_L033_W11, 7, 0 },
	{ MG_L033_W12, 6, 0 },
	{ MG_L033_W13, 7, 0 },
	{ MG_L033_W14, 8, 0 },
	{ MG_L033_W15, 8, 0 },
	{ MG_L033_W16, 7, 0 },
	{ MG_L033_W17, 9, 0 },
	{ MG_L033_W18, 9, 0 },
	{ MG_L033_W19, 8, 0 },
	{ MG_L033_W20, 9, 0 },
	{ MG_L033_W21, 9, 0 },
	{ MG_L033_W22, 7, 0 },
	{ MG_L033_W23, 8, 0 },
	{ MG_L033_W24, 10, 0 },
	{ MG_L033_W25, 9, 0 },
	{ MG_L033_W26, 10, 0 },
	{ MG_L033_W27, 10, 0 },
	{ MG_L033_W28, 10, 0 },
};

/* ---- [34] 保护传送门 1 | MiniGames_Level10_1 | Conveyor | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L034_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W6[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W10[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W11[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W17[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloon", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W19[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W20[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L034_W21[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L034_WAVES[] = {
	{ MG_L010_W1, 1, 0 },
	{ MG_L013_W4, 2, 0 },
	{ MG_L033_W3, 3, 0 },
	{ MG_L034_W4, 3, 0 },
	{ MG_L034_W5, 4, 0 },
	{ MG_L034_W6, 4, 0 },
	{ MG_L034_W7, 5, 0 },
	{ MG_L034_W8, 4, 0 },
	{ MG_L034_W9, 4, 0 },
	{ MG_L034_W10, 5, 0 },
	{ MG_L034_W11, 6, 0 },
	{ MG_L034_W12, 6, 0 },
	{ MG_L034_W13, 5, 0 },
	{ MG_L034_W14, 5, 0 },
	{ MG_L034_W15, 5, 0 },
	{ MG_L034_W16, 5, 0 },
	{ MG_L034_W17, 5, 0 },
	{ MG_L034_W18, 6, 0 },
	{ MG_L034_W19, 6, 0 },
	{ MG_L034_W20, 6, 0 },
	{ MG_L034_W21, 6, 0 },
};

/* ---- [35] 保护传送门 2 | MiniGames_Level10_2 | Conveyor | BackyardNightFull | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L035_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieAngel", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L035_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieAngel", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L035_WAVES[] = {
	{ MG_L013_W1, 1, 0 },
	{ MG_L018_W2, 1, 0 },
	{ MG_L013_W2, 2, 0 },
	{ MG_L035_W4, 3, 0 },
	{ MG_L035_W5, 4, 0 },
	{ MG_L035_W6, 5, 0 },
	{ MG_L035_W7, 6, 0 },
	{ MG_L035_W8, 7, 0 },
	{ MG_L035_W9, 8, 0 },
	{ MG_L035_W10, 9, 0 },
	{ MG_L035_W11, 10, 0 },
	{ MG_L035_W12, 9, 0 },
	{ MG_L035_W13, 9, 0 },
	{ MG_L035_W14, 10, 0 },
	{ MG_L035_W15, 9, 0 },
	{ MG_L035_W16, 10, 0 },
	{ MG_L035_W17, 10, 0 },
	{ MG_L035_W18, 10, 0 },
	{ MG_L035_W19, 10, 0 },
	{ MG_L035_W20, 10, 0 },
	{ MG_L035_W21, 10, 0 },
};

/* ---- [36] 保护传送门 3 | MiniGames_Level10_3 | Choose | FrontlawnNightBig | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L036_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W6[] = { { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W8[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W10[] = { { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W11[] = { { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W12[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W13[] = { { "ZombiePaper", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W14[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W15[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W16[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W17[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W18[] = { { "ZombieDigger", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W19[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W20[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W21[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W22[] = { { "ZombiePogo", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W23[] = { { "ZombieVampire", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W24[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W25[] = { { "ZombieVampire", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W26[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W27[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L036_W28[] = { { "ZombieGargantuar", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L036_WAVES[] = {
	{ MG_L010_W1, 1, 0 },
	{ MG_L013_W4, 2, 0 },
	{ MG_L033_W3, 3, 0 },
	{ MG_L036_W4, 3, 0 },
	{ MG_L036_W5, 4, 0 },
	{ MG_L036_W6, 4, 0 },
	{ MG_L036_W7, 5, 0 },
	{ MG_L036_W8, 4, 0 },
	{ MG_L036_W9, 4, 0 },
	{ MG_L036_W10, 5, 0 },
	{ MG_L036_W11, 6, 0 },
	{ MG_L036_W12, 7, 0 },
	{ MG_L036_W13, 6, 0 },
	{ MG_L036_W14, 8, 0 },
	{ MG_L036_W15, 7, 0 },
	{ MG_L036_W16, 7, 0 },
	{ MG_L036_W17, 8, 0 },
	{ MG_L036_W18, 9, 0 },
	{ MG_L036_W19, 8, 0 },
	{ MG_L036_W20, 7, 0 },
	{ MG_L036_W21, 7, 0 },
	{ MG_L036_W22, 6, 0 },
	{ MG_L036_W23, 10, 0 },
	{ MG_L036_W24, 11, 0 },
	{ MG_L036_W25, 10, 0 },
	{ MG_L036_W26, 8, 0 },
	{ MG_L036_W27, 9, 0 },
	{ MG_L036_W28, 11, 0 },
};

/* ---- [37] 排山倒海 1 | MiniGames_Level11_1 | Conveyor | Roof | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L037_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W9[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W10[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W11[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W12[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W15[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonpult", -1, 3 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W16[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieBalloonpult", -1, 3 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieZamboni", -1, 3 }, { "ZombieBalloonpult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieGargantuar", -1, 5 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieBalloonpult", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W22[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 5 }, { "ZombieGargantuar", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W23[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieZamboni", -1, 3 }, { "ZombieBalloonpult", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W24[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombieJackbox", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieZamboni", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 5 }, { "ZombieGargantuar", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePolestriker", -1, 4 }, { "ZombieBalloonpult", -1, 4 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 5 }, { "ZombieJackbox", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieZamboni", -1, 4 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieGargantuar", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieBalloonpult", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L037_W28[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieLadder", -1, 4 }, { "ZombieGargantuar", -1, 5 }, { "ZombieJackbox", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieZamboni", -1, 3 }, { "ZombieBalloonpult", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelWaveConfig MG_L037_WAVES[] = {
	{ MG_L037_W7, 4, 0 },
	{ MG_L037_W8, 4, 0 },
	{ MG_L037_W9, 5, 0 },
	{ MG_L037_W10, 8, 0 },
	{ MG_L037_W11, 8, 0 },
	{ MG_L037_W12, 7, 0 },
	{ MG_L037_W13, 7, 0 },
	{ MG_L037_W14, 8, 0 },
	{ MG_L037_W15, 8, 0 },
	{ MG_L037_W16, 9, 0 },
	{ MG_L037_W17, 8, 0 },
	{ MG_L037_W18, 10, 0 },
	{ MG_L037_W19, 8, 0 },
	{ MG_L037_W20, 10, 0 },
	{ MG_L037_W21, 13, 0 },
	{ MG_L037_W22, 9, 0 },
	{ MG_L037_W23, 9, 0 },
	{ MG_L037_W24, 10, 0 },
	{ MG_L037_W25, 10, 0 },
	{ MG_L037_W26, 10, 0 },
	{ MG_L037_W27, 10, 0 },
	{ MG_L037_W28, 13, 0 },
};

/* ---- [38] 排山倒海 2 | MiniGames_Level11_2 | Conveyor | RoofNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L038_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieShadow", -1, 5 }, { "ZombiePogo", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieShadow", -1, 5 }, { "ZombiePogo", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W9[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 7 }, { "ZombieShadow", -1, 5 }, { "ZombieVampire", -1, 4 }, { "ZombiePogo", -1, 4 }, { "ZombieNormalLmitater", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieShadow", -1, 4 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 5 }, { "ZombieNormalLmitater", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieShadow", -1, 4 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 7 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 5 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 5 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieImppult", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W15[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 5 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 5 }, { "ZombieImppult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W16[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 6 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieImppult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 6 }, { "ZombieShadow", -1, 4 }, { "ZombiePogo", -1, 6 }, { "ZombieVampire", -1, 5 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 5 }, { "ZombieImppult", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W18[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 7 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 5 }, { "ZombieImppult", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W19[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 6 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 7 }, { "ZombieImppult", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 6 }, { "ZombieShadow", -1, 3 }, { "ZombiePogo", -1, 5 }, { "ZombieVampire", -1, 6 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieImppult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W21[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 6 }, { "ZombieShadow", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieVampire", -1, 6 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 3 }, { "ZombieImppult", -1, 8 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W22[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombiePogo", -1, 7 }, { "ZombieVampire", -1, 8 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 6 }, { "ZombieImppult", -1, 9 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 3 }, { "ZombiePogo", -1, 7 }, { "ZombieVampire", -1, 7 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 8 }, { "ZombieImppult", -1, 10 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 5 }, { "ZombiePogo", -1, 7 }, { "ZombieVampire", -1, 10 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 7 }, { "ZombieImppult", -1, 10 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombiePogo", -1, 7 }, { "ZombieVampire", -1, 8 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 4 }, { "ZombieImppult", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W26[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 6 }, { "ZombiePogo", -1, 7 }, { "ZombieVampire", -1, 6 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 5 }, { "ZombieImppult", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W27[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 5 }, { "ZombiePogo", -1, 7 }, { "ZombieVampire", -1, 7 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 5 }, { "ZombieImppult", -1, 10 } };
static const TowerDefenseLevelSpawnConfig MG_L038_W28[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieShadow", -1, 6 }, { "ZombiePogo", -1, 8 }, { "ZombieVampire", -1, 9 }, { "ZombieBungi", -1, 1 }, { "ZombieNormalLmitater", -1, 7 }, { "ZombieImppult", -1, 9 } };
static const TowerDefenseLevelWaveConfig MG_L038_WAVES[] = {
	{ MG_L038_W7, 4, 0 },
	{ MG_L038_W8, 4, 0 },
	{ MG_L038_W9, 6, 0 },
	{ MG_L038_W10, 6, 0 },
	{ MG_L038_W11, 7, 0 },
	{ MG_L038_W12, 7, 0 },
	{ MG_L038_W12, 7, 0 },
	{ MG_L038_W14, 8, 0 },
	{ MG_L038_W15, 8, 0 },
	{ MG_L038_W16, 8, 0 },
	{ MG_L038_W17, 8, 0 },
	{ MG_L038_W18, 8, 0 },
	{ MG_L038_W19, 8, 0 },
	{ MG_L038_W20, 8, 0 },
	{ MG_L038_W21, 8, 0 },
	{ MG_L038_W22, 8, 0 },
	{ MG_L038_W23, 8, 0 },
	{ MG_L038_W24, 8, 0 },
	{ MG_L038_W25, 8, 0 },
	{ MG_L038_W26, 8, 0 },
	{ MG_L038_W27, 8, 0 },
	{ MG_L038_W28, 8, 0 },
};

/* ---- [39] 排山倒海 3 | MiniGames_Level11_3 | Conveyor | BackyardFull | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L039_W7[] = { { "ZombieSnorkle", -1, 6 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDolphiSN", -1, 7 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W8[] = { { "ZombieSnorkle", -1, 7 }, { "ZombieDuck", -1, 6 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDolphiSN", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W9[] = { { "ZombieSnorkle", -1, 6 }, { "ZombieDuck", -1, 6 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W10[] = { { "ZombieSnorkle", -1, 7 }, { "ZombieDuck", -1, 6 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieFootball", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W11[] = { { "ZombieSnorkle", -1, 5 }, { "ZombieDuck", -1, 7 }, { "ZombieDolphinrider", -1, 7 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W12[] = { { "ZombieSnorkle", -1, 7 }, { "ZombieDuck", -1, 6 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W13[] = { { "ZombieSnorkle", -1, 7 }, { "ZombieDuck", -1, 7 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W14[] = { { "ZombieDuck", -1, 6 }, { "ZombieDuckRider", -1, 7 }, { "ZombieDolphinrider", -1, 7 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieFootball", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W15[] = { { "ZombieDuck", -1, 7 }, { "ZombieDuckRider", -1, 5 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W16[] = { { "ZombieSnorkle", -1, 5 }, { "ZombieDuckRider", -1, 5 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieDolphiSN", -1, 7 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W17[] = { { "ZombieSnorkle", -1, 7 }, { "ZombieDuckRider", -1, 6 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W18[] = { { "ZombieDuck", -1, 5 }, { "ZombieDuckRider", -1, 7 }, { "ZombieDolphinrider", -1, 7 }, { "ZombieDolphiSN", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W19[] = { { "ZombieSnorkle", -1, 5 }, { "ZombieDuck", -1, 5 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieFootball", -1, 7 }, { "ZombieBalloonColour", -1, 8 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W20[] = { { "ZombieSnorkle", -1, 3 }, { "ZombieDuck", -1, 7 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W21[] = { { "ZombieDuck", -1, 5 }, { "ZombieDuckRider", -1, 5 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W22[] = { { "ZombieDuckRider", -1, 5 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W23[] = { { "ZombieDuckRider", -1, 5 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieFootball", -1, 6 }, { "ZombieGargantuar", -1, 6 }, { "ZombieBalloonColour", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W24[] = { { "ZombieDuckRider", -1, 6 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieFootball", -1, 6 }, { "ZombieGargantuar", -1, 5 }, { "ZombieBalloonColour", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W25[] = { { "ZombieDuckRider", -1, 5 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 6 }, { "ZombieBalloonColour", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W26[] = { { "ZombieDuckRider", -1, 5 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 6 }, { "ZombieBalloonColour", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L039_W27[] = { { "ZombieDuckRider", -1, 5 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 7 }, { "ZombieBalloonColour", -1, 7 } };
static const TowerDefenseLevelWaveConfig MG_L039_WAVES[] = {
	{ MG_L039_W7, 4, 0 },
	{ MG_L039_W8, 4, 0 },
	{ MG_L039_W9, 4, 0 },
	{ MG_L039_W10, 4, 0 },
	{ MG_L039_W11, 4, 0 },
	{ MG_L039_W12, 5, 0 },
	{ MG_L039_W13, 5, 0 },
	{ MG_L039_W14, 5, 0 },
	{ MG_L039_W15, 5, 0 },
	{ MG_L039_W16, 5, 0 },
	{ MG_L039_W17, 5, 0 },
	{ MG_L039_W18, 4, 0 },
	{ MG_L039_W19, 5, 0 },
	{ MG_L039_W20, 4, 0 },
	{ MG_L039_W21, 5, 0 },
	{ MG_L039_W22, 5, 0 },
	{ MG_L039_W23, 5, 0 },
	{ MG_L039_W24, 5, 0 },
	{ MG_L039_W25, 6, 0 },
	{ MG_L039_W26, 6, 0 },
	{ MG_L039_W27, 6, 0 },
	{ MG_L006_W1, 0, 0 },
};

/* ---- [40] 排山倒海 4 | MiniGames_Level11_4 | Conveyor | BackyardNightFull | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L040_W7[] = { { "ZombieDuck", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W8[] = { { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W9[] = { { "ZombieMagnetic", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalWallnutABC", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W10[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W11[] = { { "ZombieFootball", -1, 4 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W12[] = { { "ZombiePolevaulter", -1, 5 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieMagnetic", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W13[] = { { "ZombieMagnetic", -1, 3 }, { "ZombieDuck", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieDolphinMJ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W14[] = { { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieDuck", -1, 5 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W15[] = { { "ZombiePolevaulter", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieDuck", -1, 5 }, { "ZombieNormalWallnutABC", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W16[] = { { "ZombieAngel", -1, 2 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieMagnetic", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W17[] = { { "ZombieNormalBucket", -1, 6 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieDuck", -1, 5 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieMagnetic", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W18[] = { { "ZombieSeaDemon", -1, 1 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieDuck", -1, 5 }, { "ZombiePolevaulter", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W19[] = { { "ZombieDuck", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieDolphinMJ", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W20[] = { { "ZombieSeaDemon", -1, 1 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieMagnetic", -1, 2 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieFootball", -1, 6 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W21[] = { { "ZombieSeaDemon", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieDuck", -1, 6 }, { "ZombiePolevaulter", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W22[] = { { "ZombieDolphinMJ", -1, 3 }, { "ZombieNormalBucket", -1, 5 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieDuck", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W23[] = { { "ZombieSeaDemon", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieFootball", -1, 6 }, { "ZombiePolevaulter", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W24[] = { { "ZombieNormalBucket", -1, 6 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalWallnutABC", -1, 6 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieDuck", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W25[] = { { "ZombieDuck", -1, 6 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieFootball", -1, 6 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieNormalBucket", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W26[] = { { "ZombieFootball", -1, 6 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieMagnetic", -1, 3 }, { "ZombieNormalBucket", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W27[] = { { "ZombieSeaDemon", -1, 3 }, { "ZombieFootball", -1, 6 }, { "ZombieNormalWallnutABC", -1, 6 }, { "ZombieMagnetic", -1, 4 }, { "ZombieAngel", -1, 2 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieDuck", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L040_W28[] = { { "ZombieSeaDemon", -1, 4 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieDolphinMJ", -1, 4 }, { "ZombieFootball", -1, 6 }, { "ZombieMagnetic", -1, 3 }, { "ZombieNormalBucket", -1, 6 }, { "ZombiePolevaulter", -1, 6 } };
static const TowerDefenseLevelWaveConfig MG_L040_WAVES[] = {
	{ MG_L040_W7, 3, 0 },
	{ MG_L040_W8, 4, 0 },
	{ MG_L040_W9, 4, 0 },
	{ MG_L040_W10, 4, 0 },
	{ MG_L040_W11, 4, 0 },
	{ MG_L040_W12, 4, 0 },
	{ MG_L040_W13, 4, 0 },
	{ MG_L040_W14, 7, 0 },
	{ MG_L040_W15, 5, 0 },
	{ MG_L040_W16, 5, 0 },
	{ MG_L040_W17, 5, 0 },
	{ MG_L040_W18, 5, 0 },
	{ MG_L040_W19, 5, 0 },
	{ MG_L040_W20, 6, 0 },
	{ MG_L040_W21, 8, 0 },
	{ MG_L040_W22, 5, 0 },
	{ MG_L040_W23, 5, 0 },
	{ MG_L040_W24, 5, 0 },
	{ MG_L040_W25, 5, 0 },
	{ MG_L040_W26, 6, 0 },
	{ MG_L040_W27, 7, 0 },
	{ MG_L040_W28, 7, 0 },
};

/* ---- [41] 排山倒海 5 | MiniGames_Level11_5 | Choose | Heaven | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L041_W7[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 8 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W8[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W9[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W10[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W11[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 7 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieLadder", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W13[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 5 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W14[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 6 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W15[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieFootball", -1, 6 }, { "ZombieChess", -1, 3 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W16[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieFootball", -1, 6 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieChess", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W17[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieFootball", -1, 5 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W18[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W19[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 6 }, { "ZombiePolestriker", -1, 4 }, { "ZombieChess", -1, 5 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W20[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieFootball", -1, 5 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieLadder", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W21[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieFootball", -1, 6 }, { "ZombieGargantuar", -1, 4 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W22[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieFootball", -1, 6 }, { "ZombieGargantuar", -1, 3 }, { "ZombieLadder", -1, 6 }, { "ZombieNormalScreendoor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W23[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 6 }, { "ZombieGargantuar", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W24[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieChess", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W25[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 4 }, { "ZombieFootballGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W26[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 5 }, { "ZombieFootballGargantuar", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W27[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 5 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L041_W28[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 5 }, { "ZombieGargantuar", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieChess", -1, 4 }, { "ZombieBoss", -1, 1 } };
static const TowerDefenseLevelWaveConfig MG_L041_WAVES[] = {
	{ MG_L041_W7, 3, 0 },
	{ MG_L041_W8, 3, 0 },
	{ MG_L041_W9, 4, 0 },
	{ MG_L041_W10, 5, 0 },
	{ MG_L041_W11, 4, 0 },
	{ MG_L041_W12, 4, 0 },
	{ MG_L041_W13, 5, 0 },
	{ MG_L041_W14, 5, 0 },
	{ MG_L041_W15, 6, 0 },
	{ MG_L041_W16, 6, 0 },
	{ MG_L041_W17, 6, 0 },
	{ MG_L041_W18, 6, 0 },
	{ MG_L041_W19, 7, 0 },
	{ MG_L041_W20, 7, 0 },
	{ MG_L041_W21, 6, 0 },
	{ MG_L041_W22, 7, 0 },
	{ MG_L041_W23, 7, 0 },
	{ MG_L041_W24, 7, 0 },
	{ MG_L041_W25, 6, 0 },
	{ MG_L041_W26, 6, 0 },
	{ MG_L041_W27, 7, 0 },
	{ MG_L041_W28, 10, 0 },
};

/* ---- [42] 僵尸快跑 1 | MiniGames_Level13_1 | Choose | Backyard | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L042_W2[] = { { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W3[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W4[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W5[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W6[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W7[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphinrider", 3, 1 }, { "ZombieDolphiSN", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W8[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphiSN", 3, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W9[] = { { "ZombieDolphiSN", 4, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphinrider", 3, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W10[] = { { "ZombieDolphinrider", 4, 1 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphiSN", 3, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W11[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDolphiSN", 3, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieDolphiSN", 4, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W12[] = { { "ZombieDolphiSN", 4, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDolphinrider", 3, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W13[] = { { "ZombieDolphiSN", 4, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDolphiSN", 3, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L042_W14[] = { { "ZombieDolphiSN", 4, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDolphinrider", 3, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelWaveConfig MG_L042_WAVES[] = {
	{ MG_L006_W1, 0, 0 },
	{ MG_L042_W2, 1, 0 },
	{ MG_L042_W3, 2, 0 },
	{ MG_L042_W4, 3, 0 },
	{ MG_L042_W5, 3, 0 },
	{ MG_L042_W6, 3, 0 },
	{ MG_L042_W7, 5, 0 },
	{ MG_L042_W8, 5, 0 },
	{ MG_L042_W9, 5, 0 },
	{ MG_L042_W10, 6, 0 },
	{ MG_L042_W11, 6, 0 },
	{ MG_L042_W12, 5, 0 },
	{ MG_L042_W13, 6, 0 },
	{ MG_L042_W14, 6, 0 },
};

/* ---- [43] 僵尸快跑 2 | MiniGames_Level13_2 | Choose | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L043_W1[] = { { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W3[] = { { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W4[] = { { "ZombiePogo", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W5[] = { { "ZombiePogo", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W6[] = { { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W7[] = { { "ZombiePaper", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W8[] = { { "ZombiePaper", -1, 3 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W9[] = { { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W10[] = { { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W12[] = { { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W13[] = { { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W14[] = { { "ZombiePogoJackson", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W15[] = { { "ZombiePaper", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W16[] = { { "ZombiePogo", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W17[] = { { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W18[] = { { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W19[] = { { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W20[] = { { "ZombiePaper", -1, 3 }, { "ZombiePaperball", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L043_W21[] = { { "ZombiePaper", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelWaveConfig MG_L043_WAVES[] = {
	{ MG_L043_W1, 1, 0 },
	{ MG_L043_W1, 1, 0 },
	{ MG_L043_W3, 1, 0 },
	{ MG_L043_W4, 2, 0 },
	{ MG_L043_W5, 2, 0 },
	{ MG_L043_W6, 2, 0 },
	{ MG_L043_W7, 3, 0 },
	{ MG_L043_W8, 2, 0 },
	{ MG_L043_W9, 3, 0 },
	{ MG_L043_W10, 3, 0 },
	{ MG_L043_W9, 3, 0 },
	{ MG_L043_W12, 4, 0 },
	{ MG_L043_W13, 4, 0 },
	{ MG_L043_W14, 5, 0 },
	{ MG_L043_W15, 4, 0 },
	{ MG_L043_W16, 4, 0 },
	{ MG_L043_W17, 5, 0 },
	{ MG_L043_W18, 5, 0 },
	{ MG_L043_W19, 5, 0 },
	{ MG_L043_W20, 4, 0 },
	{ MG_L043_W21, 6, 0 },
};

/* ---- [44] 僵尸快跑 3 | MiniGames_Level13_3 | Choose | BackyardFull | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L044_W1[] = { { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W4[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W5[] = { { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W6[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W7[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W8[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W10[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W12[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W13[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W14[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W15[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W16[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W17[] = { { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W18[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W19[] = { { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W20[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W21[] = { { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W22[] = { { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W23[] = { { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W24[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W25[] = { { "ZombieDolphinrider", -1, 4 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W26[] = { { "ZombieDolphinrider", -1, 4 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W27[] = { { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L044_W28[] = { { "ZombieDolphinrider", -1, 4 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDolphiSN", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieBalloonColour", -1, 3 } };
static const TowerDefenseLevelWaveConfig MG_L044_WAVES[] = {
	{ MG_L044_W1, 1, 0 },
	{ MG_L029_W6, 1, 0 },
	{ MG_L029_W9, 1, 0 },
	{ MG_L044_W4, 2, 0 },
	{ MG_L044_W5, 1, 0 },
	{ MG_L044_W6, 2, 0 },
	{ MG_L044_W7, 3, 0 },
	{ MG_L044_W8, 2, 0 },
	{ MG_L044_W7, 3, 0 },
	{ MG_L044_W10, 2, 0 },
	{ MG_L044_W7, 3, 0 },
	{ MG_L044_W12, 4, 0 },
	{ MG_L044_W13, 4, 0 },
	{ MG_L044_W14, 5, 0 },
	{ MG_L044_W15, 5, 0 },
	{ MG_L044_W16, 4, 0 },
	{ MG_L044_W17, 5, 0 },
	{ MG_L044_W18, 6, 0 },
	{ MG_L044_W19, 4, 0 },
	{ MG_L044_W20, 6, 0 },
	{ MG_L044_W21, 6, 0 },
	{ MG_L044_W22, 5, 0 },
	{ MG_L044_W23, 6, 0 },
	{ MG_L044_W24, 6, 0 },
	{ MG_L044_W25, 6, 0 },
	{ MG_L044_W26, 6, 0 },
	{ MG_L044_W27, 6, 0 },
	{ MG_L044_W28, 6, 0 },
};

/* ---- [45] 僵尸快跑 4 | MiniGames_Level13_4 | Choose | Roof | 40 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L045_W1[] = { { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W2[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W3[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W4[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W5[] = { { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W6[] = { { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W7[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W8[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W9[] = { { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W10[] = { { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieBungi", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W11[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieBungi", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W12[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W13[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W14[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W15[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 4 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W16[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieBungi", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W17[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W18[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 4 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W19[] = { { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieBungi", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W20[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W21[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W23[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 4 }, { "ZombieBungi", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W24[] = { { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W25[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W27[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 4 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W28[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W29[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W30[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 4 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W31[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 4 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W32[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 4 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W33[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W34[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W35[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 1 }, { "ZombieBungi", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W36[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W37[] = { { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W38[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 4 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W39[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombiePogo", -1, 4 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieFootballGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L045_W40[] = { { "ZombieSleeper", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 5 }, { "ZombieBungi", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieFootballGargantuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L045_WAVES[] = {
	{ MG_L045_W1, 1, 0 },
	{ MG_L045_W2, 2, 0 },
	{ MG_L045_W3, 2, 0 },
	{ MG_L045_W4, 2, 0 },
	{ MG_L045_W5, 3, 0 },
	{ MG_L045_W6, 3, 0 },
	{ MG_L045_W7, 2, 0 },
	{ MG_L045_W8, 4, 0 },
	{ MG_L045_W9, 5, 0 },
	{ MG_L045_W10, 5, 0 },
	{ MG_L045_W11, 5, 0 },
	{ MG_L045_W12, 5, 0 },
	{ MG_L045_W13, 6, 0 },
	{ MG_L045_W14, 6, 0 },
	{ MG_L045_W15, 5, 0 },
	{ MG_L045_W16, 6, 0 },
	{ MG_L045_W17, 7, 0 },
	{ MG_L045_W18, 6, 0 },
	{ MG_L045_W19, 8, 0 },
	{ MG_L045_W20, 8, 0 },
	{ MG_L045_W21, 8, 0 },
	{ MG_L045_W17, 7, 0 },
	{ MG_L045_W23, 7, 0 },
	{ MG_L045_W24, 7, 0 },
	{ MG_L045_W25, 7, 0 },
	{ MG_L045_W25, 7, 0 },
	{ MG_L045_W27, 7, 0 },
	{ MG_L045_W28, 6, 0 },
	{ MG_L045_W29, 7, 0 },
	{ MG_L045_W30, 8, 0 },
	{ MG_L045_W31, 7, 0 },
	{ MG_L045_W32, 7, 0 },
	{ MG_L045_W33, 8, 0 },
	{ MG_L045_W34, 8, 0 },
	{ MG_L045_W35, 7, 0 },
	{ MG_L045_W36, 8, 0 },
	{ MG_L045_W37, 8, 0 },
	{ MG_L045_W38, 8, 0 },
	{ MG_L045_W39, 8, 0 },
	{ MG_L045_W40, 8, 0 },
};

/* ---- [46] 僵尸快跑 5 | MiniGames_Level13_5 | Choose | TreasureIslandFrontLawnNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L046_W1[] = { { "ZombieZamboniGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W3[] = { { "ZombieNormal", -1, 5 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W4[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W10[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W12[] = { { "ZombiePogoJackson", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W14[] = { { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W15[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombieSkeleton", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W16[] = { { "ZombieFootball", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W17[] = { { "ZombiePogoJackson", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieSkeleton", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W18[] = { { "ZombieNormal", -1, 5 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombiePaper", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W19[] = { { "ZombiePogoJackson", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W20[] = { { "ZombiePogoJackson", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W21[] = { { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W22[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W23[] = { { "ZombieCaptain", -1, 2 }, { "ZombieImpDiggerSpike", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W24[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W25[] = { { "ZombieCaptain", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W26[] = { { "ZombiePogoJackson", -1, 3 }, { "ZombieSkeleton", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L046_W28[] = { { "ZombieDiscoGargantuar", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 3 } };
static const TowerDefenseLevelWaveConfig MG_L046_WAVES[] = {
	{ MG_L046_W1, 1, 0 },
	{ MG_L031_W1, 1, 0 },
	{ MG_L046_W3, 2, 0 },
	{ MG_L046_W4, 2, 0 },
	{ MG_L046_W5, 3, 0 },
	{ MG_L046_W6, 4, 0 },
	{ MG_L046_W7, 3, 0 },
	{ MG_L046_W8, 3, 0 },
	{ MG_L046_W9, 2, 0 },
	{ MG_L046_W10, 3, 0 },
	{ MG_L046_W11, 5, 0 },
	{ MG_L046_W12, 3, 0 },
	{ MG_L046_W12, 3, 0 },
	{ MG_L046_W14, 4, 0 },
	{ MG_L046_W15, 3, 0 },
	{ MG_L046_W16, 3, 0 },
	{ MG_L046_W17, 5, 0 },
	{ MG_L046_W18, 4, 0 },
	{ MG_L046_W19, 3, 0 },
	{ MG_L046_W20, 4, 0 },
	{ MG_L046_W21, 3, 0 },
	{ MG_L046_W22, 3, 0 },
	{ MG_L046_W23, 3, 0 },
	{ MG_L046_W24, 4, 0 },
	{ MG_L046_W25, 3, 0 },
	{ MG_L046_W26, 3, 0 },
	{ MG_L046_W26, 3, 0 },
	{ MG_L046_W28, 4, 0 },
};

/* ---- [47] 僵尸快跑 6 | MiniGames_Level13_6 | Choose | UndeadVillageHalfLawn | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L047_W1[] = { { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W2[] = { { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W4[] = { { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W6[] = { { "ZombiePaper", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W8[] = { { "ZombieGhost", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W9[] = { { "ZombiePaperball", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W10[] = { { "ZombiePaper", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W11[] = { { "ZombiePogo", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W13[] = { { "ZombieFootball", -1, 2 }, { "ZombieNecromancerB", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W15[] = { { "ZombiePaper", -1, 3 }, { "ZombieGhost", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W16[] = { { "ZombiePaperball", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W17[] = { { "ZombieNecromancerB", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W18[] = { { "ZombiePaper", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W21[] = { { "ZombieNecromancerB", -1, 2 }, { "ZombieGhost", -1, 3 }, { "ZombiePaperball", -1, 2 }, { "ZombiePogo", -1, 4 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W22[] = { { "ZombieDiscopaper", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W23[] = { { "ZombieFootball", -1, 3 }, { "ZombieGhost", -1, 4 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W24[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaperball", -1, 3 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W25[] = { { "ZombiePogoball", -1, 4 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieGhost", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W27[] = { { "ZombiePogoball", -1, 4 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieGhost", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L047_W28[] = { { "ZombiePogoball", -1, 4 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieGhost", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelWaveConfig MG_L047_WAVES[] = {
	{ MG_L047_W1, 1, 0 },
	{ MG_L047_W2, 1, 0 },
	{ MG_L047_W1, 1, 0 },
	{ MG_L047_W4, 1, 0 },
	{ MG_L047_W1, 1, 0 },
	{ MG_L047_W6, 2, 0 },
	{ MG_L032_W3, 2, 0 },
	{ MG_L047_W8, 2, 0 },
	{ MG_L047_W9, 2, 0 },
	{ MG_L047_W10, 2, 0 },
	{ MG_L047_W11, 3, 0 },
	{ MG_L047_W11, 3, 0 },
	{ MG_L047_W13, 2, 0 },
	{ MG_L047_W13, 2, 0 },
	{ MG_L047_W15, 3, 0 },
	{ MG_L047_W16, 3, 0 },
	{ MG_L047_W17, 3, 0 },
	{ MG_L047_W18, 3, 0 },
	{ MG_L047_W18, 3, 0 },
	{ MG_L047_W18, 3, 0 },
	{ MG_L047_W21, 5, 0 },
	{ MG_L047_W22, 3, 0 },
	{ MG_L047_W23, 4, 0 },
	{ MG_L047_W24, 3, 0 },
	{ MG_L047_W25, 5, 0 },
	{ MG_L047_W25, 5, 0 },
	{ MG_L047_W27, 5, 0 },
	{ MG_L047_W28, 7, 0 },
};
static const char *const MG_L047_CARDS[] = { "PlantApple" };

/* ---- [48] 锤僵尸 1 | MiniGames_Level14_1 | Preset | FrontlawnNight | 20 波 ---- */
static const TowerDefenseLevelWaveConfig MG_L048_WAVES[] = {
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
};
static const char *const MG_L048_CARDS[] = { "PlantSunMine", "PlantGraveMine", "PlantSnowShroom" };

/* ---- [49] 锤僵尸 2 | MiniGames_Level14_2 | Preset | FrontlawnNightBig | 30 波 ---- */
static const TowerDefenseLevelWaveConfig MG_L049_WAVES[] = {
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
};
static const char *const MG_L049_CARDS[] = { "PlantMagnetMine", "PlantGraveMine", "PlantJalaCherryBomb", "PlantIceShroom" };

/* ---- [50] 锤僵尸 3 | MiniGames_Level14_3 | Preset | UndeadVillageHalfLawn | 20 波 ---- */
static const TowerDefenseLevelWaveConfig MG_L050_WAVES[] = {
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
	{ MG_L006_W1, 0, 0 },
};
static const char *const MG_L050_CARDS[] = { "PlantGraveMine", "PlantHammerLight", "PlantHammerLight", "PlantHammerLight", "PlantPinata", "PlantPinata", "PlantSunBomb" };

/* ---- [51] 跳跳舞会 1 | MiniGames_Level16_1 | Choose | Roof | 20 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L051_W3[] = { { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W6[] = { { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W7[] = { { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W8[] = { { "ZombiePogo", -1, 4 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W10[] = { { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W11[] = { { "ZombiePogo", -1, 4 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W12[] = { { "ZombiePogo", -1, 4 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W13[] = { { "ZombiePogo", -1, 4 }, { "ZombiePogoJackson", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W14[] = { { "ZombiePogo", -1, 5 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W15[] = { { "ZombiePogo", -1, 5 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W16[] = { { "ZombiePogo", -1, 5 }, { "ZombiePogoJackson", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W17[] = { { "ZombiePogo", -1, 5 }, { "ZombiePogoJackson", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W18[] = { { "ZombiePogo", -1, 6 }, { "ZombiePogoJackson", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W19[] = { { "ZombiePogo", -1, 6 }, { "ZombiePogoJackson", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L051_W20[] = { { "ZombiePogo", -1, 6 }, { "ZombiePogoJackson", -1, 6 } };
static const TowerDefenseLevelWaveConfig MG_L051_WAVES[] = {
	{ MG_L043_W3, 1, 0 },
	{ MG_L043_W3, 1, 0 },
	{ MG_L051_W3, 1, 0 },
	{ MG_L051_W3, 1, 0 },
	{ MG_L051_W3, 1, 0 },
	{ MG_L051_W6, 1, 0 },
	{ MG_L051_W7, 2, 0 },
	{ MG_L051_W8, 2, 0 },
	{ MG_L051_W7, 2, 0 },
	{ MG_L051_W10, 2, 0 },
	{ MG_L051_W11, 2, 0 },
	{ MG_L051_W12, 2, 0 },
	{ MG_L051_W13, 2, 0 },
	{ MG_L051_W14, 2, 0 },
	{ MG_L051_W15, 2, 0 },
	{ MG_L051_W16, 2, 0 },
	{ MG_L051_W17, 2, 0 },
	{ MG_L051_W18, 2, 0 },
	{ MG_L051_W19, 2, 0 },
	{ MG_L051_W20, 2, 0 },
};

/* ---- [52] 跳跳舞会 2 | MiniGames_Level16_2 | Choose | RoofNight | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L052_W4[] = { { "ZombiePogoball", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W5[] = { { "ZombiePogoball", -1, 1 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W6[] = { { "ZombiePogoball", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W7[] = { { "ZombiePogoball", -1, 2 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W8[] = { { "ZombiePogoball", -1, 3 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W9[] = { { "ZombiePogo", -1, 4 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W10[] = { { "ZombieChess", -1, 1 }, { "ZombiePogo", -1, 4 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W11[] = { { "ZombieChess", -1, 1 }, { "ZombiePogo", -1, 5 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W12[] = { { "ZombieChess", -1, 1 }, { "ZombiePogo", -1, 5 }, { "ZombiePogoball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W13[] = { { "ZombieChess", -1, 1 }, { "ZombiePogo", -1, 6 }, { "ZombiePogoball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W14[] = { { "ZombieChess", -1, 1 }, { "ZombiePogo", -1, 6 }, { "ZombiePogoball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W15[] = { { "ZombieChess", -1, 1 }, { "ZombiePogo", -1, 7 }, { "ZombiePogoball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W16[] = { { "ZombieChess", -1, 2 }, { "ZombiePogo", -1, 7 }, { "ZombiePogoball", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W17[] = { { "ZombieChess", -1, 1 }, { "ZombiePogo", -1, 7 }, { "ZombiePogoball", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W18[] = { { "ZombieChess", -1, 2 }, { "ZombiePogo", -1, 8 }, { "ZombiePogoball", -1, 7 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W19[] = { { "ZombieChess", -1, 2 }, { "ZombiePogo", -1, 8 }, { "ZombiePogoball", -1, 8 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W20[] = { { "ZombieChess", -1, 3 }, { "ZombiePogo", -1, 8 }, { "ZombiePogoball", -1, 8 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W21[] = { { "ZombieChess", -1, 3 }, { "ZombiePogo", -1, 9 }, { "ZombiePogoball", -1, 8 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W22[] = { { "ZombieChess", -1, 3 }, { "ZombiePogo", -1, 9 }, { "ZombiePogoball", -1, 9 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W23[] = { { "ZombieChess", -1, 3 }, { "ZombiePogo", -1, 10 }, { "ZombiePogoball", -1, 9 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W24[] = { { "ZombieChess", -1, 3 }, { "ZombiePogo", -1, 10 }, { "ZombiePogoball", -1, 10 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W25[] = { { "ZombieChess", -1, 4 }, { "ZombiePogo", -1, 11 }, { "ZombiePogoball", -1, 10 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W26[] = { { "ZombieChess", -1, 4 }, { "ZombiePogo", -1, 11 }, { "ZombiePogoball", -1, 11 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W27[] = { { "ZombieChess", -1, 4 }, { "ZombiePogo", -1, 12 }, { "ZombiePogoball", -1, 11 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W28[] = { { "ZombieChess", -1, 4 }, { "ZombiePogo", -1, 12 }, { "ZombiePogoball", -1, 12 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W29[] = { { "ZombieChess", -1, 4 }, { "ZombiePogo", -1, 13 }, { "ZombiePogoball", -1, 13 } };
static const TowerDefenseLevelSpawnConfig MG_L052_W30[] = { { "ZombieChess", -1, 5 }, { "ZombiePogo", -1, 15 }, { "ZombiePogoball", -1, 15 } };
static const TowerDefenseLevelWaveConfig MG_L052_WAVES[] = {
	{ MG_L051_W3, 1, 0 },
	{ MG_L051_W3, 1, 0 },
	{ MG_L051_W3, 1, 0 },
	{ MG_L052_W4, 2, 0 },
	{ MG_L052_W5, 2, 0 },
	{ MG_L052_W6, 2, 0 },
	{ MG_L052_W7, 2, 0 },
	{ MG_L052_W8, 2, 0 },
	{ MG_L052_W9, 2, 0 },
	{ MG_L052_W10, 3, 0 },
	{ MG_L052_W11, 3, 0 },
	{ MG_L052_W12, 3, 0 },
	{ MG_L052_W13, 3, 0 },
	{ MG_L052_W14, 3, 0 },
	{ MG_L052_W15, 3, 0 },
	{ MG_L052_W16, 3, 0 },
	{ MG_L052_W17, 3, 0 },
	{ MG_L052_W18, 3, 0 },
	{ MG_L052_W19, 3, 0 },
	{ MG_L052_W20, 3, 0 },
	{ MG_L052_W21, 3, 0 },
	{ MG_L052_W22, 3, 0 },
	{ MG_L052_W23, 3, 0 },
	{ MG_L052_W24, 3, 0 },
	{ MG_L052_W25, 3, 0 },
	{ MG_L052_W26, 3, 0 },
	{ MG_L052_W27, 3, 0 },
	{ MG_L052_W28, 3, 0 },
	{ MG_L052_W29, 3, 0 },
	{ MG_L052_W30, 3, 0 },
};

/* ---- [53] 跳跳舞会 3 | MiniGames_Level16_3 | Choose | Chess | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L053_W5[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W6[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W7[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W8[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W9[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W11[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W12[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W13[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePogoball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W14[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombiePogoball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W15[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W16[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W17[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePogoball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W18[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombiePogoball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W19[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePogoball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W20[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePogoball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W21[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W22[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombiePogoball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W23[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W24[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 4 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W25[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePogoball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W26[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieChess", -1, 2 }, { "ZombiePogoball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W27[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombiePogo", -1, 4 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig MG_L053_W28[] = { { "ZombiePolevaulter", -1, 6 }, { "ZombiePogo", -1, 6 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieChess", -1, 3 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelWaveConfig MG_L053_WAVES[] = {
	{ MG_L045_W1, 1, 0 },
	{ MG_L043_W3, 1, 0 },
	{ MG_L051_W3, 1, 0 },
	{ MG_L051_W3, 1, 0 },
	{ MG_L053_W5, 3, 0 },
	{ MG_L053_W6, 3, 0 },
	{ MG_L053_W7, 4, 0 },
	{ MG_L053_W8, 3, 0 },
	{ MG_L053_W9, 4, 0 },
	{ MG_L053_W10, 3, 0 },
	{ MG_L053_W11, 4, 0 },
	{ MG_L053_W12, 3, 0 },
	{ MG_L053_W13, 4, 0 },
	{ MG_L053_W14, 5, 0 },
	{ MG_L053_W15, 4, 0 },
	{ MG_L053_W16, 5, 0 },
	{ MG_L053_W17, 4, 0 },
	{ MG_L053_W18, 5, 0 },
	{ MG_L053_W19, 4, 0 },
	{ MG_L053_W20, 4, 0 },
	{ MG_L053_W21, 4, 0 },
	{ MG_L053_W22, 5, 0 },
	{ MG_L053_W23, 4, 0 },
	{ MG_L053_W24, 5, 0 },
	{ MG_L053_W25, 4, 0 },
	{ MG_L053_W26, 5, 0 },
	{ MG_L053_W27, 4, 0 },
	{ MG_L053_W28, 5, 0 },
};

/* ---- [54] 僵王博士的复仇 1 | MiniGames_Level17_1 | Conveyor | Frontlawn | 1 波 ---- */
static const TowerDefenseLevelSpawnConfig MG_L054_W1[] = { { "ZombieBoss", -1, 1 } };
static const TowerDefenseLevelWaveConfig MG_L054_WAVES[] = {
	{ MG_L054_W1, 1, 0 },
};

/* ---- [55] 僵王博士的复仇 2 | MiniGames_Level17_2 | Conveyor | FrontlawnNight | 1 波 ---- */
static const TowerDefenseLevelWaveConfig MG_L055_WAVES[] = {
	{ MG_L054_W1, 1, 0 },
};

/* ---- [56] 僵王博士的复仇 3 | MiniGames_Level17_3 | Conveyor | Backyard | 1 波 ---- */
static const TowerDefenseLevelWaveConfig MG_L056_WAVES[] = {
	{ MG_L006_W1, 0, 0 },
};

/* ---- [57] 僵王博士的复仇 4 | MiniGames_Level17_4 | Conveyor | BackyardNight | 1 波 ---- */
static const TowerDefenseLevelWaveConfig MG_L057_WAVES[] = {
	{ MG_L006_W1, 0, 0 },
};

static const TowerDefenseLevelConfig MINIGAME_LEVELS[] = {
	/* [0] 植物僵尸 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level1_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalPeaShooterSingle", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    MG_L000_WAVES, 14 } },
	/* [1] 植物僵尸 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level1_2", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieImpPuffShroom", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    MG_L001_WAVES, 21 } },
	/* [2] 植物僵尸 3 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level1_3", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalPeaShooterSingle", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L002_WAVES, 21 } },
	/* [3] 植物僵尸 4 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level1_4", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalPeaShooter", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L003_WAVES, 28 } },
	/* [4] 植物僵尸 5 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level1_5", "Roof", "Roof", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalCabbagepult", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L004_WAVES, 21 } },
	/* [5] 植物僵尸 6 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level1_6", "RoofNight", "RoofNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalMelonpult", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L005_WAVES, 28 } },
	/* [6] 植物僵尸 7 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level1_7", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalMelonpult", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L006_WAVES, 21 } },
	/* [7] 植物僵尸 8 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level1_8", "Vampire", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFootballFumeShroom", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L007_WAVES, 28 } },
	/* [8] 植物僵尸 9 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level1_9", "TreasureIslandBackyard", "Frontlawn", "GeneralPlant",
	  { 0, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalGatlingPea", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L008_WAVES, 28 } },
	/* [9] 植物僵尸 10 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level1_10", "UndeadVillageHalfLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L009_WAVES, 28 } },
	/* [10] 坚果保龄球 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level2_1", "Frontlawn", "Loonboon", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L010_WAVES, 14 } },
	/* [11] 坚果保龄球 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level2_2", "FrontlawnNightDeep", "Loonboon", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 10.0000f, 10.0000f, 20.0000f,
	    MG_L011_WAVES, 21 } },
	/* [12] 坚果保龄球 3 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level2_3", "FrontlawnBig", "Loonboon", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L012_WAVES, 28 } },
	/* [13] 老虎机 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level3_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L013_WAVES, 28 } },
	/* [14] 老虎机 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level3_2", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L014_WAVES, 28 } },
	/* [15] 种子雨 1 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level4_1", "Backyard", "Backyard", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L015_WAVES, 21 } },
	/* [16] 种子雨 2 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level4_2", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L016_WAVES, 28 } },
	/* [17] 种子雨 3 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level4_3", "TreasureIslandBackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L017_WAVES, 21 } },
	/* [18] 宝石迷阵 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level5_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 0.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L018_WAVES, 42 } },
	/* [19] 宝石迷阵 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level5_2", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 0, 0.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L019_WAVES, 42 } },
	/* [20] 隐形食脑者 1 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level6_1", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L020_WAVES, 21 } },
	/* [21] 隐形食脑者 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level6_2", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L021_WAVES, 21 } },
	/* [22] 隐形食脑者 3 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level6_3", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L022_WAVES, 28 } },
	/* [23] 观星 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level7_1", "FrontlawnNight", "Loonboon", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 5.0000f, 0.2000f, 0.3000f, 10.0000f, 10.0000f, 20.0000f,
	    MG_L023_WAVES, 20 } },
	/* [24] 观星 2 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level7_2", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L024_WAVES, 20 } },
	/* [25] 观星 3 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level7_3", "TreasureIslandFrontLawn", "Loonboon", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L025_WAVES, 21 } },
	/* [26] 观星 4 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level7_4", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 400.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L026_WAVES, 21 } },
	/* [27] 观星 5 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level7_5", "UndeadVillageLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L027_WAVES, 21 } },
	/* [28] 观星 6 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level7_6", "FrontlawnNightBig", "Loonboon", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 10.0000f, 15.0000f, 20.0000f,
	    MG_L028_WAVES, 21 } },
	/* [29] 小僵尸大麻烦 1 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level9_1", "Backyard", "Loonboon", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "", 7.0000f, 0.2500f, 0.3000f, 10.0000f, 5.0000f, 20.0000f,
	    MG_L029_WAVES, 21 } },
	/* [30] 小僵尸大麻烦 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level9_2", "FrontlawnBig", "Loonboon", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L030_WAVES, 28 } },
	/* [31] 小僵尸大麻烦 3 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level9_3", "BackyardFull", "Backyard", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 6.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L031_WAVES, 30 } },
	/* [32] 小僵尸大麻烦 4 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level9_4", "RoofNight", "Loonboon", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L032_WAVES, 28 } },
	/* [33] 小僵尸大麻烦 5 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level9_5", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 1, 700.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L033_WAVES, 28 } },
	/* [34] 保护传送门 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level10_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    MG_L034_WAVES, 21 } },
	/* [35] 保护传送门 2 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level10_2", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L035_WAVES, 21 } },
	/* [36] 保护传送门 3 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level10_3", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    MG_L036_WAVES, 28 } },
	/* [37] 排山倒海 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level11_1", "Roof", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 0.0000f, 10.0000f, 20.0000f,
	    MG_L037_WAVES, 22 } },
	/* [38] 排山倒海 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level11_2", "RoofNight", "UltimateBattle", "GeneralPlant",
	  { 0, 0.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 0.0000f, 10.0000f, 20.0000f,
	    MG_L038_WAVES, 22 } },
	/* [39] 排山倒海 3 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level11_3", "BackyardFull", "UltimateBattle", "GeneralPlant",
	  { 0, 0.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 0.0000f, 10.0000f, 20.0000f,
	    MG_L039_WAVES, 22 } },
	/* [40] 排山倒海 4 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level11_4", "BackyardNightFull", "UltimateBattle", "GeneralPlant",
	  { 0, 0.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 0.0000f, 10.0000f, 20.0000f,
	    MG_L040_WAVES, 22 } },
	/* [41] 排山倒海 5 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level11_5", "Heaven", "UltimateBattle", "GeneralPlant",
	  { 1, 900.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 0.0000f, 10.0000f, 20.0000f,
	    MG_L041_WAVES, 22 } },
	/* [42] 僵尸快跑 1 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level13_1", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L042_WAVES, 14 } },
	/* [43] 僵尸快跑 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level13_2", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 400.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    MG_L043_WAVES, 21 } },
	/* [44] 僵尸快跑 3 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level13_3", "BackyardFull", "Loonboon", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L044_WAVES, 28 } },
	/* [45] 僵尸快跑 4 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level13_4", "Roof", "UltimateBattle", "GeneralPlant",
	  { 1, 400.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    MG_L045_WAVES, 40 } },
	/* [46] 僵尸快跑 5 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level13_5", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L046_WAVES, 28 } },
	/* [47] 僵尸快跑 6 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level13_6", "UndeadVillageHalfLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 600.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L047_WAVES, 28 } },
	/* [48] 锤僵尸 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level14_1", "FrontlawnNight", "Loonboon", "GeneralPlant",
	  { 0, 100.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 20.0000f, 0.0000f, 0.0000f, 5.0000f, 3.0000f, 30.0000f,
	    MG_L048_WAVES, 20 } },
	/* [49] 锤僵尸 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level14_2", "FrontlawnNightBig", "Loonboon", "GeneralPlant",
	  { 1, 0.0000f, 13.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 15.0000f, 0.0000f, 0.0000f, 3.0000f, 3.0000f, 30.0000f,
	    MG_L049_WAVES, 30 } },
	/* [50] 锤僵尸 3 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level14_3", "UndeadVillageHalfLawn", "Loonboon", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 20.0000f, 0.2500f, 0.1500f, 5.0000f, 15.0000f, 20.0000f,
	    MG_L050_WAVES, 20 } },
	/* [51] 跳跳舞会 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level16_1", "Roof", "Roof", "GeneralPlantNoLeaf",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L051_WAVES, 20 } },
	/* [52] 跳跳舞会 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level16_2", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    MG_L052_WAVES, 30 } },
	/* [53] 跳跳舞会 3 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level16_3", "Chess", "UltimateBattle", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    MG_L053_WAVES, 28 } },
	/* [54] 僵王博士的复仇 1 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level17_1", "Frontlawn", "BrainiacManiac", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "", 1.0000f, 0.4500f, 0.5000f, 1.0000f, 10.0000f, 25.0000f,
	    MG_L054_WAVES, 1 } },
	/* [55] 僵王博士的复仇 2 */
	{ 0, 0x1F, 0x1F, "MiniGames_Level17_2", "FrontlawnNight", "BrainiacManiac", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "", 1.0000f, 0.4500f, 0.5000f, 1.0000f, 10.0000f, 25.0000f,
	    MG_L055_WAVES, 1 } },
	/* [56] 僵王博士的复仇 3 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level17_3", "Backyard", "BrainiacManiac", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "", 1.0000f, 0.2500f, 0.3000f, 1.0000f, 10.0000f, 20.0000f,
	    MG_L056_WAVES, 1 } },
	/* [57] 僵王博士的复仇 4 */
	{ 0, 0x3F, 0x3F, "MiniGames_Level17_4", "BackyardNight", "BrainiacManiac", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "", 1.0000f, 0.2500f, 0.3000f, 1.0000f, 10.0000f, 20.0000f,
	    MG_L057_WAVES, 1 } },
};
#define MINIGAME_LEVEL_COUNT 58

static const MinigameDeck MINIGAME_DECKS[] = {
	{ "MiniGames_Level1_1", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_2", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_3", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_4", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_5", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_6", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_7", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_8", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_9", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level1_10", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level2_1", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level2_2", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level2_3", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level3_1", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level3_2", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level4_1", "Rain", MG_L000_CARDS, 0 },
	{ "MiniGames_Level4_2", "Rain", MG_L000_CARDS, 0 },
	{ "MiniGames_Level4_3", "Rain", MG_L000_CARDS, 0 },
	{ "MiniGames_Level5_1", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level5_2", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level6_1", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level6_2", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level6_3", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level7_1", "Choose", MG_L023_CARDS, 1 },
	{ "MiniGames_Level7_2", "Choose", MG_L024_CARDS, 1 },
	{ "MiniGames_Level7_3", "Choose", MG_L025_CARDS, 1 },
	{ "MiniGames_Level7_4", "Choose", MG_L026_CARDS, 1 },
	{ "MiniGames_Level7_5", "Choose", MG_L027_CARDS, 1 },
	{ "MiniGames_Level7_6", "Choose", MG_L028_CARDS, 6 },
	{ "MiniGames_Level9_1", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level9_2", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level9_3", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level9_4", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level9_5", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level10_1", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level10_2", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level10_3", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level11_1", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level11_2", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level11_3", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level11_4", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level11_5", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level13_1", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level13_2", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level13_3", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level13_4", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level13_5", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level13_6", "Choose", MG_L047_CARDS, 1 },
	{ "MiniGames_Level14_1", "Preset", MG_L048_CARDS, 3 },
	{ "MiniGames_Level14_2", "Preset", MG_L049_CARDS, 4 },
	{ "MiniGames_Level14_3", "Preset", MG_L050_CARDS, 7 },
	{ "MiniGames_Level16_1", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level16_2", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level16_3", "Choose", MG_L000_CARDS, 0 },
	{ "MiniGames_Level17_1", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level17_2", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level17_3", "Conveyor", MG_L000_CARDS, 0 },
	{ "MiniGames_Level17_4", "Conveyor", MG_L000_CARDS, 0 },
};
#define MINIGAME_DECK_COUNT 58
/* v125 兼容名：app_seed_capacity() 仍用这个名字取卡表数量 */
#define MINIGAME_PRESET_DECKS MINIGAME_DECKS
#define MINIGAME_PRESET_DECK_COUNT MINIGAME_DECK_COUNT

static const MinigameReward MINIGAME_REWARDS[] = {
	{ "MiniGames_Level1_1", "Coin", 2000, "" },
	{ "MiniGames_Level1_2", "Coin", 2000, "" },
	{ "MiniGames_Level1_3", "Coin", 2000, "" },
	{ "MiniGames_Level1_4", "Coin", 2000, "" },
	{ "MiniGames_Level1_5", "Coin", 2000, "" },
	{ "MiniGames_Level1_6", "Coin", 2000, "" },
	{ "MiniGames_Level1_7", "Coin", 2000, "" },
	{ "MiniGames_Level1_8", "Coin", 2000, "" },
	{ "MiniGames_Level1_9", "Coin", 2000, "" },
	{ "MiniGames_Level1_10", "Coin", 2000, "" },
	{ "MiniGames_Level2_1", "Coin", 2000, "" },
	{ "MiniGames_Level2_2", "Coin", 2000, "" },
	{ "MiniGames_Level2_3", "Coin", 2000, "" },
	{ "MiniGames_Level3_1", "Coin", 0, "" },
	{ "MiniGames_Level3_2", "Coin", 0, "" },
	{ "MiniGames_Level4_1", "Coin", 2000, "" },
	{ "MiniGames_Level4_2", "Coin", 2000, "" },
	{ "MiniGames_Level4_3", "Coin", 2000, "" },
	{ "MiniGames_Level5_1", "Coin", 0, "" },
	{ "MiniGames_Level5_2", "Coin", 0, "" },
	{ "MiniGames_Level6_1", "Coin", 2000, "" },
	{ "MiniGames_Level6_2", "Coin", 2000, "" },
	{ "MiniGames_Level6_3", "Coin", 2000, "" },
	{ "MiniGames_Level7_1", "Coin", 2000, "" },
	{ "MiniGames_Level7_2", "Coin", 2000, "" },
	{ "MiniGames_Level7_3", "Coin", 2000, "" },
	{ "MiniGames_Level7_4", "Coin", 2000, "" },
	{ "MiniGames_Level7_5", "Coin", 2000, "" },
	{ "MiniGames_Level7_6", "Coin", 2000, "" },
	{ "MiniGames_Level9_1", "Coin", 2000, "" },
	{ "MiniGames_Level9_2", "Coin", 2000, "" },
	{ "MiniGames_Level9_3", "Coin", 2000, "" },
	{ "MiniGames_Level9_4", "Coin", 2000, "" },
	{ "MiniGames_Level9_5", "Coin", 2000, "" },
	{ "MiniGames_Level10_1", "Coin", 2000, "" },
	{ "MiniGames_Level10_2", "Coin", 2000, "" },
	{ "MiniGames_Level10_3", "Coin", 2000, "" },
	{ "MiniGames_Level11_1", "Coin", 2000, "" },
	{ "MiniGames_Level11_2", "Coin", 2000, "" },
	{ "MiniGames_Level11_3", "Coin", 2000, "" },
	{ "MiniGames_Level11_4", "Coin", 2000, "" },
	{ "MiniGames_Level11_5", "Coin", 2000, "" },
	{ "MiniGames_Level13_1", "Coin", 2000, "" },
	{ "MiniGames_Level13_2", "Coin", 2000, "" },
	{ "MiniGames_Level13_3", "Coin", 2000, "" },
	{ "MiniGames_Level13_4", "Coin", 2000, "" },
	{ "MiniGames_Level13_5", "Coin", 2000, "" },
	{ "MiniGames_Level13_6", "Coin", 2000, "" },
	{ "MiniGames_Level14_1", "Coin", 2000, "" },
	{ "MiniGames_Level14_2", "Coin", 2000, "" },
	{ "MiniGames_Level14_3", "Coin", 2000, "" },
	{ "MiniGames_Level16_1", "Coin", 2000, "" },
	{ "MiniGames_Level16_2", "Coin", 2000, "" },
	{ "MiniGames_Level16_3", "Coin", 2000, "" },
	{ "MiniGames_Level17_1", "Coin", 2000, "" },
	{ "MiniGames_Level17_2", "Coin", 2000, "" },
	{ "MiniGames_Level17_3", "Coin", 2000, "" },
	{ "MiniGames_Level17_4", "Coin", 2000, "" },
};
#define MINIGAME_REWARD_COUNT 58

/* 与 MINIGAME_LEVELS 同序的 UI 真名（本地化优先，缺失回退 MODE_LEVELS_TAB0） */
static const char *const MINIGAME_LABELS[] = {
	"植物僵尸 1",
	"植物僵尸 2",
	"植物僵尸 3",
	"植物僵尸 4",
	"植物僵尸 5",
	"植物僵尸 6",
	"植物僵尸 7",
	"植物僵尸 8",
	"植物僵尸 9",
	"植物僵尸 10",
	"坚果保龄球 1",
	"坚果保龄球 2",
	"坚果保龄球 3",
	"老虎机 1",
	"老虎机 2",
	"种子雨 1",
	"种子雨 2",
	"种子雨 3",
	"宝石迷阵 1",
	"宝石迷阵 2",
	"隐形食脑者 1",
	"隐形食脑者 2",
	"隐形食脑者 3",
	"观星 1",
	"观星 2",
	"观星 3",
	"观星 4",
	"观星 5",
	"观星 6",
	"小僵尸大麻烦 1",
	"小僵尸大麻烦 2",
	"小僵尸大麻烦 3",
	"小僵尸大麻烦 4",
	"小僵尸大麻烦 5",
	"保护传送门 1",
	"保护传送门 2",
	"保护传送门 3",
	"排山倒海 1",
	"排山倒海 2",
	"排山倒海 3",
	"排山倒海 4",
	"排山倒海 5",
	"僵尸快跑 1",
	"僵尸快跑 2",
	"僵尸快跑 3",
	"僵尸快跑 4",
	"僵尸快跑 5",
	"僵尸快跑 6",
	"锤僵尸 1",
	"锤僵尸 2",
	"锤僵尸 3",
	"跳跳舞会 1",
	"跳跳舞会 2",
	"跳跳舞会 3",
	"僵王博士的复仇 1",
	"僵王博士的复仇 2",
	"僵王博士的复仇 3",
	"僵王博士的复仇 4",
};
#define MINIGAME_LABEL_COUNT 58

/* 开局预置植物（屋顶花盆 / 小游戏关预置炮台等），按关卡名查表 */
static const TDPreplant MINIGAME_PREPLANTS[] = {
	{ "MiniGames_Level1_5", 0, 2, "PlantPot" },
	{ "MiniGames_Level1_5", 0, 1, "PlantPot" },
	{ "MiniGames_Level1_5", 0, 0, "PlantPot" },
	{ "MiniGames_Level1_5", 1, 0, "PlantPot" },
	{ "MiniGames_Level1_5", 1, 1, "PlantPot" },
	{ "MiniGames_Level1_5", 1, 2, "PlantPot" },
	{ "MiniGames_Level1_5", 2, 2, "PlantPot" },
	{ "MiniGames_Level1_5", 2, 1, "PlantPot" },
	{ "MiniGames_Level1_5", 2, 0, "PlantPot" },
	{ "MiniGames_Level1_5", 3, 0, "PlantPot" },
	{ "MiniGames_Level1_5", 3, 1, "PlantPot" },
	{ "MiniGames_Level1_5", 3, 2, "PlantPot" },
	{ "MiniGames_Level1_5", 4, 2, "PlantPot" },
	{ "MiniGames_Level1_5", 4, 1, "PlantPot" },
	{ "MiniGames_Level1_5", 4, 0, "PlantPot" },
	{ "MiniGames_Level1_6", 0, 0, "PlantPot" },
	{ "MiniGames_Level1_6", 1, 0, "PlantPot" },
	{ "MiniGames_Level1_6", 2, 0, "PlantPot" },
	{ "MiniGames_Level1_6", 3, 0, "PlantPot" },
	{ "MiniGames_Level1_6", 4, 0, "PlantPot" },
	{ "MiniGames_Level1_6", 0, 1, "PlantPot" },
	{ "MiniGames_Level1_6", 1, 1, "PlantPot" },
	{ "MiniGames_Level1_6", 2, 1, "PlantPot" },
	{ "MiniGames_Level1_6", 3, 1, "PlantPot" },
	{ "MiniGames_Level1_6", 4, 1, "PlantPot" },
	{ "MiniGames_Level1_6", 4, 2, "PlantPot" },
	{ "MiniGames_Level1_6", 3, 2, "PlantPot" },
	{ "MiniGames_Level1_6", 2, 2, "PlantPot" },
	{ "MiniGames_Level1_6", 1, 2, "PlantPot" },
	{ "MiniGames_Level1_6", 0, 2, "PlantPot" },
	{ "MiniGames_Level4_3", 4, 0, "PlantLilyPad" },
	{ "MiniGames_Level4_3", 3, 0, "PlantLilyPad" },
	{ "MiniGames_Level4_3", 4, 1, "PlantLilyPad" },
	{ "MiniGames_Level4_3", 3, 1, "PlantLilyPad" },
	{ "MiniGames_Level4_3", 0, 0, "PlantSunShroom" },
	{ "MiniGames_Level4_3", 1, 0, "PlantSunShroom" },
	{ "MiniGames_Level4_3", 2, 0, "PlantSunShroom" },
	{ "MiniGames_Level4_3", 3, 0, "PlantSunShroom" },
	{ "MiniGames_Level4_3", 4, 0, "PlantSunShroom" },
	{ "MiniGames_Level4_3", 4, 2, "PlantLilyPad" },
	{ "MiniGames_Level4_3", 3, 2, "PlantLilyPad" },
	{ "MiniGames_Level9_1", 2, 0, "PlantPeaLilyPad" },
	{ "MiniGames_Level9_1", 3, 0, "PlantPeaLilyPad" },
	{ "MiniGames_Level9_4", 0, 1, "PlantPot" },
	{ "MiniGames_Level9_4", 1, 2, "PlantPot" },
	{ "MiniGames_Level9_4", 1, 1, "PlantPot" },
	{ "MiniGames_Level9_4", 0, 2, "PlantPot" },
	{ "MiniGames_Level9_4", 2, 2, "PlantPot" },
	{ "MiniGames_Level9_4", 2, 1, "PlantPot" },
	{ "MiniGames_Level9_4", 3, 2, "PlantPot" },
	{ "MiniGames_Level9_4", 4, 1, "PlantPot" },
	{ "MiniGames_Level9_4", 4, 2, "PlantPot" },
	{ "MiniGames_Level9_4", 3, 1, "PlantPot" },
	{ "MiniGames_Level9_4", 0, 0, "PlantPot" },
	{ "MiniGames_Level9_4", 1, 0, "PlantPot" },
	{ "MiniGames_Level9_4", 2, 0, "PlantPot" },
	{ "MiniGames_Level9_4", 3, 0, "PlantPot" },
	{ "MiniGames_Level9_4", 4, 0, "PlantPot" },
	{ "MiniGames_Level9_5", 0, 0, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 1, 0, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 2, 0, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 3, 0, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 5, 0, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 4, 0, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 0, 1, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 1, 1, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 2, 1, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 3, 1, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 5, 1, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 4, 1, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 5, 2, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 4, 2, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 3, 2, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 2, 2, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 1, 2, "PlantLilyPad" },
	{ "MiniGames_Level9_5", 0, 2, "PlantLilyPad" },
	{ "MiniGames_Level10_2", 0, 0, "PlantLilyPad" },
	{ "MiniGames_Level10_2", 1, 0, "PlantLilyPad" },
	{ "MiniGames_Level10_2", 2, 0, "PlantLilyPad" },
	{ "MiniGames_Level10_2", 3, 0, "PlantLilyPad" },
	{ "MiniGames_Level10_2", 4, 0, "PlantLilyPad" },
	{ "MiniGames_Level10_2", 5, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_1", 0, 0, "PlantPot" },
	{ "MiniGames_Level11_1", 0, 1, "PlantPot" },
	{ "MiniGames_Level11_1", 0, 2, "PlantPot" },
	{ "MiniGames_Level11_1", 0, 3, "PlantPot" },
	{ "MiniGames_Level11_1", 0, 4, "PlantPot" },
	{ "MiniGames_Level11_1", 0, 5, "PlantPot" },
	{ "MiniGames_Level11_1", 0, 6, "PlantPot" },
	{ "MiniGames_Level11_1", 0, 7, "PlantPot" },
	{ "MiniGames_Level11_1", 1, 0, "PlantPot" },
	{ "MiniGames_Level11_1", 1, 1, "PlantPot" },
	{ "MiniGames_Level11_1", 1, 2, "PlantPot" },
	{ "MiniGames_Level11_1", 1, 3, "PlantPot" },
	{ "MiniGames_Level11_1", 1, 4, "PlantPot" },
	{ "MiniGames_Level11_1", 1, 5, "PlantPot" },
	{ "MiniGames_Level11_1", 1, 6, "PlantPot" },
	{ "MiniGames_Level11_1", 1, 7, "PlantPot" },
	{ "MiniGames_Level11_1", 2, 0, "PlantPot" },
	{ "MiniGames_Level11_1", 2, 1, "PlantPot" },
	{ "MiniGames_Level11_1", 2, 2, "PlantPot" },
	{ "MiniGames_Level11_1", 2, 3, "PlantPot" },
	{ "MiniGames_Level11_1", 2, 4, "PlantPot" },
	{ "MiniGames_Level11_1", 2, 5, "PlantPot" },
	{ "MiniGames_Level11_1", 2, 6, "PlantPot" },
	{ "MiniGames_Level11_1", 2, 7, "PlantPot" },
	{ "MiniGames_Level11_1", 3, 0, "PlantPot" },
	{ "MiniGames_Level11_1", 3, 1, "PlantPot" },
	{ "MiniGames_Level11_1", 3, 2, "PlantPot" },
	{ "MiniGames_Level11_1", 3, 3, "PlantPot" },
	{ "MiniGames_Level11_1", 3, 4, "PlantPot" },
	{ "MiniGames_Level11_1", 3, 5, "PlantPot" },
	{ "MiniGames_Level11_1", 3, 6, "PlantPot" },
	{ "MiniGames_Level11_1", 3, 7, "PlantPot" },
	{ "MiniGames_Level11_1", 4, 0, "PlantPot" },
	{ "MiniGames_Level11_1", 4, 1, "PlantPot" },
	{ "MiniGames_Level11_1", 4, 2, "PlantPot" },
	{ "MiniGames_Level11_1", 4, 3, "PlantPot" },
	{ "MiniGames_Level11_1", 4, 4, "PlantPot" },
	{ "MiniGames_Level11_1", 4, 5, "PlantPot" },
	{ "MiniGames_Level11_1", 4, 6, "PlantPot" },
	{ "MiniGames_Level11_1", 4, 7, "PlantPot" },
	{ "MiniGames_Level11_2", 0, 0, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 0, 1, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 0, 2, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 0, 3, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 0, 4, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 0, 5, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 0, 6, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 0, 7, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 4, 7, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 3, 7, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 2, 7, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 1, 7, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 2, 6, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 4, 6, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 1, 6, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 3, 6, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 1, 5, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 2, 5, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 3, 5, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 4, 5, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 4, 4, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 3, 4, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 2, 4, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 1, 4, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 1, 3, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 2, 3, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 3, 3, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 4, 3, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 4, 2, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 3, 2, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 4, 1, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 4, 0, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 3, 0, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 3, 1, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 2, 2, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 2, 1, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 2, 0, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 1, 0, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 1, 1, "PlantPuffPot" },
	{ "MiniGames_Level11_2", 1, 2, "PlantPuffPot" },
	{ "MiniGames_Level11_3", 0, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 0, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 0, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 0, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 0, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 1, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 1, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 1, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 1, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 1, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 2, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 2, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 2, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 2, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 2, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 3, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 3, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 3, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 3, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 3, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 4, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 4, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 4, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 4, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 4, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 5, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 5, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 5, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 5, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_3", 5, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 0, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 1, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 2, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 3, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 4, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 5, 0, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 5, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 4, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 3, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 2, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 1, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 0, 1, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 0, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 1, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 2, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 3, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 4, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 5, 2, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 5, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 4, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 3, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 2, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 1, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 0, 3, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 0, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 1, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 2, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 3, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 4, 4, "PlantLilyPad" },
	{ "MiniGames_Level11_4", 5, 4, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 0, 0, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 0, 1, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 0, 2, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 1, 2, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 1, 1, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 1, 0, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 2, 0, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 2, 1, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 2, 2, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 3, 2, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 3, 1, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 3, 0, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 4, 0, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 4, 1, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 4, 2, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 5, 2, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 5, 1, "PlantLilyPad" },
	{ "MiniGames_Level13_3", 5, 0, "PlantLilyPad" },
	{ "MiniGames_Level13_4", 0, 0, "PlantPot" },
	{ "MiniGames_Level13_4", 1, 0, "PlantPot" },
	{ "MiniGames_Level13_4", 2, 0, "PlantPot" },
	{ "MiniGames_Level13_4", 3, 0, "PlantPot" },
	{ "MiniGames_Level13_4", 4, 0, "PlantPot" },
	{ "MiniGames_Level13_4", 4, 1, "PlantPot" },
	{ "MiniGames_Level13_4", 3, 1, "PlantPot" },
	{ "MiniGames_Level13_4", 2, 1, "PlantPot" },
	{ "MiniGames_Level13_4", 1, 1, "PlantPot" },
	{ "MiniGames_Level13_4", 0, 1, "PlantPot" },
	{ "MiniGames_Level13_4", 0, 2, "PlantPot" },
	{ "MiniGames_Level13_4", 2, 2, "PlantPot" },
	{ "MiniGames_Level13_4", 1, 2, "PlantPot" },
	{ "MiniGames_Level13_4", 3, 2, "PlantPot" },
	{ "MiniGames_Level13_4", 4, 2, "PlantPot" },
	{ "MiniGames_Level16_1", 0, 0, "PlantPot" },
	{ "MiniGames_Level16_1", 0, 2, "PlantPot" },
	{ "MiniGames_Level16_1", 0, 1, "PlantPot" },
	{ "MiniGames_Level16_1", 1, 2, "PlantPot" },
	{ "MiniGames_Level16_1", 1, 1, "PlantPot" },
	{ "MiniGames_Level16_1", 1, 0, "PlantPot" },
	{ "MiniGames_Level16_1", 2, 0, "PlantPot" },
	{ "MiniGames_Level16_1", 2, 1, "PlantPot" },
	{ "MiniGames_Level16_1", 2, 2, "PlantPot" },
	{ "MiniGames_Level16_1", 3, 1, "PlantPot" },
	{ "MiniGames_Level16_1", 3, 0, "PlantPot" },
	{ "MiniGames_Level16_1", 3, 2, "PlantPot" },
	{ "MiniGames_Level16_1", 4, 0, "PlantPot" },
	{ "MiniGames_Level16_1", 4, 1, "PlantPot" },
	{ "MiniGames_Level16_1", 4, 2, "PlantPot" },
	{ "MiniGames_Level16_2", 0, 0, "PlantPot" },
	{ "MiniGames_Level16_2", 0, 1, "PlantPot" },
	{ "MiniGames_Level16_2", 0, 2, "PlantPot" },
	{ "MiniGames_Level16_2", 1, 2, "PlantPot" },
	{ "MiniGames_Level16_2", 1, 0, "PlantPot" },
	{ "MiniGames_Level16_2", 1, 1, "PlantPot" },
	{ "MiniGames_Level16_2", 2, 0, "PlantPot" },
	{ "MiniGames_Level16_2", 2, 1, "PlantPot" },
	{ "MiniGames_Level16_2", 2, 2, "PlantPot" },
	{ "MiniGames_Level16_2", 3, 0, "PlantPot" },
	{ "MiniGames_Level16_2", 3, 1, "PlantPot" },
	{ "MiniGames_Level16_2", 3, 2, "PlantPot" },
	{ "MiniGames_Level16_2", 4, 2, "PlantPot" },
	{ "MiniGames_Level16_2", 4, 0, "PlantPot" },
	{ "MiniGames_Level16_2", 4, 1, "PlantPot" },
	{ "MiniGames_Level17_3", 2, 8, "ZombieBoss" },
	{ "MiniGames_Level17_4", 2, 8, "ZombieBoss" },
	{ 0, 0, 0, 0 },
};
#define MINIGAME_PREPLANT_COUNT 287

/* ---- 运行时动态出怪：Wave.Dynamic 点数池 + Event 空投/墓碑出怪 ---- */
typedef struct {
    const char *zombie;
    int line;   /* 1-based，-1 = 随机行 */
    int col;    /* 1-based 落点列，0 = 常规右侧入场 */
    int hypno;  /* 1 = 友军（原作 Override.Hypnoses） */
} MinigameWaveSpawn;
typedef struct {
    const char *level;
    int wave;        /* 0-based */
    int mode;        /* 0 = 按 Point 预算抽，1 = 固定 ZombieNum 抽 */
    int budget;
    int col0, row0, col1, row1;  /* SpawnPos 矩形（1-based，0=未指定） */
    int hypno;
    const char *const *pool;
    int pool_count;
    const int *costs;   /* mode=0 时每种僵尸的点数成本 */
} MinigameDynamicWave;

static const char *const MG_D1_0_POOL[] = { "ZombieImpPuffShroom" };



static const char *const MG_D1_3_POOL[] = { "ZombieNormalWallnut" };

static const char *const MG_D4_0_POOL[] = { "ZombieNormalCabbagepult", "ZombieNormalCornpult", "ZombieNormalSquash" };

static const char *const MG_D6_0_POOL[] = { "ZombieNormalJalapeno", "ZombieNormalDoomShroom", "ZombieNormalSquash" };
static const int MG_D6_0_COST[] = { 166, 166, 100 };






static const char *const MG_D6_6_POOL[] = { "ZombieNormalSquash", "ZombieNormalJalapeno", "ZombieNormalDoomShroom" };
static const int MG_D6_6_COST[] = { 100, 166, 166 };

static const char *const MG_D6_7_POOL[] = { "ZombieNormalSquash" };








static const char *const MG_D6_15_POOL[] = { "ZombieNormalJalapeno" };








static const char *const MG_D6_23_POOL[] = { "ZombieNormalDoomShroom" };


static const char *const MG_D7_1_POOL[] = { "ZombieNormalDoomShroom", "ZombieNormalTallnut" };

static const char *const MG_D7_2_POOL[] = { "ZombieNormalDoomShroom", "ZombieFootballGloomShroom" };


static const char *const MG_D22_0_POOL[] = { "ZombieNormal", "ZombieNormalCone" };



static const char *const MG_D22_3_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

static const char *const MG_D29_0_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieSleeper", "ZombieDuck" };
static const int MG_D29_0_COST[] = { 100, 100, 100, 100 };

static const char *const MG_D29_1_POOL[] = { "ZombieNormal", "ZombieSleeper", "ZombieNormalCone" };
static const int MG_D29_1_COST[] = { 100, 100, 100 };

static const char *const MG_D29_2_POOL[] = { "ZombieNormalCone", "ZombieNormalBucket", "ZombieSleeper", "ZombieDuck", "ZombieNormal" };
static const int MG_D29_2_COST[] = { 100, 100, 100, 100, 100 };

static const char *const MG_D29_3_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieSleeper", "ZombieFootball", "ZombieDuck" };
static const int MG_D29_3_COST[] = { 100, 100, 100, 100, 100, 100 };

static const char *const MG_D29_4_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieFootball", "ZombieDuck" };


static const char *const MG_D29_6_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieDuck", "ZombieDolphinrider", "ZombieSleeper" };
static const int MG_D29_6_COST[] = { 100, 100, 100, 183, 100 };

static const char *const MG_D29_7_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieDuck", "ZombieSleeper", "ZombieFootball" };

static const char *const MG_D29_8_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieDuck" };

static const char *const MG_D29_9_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieFootball", "ZombieSleeper" };

static const char *const MG_D29_10_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieFootball", "ZombieDuck", "ZombieSleeper" };

static const char *const MG_D29_11_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieDuck", "ZombieSleeper" };




static const char *const MG_D29_15_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieFootball", "ZombieDuck", "ZombieDolphinrider", "ZombieSleeper" };
static const int MG_D29_15_COST[] = { 100, 100, 100, 100, 100, 183, 100 };

static const char *const MG_D29_16_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieSleeper" };



static const char *const MG_D42_0_POOL[] = { "ZombiePolevaulter", "ZombieFootball" };
static const int MG_D42_0_COST[] = { 166, 100 };

static const char *const MG_D45_0_POOL[] = { "ZombieFootball" };

static const char *const MG_D45_1_POOL[] = { "ZombiePolevaulter", "ZombiePogo" };

static const char *const MG_D45_2_POOL[] = { "ZombieFootballGargantuar" };

static const char *const MG_D45_3_POOL[] = { "ZombieSleeper" };




static const char *const MG_D45_7_POOL[] = { "ZombiePolestriker", "ZombiePaperball" };

static const char *const MG_D48_0_POOL[] = { "ZombieNormal" };


static const char *const MG_D48_2_POOL[] = { "ZombieNormalCone" };




static const char *const MG_D48_6_POOL[] = { "ZombieNormalCone", "ZombieNormalBucket" };


static const char *const MG_D48_8_POOL[] = { "ZombieNormalBucket" };








static const char *const MG_D48_16_POOL[] = { "ZombieNormalBucket", "ZombieFootball" };











static const char *const MG_D48_27_POOL[] = { "ZombieFootballBlack" };



static const char *const MG_D48_30_POOL[] = { "ZombieFootball", "ZombieFootballBlack" };






static const char *const MG_D48_36_POOL[] = { "ZombieGargantuar" };







static const char *const MG_D48_43_POOL[] = { "ZombieNormal", "ZombieNormalBucket" };





static const char *const MG_D48_48_POOL[] = { "ZombieFootball", "ZombieGargantuar" };



static const char *const MG_D48_51_POOL[] = { "ZombieFootballBlack", "ZombieGargantuar" };





static const char *const MG_D49_4_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieSleeper" };








static const char *const MG_D49_12_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieSleeper", "ZombiePogo" };


static const char *const MG_D49_14_POOL[] = { "ZombieYetiFootball" };

static const char *const MG_D49_15_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePogo" };







static const char *const MG_D49_22_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombiePogo", "ZombieSleeper" };



static const char *const MG_D49_25_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieSleeper", "ZombieNormalBucket", "ZombiePogo" };





















static const char *const MG_D49_46_POOL[] = { "ZombieGargantuarZamboni" };








static const char *const MG_D50_6_POOL[] = { "ZombieSkeleton" };


static const char *const MG_D50_8_POOL[] = { "ZombieSkeleton", "ZombieNormalBucket" };












static const char *const MG_D50_20_POOL[] = { "ZombieFootball", "ZombieNecromancer" };







static const char *const MG_D50_27_POOL[] = { "ZombieNecromancer", "ZombieNecromancerG" };







static const char *const MG_D50_34_POOL[] = { "ZombieNecromancer", "ZombieFootball" };










static const char *const MG_D50_44_POOL[] = { "ZombieGargantuar", "ZombieNecromancerG" };







static const char *const MG_D50_51_POOL[] = { "ZombieNormalBucket", "ZombieSkeleton" };


static const char *const MG_D50_53_POOL[] = { "ZombieGargantuar", "ZombieSkeletuar" };





static const char *const MG_D50_58_POOL[] = { "ZombieSkeletuar" };

static const char *const MG_D50_59_POOL[] = { "ZombieNormal", "ZombieSkeleton" };

static const char *const MG_D50_60_POOL[] = { "ZombieNormalBucket", "ZombieNormalCone" };









static const MinigameDynamicWave MINIGAME_DYNAMIC[] = {
	{ "MiniGames_Level1_2", 6, 1, 3, 0, 0, 0, 0, 0, MG_D1_0_POOL, 1, 0 },
	{ "MiniGames_Level1_2", 13, 1, 3, 0, 0, 0, 0, 0, MG_D1_0_POOL, 1, 0 },
	{ "MiniGames_Level1_2", 20, 1, 3, 0, 0, 0, 0, 0, MG_D1_0_POOL, 1, 0 },
	{ "MiniGames_Level1_2", 20, 1, 1, 0, 0, 0, 0, 0, MG_D1_3_POOL, 1, 0 },
	{ "MiniGames_Level1_5", 20, 1, 5, 5, 1, 9, 5, 0, MG_D4_0_POOL, 3, 0 },
	{ "MiniGames_Level1_7", 0, 0, 300, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 1, 0, 150, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 2, 0, 150, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 3, 0, 150, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 4, 0, 150, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 5, 0, 300, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 6, 0, 450, 0, 0, 0, 0, 0, MG_D6_6_POOL, 3, MG_D6_6_COST },
	{ "MiniGames_Level1_7", 6, 1, 7, 0, 0, 0, 0, 0, MG_D6_7_POOL, 1, 0 },
	{ "MiniGames_Level1_7", 7, 0, 450, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 8, 0, 450, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 9, 0, 600, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 10, 0, 600, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 11, 0, 600, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 12, 0, 750, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 13, 0, 780, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 13, 1, 4, 0, 0, 0, 0, 0, MG_D6_15_POOL, 1, 0 },
	{ "MiniGames_Level1_7", 14, 0, 900, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 15, 0, 1050, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 16, 0, 1050, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 17, 0, 1130, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 18, 0, 1430, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 19, 0, 1145, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 20, 0, 1360, 0, 0, 0, 0, 0, MG_D6_0_POOL, 3, MG_D6_0_COST },
	{ "MiniGames_Level1_7", 20, 1, 6, 0, 0, 0, 0, 0, MG_D6_23_POOL, 1, 0 },
	{ "MiniGames_Level1_8", 6, 1, 1, 0, 0, 0, 0, 0, MG_D6_23_POOL, 1, 0 },
	{ "MiniGames_Level1_8", 13, 1, 3, 0, 0, 0, 0, 0, MG_D7_1_POOL, 2, 0 },
	{ "MiniGames_Level1_8", 20, 1, 5, 0, 0, 0, 0, 0, MG_D7_2_POOL, 2, 0 },
	{ "MiniGames_Level1_8", 27, 1, 5, 0, 0, 0, 0, 0, MG_D7_2_POOL, 2, 0 },
	{ "MiniGames_Level6_3", 6, 1, 12, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level6_3", 13, 1, 16, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level6_3", 20, 1, 20, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level6_3", 27, 1, 25, 0, 0, 0, 0, 0, MG_D22_3_POOL, 3, 0 },
	{ "MiniGames_Level9_1", 3, 0, 1200, 0, 0, 0, 0, 0, MG_D29_0_POOL, 4, MG_D29_0_COST },
	{ "MiniGames_Level9_1", 4, 0, 2000, 0, 0, 0, 0, 0, MG_D29_1_POOL, 3, MG_D29_1_COST },
	{ "MiniGames_Level9_1", 5, 0, 2400, 0, 0, 0, 0, 0, MG_D29_2_POOL, 5, MG_D29_2_COST },
	{ "MiniGames_Level9_1", 6, 0, 2400, 0, 0, 0, 0, 0, MG_D29_3_POOL, 6, MG_D29_3_COST },
	{ "MiniGames_Level9_1", 7, 0, 3000, 0, 0, 0, 0, 0, MG_D29_4_POOL, 5, MG_D29_2_COST },
	{ "MiniGames_Level9_1", 8, 0, 3200, 0, 0, 0, 0, 0, MG_D29_4_POOL, 5, MG_D29_2_COST },
	{ "MiniGames_Level9_1", 9, 0, 3000, 0, 0, 0, 0, 0, MG_D29_6_POOL, 5, MG_D29_6_COST },
	{ "MiniGames_Level9_1", 10, 0, 3000, 0, 0, 0, 0, 0, MG_D29_7_POOL, 6, MG_D29_3_COST },
	{ "MiniGames_Level9_1", 11, 0, 3200, 0, 0, 0, 0, 0, MG_D29_8_POOL, 4, MG_D29_0_COST },
	{ "MiniGames_Level9_1", 12, 0, 3500, 0, 0, 0, 0, 0, MG_D29_9_POOL, 5, MG_D29_2_COST },
	{ "MiniGames_Level9_1", 13, 0, 3600, 0, 0, 0, 0, 0, MG_D29_10_POOL, 6, MG_D29_3_COST },
	{ "MiniGames_Level9_1", 14, 0, 4500, 0, 0, 0, 0, 0, MG_D29_11_POOL, 5, MG_D29_2_COST },
	{ "MiniGames_Level9_1", 15, 0, 4500, 0, 0, 0, 0, 0, MG_D29_10_POOL, 6, MG_D29_3_COST },
	{ "MiniGames_Level9_1", 16, 0, 4300, 0, 0, 0, 0, 0, MG_D29_10_POOL, 6, MG_D29_3_COST },
	{ "MiniGames_Level9_1", 17, 0, 4600, 0, 0, 0, 0, 0, MG_D29_9_POOL, 5, MG_D29_2_COST },
	{ "MiniGames_Level9_1", 18, 0, 4500, 0, 0, 0, 0, 0, MG_D29_15_POOL, 7, MG_D29_15_COST },
	{ "MiniGames_Level9_1", 19, 0, 4300, 0, 0, 0, 0, 0, MG_D29_16_POOL, 4, MG_D29_0_COST },
	{ "MiniGames_Level9_1", 20, 0, 5500, 0, 0, 0, 0, 0, MG_D29_10_POOL, 6, MG_D29_3_COST },
	{ "MiniGames_Level11_1", 27, 1, 6, 5, 1, 9, 5, 0, MG_D22_3_POOL, 3, 0 },
	{ "MiniGames_Level13_1", 0, 0, 400, 0, 0, 0, 0, 0, MG_D42_0_POOL, 2, MG_D42_0_COST },
	{ "MiniGames_Level13_4", 7, 1, 1, 7, 1, 9, 5, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level13_4", 7, 1, 2, 7, 1, 9, 5, 0, MG_D45_1_POOL, 2, 0 },
	{ "MiniGames_Level13_4", 15, 1, 1, 8, 1, 9, 5, 0, MG_D45_2_POOL, 1, 0 },
	{ "MiniGames_Level13_4", 23, 1, 2, 6, 1, 9, 5, 0, MG_D45_3_POOL, 1, 0 },
	{ "MiniGames_Level13_4", 23, 1, 1, 8, 1, 9, 5, 0, MG_D45_2_POOL, 1, 0 },
	{ "MiniGames_Level13_4", 31, 1, 1, 8, 1, 9, 5, 0, MG_D45_2_POOL, 1, 0 },
	{ "MiniGames_Level13_4", 31, 1, 2, 6, 1, 9, 5, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level13_4", 39, 1, 4, 6, 1, 9, 5, 0, MG_D45_7_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 0, 1, 4, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 1, 1, 5, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 1, 1, 2, 0, 0, 0, 0, 0, MG_D48_2_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 2, 1, 4, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 2, 1, 4, 0, 0, 0, 0, 0, MG_D48_2_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 3, 1, 5, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 3, 1, 3, 0, 0, 0, 0, 0, MG_D48_6_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 4, 1, 4, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 4, 1, 3, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 5, 1, 3, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 5, 1, 2, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 5, 1, 2, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 6, 1, 4, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 6, 1, 4, 0, 0, 0, 0, 0, MG_D48_6_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 6, 1, 2, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 7, 1, 6, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 7, 1, 3, 0, 0, 0, 0, 0, MG_D48_16_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 8, 1, 5, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 8, 1, 3, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 8, 1, 2, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 9, 1, 4, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 9, 1, 4, 0, 0, 0, 0, 0, MG_D48_6_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 9, 1, 3, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 10, 1, 8, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 10, 1, 4, 0, 0, 0, 0, 0, MG_D48_16_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 11, 1, 6, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 11, 1, 3, 0, 0, 0, 0, 0, MG_D48_16_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 11, 1, 1, 0, 0, 0, 0, 0, MG_D48_27_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 12, 1, 3, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 12, 1, 4, 0, 0, 0, 0, 0, MG_D48_6_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 12, 1, 3, 0, 0, 0, 0, 0, MG_D48_30_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 13, 1, 6, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 13, 1, 4, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 13, 1, 2, 0, 0, 0, 0, 0, MG_D48_27_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 14, 1, 5, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 14, 1, 3, 0, 0, 0, 0, 0, MG_D48_30_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 14, 1, 1, 0, 0, 0, 0, 0, MG_D48_36_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 15, 1, 2, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 15, 1, 5, 0, 0, 0, 0, 0, MG_D48_6_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 15, 1, 3, 0, 0, 0, 0, 0, MG_D48_30_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 16, 1, 7, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 16, 1, 3, 0, 0, 0, 0, 0, MG_D48_16_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 16, 1, 1, 0, 0, 0, 0, 0, MG_D48_27_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 17, 1, 4, 0, 0, 0, 0, 0, MG_D48_43_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 17, 1, 2, 0, 0, 0, 0, 0, MG_D48_30_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 17, 1, 2, 0, 0, 0, 0, 0, MG_D48_36_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 18, 1, 4, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 18, 1, 3, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_1", 18, 1, 3, 0, 0, 0, 0, 0, MG_D48_48_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 19, 1, 5, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 19, 1, 4, 0, 0, 0, 0, 0, MG_D48_16_POOL, 2, 0 },
	{ "MiniGames_Level14_1", 19, 1, 3, 0, 0, 0, 0, 0, MG_D48_51_POOL, 2, 0 },
	{ "MiniGames_Level14_2", 0, 1, 3, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 1, 1, 5, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 2, 1, 6, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_2", 3, 1, 6, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_2", 4, 1, 8, 0, 0, 0, 0, 0, MG_D49_4_POOL, 3, 0 },
	{ "MiniGames_Level14_2", 5, 1, 8, 0, 0, 0, 0, 0, MG_D49_4_POOL, 3, 0 },
	{ "MiniGames_Level14_2", 6, 1, 10, 0, 0, 0, 0, 0, MG_D22_3_POOL, 3, 0 },
	{ "MiniGames_Level14_2", 7, 1, 10, 0, 0, 0, 0, 0, MG_D49_4_POOL, 3, 0 },
	{ "MiniGames_Level14_2", 8, 1, 10, 0, 0, 0, 0, 0, MG_D29_16_POOL, 4, 0 },
	{ "MiniGames_Level14_2", 9, 1, 10, 0, 0, 0, 0, 0, MG_D29_16_POOL, 4, 0 },
	{ "MiniGames_Level14_2", 10, 1, 9, 0, 0, 0, 0, 0, MG_D29_16_POOL, 4, 0 },
	{ "MiniGames_Level14_2", 10, 1, 1, 0, 0, 0, 0, 0, MG_D48_27_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 11, 1, 12, 0, 0, 0, 0, 0, MG_D49_12_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 12, 1, 11, 0, 0, 0, 0, 0, MG_D49_4_POOL, 3, 0 },
	{ "MiniGames_Level14_2", 12, 1, 1, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 13, 1, 14, 0, 0, 0, 0, 0, MG_D49_15_POOL, 3, 0 },
	{ "MiniGames_Level14_2", 13, 1, 1, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 14, 1, 15, 0, 0, 0, 0, 0, MG_D49_12_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 15, 1, 13, 0, 0, 0, 0, 0, MG_D29_16_POOL, 4, 0 },
	{ "MiniGames_Level14_2", 15, 1, 2, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 16, 1, 14, 0, 0, 0, 0, 0, MG_D29_16_POOL, 4, 0 },
	{ "MiniGames_Level14_2", 16, 1, 1, 0, 0, 0, 0, 0, MG_D48_27_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 17, 1, 15, 0, 0, 0, 0, 0, MG_D49_22_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 18, 1, 13, 0, 0, 0, 0, 0, MG_D29_16_POOL, 4, 0 },
	{ "MiniGames_Level14_2", 18, 1, 2, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 19, 1, 12, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 19, 1, 2, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 19, 1, 1, 0, 0, 0, 0, 0, MG_D45_2_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 20, 1, 18, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 21, 1, 16, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 21, 1, 2, 0, 0, 0, 0, 0, MG_D48_27_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 22, 1, 18, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 23, 1, 16, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 23, 1, 2, 0, 0, 0, 0, 0, MG_D48_27_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 24, 1, 15, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 24, 1, 2, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 24, 1, 1, 0, 0, 0, 0, 0, MG_D45_2_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 25, 1, 18, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 25, 1, 2, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 26, 1, 19, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 26, 1, 1, 0, 0, 0, 0, 0, MG_D45_2_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 27, 1, 17, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 27, 1, 2, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 27, 1, 1, 0, 0, 0, 0, 0, MG_D45_2_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 28, 1, 17, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_2", 28, 1, 2, 0, 0, 0, 0, 0, MG_D49_14_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 28, 1, 1, 0, 0, 0, 0, 0, MG_D49_46_POOL, 1, 0 },
	{ "MiniGames_Level14_2", 29, 1, 15, 0, 0, 0, 0, 0, MG_D49_25_POOL, 5, 0 },
	{ "MiniGames_Level14_3", 0, 1, 5, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 1, 1, 4, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 1, 1, 2, 0, 0, 0, 0, 0, MG_D48_2_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 2, 1, 5, 0, 0, 0, 0, 0, MG_D48_0_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 2, 1, 3, 0, 0, 0, 0, 0, MG_D48_2_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 3, 1, 4, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 3, 1, 2, 0, 0, 0, 0, 0, MG_D50_6_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 4, 1, 4, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 4, 1, 3, 0, 0, 0, 0, 0, MG_D50_8_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 5, 1, 5, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 5, 1, 3, 0, 0, 0, 0, 0, MG_D50_8_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 5, 1, 1, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 6, 1, 4, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 6, 1, 3, 0, 0, 0, 0, 0, MG_D50_8_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 6, 1, 2, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 7, 1, 5, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 7, 1, 4, 0, 0, 0, 0, 0, MG_D50_8_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 7, 1, 1, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 8, 1, 4, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 8, 1, 4, 0, 0, 0, 0, 0, MG_D50_8_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 8, 1, 2, 0, 0, 0, 0, 0, MG_D50_20_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 9, 1, 7, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 9, 1, 3, 0, 0, 0, 0, 0, MG_D50_8_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 9, 1, 2, 0, 0, 0, 0, 0, MG_D50_20_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 10, 1, 5, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 10, 1, 4, 0, 0, 0, 0, 0, MG_D50_8_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 10, 1, 2, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 10, 1, 2, 0, 0, 0, 0, 0, MG_D50_27_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 11, 1, 6, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 11, 1, 4, 0, 0, 0, 0, 0, MG_D50_8_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 11, 1, 2, 0, 0, 0, 0, 0, MG_D45_0_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 11, 1, 2, 0, 0, 0, 0, 0, MG_D50_27_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 12, 1, 5, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 12, 1, 3, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 12, 1, 2, 0, 0, 0, 0, 0, MG_D50_34_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 12, 1, 3, 0, 0, 0, 0, 0, MG_D50_6_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 13, 1, 7, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 13, 1, 3, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 13, 1, 4, 0, 0, 0, 0, 0, MG_D50_27_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 13, 1, 3, 0, 0, 0, 0, 0, MG_D50_6_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 14, 1, 4, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 14, 1, 3, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 14, 1, 3, 0, 0, 0, 0, 0, MG_D50_20_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 14, 1, 4, 0, 0, 0, 0, 0, MG_D50_6_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 14, 1, 2, 0, 0, 0, 0, 0, MG_D50_44_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 15, 1, 5, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 15, 1, 3, 0, 0, 0, 0, 0, MG_D48_8_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 15, 1, 3, 0, 0, 0, 0, 0, MG_D50_20_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 15, 1, 4, 0, 0, 0, 0, 0, MG_D50_6_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 15, 1, 2, 0, 0, 0, 0, 0, MG_D48_36_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 16, 1, 7, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 16, 1, 4, 0, 0, 0, 0, 0, MG_D50_51_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 16, 1, 4, 0, 0, 0, 0, 0, MG_D50_20_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 16, 1, 2, 0, 0, 0, 0, 0, MG_D50_53_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 17, 1, 7, 0, 0, 0, 0, 0, MG_D22_0_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 17, 1, 6, 0, 0, 0, 0, 0, MG_D50_51_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 17, 1, 3, 0, 0, 0, 0, 0, MG_D50_20_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 17, 1, 1, 0, 0, 0, 0, 0, MG_D48_36_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 17, 1, 1, 0, 0, 0, 0, 0, MG_D50_58_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 18, 1, 7, 0, 0, 0, 0, 0, MG_D50_59_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 18, 1, 3, 0, 0, 0, 0, 0, MG_D50_60_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 18, 1, 4, 0, 0, 0, 0, 0, MG_D50_27_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 18, 1, 2, 0, 0, 0, 0, 0, MG_D48_36_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 18, 1, 2, 0, 0, 0, 0, 0, MG_D50_58_POOL, 1, 0 },
	{ "MiniGames_Level14_3", 19, 1, 6, 0, 0, 0, 0, 0, MG_D50_59_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 19, 1, 3, 0, 0, 0, 0, 0, MG_D50_60_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 19, 1, 3, 0, 0, 0, 0, 0, MG_D50_34_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 19, 1, 2, 0, 0, 0, 0, 0, MG_D50_44_POOL, 2, 0 },
	{ "MiniGames_Level14_3", 19, 1, 2, 0, 0, 0, 0, 0, MG_D50_58_POOL, 1, 0 },
};
#define MINIGAME_DYNAMIC_COUNT 234

/* ---- 魅惑僵尸卡：卡名 -> 运行时僵尸类型 + 费用/冷却（近似） ---- */
typedef struct {
    const char *card;
    const char *zombie;
    int cost;
    float cd;
} MinigameZombieCard;
static const MinigameZombieCard MINIGAME_ZOMBIE_CARDS[] = { { 0, 0, 0, 0.0f } };
/* 小游戏关卡无魅惑僵尸卡，COUNT=0 时不会查询此表。 */
#define MINIGAME_ZOMBIE_CARD_COUNT 0

/* ---- 波次墓碑生成事件（小游戏关，结构复用 TDGraveEvent） ---- */
static const TDGraveEvent MINIGAME_GRAVE_EVENTS[] = {
	{ "MiniGames_Level1_2", 6, 5, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level1_2", 13, 5, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level1_2", 20, 5, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level1_8", 13, 5, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level1_8", 20, 5, 1, 9, 5, 3, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level1_8", 27, 5, 1, 9, 5, 3, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level6_3", 6, 6, 1, 11, 7, 4, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level6_3", 13, 6, 1, 11, 7, 4, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level6_3", 20, 6, 1, 11, 7, 4, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level6_3", 27, 6, 1, 11, 7, 5, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level7_4", 6, 6, 1, 9, 5, 4, 4, { "ChestCoin", "ChestCoinGold", "RuneStonesLow", "RuneStones" } },
	{ "MiniGames_Level7_4", 6, 8, 1, 9, 5, 1, 2, { "RuneStonesD", "RuneStonesDLow", 0, 0 } },
	{ "MiniGames_Level7_4", 13, 6, 1, 9, 5, 4, 4, { "ChestCoin", "ChestCoinGold", "RuneStonesLow", "RuneStones" } },
	{ "MiniGames_Level7_4", 13, 8, 1, 9, 5, 1, 2, { "RuneStonesD", "RuneStonesDLow", 0, 0 } },
	{ "MiniGames_Level7_4", 20, 6, 1, 9, 5, 4, 4, { "ChestCoin", "ChestCoinGold", "RuneStonesLow", "RuneStones" } },
	{ "MiniGames_Level7_4", 20, 8, 1, 9, 5, 1, 2, { "RuneStonesD", "RuneStonesDLow", 0, 0 } },
	{ "MiniGames_Level7_5", 6, 6, 1, 9, 5, 4, 3, { "GraveStoneDefault", "GraveStoneTarget", "GraveStoneTargetCold", 0 } },
	{ "MiniGames_Level7_5", 13, 7, 1, 9, 5, 4, 3, { "GraveStoneTarget", "GraveStoneTargetCold", "GraveStoneTargetBomb", 0 } },
	{ "MiniGames_Level7_5", 20, 8, 1, 9, 5, 4, 4, { "GraveStoneTarget", "GraveStoneTargetCold", "GraveStoneTargetBomb", "GraveStoneDefault" } },
	{ "MiniGames_Level11_4", 27, 6, 1, 9, 6, 6, 1, { "ZombieDuck", 0, 0, 0 } },
	{ "MiniGames_Level13_1", 13, 5, 3, 9, 4, 2, 2, { "ZombieSleeper", "ZombieFootball", 0, 0 } },
	{ "MiniGames_Level13_6", 13, 6, 1, 9, 5, 3, 1, { "GraveStoneTarget", 0, 0, 0 } },
	{ "MiniGames_Level13_6", 20, 6, 1, 9, 5, 5, 1, { "GraveStoneTarget", 0, 0, 0 } },
	{ "MiniGames_Level14_1", 4, 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_1", 8, 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_1", 12, 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_1", 17, 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_2", 4, 5, 1, 11, 7, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_2", 9, 5, 1, 11, 7, 3, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_2", 14, 5, 1, 11, 7, 5, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_2", 19, 5, 1, 11, 7, 3, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_2", 24, 5, 1, 11, 7, 5, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_2", 29, 5, 1, 11, 7, 5, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_3", 3, 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_3", 7, 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_3", 11, 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_3", 15, 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "MiniGames_Level14_3", 19, 4, 1, 9, 5, 8, 1, { "GraveStoneDefault", 0, 0, 0 } },
};
#define MINIGAME_GRAVE_EVENT_COUNT 38

#endif /* TD_MINIGAME_LEVELS_H */
