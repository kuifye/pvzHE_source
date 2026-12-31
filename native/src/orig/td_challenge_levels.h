/* v296（2026-11-15）：白天挑战关的固定卡组补 PlantCoffeebean。
 * 口径：关卡地图非夜间 / 非天堂、卡池含 SLEEP_PLANTS 名单植物、且卡池里
 * 没有普通咖啡豆 -> 补一张。满 16 张（APP_MAX_SEEDS）的 Preset 卡组用
 * 咖啡豆顶掉一张重复卡，保持 count 不变，避免选卡容量越界。
 * 其余卡组追加末尾并同步 CHALLENGE_DECKS 的 count。 */
/* 自动生成，勿手改 —— 由 tools/gen_challenge_level.py 从 pck 挑战关卡 json 生成
 * 挑战页全部 147 关，顺序 = MODE_LEVELS_TAB3（Gold 60 / Diamond 84 / HybridPark 3）。
 * 数据源格式：旧格式顶层字段 120 关 + 新格式 Feature[] 27 关。
 * 统计：3346 波 / 方法 {"Choose": 79, "Conveyor": 16, "Preset": 51, "Rain": 1} / 动态池展开 0 波 / 空波补默认 0 /
 *        僵尸卡 27 张 / 僵尸卡池 10 项 / 占格障碍预置 146 个 / 降级 0 关。
 *        动态池 307 波 / 事件出怪 265 波 / 墓碑事件 203 条 / 其他事件 20 条。
 *        注：这里的「其他事件」v132 起由 tools/gen_wave_events.py 单独编成
 *        td_wave_events.h 并在运行时执行，不再是未实现的降级项。
 * 辅助数组去重：合并 1413 个内容相同的只读数组（省 rodata，语义不变）。
 * 只写 td_challenge_levels.h + td_challenge_special.h，不产生中间文件。
 */
#ifndef TD_CHALLENGE_LEVELS_H
#define TD_CHALLENGE_LEVELS_H
#include "td_level.h"
#include "td_preplant.h"
#include "td_grave_events.h"

/* 卡组：Preset 是整副固定卡；Choose 的 Value 是必选(locked)卡；
 * Conveyor / Rain 的卡池见 td_challenge_special.h，这里 cards 可为空。 */
typedef struct {
    const char *level;
    const char *method;
    const char *const *cards;
    int count;
} ChallengeDeck;

/* 首次通关奖励（pck Reward.RewardFirst）：Coin=金币 / Packet=解锁植物卡 */
typedef struct {
    const char *level;
    const char *type;
    int coin;
    const char *plant;
} ChallengeReward;

/* ---- [0] 向日葵女王 挑战 1 | Challenge_Level1_1 | Preset | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L000_W1[] = { { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W4[] = { { "ZombieBalloon", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSleeper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L000_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L000_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L000_W3, 3, 0 },
	{ CH_L000_W4, 3, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L000_W7, 4, 0 },
	{ CH_L000_W8, 5, 0 },
	{ CH_L000_W9, 5, 0 },
	{ CH_L000_W10, 6, 0 },
	{ CH_L000_W11, 6, 0 },
	{ CH_L000_W12, 7, 0 },
	{ CH_L000_W13, 7, 0 },
	{ CH_L000_W14, 7, 0 },
	{ CH_L000_W13, 7, 0 },
	{ CH_L000_W13, 7, 0 },
	{ CH_L000_W17, 7, 0 },
	{ CH_L000_W18, 7, 0 },
	{ CH_L000_W19, 7, 0 },
	{ CH_L000_W20, 7, 0 },
	{ CH_L000_W21, 7, 0 },
};
/* v246：所有 向日葵女王挑战 多选一张 普通向日葵(PlantSunFlower)。挑战1=Preset固定卡组。 */
static const char *const CH_L000_CARDS[] = { "PlantQueenSunFlower", "PlantSunflowerPea", "PlantReCactus", "PlantFirenut", "PlantCorntrop", "PlantSunMine", "PlantSunBomb", "PlantCactusBlover", "PlantSunFlower" };

/* ---- [1] 向日葵女王 挑战 2 | Challenge_Level1_2 | Choose | FrontlawnCold | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L001_W3[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W4[] = { { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieBed", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieBed", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieBed", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L001_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieBed", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L001_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L001_W3, 3, 0 },
	{ CH_L001_W4, 3, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L001_W7, 4, 0 },
	{ CH_L001_W8, 5, 0 },
	{ CH_L001_W9, 5, 0 },
	{ CH_L001_W10, 7, 0 },
	{ CH_L001_W11, 6, 0 },
	{ CH_L001_W12, 8, 0 },
	{ CH_L001_W13, 7, 0 },
	{ CH_L001_W14, 8, 0 },
	{ CH_L001_W13, 7, 0 },
	{ CH_L001_W16, 8, 0 },
	{ CH_L001_W17, 8, 0 },
	{ CH_L001_W18, 8, 0 },
	{ CH_L001_W19, 8, 0 },
	{ CH_L001_W20, 8, 0 },
	{ CH_L001_W21, 8, 0 },
};
/* v250（维护者 2026-11-13）：挑战2 由「自选卡(Choose)」改为「固定卡组(Preset)」。
 *
 * 维护者原话：「把向日葵女王挑战2 里面的寒光菇换成冰倭瓜，再给卡加一个禁忌毁灭菇」，
 * 随后定死卡池：「向日葵、豌豆向日葵、向日葵女王、冰倭瓜、禁忌毁灭菇」。
 *
 * 实测这关的卡组里从来没有寒光菇 —— Choose 模式只锁「必选卡」，寒光菇只是
 * 可选池（GeneralPlant 分类）里的一张，谁都可以自己选。所以这里的 5 张是
 * 维护者直接指定的固定卡，不是「替换」出来的：
 *   向日葵 `PlantSunFlower` / 豌豆向日葵 `PlantSunflowerPea` /
 *   向日葵女王 `PlantQueenSunFlower` / 冰菇窝瓜 `PlantIceSquash`（即冰倭瓜）/
 *   禁忌毁灭菇 `PlantTabooDoomShroom`
 * 顺序按维护者给的顺序排（女王不是第一张，但它是本挑战的核心卡）。 */
static const char *const CH_L001_CARDS[] = {
    "PlantSunFlower", "PlantSunflowerPea", "PlantQueenSunFlower",
    "PlantIceSquash", "PlantTabooDoomShroom", "PlantCoffeebean"
};

/* v250：挑战3 仍是自选卡(Choose)，但必须与挑战2 拆开用独立数组，
 * 否则改挑战2 的固定卡组会把挑战3 的必选卡一起改掉。
 * v246 口径不变：必选 向日葵女王 + 普通向日葵。 */
static const char *const CH_L002_CARDS[] = { "PlantQueenSunFlower", "PlantSunFlower" };

/* ---- [2] 向日葵女王 挑战 3 | Challenge_Level1_3 | Choose | Roof | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L002_W1[] = { { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W2[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W3[] = { { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W4[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 5 }, { "ZombiePaper", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieJackbox", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieGargantuarArmed", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieJackbox", -1, 4 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieGargantuarArmed", -1, 5 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieJackbox", -1, 4 }, { "ZombieGargantuarArmed", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieGargantuarArmed", -1, 5 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieJackbox", -1, 3 }, { "ZombieGargantuarArmed", -1, 5 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieGargantuarArmed", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieJackbox", -1, 3 }, { "ZombieGargantuarArmed", -1, 5 }, { "ZombieFootball", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieJackbox", -1, 1 }, { "ZombieGargantuarArmed", -1, 5 }, { "ZombieFootball", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieLadder", -1, 2 }, { "ZombieJackbox", -1, 3 }, { "ZombieGargantuarArmed", -1, 5 }, { "ZombieFootball", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieJackbox", -1, 3 }, { "ZombieGargantuarArmed", -1, 5 }, { "ZombieFootball", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L002_W21[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombiePaper", -1, 5 }, { "ZombieLadder", -1, 5 }, { "ZombieJackbox", -1, 5 }, { "ZombieGargantuarArmed", -1, 5 }, { "ZombieFootball", -1, 8 } };
static const TowerDefenseLevelWaveConfig CH_L002_WAVES[] = {
	{ CH_L002_W1, 1, 0 },
	{ CH_L002_W2, 2, 0 },
	{ CH_L002_W3, 4, 0 },
	{ CH_L002_W4, 3, 0 },
	{ CH_L002_W5, 4, 0 },
	{ CH_L002_W6, 3, 0 },
	{ CH_L002_W7, 5, 0 },
	{ CH_L002_W8, 6, 0 },
	{ CH_L002_W9, 5, 0 },
	{ CH_L002_W10, 7, 0 },
	{ CH_L002_W11, 7, 0 },
	{ CH_L002_W12, 7, 0 },
	{ CH_L002_W13, 8, 0 },
	{ CH_L002_W14, 8, 0 },
	{ CH_L002_W15, 7, 0 },
	{ CH_L002_W13, 8, 0 },
	{ CH_L002_W17, 8, 0 },
	{ CH_L002_W18, 8, 0 },
	{ CH_L002_W19, 8, 0 },
	{ CH_L002_W20, 8, 0 },
	{ CH_L002_W21, 8, 0 },
	{ CH_L002_W20, 8, 0 },
	{ CH_L002_W20, 8, 0 },
	{ CH_L002_W20, 8, 0 },
	{ CH_L002_W20, 8, 0 },
	{ CH_L002_W20, 8, 0 },
	{ CH_L002_W20, 8, 0 },
	{ CH_L002_W20, 8, 0 },
};

/* ---- [3] 狂野机枪射手 挑战 1 | Challenge_Level2_1 | Preset | FrontlawnEmpty | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L003_W1[] = { { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L003_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L003_WAVES[] = {
	{ CH_L003_W1, 1, 0 },
	{ CH_L003_W2, 2, 0 },
	{ CH_L003_W3, 2, 0 },
	{ CH_L003_W4, 2, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L003_W7, 3, 0 },
	{ CH_L003_W8, 5, 0 },
	{ CH_L003_W9, 4, 0 },
	{ CH_L003_W10, 6, 0 },
	{ CH_L003_W11, 6, 0 },
	{ CH_L003_W12, 7, 0 },
	{ CH_L003_W13, 7, 0 },
	{ CH_L003_W14, 7, 0 },
	{ CH_L003_W13, 7, 0 },
	{ CH_L003_W13, 7, 0 },
	{ CH_L003_W17, 7, 0 },
	{ CH_L003_W18, 7, 0 },
	{ CH_L003_W19, 7, 0 },
	{ CH_L003_W20, 7, 0 },
	{ CH_L003_W21, 7, 0 },
};
static const char *const CH_L003_CARDS[] = { "PlantWildPea", "PlantPeaPot", "PlantPuffPot", "PlantSunShroom", "PlantFirenut", "PlantSunBean", "PlantSnowShroom", "PlantTabooDoomShroom", "PlantCoffeebean"
};

/* ---- [4] 狂野机枪射手 挑战 2 | Challenge_Level2_2 | Choose | Backyard | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L004_W1[] = { { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W2[] = { { "ZombieSnorkle", -1, 4 }, { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W3[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W4[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieDuck", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W5[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 4 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W6[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W7[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W8[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W9[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W10[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W11[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W12[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W13[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W14[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W15[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W17[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W18[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W19[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W20[] = { { "ZombieDuck", -1, 2 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W21[] = { { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W23[] = { { "ZombieDuck", -1, 3 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDolphinrider", -1, 4 }, { "ZombieCat", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L004_W28[] = { { "ZombieDuck", -1, 5 }, { "ZombieSnorkle", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieDolphinrider", -1, 5 }, { "ZombieCat", -1, 5 }, { "ZombiePolestriker", -1, 5 }, { "ZombieGargantuar", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L004_WAVES[] = {
	{ CH_L004_W1, 1, 0 },
	{ CH_L004_W2, 2, 0 },
	{ CH_L004_W3, 2, 0 },
	{ CH_L004_W4, 3, 0 },
	{ CH_L004_W5, 4, 0 },
	{ CH_L004_W6, 3, 0 },
	{ CH_L004_W7, 4, 0 },
	{ CH_L004_W8, 5, 0 },
	{ CH_L004_W9, 4, 0 },
	{ CH_L004_W10, 6, 0 },
	{ CH_L004_W11, 6, 0 },
	{ CH_L004_W12, 7, 0 },
	{ CH_L004_W13, 7, 0 },
	{ CH_L004_W14, 7, 0 },
	{ CH_L004_W15, 7, 0 },
	{ CH_L004_W13, 7, 0 },
	{ CH_L004_W17, 7, 0 },
	{ CH_L004_W18, 7, 0 },
	{ CH_L004_W19, 7, 0 },
	{ CH_L004_W20, 7, 0 },
	{ CH_L004_W21, 7, 0 },
	{ CH_L004_W21, 7, 0 },
	{ CH_L004_W23, 7, 0 },
	{ CH_L004_W21, 7, 0 },
	{ CH_L004_W21, 7, 0 },
	{ CH_L004_W21, 7, 0 },
	{ CH_L004_W21, 7, 0 },
	{ CH_L004_W28, 7, 0 },
};
static const char *const CH_L004_CARDS[] = { "PlantWildPea" };

/* ---- [5] 狂野机枪射手 挑战 3 | Challenge_Level2_3 | Preset | FrontlawnBig | 60 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L005_W2[] = { { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W7[] = { { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W8[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W9[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W11[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W12[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W13[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W14[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W15[] = { { "ZombieNormal", -1, 12 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W16[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W17[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W18[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W19[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W20[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W22[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W23[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W24[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W25[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W26[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W27[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W28[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W29[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W30[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W31[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W32[] = { { "ZombieZamboni", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W34[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W35[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W36[] = { { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W37[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W38[] = { { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W39[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormal", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W41[] = { { "ZombieZamboni", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 15 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W50[] = { { "ZombieZamboni", -1, 2 }, { "ZombieShieldArmor", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 15 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W51[] = { { "ZombieZamboni", -1, 2 }, { "ZombieShieldArmor", -1, 5 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 8 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuar", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W52[] = { { "ZombieZamboni", -1, 2 }, { "ZombieShieldArmor", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 8 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuar", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W55[] = { { "ZombieZamboni", -1, 2 }, { "ZombieShieldArmor", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 8 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDigger", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuar", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W57[] = { { "ZombieZamboni", -1, 2 }, { "ZombieShieldArmor", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 8 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDigger", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuar", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W59[] = { { "ZombieZamboni", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 8 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieDigger", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuar", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L005_W60[] = { { "ZombieZamboni", -1, 4 }, { "ZombieShieldArmor", -1, 8 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 8 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalGatlingPea", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieDigger", -1, 6 }, { "ZombieFootballBlack", -1, 6 }, { "ZombieGargantuar", -1, 6 } };
static const TowerDefenseLevelWaveConfig CH_L005_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L005_W2, 1, 0 },
	{ CH_L002_W1, 1, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L005_W5, 2, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L005_W7, 1, 0 },
	{ CH_L005_W8, 3, 0 },
	{ CH_L005_W9, 2, 0 },
	{ CH_L005_W8, 3, 0 },
	{ CH_L005_W11, 2, 0 },
	{ CH_L005_W12, 3, 0 },
	{ CH_L005_W13, 3, 0 },
	{ CH_L005_W14, 2, 0 },
	{ CH_L005_W15, 1, 0 },
	{ CH_L005_W16, 3, 0 },
	{ CH_L005_W17, 3, 0 },
	{ CH_L005_W18, 2, 0 },
	{ CH_L005_W19, 2, 0 },
	{ CH_L005_W20, 3, 0 },
	{ CH_L005_W18, 2, 0 },
	{ CH_L005_W22, 3, 0 },
	{ CH_L005_W23, 3, 0 },
	{ CH_L005_W24, 3, 0 },
	{ CH_L005_W25, 3, 0 },
	{ CH_L005_W26, 3, 0 },
	{ CH_L005_W27, 4, 0 },
	{ CH_L005_W28, 3, 0 },
	{ CH_L005_W29, 3, 0 },
	{ CH_L005_W30, 5, 0 },
	{ CH_L005_W31, 4, 0 },
	{ CH_L005_W32, 5, 0 },
	{ CH_L005_W32, 5, 0 },
	{ CH_L005_W34, 5, 0 },
	{ CH_L005_W35, 5, 0 },
	{ CH_L005_W36, 4, 0 },
	{ CH_L005_W37, 5, 0 },
	{ CH_L005_W38, 4, 0 },
	{ CH_L005_W39, 5, 0 },
	{ CH_L005_W32, 5, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W41, 12, 0 },
	{ CH_L005_W50, 12, 0 },
	{ CH_L005_W51, 14, 0 },
	{ CH_L005_W52, 14, 0 },
	{ CH_L005_W52, 14, 0 },
	{ CH_L005_W52, 14, 0 },
	{ CH_L005_W55, 14, 0 },
	{ CH_L005_W55, 14, 0 },
	{ CH_L005_W57, 14, 0 },
	{ CH_L005_W57, 14, 0 },
	{ CH_L005_W59, 14, 0 },
	{ CH_L005_W60, 14, 0 },
};
static const char *const CH_L005_CARDS[] = { "PlantPeaShooter", "PlantPeaPot", "PlantPumpkin", "PlantSunBomb", "PlantCactusBlover", "PlantJalaCherryBomb", "PlantSunShroom" };

/* ---- [6] 高冰果 挑战 1 | Challenge_Level3_1 | Preset | FrontlawnNight | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L006_W3[] = { { "ZombieDigger", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W4[] = { { "ZombieShadow", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L006_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L006_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L006_W3, 3, 0 },
	{ CH_L006_W4, 3, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L006_W7, 4, 0 },
	{ CH_L006_W8, 5, 0 },
	{ CH_L006_W9, 5, 0 },
	{ CH_L006_W10, 6, 0 },
	{ CH_L006_W11, 6, 0 },
	{ CH_L006_W12, 7, 0 },
	{ CH_L006_W13, 7, 0 },
	{ CH_L006_W14, 7, 0 },
	{ CH_L006_W13, 7, 0 },
	{ CH_L006_W13, 7, 0 },
	{ CH_L006_W17, 7, 0 },
	{ CH_L006_W18, 7, 0 },
	{ CH_L006_W19, 7, 0 },
	{ CH_L006_W20, 7, 0 },
	{ CH_L006_W21, 7, 0 },
	{ CH_L006_W20, 7, 0 },
	{ CH_L006_W20, 7, 0 },
	{ CH_L006_W20, 7, 0 },
	{ CH_L006_W25, 7, 0 },
	{ CH_L006_W26, 7, 0 },
	{ CH_L006_W27, 7, 0 },
	{ CH_L006_W28, 7, 0 },
	{ CH_L006_W27, 7, 0 },
	{ CH_L006_W30, 7, 0 },
};
static const char *const CH_L006_CARDS[] = { "PlantIceTallnut", "PlantCatFlower", "PlantWinterMelonShroom", "PlantMagnetShroomIce", "PlantIcenut", "PlantIceSquash", "PlantIceSunShroom", "PlantSnowShroom", "PlantSnowBlover", "PlantGraveMine", "PlantPuffPot" };

/* ---- [7] 高冰果 挑战 1 | Challenge_Level3_1D | Preset | FrontlawnNight | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L007_W1[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W3[] = { { "ZombieDigger", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W4[] = { { "ZombieShadow", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W22[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W23[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L007_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L007_WAVES[] = {
	{ CH_L007_W1, 2, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L007_W3, 3, 0 },
	{ CH_L007_W4, 4, 0 },
	{ CH_L007_W5, 3, 0 },
	{ CH_L007_W6, 3, 0 },
	{ CH_L007_W7, 5, 0 },
	{ CH_L007_W8, 6, 0 },
	{ CH_L007_W9, 7, 0 },
	{ CH_L007_W10, 7, 0 },
	{ CH_L007_W11, 8, 0 },
	{ CH_L007_W12, 9, 0 },
	{ CH_L007_W13, 10, 0 },
	{ CH_L007_W14, 10, 0 },
	{ CH_L007_W15, 10, 0 },
	{ CH_L007_W15, 10, 0 },
	{ CH_L007_W17, 10, 0 },
	{ CH_L007_W18, 10, 0 },
	{ CH_L007_W19, 10, 0 },
	{ CH_L007_W20, 9, 0 },
	{ CH_L007_W21, 10, 0 },
	{ CH_L007_W22, 9, 0 },
	{ CH_L007_W23, 10, 0 },
	{ CH_L007_W23, 10, 0 },
	{ CH_L007_W25, 10, 0 },
	{ CH_L007_W26, 10, 0 },
	{ CH_L007_W27, 10, 0 },
	{ CH_L007_W28, 10, 0 },
	{ CH_L007_W27, 10, 0 },
	{ CH_L007_W30, 10, 0 },
};

/* ---- [8] 高冰果 挑战 2 | Challenge_Level3_2 | Choose | FrontlawnNightCold | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L008_W2[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W3[] = { { "ZombieLadder", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalSquash", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W4[] = { { "ZombieNormalSquash", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L008_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L008_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L008_W2, 2, 0 },
	{ CH_L008_W3, 3, 0 },
	{ CH_L008_W4, 3, 0 },
	{ CH_L008_W5, 2, 0 },
	{ CH_L008_W6, 2, 0 },
	{ CH_L008_W7, 4, 0 },
	{ CH_L008_W8, 5, 0 },
	{ CH_L008_W9, 5, 0 },
	{ CH_L008_W10, 6, 0 },
	{ CH_L008_W11, 6, 0 },
	{ CH_L008_W12, 7, 0 },
	{ CH_L008_W13, 7, 0 },
	{ CH_L008_W14, 7, 0 },
	{ CH_L008_W13, 7, 0 },
	{ CH_L008_W13, 7, 0 },
	{ CH_L008_W17, 7, 0 },
	{ CH_L008_W18, 7, 0 },
	{ CH_L008_W19, 7, 0 },
	{ CH_L008_W20, 7, 0 },
	{ CH_L008_W21, 7, 0 },
	{ CH_L008_W20, 7, 0 },
	{ CH_L008_W20, 7, 0 },
	{ CH_L008_W20, 7, 0 },
	{ CH_L008_W25, 7, 0 },
	{ CH_L008_W26, 7, 0 },
	{ CH_L008_W27, 7, 0 },
	{ CH_L008_W28, 7, 0 },
	{ CH_L008_W27, 7, 0 },
	{ CH_L008_W30, 7, 0 },
};
static const char *const CH_L008_CARDS[] = { "PlantIceTallnut" };

/* ---- [9] 高冰果 挑战 2 | Challenge_Level3_2D | Choose | FrontlawnNightCold | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L009_W1[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W3[] = { { "ZombieLadder", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W4[] = { { "ZombieNormalSquash", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombiePaper", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W22[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W23[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieJacksonX", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboni", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L009_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieZamboni", -1, 4 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L009_WAVES[] = {
	{ CH_L009_W1, 2, 0 },
	{ CH_L008_W2, 2, 0 },
	{ CH_L009_W3, 3, 0 },
	{ CH_L009_W4, 4, 0 },
	{ CH_L009_W5, 3, 0 },
	{ CH_L009_W6, 3, 0 },
	{ CH_L009_W7, 5, 0 },
	{ CH_L009_W8, 6, 0 },
	{ CH_L009_W9, 7, 0 },
	{ CH_L009_W10, 7, 0 },
	{ CH_L009_W11, 8, 0 },
	{ CH_L009_W12, 9, 0 },
	{ CH_L009_W13, 10, 0 },
	{ CH_L009_W14, 10, 0 },
	{ CH_L009_W15, 10, 0 },
	{ CH_L009_W15, 10, 0 },
	{ CH_L009_W17, 10, 0 },
	{ CH_L009_W18, 10, 0 },
	{ CH_L009_W19, 10, 0 },
	{ CH_L009_W20, 9, 0 },
	{ CH_L009_W21, 10, 0 },
	{ CH_L009_W22, 9, 0 },
	{ CH_L009_W23, 10, 0 },
	{ CH_L009_W23, 10, 0 },
	{ CH_L009_W25, 10, 0 },
	{ CH_L009_W26, 10, 0 },
	{ CH_L009_W27, 10, 0 },
	{ CH_L009_W28, 10, 0 },
	{ CH_L009_W27, 10, 0 },
	{ CH_L009_W30, 10, 0 },
};

/* ---- [10] 高冰果 挑战 3 | Challenge_Level3_3 | Choose | BackyardFull | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L010_W3[] = { { "ZombieLadder", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W4[] = { { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L010_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L010_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L010_W3, 3, 0 },
	{ CH_L010_W4, 3, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L010_W7, 4, 0 },
	{ CH_L010_W8, 5, 0 },
	{ CH_L010_W9, 5, 0 },
	{ CH_L010_W10, 6, 0 },
	{ CH_L010_W11, 6, 0 },
	{ CH_L010_W12, 7, 0 },
	{ CH_L010_W13, 7, 0 },
	{ CH_L010_W14, 7, 0 },
	{ CH_L010_W13, 7, 0 },
	{ CH_L010_W13, 7, 0 },
	{ CH_L010_W17, 7, 0 },
	{ CH_L010_W18, 7, 0 },
	{ CH_L010_W19, 7, 0 },
	{ CH_L010_W20, 7, 0 },
	{ CH_L010_W21, 7, 0 },
	{ CH_L010_W20, 7, 0 },
	{ CH_L010_W20, 7, 0 },
	{ CH_L010_W20, 7, 0 },
	{ CH_L010_W25, 7, 0 },
	{ CH_L010_W26, 7, 0 },
	{ CH_L010_W27, 7, 0 },
	{ CH_L010_W28, 7, 0 },
	{ CH_L010_W27, 7, 0 },
	{ CH_L010_W30, 7, 0 },
};

/* ---- [11] 高冰果 挑战 3 | Challenge_Level3_3D | Choose | BackyardFull | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L011_W1[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W3[] = { { "ZombieLadder", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W4[] = { { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W23[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L011_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieJackboxSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L011_WAVES[] = {
	{ CH_L011_W1, 2, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L011_W3, 4, 0 },
	{ CH_L011_W4, 4, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L011_W7, 5, 0 },
	{ CH_L011_W8, 6, 0 },
	{ CH_L011_W9, 6, 0 },
	{ CH_L010_W10, 6, 0 },
	{ CH_L011_W11, 8, 0 },
	{ CH_L010_W12, 7, 0 },
	{ CH_L011_W13, 8, 0 },
	{ CH_L011_W14, 9, 0 },
	{ CH_L011_W13, 8, 0 },
	{ CH_L011_W13, 8, 0 },
	{ CH_L011_W17, 9, 0 },
	{ CH_L011_W18, 8, 0 },
	{ CH_L011_W19, 9, 0 },
	{ CH_L011_W20, 8, 0 },
	{ CH_L011_W21, 9, 0 },
	{ CH_L011_W20, 8, 0 },
	{ CH_L011_W23, 9, 0 },
	{ CH_L011_W23, 9, 0 },
	{ CH_L011_W25, 9, 0 },
	{ CH_L011_W26, 9, 0 },
	{ CH_L011_W27, 9, 0 },
	{ CH_L011_W28, 9, 0 },
	{ CH_L011_W27, 9, 0 },
	{ CH_L011_W30, 9, 0 },
};

/* ---- [12] 汉堡射手 挑战 1 | Challenge_Level4_1 | Preset | Backyard | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L012_W1[] = { { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W2[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W24[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 4 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieGargantuar", -1, 5 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W29[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L012_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieGargantuar", -1, 5 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L012_WAVES[] = {
	{ CH_L012_W1, 1, 0 },
	{ CH_L012_W2, 2, 0 },
	{ CH_L012_W3, 3, 0 },
	{ CH_L010_W4, 3, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L012_W7, 4, 0 },
	{ CH_L012_W8, 5, 0 },
	{ CH_L012_W9, 5, 0 },
	{ CH_L012_W10, 6, 0 },
	{ CH_L012_W11, 6, 0 },
	{ CH_L012_W12, 7, 0 },
	{ CH_L012_W13, 7, 0 },
	{ CH_L012_W14, 7, 0 },
	{ CH_L012_W13, 7, 0 },
	{ CH_L012_W13, 7, 0 },
	{ CH_L012_W17, 7, 0 },
	{ CH_L012_W18, 7, 0 },
	{ CH_L012_W19, 7, 0 },
	{ CH_L012_W19, 7, 0 },
	{ CH_L012_W21, 7, 0 },
	{ CH_L012_W19, 7, 0 },
	{ CH_L012_W19, 7, 0 },
	{ CH_L012_W24, 7, 0 },
	{ CH_L012_W25, 7, 0 },
	{ CH_L012_W26, 7, 0 },
	{ CH_L012_W27, 7, 0 },
	{ CH_L012_W28, 7, 0 },
	{ CH_L012_W29, 7, 0 },
	{ CH_L012_W30, 7, 0 },
};
static const char *const CH_L012_CARDS[] = { "PlantHamburger", "PlantPeaLilyPad", "PlantCatFlower", "PlantKabbageTail", "PlantMelonpult", "PlantReCactus", "PlantSeaNut", "PlantSunMine", "PlantCactusBlover", "PlantSunBomb", "PlantTanglekelpH" };

/* ---- [13] 汉堡射手 挑战 1 | Challenge_Level4_1D | Preset | Backyard | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L013_W1[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W2[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieGargantuar", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuarArmed", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieGargantuar", -1, 4 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieGargantuar", -1, 5 }, { "ZombiePolestriker", -1, 5 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 5 }, { "ZombiePolestriker", -1, 5 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieGargantuarArmed", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieGargantuarArmed", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W23[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieGargantuar", -1, 5 }, { "ZombiePolestriker", -1, 5 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieGargantuarArmed", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W24[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 4 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 6 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 6 }, { "ZombieGargantuarArmed", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 6 }, { "ZombieGargantuarArmed", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieGargantuar", -1, 5 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 6 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W29[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 4 }, { "ZombieGargantuar", -1, 6 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuarArmed", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L013_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieDolphiSN", -1, 6 }, { "ZombieGargantuar", -1, 5 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 6 }, { "ZombieGargantuarArmed", -1, 6 } };
static const TowerDefenseLevelWaveConfig CH_L013_WAVES[] = {
	{ CH_L013_W1, 2, 0 },
	{ CH_L013_W2, 3, 0 },
	{ CH_L013_W3, 4, 0 },
	{ CH_L010_W4, 3, 0 },
	{ CH_L013_W5, 4, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L013_W7, 5, 0 },
	{ CH_L013_W8, 6, 0 },
	{ CH_L013_W9, 6, 0 },
	{ CH_L012_W10, 6, 0 },
	{ CH_L013_W11, 8, 0 },
	{ CH_L013_W12, 8, 0 },
	{ CH_L013_W13, 9, 0 },
	{ CH_L013_W14, 8, 0 },
	{ CH_L013_W15, 9, 0 },
	{ CH_L013_W16, 8, 0 },
	{ CH_L013_W17, 9, 0 },
	{ CH_L013_W18, 9, 0 },
	{ CH_L013_W19, 9, 0 },
	{ CH_L013_W20, 9, 0 },
	{ CH_L013_W21, 9, 0 },
	{ CH_L013_W20, 9, 0 },
	{ CH_L013_W23, 9, 0 },
	{ CH_L013_W24, 9, 0 },
	{ CH_L013_W25, 9, 0 },
	{ CH_L013_W26, 9, 0 },
	{ CH_L013_W27, 9, 0 },
	{ CH_L013_W28, 9, 0 },
	{ CH_L013_W29, 9, 0 },
	{ CH_L013_W30, 9, 0 },
};

/* ---- [14] 汉堡射手 挑战 2 | Challenge_Level4_2 | Choose | Frontlawn | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L014_W2[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W4[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W5[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W7[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W10[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W11[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W12[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W13[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W14[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W17[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W18[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W19[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W21[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W24[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W25[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalWallnut", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W26[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W27[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W28[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalWallnut", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W29[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 4 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L014_W30[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalWallnut", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L014_WAVES[] = {
	{ CH_L012_W1, 1, 0 },
	{ CH_L014_W2, 2, 0 },
	{ CH_L014_W3, 3, 0 },
	{ CH_L014_W4, 3, 0 },
	{ CH_L014_W5, 2, 0 },
	{ CH_L014_W6, 2, 0 },
	{ CH_L014_W7, 4, 0 },
	{ CH_L014_W8, 5, 0 },
	{ CH_L014_W9, 5, 0 },
	{ CH_L014_W10, 6, 0 },
	{ CH_L014_W11, 6, 0 },
	{ CH_L014_W12, 7, 0 },
	{ CH_L014_W13, 7, 0 },
	{ CH_L014_W14, 7, 0 },
	{ CH_L014_W13, 7, 0 },
	{ CH_L014_W13, 7, 0 },
	{ CH_L014_W17, 7, 0 },
	{ CH_L014_W18, 7, 0 },
	{ CH_L014_W19, 7, 0 },
	{ CH_L014_W19, 7, 0 },
	{ CH_L014_W21, 7, 0 },
	{ CH_L014_W19, 7, 0 },
	{ CH_L014_W19, 7, 0 },
	{ CH_L014_W24, 7, 0 },
	{ CH_L014_W25, 7, 0 },
	{ CH_L014_W26, 7, 0 },
	{ CH_L014_W27, 7, 0 },
	{ CH_L014_W28, 7, 0 },
	{ CH_L014_W29, 7, 0 },
	{ CH_L014_W30, 7, 0 },
};
static const char *const CH_L014_CARDS[] = { "PlantHamburger" };

/* ---- [15] 汉堡射手 挑战 2 | Challenge_Level4_2D | Choose | Frontlawn | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L015_W1[] = { { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W4[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W7[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W10[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W12[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W13[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W14[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W16[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W17[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W18[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W19[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W21[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W24[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W25[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W26[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W27[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W28[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieMagnetic", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W29[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 4 }, { "ZombieLadder", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L015_W30[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L015_WAVES[] = {
	{ CH_L015_W1, 1, 0 },
	{ CH_L014_W2, 2, 0 },
	{ CH_L014_W3, 3, 0 },
	{ CH_L015_W4, 4, 0 },
	{ CH_L014_W5, 2, 0 },
	{ CH_L014_W6, 2, 0 },
	{ CH_L015_W7, 5, 0 },
	{ CH_L014_W8, 5, 0 },
	{ CH_L014_W9, 5, 0 },
	{ CH_L015_W10, 7, 0 },
	{ CH_L014_W11, 6, 0 },
	{ CH_L015_W12, 8, 0 },
	{ CH_L015_W13, 9, 0 },
	{ CH_L015_W14, 9, 0 },
	{ CH_L015_W13, 9, 0 },
	{ CH_L015_W16, 9, 0 },
	{ CH_L015_W17, 9, 0 },
	{ CH_L015_W18, 9, 0 },
	{ CH_L015_W19, 9, 0 },
	{ CH_L015_W19, 9, 0 },
	{ CH_L015_W21, 9, 0 },
	{ CH_L015_W19, 9, 0 },
	{ CH_L015_W19, 9, 0 },
	{ CH_L015_W24, 9, 0 },
	{ CH_L015_W25, 9, 0 },
	{ CH_L015_W26, 9, 0 },
	{ CH_L015_W27, 9, 0 },
	{ CH_L015_W28, 9, 0 },
	{ CH_L015_W29, 9, 0 },
	{ CH_L015_W30, 9, 0 },
};

/* ---- [16] 汉堡射手 挑战 3 | Challenge_Level4_3 | Choose | FrontlawnNightBig | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L016_W2[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W4[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W5[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W6[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W7[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W8[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W9[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W11[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W12[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W13[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W14[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W17[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W18[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W19[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W21[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W24[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W25[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 4 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W26[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W27[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W28[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombieJacksonX", -1, 5 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W29[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 4 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L016_W30[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieJacksonX", -1, 5 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L016_WAVES[] = {
	{ CH_L012_W1, 1, 0 },
	{ CH_L016_W2, 2, 0 },
	{ CH_L016_W3, 3, 0 },
	{ CH_L016_W4, 3, 0 },
	{ CH_L016_W5, 2, 0 },
	{ CH_L016_W6, 2, 0 },
	{ CH_L016_W7, 4, 0 },
	{ CH_L016_W8, 5, 0 },
	{ CH_L016_W9, 5, 0 },
	{ CH_L016_W10, 6, 0 },
	{ CH_L016_W11, 6, 0 },
	{ CH_L016_W12, 7, 0 },
	{ CH_L016_W13, 7, 0 },
	{ CH_L016_W14, 7, 0 },
	{ CH_L016_W13, 7, 0 },
	{ CH_L016_W13, 7, 0 },
	{ CH_L016_W17, 7, 0 },
	{ CH_L016_W18, 7, 0 },
	{ CH_L016_W19, 7, 0 },
	{ CH_L016_W19, 7, 0 },
	{ CH_L016_W21, 7, 0 },
	{ CH_L016_W19, 7, 0 },
	{ CH_L016_W19, 7, 0 },
	{ CH_L016_W24, 7, 0 },
	{ CH_L016_W25, 7, 0 },
	{ CH_L016_W26, 7, 0 },
	{ CH_L016_W27, 7, 0 },
	{ CH_L016_W28, 7, 0 },
	{ CH_L016_W29, 7, 0 },
	{ CH_L016_W30, 7, 0 },
};

/* ---- [17] 汉堡射手 挑战 3 | Challenge_Level4_3D | Choose | FrontlawnNightBig | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L017_W1[] = { { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W2[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W3[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W4[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W7[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W8[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W9[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W11[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W12[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W13[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W14[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W17[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W18[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W19[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W21[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W24[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W25[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 4 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W26[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W27[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W28[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieJacksonX", -1, 5 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W29[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 4 }, { "ZombieJacksonX", -1, 3 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L017_W30[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieJacksonX", -1, 5 }, { "ZombieAxe", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L017_WAVES[] = {
	{ CH_L017_W1, 1, 0 },
	{ CH_L017_W2, 2, 0 },
	{ CH_L017_W3, 3, 0 },
	{ CH_L017_W4, 3, 0 },
	{ CH_L016_W5, 2, 0 },
	{ CH_L016_W6, 2, 0 },
	{ CH_L017_W7, 4, 0 },
	{ CH_L017_W8, 5, 0 },
	{ CH_L017_W9, 5, 0 },
	{ CH_L017_W10, 6, 0 },
	{ CH_L017_W11, 6, 0 },
	{ CH_L017_W12, 7, 0 },
	{ CH_L017_W13, 7, 0 },
	{ CH_L017_W14, 7, 0 },
	{ CH_L017_W13, 7, 0 },
	{ CH_L017_W13, 7, 0 },
	{ CH_L017_W17, 7, 0 },
	{ CH_L017_W18, 7, 0 },
	{ CH_L017_W19, 7, 0 },
	{ CH_L017_W19, 7, 0 },
	{ CH_L017_W21, 7, 0 },
	{ CH_L017_W19, 7, 0 },
	{ CH_L017_W19, 7, 0 },
	{ CH_L017_W24, 7, 0 },
	{ CH_L017_W25, 7, 0 },
	{ CH_L017_W26, 7, 0 },
	{ CH_L017_W27, 7, 0 },
	{ CH_L017_W28, 7, 0 },
	{ CH_L017_W29, 7, 0 },
	{ CH_L017_W30, 7, 0 },
};

/* ---- [18] 热狗射手 挑战 1 | Challenge_Level5_1 | Conveyor | FrontlawnNightBig | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L018_W1[] = { { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W2[] = { { "ZombiePogo", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W3[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W4[] = { { "ZombieShadow", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W5[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W6[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W7[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W8[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W9[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieGargantuarDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W11[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W12[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W13[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W14[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W17[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W18[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W19[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W20[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuarDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W21[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGargantuarDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W22[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W25[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuarDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W26[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W27[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGargantuarDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W28[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePolestriker", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L018_W30[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieGargantuarDigger", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L018_WAVES[] = {
	{ CH_L018_W1, 1, 0 },
	{ CH_L018_W2, 2, 0 },
	{ CH_L018_W3, 3, 0 },
	{ CH_L018_W4, 3, 0 },
	{ CH_L018_W5, 2, 0 },
	{ CH_L018_W6, 2, 0 },
	{ CH_L018_W7, 4, 0 },
	{ CH_L018_W8, 5, 0 },
	{ CH_L018_W9, 6, 0 },
	{ CH_L018_W10, 7, 0 },
	{ CH_L018_W11, 7, 0 },
	{ CH_L018_W12, 7, 0 },
	{ CH_L018_W13, 8, 0 },
	{ CH_L018_W14, 7, 0 },
	{ CH_L018_W13, 8, 0 },
	{ CH_L018_W13, 8, 0 },
	{ CH_L018_W17, 8, 0 },
	{ CH_L018_W18, 8, 0 },
	{ CH_L018_W19, 8, 0 },
	{ CH_L018_W20, 8, 0 },
	{ CH_L018_W21, 8, 0 },
	{ CH_L018_W22, 7, 0 },
	{ CH_L018_W20, 8, 0 },
	{ CH_L018_W22, 7, 0 },
	{ CH_L018_W25, 8, 0 },
	{ CH_L018_W26, 7, 0 },
	{ CH_L018_W27, 8, 0 },
	{ CH_L018_W28, 7, 0 },
	{ CH_L018_W27, 8, 0 },
	{ CH_L018_W30, 8, 0 },
};
static const char *const CH_L018_CARDS[] = { "" };

/* ---- [19] 热狗射手 挑战 2 | Challenge_Level5_2 | Choose | FrontlawnNightCold | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L019_W1[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W4[] = { { "ZombieDigger", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDigger", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W22[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShieldArmor", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L019_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieImpSnail", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L019_WAVES[] = {
	{ CH_L019_W1, 2, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L019_W3, 4, 0 },
	{ CH_L019_W4, 4, 0 },
	{ CH_L019_W5, 3, 0 },
	{ CH_L019_W6, 3, 0 },
	{ CH_L019_W7, 6, 0 },
	{ CH_L019_W8, 7, 0 },
	{ CH_L019_W9, 7, 0 },
	{ CH_L019_W10, 8, 0 },
	{ CH_L019_W11, 8, 0 },
	{ CH_L019_W12, 9, 0 },
	{ CH_L019_W13, 10, 0 },
	{ CH_L019_W14, 9, 0 },
	{ CH_L019_W15, 10, 0 },
	{ CH_L019_W15, 10, 0 },
	{ CH_L019_W17, 10, 0 },
	{ CH_L019_W18, 10, 0 },
	{ CH_L019_W19, 10, 0 },
	{ CH_L019_W20, 10, 0 },
	{ CH_L019_W21, 10, 0 },
	{ CH_L019_W22, 9, 0 },
	{ CH_L019_W20, 10, 0 },
	{ CH_L019_W22, 9, 0 },
	{ CH_L019_W25, 10, 0 },
	{ CH_L019_W26, 9, 0 },
	{ CH_L019_W27, 10, 0 },
	{ CH_L019_W28, 9, 0 },
	{ CH_L019_W27, 10, 0 },
	{ CH_L019_W30, 10, 0 },
};
static const char *const CH_L019_CARDS[] = { "PlantHotDog" };

/* ---- [20] 热狗射手 挑战 3 | Challenge_Level5_3 | Choose | Backyard | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L020_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W4[] = { { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePaperball", -1, 2 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDiscoFire", -1, 4 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieDiscoFire", -1, 4 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 3 }, { "ZombiePaperball", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W22[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieLadder", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 4 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L020_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 4 }, { "ZombiePaperball", -1, 4 }, { "ZombieDiscoFire", -1, 4 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L020_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L020_W2, 3, 0 },
	{ CH_L020_W3, 4, 0 },
	{ CH_L020_W4, 4, 0 },
	{ CH_L020_W5, 3, 0 },
	{ CH_L020_W6, 3, 0 },
	{ CH_L020_W7, 6, 0 },
	{ CH_L020_W8, 7, 0 },
	{ CH_L020_W9, 7, 0 },
	{ CH_L020_W10, 8, 0 },
	{ CH_L020_W11, 8, 0 },
	{ CH_L020_W12, 9, 0 },
	{ CH_L020_W13, 10, 0 },
	{ CH_L020_W14, 9, 0 },
	{ CH_L020_W15, 10, 0 },
	{ CH_L020_W15, 10, 0 },
	{ CH_L020_W17, 10, 0 },
	{ CH_L020_W18, 10, 0 },
	{ CH_L020_W19, 10, 0 },
	{ CH_L020_W20, 10, 0 },
	{ CH_L020_W21, 10, 0 },
	{ CH_L020_W22, 9, 0 },
	{ CH_L020_W20, 10, 0 },
	{ CH_L020_W22, 9, 0 },
	{ CH_L020_W25, 10, 0 },
	{ CH_L020_W26, 9, 0 },
	{ CH_L020_W27, 10, 0 },
	{ CH_L020_W28, 9, 0 },
	{ CH_L020_W27, 10, 0 },
	{ CH_L020_W30, 10, 0 },
};

/* ---- [21] 毁灭加农炮 挑战 1 | Challenge_Level6_1 | Preset | Frontlawn | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L021_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W3[] = { { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W4[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W7[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W10[] = { { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W11[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombiePaperball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombiePaperball", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W22[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W23[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombiePaperball", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombiePaperball", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombiePaperball", -1, 4 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L021_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombiePaperball", -1, 4 }, { "ZombieGargantuar", -1, 4 }, { "ZombieNormalLmitater", -1, 4 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L021_WAVES[] = {
	{ CH_L021_W1, 2, 0 },
	{ CH_L003_W2, 2, 0 },
	{ CH_L021_W3, 3, 0 },
	{ CH_L021_W4, 2, 0 },
	{ CH_L021_W5, 3, 0 },
	{ CH_L021_W6, 2, 0 },
	{ CH_L021_W7, 3, 0 },
	{ CH_L021_W8, 4, 0 },
	{ CH_L021_W9, 4, 0 },
	{ CH_L021_W10, 6, 0 },
	{ CH_L021_W11, 6, 0 },
	{ CH_L021_W12, 5, 0 },
	{ CH_L021_W13, 6, 0 },
	{ CH_L021_W14, 8, 0 },
	{ CH_L021_W15, 10, 0 },
	{ CH_L021_W15, 10, 0 },
	{ CH_L021_W17, 10, 0 },
	{ CH_L021_W18, 10, 0 },
	{ CH_L021_W19, 10, 0 },
	{ CH_L021_W20, 10, 0 },
	{ CH_L021_W21, 10, 0 },
	{ CH_L021_W22, 9, 0 },
	{ CH_L021_W23, 10, 0 },
	{ CH_L021_W22, 9, 0 },
	{ CH_L021_W25, 10, 0 },
	{ CH_L021_W26, 8, 0 },
	{ CH_L021_W27, 10, 0 },
	{ CH_L021_W28, 8, 0 },
	{ CH_L021_W27, 10, 0 },
	{ CH_L021_W30, 10, 0 },
};
static const char *const CH_L021_CARDS[] = { "PlantSunShroom", "PlantSunBean", "PlantDoomCobCannon", "PlantPotatoCobCannon", "PlantWallnutSquash", "PlantJalaNut", "PlantSnowBlover", "PlantCactusBlover", "PlantSunMine", "PlantSpringFumeShroom", "PlantCoffeebean"
};

/* ---- [22] 毁灭加农炮 挑战 2 | Challenge_Level6_2 | Choose | FrontlawnBig | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L022_W1[] = { { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W4[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonpult", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W22[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W26[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W27[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonpult", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L022_W30[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonpult", -1, 4 }, { "ZombieNormalWallnutABC", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L022_WAVES[] = {
	{ CH_L022_W1, 1, 0 },
	{ CH_L003_W4, 2, 0 },
	{ CH_L022_W3, 3, 0 },
	{ CH_L022_W4, 3, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L022_W7, 6, 0 },
	{ CH_L022_W8, 7, 0 },
	{ CH_L022_W9, 7, 0 },
	{ CH_L022_W10, 8, 0 },
	{ CH_L022_W11, 8, 0 },
	{ CH_L022_W12, 9, 0 },
	{ CH_L022_W13, 10, 0 },
	{ CH_L022_W14, 9, 0 },
	{ CH_L022_W13, 10, 0 },
	{ CH_L022_W13, 10, 0 },
	{ CH_L022_W17, 10, 0 },
	{ CH_L022_W18, 10, 0 },
	{ CH_L022_W19, 10, 0 },
	{ CH_L022_W20, 10, 0 },
	{ CH_L022_W21, 10, 0 },
	{ CH_L022_W22, 9, 0 },
	{ CH_L022_W20, 10, 0 },
	{ CH_L022_W22, 9, 0 },
	{ CH_L022_W25, 10, 0 },
	{ CH_L022_W26, 9, 0 },
	{ CH_L022_W27, 10, 0 },
	{ CH_L022_W28, 9, 0 },
	{ CH_L022_W27, 10, 0 },
	{ CH_L022_W30, 10, 0 },
};
static const char *const CH_L022_CARDS[] = { "PlantDoomCobCannon" };

/* ---- [23] 毁灭加农炮 挑战 3 | Challenge_Level6_3 | Choose | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L023_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieMagnetic", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieMagnetic", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieMagnetic", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieMagnetic", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieGargantuarZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieGargantuarZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L023_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieGargantuarZamboni", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L023_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L022_W3, 3, 0 },
	{ CH_L022_W4, 3, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L023_W7, 4, 0 },
	{ CH_L023_W8, 5, 0 },
	{ CH_L023_W9, 5, 0 },
	{ CH_L023_W10, 6, 0 },
	{ CH_L023_W11, 6, 0 },
	{ CH_L023_W12, 6, 0 },
	{ CH_L023_W13, 7, 0 },
	{ CH_L023_W14, 7, 0 },
	{ CH_L023_W13, 7, 0 },
	{ CH_L023_W13, 7, 0 },
	{ CH_L023_W17, 6, 0 },
	{ CH_L023_W18, 7, 0 },
	{ CH_L023_W19, 7, 0 },
	{ CH_L023_W20, 7, 0 },
	{ CH_L023_W21, 7, 0 },
};

/* ---- [24] 豌豆大炮 挑战 1 | Challenge_Level7_1 | Preset | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L024_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L024_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L024_WAVES[] = {
	{ CH_L024_W1, 2, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L024_W4, 3, 0 },
	{ CH_L024_W5, 3, 0 },
	{ CH_L024_W6, 4, 0 },
	{ CH_L024_W7, 4, 0 },
	{ CH_L024_W8, 5, 0 },
	{ CH_L024_W9, 5, 0 },
	{ CH_L024_W10, 6, 0 },
	{ CH_L024_W11, 7, 0 },
	{ CH_L024_W12, 8, 0 },
	{ CH_L024_W13, 5, 0 },
	{ CH_L024_W14, 9, 0 },
	{ CH_L024_W15, 8, 0 },
	{ CH_L024_W16, 9, 0 },
	{ CH_L024_W17, 8, 0 },
	{ CH_L024_W18, 9, 0 },
	{ CH_L024_W19, 9, 0 },
	{ CH_L024_W20, 9, 0 },
	{ CH_L024_W21, 9, 0 },
};
static const char *const CH_L024_CARDS[] = { "PlantPeaCannon", "PlantSunShroom", "PlantPeaShooterSingle", "PlantSunflowerPea", "PlantWallnut", "PlantFirenut", "PlantSunBomb", "PlantSunMine" };

/* ---- [25] 豌豆大炮 挑战 2 | Challenge_Level7_2 | Preset | FrontlawnNight | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L025_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W4[] = { { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W7[] = { { "ZombiePogo", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W8[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W9[] = { { "ZombiePogo", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W11[] = { { "ZombiePaperball", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W12[] = { { "ZombiePaperball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W13[] = { { "ZombieYetiFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L025_W14[] = { { "ZombiePaperball", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L025_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L025_W3, 2, 0 },
	{ CH_L025_W4, 3, 0 },
	{ CH_L025_W5, 3, 0 },
	{ CH_L025_W6, 3, 0 },
	{ CH_L025_W7, 4, 0 },
	{ CH_L025_W8, 4, 0 },
	{ CH_L025_W9, 5, 0 },
	{ CH_L025_W10, 4, 0 },
	{ CH_L025_W11, 5, 0 },
	{ CH_L025_W12, 5, 0 },
	{ CH_L025_W13, 5, 0 },
	{ CH_L025_W14, 6, 0 },
};
static const char *const CH_L025_CARDS[] = { "PlantCherryPea", "PlantSunBomb", "PlantIceSunShroom" };

/* ---- [26] 豌豆大炮 挑战 3 | Challenge_Level7_3 | Conveyor | FrontlawnBig | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L026_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W2[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W6[] = { { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W7[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W8[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W9[] = { { "ZombieDiscoFire", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W10[] = { { "ZombieCatapult", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W11[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W12[] = { { "ZombieCatapult", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieNormalWallnut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W13[] = { { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W14[] = { { "ZombieDiscoFire", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W15[] = { { "ZombieCatapult", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W16[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W17[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieCatapult", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W18[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W19[] = { { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W20[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L026_W21[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieCatapult", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L026_WAVES[] = {
	{ CH_L026_W1, 2, 0 },
	{ CH_L026_W2, 2, 0 },
	{ CH_L026_W3, 3, 0 },
	{ CH_L026_W4, 4, 0 },
	{ CH_L026_W5, 5, 0 },
	{ CH_L026_W6, 5, 0 },
	{ CH_L026_W7, 5, 0 },
	{ CH_L026_W8, 7, 0 },
	{ CH_L026_W9, 6, 0 },
	{ CH_L026_W10, 7, 0 },
	{ CH_L026_W11, 5, 0 },
	{ CH_L026_W12, 5, 0 },
	{ CH_L026_W13, 5, 0 },
	{ CH_L026_W14, 7, 0 },
	{ CH_L026_W15, 6, 0 },
	{ CH_L026_W16, 6, 0 },
	{ CH_L026_W17, 7, 0 },
	{ CH_L026_W18, 5, 0 },
	{ CH_L026_W19, 5, 0 },
	{ CH_L026_W20, 6, 0 },
	{ CH_L026_W21, 8, 0 },
};

/* ---- [27] 冰瓜香蒲 挑战 1 | Challenge_Level8_1 | Preset | Backyard | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L027_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphinrider", 4, 1 }, { "ZombieDolphinrider", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieDolphinrider", 3, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShark", 4, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W9[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShark", 3, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShark", 3, 1 }, { "ZombieDolphinrider", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShark", 4, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphinrider", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W12[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShark", 4, 1 }, { "ZombieDolphinrider", 4, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuckRider", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShark", 3, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieShark", 4, 2 }, { "ZombieDolphinrider", 3, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieShark", 4, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieShark", 3, 1 }, { "ZombieDolphinrider", 4, 2 }, { "ZombieShark", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieShark", 4, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W18[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieDolphinrider", 4, 2 }, { "ZombieDolphinrider", 3, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieShark", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W19[] = { { "ZombieDiscopaper", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePaperball", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDolphinrider", 3, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieDolphinrider", 4, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDolphinrider", 3, 2 }, { "ZombieShark", 3, 1 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieShark", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L027_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieDiscopaper", -1, 3 }, { "ZombiePaperball", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieShark", 4, 2 }, { "ZombieShark", 3, 2 }, { "ZombieDolphinrider", 4, 1 }, { "ZombieDolphinrider", 3, 1 } };
static const TowerDefenseLevelWaveConfig CH_L027_WAVES[] = {
	{ CH_L024_W2, 2, 0 },
	{ CH_L027_W2, 3, 0 },
	{ CH_L027_W3, 3, 0 },
	{ CH_L027_W3, 3, 0 },
	{ CH_L027_W5, 3, 0 },
	{ CH_L027_W3, 3, 0 },
	{ CH_L027_W7, 6, 0 },
	{ CH_L027_W8, 7, 0 },
	{ CH_L027_W9, 7, 0 },
	{ CH_L027_W10, 7, 0 },
	{ CH_L027_W11, 7, 0 },
	{ CH_L027_W12, 6, 0 },
	{ CH_L027_W13, 6, 0 },
	{ CH_L027_W14, 7, 0 },
	{ CH_L027_W15, 7, 0 },
	{ CH_L027_W16, 9, 0 },
	{ CH_L027_W17, 8, 0 },
	{ CH_L027_W18, 9, 0 },
	{ CH_L027_W19, 8, 0 },
	{ CH_L027_W20, 9, 0 },
	{ CH_L027_W21, 12, 0 },
};
static const char *const CH_L027_CARDS[] = { "PlantWinterMelonCat", "PlantCatFlower", "PlantCatPumpkin", "PlantLilyPad", "PlantIcenut", "PlantIceSquash", "PlantCaltropSnow", "PlantJalaCherryBomb", "PlantCoffeebean"
};

/* ---- [28] 冰瓜香蒲 挑战 2 | Challenge_Level8_2 | Conveyor | BackyardFull | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L028_W1[] = { { "ZombieDuck", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W2[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieBalloon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W4[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W5[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W6[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W7[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W8[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W9[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W10[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W11[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W12[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieDolphinMJ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W13[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W14[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieDolphinMJ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W15[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphinMJ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W16[] = { { "ZombieDuck", -1, 4 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieDolphinMJ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W17[] = { { "ZombieDuck", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 4 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieDolphinMJ", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W18[] = { { "ZombieDuck", -1, 4 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 4 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieDolphinMJ", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W19[] = { { "ZombieDuck", -1, 4 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloon", -1, 4 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieDolphinMJ", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W20[] = { { "ZombieDuck", -1, 4 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieBalloon", -1, 5 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieDolphinMJ", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L028_W21[] = { { "ZombieDuck", -1, 5 }, { "ZombieNormalWallnut", -1, 5 }, { "ZombieBalloon", -1, 5 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieDolphinMJ", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L028_WAVES[] = {
	{ CH_L028_W1, 2, 0 },
	{ CH_L028_W2, 3, 0 },
	{ CH_L028_W2, 3, 0 },
	{ CH_L028_W4, 4, 0 },
	{ CH_L028_W5, 5, 0 },
	{ CH_L028_W6, 6, 0 },
	{ CH_L028_W7, 7, 0 },
	{ CH_L028_W8, 7, 0 },
	{ CH_L028_W9, 8, 0 },
	{ CH_L028_W10, 8, 0 },
	{ CH_L028_W11, 8, 0 },
	{ CH_L028_W12, 8, 0 },
	{ CH_L028_W13, 8, 0 },
	{ CH_L028_W14, 8, 0 },
	{ CH_L028_W15, 8, 0 },
	{ CH_L028_W16, 8, 0 },
	{ CH_L028_W17, 8, 0 },
	{ CH_L028_W18, 8, 0 },
	{ CH_L028_W19, 8, 0 },
	{ CH_L028_W20, 8, 0 },
	{ CH_L028_W21, 8, 0 },
};

/* ---- [29] 冰瓜香蒲 挑战 3 | Challenge_Level8_3 | Choose | FrontlawnCold | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L029_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSnowPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W9[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W10[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W13[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieYetiFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W15[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W18[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalSnowPea", -1, 6 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieZamboni", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W19[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalSunflower", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieZamboni", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W22[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieZamboni", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W23[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 7 }, { "ZombieNormalSnowPea", -1, 5 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieYetiDigger", -1, 5 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W24[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieYetiDigger", -1, 5 }, { "ZombieYetiFootball", -1, 5 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W25[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieYetiFootball", -1, 5 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieZamboni", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W26[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 1 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieZamboni", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W27[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalSunflower", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieZamboni", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L029_W28[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalSnowPea", -1, 5 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieGargantuarZamboni", -1, 3 }, { "ZombieZamboni", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L029_WAVES[] = {
	{ CH_L024_W1, 2, 0 },
	{ CH_L029_W2, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L029_W4, 3, 0 },
	{ CH_L029_W5, 3, 0 },
	{ CH_L029_W6, 4, 0 },
	{ CH_L029_W7, 6, 0 },
	{ CH_L029_W8, 4, 0 },
	{ CH_L029_W9, 7, 0 },
	{ CH_L029_W10, 8, 0 },
	{ CH_L029_W11, 6, 0 },
	{ CH_L029_W12, 8, 0 },
	{ CH_L029_W13, 7, 0 },
	{ CH_L029_W14, 9, 0 },
	{ CH_L029_W15, 7, 0 },
	{ CH_L029_W16, 7, 0 },
	{ CH_L029_W17, 9, 0 },
	{ CH_L029_W18, 9, 0 },
	{ CH_L029_W19, 9, 0 },
	{ CH_L029_W19, 9, 0 },
	{ CH_L029_W21, 9, 0 },
	{ CH_L029_W22, 9, 0 },
	{ CH_L029_W23, 9, 0 },
	{ CH_L029_W24, 9, 0 },
	{ CH_L029_W25, 9, 0 },
	{ CH_L029_W26, 9, 0 },
	{ CH_L029_W27, 9, 0 },
	{ CH_L029_W28, 9, 0 },
};
static const char *const CH_L029_CARDS[] = { "PlantWinterMelonCat", "PlantCatPumpkin", "PlantCatFlower" };

/* ---- [30] 至尊VIP坚果 挑战 1 | Challenge_Level9_1 | Preset | TreasureIslandFrontLawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L030_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W5[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W6[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W7[] = { { "ZombieDigger", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W11[] = { { "ZombieImppult", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W12[] = { { "ZombieFarmer", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W13[] = { { "ZombieImppult", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W14[] = { { "ZombieFatGold", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W15[] = { { "ZombieFatGold", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W16[] = { { "ZombieImppult", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W17[] = { { "ZombieFarmer", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W18[] = { { "ZombieFatGold", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W19[] = { { "ZombieImppult", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W20[] = { { "ZombieDigger", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L030_W21[] = { { "ZombieFatGold", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L030_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L003_W4, 2, 0 },
	{ CH_L030_W4, 3, 0 },
	{ CH_L030_W5, 3, 0 },
	{ CH_L030_W6, 3, 0 },
	{ CH_L030_W7, 5, 0 },
	{ CH_L030_W8, 4, 0 },
	{ CH_L030_W9, 4, 0 },
	{ CH_L030_W10, 5, 0 },
	{ CH_L030_W11, 4, 0 },
	{ CH_L030_W12, 4, 0 },
	{ CH_L030_W13, 5, 0 },
	{ CH_L030_W14, 4, 0 },
	{ CH_L030_W15, 5, 0 },
	{ CH_L030_W16, 5, 0 },
	{ CH_L030_W17, 5, 0 },
	{ CH_L030_W18, 6, 0 },
	{ CH_L030_W19, 5, 0 },
	{ CH_L030_W20, 6, 0 },
	{ CH_L030_W21, 7, 0 },
};
static const char *const CH_L030_CARDS[] = { "PlantVIPNut", "PlantVIPNut", "PlantVIPNut", "PlantSunShroom", "PlantStarPeater", "PlantTorchwoodStar", "PlantPotatoStar", "PlantMelonpultSpike", "PlantImitaterW", "PlantWallnutHole", "PlantSnowBlover", "PlantDisguiserSunFlower", "PlantJalaTorch", "PlantDoomShroomF", "PlantCoffeebean" };

/* ---- [31] 至尊VIP坚果 挑战 2 | Challenge_Level9_2 | Conveyor | TreasureIslandBackyard | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L031_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDolphinrider", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDolphinrider", -1, 2 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieCaptain", -1, 1 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L031_W21[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L031_WAVES[] = {
	{ CH_L003_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L031_W3, 2, 0 },
	{ CH_L031_W4, 3, 0 },
	{ CH_L031_W5, 4, 0 },
	{ CH_L031_W6, 4, 0 },
	{ CH_L031_W7, 6, 0 },
	{ CH_L031_W8, 5, 0 },
	{ CH_L031_W9, 6, 0 },
	{ CH_L031_W10, 8, 0 },
	{ CH_L031_W11, 6, 0 },
	{ CH_L031_W12, 8, 0 },
	{ CH_L031_W13, 6, 0 },
	{ CH_L031_W14, 8, 0 },
	{ CH_L031_W15, 6, 0 },
	{ CH_L031_W16, 9, 0 },
	{ CH_L031_W17, 7, 0 },
	{ CH_L031_W18, 8, 0 },
	{ CH_L031_W19, 7, 0 },
	{ CH_L031_W20, 9, 0 },
	{ CH_L031_W21, 9, 0 },
};

/* ---- [32] 至尊VIP坚果 挑战 3 | Challenge_Level9_3 | Choose | TreasureIslandFrontLawnNight | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L032_W1[] = { { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W2[] = { { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W3[] = { { "ZombieDigger", -1, 2 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W4[] = { { "ZombieDigger", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W5[] = { { "ZombieDigger", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W6[] = { { "ZombieDigger", -1, 2 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W7[] = { { "ZombieDigger", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W8[] = { { "ZombieDigger", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W9[] = { { "ZombieDigger", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W10[] = { { "ZombieDigger", -1, 4 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W11[] = { { "ZombieDigger", -1, 4 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W12[] = { { "ZombieDigger", -1, 4 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W13[] = { { "ZombieImppult", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieDigger", -1, 4 }, { "ZombieYetiDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L032_W14[] = { { "ZombieDigger", -1, 5 }, { "ZombieYetiDigger", -1, 5 }, { "ZombieImppult", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieBalloonColour", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L032_WAVES[] = {
	{ CH_L032_W1, 1, 0 },
	{ CH_L032_W2, 1, 0 },
	{ CH_L032_W3, 2, 0 },
	{ CH_L032_W4, 2, 0 },
	{ CH_L032_W5, 2, 0 },
	{ CH_L032_W6, 2, 0 },
	{ CH_L032_W7, 3, 0 },
	{ CH_L032_W8, 3, 0 },
	{ CH_L032_W9, 3, 0 },
	{ CH_L032_W10, 3, 0 },
	{ CH_L032_W11, 3, 0 },
	{ CH_L032_W12, 4, 0 },
	{ CH_L032_W13, 4, 0 },
	{ CH_L032_W14, 5, 0 },
};
static const char *const CH_L032_CARDS[] = { "PlantVIPNut" };

/* ---- [33] 黄油忧郁菇 挑战 1 | Challenge_Level10_1 | Preset | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L033_W1[] = { { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W3[] = { { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W4[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W6[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W7[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W8[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W9[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W11[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W12[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W13[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W14[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W15[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W16[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W17[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W18[] = { { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W19[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W20[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L033_W21[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L033_WAVES[] = {
	{ CH_L033_W1, 1, 0 },
	{ CH_L033_W1, 1, 0 },
	{ CH_L033_W3, 1, 0 },
	{ CH_L033_W4, 2, 0 },
	{ CH_L033_W4, 2, 0 },
	{ CH_L033_W6, 3, 0 },
	{ CH_L033_W7, 4, 0 },
	{ CH_L033_W8, 3, 0 },
	{ CH_L033_W9, 5, 0 },
	{ CH_L033_W8, 3, 0 },
	{ CH_L033_W11, 3, 0 },
	{ CH_L033_W12, 5, 0 },
	{ CH_L033_W13, 4, 0 },
	{ CH_L033_W14, 7, 0 },
	{ CH_L033_W15, 6, 0 },
	{ CH_L033_W16, 4, 0 },
	{ CH_L033_W17, 5, 0 },
	{ CH_L033_W18, 6, 0 },
	{ CH_L033_W19, 7, 0 },
	{ CH_L033_W20, 7, 0 },
	{ CH_L033_W21, 7, 0 },
};
static const char *const CH_L033_CARDS[] = { "PlantButterGloomShroom", "PlantScaredySunShroom", "PlantSunPeashooter", "PlantThreePeaterG", "PlantCherryPea", "PlantSnowShroom", "PlantIceShroom", "PlantWinterMelonShroom", "PlantCatFlower" };

/* ---- [34] 黄油忧郁菇 挑战 2 | Challenge_Level10_2 | Conveyor | RoofNight | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L034_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W4[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W6[] = { { "ZombiePogo", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W7[] = { { "ZombieBungi", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W8[] = { { "ZombieBungi", -1, 3 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieBalloonColour", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W10[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W11[] = { { "ZombieFootball", -1, 2 }, { "ZombieBungi", -1, 4 }, { "ZombiePogo", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W12[] = { { "ZombieBungi", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBalloonColour", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W13[] = { { "ZombiePogo", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L034_W14[] = { { "ZombieCatapult", -1, 2 }, { "ZombieBungi", -1, 3 }, { "ZombieHypnotist", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L034_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L034_W2, 2, 0 },
	{ CH_L034_W3, 2, 0 },
	{ CH_L034_W4, 3, 0 },
	{ CH_L034_W5, 3, 0 },
	{ CH_L034_W6, 3, 0 },
	{ CH_L034_W7, 4, 0 },
	{ CH_L034_W8, 6, 0 },
	{ CH_L034_W9, 5, 0 },
	{ CH_L034_W10, 6, 0 },
	{ CH_L034_W11, 5, 0 },
	{ CH_L034_W12, 6, 0 },
	{ CH_L034_W13, 6, 0 },
	{ CH_L034_W14, 8, 0 },
};

/* ---- [35] 黄油忧郁菇 挑战 3 | Challenge_Level10_3 | Choose | FrontlawnThreePart | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L035_W1[] = { { "ZombieNormal", -1, 0 } };
static const TowerDefenseLevelSpawnConfig CH_L035_W7[] = { { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L035_W10[] = { { "ZombieBungi", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L035_W16[] = { { "ZombieBungi", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L035_W21[] = { { "ZombieBungi", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L035_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W7, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W10, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W7, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W16, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W10, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W21, 1, 0 },
};
static const char *const CH_L035_CARDS[] = { "PlantButterGloomShroom", "PlantWallnutSquash", "PlantSquashKing" };

/* ---- [36] 雷果子 挑战 1 | Challenge_Level11_1 | Preset | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L036_W1[] = { { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W3[] = { { "ZombieImpPuffShroom", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W5[] = { { "ZombieImpPuffShroom", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W6[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W8[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieMagnetic", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W10[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W11[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W12[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImpPuffShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W13[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W14[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieMagnetic", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W15[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieMagnetic", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W16[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieImpPuffShroom", -1, 3 }, { "ZombieMagnetic", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W17[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieMagnetic", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W18[] = { { "ZombieAngel", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombiePaperball", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W19[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W20[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImpPuffShroom", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L036_W21[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L036_WAVES[] = {
	{ CH_L036_W1, 1, 0 },
	{ CH_L022_W1, 1, 0 },
	{ CH_L036_W3, 2, 0 },
	{ CH_L036_W4, 2, 0 },
	{ CH_L036_W5, 3, 0 },
	{ CH_L036_W6, 3, 0 },
	{ CH_L036_W6, 3, 0 },
	{ CH_L036_W8, 4, 0 },
	{ CH_L036_W8, 4, 0 },
	{ CH_L036_W10, 5, 0 },
	{ CH_L036_W11, 4, 0 },
	{ CH_L036_W12, 3, 0 },
	{ CH_L036_W13, 5, 0 },
	{ CH_L036_W14, 5, 0 },
	{ CH_L036_W15, 6, 0 },
	{ CH_L036_W16, 6, 0 },
	{ CH_L036_W17, 6, 0 },
	{ CH_L036_W18, 7, 0 },
	{ CH_L036_W19, 7, 0 },
	{ CH_L036_W20, 7, 0 },
	{ CH_L036_W21, 8, 0 },
};
static const char *const CH_L036_CARDS[] = { "PlantSpikeShroom", "PlantWinterMelonShroom", "PlantGloomSquash", "PlantSunShroom", "PlantCactusBlover", "PlantSpringFumeShroom", "PlantChomperPot", "PlantPumpkinCannon", "PlantGarlicChomper", "PlantIceSunShroom" };

/* ---- [37] 雷果子 挑战 2 | Challenge_Level11_2 | Choose | Chess | 20 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L037_W2[] = { { "ZombieHypnotist", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W3[] = { { "ZombieDiscoFire", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W4[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W5[] = { { "ZombieChess", -1, 1 }, { "ZombieHypnotist", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W6[] = { { "ZombieTarget", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W7[] = { { "ZombieHypnotist", -1, 1 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W8[] = { { "ZombiePogoJackson", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieZambonipult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W9[] = { { "ZombieDiscoFire", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W10[] = { { "ZombieTarget", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W11[] = { { "ZombieDiscoFire", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W12[] = { { "ZombieHypnotist", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W13[] = { { "ZombieTarget", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieZambonipult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W14[] = { { "ZombieDiscoFire", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieHypnotist", -1, 1 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W15[] = { { "ZombieHypnotist", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieImppult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W16[] = { { "ZombieChess", -1, 2 }, { "ZombieZambonipult", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieTarget", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W17[] = { { "ZombieFootballGargantuar", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W18[] = { { "ZombieHypnotist", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W19[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieZambonipult", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L037_W20[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieTarget", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieDancerFire", -1, 2 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZambonipult", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L037_WAVES[] = {
	{ CH_L033_W1, 1, 0 },
	{ CH_L037_W2, 2, 0 },
	{ CH_L037_W3, 2, 0 },
	{ CH_L037_W4, 3, 0 },
	{ CH_L037_W5, 3, 0 },
	{ CH_L037_W6, 4, 0 },
	{ CH_L037_W7, 2, 0 },
	{ CH_L037_W8, 3, 0 },
	{ CH_L037_W9, 4, 0 },
	{ CH_L037_W10, 5, 0 },
	{ CH_L037_W11, 3, 0 },
	{ CH_L037_W12, 5, 0 },
	{ CH_L037_W13, 4, 0 },
	{ CH_L037_W14, 4, 0 },
	{ CH_L037_W15, 5, 0 },
	{ CH_L037_W16, 4, 0 },
	{ CH_L037_W17, 3, 0 },
	{ CH_L037_W18, 5, 0 },
	{ CH_L037_W19, 5, 0 },
	{ CH_L037_W20, 8, 0 },
};
static const char *const CH_L037_CARDS[] = { "PlantSpikeShroom" };

/* ---- [38] 雷果子 挑战 3 | Challenge_Level11_3 | Choose | Vampire | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L038_W1[] = { { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W3[] = { { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W4[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W5[] = { { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W6[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W7[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W8[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieGardener", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W9[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W10[] = { { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieGardener", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W11[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieGardener", -1, 2 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W12[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W13[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieGardener", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W14[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W15[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieGardener", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W16[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W17[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieVampire", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W18[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieGardener", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W19[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieGardener", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W20[] = { { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalSunflower", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieGardener", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L038_W21[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieGardener", -1, 2 }, { "ZombieCat", -1, 3 }, { "ZombieJacksonX", -1, 2 }, { "ZombieShieldArmor", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L038_WAVES[] = {
	{ CH_L038_W1, 1, 0 },
	{ CH_L038_W1, 1, 0 },
	{ CH_L038_W3, 1, 0 },
	{ CH_L038_W4, 2, 0 },
	{ CH_L038_W5, 3, 0 },
	{ CH_L038_W6, 3, 0 },
	{ CH_L038_W7, 5, 0 },
	{ CH_L038_W8, 4, 0 },
	{ CH_L038_W9, 4, 0 },
	{ CH_L038_W10, 5, 0 },
	{ CH_L038_W11, 5, 0 },
	{ CH_L038_W12, 5, 0 },
	{ CH_L038_W13, 6, 0 },
	{ CH_L038_W14, 7, 0 },
	{ CH_L038_W15, 8, 0 },
	{ CH_L038_W16, 7, 0 },
	{ CH_L038_W17, 8, 0 },
	{ CH_L038_W18, 7, 0 },
	{ CH_L038_W19, 8, 0 },
	{ CH_L038_W20, 7, 0 },
	{ CH_L038_W21, 8, 0 },
};
static const char *const CH_L038_CARDS[] = { "PlantSpikeShroom", "PlantGraveMine" };

/* ---- [39] 浴火三线射手 挑战 1 | Challenge_Level12_1 | Preset | FrontlawnCold | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L039_W3[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W5[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W7[] = { { "ZombieZamboni", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W9[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieCatapult", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W10[] = { { "ZombieJackson", -1, 1 }, { "ZombieNormalCone", -1, 4 }, { "ZombieZamboni", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W11[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W12[] = { { "ZombieCatapult", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 6 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W13[] = { { "ZombieCatapult", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 6 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W14[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieZamboni", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W15[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W16[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W17[] = { { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W18[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormal", -1, 6 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalScreendoor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W19[] = { { "ZombieSleeper", -1, 4 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W20[] = { { "ZombieSleeper", -1, 4 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalCone", -1, 6 }, { "ZombieCatapult", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L039_W21[] = { { "ZombieZamboni", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieSleeper", -1, 4 }, { "ZombieCatapult", -1, 3 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelWaveConfig CH_L039_WAVES[] = {
	{ CH_L003_W1, 1, 0 },
	{ CH_L024_W1, 2, 0 },
	{ CH_L039_W3, 2, 0 },
	{ CH_L039_W4, 2, 0 },
	{ CH_L039_W5, 3, 0 },
	{ CH_L039_W6, 4, 0 },
	{ CH_L039_W7, 4, 0 },
	{ CH_L039_W8, 4, 0 },
	{ CH_L039_W9, 4, 0 },
	{ CH_L039_W10, 4, 0 },
	{ CH_L039_W11, 4, 0 },
	{ CH_L039_W12, 4, 0 },
	{ CH_L039_W13, 4, 0 },
	{ CH_L039_W14, 5, 0 },
	{ CH_L039_W15, 6, 0 },
	{ CH_L039_W16, 6, 0 },
	{ CH_L039_W17, 5, 0 },
	{ CH_L039_W18, 4, 0 },
	{ CH_L039_W19, 4, 0 },
	{ CH_L039_W20, 5, 0 },
	{ CH_L039_W21, 6, 0 },
};
static const char *const CH_L039_CARDS[] = { "PlantThreePeaterU", "PlantThreePeater", "PlantSunflowerPea", "PlantSunBean", "PlantDisguiserSunFlower", "PlantFirenut", "PlantSunMine", "PlantIceSunMine", "PlantIceSunShroom", "PlantJalaCherryBomb", "PlantCoffeebean"
};

/* ---- [40] 浴火三线射手 挑战 2 | Challenge_Level12_2 | Choose | FrontlawnNightCold | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L040_W1[] = { { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W2[] = { { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W3[] = { { "ZombieYetiFootball", -1, 1 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W4[] = { { "ZombieCat", -1, 1 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W5[] = { { "ZombieImpSnail", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W6[] = { { "ZombieCat", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W7[] = { { "ZombieBungi", -1, 1 }, { "ZombieImpSnail", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W8[] = { { "ZombieYetiFootball", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W9[] = { { "ZombieImpSnail", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W10[] = { { "ZombieCat", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W11[] = { { "ZombieYetiFootball", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W12[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W13[] = { { "ZombieCat", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W14[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombieBungi", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W15[] = { { "ZombieImphacker", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W16[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieImpSnail", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W17[] = { { "ZombieCat", -1, 3 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W18[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieCat", -1, 3 }, { "ZombieImpSnail", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W19[] = { { "ZombieImphacker", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieCat", -1, 3 }, { "ZombieBungi", -1, 2 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W20[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieDiscopaper", -1, 3 }, { "ZombieImpSnail", -1, 3 }, { "ZombieYetiFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L040_W21[] = { { "ZombieImpSnail", -1, 4 }, { "ZombieCat", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L040_WAVES[] = {
	{ CH_L040_W1, 1, 0 },
	{ CH_L040_W2, 1, 0 },
	{ CH_L040_W3, 2, 0 },
	{ CH_L040_W4, 2, 0 },
	{ CH_L040_W5, 2, 0 },
	{ CH_L040_W6, 2, 0 },
	{ CH_L040_W7, 3, 0 },
	{ CH_L040_W8, 3, 0 },
	{ CH_L040_W9, 3, 0 },
	{ CH_L040_W10, 3, 0 },
	{ CH_L040_W11, 4, 0 },
	{ CH_L040_W12, 3, 0 },
	{ CH_L040_W13, 4, 0 },
	{ CH_L040_W14, 5, 0 },
	{ CH_L040_W15, 4, 0 },
	{ CH_L040_W16, 4, 0 },
	{ CH_L040_W17, 4, 0 },
	{ CH_L040_W18, 5, 0 },
	{ CH_L040_W19, 5, 0 },
	{ CH_L040_W20, 4, 0 },
	{ CH_L040_W21, 4, 0 },
};
static const char *const CH_L040_CARDS[] = { "PlantThreePeaterU" };

/* ---- [41] 浴火三线射手 挑战 3 | Challenge_Level12_3 | Choose | FrontlawnColdBig | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L041_W2[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W6[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W7[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W11[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieLadder", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W14[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombiePolevaulter", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieAxe", -1, 1 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieAxe", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W16[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieAxe", -1, 2 }, { "ZombieBed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W17[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 6 }, { "ZombieLadder", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W18[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieAxe", -1, 3 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W19[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombiePolevaulter", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieAxe", -1, 3 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 5 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 5 }, { "ZombieAxe", -1, 2 }, { "ZombieDiscoFire", -1, 3 }, { "ZombieBed", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W21[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombiePolevaulter", -1, 4 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieAxe", -1, 3 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 3 }, { "ZombieGargantuarZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W22[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 5 }, { "ZombiePolestriker", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieDiscoFire", -1, 3 }, { "ZombieBed", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W23[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieAxe", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieBed", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W24[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombiePolevaulter", -1, 5 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieAxe", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W25[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 4 }, { "ZombiePolestriker", -1, 4 }, { "ZombieLadder", -1, 3 }, { "ZombieAxe", -1, 3 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W26[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 5 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 4 }, { "ZombieAxe", -1, 2 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieBed", -1, 4 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W27[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieLadder", -1, 4 }, { "ZombieAxe", -1, 3 }, { "ZombieDiscoFire", -1, 3 }, { "ZombieBed", -1, 4 }, { "ZombieGargantuarZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L041_W28[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 5 }, { "ZombiePolevaulter", -1, 6 }, { "ZombiePolestriker", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieAxe", -1, 4 }, { "ZombieDiscoFire", -1, 4 }, { "ZombieBed", -1, 4 }, { "ZombieGargantuarZamboni", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L041_WAVES[] = {
	{ CH_L005_W7, 1, 0 },
	{ CH_L041_W2, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L025_W3, 2, 0 },
	{ CH_L041_W5, 3, 0 },
	{ CH_L041_W6, 3, 0 },
	{ CH_L041_W7, 4, 0 },
	{ CH_L041_W8, 3, 0 },
	{ CH_L041_W9, 5, 0 },
	{ CH_L041_W10, 5, 0 },
	{ CH_L041_W11, 6, 0 },
	{ CH_L041_W12, 5, 0 },
	{ CH_L041_W13, 6, 0 },
	{ CH_L041_W14, 8, 0 },
	{ CH_L041_W15, 8, 0 },
	{ CH_L041_W16, 7, 0 },
	{ CH_L041_W17, 7, 0 },
	{ CH_L041_W18, 8, 0 },
	{ CH_L041_W19, 8, 0 },
	{ CH_L041_W20, 9, 0 },
	{ CH_L041_W21, 9, 0 },
	{ CH_L041_W22, 8, 0 },
	{ CH_L041_W23, 9, 0 },
	{ CH_L041_W24, 8, 0 },
	{ CH_L041_W25, 9, 0 },
	{ CH_L041_W26, 9, 0 },
	{ CH_L041_W27, 9, 0 },
	{ CH_L041_W28, 9, 0 },
};

/* ---- [42] 猫猫星机枪 挑战 1 | Challenge_Level13_1 | Preset | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L042_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieTarget", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieTarget", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieJacksonBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombiePot", -1, 1 }, { "ZombieTarget", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombiePot", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombiePot", -1, 2 }, { "ZombieTarget", -1, 1 }, { "ZombieJacksonBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombiePot", -1, 2 }, { "ZombieTarget", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombieTarget", -1, 2 }, { "ZombieJacksonBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombiePot", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieTarget", -1, 2 }, { "ZombieJacksonBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombiePot", -1, 1 }, { "ZombieJacksonBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombiePot", -1, 2 }, { "ZombieTarget", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombiePot", -1, 2 }, { "ZombieTarget", -1, 2 }, { "ZombieJacksonBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFatGold", -1, 1 }, { "ZombiePot", -1, 2 }, { "ZombieTarget", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombiePot", -1, 1 }, { "ZombieJacksonBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombiePot", -1, 2 }, { "ZombieTarget", -1, 3 }, { "ZombieJacksonBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L042_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombiePot", -1, 2 }, { "ZombieTarget", -1, 3 }, { "ZombieJacksonBlackHelmet", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L042_WAVES[] = {
	{ CH_L003_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L042_W5, 4, 0 },
	{ CH_L042_W6, 5, 0 },
	{ CH_L042_W7, 5, 0 },
	{ CH_L042_W8, 6, 0 },
	{ CH_L042_W9, 6, 0 },
	{ CH_L042_W10, 8, 0 },
	{ CH_L042_W11, 7, 0 },
	{ CH_L042_W12, 8, 0 },
	{ CH_L042_W13, 6, 0 },
	{ CH_L042_W14, 7, 0 },
	{ CH_L042_W15, 8, 0 },
	{ CH_L042_W16, 7, 0 },
	{ CH_L042_W17, 8, 0 },
	{ CH_L042_W18, 8, 0 },
	{ CH_L042_W19, 7, 0 },
	{ CH_L042_W20, 9, 0 },
	{ CH_L042_W21, 9, 0 },
};
static const char *const CH_L042_CARDS[] = { "PlantCatGatlingPea", "PlantStarfruit", "PlantSunFlower", "PlantPumpkinSun", "PlantPumpkinCannon", "PlantWallnut", "PlantShootingStars", "PlantIceSquash", "PlantCaltropSnow", "PlantCoffeebean"
};

/* ---- [43] 猫猫星机枪 挑战 2 | Challenge_Level13_2 | Choose | Backyard | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L043_W1[] = { { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W3[] = { { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W4[] = { { "ZombieFootball", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W5[] = { { "ZombieFootball", -1, 2 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W6[] = { { "ZombieFootball", -1, 2 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W7[] = { { "ZombieFootball", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W8[] = { { "ZombieFootball", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W9[] = { { "ZombieFootball", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSeaDemon", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W10[] = { { "ZombieCaptain", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W11[] = { { "ZombieFootball", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieSeaDemon", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W12[] = { { "ZombieCaptain", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieFarmer", -1, 3 }, { "ZombieDuckRider", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieBalloonColour", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W13[] = { { "ZombieFootball", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W14[] = { { "ZombieCaptain", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieSeaDemon", 3, 1 }, { "ZombieSeaDemon", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W15[] = { { "ZombieFootball", -1, 4 }, { "ZombieDuck", -1, 4 }, { "ZombieFarmer", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W16[] = { { "ZombieCaptain", -1, 1 }, { "ZombieFootball", -1, 4 }, { "ZombieDuck", -1, 4 }, { "ZombieFarmer", -1, 3 }, { "ZombieDuckRider", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieSeaDemon", 3, 1 }, { "ZombieSeaDemon", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W17[] = { { "ZombieFootball", -1, 4 }, { "ZombieDuck", -1, 6 }, { "ZombieFarmer", -1, 3 }, { "ZombieDuckRider", -1, 3 }, { "ZombieBalloonColour", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W18[] = { { "ZombieCaptain", -1, 1 }, { "ZombieFootball", -1, 4 }, { "ZombieDuck", -1, 8 }, { "ZombieFarmer", -1, 5 }, { "ZombieDuckRider", -1, 5 }, { "ZombieBalloonColour", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W19[] = { { "ZombieFootball", -1, 5 }, { "ZombieDuck", -1, 9 }, { "ZombieFarmer", -1, 5 }, { "ZombieDuckRider", -1, 5 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieSeaDemon", 3, 1 }, { "ZombieSeaDemon", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W20[] = { { "ZombieCaptain", -1, 1 }, { "ZombieFootball", -1, 5 }, { "ZombieDuck", -1, 9 }, { "ZombieFarmer", -1, 5 }, { "ZombieDuckRider", -1, 5 }, { "ZombieBalloonColour", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L043_W21[] = { { "ZombieSeaDemon", 3, 2 }, { "ZombieSeaDemon", 4, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieFootball", -1, 6 }, { "ZombieDuck", -1, 10 }, { "ZombieFarmer", -1, 6 }, { "ZombieDuckRider", -1, 6 }, { "ZombieBalloonColour", -1, 6 } };
static const TowerDefenseLevelWaveConfig CH_L043_WAVES[] = {
	{ CH_L043_W1, 1, 0 },
	{ CH_L043_W1, 1, 0 },
	{ CH_L043_W3, 2, 0 },
	{ CH_L043_W4, 2, 0 },
	{ CH_L043_W5, 2, 0 },
	{ CH_L043_W6, 2, 0 },
	{ CH_L043_W7, 5, 0 },
	{ CH_L043_W8, 5, 0 },
	{ CH_L043_W9, 6, 0 },
	{ CH_L043_W10, 5, 0 },
	{ CH_L043_W11, 6, 0 },
	{ CH_L043_W12, 7, 0 },
	{ CH_L043_W13, 5, 0 },
	{ CH_L043_W14, 7, 0 },
	{ CH_L043_W15, 5, 0 },
	{ CH_L043_W16, 8, 0 },
	{ CH_L043_W17, 5, 0 },
	{ CH_L043_W18, 6, 0 },
	{ CH_L043_W19, 7, 0 },
	{ CH_L043_W20, 6, 0 },
	{ CH_L043_W21, 8, 0 },
};
static const char *const CH_L043_CARDS[] = { "PlantCatGatlingPea" };

/* ---- [44] 猫猫星机枪 挑战 3 | Challenge_Level13_3 | Choose | Heaven | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L044_W4[] = { { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W5[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W6[] = { { "ZombieDigger", -1, 4 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W7[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieDigger", -1, 5 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W8[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W9[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieDigger", -1, 4 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W11[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W13[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W14[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W15[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W16[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W17[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieDigger", -1, 3 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W18[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W19[] = { { "ZombiePolevaulter", -1, 4 }, { "ZombieChess", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W20[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieChess", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L044_W21[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L044_WAVES[] = {
	{ CH_L032_W2, 1, 0 },
	{ CH_L032_W2, 1, 0 },
	{ CH_L032_W2, 1, 0 },
	{ CH_L044_W4, 1, 0 },
	{ CH_L044_W5, 2, 0 },
	{ CH_L044_W6, 2, 0 },
	{ CH_L044_W7, 3, 0 },
	{ CH_L044_W8, 3, 0 },
	{ CH_L044_W9, 3, 0 },
	{ CH_L044_W10, 4, 0 },
	{ CH_L044_W11, 4, 0 },
	{ CH_L044_W10, 4, 0 },
	{ CH_L044_W13, 4, 0 },
	{ CH_L044_W14, 6, 0 },
	{ CH_L044_W15, 5, 0 },
	{ CH_L044_W16, 5, 0 },
	{ CH_L044_W17, 5, 0 },
	{ CH_L044_W18, 5, 0 },
	{ CH_L044_W19, 5, 0 },
	{ CH_L044_W20, 6, 0 },
	{ CH_L044_W21, 7, 0 },
};

/* ---- [45] 黄金西瓜投手 挑战 1 | Challenge_Level14_1 | Preset | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L045_W1[] = { { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W2[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W3[] = { { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W4[] = { { "ZombieBalloonColour", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W5[] = { { "ZombieBalloonColour", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W6[] = { { "ZombieNormalWallnut", -1, 5 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonColour", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W7[] = { { "ZombieFootball", -1, 3 }, { "ZombieZamboni", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieBalloonColour", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W8[] = { { "ZombieSwanRider", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieBalloonColour", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W9[] = { { "ZombieSwanRider", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W10[] = { { "ZombieSwanRider", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePaperball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W11[] = { { "ZombieSwanRider", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W12[] = { { "ZombieSwanRider", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W14[] = { { "ZombieSwanRider", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W15[] = { { "ZombieSwanRider", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W16[] = { { "ZombieSwanRider", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePaperball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W17[] = { { "ZombieSwanRider", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W18[] = { { "ZombieSwanRider", -1, 3 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W19[] = { { "ZombieSwanRider", -1, 2 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W20[] = { { "ZombieSwanRider", -1, 2 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L045_W21[] = { { "ZombieSwanRider", -1, 3 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieZamboni", -1, 5 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormalWallnut", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombiePaperball", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L045_WAVES[] = {
	{ CH_L045_W1, 1, 0 },
	{ CH_L045_W2, 2, 0 },
	{ CH_L045_W3, 3, 0 },
	{ CH_L045_W4, 3, 0 },
	{ CH_L045_W5, 4, 0 },
	{ CH_L045_W6, 3, 0 },
	{ CH_L045_W7, 4, 0 },
	{ CH_L045_W8, 4, 0 },
	{ CH_L045_W9, 4, 0 },
	{ CH_L045_W10, 4, 0 },
	{ CH_L045_W11, 5, 0 },
	{ CH_L045_W12, 4, 0 },
	{ CH_L045_W12, 4, 0 },
	{ CH_L045_W14, 6, 0 },
	{ CH_L045_W15, 4, 0 },
	{ CH_L045_W16, 4, 0 },
	{ CH_L045_W17, 5, 0 },
	{ CH_L045_W18, 5, 0 },
	{ CH_L045_W19, 6, 0 },
	{ CH_L045_W20, 6, 0 },
	{ CH_L045_W21, 9, 0 },
};
static const char *const CH_L045_CARDS[] = { "PlantGoldMelonpult", "PlantMelonpult", "PlantSunShroom", "PlantTwinSunShroom", "PlantPumpkinSun", "PlantMelonnut", "PlantCaltropSnow", "PlantCaltropSnow", "PlantSunBomb", "PlantSunBomb", "PlantIceSquash", "PlantIceSquash", "PlantCoffeebean"
};

/* ---- [46] 黄金西瓜投手 挑战 2 | Challenge_Level14_2 | Preset | Frontlawn | 20 波 ---- */
static const TowerDefenseLevelWaveConfig CH_L046_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
};
static const char *const CH_L046_CARDS[] = { "PlantGoldMelonpult", "PlantGoldMelonpult", "PlantSunShroom", "PlantTwinSunShroom", "PlantWallnut", "PlantSunFlagbean", "PlantSnowPea", "PlantCatPot", "PlantDisguiserSunFlower", "PlantVIPNut", "PlantCardless", "PlantSunBomb" };

/* ---- [47] 黄金西瓜投手 挑战 3 | Challenge_Level14_3 | Choose | Heaven | 24 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L047_W4[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W5[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W6[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W7[] = { { "ZombieImpScaredy", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieImpScaredy", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W9[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W10[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W11[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W12[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombiePolevaulter", -1, 5 }, { "ZombiePaper", -1, 3 }, { "ZombieImpScaredy", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W13[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 6 }, { "ZombieJackson", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W14[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 5 }, { "ZombieJackson", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W15[] = { { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 6 }, { "ZombiePaper", -1, 5 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W16[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 7 }, { "ZombiePolevaulter", -1, 4 }, { "ZombiePaper", -1, 7 }, { "ZombieJackson", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W17[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieJackson", -1, 2 }, { "ZombieImpScaredy", -1, 4 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W18[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePolevaulter", -1, 6 }, { "ZombiePaper", -1, 6 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W19[] = { { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalScreendoor", -1, 9 }, { "ZombieJackson", -1, 3 }, { "ZombieImpScaredy", -1, 6 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W20[] = { { "ZombieNormal", -1, 9 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalScreendoor", -1, 7 }, { "ZombiePolevaulter", -1, 6 }, { "ZombiePaper", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W21[] = { { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalScreendoor", -1, 9 }, { "ZombiePolevaulter", -1, 7 }, { "ZombieJackson", -1, 3 }, { "ZombieImpScaredy", -1, 5 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W22[] = { { "ZombieNormal", -1, 10 }, { "ZombiePaper", -1, 7 }, { "ZombieImpScaredy", -1, 4 }, { "ZombieFootballBlack", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W23[] = { { "ZombieNormal", -1, 10 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 7 }, { "ZombiePaper", -1, 6 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L047_W24[] = { { "ZombieNormal", -1, 13 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 8 }, { "ZombiePolevaulter", -1, 5 }, { "ZombiePaper", -1, 7 }, { "ZombieJackson", -1, 3 }, { "ZombieImpScaredy", -1, 5 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuar", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L047_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L005_W2, 1, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L047_W4, 2, 0 },
	{ CH_L047_W5, 3, 0 },
	{ CH_L047_W6, 3, 0 },
	{ CH_L047_W7, 4, 0 },
	{ CH_L047_W8, 7, 0 },
	{ CH_L047_W9, 6, 0 },
	{ CH_L047_W10, 4, 0 },
	{ CH_L047_W11, 6, 0 },
	{ CH_L047_W12, 5, 0 },
	{ CH_L047_W13, 6, 0 },
	{ CH_L047_W14, 6, 0 },
	{ CH_L047_W15, 5, 0 },
	{ CH_L047_W16, 8, 0 },
	{ CH_L047_W17, 5, 0 },
	{ CH_L047_W18, 5, 0 },
	{ CH_L047_W19, 6, 0 },
	{ CH_L047_W20, 5, 0 },
	{ CH_L047_W21, 6, 0 },
	{ CH_L047_W22, 4, 0 },
	{ CH_L047_W23, 7, 0 },
	{ CH_L047_W24, 10, 0 },
};
static const char *const CH_L047_CARDS[] = { "PlantGoldMelonpult" };

/* ---- [48] 大王钢齿花 挑战 1 | Challenge_Level15_1 | Preset | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L048_W1[] = { { "ZombieNormal", -1, 2 }, { "ZombieGargantuar", 1, 1 }, { "ZombieGargantuar", 2, 1 }, { "ZombieGargantuar", 4, 1 }, { "ZombieGargantuar", 3, 1 }, { "ZombieGargantuar", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalChomper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W5[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalChomper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W6[] = { { "ZombiePortal", -1, 2 }, { "ZombieNormalChomper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W7[] = { { "ZombieNormal", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalChomper", -1, 2 }, { "ZombieNormalThreePeater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W10[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W11[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W12[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W13[] = { { "ZombiePortal", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W14[] = { { "ZombiePortal", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W15[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W16[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W19[] = { { "ZombieGargantuar", -1, 2 }, { "ZombiePortal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieNormalChomper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W20[] = { { "ZombieGargantuar", -1, 1 }, { "ZombiePortal", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalChomper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L048_W21[] = { { "ZombieGargantuar", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalChomper", -1, 5 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L048_WAVES[] = {
	{ CH_L048_W1, 6, 0 },
	{ CH_L022_W1, 1, 0 },
	{ CH_L048_W3, 2, 0 },
	{ CH_L048_W4, 2, 0 },
	{ CH_L048_W5, 2, 0 },
	{ CH_L048_W6, 2, 0 },
	{ CH_L048_W7, 5, 0 },
	{ CH_L048_W8, 3, 0 },
	{ CH_L048_W9, 3, 0 },
	{ CH_L048_W10, 3, 0 },
	{ CH_L048_W11, 3, 0 },
	{ CH_L048_W12, 3, 0 },
	{ CH_L048_W13, 4, 0 },
	{ CH_L048_W14, 5, 0 },
	{ CH_L048_W15, 5, 0 },
	{ CH_L048_W16, 5, 0 },
	{ CH_L048_W17, 5, 0 },
	{ CH_L048_W17, 5, 0 },
	{ CH_L048_W19, 7, 0 },
	{ CH_L048_W20, 7, 0 },
	{ CH_L048_W21, 9, 0 },
};
static const char *const CH_L048_CARDS[] = { "PlantSpikeChomper", "PlantSunFlower", "PlantChomper", "PlantTallnut", "PlantSunBean", "PlantSunBean", "PlantSunBean", "PlantWallnutSquash", "PlantWallnutSquash", "PlantCorntrop", "PlantChomperPot", "PlantJalaCherryBomb", "PlantCherryPea" };

/* ---- [49] 大王钢齿花 挑战 2 | Challenge_Level15_2 | Choose | FrontlawnThreePart | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L049_W1[] = { { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W2[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W4[] = { { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W5[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W6[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W7[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieJacksonX", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W8[] = { { "ZombieNormalBucket", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W9[] = { { "ZombieNormalBucket", -1, 7 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieJacksonX", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W10[] = { { "ZombieNormalBucket", -1, 8 }, { "ZombiePogoball", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieDigger", -1, 4 }, { "ZombieGargantuarRedEyes", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W11[] = { { "ZombieNormalBucket", -1, 8 }, { "ZombiePolevaulter", -1, 4 }, { "ZombiePogoball", -1, 2 }, { "ZombieDigger", -1, 6 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W12[] = { { "ZombieNormalBucket", -1, 9 }, { "ZombieFootball", -1, 4 }, { "ZombieJacksonX", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuarRedEyes", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W13[] = { { "ZombiePolevaulter", -1, 5 }, { "ZombiePogoball", -1, 4 }, { "ZombieJacksonX", -1, 3 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieGargantuarRedEyes", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W14[] = { { "ZombieNormalBucket", -1, 9 }, { "ZombiePolevaulter", -1, 6 }, { "ZombiePogoball", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieJacksonX", -1, 3 }, { "ZombieDigger", -1, 6 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W15[] = { { "ZombieNormalBucket", -1, 10 }, { "ZombieFootball", -1, 6 }, { "ZombieYetiDigger", -1, 6 }, { "ZombieGargantuarRedEyes", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W16[] = { { "ZombieNormalBucket", -1, 11 }, { "ZombiePogoball", -1, 5 }, { "ZombieFootball", -1, 6 }, { "ZombieJacksonX", -1, 4 }, { "ZombieYetiDigger", -1, 7 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W17[] = { { "ZombieNormalBucket", -1, 12 }, { "ZombiePolevaulter", -1, 9 }, { "ZombiePogoball", -1, 4 }, { "ZombieDigger", -1, 6 }, { "ZombieGargantuarRedEyes", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W18[] = { { "ZombieNormalBucket", -1, 13 }, { "ZombiePogoball", -1, 6 }, { "ZombieFootball", -1, 7 }, { "ZombieDigger", -1, 9 }, { "ZombieYetiDigger", -1, 5 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W19[] = { { "ZombieNormalBucket", -1, 13 }, { "ZombieGargantuarRedEyes", -1, 3 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W20[] = { { "ZombieNormalBucket", -1, 14 }, { "ZombiePolevaulter", -1, 10 }, { "ZombiePogoball", -1, 8 }, { "ZombieDigger", -1, 10 }, { "ZombieYetiDigger", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L049_W21[] = { { "ZombieNormalBucket", -1, 14 }, { "ZombiePolevaulter", -1, 10 }, { "ZombiePogoball", -1, 7 }, { "ZombieFootball", -1, 7 }, { "ZombieJacksonX", -1, 4 }, { "ZombieDigger", -1, 8 }, { "ZombieYetiDigger", -1, 7 }, { "ZombieGargantuarRedEyes", -1, 3 }, { "ZombieSwanRider", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L049_WAVES[] = {
	{ CH_L049_W1, 1, 0 },
	{ CH_L049_W2, 2, 0 },
	{ CH_L012_W1, 1, 0 },
	{ CH_L049_W4, 1, 0 },
	{ CH_L049_W5, 2, 0 },
	{ CH_L049_W6, 2, 0 },
	{ CH_L049_W7, 5, 0 },
	{ CH_L049_W8, 4, 0 },
	{ CH_L049_W9, 5, 0 },
	{ CH_L049_W10, 5, 0 },
	{ CH_L049_W11, 5, 0 },
	{ CH_L049_W12, 5, 0 },
	{ CH_L049_W13, 5, 0 },
	{ CH_L049_W14, 7, 0 },
	{ CH_L049_W15, 4, 0 },
	{ CH_L049_W16, 6, 0 },
	{ CH_L049_W17, 5, 0 },
	{ CH_L049_W18, 6, 0 },
	{ CH_L049_W19, 3, 0 },
	{ CH_L049_W20, 5, 0 },
	{ CH_L049_W21, 9, 0 },
};
static const char *const CH_L049_CARDS[] = { "PlantSpikeChomper" };

/* ---- [50] 大王钢齿花 挑战 3 | Challenge_Level15_3 | Choose | FrontlawnBig | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L050_W1[] = { { "ZombiePaper", -1, 1 }, { "ZombieTarget", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W2[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieTarget", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W3[] = { { "ZombieNormalSquash", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W4[] = { { "ZombieNormalChomper", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieTarget", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W5[] = { { "ZombieNormalSquash", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W6[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieTarget", -1, 3 }, { "ZombieNormalChomper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W7[] = { { "ZombiePaper", -1, 4 }, { "ZombieTarget", -1, 1 }, { "ZombieNormalChomper", -1, 3 }, { "ZombieNormalScreendoor", -1, 6 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W8[] = { { "ZombiePaper", -1, 7 }, { "ZombieNormalChomper", -1, 5 }, { "ZombieNormalScreendoor", -1, 7 }, { "ZombieZamboni", -1, 3 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W9[] = { { "ZombieTarget", -1, 5 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieNormalTallnut", -1, 7 }, { "ZombieGargantuar", -1, 4 }, { "ZombieFootballFumeShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W10[] = { { "ZombiePaper", -1, 8 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieZamboni", -1, 3 }, { "ZombieNormalTallnut", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W11[] = { { "ZombieNormalChomper", -1, 4 }, { "ZombieNormalScreendoor", -1, 9 }, { "ZombieNormalTallnut", -1, 4 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W12[] = { { "ZombiePaper", -1, 6 }, { "ZombieTarget", -1, 7 }, { "ZombieNormalChomper", -1, 5 }, { "ZombieFootballFumeShroom", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W13[] = { { "ZombiePaper", -1, 10 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieZamboni", -1, 5 }, { "ZombieNormalTallnut", -1, 8 }, { "ZombieGargantuar", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W14[] = { { "ZombiePaper", -1, 10 }, { "ZombieNormalChomper", -1, 6 }, { "ZombieNormalScreendoor", -1, 11 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieZamboni", -1, 5 }, { "ZombieNormalTallnut", -1, 7 }, { "ZombieFootballFumeShroom", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W15[] = { { "ZombieTarget", -1, 8 }, { "ZombieNormalSquash", -1, 5 }, { "ZombiePaper", -1, 9 }, { "ZombieGargantuar", -1, 5 }, { "ZombieFootballFumeShroom", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W16[] = { { "ZombiePaper", -1, 11 }, { "ZombieNormalChomper", -1, 6 }, { "ZombieNormalScreendoor", -1, 12 }, { "ZombieNormalTallnut", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W17[] = { { "ZombiePaper", -1, 10 }, { "ZombieTarget", -1, 8 }, { "ZombieNormalChomper", -1, 7 }, { "ZombieZamboni", -1, 7 }, { "ZombieGargantuar", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W18[] = { { "ZombieTarget", -1, 5 }, { "ZombieNormalSquash", -1, 6 }, { "ZombieNormalTallnut", -1, 8 }, { "ZombieFootballFumeShroom", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W19[] = { { "ZombieTarget", -1, 4 }, { "ZombieNormalChomper", -1, 8 }, { "ZombieNormalScreendoor", -1, 11 }, { "ZombieZamboni", -1, 7 }, { "ZombieGargantuar", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W20[] = { { "ZombiePaper", -1, 13 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieNormalTallnut", -1, 9 }, { "ZombieFootballFumeShroom", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L050_W21[] = { { "ZombiePaper", -1, 15 }, { "ZombieTarget", -1, 4 }, { "ZombieNormalChomper", -1, 5 }, { "ZombieNormalScreendoor", -1, 14 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieZamboni", -1, 5 }, { "ZombieNormalTallnut", -1, 8 }, { "ZombieGargantuar", -1, 3 }, { "ZombieFootballFumeShroom", -1, 6 } };
static const TowerDefenseLevelWaveConfig CH_L050_WAVES[] = {
	{ CH_L050_W1, 2, 0 },
	{ CH_L050_W2, 3, 0 },
	{ CH_L050_W3, 3, 0 },
	{ CH_L050_W4, 3, 0 },
	{ CH_L050_W5, 4, 0 },
	{ CH_L050_W6, 4, 0 },
	{ CH_L050_W7, 6, 0 },
	{ CH_L050_W8, 5, 0 },
	{ CH_L050_W9, 5, 0 },
	{ CH_L050_W10, 4, 0 },
	{ CH_L050_W11, 4, 0 },
	{ CH_L050_W12, 4, 0 },
	{ CH_L050_W13, 5, 0 },
	{ CH_L050_W14, 7, 0 },
	{ CH_L050_W15, 5, 0 },
	{ CH_L050_W16, 4, 0 },
	{ CH_L050_W17, 5, 0 },
	{ CH_L050_W18, 4, 0 },
	{ CH_L050_W19, 5, 0 },
	{ CH_L050_W20, 4, 0 },
	{ CH_L050_W21, 9, 0 },
};

/* ---- [51] 寒冰加农炮 挑战 1 | Challenge_Level16_1 | Preset | FrontlawnNightCold | 12 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L051_W2[] = { { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W3[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieBed", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W6[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieSleeper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W7[] = { { "ZombieSleeper", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W8[] = { { "ZombieYetiFootball", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W9[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieBed", -1, 2 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W10[] = { { "ZombieYetiFootball", -1, 3 }, { "ZombieBed", -1, 3 }, { "ZombieJacksonX", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W11[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieBed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L051_W12[] = { { "ZombieYetiFootball", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L051_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L051_W2, 1, 0 },
	{ CH_L051_W3, 2, 0 },
	{ CH_L051_W4, 4, 0 },
	{ CH_L051_W5, 3, 0 },
	{ CH_L051_W6, 3, 0 },
	{ CH_L051_W7, 3, 0 },
	{ CH_L051_W8, 4, 0 },
	{ CH_L051_W9, 4, 0 },
	{ CH_L051_W10, 4, 0 },
	{ CH_L051_W11, 4, 0 },
	{ CH_L051_W12, 5, 0 },
};
static const char *const CH_L051_CARDS[] = { "PlantIceCobCannon", "PlantSunShroom", "PlantJalapeno", "PlantSnowBlover", "PlantIcenut", "PlantSnowShroom", "PlantSunPeashooter", "PlantWinterMelonShroom", "PlantJalaCherryBomb" };

/* ---- [52] 寒冰加农炮 挑战 2 | Challenge_Level16_2 | Choose | Frontlawn | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L052_W1[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W2[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W4[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W5[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W6[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W7[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W8[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W10[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungiBin", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W11[] = { { "ZombieFootball", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombieNormalTallnut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W12[] = { { "ZombieFootball", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalTallnut", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W13[] = { { "ZombieFootball", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 3 }, { "ZombieBungiBin", -1, 1 }, { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W14[] = { { "ZombieFootball", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W15[] = { { "ZombieFootball", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungiBin", -1, 2 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W16[] = { { "ZombieFootball", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 3 }, { "ZombieBungiBin", -1, 1 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W17[] = { { "ZombieFootball", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBungiBin", -1, 1 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W18[] = { { "ZombieFootball", -1, 3 }, { "ZombieImpSnail", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W19[] = { { "ZombieFootball", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieBungiBin", -1, 2 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W20[] = { { "ZombieFootball", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W21[] = { { "ZombieFootball", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W22[] = { { "ZombieFootball", -1, 4 }, { "ZombieImpSnail", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungiBin", -1, 2 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W23[] = { { "ZombieFootball", -1, 4 }, { "ZombieImpSnail", -1, 3 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieBungiBin", -1, 2 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W24[] = { { "ZombieFootball", -1, 5 }, { "ZombieImpSnail", -1, 3 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieBungiBin", -1, 2 }, { "ZombieNormalTallnut", -1, 4 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W26[] = { { "ZombieFootball", -1, 5 }, { "ZombieImpSnail", -1, 4 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 4 }, { "ZombieBungiBin", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W27[] = { { "ZombieFootball", -1, 5 }, { "ZombieImpSnail", -1, 3 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePolestriker", -1, 4 }, { "ZombieBungiBin", -1, 4 }, { "ZombieNormalTallnut", -1, 4 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L052_W28[] = { { "ZombieFootball", -1, 5 }, { "ZombieImpSnail", -1, 4 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieZamboniGatlingPea", -1, 3 }, { "ZombiePolestriker", -1, 5 }, { "ZombieBungiBin", -1, 4 }, { "ZombieNormalTallnut", -1, 4 }, { "ZombieSwanRider", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L052_WAVES[] = {
	{ CH_L052_W1, 2, 0 },
	{ CH_L052_W2, 2, 0 },
	{ CH_L052_W3, 4, 0 },
	{ CH_L052_W4, 3, 0 },
	{ CH_L052_W5, 4, 0 },
	{ CH_L052_W6, 4, 0 },
	{ CH_L052_W7, 4, 0 },
	{ CH_L052_W8, 5, 0 },
	{ CH_L052_W9, 6, 0 },
	{ CH_L052_W10, 6, 0 },
	{ CH_L052_W11, 7, 0 },
	{ CH_L052_W12, 6, 0 },
	{ CH_L052_W13, 7, 0 },
	{ CH_L052_W14, 7, 0 },
	{ CH_L052_W15, 8, 0 },
	{ CH_L052_W16, 8, 0 },
	{ CH_L052_W17, 8, 0 },
	{ CH_L052_W18, 8, 0 },
	{ CH_L052_W19, 8, 0 },
	{ CH_L052_W20, 8, 0 },
	{ CH_L052_W21, 8, 0 },
	{ CH_L052_W22, 8, 0 },
	{ CH_L052_W23, 8, 0 },
	{ CH_L052_W24, 8, 0 },
	{ CH_L052_W24, 8, 0 },
	{ CH_L052_W26, 8, 0 },
	{ CH_L052_W27, 8, 0 },
	{ CH_L052_W28, 8, 0 },
};
static const char *const CH_L052_CARDS[] = { "PlantIceCobCannon" };

/* ---- [53] 寒冰加农炮 挑战 3 | Challenge_Level16_3 | Choose | FrontlawnNightCold | 12 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L053_W3[] = { { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W5[] = { { "ZombieSleeper", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W6[] = { { "ZombieDiscopaper", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W7[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W9[] = { { "ZombieAxe", -1, 1 }, { "ZombiePaperball", -1, 1 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W10[] = { { "ZombiePortal", -1, 2 }, { "ZombieAxe", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieZambonipult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W11[] = { { "ZombieSleeper", -1, 2 }, { "ZombieZambonipult", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombiePaperball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L053_W12[] = { { "ZombiePaperball", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieZambonipult", -1, 2 }, { "ZombiePortal", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L053_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L051_W2, 1, 0 },
	{ CH_L053_W3, 1, 0 },
	{ CH_L053_W4, 2, 0 },
	{ CH_L053_W5, 2, 0 },
	{ CH_L053_W6, 2, 0 },
	{ CH_L053_W7, 2, 0 },
	{ CH_L053_W8, 4, 0 },
	{ CH_L053_W9, 4, 0 },
	{ CH_L053_W10, 5, 0 },
	{ CH_L053_W11, 5, 0 },
	{ CH_L053_W12, 7, 0 },
};

/* ---- [54] 骄阳仙人掌 挑战 1 | Challenge_Level17_1 | Preset | FrontlawnCold | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L054_W1[] = { { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W3[] = { { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W4[] = { { "ZombieImp", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W5[] = { { "ZombieImpCone", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W7[] = { { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImp", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W10[] = { { "ZombieSleeper", -1, 2 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W11[] = { { "ZombieImp", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W12[] = { { "ZombieBalloonColour", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W13[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieImpHelmet", -1, 2 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W14[] = { { "ZombieImpSnail", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W15[] = { { "ZombieImpScaredy", -1, 2 }, { "ZombieImpCone", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieBalloonColour", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W16[] = { { "ZombieSleeper", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieAircraft", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W17[] = { { "ZombieAircraft", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBalloonColour", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W18[] = { { "ZombieImpScaredy", -1, 2 }, { "ZombieImpCone", -1, 5 }, { "ZombieImpHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W19[] = { { "ZombieFootball", -1, 3 }, { "ZombieSleeper", -1, 5 }, { "ZombieNormalCone", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W20[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieAircraft", -1, 2 }, { "ZombieImpSnail", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L054_W21[] = { { "ZombieAircraft", -1, 3 }, { "ZombieImpCone", -1, 3 }, { "ZombieImpHelmet", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L054_WAVES[] = {
	{ CH_L054_W1, 1, 0 },
	{ CH_L036_W1, 1, 0 },
	{ CH_L054_W3, 1, 0 },
	{ CH_L054_W4, 2, 0 },
	{ CH_L054_W5, 2, 0 },
	{ CH_L054_W6, 2, 0 },
	{ CH_L054_W7, 4, 0 },
	{ CH_L021_W4, 2, 0 },
	{ CH_L054_W9, 2, 0 },
	{ CH_L054_W10, 3, 0 },
	{ CH_L054_W11, 3, 0 },
	{ CH_L054_W12, 4, 0 },
	{ CH_L054_W13, 3, 0 },
	{ CH_L054_W14, 4, 0 },
	{ CH_L054_W15, 4, 0 },
	{ CH_L054_W16, 3, 0 },
	{ CH_L054_W17, 3, 0 },
	{ CH_L054_W18, 3, 0 },
	{ CH_L054_W19, 3, 0 },
	{ CH_L054_W20, 4, 0 },
	{ CH_L054_W21, 5, 0 },
};
static const char *const CH_L054_CARDS[] = { "PlantSunCactus", "PlantIceCactus", "PlantCactus", "PlantCatPot", "PlantSunPot", "PlantJalaNut", "PlantIceSunShroom", "PlantIceSunShroom", "PlantIceSunShroom", "PlantPlanternSix", "PlantCoffeebean"
};

/* ---- [55] 骄阳仙人掌 挑战 2 | Challenge_Level17_2 | Choose | FrontlawnBig | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L055_W1[] = { { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W2[] = { { "ZombieNormalCone", -1, 8 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W3[] = { { "ZombieNormalCone", -1, 10 }, { "ZombieNormalSquash", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalSquash", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W4[] = { { "ZombieNormalCone", -1, 10 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W5[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W6[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieAxe", -1, 1 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W7[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieAxe", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieChess", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W8[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieAxe", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieChess", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W11[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieAxe", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W13[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieAxe", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W14[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieAxe", -1, 1 }, { "ZombieImphacker", -1, 2 }, { "ZombieChess", -1, 2 }, { "ZombieGargantuar", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W15[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieChess", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W16[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 4 }, { "ZombieNormalSquash", -1, 4 }, { "ZombieAxe", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieChess", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieUfo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W17[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 5 }, { "ZombieNormalSquash", -1, 4 }, { "ZombieAxe", -1, 3 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W19[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 5 }, { "ZombieNormalSquash", -1, 4 }, { "ZombieAxe", -1, 3 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieUfo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W20[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 6 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieAxe", -1, 3 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W21[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 6 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieAxe", -1, 4 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 3 }, { "ZombieUfo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W22[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 6 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieAxe", -1, 4 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W23[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 6 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieAxe", -1, 4 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 4 }, { "ZombieGargantuar", -1, 4 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W25[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 6 }, { "ZombieNormalSquash", -1, 5 }, { "ZombieAxe", -1, 4 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 5 }, { "ZombieGargantuar", -1, 4 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W26[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 7 }, { "ZombieNormalSquash", -1, 6 }, { "ZombieAxe", -1, 4 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 5 }, { "ZombieGargantuar", -1, 4 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 3 }, { "ZombieUfo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W27[] = { { "ZombieNormalCone", -1, 13 }, { "ZombiePolestriker", -1, 7 }, { "ZombieNormalSquash", -1, 6 }, { "ZombieAxe", -1, 4 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 5 }, { "ZombieGargantuar", -1, 4 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L055_W28[] = { { "ZombieNormalCone", -1, 15 }, { "ZombiePolestriker", -1, 7 }, { "ZombieNormalSquash", -1, 6 }, { "ZombieAxe", -1, 4 }, { "ZombieImphacker", -1, 3 }, { "ZombieChess", -1, 5 }, { "ZombieGargantuar", -1, 4 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieBalloonpult", -1, 4 }, { "ZombieUfo", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L055_WAVES[] = {
	{ CH_L055_W1, 1, 0 },
	{ CH_L055_W2, 2, 0 },
	{ CH_L055_W3, 4, 0 },
	{ CH_L055_W4, 4, 0 },
	{ CH_L055_W5, 4, 0 },
	{ CH_L055_W6, 5, 0 },
	{ CH_L055_W7, 8, 0 },
	{ CH_L055_W8, 7, 0 },
	{ CH_L055_W8, 7, 0 },
	{ CH_L055_W8, 7, 0 },
	{ CH_L055_W11, 7, 0 },
	{ CH_L055_W11, 7, 0 },
	{ CH_L055_W13, 7, 0 },
	{ CH_L055_W14, 9, 0 },
	{ CH_L055_W15, 10, 0 },
	{ CH_L055_W16, 10, 0 },
	{ CH_L055_W17, 9, 0 },
	{ CH_L055_W17, 9, 0 },
	{ CH_L055_W19, 10, 0 },
	{ CH_L055_W20, 9, 0 },
	{ CH_L055_W21, 10, 0 },
	{ CH_L055_W22, 9, 0 },
	{ CH_L055_W23, 9, 0 },
	{ CH_L055_W21, 10, 0 },
	{ CH_L055_W25, 9, 0 },
	{ CH_L055_W26, 10, 0 },
	{ CH_L055_W27, 9, 0 },
	{ CH_L055_W28, 10, 0 },
};
static const char *const CH_L055_CARDS[] = { "PlantSunCactus" };

/* ---- [56] 骄阳仙人掌 挑战 3 | Challenge_Level17_3 | Choose | FrontlawnNightBig | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L056_W1[] = { { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W7[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W8[] = { { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W9[] = { { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W10[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W11[] = { { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W12[] = { { "ZombieImppult", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W13[] = { { "ZombieImppult", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W14[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W15[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W16[] = { { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W17[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W18[] = { { "ZombieImppult", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W19[] = { { "ZombieImppult", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W20[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L056_W21[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L056_WAVES[] = {
	{ CH_L056_W1, 1, 0 },
	{ CH_L056_W2, 3, 0 },
	{ CH_L056_W3, 4, 0 },
	{ CH_L056_W4, 4, 0 },
	{ CH_L056_W5, 5, 0 },
	{ CH_L056_W5, 5, 0 },
	{ CH_L056_W7, 5, 0 },
	{ CH_L056_W8, 6, 0 },
	{ CH_L056_W9, 7, 0 },
	{ CH_L056_W10, 7, 0 },
	{ CH_L056_W11, 8, 0 },
	{ CH_L056_W12, 8, 0 },
	{ CH_L056_W13, 9, 0 },
	{ CH_L056_W14, 10, 0 },
	{ CH_L056_W15, 10, 0 },
	{ CH_L056_W16, 11, 0 },
	{ CH_L056_W17, 10, 0 },
	{ CH_L056_W18, 10, 0 },
	{ CH_L056_W19, 12, 0 },
	{ CH_L056_W20, 12, 0 },
	{ CH_L056_W21, 15, 0 },
};

/* ---- [57] 僵尸加农炮 挑战 1 | Challenge_Level18_1 | Preset | UndeadVillageLawn | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L057_W1[] = { { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W2[] = { { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W3[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W4[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W5[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W6[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W7[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W8[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W9[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieSkeleton", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W10[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieSkeleton", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W11[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W12[] = { { "ZombieNormalTallnut", -1, 3 }, { "ZombieSkeleton", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W13[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieNecromancerG", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L057_W14[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L057_WAVES[] = {
	{ CH_L057_W1, 1, 0 },
	{ CH_L057_W2, 1, 0 },
	{ CH_L057_W3, 2, 0 },
	{ CH_L057_W4, 2, 0 },
	{ CH_L057_W5, 3, 0 },
	{ CH_L057_W6, 3, 0 },
	{ CH_L057_W7, 3, 0 },
	{ CH_L057_W8, 3, 0 },
	{ CH_L057_W9, 3, 0 },
	{ CH_L057_W10, 4, 0 },
	{ CH_L057_W11, 5, 0 },
	{ CH_L057_W12, 5, 0 },
	{ CH_L057_W13, 5, 0 },
	{ CH_L057_W14, 6, 0 },
};
static const char *const CH_L057_CARDS[] = { "PlantGarCobCannon", "PlantSunFlowerZ", "PlantKabbageTail", "PlantPeashooterZ", "PlantTorchwood", "PlantImitaterW", "PlantCherryBean", "PlantSquashKing", "PlantPuffPot", "PlantCoffeebean"
};

/* ---- [58] 僵尸加农炮 挑战 2 | Challenge_Level18_2 | Choose | UndeadVillageHalfLawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L058_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSkeleton", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W4[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieSkeleton", -1, 3 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W16[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 3 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieNecromancerB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 3 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieSkeletuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W19[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieNecromancerG", -1, 1 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieSkeleton", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L058_W21[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieSkeleton", -1, 3 }, { "ZombieGhost", -1, 4 }, { "ZombieNecromancerG", -1, 2 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieSkeletuar", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L058_WAVES[] = {
	{ CH_L024_W2, 2, 0 },
	{ CH_L058_W2, 3, 0 },
	{ CH_L058_W3, 3, 0 },
	{ CH_L058_W4, 3, 0 },
	{ CH_L058_W5, 4, 0 },
	{ CH_L058_W6, 4, 0 },
	{ CH_L058_W7, 5, 0 },
	{ CH_L058_W8, 6, 0 },
	{ CH_L058_W9, 6, 0 },
	{ CH_L058_W10, 5, 0 },
	{ CH_L058_W11, 8, 0 },
	{ CH_L058_W12, 6, 0 },
	{ CH_L058_W13, 7, 0 },
	{ CH_L058_W14, 8, 0 },
	{ CH_L058_W15, 8, 0 },
	{ CH_L058_W16, 7, 0 },
	{ CH_L058_W17, 9, 0 },
	{ CH_L058_W18, 8, 0 },
	{ CH_L058_W19, 8, 0 },
	{ CH_L058_W20, 9, 0 },
	{ CH_L058_W21, 9, 0 },
};
static const char *const CH_L058_CARDS[] = { "PlantGarCobCannon" };

/* ---- [59] 僵尸加农炮 挑战 3 | Challenge_Level18_3 | Choose | UndeadVillageEmpty | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L059_W2[] = { { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W3[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W4[] = { { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W5[] = { { "ZombieNormalIceTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W6[] = { { "ZombieFootballBlackFumeShroom", -1, 2 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W7[] = { { "ZombieNormalTallnut", -1, 2 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W8[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W9[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W10[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W11[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W12[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W13[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W14[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W16[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W17[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W18[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W19[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W20[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W21[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W22[] = { { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W25[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W26[] = { { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W27[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L059_W28[] = { { "ZombieNormalTallnut", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalIceTallnut", -1, 1 }, { "ZombieFootballBlackFumeShroom", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieGargantuarRedEyesSpecialHelmet", -1, 1 }, { "ZombieGargantuarZamboniRedEyes", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L059_WAVES[] = {
	{ CH_L057_W1, 1, 0 },
	{ CH_L059_W2, 1, 0 },
	{ CH_L059_W3, 2, 0 },
	{ CH_L059_W4, 1, 0 },
	{ CH_L059_W5, 1, 0 },
	{ CH_L059_W6, 2, 0 },
	{ CH_L059_W7, 4, 0 },
	{ CH_L059_W8, 4, 0 },
	{ CH_L059_W9, 4, 0 },
	{ CH_L059_W10, 3, 0 },
	{ CH_L059_W11, 4, 0 },
	{ CH_L059_W12, 3, 0 },
	{ CH_L059_W13, 3, 0 },
	{ CH_L059_W14, 4, 0 },
	{ CH_L059_W10, 3, 0 },
	{ CH_L059_W16, 4, 0 },
	{ CH_L059_W17, 4, 0 },
	{ CH_L059_W18, 4, 0 },
	{ CH_L059_W19, 3, 0 },
	{ CH_L059_W20, 3, 0 },
	{ CH_L059_W21, 5, 0 },
	{ CH_L059_W22, 3, 0 },
	{ CH_L059_W9, 4, 0 },
	{ CH_L059_W10, 3, 0 },
	{ CH_L059_W25, 3, 0 },
	{ CH_L059_W26, 4, 0 },
	{ CH_L059_W27, 3, 0 },
	{ CH_L059_W28, 7, 0 },
};

/* ---- [60] 魅惑菇射手 挑战 1 | Challenge_Level_Diamond1_1 | Preset | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L060_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombiePolevaulter", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombiePolevaulter", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L060_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalPeaShooterSingle", -1, 6 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieFootball", -1, 6 } };
static const TowerDefenseLevelWaveConfig CH_L060_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L060_W3, 3, 0 },
	{ CH_L060_W4, 3, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L060_W7, 4, 0 },
	{ CH_L060_W8, 5, 0 },
	{ CH_L060_W9, 4, 0 },
	{ CH_L060_W10, 6, 0 },
	{ CH_L060_W11, 5, 0 },
	{ CH_L060_W10, 6, 0 },
	{ CH_L060_W13, 6, 0 },
	{ CH_L060_W14, 6, 0 },
	{ CH_L060_W15, 6, 0 },
	{ CH_L060_W16, 6, 0 },
	{ CH_L060_W17, 6, 0 },
	{ CH_L060_W18, 6, 0 },
	{ CH_L060_W19, 6, 0 },
	{ CH_L060_W20, 6, 0 },
	{ CH_L060_W21, 6, 0 },
};
static const char *const CH_L060_CARDS[] = { "PlantHypnoShroomShooter", "PlantHypnoShroomShooter", "PlantGargantuarShroom", "PlantGargantuarShroom", "PlantHypnoGarlic", "PlantHypnoGarlic", "PlantJalaSunShroom", "PlantPuffPot", "PlantIcenut", "PlantCorntrop", "PlantSnowBlover", "PlantGraveMine" };

/* ---- [61] 魅惑菇射手 挑战 2 | Challenge_Level_Diamond1_2 | Conveyor | FrontlawnNightEmpty | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L061_W3[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W4[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 4 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 4 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 3 }, { "ZombieLadder", -1, 4 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieLadder", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 5 }, { "ZombieLadder", -1, 4 }, { "ZombieSleeper", -1, 2 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 5 }, { "ZombieLadder", -1, 6 }, { "ZombieSleeper", -1, 3 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolestriker", -1, 4 }, { "ZombieLadder", -1, 5 }, { "ZombieSleeper", -1, 3 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W19[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolestriker", -1, 5 }, { "ZombieLadder", -1, 5 }, { "ZombieSleeper", -1, 3 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolestriker", -1, 6 }, { "ZombieLadder", -1, 6 }, { "ZombieSleeper", -1, 3 }, { "ZombieJacksonX", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L061_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalScreendoor", -1, 6 }, { "ZombiePolestriker", -1, 6 }, { "ZombieLadder", -1, 6 }, { "ZombieSleeper", -1, 4 }, { "ZombieJacksonX", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L061_WAVES[] = {
	{ CH_L024_W1, 2, 0 },
	{ CH_L000_W2, 2, 0 },
	{ CH_L061_W3, 3, 0 },
	{ CH_L061_W4, 4, 0 },
	{ CH_L000_W5, 2, 0 },
	{ CH_L061_W6, 3, 0 },
	{ CH_L061_W7, 5, 0 },
	{ CH_L061_W8, 6, 0 },
	{ CH_L061_W9, 5, 0 },
	{ CH_L061_W10, 7, 0 },
	{ CH_L061_W11, 6, 0 },
	{ CH_L061_W12, 7, 0 },
	{ CH_L061_W13, 7, 0 },
	{ CH_L061_W14, 7, 0 },
	{ CH_L061_W15, 8, 0 },
	{ CH_L061_W16, 8, 0 },
	{ CH_L061_W17, 8, 0 },
	{ CH_L061_W18, 8, 0 },
	{ CH_L061_W19, 8, 0 },
	{ CH_L061_W20, 8, 0 },
	{ CH_L061_W21, 8, 0 },
};

/* ---- [62] 魅惑菇射手 挑战 3 | Challenge_Level_Diamond1_3 | Choose | Frontlawn | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L062_W1[] = { { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W3[] = { { "ZombieBalloonColour", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W4[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W5[] = { { "ZombieShadow", -1, 4 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W6[] = { { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W7[] = { { "ZombieShadow", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W8[] = { { "ZombieShadow", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W9[] = { { "ZombieShadow", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W10[] = { { "ZombieShadow", -1, 2 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W11[] = { { "ZombieShadow", -1, 2 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W13[] = { { "ZombieShadow", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L062_W14[] = { { "ZombieShadow", -1, 2 }, { "ZombieBalloonColour", -1, 4 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L062_WAVES[] = {
	{ CH_L062_W1, 2, 0 },
	{ CH_L062_W1, 2, 0 },
	{ CH_L062_W3, 3, 0 },
	{ CH_L062_W4, 3, 0 },
	{ CH_L062_W5, 2, 0 },
	{ CH_L062_W6, 2, 0 },
	{ CH_L062_W7, 4, 0 },
	{ CH_L062_W8, 4, 0 },
	{ CH_L062_W9, 3, 0 },
	{ CH_L062_W10, 5, 0 },
	{ CH_L062_W11, 4, 0 },
	{ CH_L062_W10, 5, 0 },
	{ CH_L062_W13, 5, 0 },
	{ CH_L062_W14, 5, 0 },
};
static const char *const CH_L062_CARDS[] = { "PlantHypnoShroomShooter" };

/* ---- [63] 魅惑菇射手 挑战 4 | Challenge_Level_Diamond1_4 | Choose | FrontlawnBig | 40 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L063_W1[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W4[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W5[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W6[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W7[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W8[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W9[] = { { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W10[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W11[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W12[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W13[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W14[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W15[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W16[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W17[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W18[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W19[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W20[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W21[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W22[] = { { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W23[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W24[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W25[] = { { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W26[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W27[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W28[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W29[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W30[] = { { "ZombieNormal", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W31[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W32[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W33[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W34[] = { { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W35[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W36[] = { { "ZombieGargantuar", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W37[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W38[] = { { "ZombiePaper", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W39[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L063_W40[] = { { "ZombieGargantuar", 3, 1 }, { "ZombieFootball", 2, 1 }, { "ZombieJacksonX", 4, 1 }, { "ZombieGargantuar", 5, 1 }, { "ZombieJacksonX", 1, 1 }, { "ZombieJacksonX", 7, 1 }, { "ZombieGargantuar", 2, 1 }, { "ZombieFootball", 4, 1 }, { "ZombieFootball", 5, 1 }, { "ZombieFootball", 6, 1 }, { "ZombieGargantuar", 7, 1 }, { "ZombieJacksonX", 2, 1 }, { "ZombieFootball", 1, 1 }, { "ZombieJacksonX", 5, 1 }, { "ZombieGargantuar", 6, 1 }, { "ZombieFootball", 7, 1 }, { "ZombieJacksonX", 3, 1 }, { "ZombieGargantuar", 1, 1 }, { "ZombieJacksonX", 6, 1 }, { "ZombieGargantuar", 4, 1 }, { "ZombieFootball", 3, 1 } };
static const TowerDefenseLevelWaveConfig CH_L063_WAVES[] = {
	{ CH_L063_W1, 4, 0 },
	{ CH_L063_W2, 4, 0 },
	{ CH_L063_W3, 5, 0 },
	{ CH_L063_W4, 5, 0 },
	{ CH_L063_W5, 4, 0 },
	{ CH_L063_W6, 6, 0 },
	{ CH_L063_W7, 8, 0 },
	{ CH_L063_W8, 5, 0 },
	{ CH_L063_W9, 7, 0 },
	{ CH_L063_W10, 13, 0 },
	{ CH_L063_W11, 11, 0 },
	{ CH_L063_W12, 9, 0 },
	{ CH_L063_W13, 8, 0 },
	{ CH_L063_W14, 10, 0 },
	{ CH_L063_W15, 9, 0 },
	{ CH_L063_W16, 9, 0 },
	{ CH_L063_W17, 10, 0 },
	{ CH_L063_W18, 13, 0 },
	{ CH_L063_W19, 10, 0 },
	{ CH_L063_W20, 23, 0 },
	{ CH_L063_W21, 9, 0 },
	{ CH_L063_W22, 12, 0 },
	{ CH_L063_W23, 10, 0 },
	{ CH_L063_W24, 7, 0 },
	{ CH_L063_W25, 11, 0 },
	{ CH_L063_W26, 12, 0 },
	{ CH_L063_W27, 13, 0 },
	{ CH_L063_W28, 14, 0 },
	{ CH_L063_W29, 11, 0 },
	{ CH_L063_W30, 15, 0 },
	{ CH_L063_W31, 14, 0 },
	{ CH_L063_W32, 14, 0 },
	{ CH_L063_W33, 12, 0 },
	{ CH_L063_W34, 10, 0 },
	{ CH_L063_W35, 10, 0 },
	{ CH_L063_W36, 12, 0 },
	{ CH_L063_W37, 11, 0 },
	{ CH_L063_W38, 10, 0 },
	{ CH_L063_W39, 10, 0 },
	{ CH_L063_W40, 21, 0 },
};

/* ---- [64] 魅惑菇射手 挑战 5 | Challenge_Level_Diamond1_5 | Preset | FrontlawnNightEmpty | 20 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L064_W1[] = { { "ZombieNormal", 3, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W2[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", 2, 1 }, { "ZombieNormalCone", 4, 1 }, { "ZombieNormalScreendoor", 1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W3[] = { { "ZombieNormal", 1, 1 }, { "ZombieNormal", 2, 1 }, { "ZombieNormalCone", 4, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W4[] = { { "ZombieNormalCone", 4, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieSleeper", 2, 1 }, { "ZombieNormal", 5, 1 }, { "ZombieNormal", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W5[] = { { "ZombieNormal", 1, 1 }, { "ZombieNormalBucket", 3, 1 }, { "ZombieNormalCone", 2, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W6[] = { { "ZombieSleeper", 1, 1 }, { "ZombieFootball", 4, 1 }, { "ZombieNormal", 5, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", 3, 1 }, { "ZombieNormalScreendoor", 2, 1 }, { "ZombieNormalScreendoor", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W7[] = { { "ZombieJackson", 4, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalBucket", 2, 1 }, { "ZombieNormal", 1, 1 }, { "ZombieNormalCone", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W8[] = { { "ZombieNormalScreendoor", 2, 1 }, { "ZombieNormalScreendoor", 4, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", 1, 1 }, { "ZombieNormal", 5, 1 }, { "ZombieNormalCone", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W9[] = { { "ZombieJackson", -1, 2 }, { "ZombieSleeper", 2, 1 }, { "ZombieNormalBucket", 5, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombieNormalCone", 3, 1 }, { "ZombieNormal", 1, 1 }, { "ZombieNormal", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W10[] = { { "ZombieGargantuar", 2, 1 }, { "ZombieJackson", 3, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieSleeper", 1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", 4, 1 }, { "ZombieFootball", 5, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W11[] = { { "ZombieSleeper", -1, 3 }, { "ZombieNormalBucket", 2, 1 }, { "ZombieNormalBucket", 1, 1 }, { "ZombieJackson", 4, 1 }, { "ZombieJackson", 5, 1 }, { "ZombieNormalCone", 4, 1 }, { "ZombieNormalCone", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W12[] = { { "ZombieFootball", -1, 3 }, { "ZombieJackson", 5, 1 }, { "ZombieJackson", 3, 1 }, { "ZombieNormalCone", 2, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombieNormalScreendoor", 1, 1 }, { "ZombieNormalScreendoor", 2, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W13[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieSleeper", 3, 1 }, { "ZombieSleeper", 4, 1 }, { "ZombieFootball", 5, 1 }, { "ZombieGargantuar", 2, 1 }, { "ZombieGargantuar", 3, 1 }, { "ZombieFootball", 1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W14[] = { { "ZombieJackson", -1, 3 }, { "ZombieGargantuar", 3, 1 }, { "ZombieGargantuar", 4, 1 }, { "ZombieSleeper", 1, 1 }, { "ZombieSleeper", 2, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W15[] = { { "ZombieNormalBucket", 2, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", 5, 1 }, { "ZombieFootball", 1, 1 }, { "ZombieFootball", 3, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormalCone", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W16[] = { { "ZombieJackson", -1, 2 }, { "ZombieJackson", 3, 1 }, { "ZombieGargantuar", 4, 1 }, { "ZombieFootball", 1, 1 }, { "ZombieSleeper", 2, 1 }, { "ZombieNormalBucket", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W17[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", 1, 1 }, { "ZombieNormalScreendoor", 4, 1 }, { "ZombieSleeper", 2, 1 }, { "ZombieSleeper", 3, 1 }, { "ZombieFootball", 5, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", 4, 1 }, { "ZombieJackson", 2, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", 2, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W18[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieGargantuar", 2, 1 }, { "ZombieJackson", 5, 1 }, { "ZombieFootball", 3, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", 1, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieNormalCone", 1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W19[] = { { "ZombieNormalScreendoor", 1, 1 }, { "ZombieNormalScreendoor", 2, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombieNormalBucket", 3, 1 }, { "ZombieNormalCone", 5, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieGargantuar", 2, 1 }, { "ZombieGargantuar", 1, 1 }, { "ZombieFootball", 5, 1 }, { "ZombieFootball", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L064_W20[] = { { "ZombieGargantuar", -1, 3 }, { "ZombieFootball", 1, 1 }, { "ZombieFootball", 2, 1 }, { "ZombieFootball", 4, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieSleeper", 3, 1 }, { "ZombieSleeper", 5, 1 }, { "ZombieSleeper", 4, 1 }, { "ZombieNormalScreendoor", 2, 1 }, { "ZombieNormalScreendoor", 3, 1 } };
static const TowerDefenseLevelWaveConfig CH_L064_WAVES[] = {
	{ CH_L064_W1, 3, 0 },
	{ CH_L064_W2, 4, 0 },
	{ CH_L064_W3, 4, 0 },
	{ CH_L064_W4, 5, 0 },
	{ CH_L064_W5, 5, 0 },
	{ CH_L064_W6, 7, 0 },
	{ CH_L064_W7, 6, 0 },
	{ CH_L064_W8, 7, 0 },
	{ CH_L064_W9, 7, 0 },
	{ CH_L064_W10, 7, 0 },
	{ CH_L064_W11, 7, 0 },
	{ CH_L064_W12, 7, 0 },
	{ CH_L064_W13, 8, 0 },
	{ CH_L064_W14, 6, 0 },
	{ CH_L064_W15, 9, 0 },
	{ CH_L064_W16, 6, 0 },
	{ CH_L064_W17, 11, 0 },
	{ CH_L064_W18, 8, 0 },
	{ CH_L064_W19, 11, 0 },
	{ CH_L064_W20, 10, 0 },
};
static const char *const CH_L064_CARDS[] = { "PlantHypnoShroomShooter", "PlantSunBomb", "PlantIceSunShroom", "PlantPot", "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieNormalScreendoor", "ZombieSleeper", "ZombieFootball", "ZombieGargantuar", "ZombieJackson" };

/* ---- [65] 魅惑菇射手 挑战 6 | Challenge_Level_Diamond1_6 | Choose | FrontlawnNightCold | 40 波 ---- */
static const TowerDefenseLevelWaveConfig CH_L065_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
};

/* ---- [66] 魅惑毁灭菇 挑战 1 | Challenge_Level_Diamond2_1 | Conveyor | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L066_W1[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W2[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W3[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W4[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W5[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W6[] = { { "ZombieFootball", -1, 3 }, { "ZombieJacksonHelmet", -1, 1 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W7[] = { { "ZombieJacksonHelmet", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W8[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W9[] = { { "ZombieFootball", -1, 4 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W10[] = { { "ZombieJacksonHelmet", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W11[] = { { "ZombieGargantuarArmed", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W12[] = { { "ZombieJacksonHelmet", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W13[] = { { "ZombieFootballGargantuar", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W14[] = { { "ZombieFootball", -1, 2 }, { "ZombieJacksonHelmet", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W15[] = { { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieJacksonHelmet", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W16[] = { { "ZombieFootballGargantuar", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W17[] = { { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W18[] = { { "ZombieFootballGargantuar", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieJacksonHelmet", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W19[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieJacksonHelmet", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W20[] = { { "ZombieFootballGargantuar", -1, 1 }, { "ZombieJacksonHelmet", -1, 1 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L066_W21[] = { { "ZombieFootball", -1, 2 }, { "ZombieJacksonHelmet", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L066_WAVES[] = {
	{ CH_L066_W1, 2, 0 },
	{ CH_L066_W2, 2, 0 },
	{ CH_L066_W3, 2, 0 },
	{ CH_L066_W4, 3, 0 },
	{ CH_L066_W5, 3, 0 },
	{ CH_L066_W6, 3, 0 },
	{ CH_L066_W7, 3, 0 },
	{ CH_L066_W8, 3, 0 },
	{ CH_L066_W9, 3, 0 },
	{ CH_L066_W10, 3, 0 },
	{ CH_L066_W11, 4, 0 },
	{ CH_L066_W12, 4, 0 },
	{ CH_L066_W13, 4, 0 },
	{ CH_L066_W14, 4, 0 },
	{ CH_L066_W15, 4, 0 },
	{ CH_L066_W16, 4, 0 },
	{ CH_L066_W17, 3, 0 },
	{ CH_L066_W18, 5, 0 },
	{ CH_L066_W19, 4, 0 },
	{ CH_L066_W20, 4, 0 },
	{ CH_L066_W21, 6, 0 },
};

/* ---- [67] 魅惑毁灭菇 挑战 2 | Challenge_Level_Diamond2_2 | Preset | Frontlawn | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L067_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W3[] = { { "ZombieDigger", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W4[] = { { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W5[] = { { "ZombieDiscopaper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W6[] = { { "ZombieVampire", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W7[] = { { "ZombieDigger", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W8[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W9[] = { { "ZombieVampire", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W10[] = { { "ZombieDiscopaper", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W11[] = { { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W12[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W13[] = { { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L067_W14[] = { { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L067_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L067_W2, 2, 0 },
	{ CH_L067_W3, 3, 0 },
	{ CH_L067_W4, 3, 0 },
	{ CH_L067_W5, 3, 0 },
	{ CH_L067_W6, 4, 0 },
	{ CH_L067_W7, 4, 0 },
	{ CH_L067_W8, 5, 0 },
	{ CH_L067_W9, 4, 0 },
	{ CH_L067_W10, 4, 0 },
	{ CH_L067_W11, 5, 0 },
	{ CH_L067_W12, 5, 0 },
	{ CH_L067_W13, 5, 0 },
	{ CH_L067_W14, 7, 0 },
};
static const char *const CH_L067_CARDS[] = { "PlantHypnoDoomShroom", "PlantSunShroom", "PlantIcenut", "PlantCorntrop", "PlantCoffeebean", "PlantIceShroom", "PlantIceSunShroom", "PlantDoomShroom", "PlantTabooDoomShroom", "PlantDoomShroomF", "PlantSnowBlover", "PlantSunMine", "PlantMagnetMine" };

/* ---- [68] 魅惑毁灭菇 挑战 3 | Challenge_Level_Diamond2_3 | Choose | Backyard | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L068_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W4[] = { { "ZombieDuck", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieDuck", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W6[] = { { "ZombieDuck", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W7[] = { { "ZombieSnorkle", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W9[] = { { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W10[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W11[] = { { "ZombiePaper", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W13[] = { { "ZombieDolphiSN", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W14[] = { { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSnorkle", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W15[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieDuck", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W16[] = { { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombiePaper", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W17[] = { { "ZombieDolphiSN", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieJacksonX", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieDuck", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W19[] = { { "ZombieNormalWallnutABC", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieSnorkle", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W20[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieSnorkle", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L068_W21[] = { { "ZombieJacksonX", -1, 2 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieDuck", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L068_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L041_W2, 2, 0 },
	{ CH_L068_W3, 3, 0 },
	{ CH_L068_W4, 4, 0 },
	{ CH_L068_W5, 4, 0 },
	{ CH_L068_W6, 4, 0 },
	{ CH_L068_W7, 5, 0 },
	{ CH_L068_W8, 5, 0 },
	{ CH_L068_W9, 5, 0 },
	{ CH_L068_W10, 6, 0 },
	{ CH_L068_W11, 5, 0 },
	{ CH_L068_W12, 4, 0 },
	{ CH_L068_W13, 6, 0 },
	{ CH_L068_W14, 7, 0 },
	{ CH_L068_W15, 6, 0 },
	{ CH_L068_W16, 6, 0 },
	{ CH_L068_W17, 5, 0 },
	{ CH_L068_W18, 6, 0 },
	{ CH_L068_W19, 5, 0 },
	{ CH_L068_W20, 6, 0 },
	{ CH_L068_W21, 7, 0 },
};
static const char *const CH_L068_CARDS[] = { "PlantHypnoDoomShroom", "PlantCoffeebean"
};

/* ---- [69] 魅惑毁灭菇 挑战 4 | Challenge_Level_Diamond2_4 | Choose | FrontlawnBig | 20 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L069_W1[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W2[] = { { "ZombieNormal", -1, 4 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W3[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W4[] = { { "ZombieBungi", -1, 3 }, { "ZombieLadder", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W6[] = { { "ZombieBungi", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W7[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBungi", -1, 4 }, { "ZombieDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W8[] = { { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDigger", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W9[] = { { "ZombieFootball", -1, 4 }, { "ZombieDigger", -1, 4 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W10[] = { { "ZombieBungi", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W11[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieBungi", -1, 7 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W12[] = { { "ZombieFootball", -1, 5 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieDigger", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieLadder", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W13[] = { { "ZombieBungi", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieDigger", -1, 6 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W14[] = { { "ZombieYetiDigger", -1, 4 }, { "ZombieDigger", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W15[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieBungi", -1, 5 }, { "ZombieDigger", -1, 5 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W16[] = { { "ZombieFootball", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieDigger", -1, 5 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W17[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieLadder", -1, 3 }, { "ZombieDigger", -1, 5 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W18[] = { { "ZombieFootball", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBungi", -1, 6 }, { "ZombieDigger", -1, 4 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W19[] = { { "ZombieFootball", -1, 4 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBungi", -1, 6 }, { "ZombieDigger", -1, 5 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L069_W20[] = { { "ZombieFootball", -1, 6 }, { "ZombieLadder", -1, 4 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieBungi", -1, 6 }, { "ZombieDigger", -1, 6 }, { "ZombieYetiDigger", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L069_WAVES[] = {
	{ CH_L069_W1, 2, 0 },
	{ CH_L069_W2, 3, 0 },
	{ CH_L069_W3, 3, 0 },
	{ CH_L069_W4, 4, 0 },
	{ CH_L069_W5, 4, 0 },
	{ CH_L069_W6, 6, 0 },
	{ CH_L069_W7, 7, 0 },
	{ CH_L069_W8, 6, 0 },
	{ CH_L069_W9, 5, 0 },
	{ CH_L069_W10, 7, 0 },
	{ CH_L069_W11, 6, 0 },
	{ CH_L069_W12, 6, 0 },
	{ CH_L069_W13, 6, 0 },
	{ CH_L069_W14, 5, 0 },
	{ CH_L069_W15, 7, 0 },
	{ CH_L069_W16, 6, 0 },
	{ CH_L069_W17, 7, 0 },
	{ CH_L069_W18, 7, 0 },
	{ CH_L069_W19, 7, 0 },
	{ CH_L069_W20, 6, 0 },
};

/* ---- [70] 魅惑毁灭菇 挑战 5 | Challenge_Level_Diamond2_5 | Conveyor | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L070_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W3[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieShadow", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W5[] = { { "ZombieSleeper", -1, 1 }, { "ZombieDigger", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W6[] = { { "ZombieShadow", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W7[] = { { "ZombieFootball", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W9[] = { { "ZombieShadow", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W10[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W11[] = { { "ZombieShadow", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W12[] = { { "ZombieDigger", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W13[] = { { "ZombieShadow", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W14[] = { { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W15[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W16[] = { { "ZombieFootball", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieDigger", -1, 3 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W17[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W19[] = { { "ZombieDigger", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieBalloon", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W20[] = { { "ZombieFootball", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloon", -1, 1 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L070_W21[] = { { "ZombieFootball", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieDigger", -1, 4 }, { "ZombieBalloon", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L070_WAVES[] = {
	{ CH_L041_W2, 2, 0 },
	{ CH_L070_W2, 3, 0 },
	{ CH_L070_W3, 4, 0 },
	{ CH_L070_W4, 4, 0 },
	{ CH_L070_W5, 6, 0 },
	{ CH_L070_W6, 6, 0 },
	{ CH_L070_W7, 5, 0 },
	{ CH_L070_W8, 5, 0 },
	{ CH_L070_W9, 5, 0 },
	{ CH_L070_W10, 6, 0 },
	{ CH_L070_W11, 6, 0 },
	{ CH_L070_W12, 5, 0 },
	{ CH_L070_W13, 7, 0 },
	{ CH_L070_W14, 6, 0 },
	{ CH_L070_W15, 5, 0 },
	{ CH_L070_W16, 6, 0 },
	{ CH_L070_W17, 7, 0 },
	{ CH_L070_W18, 8, 0 },
	{ CH_L070_W19, 7, 0 },
	{ CH_L070_W20, 7, 0 },
	{ CH_L070_W21, 8, 0 },
};

/* ---- [71] 魅惑毁灭菇 挑战 6 | Challenge_Level_Diamond2_6 | Conveyor | FrontlawnNightBig | 30 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L071_W3[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W4[] = { { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W5[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W6[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W7[] = { { "ZombieFootball", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W8[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W9[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W10[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W11[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W12[] = { { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W13[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W14[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W16[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W17[] = { { "ZombieFootball", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W19[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W20[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W21[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W22[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W23[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W24[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W25[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W26[] = { { "ZombieJackson", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W27[] = { { "ZombieJackson", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W28[] = { { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W29[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L071_W30[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L071_WAVES[] = {
	{ CH_L049_W1, 1, 0 },
	{ CH_L036_W1, 1, 0 },
	{ CH_L071_W3, 2, 0 },
	{ CH_L071_W4, 1, 0 },
	{ CH_L071_W5, 2, 0 },
	{ CH_L071_W6, 2, 0 },
	{ CH_L071_W7, 2, 0 },
	{ CH_L071_W8, 3, 0 },
	{ CH_L071_W9, 2, 0 },
	{ CH_L071_W10, 3, 0 },
	{ CH_L071_W11, 2, 0 },
	{ CH_L071_W12, 1, 0 },
	{ CH_L071_W13, 2, 0 },
	{ CH_L071_W14, 2, 0 },
	{ CH_L071_W7, 2, 0 },
	{ CH_L071_W16, 2, 0 },
	{ CH_L071_W17, 3, 0 },
	{ CH_L071_W12, 1, 0 },
	{ CH_L071_W19, 3, 0 },
	{ CH_L071_W20, 3, 0 },
	{ CH_L071_W21, 3, 0 },
	{ CH_L071_W22, 3, 0 },
	{ CH_L071_W23, 2, 0 },
	{ CH_L071_W24, 2, 0 },
	{ CH_L071_W25, 2, 0 },
	{ CH_L071_W26, 2, 0 },
	{ CH_L071_W27, 2, 0 },
	{ CH_L071_W28, 2, 0 },
	{ CH_L071_W29, 3, 0 },
	{ CH_L071_W30, 3, 0 },
};

/* ---- [72] 财神金盏花 挑战 1 | Challenge_Level_Diamond3_1 | Preset | TreasureIslandFrontLawn | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L072_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W5[] = { { "ZombieFarmer", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W6[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W7[] = { { "ZombieImpSnail", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W8[] = { { "ZombieFarmer", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W9[] = { { "ZombieImpSnail", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W10[] = { { "ZombieFatGold", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W11[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieFatGold", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W12[] = { { "ZombieImpSnail", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W13[] = { { "ZombieFatGold", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L072_W14[] = { { "ZombieFatGold", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L072_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L072_W3, 3, 0 },
	{ CH_L072_W4, 3, 0 },
	{ CH_L072_W5, 4, 0 },
	{ CH_L072_W6, 3, 0 },
	{ CH_L072_W7, 4, 0 },
	{ CH_L072_W8, 4, 0 },
	{ CH_L072_W9, 5, 0 },
	{ CH_L072_W10, 4, 0 },
	{ CH_L072_W11, 4, 0 },
	{ CH_L072_W12, 4, 0 },
	{ CH_L072_W13, 4, 0 },
	{ CH_L072_W14, 6, 0 },
};
static const char *const CH_L072_CARDS[] = { "PlantMarigoldG", "PlantMariGoldMagnet", "PlantMarigold", "PlantMarigold", "PlantMarigold", "PlantNutFlower", "PlantDisguiserSunFlower", "PlantImitaterW", "PlantSnowBlover", "PlantSquash", "PlantCherryPea", "PlantSunBomb" };

/* ---- [73] 财神金盏花 挑战 2 | Challenge_Level_Diamond3_2 | Conveyor | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L073_W1[] = { { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W2[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W3[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W4[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W5[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W6[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W7[] = { { "ZombieNormalScreendoor", -1, 5 }, { "ZombieBalloon", -1, 4 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W8[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieLadder", -1, 3 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W9[] = { { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieBalloon", -1, 4 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W10[] = { { "ZombieLadder", -1, 5 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W11[] = { { "ZombieNormalScreendoor", -1, 5 }, { "ZombieLadder", -1, 5 }, { "ZombieFatGold", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W12[] = { { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFatGold", -1, 3 }, { "ZombieNormalGatlingPea", -1, 4 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W13[] = { { "ZombieLadder", -1, 4 }, { "ZombieFatGold", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W14[] = { { "ZombieBalloon", -1, 6 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieLadder", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W15[] = { { "ZombieGargantuarZamboni", -1, 3 }, { "ZombieFatGold", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W16[] = { { "ZombieGargantuarZamboni", -1, 3 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W17[] = { { "ZombieNormalScreendoor", -1, 4 }, { "ZombieBalloon", -1, 5 }, { "ZombieNormalGatlingPea", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieGargantuarZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W18[] = { { "ZombieFatGold", -1, 3 }, { "ZombieLadder", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieDigger", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W19[] = { { "ZombieGargantuarZamboni", -1, 4 }, { "ZombieNormalScreendoor", -1, 5 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalGatlingPea", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W20[] = { { "ZombieFatGold", -1, 5 }, { "ZombieLadder", -1, 5 }, { "ZombieNormalScreendoor", -1, 6 }, { "ZombieBalloon", -1, 7 }, { "ZombieNormalGatlingPea", -1, 6 }, { "ZombieDigger", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L073_W21[] = { { "ZombieBalloon", -1, 10 }, { "ZombieFootball", -1, 8 }, { "ZombieFatGold", -1, 8 }, { "ZombieGargantuarZamboni", -1, 6 }, { "ZombieNormalScreendoor", -1, 15 }, { "ZombieNormalGatlingPea", -1, 6 }, { "ZombieLadder", -1, 6 }, { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L073_WAVES[] = {
	{ CH_L073_W1, 1, 0 },
	{ CH_L073_W2, 2, 0 },
	{ CH_L073_W3, 2, 0 },
	{ CH_L073_W4, 2, 0 },
	{ CH_L073_W5, 3, 0 },
	{ CH_L073_W6, 4, 0 },
	{ CH_L073_W7, 3, 0 },
	{ CH_L073_W8, 4, 0 },
	{ CH_L073_W9, 4, 0 },
	{ CH_L073_W10, 4, 0 },
	{ CH_L073_W11, 3, 0 },
	{ CH_L073_W12, 4, 0 },
	{ CH_L073_W13, 4, 0 },
	{ CH_L073_W14, 5, 0 },
	{ CH_L073_W15, 4, 0 },
	{ CH_L073_W16, 3, 0 },
	{ CH_L073_W17, 5, 0 },
	{ CH_L073_W18, 4, 0 },
	{ CH_L073_W19, 4, 0 },
	{ CH_L073_W20, 6, 0 },
	{ CH_L073_W21, 8, 0 },
};

/* ---- [74] 财神金盏花 挑战 3 | Challenge_Level_Diamond3_3 | Choose | FrontlawnThreePart | 35 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L074_W1[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W2[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W3[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W4[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShark", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W5[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W6[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W7[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W8[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShark", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W9[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W10[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W11[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W12[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W13[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W14[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W15[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W16[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W17[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W18[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W19[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieCaptain", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W20[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W21[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W22[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W23[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W24[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W25[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W26[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W27[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W28[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W30[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W31[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W33[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W34[] = { { "ZombieNormalScreendoor", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieCaptain", -1, 2 }, { "ZombieShark", -1, 1 }, { "ZombieDolphinMJ", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L074_W35[] = { { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieCaptain", -1, 2 }, { "ZombieShark", -1, 2 }, { "ZombieDolphinMJ", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L074_WAVES[] = {
	{ CH_L074_W1, 2, 0 },
	{ CH_L074_W2, 2, 0 },
	{ CH_L074_W3, 3, 0 },
	{ CH_L074_W4, 4, 0 },
	{ CH_L074_W5, 5, 0 },
	{ CH_L074_W6, 4, 0 },
	{ CH_L074_W7, 6, 0 },
	{ CH_L074_W8, 4, 0 },
	{ CH_L074_W9, 6, 0 },
	{ CH_L074_W10, 6, 0 },
	{ CH_L074_W11, 5, 0 },
	{ CH_L074_W12, 6, 0 },
	{ CH_L074_W13, 8, 0 },
	{ CH_L074_W14, 9, 0 },
	{ CH_L074_W15, 7, 0 },
	{ CH_L074_W16, 9, 0 },
	{ CH_L074_W17, 8, 0 },
	{ CH_L074_W18, 6, 0 },
	{ CH_L074_W19, 7, 0 },
	{ CH_L074_W20, 8, 0 },
	{ CH_L074_W21, 9, 0 },
	{ CH_L074_W22, 7, 0 },
	{ CH_L074_W23, 9, 0 },
	{ CH_L074_W24, 7, 0 },
	{ CH_L074_W25, 7, 0 },
	{ CH_L074_W26, 8, 0 },
	{ CH_L074_W27, 8, 0 },
	{ CH_L074_W28, 9, 0 },
	{ CH_L074_W27, 8, 0 },
	{ CH_L074_W30, 8, 0 },
	{ CH_L074_W31, 8, 0 },
	{ CH_L074_W28, 9, 0 },
	{ CH_L074_W33, 9, 0 },
	{ CH_L074_W34, 8, 0 },
	{ CH_L074_W35, 9, 0 },
};
static const char *const CH_L074_CARDS[] = { "PlantMarigoldG", "PlantMarigold", "PlantMariGoldMagnet" };

/* ---- [75] 财神金盏花 挑战 4 | Challenge_Level_Diamond3_4 | Choose | OutsideFrontlawn | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L075_W1[] = { { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W3[] = { { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W4[] = { { "ZombieShadow", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W5[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W6[] = { { "ZombieFarmer", -1, 1 }, { "ZombieShadow", -1, 2 }, { "ZombieSleeper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W7[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieShadow", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W8[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieYetiFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W9[] = { { "ZombieFarmer", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W10[] = { { "ZombieShadow", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W11[] = { { "ZombieYetiFootball", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W12[] = { { "ZombieSleeper", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W13[] = { { "ZombieImppult", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W14[] = { { "ZombieSleeper", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieImppult", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieShadow", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W15[] = { { "ZombieFarmer", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieImppult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W16[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieShadow", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W17[] = { { "ZombieShadow", -1, 3 }, { "ZombieImppult", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W18[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W19[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieFarmer", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieSleeper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W20[] = { { "ZombieShadow", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieYetiFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W21[] = { { "ZombieShadow", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieSleeper", -1, 5 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W22[] = { { "ZombieSleeper", -1, 2 }, { "ZombieShadow", -1, 2 }, { "ZombieImppult", -1, 3 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W23[] = { { "ZombieSleeper", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieImppult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W24[] = { { "ZombieSleeper", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieImppult", -1, 3 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W25[] = { { "ZombieYetiFootball", -1, 2 }, { "ZombieShadow", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieFarmer", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W26[] = { { "ZombieYetiFootball", -1, 3 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieImppult", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieFarmer", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W27[] = { { "ZombieShadow", -1, 3 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieImppult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L075_W28[] = { { "ZombieSleeper", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieFarmer", 1, 1 }, { "ZombieImppult", 1, 1 }, { "ZombieFarmer", 2, 1 }, { "ZombieImppult", 2, 1 }, { "ZombieFarmer", 3, 1 }, { "ZombieImppult", 3, 1 }, { "ZombieFarmer", 4, 1 }, { "ZombieImppult", 4, 1 }, { "ZombieFarmer", 5, 1 }, { "ZombieImppult", 5, 1 } };
static const TowerDefenseLevelWaveConfig CH_L075_WAVES[] = {
	{ CH_L075_W1, 1, 0 },
	{ CH_L075_W1, 1, 0 },
	{ CH_L075_W3, 1, 0 },
	{ CH_L075_W4, 2, 0 },
	{ CH_L075_W5, 2, 0 },
	{ CH_L075_W6, 3, 0 },
	{ CH_L075_W7, 6, 0 },
	{ CH_L075_W8, 5, 0 },
	{ CH_L075_W9, 5, 0 },
	{ CH_L075_W10, 4, 0 },
	{ CH_L075_W11, 5, 0 },
	{ CH_L075_W12, 5, 0 },
	{ CH_L075_W13, 5, 0 },
	{ CH_L075_W14, 6, 0 },
	{ CH_L075_W15, 6, 0 },
	{ CH_L075_W16, 6, 0 },
	{ CH_L075_W17, 4, 0 },
	{ CH_L075_W18, 6, 0 },
	{ CH_L075_W19, 6, 0 },
	{ CH_L075_W20, 6, 0 },
	{ CH_L075_W21, 5, 0 },
	{ CH_L075_W22, 5, 0 },
	{ CH_L075_W23, 5, 0 },
	{ CH_L075_W24, 4, 0 },
	{ CH_L075_W25, 5, 0 },
	{ CH_L075_W26, 7, 0 },
	{ CH_L075_W27, 4, 0 },
	{ CH_L075_W28, 14, 0 },
};
static const char *const CH_L075_CARDS[] = { "PlantMarigoldG", "PlantCatFlower", "PlantCatPot" };

/* ---- [76] 财神金盏花 挑战 5 | Challenge_Level_Diamond3_5 | Choose | TreasureIslandBackyardNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L076_W1[] = { { "ZombieNormal", -1, 10 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W2[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W3[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W4[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W5[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieDuckRider", 5, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieHypnotist", 2, 1 }, { "ZombieHypnotist", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W6[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieBalloonpult", -1, 2 }, { "ZombieDuckRider", 5, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W7[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieHypnotist", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W8[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieSeaDemon", 4, 1 }, { "ZombieSeaDemon", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W9[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDolphinMJ", 4, 1 }, { "ZombieDolphinMJ", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W10[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieHypnotist", 2, 1 }, { "ZombieHypnotist", 4, 1 }, { "ZombieSeaDemon", 5, 1 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L076_W11[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 5 }, { "ZombieHypnotist", 2, 1 }, { "ZombieHypnotist", 4, 1 }, { "ZombieSeaDemon", 5, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieNormalThreePeater", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L076_WAVES[] = {
	{ CH_L076_W1, 2, 0 },
	{ CH_L076_W2, 4, 0 },
	{ CH_L076_W3, 4, 0 },
	{ CH_L076_W4, 5, 0 },
	{ CH_L076_W5, 8, 0 },
	{ CH_L076_W6, 8, 0 },
	{ CH_L076_W7, 5, 0 },
	{ CH_L076_W8, 6, 0 },
	{ CH_L076_W9, 6, 0 },
	{ CH_L076_W10, 8, 0 },
	{ CH_L076_W11, 9, 0 },
	{ CH_L076_W6, 8, 0 },
	{ CH_L076_W9, 6, 0 },
	{ CH_L076_W6, 8, 0 },
	{ CH_L076_W2, 4, 0 },
	{ CH_L076_W6, 8, 0 },
	{ CH_L076_W11, 9, 0 },
	{ CH_L076_W9, 6, 0 },
	{ CH_L076_W11, 9, 0 },
	{ CH_L076_W9, 6, 0 },
	{ CH_L076_W11, 9, 0 },
};
static const char *const CH_L076_CARDS[] = { "PlantMarigoldG" };

/* ---- [77] 财神金盏花 挑战 6 | Challenge_Level_Diamond3_6 | Choose | FrontlawnNight | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L077_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W5[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W6[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W7[] = { { "ZombiePolestriker", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormal", -1, 6 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W8[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 6 }, { "ZombieFarmer", -1, 2 }, { "ZombieShieldArmor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W9[] = { { "ZombieFarmer", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W10[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W11[] = { { "ZombieNormal", -1, 7 }, { "ZombieFarmer", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W12[] = { { "ZombieNormal", -1, 4 }, { "ZombieGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W13[] = { { "ZombieJacksonX", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L077_W14[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieJacksonX", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieFarmer", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L077_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L005_W2, 1, 0 },
	{ CH_L077_W3, 2, 0 },
	{ CH_L077_W4, 2, 0 },
	{ CH_L077_W5, 2, 0 },
	{ CH_L077_W6, 3, 0 },
	{ CH_L077_W7, 6, 0 },
	{ CH_L077_W8, 4, 0 },
	{ CH_L077_W9, 5, 0 },
	{ CH_L077_W10, 4, 0 },
	{ CH_L077_W11, 4, 0 },
	{ CH_L077_W12, 6, 0 },
	{ CH_L077_W13, 4, 0 },
	{ CH_L077_W14, 7, 0 },
};

/* ---- [78] 太阳神咖啡豆 挑战 1 | Challenge_Level_Diamond4_1 | Preset | Heaven | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L078_W3[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W4[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W5[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W8[] = { { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W9[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W10[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W11[] = { { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W12[] = { { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W13[] = { { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W14[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W15[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W16[] = { { "ZombieYetiFootball", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W17[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W18[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieYetiFootball", -1, 1 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W19[] = { { "ZombieFootballGargantuar", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W20[] = { { "ZombieYetiFootball", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L078_W21[] = { { "ZombieFootballGargantuar", -1, 1 }, { "ZombieJacksonX", -1, 1 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L078_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L078_W3, 2, 0 },
	{ CH_L078_W4, 2, 0 },
	{ CH_L078_W5, 2, 0 },
	{ CH_L078_W6, 3, 0 },
	{ CH_L078_W7, 4, 0 },
	{ CH_L078_W8, 4, 0 },
	{ CH_L078_W9, 4, 0 },
	{ CH_L078_W10, 5, 0 },
	{ CH_L078_W11, 4, 0 },
	{ CH_L078_W12, 6, 0 },
	{ CH_L078_W13, 4, 0 },
	{ CH_L078_W14, 6, 0 },
	{ CH_L078_W15, 6, 0 },
	{ CH_L078_W16, 5, 0 },
	{ CH_L078_W17, 6, 0 },
	{ CH_L078_W18, 6, 0 },
	{ CH_L078_W19, 7, 0 },
	{ CH_L078_W20, 5, 0 },
	{ CH_L078_W21, 8, 0 },
};
static const char *const CH_L078_CARDS[] = { "PlantSunGodBean", "PlantSunGodBean", "PlantSunGodBean", "PlantSunShroom", "PlantSunBomb", "PlantSunMine", "PlantGloompult", "PlantWinterMelonShroom", "PlantGloomSquash", "PlantPumpkinCannon", "PlantCatPot", "PlantCorntrop", "PlantSquashKing", "PlantTabooDoomShroom", "PlantSnowShroom", "PlantIceSunShroom" };

/* ---- [79] 太阳神咖啡豆 挑战 2 | Challenge_Level_Diamond4_2 | Choose | Heaven | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L079_W1[] = { { "ZombieMagnetic", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W3[] = { { "ZombieMagnetic", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W4[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieMagnetic", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W5[] = { { "ZombieMagnetic", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W6[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieMagnetic", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W7[] = { { "ZombieFootballBlack", -1, 3 }, { "ZombieMagnetic", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W8[] = { { "ZombieNormalWildPea", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieMagnetic", -1, 3 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W9[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieNormalWildPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W10[] = { { "ZombieNormalWildPea", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieMagnetic", -1, 3 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W11[] = { { "ZombieMagnetic", -1, 2 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W12[] = { { "ZombieNormalWildPea", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W13[] = { { "ZombieFootballBlack", -1, 3 }, { "ZombieZambonipult", -1, 1 }, { "ZombieMagnetic", -1, 1 }, { "ZombieMagnetic", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W14[] = { { "ZombieZambonipult", -1, 1 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W15[] = { { "ZombieMagnetic", -1, 3 }, { "ZombieZambonipult", -1, 2 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieNormalWildPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W16[] = { { "ZombieNormalWildPea", -1, 1 }, { "ZombieZambonipult", -1, 1 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieMagnetic", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W17[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieZambonipult", -1, 2 }, { "ZombieMagnetic", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W18[] = { { "ZombieMagnetic", -1, 2 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieZambonipult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W19[] = { { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieMagnetic", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieZambonipult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W20[] = { { "ZombieZambonipult", -1, 2 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieMagnetic", -1, 2 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W21[] = { { "ZombieZambonipult", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieMagnetic", -1, 2 }, { "ZombieNormalWildPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W22[] = { { "ZombieZambonipult", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieMagnetic", -1, 2 }, { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W23[] = { { "ZombieZambonipult", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieNormalWildPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W24[] = { { "ZombieMagnetic", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieZambonipult", -1, 3 }, { "ZombieNormalWildPea", -1, 1 }, { "ZombieDiscoGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W25[] = { { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieZambonipult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W26[] = { { "ZombieNormalWildPea", -1, 1 }, { "ZombieMagnetic", -1, 3 }, { "ZombieZambonipult", -1, 2 }, { "ZombieFootballBlack", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L079_W28[] = { { "ZombieDiscoGargantuar", -1, 1 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieMagnetic", -1, 2 }, { "ZombieZambonipult", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L079_WAVES[] = {
	{ CH_L079_W1, 1, 0 },
	{ CH_L079_W1, 1, 0 },
	{ CH_L079_W3, 1, 0 },
	{ CH_L079_W4, 2, 0 },
	{ CH_L079_W5, 2, 0 },
	{ CH_L079_W6, 2, 0 },
	{ CH_L079_W7, 2, 0 },
	{ CH_L079_W8, 4, 0 },
	{ CH_L079_W9, 3, 0 },
	{ CH_L079_W10, 4, 0 },
	{ CH_L079_W11, 3, 0 },
	{ CH_L079_W12, 4, 0 },
	{ CH_L079_W13, 4, 0 },
	{ CH_L079_W14, 4, 0 },
	{ CH_L079_W15, 4, 0 },
	{ CH_L079_W16, 4, 0 },
	{ CH_L079_W17, 5, 0 },
	{ CH_L079_W18, 4, 0 },
	{ CH_L079_W19, 5, 0 },
	{ CH_L079_W20, 5, 0 },
	{ CH_L079_W21, 6, 0 },
	{ CH_L079_W22, 5, 0 },
	{ CH_L079_W23, 4, 0 },
	{ CH_L079_W24, 5, 0 },
	{ CH_L079_W25, 5, 0 },
	{ CH_L079_W26, 4, 0 },
	{ CH_L079_W23, 4, 0 },
	{ CH_L079_W28, 6, 0 },
};
static const char *const CH_L079_CARDS[] = { "PlantSunGodBean" };

/* ---- [80] 太阳神咖啡豆 挑战 3 | Challenge_Level_Diamond4_3 | Preset | Heaven | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L080_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBungi", -1, 3 }, { "ZombieBalloon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W8[] = { { "ZombieBalloon", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W10[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W11[] = { { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W12[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W13[] = { { "ZombieBalloon", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 1 }, { "ZombieBungi", -1, 3 }, { "ZombieBalloon", -1, 2 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W15[] = { { "ZombieCat", -1, 1 }, { "ZombieBalloon", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W16[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBungi", -1, 4 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W17[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBalloon", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W18[] = { { "ZombieVampire", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBungi", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W19[] = { { "ZombieBalloon", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieBalloonColour", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W20[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L080_W21[] = { { "ZombieBalloon", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloonColour", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieBungi", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L080_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L080_W3, 3, 0 },
	{ CH_L053_W4, 2, 0 },
	{ CH_L080_W5, 3, 0 },
	{ CH_L080_W6, 3, 0 },
	{ CH_L080_W7, 5, 0 },
	{ CH_L080_W8, 4, 0 },
	{ CH_L080_W9, 3, 0 },
	{ CH_L080_W10, 6, 0 },
	{ CH_L080_W11, 6, 0 },
	{ CH_L080_W12, 5, 0 },
	{ CH_L080_W13, 5, 0 },
	{ CH_L080_W14, 8, 0 },
	{ CH_L080_W15, 5, 0 },
	{ CH_L080_W16, 5, 0 },
	{ CH_L080_W17, 6, 0 },
	{ CH_L080_W18, 6, 0 },
	{ CH_L080_W19, 7, 0 },
	{ CH_L080_W20, 4, 0 },
	{ CH_L080_W21, 8, 0 },
};
static const char *const CH_L080_CARDS[] = { "PlantSunGodBean", "PlantSunShroom", "PlantSunPeashooter", "PlantStarleaf", "PlantChomperPot", "PlantReCactus", "PlantPotatoCobCannon", "PlantMariGoldMagnet", "PlantKabbageTail", "PlantPumpkinSun" };

/* ---- [81] 太阳神咖啡豆 挑战 4 | Challenge_Level_Diamond4_4 | Choose | Chess | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L081_W3[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W4[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W5[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W6[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W8[] = { { "ZombiePogo", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieBungi", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W9[] = { { "ZombieBungi", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W10[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePogo", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W11[] = { { "ZombieBungi", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W12[] = { { "ZombieChess", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W14[] = { { "ZombieChess", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W15[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieBungi", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W16[] = { { "ZombieChess", -1, 2 }, { "ZombiePogo", -1, 4 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W17[] = { { "ZombieChess", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W18[] = { { "ZombiePogo", -1, 3 }, { "ZombieBungi", -1, 4 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W19[] = { { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombiePogo", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W20[] = { { "ZombieChess", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L081_W21[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieChess", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L081_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L081_W3, 3, 0 },
	{ CH_L081_W4, 4, 0 },
	{ CH_L081_W5, 3, 0 },
	{ CH_L081_W6, 3, 0 },
	{ CH_L081_W7, 5, 0 },
	{ CH_L081_W8, 5, 0 },
	{ CH_L081_W9, 5, 0 },
	{ CH_L081_W10, 5, 0 },
	{ CH_L081_W11, 6, 0 },
	{ CH_L081_W12, 6, 0 },
	{ CH_L081_W13, 6, 0 },
	{ CH_L081_W14, 7, 0 },
	{ CH_L081_W15, 6, 0 },
	{ CH_L081_W16, 5, 0 },
	{ CH_L081_W17, 5, 0 },
	{ CH_L081_W18, 7, 0 },
	{ CH_L081_W19, 5, 0 },
	{ CH_L081_W20, 7, 0 },
	{ CH_L081_W21, 7, 0 },
};

/* ---- [82] 太阳神咖啡豆 挑战 5 | Challenge_Level_Diamond4_5 | Choose | Chess | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L082_W1[] = { { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W2[] = { { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W5[] = { { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W7[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W8[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W9[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W10[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W12[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W14[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W15[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W17[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombiePolestriker", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W18[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 1 }, { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W19[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 3 }, { "ZombiePolestriker", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W20[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L082_W21[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L082_WAVES[] = {
	{ CH_L082_W1, 1, 0 },
	{ CH_L082_W2, 1, 0 },
	{ CH_L033_W1, 1, 0 },
	{ CH_L033_W3, 1, 0 },
	{ CH_L082_W5, 1, 0 },
	{ CH_L033_W4, 2, 0 },
	{ CH_L082_W7, 4, 0 },
	{ CH_L082_W8, 3, 0 },
	{ CH_L082_W9, 4, 0 },
	{ CH_L082_W10, 3, 0 },
	{ CH_L082_W7, 4, 0 },
	{ CH_L082_W12, 4, 0 },
	{ CH_L082_W12, 4, 0 },
	{ CH_L082_W14, 5, 0 },
	{ CH_L082_W15, 3, 0 },
	{ CH_L082_W12, 4, 0 },
	{ CH_L082_W17, 4, 0 },
	{ CH_L082_W18, 4, 0 },
	{ CH_L082_W19, 3, 0 },
	{ CH_L082_W20, 3, 0 },
	{ CH_L082_W21, 5, 0 },
};

/* ---- [83] 太阳神咖啡豆 挑战 6 | Challenge_Level_Diamond4_6 | Preset | Backyard | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L083_W1[] = { { "ZombieNormalPresentBox", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L083_W7[] = { { "ZombieNormalPresentBox", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L083_W14[] = { { "ZombieNormalPresentBox", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L083_W17[] = { { "ZombieNormalPresentBox", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L083_WAVES[] = {
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W7, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W14, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W1, 1, 0 },
	{ CH_L083_W17, 1, 0 },
	{ CH_L083_W17, 1, 0 },
	{ CH_L083_W17, 1, 0 },
	{ CH_L083_W17, 1, 0 },
	{ CH_L083_W14, 1, 0 },
};
static const char *const CH_L083_CARDS[] = { "PlantSunGodBean", "PlantSunGodBean", "PlantSunGodBean", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox", "PlantPresentBox" };

/* ---- [84] 宝藏吞噬者 挑战 1 | Challenge_Level_Diamond5_1 | Preset | TreasureIslandFrontLawn | 24 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L084_W7[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W10[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W11[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W12[] = { { "ZombieJackbox", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W13[] = { { "ZombieNormal", -1, 6 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W14[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombieJackbox", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W15[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W16[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W17[] = { { "ZombieFatGold", -1, 1 }, { "ZombieJackbox", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W18[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W19[] = { { "ZombieNormalCone", -1, 6 }, { "ZombieGargantuar", -1, 1 }, { "ZombieJackbox", -1, 3 }, { "ZombieFatGold", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W21[] = { { "ZombieFatGold", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormal", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W22[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieJackbox", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W23[] = { { "ZombieFatGold", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieJackbox", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L084_W24[] = { { "ZombieFatGold", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieNormalGatlingPea", -1, 4 }, { "ZombieFootball", -1, 2 }, { "ZombieJackbox", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L084_WAVES[] = {
	{ CH_L003_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L005_W2, 1, 0 },
	{ CH_L041_W2, 2, 0 },
	{ CH_L003_W4, 2, 0 },
	{ CH_L080_W3, 3, 0 },
	{ CH_L084_W7, 3, 0 },
	{ CH_L084_W8, 4, 0 },
	{ CH_L084_W9, 3, 0 },
	{ CH_L084_W10, 3, 0 },
	{ CH_L084_W11, 3, 0 },
	{ CH_L084_W12, 4, 0 },
	{ CH_L084_W13, 3, 0 },
	{ CH_L084_W14, 4, 0 },
	{ CH_L084_W15, 4, 0 },
	{ CH_L084_W16, 5, 0 },
	{ CH_L084_W17, 4, 0 },
	{ CH_L084_W18, 4, 0 },
	{ CH_L084_W19, 4, 0 },
	{ CH_L084_W20, 5, 0 },
	{ CH_L084_W21, 4, 0 },
	{ CH_L084_W22, 5, 0 },
	{ CH_L084_W23, 5, 0 },
	{ CH_L084_W24, 8, 0 },
};
static const char *const CH_L084_CARDS[] = { "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantMariGoldMagnet", "PlantHammerLight", "PlantImitaterW", "PlantImitaterW", "PlantImitaterW", "PlantImitaterW", "PlantImitaterW", "PlantImitaterW" };

/* ---- [85] 宝藏吞噬者 挑战 2 | Challenge_Level_Diamond5_2 | Conveyor | TreasureIslandFrontLawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L085_W5[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W6[] = { { "ZombieNormalBucket", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W7[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W8[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W9[] = { { "ZombieDigger", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieShadow", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W10[] = { { "ZombieShadow", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 3 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W11[] = { { "ZombieShadow", -1, 2 }, { "ZombieCaptain", -1, 1 }, { "ZombieNormal", -1, 5 }, { "ZombiePogo", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W12[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W13[] = { { "ZombieDigger", -1, 2 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormal", -1, 6 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W14[] = { { "ZombieDigger", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieCaptain", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W15[] = { { "ZombieFatGold", -1, 3 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W16[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieDigger", -1, 5 }, { "ZombieFatGold", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W17[] = { { "ZombieNormal", -1, 8 }, { "ZombiePogo", -1, 4 }, { "ZombieCaptain", -1, 3 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W18[] = { { "ZombieFarmer", -1, 4 }, { "ZombieFatGold", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W19[] = { { "ZombieCaptain", -1, 2 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W20[] = { { "ZombieFarmer", -1, 2 }, { "ZombieFatGold", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDigger", -1, 4 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L085_W21[] = { { "ZombieCaptain", -1, 3 }, { "ZombieFarmer", -1, 4 }, { "ZombieFatGold", -1, 3 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePogo", -1, 3 }, { "ZombieShadow", -1, 3 }, { "ZombieDigger", -1, 6 } };
static const TowerDefenseLevelWaveConfig CH_L085_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L041_W2, 2, 0 },
	{ CH_L003_W4, 2, 0 },
	{ CH_L085_W5, 3, 0 },
	{ CH_L085_W6, 3, 0 },
	{ CH_L085_W7, 4, 0 },
	{ CH_L085_W8, 3, 0 },
	{ CH_L085_W9, 4, 0 },
	{ CH_L085_W10, 5, 0 },
	{ CH_L085_W11, 4, 0 },
	{ CH_L085_W12, 5, 0 },
	{ CH_L085_W13, 5, 0 },
	{ CH_L085_W14, 7, 0 },
	{ CH_L085_W15, 2, 0 },
	{ CH_L085_W16, 4, 0 },
	{ CH_L085_W17, 6, 0 },
	{ CH_L085_W18, 4, 0 },
	{ CH_L085_W19, 6, 0 },
	{ CH_L085_W20, 5, 0 },
	{ CH_L085_W21, 8, 0 },
};

/* ---- [86] 宝藏吞噬者 挑战 3 | Challenge_Level_Diamond5_3 | Preset | TreasureIslandBackyard | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L086_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieSnorkle", 4, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieSnorkle", 4, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieSnorkle", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieSnorkle", 4, 2 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieSnorkle", 4, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieCat", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieSnorkle", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W16[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieImppult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDigger", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieSnorkle", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieJacksonX", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieSnorkle", 4, 2 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieImppult", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W22[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieCat", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W23[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieSnorkle", 4, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieImppult", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieGargantuarDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W25[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W27[] = { { "ZombieNormalStarfruit", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSnorkle", 4, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L086_W28[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieCat", -1, 1 }, { "ZombieGargantuarDigger", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieSnorkle", 4, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L086_WAVES[] = {
	{ CH_L024_W2, 2, 0 },
	{ CH_L041_W2, 2, 0 },
	{ CH_L086_W3, 3, 0 },
	{ CH_L086_W4, 3, 0 },
	{ CH_L086_W5, 3, 0 },
	{ CH_L086_W6, 3, 0 },
	{ CH_L086_W7, 5, 0 },
	{ CH_L086_W8, 4, 0 },
	{ CH_L086_W9, 5, 0 },
	{ CH_L086_W10, 5, 0 },
	{ CH_L086_W11, 4, 0 },
	{ CH_L086_W12, 6, 0 },
	{ CH_L086_W13, 4, 0 },
	{ CH_L086_W14, 6, 0 },
	{ CH_L086_W15, 6, 0 },
	{ CH_L086_W16, 6, 0 },
	{ CH_L086_W17, 6, 0 },
	{ CH_L086_W18, 5, 0 },
	{ CH_L086_W19, 6, 0 },
	{ CH_L086_W20, 5, 0 },
	{ CH_L086_W21, 6, 0 },
	{ CH_L086_W22, 6, 0 },
	{ CH_L086_W23, 6, 0 },
	{ CH_L086_W24, 6, 0 },
	{ CH_L086_W25, 6, 0 },
	{ CH_L086_W26, 6, 0 },
	{ CH_L086_W27, 6, 0 },
	{ CH_L086_W28, 8, 0 },
};
static const char *const CH_L086_CARDS[] = { "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantMariGoldMagnet", "PlantMariGoldMagnet", "PlantMariGoldMagnet", "PlantHammerLight", "PlantHammerLight", "PlantHammerLight", "PlantLilyPad" };

/* ---- [87] 宝藏吞噬者 挑战 4 | Challenge_Level_Diamond5_4 | Choose | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L087_W1[] = { { "ZombiePaper", -1, 1 }, { "ZombieShadow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W3[] = { { "ZombieFootball", -1, 1 }, { "ZombieShadow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W6[] = { { "ZombieNormalGatlingPea", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W7[] = { { "ZombieShadow", -1, 3 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W8[] = { { "ZombieShadow", -1, 3 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W9[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W11[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W12[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W13[] = { { "ZombieShieldArmor", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombiePaper", -1, 5 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W14[] = { { "ZombieFootball", -1, 10 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W15[] = { { "ZombieFootball", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombiePaper", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W16[] = { { "ZombieFootball", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombiePaper", -1, 6 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieShadow", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W17[] = { { "ZombieFootball", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieShadow", -1, 4 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W18[] = { { "ZombieFootball", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieShadow", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W19[] = { { "ZombieFootball", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombieGargantuar", -1, 2 }, { "ZombieShieldArmor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W20[] = { { "ZombieFootball", -1, 4 }, { "ZombiePaper", -1, 3 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L087_W21[] = { { "ZombieFootball", -1, 4 }, { "ZombiePaper", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieShadow", -1, 4 }, { "ZombieGargantuar", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L087_WAVES[] = {
	{ CH_L087_W1, 2, 0 },
	{ CH_L087_W2, 3, 0 },
	{ CH_L087_W3, 2, 0 },
	{ CH_L087_W4, 5, 0 },
	{ CH_L087_W5, 4, 0 },
	{ CH_L087_W6, 3, 0 },
	{ CH_L087_W7, 4, 0 },
	{ CH_L087_W8, 4, 0 },
	{ CH_L087_W9, 6, 0 },
	{ CH_L087_W9, 6, 0 },
	{ CH_L087_W11, 6, 0 },
	{ CH_L087_W12, 3, 0 },
	{ CH_L087_W13, 4, 0 },
	{ CH_L087_W14, 3, 0 },
	{ CH_L087_W15, 4, 0 },
	{ CH_L087_W16, 5, 0 },
	{ CH_L087_W17, 7, 0 },
	{ CH_L087_W18, 5, 0 },
	{ CH_L087_W19, 6, 0 },
	{ CH_L087_W20, 7, 0 },
	{ CH_L087_W21, 7, 0 },
};
static const char *const CH_L087_CARDS[] = { "PlantGravebusterG" };

/* ---- [88] 宝藏吞噬者 挑战 5 | Challenge_Level_Diamond5_5 | Rain | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L088_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L088_W21[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombiePogo", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieJackson", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L088_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L080_W3, 3, 0 },
	{ CH_L024_W4, 3, 0 },
	{ CH_L088_W7, 4, 0 },
	{ CH_L088_W8, 4, 0 },
	{ CH_L088_W9, 4, 0 },
	{ CH_L088_W10, 5, 0 },
	{ CH_L088_W11, 5, 0 },
	{ CH_L088_W12, 6, 0 },
	{ CH_L088_W13, 7, 0 },
	{ CH_L088_W14, 7, 0 },
	{ CH_L088_W15, 8, 0 },
	{ CH_L088_W16, 8, 0 },
	{ CH_L088_W17, 8, 0 },
	{ CH_L088_W18, 8, 0 },
	{ CH_L088_W19, 8, 0 },
	{ CH_L088_W20, 8, 0 },
	{ CH_L088_W21, 8, 0 },
};

/* ---- [89] 宝藏吞噬者 挑战 6 | Challenge_Level_Diamond5_6 | Preset | FrontlawnNightBig | 24 波 ---- */
static const TowerDefenseLevelWaveConfig CH_L089_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
};
static const char *const CH_L089_CARDS[] = { "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG", "PlantGravebusterG" };

/* ---- [90] 消消乐糖果 挑战 1 | Challenge_Level_Diamond6_1 | Preset | TreasureIslandFrontLawn | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L090_W2[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W3[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W4[] = { { "ZombieFootball", -1, 2 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W5[] = { { "ZombieDigger", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W6[] = { { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W7[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W8[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W9[] = { { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W10[] = { { "ZombieDigger", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W11[] = { { "ZombieFootball", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieDiamond", -1, 2 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W12[] = { { "ZombieAxe", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W13[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieFootball", -1, 3 }, { "ZombieDigger", -1, 2 }, { "ZombieFatGold", -1, 1 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L090_W14[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieDiamond", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieFatGold", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L090_WAVES[] = {
	{ CH_L012_W1, 1, 0 },
	{ CH_L090_W2, 2, 0 },
	{ CH_L090_W3, 2, 0 },
	{ CH_L090_W4, 3, 0 },
	{ CH_L090_W5, 3, 0 },
	{ CH_L090_W6, 2, 0 },
	{ CH_L090_W7, 3, 0 },
	{ CH_L090_W8, 3, 0 },
	{ CH_L090_W9, 3, 0 },
	{ CH_L090_W10, 3, 0 },
	{ CH_L090_W11, 4, 0 },
	{ CH_L090_W12, 3, 0 },
	{ CH_L090_W13, 5, 0 },
	{ CH_L090_W14, 6, 0 },
};
static const char *const CH_L090_CARDS[] = { "PlantPinata", "PlantPinata", "PlantPinata", "PlantSunShroom", "PlantReCactus", "PlantSunMine", "PlantMagnetMine", "PlantPlanternSix", "PlantSnowBlover", "PlantWallnutHole", "PlantWallnutABC_A" };

/* ---- [91] 消消乐糖果 挑战 2 | Challenge_Level_Diamond6_2 | Choose | TreasureIslandBackyard | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L091_W2[] = { { "ZombieNormal", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDuck", -1, 1 }, { "ZombieDolphinrider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W7[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDolphinrider", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W9[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieJackbox", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieJackbox", -1, 3 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieDolphinrider", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieDolphinrider", -1, 2 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 4 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W17[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombieJackbox", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieJackbox", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W20[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W22[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W24[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombiePogo", -1, 4 }, { "ZombieJackbox", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W25[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieJackbox", -1, 3 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombieDolphinrider", -1, 3 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDuck", -1, 3 }, { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L091_W28[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDuck", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieJackbox", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L091_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L091_W2, 2, 0 },
	{ CH_L025_W3, 2, 0 },
	{ CH_L027_W3, 3, 0 },
	{ CH_L091_W5, 3, 0 },
	{ CH_L091_W6, 4, 0 },
	{ CH_L091_W7, 3, 0 },
	{ CH_L091_W8, 4, 0 },
	{ CH_L091_W9, 4, 0 },
	{ CH_L091_W10, 4, 0 },
	{ CH_L091_W11, 5, 0 },
	{ CH_L091_W12, 4, 0 },
	{ CH_L091_W13, 5, 0 },
	{ CH_L091_W14, 5, 0 },
	{ CH_L091_W15, 5, 0 },
	{ CH_L091_W16, 4, 0 },
	{ CH_L091_W17, 5, 0 },
	{ CH_L091_W18, 5, 0 },
	{ CH_L091_W15, 5, 0 },
	{ CH_L091_W20, 5, 0 },
	{ CH_L091_W21, 5, 0 },
	{ CH_L091_W22, 5, 0 },
	{ CH_L091_W22, 5, 0 },
	{ CH_L091_W24, 5, 0 },
	{ CH_L091_W25, 5, 0 },
	{ CH_L091_W26, 5, 0 },
	{ CH_L091_W27, 5, 0 },
	{ CH_L091_W28, 6, 0 },
};
static const char *const CH_L091_CARDS[] = { "PlantPinata" };

/* ---- [92] 消消乐糖果 挑战 3 | Challenge_Level_Diamond6_3 | Choose | TreasureIslandFrontLawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L092_W2[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W3[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W4[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W5[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W6[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W7[] = { { "ZombieNormalThreePeater", -1, 5 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W8[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W9[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W10[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieDiamond", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W11[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieBungi", -1, 2 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W12[] = { { "ZombieNormalThreePeater", -1, 4 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieShieldArmor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W13[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieDiamond", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W14[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W15[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W16[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieBungi", -1, 1 }, { "ZombieShieldArmor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W17[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 1 }, { "ZombieDiamond", -1, 3 }, { "ZombieBungi", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W18[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieShieldArmor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W19[] = { { "ZombieNormalThreePeater", -1, 4 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 3 }, { "ZombieDiamond", -1, 3 }, { "ZombieShieldArmor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W20[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieYetiDigger", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombieBungi", -1, 1 }, { "ZombieShieldArmor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L092_W21[] = { { "ZombieNormalThreePeater", -1, 4 }, { "ZombieNormalStarfruit", -1, 4 }, { "ZombieYetiDigger", -1, 4 }, { "ZombieDiamond", -1, 5 }, { "ZombieBungi", -1, 2 }, { "ZombieShieldArmor", -1, 5 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L092_WAVES[] = {
	{ CH_L038_W3, 1, 0 },
	{ CH_L092_W2, 2, 0 },
	{ CH_L092_W3, 2, 0 },
	{ CH_L092_W4, 3, 0 },
	{ CH_L092_W5, 3, 0 },
	{ CH_L092_W6, 3, 0 },
	{ CH_L092_W7, 4, 0 },
	{ CH_L092_W8, 5, 0 },
	{ CH_L092_W9, 4, 0 },
	{ CH_L092_W10, 4, 0 },
	{ CH_L092_W11, 5, 0 },
	{ CH_L092_W12, 5, 0 },
	{ CH_L092_W13, 6, 0 },
	{ CH_L092_W14, 7, 0 },
	{ CH_L092_W15, 5, 0 },
	{ CH_L092_W16, 5, 0 },
	{ CH_L092_W17, 7, 0 },
	{ CH_L092_W18, 5, 0 },
	{ CH_L092_W19, 5, 0 },
	{ CH_L092_W20, 6, 0 },
	{ CH_L092_W21, 7, 0 },
};

/* ---- [93] 消消乐糖果 挑战 4 | Challenge_Level_Diamond6_4 | Preset | FrontlawnNight | 40 波 ---- */
static const TowerDefenseLevelWaveConfig CH_L093_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
};
static const char *const CH_L093_CARDS[] = { "PlantPinata", "PlantPinata", "PlantPinata", "PlantPinata", "PlantPuffShroom", "PlantPuffPot", "PlantJalaSunShroom", "PlantCatPot", "PlantPumpkinSun", "PlantFeverStar", "PlantGargantuarShroom", "PlantWallnutSquash" };

/* ---- [94] 消消乐糖果 挑战 5 | Challenge_Level_Diamond6_5 | Choose | FrontlawnThreePart | 24 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L094_W1[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W3[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W4[] = { { "ZombiePolestriker", -1, 1 }, { "ZombiePogoJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W5[] = { { "ZombieDolphinrider", -1, 3 }, { "ZombieFootballBlack", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W6[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombiePolevaulter", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W7[] = { { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W8[] = { { "ZombieBalloonColourSpecialHelmet", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieDolphinrider", -1, 3 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W9[] = { { "ZombiePolestriker", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieDolphinrider", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W10[] = { { "ZombieFootballGargantuar", -1, 2 }, { "ZombiePolevaulter", -1, 5 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W11[] = { { "ZombiePolestriker", -1, 4 }, { "ZombieDolphinrider", -1, 6 }, { "ZombieBalloonColourSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W12[] = { { "ZombieFootballGargantuar", -1, 3 }, { "ZombieFootballBlack", -1, 4 }, { "ZombiePolevaulter", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W13[] = { { "ZombiePolestriker", -1, 4 }, { "ZombieDolphinrider", -1, 6 }, { "ZombiePogoJackson", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W14[] = { { "ZombieBalloonColourSpecialHelmet", -1, 1 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieFootballBlack", -1, 4 }, { "ZombiePolevaulter", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W15[] = { { "ZombiePolestriker", -1, 4 }, { "ZombieDolphinrider", -1, 6 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W16[] = { { "ZombieBalloonColourSpecialHelmet", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombiePogoJackson", -1, 3 }, { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieDolphinrider", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W17[] = { { "ZombiePolevaulter", -1, 8 }, { "ZombieBalloonColourSpecialHelmet", -1, 1 }, { "ZombieDolphinrider", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W18[] = { { "ZombieFootballGargantuar", -1, 2 }, { "ZombiePogoJackson", -1, 4 }, { "ZombieDolphinrider", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W19[] = { { "ZombiePolestriker", -1, 5 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieDolphinrider", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W20[] = { { "ZombiePolevaulter", -1, 7 }, { "ZombiePogoJackson", -1, 4 }, { "ZombieFootballBlack", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W21[] = { { "ZombieBalloonColourSpecialHelmet", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombiePolestriker", -1, 6 }, { "ZombieDolphinrider", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W22[] = { { "ZombieFootballBlack", -1, 4 }, { "ZombiePolevaulter", -1, 8 }, { "ZombieDolphinrider", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W23[] = { { "ZombieFootballGargantuar", -1, 2 }, { "ZombiePolestriker", -1, 6 }, { "ZombieDolphinrider", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L094_W24[] = { { "ZombieBalloonColourSpecialHelmet", -1, 5 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombiePolevaulter", -1, 8 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieDolphinrider", -1, 10 }, { "ZombiePogoJackson", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L094_WAVES[] = {
	{ CH_L094_W1, 2, 0 },
	{ CH_L049_W4, 1, 0 },
	{ CH_L094_W3, 3, 0 },
	{ CH_L094_W4, 2, 0 },
	{ CH_L094_W5, 3, 0 },
	{ CH_L094_W6, 2, 0 },
	{ CH_L094_W7, 3, 0 },
	{ CH_L094_W8, 4, 0 },
	{ CH_L094_W9, 3, 0 },
	{ CH_L094_W10, 3, 0 },
	{ CH_L094_W11, 3, 0 },
	{ CH_L094_W12, 3, 0 },
	{ CH_L094_W13, 3, 0 },
	{ CH_L094_W14, 4, 0 },
	{ CH_L094_W15, 4, 0 },
	{ CH_L094_W16, 6, 0 },
	{ CH_L094_W17, 3, 0 },
	{ CH_L094_W18, 3, 0 },
	{ CH_L094_W19, 3, 0 },
	{ CH_L094_W20, 3, 0 },
	{ CH_L094_W21, 4, 0 },
	{ CH_L094_W22, 3, 0 },
	{ CH_L094_W23, 3, 0 },
	{ CH_L094_W24, 6, 0 },
};

/* ---- [95] 消消乐糖果 挑战 6 | Challenge_Level_Diamond6_6 | Choose | RoofNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L095_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W14[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W16[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W17[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W18[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W20[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W21[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W22[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W23[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W24[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W25[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W26[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W27[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L095_W28[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombieCatapult", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L095_WAVES[] = {
	{ CH_L003_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L024_W1, 2, 0 },
	{ CH_L095_W4, 3, 0 },
	{ CH_L095_W5, 3, 0 },
	{ CH_L070_W2, 3, 0 },
	{ CH_L095_W7, 5, 0 },
	{ CH_L095_W8, 5, 0 },
	{ CH_L095_W9, 5, 0 },
	{ CH_L095_W10, 6, 0 },
	{ CH_L095_W11, 6, 0 },
	{ CH_L095_W12, 5, 0 },
	{ CH_L095_W13, 6, 0 },
	{ CH_L095_W14, 8, 0 },
	{ CH_L095_W15, 7, 0 },
	{ CH_L095_W16, 8, 0 },
	{ CH_L095_W17, 8, 0 },
	{ CH_L095_W18, 8, 0 },
	{ CH_L095_W19, 7, 0 },
	{ CH_L095_W20, 9, 0 },
	{ CH_L095_W21, 9, 0 },
	{ CH_L095_W22, 7, 0 },
	{ CH_L095_W23, 9, 0 },
	{ CH_L095_W24, 6, 0 },
	{ CH_L095_W25, 7, 0 },
	{ CH_L095_W26, 8, 0 },
	{ CH_L095_W27, 9, 0 },
	{ CH_L095_W28, 9, 0 },
};

/* ---- [96] 全息卡牌投影 挑战 1 | Challenge_Level_Diamond7_1 | Preset | Frontlawn | 16 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L096_W4[] = { { "ZombieSleeper", -1, 1 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W5[] = { { "ZombieNormalMelonpult", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W6[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W7[] = { { "ZombieSleeper", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 6 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W9[] = { { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W10[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W11[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W12[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W13[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 6 }, { "ZombieNormalMelonpult", -1, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W14[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W15[] = { { "ZombieSleeper", -1, 2 }, { "ZombieNormalMelonpult", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L096_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L096_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L005_W5, 2, 0 },
	{ CH_L069_W1, 2, 0 },
	{ CH_L096_W4, 4, 0 },
	{ CH_L096_W5, 3, 0 },
	{ CH_L096_W6, 2, 0 },
	{ CH_L096_W7, 4, 0 },
	{ CH_L096_W8, 3, 0 },
	{ CH_L096_W9, 3, 0 },
	{ CH_L096_W10, 3, 0 },
	{ CH_L096_W11, 4, 0 },
	{ CH_L096_W12, 3, 0 },
	{ CH_L096_W13, 4, 0 },
	{ CH_L096_W14, 4, 0 },
	{ CH_L096_W15, 4, 0 },
	{ CH_L096_W16, 5, 0 },
};
static const char *const CH_L096_CARDS[] = { "PlantCardless", "PlantSunFlower", "PlantWallnut", "PlantPotatoMine", "PlantSquash", "PlantPeaPot", "PlantPlanternSix", "PlantPotGarlic", "PlantPotSpike", "PlantWallnutSquash" };

/* ---- [97] 全息卡牌投影 挑战 2 | Challenge_Level_Diamond7_2 | Choose | FrontlawnBig | 24 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L097_W2[] = { { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W3[] = { { "ZombiePolestriker", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W4[] = { { "ZombieZamboni", -1, 1 }, { "ZombiePogoball", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W5[] = { { "ZombieSwanRider", -1, 1 }, { "ZombiePogoball", -1, 1 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W6[] = { { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W7[] = { { "ZombieSwanRider", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W8[] = { { "ZombieZamboni", -1, 1 }, { "ZombiePogoball", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W9[] = { { "ZombiePolevaulter", -1, 5 }, { "ZombieFootball", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W10[] = { { "ZombieFootball", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W11[] = { { "ZombieZamboni", -1, 2 }, { "ZombiePolevaulter", -1, 5 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W12[] = { { "ZombiePolevaulter", -1, 6 }, { "ZombieFootball", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W13[] = { { "ZombiePolevaulter", -1, 6 }, { "ZombieSwanRider", -1, 1 }, { "ZombiePogoball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W14[] = { { "ZombieZamboni", -1, 2 }, { "ZombiePolevaulter", -1, 7 }, { "ZombieFootball", -1, 4 }, { "ZombiePolestriker", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W15[] = { { "ZombiePolestriker", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W16[] = { { "ZombieZamboni", -1, 3 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W17[] = { { "ZombieFootball", -1, 5 }, { "ZombieSwanRider", -1, 1 }, { "ZombiePogoball", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W18[] = { { "ZombieZamboni", -1, 2 }, { "ZombiePolevaulter", -1, 7 }, { "ZombieFootball", -1, 4 }, { "ZombiePolestriker", -1, 3 }, { "ZombieFootballBlack", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W19[] = { { "ZombieZamboni", -1, 2 }, { "ZombiePolevaulter", -1, 9 }, { "ZombieFootball", -1, 6 }, { "ZombieFootballBlack", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W20[] = { { "ZombieZamboni", -1, 3 }, { "ZombiePolevaulter", -1, 10 }, { "ZombieFootball", -1, 5 }, { "ZombiePolestriker", -1, 4 }, { "ZombieSwanRider", -1, 2 }, { "ZombiePogoball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W21[] = { { "ZombieZamboni", -1, 2 }, { "ZombiePolevaulter", -1, 10 }, { "ZombieFootball", -1, 4 }, { "ZombieFootballBlack", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W22[] = { { "ZombieZamboni", -1, 2 }, { "ZombiePolevaulter", -1, 11 }, { "ZombieFootball", -1, 4 }, { "ZombiePolestriker", -1, 6 }, { "ZombiePogoball", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W23[] = { { "ZombieZamboni", -1, 1 }, { "ZombiePolevaulter", -1, 10 }, { "ZombieFootball", -1, 6 }, { "ZombiePogoball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L097_W24[] = { { "ZombieZamboni", -1, 1 }, { "ZombiePolevaulter", -1, 12 }, { "ZombieFootball", -1, 5 }, { "ZombiePolestriker", -1, 7 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieSwanRider", -1, 2 }, { "ZombiePogoball", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L097_WAVES[] = {
	{ CH_L033_W1, 1, 0 },
	{ CH_L097_W2, 2, 0 },
	{ CH_L097_W3, 2, 0 },
	{ CH_L097_W4, 3, 0 },
	{ CH_L097_W5, 3, 0 },
	{ CH_L097_W6, 5, 0 },
	{ CH_L097_W7, 3, 0 },
	{ CH_L097_W8, 4, 0 },
	{ CH_L097_W9, 4, 0 },
	{ CH_L097_W10, 3, 0 },
	{ CH_L097_W11, 3, 0 },
	{ CH_L097_W12, 4, 0 },
	{ CH_L097_W13, 3, 0 },
	{ CH_L097_W14, 4, 0 },
	{ CH_L097_W15, 3, 0 },
	{ CH_L097_W16, 3, 0 },
	{ CH_L097_W17, 3, 0 },
	{ CH_L097_W18, 5, 0 },
	{ CH_L097_W19, 4, 0 },
	{ CH_L097_W20, 6, 0 },
	{ CH_L097_W21, 4, 0 },
	{ CH_L097_W22, 5, 0 },
	{ CH_L097_W23, 4, 0 },
	{ CH_L097_W24, 7, 0 },
};
static const char *const CH_L097_CARDS[] = { "PlantCardless" };

/* ---- [98] 全息卡牌投影 挑战 3 | Challenge_Level_Diamond7_3 | Choose | FrontlawnNightBig | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L098_W1[] = { { "ZombieFootballGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W2[] = { { "ZombieNormal", -1, 7 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W3[] = { { "ZombiePaper", -1, 4 }, { "ZombieNormal", -1, 9 }, { "ZombieNormalCone", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W4[] = { { "ZombieFootballGargantuar", -1, 3 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieBalloonColourBucket", -1, 13 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W5[] = { { "ZombieNormal", -1, 14 }, { "ZombieCat", -1, 3 }, { "ZombieLadder", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W6[] = { { "ZombieNormalCone", -1, 7 }, { "ZombiePaper", -1, 7 }, { "ZombieFootballGargantuar", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W7[] = { { "ZombieFootballGargantuar", -1, 2 }, { "ZombieCat", -1, 5 }, { "ZombieLadder", -1, 7 }, { "ZombieNormal", -1, 11 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W8[] = { { "ZombieNormalCone", -1, 10 }, { "ZombiePaper", -1, 9 }, { "ZombieImphacker", -1, 4 }, { "ZombieFootballBlack", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W9[] = { { "ZombieBalloonColourBucket", -1, 15 }, { "ZombieNormal", -1, 13 }, { "ZombieCat", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W10[] = { { "ZombieFootballBlack", -1, 5 }, { "ZombieImphacker", -1, 5 }, { "ZombieNormalCone", -1, 9 }, { "ZombieFootballGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W11[] = { { "ZombieNormal", -1, 13 }, { "ZombieNormalCone", -1, 9 }, { "ZombieLadder", -1, 9 }, { "ZombieCat", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W12[] = { { "ZombiePaper", -1, 11 }, { "ZombieNormalCone", -1, 11 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W13[] = { { "ZombieBalloonColourBucket", -1, 14 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieNormal", -1, 14 }, { "ZombieCat", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W14[] = { { "ZombieImphacker", -1, 6 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieLadder", -1, 7 }, { "ZombieCat", -1, 4 }, { "ZombieNormal", -1, 9 }, { "ZombieNormalCone", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W15[] = { { "ZombieNormalCone", -1, 7 }, { "ZombieFootballBlack", -1, 7 }, { "ZombieFootballGargantuar", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W16[] = { { "ZombieNormal", -1, 14 }, { "ZombieLadder", -1, 7 }, { "ZombiePaper", -1, 11 }, { "ZombieCat", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W17[] = { { "ZombieFootballGargantuar", -1, 5 }, { "ZombieImphacker", -1, 6 }, { "ZombieNormalCone", -1, 8 }, { "ZombieNormal", -1, 13 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W18[] = { { "ZombieBalloonColourBucket", -1, 14 }, { "ZombieFootballBlack", -1, 9 }, { "ZombieNormal", -1, 15 }, { "ZombieLadder", -1, 9 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W19[] = { { "ZombieFootballGargantuar", -1, 5 }, { "ZombieNormalCone", -1, 17 }, { "ZombiePaper", -1, 13 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W20[] = { { "ZombieFootballGargantuar", -1, 5 }, { "ZombieLadder", -1, 9 }, { "ZombieFootballBlack", -1, 9 }, { "ZombieNormal", -1, 20 } };
static const TowerDefenseLevelSpawnConfig CH_L098_W21[] = { { "ZombieImphacker", -1, 6 }, { "ZombieBalloonColourBucket", -1, 14 }, { "ZombieFootballGargantuar", -1, 5 }, { "ZombiePaper", -1, 13 }, { "ZombieLadder", -1, 9 }, { "ZombieFootballBlack", -1, 9 }, { "ZombieNormal", -1, 23 }, { "ZombieNormalCone", -1, 13 } };
static const TowerDefenseLevelWaveConfig CH_L098_WAVES[] = {
	{ CH_L098_W1, 1, 0 },
	{ CH_L098_W2, 2, 0 },
	{ CH_L098_W3, 3, 0 },
	{ CH_L098_W4, 3, 0 },
	{ CH_L098_W5, 3, 0 },
	{ CH_L098_W6, 3, 0 },
	{ CH_L098_W7, 4, 0 },
	{ CH_L098_W8, 4, 0 },
	{ CH_L098_W9, 3, 0 },
	{ CH_L098_W10, 4, 0 },
	{ CH_L098_W11, 4, 0 },
	{ CH_L098_W12, 4, 0 },
	{ CH_L098_W13, 4, 0 },
	{ CH_L098_W14, 6, 0 },
	{ CH_L098_W15, 3, 0 },
	{ CH_L098_W16, 4, 0 },
	{ CH_L098_W17, 4, 0 },
	{ CH_L098_W18, 4, 0 },
	{ CH_L098_W19, 3, 0 },
	{ CH_L098_W20, 4, 0 },
	{ CH_L098_W21, 8, 0 },
};

/* ---- [99] 全息卡牌投影 挑战 4 | Challenge_Level_Diamond7_4 | Choose | FrontlawnNightThreePart | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L099_W1[] = { { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W2[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W3[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W4[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W5[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieCatapow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W6[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W7[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieCatapow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W8[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W9[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieCatapow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W10[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W11[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieCatapow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W12[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W13[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieCatapow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W14[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJacksonXBlackHelmet", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieCatapow", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W15[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W16[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieJacksonXBlackHelmet", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieCatapow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W17[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W18[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieJacksonXBlackHelmet", -1, 3 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieCatapow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W19[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieJacksonXBlackHelmet", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieCatapow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W20[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieDuckRider", -1, 3 }, { "ZombieGargantuarZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L099_W21[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieJacksonXBlackHelmet", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieDuckRider", -1, 3 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieCatapow", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L099_WAVES[] = {
	{ CH_L099_W1, 1, 0 },
	{ CH_L099_W2, 2, 0 },
	{ CH_L099_W3, 2, 0 },
	{ CH_L099_W4, 3, 0 },
	{ CH_L099_W5, 3, 0 },
	{ CH_L099_W6, 4, 0 },
	{ CH_L099_W7, 5, 0 },
	{ CH_L099_W8, 4, 0 },
	{ CH_L099_W9, 5, 0 },
	{ CH_L099_W10, 5, 0 },
	{ CH_L099_W11, 6, 0 },
	{ CH_L099_W12, 4, 0 },
	{ CH_L099_W13, 7, 0 },
	{ CH_L099_W14, 7, 0 },
	{ CH_L099_W15, 6, 0 },
	{ CH_L099_W16, 5, 0 },
	{ CH_L099_W17, 5, 0 },
	{ CH_L099_W18, 6, 0 },
	{ CH_L099_W19, 7, 0 },
	{ CH_L099_W20, 6, 0 },
	{ CH_L099_W21, 7, 0 },
};

/* ---- [100] 全息卡牌投影 挑战 5 | Challenge_Level_Diamond7_5 | Choose | OutsideFrontlawnNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L100_W6[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombiePogoball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W7[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W8[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombiePogoball", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W10[] = { { "ZombieShieldArmor", -1, 2 }, { "ZombiePogoball", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W12[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombiePogoball", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W14[] = { { "ZombieShieldArmor", -1, 4 }, { "ZombiePogoball", -1, 3 }, { "ZombieDiamond", -1, 3 }, { "ZombieJackboxSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W15[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombiePogoball", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W17[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombiePogoball", -1, 4 }, { "ZombieDiamond", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W18[] = { { "ZombieShieldArmor", -1, 4 }, { "ZombiePogoball", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieJackboxSpecialHelmet", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W19[] = { { "ZombieShieldArmor", -1, 4 }, { "ZombiePogoball", -1, 4 }, { "ZombieDiamond", -1, 3 }, { "ZombieJackboxSpecialHelmet", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W20[] = { { "ZombieShieldArmor", -1, 4 }, { "ZombiePogoball", -1, 4 }, { "ZombieDiamond", -1, 4 }, { "ZombieJackboxSpecialHelmet", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W22[] = { { "ZombieShieldArmor", -1, 5 }, { "ZombiePogoball", -1, 4 }, { "ZombieDiamond", -1, 4 }, { "ZombieJackboxSpecialHelmet", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W23[] = { { "ZombieShieldArmor", -1, 5 }, { "ZombiePogoball", -1, 5 }, { "ZombieDiamond", -1, 4 }, { "ZombieJackboxSpecialHelmet", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W24[] = { { "ZombieShieldArmor", -1, 5 }, { "ZombiePogoball", -1, 5 }, { "ZombieDiamond", -1, 5 }, { "ZombieJackboxSpecialHelmet", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L100_W25[] = { { "ZombieShieldArmor", -1, 5 }, { "ZombiePogoball", -1, 5 }, { "ZombieDiamond", -1, 5 }, { "ZombieJackboxSpecialHelmet", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L100_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L099_W1, 1, 0 },
	{ CH_L100_W6, 2, 0 },
	{ CH_L100_W7, 2, 0 },
	{ CH_L100_W8, 3, 0 },
	{ CH_L100_W8, 3, 0 },
	{ CH_L100_W10, 4, 0 },
	{ CH_L100_W10, 4, 0 },
	{ CH_L100_W12, 4, 0 },
	{ CH_L100_W12, 4, 0 },
	{ CH_L100_W14, 4, 0 },
	{ CH_L100_W15, 4, 0 },
	{ CH_L100_W15, 4, 0 },
	{ CH_L100_W17, 4, 0 },
	{ CH_L100_W18, 4, 0 },
	{ CH_L100_W19, 4, 0 },
	{ CH_L100_W20, 4, 0 },
	{ CH_L100_W20, 4, 0 },
	{ CH_L100_W22, 4, 0 },
	{ CH_L100_W23, 4, 0 },
	{ CH_L100_W24, 4, 0 },
	{ CH_L100_W25, 4, 0 },
	{ CH_L100_W25, 4, 0 },
	{ CH_L100_W25, 4, 0 },
	{ CH_L100_W25, 4, 0 },
};

/* ---- [101] 全息卡牌投影 挑战 6 | Challenge_Level_Diamond7_6 | Choose | FrontlawnColdBig | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L101_W1[] = { { "ZombieFootballBlack", 4, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieNormalCone", 4, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombieNormalCone", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W2[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W3[] = { { "ZombieNormalBucket", 2, 1 }, { "ZombieNormalBucket", 3, 1 }, { "ZombieNormalCone", 1, 1 }, { "ZombieNormalCone", 5, 1 }, { "ZombieNormalCone", 6, 1 }, { "ZombieNormal", 1, 1 }, { "ZombieNormalBucket", 7, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W4[] = { { "ZombieNormalBucket", 1, 1 }, { "ZombieNormalBucket", 2, 1 }, { "ZombieNormalBucket", 6, 1 }, { "ZombieNormalBucket", 5, 1 }, { "ZombieNormalCone", 3, 1 }, { "ZombieNormalCone", 4, 1 }, { "ZombieNormalCone", 7, 1 }, { "ZombieNormal", 1, 1 }, { "ZombieNormal", 2, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W5[] = { { "ZombieNormal", 1, 1 }, { "ZombieNormal", 3, 1 }, { "ZombieNormal", 5, 1 }, { "ZombieNormalCone", 2, 1 }, { "ZombieNormalCone", 4, 1 }, { "ZombieNormalCone", 6, 1 }, { "ZombieNormalBucket", 7, 1 }, { "ZombieNormalSunflower", 7, 1 }, { "ZombieNormalSunflower", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W6[] = { { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBalloonColourBucket", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W7[] = { { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonColourBucket", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W8[] = { { "ZombieDiscoFire", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieBalloonColourBucket", -1, 6 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W9[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieBalloonColourBucket", -1, 6 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W10[] = { { "ZombieFootballBlack", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 4 }, { "ZombieBalloonColourBucket", -1, 4 }, { "ZombieYetiFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W11[] = { { "ZombieBalloonColourBucket", -1, 8 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W12[] = { { "ZombieFootballBlack", -1, 3 }, { "ZombieBalloonColourBucket", -1, 6 }, { "ZombieDiscoFire", -1, 3 }, { "ZombieNormalSunflower", -1, 7 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W13[] = { { "ZombieNormalSunflower", -1, 5 }, { "ZombieBalloonColourBucket", -1, 7 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormal", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W14[] = { { "ZombieBalloonColourBucket", -1, 10 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieNormalGatlingPea", -1, 4 }, { "ZombieDiscoFire", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalSunflower", -1, 10 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W15[] = { { "ZombieNormalSunflower", -1, 6 }, { "ZombieNormalBucket", -1, 7 }, { "ZombieNormalCone", -1, 7 }, { "ZombieBalloonColourBucket", -1, 7 }, { "ZombieYetiFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W16[] = { { "ZombieBalloonColourBucket", -1, 6 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieNormalCone", -1, 6 }, { "ZombieNormal", -1, 6 }, { "ZombieFootballBlack", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W17[] = { { "ZombieNormalSunflower", -1, 4 }, { "ZombieNormalGatlingPea", -1, 5 }, { "ZombieBalloonColour", -1, 5 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 8 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W18[] = { { "ZombieNormalBucket", -1, 7 }, { "ZombieBalloonColourBucket", -1, 8 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalGatlingPea", 7, 1 }, { "ZombieNormalGatlingPea", 6, 1 }, { "ZombieNormalGatlingPea", 5, 1 }, { "ZombieNormalGatlingPea", 4, 1 }, { "ZombieNormalGatlingPea", 3, 1 }, { "ZombieNormalGatlingPea", 2, 1 }, { "ZombieNormalGatlingPea", 1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W19[] = { { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieBalloonColourBucket", -1, 5 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieYetiFootball", -1, 4 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W20[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieBalloonColourBucket", -1, 5 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieNormalWildPea", -1, 4 }, { "ZombieNormalSunflower", -1, 5 }, { "ZombieDiscoFire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L101_W21[] = { { "ZombieDiscoFire", -1, 5 }, { "ZombieFootballBlack", -1, 7 }, { "ZombieNormalWildPea", -1, 7 }, { "ZombieYetiFootball", -1, 7 }, { "ZombieNormalSunflower", -1, 7 }, { "ZombieNormalGatlingPea", -1, 5 }, { "ZombieBalloonColourBucket", -1, 8 }, { "ZombieNormal", -1, 10 }, { "ZombieNormalCone", -1, 8 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L101_WAVES[] = {
	{ CH_L101_W1, 5, 0 },
	{ CH_L101_W2, 3, 0 },
	{ CH_L101_W3, 7, 0 },
	{ CH_L101_W4, 9, 0 },
	{ CH_L101_W5, 9, 0 },
	{ CH_L101_W6, 5, 0 },
	{ CH_L101_W7, 8, 0 },
	{ CH_L101_W8, 5, 0 },
	{ CH_L101_W9, 4, 0 },
	{ CH_L101_W10, 6, 0 },
	{ CH_L101_W11, 4, 0 },
	{ CH_L101_W12, 4, 0 },
	{ CH_L101_W13, 5, 0 },
	{ CH_L101_W14, 8, 0 },
	{ CH_L101_W15, 5, 0 },
	{ CH_L101_W16, 5, 0 },
	{ CH_L101_W17, 6, 0 },
	{ CH_L101_W18, 12, 0 },
	{ CH_L101_W19, 6, 0 },
	{ CH_L101_W20, 6, 0 },
	{ CH_L101_W21, 10, 0 },
};

/* ---- [102] 生命重塑者 挑战 1 | Challenge_Level_Diamond8_1 | Preset | Frontlawn | 8 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L102_W1[] = { { "ZombieNormal", -1, 4 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L102_W2[] = { { "ZombieNormal", -1, 3 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L102_W3[] = { { "ZombieNormal", -1, 8 }, { "ZombieFootball", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L102_W4[] = { { "ZombiePolevaulterBlackHelmet", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieImpScaredy", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L102_W5[] = { { "ZombieCatapult", -1, 2 }, { "ZombieImpScaredy", -1, 1 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L102_W6[] = { { "ZombieNormal", -1, 4 }, { "ZombieBalloonColourBlackHelmet", -1, 1 }, { "ZombieDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L102_W7[] = { { "ZombieBalloonColourBlackHelmet", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombiePolevaulterBlackHelmet", -1, 1 }, { "ZombieImpScaredy", -1, 1 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L102_W8[] = { { "ZombieNormal", -1, 6 }, { "ZombiePolevaulterBlackHelmet", -1, 2 }, { "ZombieBalloonColourBlackHelmet", -1, 1 }, { "ZombieNormalSpecialHelmet", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieDigger", -1, 2 }, { "ZombieImpScaredy", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L102_WAVES[] = {
	{ CH_L102_W1, 2, 0 },
	{ CH_L102_W2, 2, 0 },
	{ CH_L102_W3, 3, 0 },
	{ CH_L102_W4, 4, 0 },
	{ CH_L102_W5, 3, 0 },
	{ CH_L102_W6, 3, 0 },
	{ CH_L102_W7, 5, 0 },
	{ CH_L102_W8, 7, 0 },
};
static const char *const CH_L102_CARDS[] = { "PlantRelife", "PlantRelife", "PlantCoffeebean", "PlantSpringFumeShroom", "PlantCoffeeleaf", "PlantWallnutABC_A", "PlantChomperPot", "PlantSnowShroom", "PlantNutleaf", "PlantPlanternTanglekelp", "PlantPumpkinPea", "PlantPotatoCobCannon", "PlantSunBomb", "PlantFireSnowPea", "PlantPumpkinCannon", "PlantMelonpultSpike" };

/* ---- [103] 生命重塑者 挑战 2 | Challenge_Level_Diamond8_2 | Choose | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L103_W5[] = { { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W6[] = { { "ZombieNormalFirenut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W7[] = { { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalTallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W8[] = { { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFarmer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W9[] = { { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFarmer", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W10[] = { { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieFarmer", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W11[] = { { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W12[] = { { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W13[] = { { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFarmer", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W14[] = { { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFarmer", -1, 4 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W17[] = { { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFarmer", -1, 4 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieNormalTallnut", -1, 2 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W19[] = { { "ZombieNormalFirenut", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieFarmer", -1, 4 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L103_W21[] = { { "ZombieNormalFirenut", -1, 4 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieFarmer", -1, 5 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieNormalTallnut", -1, 3 }, { "ZombiePortal", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L103_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L103_W5, 1, 0 },
	{ CH_L103_W6, 1, 0 },
	{ CH_L103_W7, 3, 0 },
	{ CH_L103_W8, 3, 0 },
	{ CH_L103_W9, 5, 0 },
	{ CH_L103_W10, 4, 0 },
	{ CH_L103_W11, 6, 0 },
	{ CH_L103_W12, 6, 0 },
	{ CH_L103_W13, 6, 0 },
	{ CH_L103_W14, 6, 0 },
	{ CH_L103_W14, 6, 0 },
	{ CH_L103_W14, 6, 0 },
	{ CH_L103_W17, 6, 0 },
	{ CH_L103_W17, 6, 0 },
	{ CH_L103_W19, 6, 0 },
	{ CH_L103_W19, 6, 0 },
	{ CH_L103_W21, 6, 0 },
};
static const char *const CH_L103_CARDS[] = { "PlantRelife" };

/* ---- [104] 生命重塑者 挑战 3 | Challenge_Level_Diamond8_3 | Choose | Roof | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L104_W6[] = { { "ZombieFootball", -1, 1 }, { "ZombiePogoball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W7[] = { { "ZombieFootball", -1, 1 }, { "ZombiePogoball", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W8[] = { { "ZombieFootball", -1, 1 }, { "ZombiePogoball", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombiePogoball", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieImppult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W11[] = { { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W12[] = { { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombiePogoball", -1, 2 }, { "ZombieHypnotist", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W13[] = { { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombiePogoball", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieZambonipult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W14[] = { { "ZombieFootball", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombiePogoball", -1, 2 }, { "ZombieHypnotist", -1, 2 }, { "ZombieZambonipult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W15[] = { { "ZombieFootball", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombiePogoball", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieZambonipult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W18[] = { { "ZombieFootball", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombiePogoball", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieZambonipult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W19[] = { { "ZombieFootball", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombiePogoball", -1, 3 }, { "ZombieHypnotist", -1, 3 }, { "ZombieZambonipult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W20[] = { { "ZombieFootball", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieImppult", -1, 3 }, { "ZombiePogoball", -1, 3 }, { "ZombieHypnotist", -1, 3 }, { "ZombieZambonipult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L104_W21[] = { { "ZombieFootball", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombiePogoball", -1, 3 }, { "ZombieHypnotist", -1, 3 }, { "ZombieZambonipult", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L104_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L056_W1, 1, 0 },
	{ CH_L104_W6, 2, 0 },
	{ CH_L104_W7, 3, 0 },
	{ CH_L104_W8, 3, 0 },
	{ CH_L104_W9, 4, 0 },
	{ CH_L104_W9, 4, 0 },
	{ CH_L104_W11, 4, 0 },
	{ CH_L104_W12, 5, 0 },
	{ CH_L104_W13, 6, 0 },
	{ CH_L104_W14, 6, 0 },
	{ CH_L104_W15, 6, 0 },
	{ CH_L104_W15, 6, 0 },
	{ CH_L104_W15, 6, 0 },
	{ CH_L104_W18, 6, 0 },
	{ CH_L104_W19, 6, 0 },
	{ CH_L104_W20, 6, 0 },
	{ CH_L104_W21, 6, 0 },
};

/* ---- [105] 生命重塑者 挑战 4 | Challenge_Level_Diamond8_4 | Choose | Vampire | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L105_W1[] = { { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W4[] = { { "ZombieNormalCone", -1, 4 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W7[] = { { "ZombiePogo", -1, 1 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W8[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W9[] = { { "ZombiePogo", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W10[] = { { "ZombieAircraft", -1, 2 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W12[] = { { "ZombiePogo", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieAircraft", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W13[] = { { "ZombiePogo", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W14[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieAircraft", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W15[] = { { "ZombieSkeletuar", -1, 1 }, { "ZombieAircraft", -1, 2 }, { "ZombiePogo", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W16[] = { { "ZombieAxe", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W17[] = { { "ZombieNormal", -1, 5 }, { "ZombieSkeletuar", -1, 1 }, { "ZombieAircraft", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W18[] = { { "ZombiePogo", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W19[] = { { "ZombieAxe", -1, 2 }, { "ZombieAircraft", -1, 2 }, { "ZombieSkeletuar", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieAxe", -1, 2 }, { "ZombieAircraft", -1, 3 }, { "ZombieVampire", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L105_W21[] = { { "ZombieAircraft", -1, 3 }, { "ZombieVampire", -1, 4 }, { "ZombieSkeletuar", -1, 2 }, { "ZombiePogo", -1, 3 }, { "ZombieAxe", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L105_WAVES[] = {
	{ CH_L105_W1, 1, 0 },
	{ CH_L005_W2, 1, 0 },
	{ CH_L105_W3, 2, 0 },
	{ CH_L105_W4, 2, 0 },
	{ CH_L105_W5, 2, 0 },
	{ CH_L105_W6, 3, 0 },
	{ CH_L105_W7, 2, 0 },
	{ CH_L105_W8, 3, 0 },
	{ CH_L105_W9, 3, 0 },
	{ CH_L105_W10, 2, 0 },
	{ CH_L105_W11, 3, 0 },
	{ CH_L105_W12, 3, 0 },
	{ CH_L105_W13, 4, 0 },
	{ CH_L105_W14, 4, 0 },
	{ CH_L105_W15, 3, 0 },
	{ CH_L105_W16, 5, 0 },
	{ CH_L105_W17, 3, 0 },
	{ CH_L105_W18, 5, 0 },
	{ CH_L105_W19, 5, 0 },
	{ CH_L105_W20, 5, 0 },
	{ CH_L105_W21, 5, 0 },
};

/* ---- [106] 生命重塑者 挑战 5 | Challenge_Level_Diamond8_5 | Choose | Heaven | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L106_W1[] = { { "ZombieFootballBlack", -1, 3 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W2[] = { { "ZombieImphacker", -1, 2 }, { "ZombieAircraft", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W3[] = { { "ZombieAircraft", -1, 5 }, { "ZombieSwanRider", -1, 4 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W4[] = { { "ZombieFootballBlack", -1, 5 }, { "ZombieSwanRider", -1, 4 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W5[] = { { "ZombieAircraft", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieShieldArmor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W6[] = { { "ZombieFootballBlack", -1, 5 }, { "ZombieAircraft", -1, 5 }, { "ZombieImphacker", -1, 3 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W7[] = { { "ZombieShieldArmor", -1, 6 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieAircraft", -1, 4 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W8[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieAircraft", -1, 4 }, { "ZombieSwanRider", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W9[] = { { "ZombieShieldArmor", -1, 3 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieAircraft", -1, 4 }, { "ZombieSwanRider", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W10[] = { { "ZombieFootballBlack", -1, 4 }, { "ZombieImphacker", -1, 5 }, { "ZombieShieldArmor", -1, 4 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W11[] = { { "ZombieAircraft", -1, 4 }, { "ZombieSwanRider", -1, 5 }, { "ZombieFootballBlack", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W13[] = { { "ZombieFootballBlack", -1, 5 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W14[] = { { "ZombieSwanRider", -1, 4 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieAircraft", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W15[] = { { "ZombieFootballBlack", -1, 5 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieSwanRider", -1, 2 }, { "ZombieAircraft", -1, 4 }, { "ZombieImphacker", -1, 5 }, { "ZombieShieldArmor", -1, 4 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W16[] = { { "ZombieFootballBlack", -1, 5 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieSwanRider", -1, 2 }, { "ZombieAircraft", -1, 4 }, { "ZombieShieldArmor", -1, 6 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W17[] = { { "ZombieFootballBlack", -1, 6 }, { "ZombieGargantuarArmed", -1, 6 }, { "ZombieSwanRider", -1, 2 }, { "ZombieAircraft", -1, 6 }, { "ZombieImphacker", -1, 7 }, { "ZombieShieldArmor", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W19[] = { { "ZombieFootballBlack", -1, 5 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieSwanRider", -1, 2 }, { "ZombieAircraft", -1, 4 }, { "ZombieImphacker", -1, 5 }, { "ZombieShieldArmor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L106_W20[] = { { "ZombieFootballBlack", -1, 5 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieSwanRider", -1, 2 }, { "ZombieAircraft", -1, 4 }, { "ZombieShieldArmor", -1, 4 }, { "ZombiePogoballHelmet", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L106_WAVES[] = {
	{ CH_L106_W1, 2, 0 },
	{ CH_L106_W2, 2, 0 },
	{ CH_L106_W3, 3, 0 },
	{ CH_L106_W4, 3, 0 },
	{ CH_L106_W5, 3, 0 },
	{ CH_L106_W6, 4, 0 },
	{ CH_L106_W7, 4, 0 },
	{ CH_L106_W8, 4, 0 },
	{ CH_L106_W9, 4, 0 },
	{ CH_L106_W10, 4, 0 },
	{ CH_L106_W11, 3, 0 },
	{ CH_L106_W6, 4, 0 },
	{ CH_L106_W13, 3, 0 },
	{ CH_L106_W14, 5, 0 },
	{ CH_L106_W15, 7, 0 },
	{ CH_L106_W16, 6, 0 },
	{ CH_L106_W17, 6, 0 },
	{ CH_L106_W15, 7, 0 },
	{ CH_L106_W19, 6, 0 },
	{ CH_L106_W20, 6, 0 },
	{ CH_L106_W15, 7, 0 },
};

/* ---- [107] 生命重塑者 挑战 6 | Challenge_Level_Diamond8_6 | Choose | BackyardFull | 12 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L107_W2[] = { { "ZombieDuck", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W3[] = { { "ZombieDuckRider", -1, 2 }, { "ZombieDuck", -1, 3 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W4[] = { { "ZombieDolphiSN", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W5[] = { { "ZombieFootball", -1, 2 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W6[] = { { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieSwanRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W7[] = { { "ZombieFootball", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W8[] = { { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W9[] = { { "ZombieDuckRider", -1, 2 }, { "ZombieDolphiSN", -1, 3 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieSwanRider", -1, 2 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W10[] = { { "ZombieFootball", -1, 2 }, { "ZombieSeaDemon", -1, 3 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W11[] = { { "ZombieDuckRider", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieSwanRider", -1, 2 }, { "ZombieDuck", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L107_W12[] = { { "ZombieDuckRider", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieDolphiSN", -1, 5 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieSwanRider", -1, 2 }, { "ZombieSeaDemon", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L107_WAVES[] = {
	{ CH_L043_W1, 1, 0 },
	{ CH_L107_W2, 2, 0 },
	{ CH_L107_W3, 3, 0 },
	{ CH_L107_W4, 3, 0 },
	{ CH_L107_W5, 2, 0 },
	{ CH_L107_W6, 5, 0 },
	{ CH_L107_W7, 4, 0 },
	{ CH_L107_W8, 3, 0 },
	{ CH_L107_W9, 5, 0 },
	{ CH_L107_W10, 3, 0 },
	{ CH_L107_W11, 4, 0 },
	{ CH_L107_W12, 6, 0 },
};

/* ---- [108] 寒冰菇王 挑战 1 | Challenge_Level_Diamond9_1 | Preset | Frontlawn | 30 波 ---- */
static const TowerDefenseLevelWaveConfig CH_L108_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
};
static const char *const CH_L108_CARDS[] = { "PlantIceKing", "PlantCoffeebean", "PlantSunShroom", "PlantSunMine", "PlantMagnetMine", "PlantCherryPea", "PlantIceSquash", "PlantMagnetBomb", "PlantSunBomb", "PlantJalaCherryBomb", "PlantSnowBlover", "PlantCactusBlover", "PlantTabooDoomShroom", "PlantJalaJoker", "PlantDisguiserCherry", "PlantShootingStars" };

/* ---- [109] 寒冰菇王 挑战 2 | Challenge_Level_Diamond9_2 | Choose | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L109_W1[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W2[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W3[] = { { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W4[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W5[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W6[] = { { "ZombieFootballSpecial", -1, 2 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W7[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieFootballSpecial", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieAircraft", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W8[] = { { "ZombieImpSkeleton", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W9[] = { { "ZombieImpSkeleton", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootballSpecial", -1, 1 }, { "ZombieNormal", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W10[] = { { "ZombieImpSkeleton", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieAircraft", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W11[] = { { "ZombieImpSkeleton", -1, 3 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieAircraft", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W12[] = { { "ZombieImpSkeleton", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieAircraft", -1, 1 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W13[] = { { "ZombieImpSkeleton", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieAircraft", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W14[] = { { "ZombieAngel", -1, 2 }, { "ZombieSkeletuar", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieFootballSpecial", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W15[] = { { "ZombieAngel", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootballSpecial", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W16[] = { { "ZombieAircraft", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieAngel", -1, 2 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W17[] = { { "ZombieAircraft", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootballSpecial", -1, 1 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W18[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieFootballSpecial", -1, 1 }, { "ZombieSkeletuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W19[] = { { "ZombieSkeletuar", -1, 1 }, { "ZombieImpSkeleton", -1, 5 }, { "ZombiePolevaulter", -1, 3 }, { "ZombieFootball", -1, 1 }, { "ZombieAircraft", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W20[] = { { "ZombieSkeletuar", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieAircraft", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L109_W21[] = { { "ZombieSkeletuar", -1, 2 }, { "ZombieImpSkeleton", -1, 5 }, { "ZombieAircraft", -1, 2 }, { "ZombieAngel", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L109_WAVES[] = {
	{ CH_L109_W1, 2, 0 },
	{ CH_L109_W2, 2, 0 },
	{ CH_L109_W3, 2, 0 },
	{ CH_L109_W4, 3, 0 },
	{ CH_L109_W5, 3, 0 },
	{ CH_L109_W6, 2, 0 },
	{ CH_L109_W7, 5, 0 },
	{ CH_L109_W8, 5, 0 },
	{ CH_L109_W9, 6, 0 },
	{ CH_L109_W10, 4, 0 },
	{ CH_L109_W11, 5, 0 },
	{ CH_L109_W12, 4, 0 },
	{ CH_L109_W13, 6, 0 },
	{ CH_L109_W14, 5, 0 },
	{ CH_L109_W15, 5, 0 },
	{ CH_L109_W16, 6, 0 },
	{ CH_L109_W17, 6, 0 },
	{ CH_L109_W18, 5, 0 },
	{ CH_L109_W19, 7, 0 },
	{ CH_L109_W20, 6, 0 },
	{ CH_L109_W21, 6, 0 },
};
static const char *const CH_L109_CARDS[] = { "PlantIceKing", "PlantCoffeebean"
};

/* ---- [110] 寒冰菇王 挑战 3 | Challenge_Level_Diamond9_3 | Choose | Backyard | 9 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L110_W1[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L110_W2[] = { { "ZombiePolevaulter", -1, 1 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L110_W3[] = { { "ZombiePaper", -1, 2 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieDolphiSN", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L110_W4[] = { { "ZombieDolphiSN", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L110_W5[] = { { "ZombieDolphiSN", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieAircraft", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L110_W6[] = { { "ZombieAircraft", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSwanRider", -1, 1 }, { "ZombiePogoball", -1, 2 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L110_W7[] = { { "ZombiePaper", -1, 3 }, { "ZombieDolphiSN", -1, 3 }, { "ZombiePogoball", -1, 2 }, { "ZombieAircraft", -1, 2 }, { "ZombieSeaDemon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L110_W8[] = { { "ZombiePogoball", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieSwanRider", -1, 1 }, { "ZombiePolevaulter", -1, 1 }, { "ZombieDolphiSN", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L110_W9[] = { { "ZombiePogoball", -1, 2 }, { "ZombieDolphiSN", -1, 2 }, { "ZombieSwanRider", -1, 1 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieAircraft", -1, 1 }, { "ZombiePolevaulter", -1, 3 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L110_WAVES[] = {
	{ CH_L110_W1, 2, 0 },
	{ CH_L110_W2, 2, 0 },
	{ CH_L110_W3, 3, 0 },
	{ CH_L110_W4, 2, 0 },
	{ CH_L110_W5, 3, 0 },
	{ CH_L110_W6, 6, 0 },
	{ CH_L110_W7, 5, 0 },
	{ CH_L110_W8, 5, 0 },
	{ CH_L110_W9, 7, 0 },
};

/* ---- [111] 寒冰菇王 挑战 4 | Challenge_Level_Diamond9_4 | Choose | BackyardNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L111_W1[] = { { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W2[] = { { "ZombieSnorkle", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W3[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalFirenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W4[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W5[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W6[] = { { "ZombieDuckRider", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W7[] = { { "ZombieDuckRider", -1, 1 }, { "ZombieBed", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 1 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W8[] = { { "ZombieImppult", -1, 1 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W9[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieImppult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W10[] = { { "ZombieSnorkle", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W11[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W12[] = { { "ZombieBed", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W13[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W14[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W15[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieImppult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W16[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieImppult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W17[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W18[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W19[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L111_W20[] = { { "ZombieGargantuar", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalFirenut", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieSnorkleTanglekelp", -1, 4 }, { "ZombieDuckRider", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L111_WAVES[] = {
	{ CH_L111_W1, 1, 0 },
	{ CH_L111_W2, 2, 0 },
	{ CH_L111_W3, 3, 0 },
	{ CH_L111_W4, 4, 0 },
	{ CH_L111_W5, 4, 0 },
	{ CH_L111_W6, 4, 0 },
	{ CH_L111_W7, 5, 0 },
	{ CH_L111_W8, 5, 0 },
	{ CH_L111_W9, 3, 0 },
	{ CH_L111_W10, 4, 0 },
	{ CH_L111_W11, 4, 0 },
	{ CH_L111_W12, 3, 0 },
	{ CH_L111_W13, 5, 0 },
	{ CH_L111_W14, 5, 0 },
	{ CH_L111_W15, 5, 0 },
	{ CH_L111_W16, 5, 0 },
	{ CH_L111_W17, 5, 0 },
	{ CH_L111_W18, 6, 0 },
	{ CH_L111_W19, 6, 0 },
	{ CH_L111_W20, 9, 0 },
	{ CH_L111_W20, 9, 0 },
};

/* ---- [112] 寒冰菇王 挑战 5 | Challenge_Level_Diamond9_5 | Preset | Frontlawn | 10 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L112_W2[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L112_W3[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L112_W4[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L112_W5[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieBungiBin", -1, 2 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L112_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieBungiBin", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieBungiBin", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L112_W7[] = { { "ZombieCat", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBungiBin", -1, 3 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L112_W8[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombieCat", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieJacksonX", -1, 1 }, { "ZombieNormalCone", -1, 6 }, { "ZombieBungiBin", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L112_W9[] = { { "ZombieNormalCone", -1, 4 }, { "ZombiePolestriker", -1, 4 }, { "ZombieJacksonX", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L112_W10[] = { { "ZombieCat", -1, 3 }, { "ZombieGargantuarArmed", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieBungiBin", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L112_WAVES[] = {
	{ CH_L069_W1, 2, 0 },
	{ CH_L112_W2, 2, 0 },
	{ CH_L112_W3, 2, 0 },
	{ CH_L112_W4, 3, 0 },
	{ CH_L112_W5, 7, 0 },
	{ CH_L112_W6, 4, 0 },
	{ CH_L112_W7, 6, 0 },
	{ CH_L112_W8, 6, 0 },
	{ CH_L112_W9, 5, 0 },
	{ CH_L112_W10, 7, 0 },
};
static const char *const CH_L112_CARDS[] = { "PlantIceKing", "PlantIceKing", "PlantCoffeebean", "PlantSunFlagbean", "PlantPlanternSix", "PlantGarlicJalapeno", "PlantIceSquash", "PlantNutFlower", "PlantDoomShroom", "PlantSnowBlover", "PlantNutleaf", "PlantCaltropSnow", "PlantIcenut", "PlantSunBomb", "PlantJalaCherryBomb", "PlantWinterMelonX" };

/* ---- [113] 寒冰菇王 挑战 6 | Challenge_Level_Diamond9_6 | Choose | RoofNight | 24 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L113_W1[] = { { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W2[] = { { "ZombiePortal", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W3[] = { { "ZombieCatapow", -1, 1 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W4[] = { { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W5[] = { { "ZombieCatapow", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W6[] = { { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombiePortal", -1, 2 }, { "ZombieCatapow", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W7[] = { { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W8[] = { { "ZombieFootballGargantuar", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieCatapow", -1, 2 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W9[] = { { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePortal", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W10[] = { { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieCatapow", -1, 2 }, { "ZombieJacksonXBlackHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W11[] = { { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W12[] = { { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W13[] = { { "ZombieFootball", -1, 1 }, { "ZombieCatapow", -1, 2 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W14[] = { { "ZombieFootball", -1, 2 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W15[] = { { "ZombieCatapow", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W16[] = { { "ZombieFootball", -1, 1 }, { "ZombieCatapow", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W17[] = { { "ZombieCatapow", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W18[] = { { "ZombieFootball", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W19[] = { { "ZombieCatapow", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W20[] = { { "ZombieFootball", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W21[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombiePortal", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W22[] = { { "ZombieCatapow", -1, 2 }, { "ZombiePortal", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W23[] = { { "ZombieFootball", -1, 1 }, { "ZombieJacksonXBlackHelmet", -1, 1 }, { "ZombieShieldArmor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L113_W24[] = { { "ZombieFootball", -1, 2 }, { "ZombieCatapow", -1, 2 }, { "ZombieShieldArmor", -1, 1 }, { "ZombiePortal", -1, 1 }, { "ZombieFootballGargantuar", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L113_WAVES[] = {
	{ CH_L113_W1, 1, 0 },
	{ CH_L113_W2, 2, 0 },
	{ CH_L113_W3, 2, 0 },
	{ CH_L113_W4, 1, 0 },
	{ CH_L113_W5, 2, 0 },
	{ CH_L113_W6, 3, 0 },
	{ CH_L113_W7, 3, 0 },
	{ CH_L113_W8, 4, 0 },
	{ CH_L113_W9, 5, 0 },
	{ CH_L113_W10, 3, 0 },
	{ CH_L113_W11, 2, 0 },
	{ CH_L113_W12, 4, 0 },
	{ CH_L113_W13, 3, 0 },
	{ CH_L113_W14, 4, 0 },
	{ CH_L113_W15, 3, 0 },
	{ CH_L113_W16, 4, 0 },
	{ CH_L113_W17, 3, 0 },
	{ CH_L113_W18, 3, 0 },
	{ CH_L113_W19, 3, 0 },
	{ CH_L113_W20, 4, 0 },
	{ CH_L113_W21, 3, 0 },
	{ CH_L113_W22, 3, 0 },
	{ CH_L113_W23, 3, 0 },
	{ CH_L113_W24, 6, 0 },
};

/* ---- [114] 护盾咖啡豆 挑战 1 | Challenge_Level_Diamond10_1 | Preset | FrontlawnEmpty | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L114_W3[] = { { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W4[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W7[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W9[] = { { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W10[] = { { "ZombieImpScaredy", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W11[] = { { "ZombieImpScaredy", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W12[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W13[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieImpScaredy", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L114_W14[] = { { "ZombieImpScaredy", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L114_WAVES[] = {
	{ CH_L036_W1, 1, 0 },
	{ CH_L022_W1, 1, 0 },
	{ CH_L114_W3, 1, 0 },
	{ CH_L114_W4, 2, 0 },
	{ CH_L103_W5, 1, 0 },
	{ CH_L021_W4, 2, 0 },
	{ CH_L114_W7, 3, 0 },
	{ CH_L114_W8, 2, 0 },
	{ CH_L114_W9, 3, 0 },
	{ CH_L114_W10, 3, 0 },
	{ CH_L114_W11, 4, 0 },
	{ CH_L114_W12, 2, 0 },
	{ CH_L114_W13, 3, 0 },
	{ CH_L114_W14, 5, 0 },
};
static const char *const CH_L114_CARDS[] = { "PlantCoffeeSheild", "PlantCoffeeSheild", "PlantCoffeebean", "PlantSunShroom", "PlantPeaPot", "PlantPeaPot", "PlantPeaPot", "PlantWallnutSquash", "PlantSnowwood", "PlantPeaShooter", "PlantReCactus", "PlantPotSpike", "PlantSquash", "PlantCherryBomb", "PlantIceShroom", "PlantDoomShroom" };

/* ---- [115] 护盾咖啡豆 挑战 2 | Challenge_Level_Diamond10_2 | Choose | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L115_W1[] = { { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W2[] = { { "ZombieNormalWinterMelon", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W3[] = { { "ZombieNormalWinterMelon", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W4[] = { { "ZombieNormalWinterMelon", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W5[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W6[] = { { "ZombieNormalWinterMelon", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W7[] = { { "ZombieNormalWinterMelon", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalGatlingPea", -1, 1 }, { "ZombieCat", -1, 1 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W8[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieGardener", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalWinterMelon", -1, 3 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieBungiBin", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W10[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieFootballFumeShroom", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W11[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGardener", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W12[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGardener", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W13[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W14[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGardener", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W15[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 5 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W16[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 5 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W17[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 5 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W18[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 5 }, { "ZombieBungiBin", -1, 1 }, { "ZombiePolestriker", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W19[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieGardener", -1, 2 }, { "ZombieGargantuar", -1, 2 }, { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W20[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombiePolestriker", -1, 2 }, { "ZombieNormalGatlingPea", -1, 2 }, { "ZombieNormalWinterMelon", -1, 2 }, { "ZombieBungiBin", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGardener", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombieImp", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L115_W21[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieCat", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieNormalGatlingPea", -1, 3 }, { "ZombieNormalWinterMelon", -1, 3 }, { "ZombieBungiBin", -1, 3 }, { "ZombiePolestriker", -1, 3 }, { "ZombieGardener", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieImp", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L115_WAVES[] = {
	{ CH_L115_W1, 2, 0 },
	{ CH_L115_W2, 2, 0 },
	{ CH_L115_W3, 3, 0 },
	{ CH_L115_W4, 4, 0 },
	{ CH_L115_W5, 3, 0 },
	{ CH_L115_W6, 5, 0 },
	{ CH_L115_W7, 7, 0 },
	{ CH_L115_W8, 5, 0 },
	{ CH_L115_W9, 5, 0 },
	{ CH_L115_W10, 5, 0 },
	{ CH_L115_W11, 9, 0 },
	{ CH_L115_W12, 8, 0 },
	{ CH_L115_W13, 10, 0 },
	{ CH_L115_W14, 9, 0 },
	{ CH_L115_W15, 9, 0 },
	{ CH_L115_W16, 10, 0 },
	{ CH_L115_W17, 10, 0 },
	{ CH_L115_W18, 10, 0 },
	{ CH_L115_W19, 10, 0 },
	{ CH_L115_W20, 10, 0 },
	{ CH_L115_W21, 10, 0 },
};
static const char *const CH_L115_CARDS[] = { "PlantCoffeeSheild" };

/* ---- [116] 护盾咖啡豆 挑战 3 | Challenge_Level_Diamond10_3 | Choose | FrontlawnThreePart | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L116_W1[] = { { "ZombieNormalCornpult", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W3[] = { { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W4[] = { { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSpecialHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W5[] = { { "ZombieNormalCornpult", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W6[] = { { "ZombieNormalCornpult", -1, 1 }, { "ZombieNormalSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W7[] = { { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSpecialHelmet", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W8[] = { { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W9[] = { { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W10[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W11[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 2 }, { "ZombieChess", -1, 1 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W12[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalSpecialHelmet", -1, 2 }, { "ZombieImpSnail", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W13[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalSpecialHelmet", -1, 2 }, { "ZombieImpSnail", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W14[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W15[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalSquash", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 2 }, { "ZombieImpSnail", -1, 2 }, { "ZombieDuckRider", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W16[] = { { "ZombieNormalCornpult", -1, 4 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalSpecialHelmet", -1, 3 }, { "ZombieDolphinriderHelmet", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W17[] = { { "ZombieNormalCornpult", -1, 2 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDolphinriderHelmet", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W18[] = { { "ZombieNormalCornpult", -1, 1 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombieNormalSpecialHelmet", -1, 1 }, { "ZombieImpSnail", -1, 1 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDolphinriderHelmet", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W19[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalSquash", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieNormalSpecialHelmet", -1, 2 }, { "ZombieDuckRider", -1, 1 }, { "ZombieDolphinriderHelmet", -1, 2 }, { "ZombieChess", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W20[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 2 }, { "ZombieImpSnail", -1, 1 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDolphinriderHelmet", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L116_W21[] = { { "ZombieNormalCornpult", -1, 3 }, { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalSpecialHelmet", -1, 3 }, { "ZombieImpSnail", -1, 2 }, { "ZombieDuckRider", -1, 2 }, { "ZombieDolphinriderHelmet", -1, 2 }, { "ZombieChess", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L116_WAVES[] = {
	{ CH_L116_W1, 2, 0 },
	{ CH_L116_W1, 2, 0 },
	{ CH_L116_W3, 2, 0 },
	{ CH_L116_W4, 3, 0 },
	{ CH_L116_W5, 3, 0 },
	{ CH_L116_W6, 2, 0 },
	{ CH_L116_W7, 4, 0 },
	{ CH_L116_W8, 4, 0 },
	{ CH_L116_W9, 4, 0 },
	{ CH_L116_W10, 4, 0 },
	{ CH_L116_W11, 6, 0 },
	{ CH_L116_W12, 5, 0 },
	{ CH_L116_W13, 4, 0 },
	{ CH_L116_W14, 6, 0 },
	{ CH_L116_W15, 6, 0 },
	{ CH_L116_W16, 6, 0 },
	{ CH_L116_W17, 8, 0 },
	{ CH_L116_W18, 8, 0 },
	{ CH_L116_W19, 7, 0 },
	{ CH_L116_W20, 8, 0 },
	{ CH_L116_W21, 8, 0 },
};

/* ---- [117] 护盾咖啡豆 挑战 4 | Challenge_Level_Diamond10_4 | Conveyor | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L117_W3[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W4[] = { { "ZombieAxe", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W5[] = { { "ZombieNormal", -1, 6 }, { "ZombieAxe", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W7[] = { { "ZombieAxe", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W8[] = { { "ZombieFootball", -1, 2 }, { "ZombieAxe", -1, 1 }, { "ZombieHypno", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieAxe", -1, 2 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W10[] = { { "ZombieNormal", -1, 6 }, { "ZombieFootball", -1, 3 }, { "ZombieAxe", -1, 1 }, { "ZombieHypno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W11[] = { { "ZombieHypno", -1, 1 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieAxe", -1, 1 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W12[] = { { "ZombieAxe", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieHypno", -1, 1 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W13[] = { { "ZombieHypno", -1, 1 }, { "ZombieAxe", -1, 3 }, { "ZombieShieldArmor", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W14[] = { { "ZombieAxe", -1, 4 }, { "ZombieHypno", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W15[] = { { "ZombieHypno", -1, 3 }, { "ZombieAxe", -1, 4 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W16[] = { { "ZombieFootball", -1, 4 }, { "ZombieAxe", -1, 3 }, { "ZombieHypno", -1, 2 }, { "ZombieZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W17[] = { { "ZombieHypno", -1, 2 }, { "ZombieAxe", -1, 2 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W18[] = { { "ZombieAxe", -1, 2 }, { "ZombieHypno", -1, 4 }, { "ZombieNormal", -1, 3 }, { "ZombieZamboni", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W19[] = { { "ZombieHypno", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieZamboni", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W20[] = { { "ZombieHypno", -1, 4 }, { "ZombieAxe", -1, 5 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L117_W21[] = { { "ZombieHypno", -1, 6 }, { "ZombieAxe", -1, 6 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieZamboni", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L117_WAVES[] = {
	{ CH_L024_W1, 2, 0 },
	{ CH_L003_W3, 2, 0 },
	{ CH_L117_W3, 2, 0 },
	{ CH_L117_W4, 3, 0 },
	{ CH_L117_W5, 4, 0 },
	{ CH_L117_W6, 4, 0 },
	{ CH_L117_W7, 6, 0 },
	{ CH_L117_W8, 5, 0 },
	{ CH_L117_W9, 4, 0 },
	{ CH_L117_W10, 4, 0 },
	{ CH_L117_W11, 5, 0 },
	{ CH_L117_W12, 4, 0 },
	{ CH_L117_W13, 5, 0 },
	{ CH_L117_W14, 5, 0 },
	{ CH_L117_W15, 4, 0 },
	{ CH_L117_W16, 4, 0 },
	{ CH_L117_W17, 6, 0 },
	{ CH_L117_W18, 5, 0 },
	{ CH_L117_W19, 4, 0 },
	{ CH_L117_W20, 6, 0 },
	{ CH_L117_W21, 7, 0 },
};

/* ---- [118] 护盾咖啡豆 挑战 5 | Challenge_Level_Diamond10_5 | Choose | RoofNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L118_W1[] = { { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W2[] = { { "ZombieImpPuffShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W3[] = { { "ZombieImpPuffShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W4[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W5[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W6[] = { { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W7[] = { { "ZombieCatapult", -1, 1 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W8[] = { { "ZombieBungi", -1, 1 }, { "ZombieImphacker", -1, 1 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W9[] = { { "ZombieBungi", -1, 1 }, { "ZombieImppult", -1, 1 }, { "ZombieCatapult", -1, 1 }, { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpPuffShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W10[] = { { "ZombieBungi", -1, 1 }, { "ZombieImppult", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W11[] = { { "ZombieBungi", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieImppult", -1, 2 }, { "ZombieImphacker", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W12[] = { { "ZombieBungi", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieImphacker", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W13[] = { { "ZombieBungi", -1, 2 }, { "ZombieHypnotist", -1, 1 }, { "ZombieCatapult", -1, 2 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieImpSunShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W14[] = { { "ZombieBungi", -1, 1 }, { "ZombieHypnotist", -1, 2 }, { "ZombieCatapult", -1, 2 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieImpSunShroom", -1, 1 }, { "ZombieImpPuffShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W15[] = { { "ZombieBungi", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieImpPuffShroom", -1, 1 }, { "ZombieImpSunShroom", -1, 1 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W16[] = { { "ZombieBungi", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W17[] = { { "ZombieBungi", -1, 2 }, { "ZombieHypnotist", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieFootballGargantuar", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W18[] = { { "ZombieBungi", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W19[] = { { "ZombieBungi", -1, 2 }, { "ZombieHypnotist", -1, 2 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieImphacker", -1, 1 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 1 }, { "ZombieCatapult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W20[] = { { "ZombieBungi", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieImphacker", -1, 2 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L118_W21[] = { { "ZombieBungi", -1, 3 }, { "ZombieHypnotist", -1, 2 }, { "ZombieImphacker", -1, 1 }, { "ZombieImpPuffShroom", -1, 2 }, { "ZombieImpSunShroom", -1, 2 }, { "ZombieFootballGargantuar", -1, 3 }, { "ZombieCatapult", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L118_WAVES[] = {
	{ CH_L118_W1, 1, 0 },
	{ CH_L118_W2, 1, 0 },
	{ CH_L118_W3, 1, 0 },
	{ CH_L118_W4, 2, 0 },
	{ CH_L118_W5, 2, 0 },
	{ CH_L118_W6, 3, 0 },
	{ CH_L118_W7, 3, 0 },
	{ CH_L118_W8, 3, 0 },
	{ CH_L118_W9, 5, 0 },
	{ CH_L118_W10, 4, 0 },
	{ CH_L118_W11, 5, 0 },
	{ CH_L118_W12, 5, 0 },
	{ CH_L118_W13, 6, 0 },
	{ CH_L118_W14, 7, 0 },
	{ CH_L118_W15, 6, 0 },
	{ CH_L118_W16, 6, 0 },
	{ CH_L118_W17, 7, 0 },
	{ CH_L118_W18, 7, 0 },
	{ CH_L118_W19, 7, 0 },
	{ CH_L118_W20, 5, 0 },
	{ CH_L118_W21, 7, 0 },
};

/* ---- [119] 护盾咖啡豆 挑战 6 | Challenge_Level_Diamond10_6 | Choose | Vampire | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L119_W1[] = { { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W3[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W4[] = { { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W5[] = { { "ZombieDiscopaper", -1, 1 }, { "ZombieNormalWallnutABC", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W6[] = { { "ZombieVampire", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W7[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W8[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W9[] = { { "ZombieNormalWallnutABC", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W10[] = { { "ZombieVampire", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W11[] = { { "ZombieHypnotist", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W12[] = { { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieVampire", -1, 1 }, { "ZombieNormalDoomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W13[] = { { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieDiscopaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W14[] = { { "ZombieGargantuarDigger", -1, 1 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieVampire", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieBalloonpult", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W15[] = { { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W16[] = { { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombieGargantuarDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W17[] = { { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W18[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W19[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W20[] = { { "ZombieHypnotist", -1, 2 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W21[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieGargantuarDigger", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W22[] = { { "ZombieBalloonpult", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W23[] = { { "ZombieHypnotist", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W26[] = { { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L119_W28[] = { { "ZombieHypnotist", -1, 2 }, { "ZombieNormalDoomShroom", -1, 1 }, { "ZombieBalloonpult", -1, 1 }, { "ZombieGargantuarDigger", -1, 2 }, { "ZombieVampire", -1, 2 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L119_WAVES[] = {
	{ CH_L119_W1, 1, 0 },
	{ CH_L025_W3, 2, 0 },
	{ CH_L119_W3, 2, 0 },
	{ CH_L119_W4, 3, 0 },
	{ CH_L119_W5, 3, 0 },
	{ CH_L119_W6, 1, 0 },
	{ CH_L119_W7, 5, 0 },
	{ CH_L119_W8, 3, 0 },
	{ CH_L119_W9, 4, 0 },
	{ CH_L119_W10, 3, 0 },
	{ CH_L119_W11, 4, 0 },
	{ CH_L119_W12, 4, 0 },
	{ CH_L119_W13, 3, 0 },
	{ CH_L119_W14, 5, 0 },
	{ CH_L119_W15, 5, 0 },
	{ CH_L119_W16, 2, 0 },
	{ CH_L119_W17, 3, 0 },
	{ CH_L119_W18, 4, 0 },
	{ CH_L119_W19, 6, 0 },
	{ CH_L119_W20, 5, 0 },
	{ CH_L119_W21, 6, 0 },
	{ CH_L119_W22, 5, 0 },
	{ CH_L119_W23, 6, 0 },
	{ CH_L119_W22, 5, 0 },
	{ CH_L119_W22, 5, 0 },
	{ CH_L119_W26, 6, 0 },
	{ CH_L119_W21, 6, 0 },
	{ CH_L119_W28, 8, 0 },
};

/* ---- [120] 月神咖啡豆 挑战 1 | Challenge_Level_Diamond11_1 | Preset | FrontlawnNight | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L120_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W6[] = { { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W7[] = { { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalWallnut", -1, 1 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W8[] = { { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalPeaShooter", -1, 1 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W9[] = { { "ZombieNormalSunflower", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W10[] = { { "ZombieNormalSunflower", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombiePortal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W11[] = { { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombiePortal", -1, 2 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W12[] = { { "ZombieNormalSunflower", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombiePortal", -1, 1 }, { "ZombieGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W13[] = { { "ZombieNormalSunflower", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L120_W14[] = { { "ZombieNormalSunflower", -1, 4 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalPeaShooter", -1, 4 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieGargantuar", -1, 2 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L120_WAVES[] = {
	{ CH_L120_W1, 2, 0 },
	{ CH_L120_W1, 2, 0 },
	{ CH_L120_W3, 1, 0 },
	{ CH_L120_W4, 2, 0 },
	{ CH_L120_W5, 3, 0 },
	{ CH_L120_W6, 3, 0 },
	{ CH_L120_W7, 4, 0 },
	{ CH_L120_W8, 5, 0 },
	{ CH_L120_W9, 5, 0 },
	{ CH_L120_W10, 5, 0 },
	{ CH_L120_W11, 6, 0 },
	{ CH_L120_W12, 6, 0 },
	{ CH_L120_W13, 5, 0 },
	{ CH_L120_W14, 6, 0 },
};
static const char *const CH_L120_CARDS[] = { "PlantMoonGodBean", "PlantSunFlowerZ", "PlantPeashooterZ", "PlantPuffPot", "PlantTorchwood", "PlantCherryBomb" };

/* ---- [121] 月神咖啡豆 挑战 2 | Challenge_Level_Diamond11_2 | Conveyor | UndeadVillageLawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L121_W1[] = { { "ZombieNormalStarfruit", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W2[] = { { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W3[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W4[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W5[] = { { "ZombieNormalThreePeater", -1, 1 }, { "ZombieFarmer", -1, 3 }, { "ZombieCat", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W6[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W7[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieImp", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W8[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNecromancer", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W10[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNecromancer", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W11[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W12[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieFarmer", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNecromancer", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W13[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieImp", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W14[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNecromancer", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieHypno", -1, 3 }, { "ZombieFarmer", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W15[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNecromancer", -1, 3 }, { "ZombieHypno", -1, 5 }, { "ZombieFarmer", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W16[] = { { "ZombieNormalThreePeater", -1, 5 }, { "ZombieCat", -1, 2 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieNecromancer", -1, 3 }, { "ZombieHypno", -1, 5 }, { "ZombieFarmer", -1, 5 }, { "ZombieGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W17[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieHypno", -1, 5 }, { "ZombieFarmer", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W18[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieCat", -1, 5 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieHypno", -1, 5 }, { "ZombieFarmer", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W19[] = { { "ZombieNormalThreePeater", -1, 3 }, { "ZombieCat", -1, 5 }, { "ZombieNormalStarfruit", -1, 3 }, { "ZombieHypno", -1, 3 }, { "ZombieFarmer", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieImp", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W20[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieCat", -1, 5 }, { "ZombieNormalStarfruit", -1, 2 }, { "ZombieFarmer", -1, 5 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieImp", -1, 5 }, { "ZombieNormalThreePeater", -1, 3 }, { "ZombieHypno", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L121_W21[] = { { "ZombieNormalThreePeater", -1, 5 }, { "ZombieCat", -1, 5 }, { "ZombieNormalStarfruit", -1, 5 }, { "ZombieFarmer", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieGargantuar", -1, 3 }, { "ZombieImp", -1, 10 }, { "ZombieHypno", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L121_WAVES[] = {
	{ CH_L121_W1, 2, 0 },
	{ CH_L121_W2, 1, 0 },
	{ CH_L121_W3, 2, 0 },
	{ CH_L121_W4, 3, 0 },
	{ CH_L121_W5, 3, 0 },
	{ CH_L121_W6, 4, 0 },
	{ CH_L121_W7, 6, 0 },
	{ CH_L121_W8, 6, 0 },
	{ CH_L121_W8, 6, 0 },
	{ CH_L121_W10, 6, 0 },
	{ CH_L121_W11, 7, 0 },
	{ CH_L121_W12, 6, 0 },
	{ CH_L121_W13, 7, 0 },
	{ CH_L121_W14, 8, 0 },
	{ CH_L121_W15, 6, 0 },
	{ CH_L121_W16, 7, 0 },
	{ CH_L121_W17, 7, 0 },
	{ CH_L121_W18, 7, 0 },
	{ CH_L121_W19, 8, 0 },
	{ CH_L121_W20, 9, 0 },
	{ CH_L121_W21, 8, 0 },
};

/* ---- [122] 月神咖啡豆 挑战 3 | Challenge_Level_Diamond11_3 | Choose | UndeadVillageHalfLawn | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L122_W1[] = { { "ZombieImp", -1, 2 }, { "ZombieImpCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W2[] = { { "ZombieSkeleton", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombieImpCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W4[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieImpCone", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W5[] = { { "ZombieSkeleton", -1, 1 }, { "ZombieImpCone", -1, 2 }, { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W6[] = { { "ZombieSkeleton", -1, 2 }, { "ZombieImpCone", -1, 2 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W7[] = { { "ZombieGhost", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W8[] = { { "ZombieNecromancerB", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W9[] = { { "ZombieMerchant", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W10[] = { { "ZombieSkeleton", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W11[] = { { "ZombieGhost", -1, 2 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 2 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W12[] = { { "ZombieGargantuarArmed", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 4 }, { "ZombieSkeleton", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W13[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieNormal", -1, 5 }, { "ZombieGhost", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W14[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNecromancer", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieSkeleton", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W15[] = { { "ZombieSkeleton", -1, 5 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGhost", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W16[] = { { "ZombieSkeleton", -1, 5 }, { "ZombieMerchant", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W17[] = { { "ZombieGargantuarArmed", -1, 2 }, { "ZombieNecromancer", -1, 1 }, { "ZombieSkeleton", -1, 4 }, { "ZombieGhost", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W18[] = { { "ZombieGhost", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieMerchant", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W19[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieGhost", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSkeleton", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W20[] = { { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormal", -1, 3 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W21[] = { { "ZombieGargantuarArmed", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieGhost", -1, 1 }, { "ZombieSkeleton", -1, 4 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W22[] = { { "ZombieGargantuarArmed", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieSkeleton", -1, 5 }, { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W23[] = { { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W24[] = { { "ZombieNecromancer", -1, 2 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieGhost", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieNormal", -1, 5 }, { "ZombieGargantuarArmed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W25[] = { { "ZombieMerchant", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieSkeleton", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W26[] = { { "ZombieGargantuarArmed", -1, 2 }, { "ZombieGhost", -1, 1 }, { "ZombieNecromancer", -1, 1 }, { "ZombieSkeleton", -1, 3 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W27[] = { { "ZombieGargantuarArmed", -1, 3 }, { "ZombieGhost", -1, 2 }, { "ZombieNecromancerB", -1, 2 }, { "ZombieSkeleton", -1, 5 }, { "ZombieMerchant", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L122_W28[] = { { "ZombieGargantuarArmed", -1, 2 }, { "ZombieNecromancer", -1, 2 }, { "ZombieNecromancerB", -1, 1 }, { "ZombieSkeleton", -1, 5 }, { "ZombieMerchant", -1, 1 }, { "ZombieGhost", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L122_WAVES[] = {
	{ CH_L122_W1, 2, 0 },
	{ CH_L122_W2, 3, 0 },
	{ CH_L122_W1, 2, 0 },
	{ CH_L122_W4, 3, 0 },
	{ CH_L122_W5, 3, 0 },
	{ CH_L122_W6, 3, 0 },
	{ CH_L122_W7, 3, 0 },
	{ CH_L122_W8, 3, 0 },
	{ CH_L122_W9, 5, 0 },
	{ CH_L122_W10, 3, 0 },
	{ CH_L122_W11, 4, 0 },
	{ CH_L122_W12, 4, 0 },
	{ CH_L122_W13, 5, 0 },
	{ CH_L122_W14, 5, 0 },
	{ CH_L122_W15, 5, 0 },
	{ CH_L122_W16, 4, 0 },
	{ CH_L122_W17, 5, 0 },
	{ CH_L122_W18, 5, 0 },
	{ CH_L122_W19, 5, 0 },
	{ CH_L122_W20, 7, 0 },
	{ CH_L122_W21, 7, 0 },
	{ CH_L122_W22, 6, 0 },
	{ CH_L122_W23, 5, 0 },
	{ CH_L122_W24, 6, 0 },
	{ CH_L122_W25, 5, 0 },
	{ CH_L122_W26, 5, 0 },
	{ CH_L122_W27, 5, 0 },
	{ CH_L122_W28, 6, 0 },
};
static const char *const CH_L122_CARDS[] = { "PlantMoonGodBean" };

/* ---- [123] 月神咖啡豆 挑战 4 | Challenge_Level_Diamond11_4 | Choose | UndeadVillageEmpty | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L123_W2[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W3[] = { { "ZombieFootball", -1, 2 }, { "ZombiePogoCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W4[] = { { "ZombieNormalBucket", -1, 4 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W5[] = { { "ZombieFootball", -1, 3 }, { "ZombiePolestriker", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W6[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePogoCone", -1, 2 }, { "ZombiePogoBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W7[] = { { "ZombieNormalBucket", -1, 5 }, { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W8[] = { { "ZombieDiscopaper", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W9[] = { { "ZombieNormalBucket", -1, 6 }, { "ZombieZamboni", -1, 2 }, { "ZombiePogoBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W10[] = { { "ZombiePolestriker", -1, 3 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W11[] = { { "ZombieMagnetic", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieDiscopaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W12[] = { { "ZombieFootball", -1, 5 }, { "ZombiePogoCone", -1, 3 }, { "ZombieDiscopaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W13[] = { { "ZombiePolestriker", -1, 2 }, { "ZombieNormalBucket", -1, 5 }, { "ZombieFootball", -1, 3 }, { "ZombieDiscopaper", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W14[] = { { "ZombieNormalBucket", -1, 8 }, { "ZombieFootball", -1, 5 }, { "ZombiePogoCone", -1, 3 }, { "ZombieDiscopaper", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W15[] = { { "ZombiePogo", -1, 5 }, { "ZombiePortal", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W16[] = { { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieMagnetic", -1, 2 }, { "ZombieDiscopaper", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W17[] = { { "ZombiePolestriker", -1, 2 }, { "ZombieFootball", -1, 4 }, { "ZombieNormalBucket", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W18[] = { { "ZombieNormalBucket", -1, 6 }, { "ZombieZamboni", -1, 3 }, { "ZombiePortal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W19[] = { { "ZombiePortal", -1, 2 }, { "ZombiePogoBucket", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieDiscopaper", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W20[] = { { "ZombieDiscopaper", -1, 3 }, { "ZombieMagnetic", -1, 3 }, { "ZombieNormalBucket", -1, 8 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L123_W21[] = { { "ZombieNormalBucket", -1, 8 }, { "ZombieFootball", -1, 5 }, { "ZombieZamboni", -1, 3 }, { "ZombiePolestriker", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L123_WAVES[] = {
	{ CH_L012_W1, 1, 0 },
	{ CH_L123_W2, 2, 0 },
	{ CH_L123_W3, 2, 0 },
	{ CH_L123_W4, 2, 0 },
	{ CH_L123_W5, 3, 0 },
	{ CH_L123_W6, 3, 0 },
	{ CH_L123_W7, 3, 0 },
	{ CH_L123_W8, 3, 0 },
	{ CH_L123_W9, 3, 0 },
	{ CH_L123_W10, 3, 0 },
	{ CH_L123_W11, 3, 0 },
	{ CH_L123_W12, 3, 0 },
	{ CH_L123_W13, 4, 0 },
	{ CH_L123_W14, 4, 0 },
	{ CH_L123_W15, 4, 0 },
	{ CH_L123_W16, 4, 0 },
	{ CH_L123_W17, 3, 0 },
	{ CH_L123_W18, 3, 0 },
	{ CH_L123_W19, 4, 0 },
	{ CH_L123_W20, 4, 0 },
	{ CH_L123_W21, 4, 0 },
};

/* ---- [124] 月神咖啡豆 挑战 5 | Challenge_Level_Diamond11_5 | Preset | UndeadVillageBroken | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L124_W1[] = { { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W3[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W4[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 1 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W5[] = { { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalWallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W6[] = { { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W7[] = { { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W8[] = { { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalSunflower", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W9[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W10[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W11[] = { { "ZombieNormalWallnut", -1, 2 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W12[] = { { "ZombieNormalSquash", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalIceTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W13[] = { { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W14[] = { { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalThreePeater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W15[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W16[] = { { "ZombieShieldArmor", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieDiscoFire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W17[] = { { "ZombieDiscoFire", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W18[] = { { "ZombieNormalThreePeater", -1, 2 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W19[] = { { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalThreePeater", -1, 1 }, { "ZombieNormalJalapeno", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalIceTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L124_W21[] = { { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDiscoFire", -1, 1 }, { "ZombieNormalThreePeater", -1, 2 }, { "ZombieNormalIceTallnut", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L124_WAVES[] = {
	{ CH_L124_W1, 1, 0 },
	{ CH_L124_W2, 1, 0 },
	{ CH_L124_W3, 2, 0 },
	{ CH_L124_W4, 3, 0 },
	{ CH_L124_W5, 3, 0 },
	{ CH_L124_W6, 2, 0 },
	{ CH_L124_W7, 3, 0 },
	{ CH_L124_W8, 2, 0 },
	{ CH_L124_W9, 3, 0 },
	{ CH_L124_W10, 3, 0 },
	{ CH_L124_W11, 3, 0 },
	{ CH_L124_W12, 6, 0 },
	{ CH_L124_W13, 5, 0 },
	{ CH_L124_W14, 3, 0 },
	{ CH_L124_W15, 5, 0 },
	{ CH_L124_W16, 5, 0 },
	{ CH_L124_W17, 5, 0 },
	{ CH_L124_W18, 4, 0 },
	{ CH_L124_W19, 6, 0 },
	{ CH_L124_W18, 4, 0 },
	{ CH_L124_W21, 4, 0 },
};
static const char *const CH_L124_CARDS[] = { "PlantMoonGodBean", "PlantHammerLight", "PlantIceSunShroom", "PlantSnowShroom", "ZombieNormalPeaShooterSingle", "ZombieNormalSunflower", "ZombieNormalSquash", "ZombieNormalJalapeno", "ZombieNormalThreePeater", "ZombieNormalWallnut", "ZombieShieldArmor", "ZombieFootballBlackGloomShroom", "ZombieNormalIceTallnut", "ZombieDiscoFire", "PlantCoffeebean"
};

/* ---- [125] 月神咖啡豆 挑战 6 | Challenge_Level_Diamond11_6 | Conveyor | RoofNight | 15 波 ---- */
static const TowerDefenseLevelWaveConfig CH_L125_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W7, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W7, 1, 0 },
	{ CH_L035_W10, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W10, 1, 0 },
};

/* ---- [126] 鬼影魅惑菇 挑战 1 | Challenge_Level_Diamond12_1 | Preset | TreasureIslandFrontLawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L126_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePogoball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieJackson", -1, 1 }, { "ZombiePogoball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePogoball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePogoball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieSwanRider", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePogoball", -1, 2 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W13[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePogoball", -1, 2 }, { "ZombieSwanRider", -1, 1 }, { "ZombieJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W14[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePogoball", -1, 3 }, { "ZombieJackson", -1, 2 }, { "ZombieSwanRider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W15[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePogoball", -1, 3 }, { "ZombieJackson", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W16[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePogoball", -1, 3 }, { "ZombieSwanRider", -1, 1 }, { "ZombieJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePogoball", -1, 3 }, { "ZombieSwanRider", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieDiggerPotatoMine", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W18[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePogoball", -1, 2 }, { "ZombieSwanRider", -1, 2 }, { "ZombieJackson", -1, 1 }, { "ZombieDiggerPotatoMine", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePogoball", -1, 3 }, { "ZombieSwanRider", -1, 2 }, { "ZombieJackson", -1, 2 }, { "ZombieDiggerPotatoMine", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W20[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePogoball", -1, 3 }, { "ZombieSwanRider", -1, 1 }, { "ZombieJackson", -1, 2 }, { "ZombieDiggerPotatoMine", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L126_W21[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 5 }, { "ZombiePogoball", -1, 3 }, { "ZombieSwanRider", -1, 2 }, { "ZombieJackson", -1, 3 }, { "ZombieDiggerPotatoMine", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L126_WAVES[] = {
	{ CH_L024_W1, 2, 0 },
	{ CH_L024_W1, 2, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L126_W4, 2, 0 },
	{ CH_L126_W5, 3, 0 },
	{ CH_L025_W3, 2, 0 },
	{ CH_L126_W7, 5, 0 },
	{ CH_L126_W8, 4, 0 },
	{ CH_L126_W9, 4, 0 },
	{ CH_L126_W10, 4, 0 },
	{ CH_L126_W11, 5, 0 },
	{ CH_L126_W12, 5, 0 },
	{ CH_L126_W13, 6, 0 },
	{ CH_L126_W14, 6, 0 },
	{ CH_L126_W15, 6, 0 },
	{ CH_L126_W16, 6, 0 },
	{ CH_L126_W17, 7, 0 },
	{ CH_L126_W18, 7, 0 },
	{ CH_L126_W19, 7, 0 },
	{ CH_L126_W20, 7, 0 },
	{ CH_L126_W21, 7, 0 },
};
static const char *const CH_L126_CARDS[] = { "PlantHypnoShroomGhost", "PlantThreePeaterZ", "PlantCatTailZ", "PlantCaltropZ", "PlantPuffShroom", "PlantIceSunShroom", "PlantSnowShroom", "PlantCoffeeBlover", "PlantWaterPot" };

/* ---- [127] 鬼影魅惑菇 挑战 2 | Challenge_Level_Diamond12_2 | Preset | BackyardNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L127_W2[] = { { "ZombieImp", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W5[] = { { "ZombieImp", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W6[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W7[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSleeper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W8[] = { { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootballGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W9[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W10[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W11[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", 1, 1 }, { "ZombieSleeper", 6, 1 }, { "ZombieNormalPeaShooterSingle", 2, 1 }, { "ZombieNormalPeaShooterSingle", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W12[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieSleeper", 2, 1 }, { "ZombieSleeper", 5, 1 }, { "ZombieFootballGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W13[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 }, { "ZombieFootballGloomShroom", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W15[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W16[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieSleeper", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W17[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W18[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieGargantuar", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W20[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieSleeper", -1, 4 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootballGloomShroom", -1, 1 }, { "ZombieNormalPeaShooterSingle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L127_W21[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieFootballGloomShroom", 2, 1 }, { "ZombieFootballGloomShroom", 5, 1 }, { "ZombieNormalPeaShooterSingle", 2, 1 }, { "ZombieNormalPeaShooterSingle", 5, 1 }, { "ZombieGargantuar", 1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L127_WAVES[] = {
	{ CH_L054_W1, 1, 0 },
	{ CH_L127_W2, 2, 0 },
	{ CH_L127_W2, 2, 0 },
	{ CH_L127_W2, 2, 0 },
	{ CH_L127_W5, 3, 0 },
	{ CH_L127_W6, 3, 0 },
	{ CH_L127_W7, 3, 0 },
	{ CH_L127_W8, 4, 0 },
	{ CH_L127_W9, 4, 0 },
	{ CH_L127_W10, 4, 0 },
	{ CH_L127_W11, 6, 0 },
	{ CH_L127_W12, 7, 0 },
	{ CH_L127_W13, 5, 0 },
	{ CH_L127_W9, 4, 0 },
	{ CH_L127_W15, 5, 0 },
	{ CH_L127_W16, 6, 0 },
	{ CH_L127_W17, 5, 0 },
	{ CH_L127_W18, 6, 0 },
	{ CH_L127_W15, 5, 0 },
	{ CH_L127_W20, 5, 0 },
	{ CH_L127_W21, 8, 0 },
};
static const char *const CH_L127_CARDS[] = { "PlantHypnoShroomGhost", "PlantSunPad", "PlantSunFlowerZ", "PlantPeashooterZ", "PlantSnowPeaCat", "PlantChomperZ", "PlantWallnutZ", "PlantHypnoShroom", "PlantHypnoShroom", "PlantIceShroom", "PlantPlantern", "PlantWaterPot" };

/* ---- [128] 鬼影魅惑菇 挑战 3 | Challenge_Level_Diamond12_3 | Choose | TreasureIslandBackyardNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L128_W2[] = { { "ZombieImp", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W3[] = { { "ZombieImp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W4[] = { { "ZombieImp", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W5[] = { { "ZombieImp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieLadder", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W6[] = { { "ZombieMerchant", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W7[] = { { "ZombieMerchant", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W8[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombieGardener", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W9[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGardener", 1, 1 }, { "ZombieGardener", 2, 1 }, { "ZombieDolphiSN", 2, 1 }, { "ZombieDolphiSN", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W10[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieNormalCone", 1, 1 }, { "ZombieNormalCone", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W11[] = { { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W12[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieGardener", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W13[] = { { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieDolphiSN", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W14[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieGardener", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieMerchant", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W15[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieImp", 1, 1 }, { "ZombieImp", 2, 1 }, { "ZombieImp", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W16[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieImp", 4, 1 }, { "ZombieImp", 5, 1 }, { "ZombieImp", 4, 1 }, { "ZombieImp", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W17[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieImp", 1, 1 }, { "ZombieImp", 2, 1 }, { "ZombieImp", 3, 1 }, { "ZombieImp", 4, 1 }, { "ZombieImp", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W18[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieImp", 2, 1 }, { "ZombieImp", 2, 1 }, { "ZombieImp", 4, 1 }, { "ZombieImp", 4, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W19[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieImp", 1, 1 }, { "ZombieImp", 3, 1 }, { "ZombieImp", 3, 1 }, { "ZombieImp", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W20[] = { { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieDolphinrider", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieImp", 1, 1 }, { "ZombieImp", 1, 1 }, { "ZombieImp", 2, 1 }, { "ZombieImp", 2, 1 }, { "ZombieImp", 3, 1 }, { "ZombieImp", 3, 1 }, { "ZombieImp", 4, 1 }, { "ZombieImp", 4, 1 }, { "ZombieImp", 5, 1 }, { "ZombieImp", 5, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L128_W21[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieGargantuarScreendoor", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieMerchant", -1, 1 }, { "ZombieImp", 1, 1 }, { "ZombieImp", 2, 1 }, { "ZombieImp", 3, 1 }, { "ZombieImp", 4, 1 }, { "ZombieImp", 5, 1 } };
static const TowerDefenseLevelWaveConfig CH_L128_WAVES[] = {
	{ CH_L054_W4, 2, 0 },
	{ CH_L128_W2, 2, 0 },
	{ CH_L128_W3, 3, 0 },
	{ CH_L128_W4, 4, 0 },
	{ CH_L128_W5, 4, 0 },
	{ CH_L128_W6, 5, 0 },
	{ CH_L128_W7, 5, 0 },
	{ CH_L128_W8, 7, 0 },
	{ CH_L128_W9, 11, 0 },
	{ CH_L128_W10, 7, 0 },
	{ CH_L128_W11, 7, 0 },
	{ CH_L128_W12, 5, 0 },
	{ CH_L128_W13, 9, 0 },
	{ CH_L128_W14, 6, 0 },
	{ CH_L128_W15, 14, 0 },
	{ CH_L128_W16, 14, 0 },
	{ CH_L128_W17, 15, 0 },
	{ CH_L128_W18, 12, 0 },
	{ CH_L128_W19, 14, 0 },
	{ CH_L128_W20, 20, 0 },
	{ CH_L128_W21, 15, 0 },
};
static const char *const CH_L128_CARDS[] = { "PlantHypnoShroomGhost", "PlantWaterPot" };

/* ---- [129] 鬼影魅惑菇 挑战 4 | Challenge_Level_Diamond12_4 | Preset | UndeadVillageBroken | 24 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L129_W2[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W4[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W5[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W6[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W7[] = { { "ZombieFootball", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePolevaulter", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalBucket", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W9[] = { { "ZombieNormalScreendoor", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W10[] = { { "ZombieNormal", -1, 5 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W11[] = { { "ZombieNormal", -1, 6 }, { "ZombieNormalScreendoor", -1, 4 }, { "ZombiePolevaulter", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W12[] = { { "ZombieNormalScreendoor", -1, 5 }, { "ZombieNormalCone", -1, 4 }, { "ZombieGargantuar", -1, 1 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W13[] = { { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 2 }, { "ZombiePolevaulter", -1, 4 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W14[] = { { "ZombieNormal", -1, 6 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieNormalScreendoor", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W15[] = { { "ZombieNormalScreendoor", -1, 6 }, { "ZombieNormalCone", -1, 4 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieVampire", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W16[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 5 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePolevaulter", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W17[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalScreendoor", -1, 6 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W18[] = { { "ZombieNormal", -1, 9 }, { "ZombieNormalCone", -1, 6 }, { "ZombiePolevaulter", -1, 6 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W19[] = { { "ZombieNormalScreendoor", -1, 7 }, { "ZombieNormalBucket", -1, 3 }, { "ZombiePolevaulter", -1, 6 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W20[] = { { "ZombieNormal", -1, 9 }, { "ZombieNormalScreendoor", -1, 7 }, { "ZombieVampire", -1, 1 }, { "ZombieFootball", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W21[] = { { "ZombieNormalCone", -1, 8 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W22[] = { { "ZombieNormal", -1, 10 }, { "ZombiePolevaulter", -1, 5 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W23[] = { { "ZombieNormalScreendoor", -1, 8 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieVampire", -1, 1 }, { "ZombieFootball", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L129_W24[] = { { "ZombieNormal", -1, 11 }, { "ZombieNormalScreendoor", -1, 7 }, { "ZombieNormalCone", -1, 8 }, { "ZombieNormalBucket", -1, 6 }, { "ZombieVampire", -1, 2 }, { "ZombieGargantuar", -1, 1 }, { "ZombiePolevaulter", -1, 7 }, { "ZombieFootball", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L129_WAVES[] = {
	{ CH_L005_W2, 1, 0 },
	{ CH_L129_W2, 2, 0 },
	{ CH_L129_W3, 3, 0 },
	{ CH_L129_W4, 3, 0 },
	{ CH_L129_W5, 3, 0 },
	{ CH_L129_W6, 3, 0 },
	{ CH_L129_W7, 4, 0 },
	{ CH_L129_W8, 6, 0 },
	{ CH_L129_W9, 4, 0 },
	{ CH_L129_W10, 4, 0 },
	{ CH_L129_W11, 3, 0 },
	{ CH_L129_W12, 4, 0 },
	{ CH_L129_W13, 4, 0 },
	{ CH_L129_W14, 3, 0 },
	{ CH_L129_W15, 4, 0 },
	{ CH_L129_W16, 4, 0 },
	{ CH_L129_W17, 4, 0 },
	{ CH_L129_W18, 4, 0 },
	{ CH_L129_W19, 3, 0 },
	{ CH_L129_W20, 4, 0 },
	{ CH_L129_W21, 3, 0 },
	{ CH_L129_W22, 3, 0 },
	{ CH_L129_W23, 4, 0 },
	{ CH_L129_W24, 8, 0 },
};
static const char *const CH_L129_CARDS[] = { "PlantHypnoShroomGhost", "ZombieSleeper", "ZombieNormalCone", "ZombieNormalPeaShooterSingle", "ZombieNormalSnowPea", "ZombieNormalCornpult", "ZombieFootball", "ZombieVampire", "ZombieCrew", "ZombieGargantuar", "PlantIceSunShroom", "PlantCoffeebean", "PlantWaterPot"
};

/* ---- [130] 鬼影魅惑菇 挑战 5 | Challenge_Level_Diamond12_5 | Conveyor | Chess | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L130_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalFirenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W3[] = { { "ZombieNormalFirenut", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W4[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W6[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W7[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W8[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W9[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W10[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W11[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W12[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W13[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W14[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W15[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W16[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W17[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W18[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W19[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W20[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L130_W21[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieGargantuarArmed", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieChess", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieNormalFirenut", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieFootballBlackGloomShroom", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDigger", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L130_WAVES[] = {
	{ CH_L036_W1, 1, 0 },
	{ CH_L130_W2, 2, 0 },
	{ CH_L130_W3, 2, 0 },
	{ CH_L130_W4, 3, 0 },
	{ CH_L130_W5, 3, 0 },
	{ CH_L130_W6, 3, 0 },
	{ CH_L130_W7, 4, 0 },
	{ CH_L130_W8, 5, 0 },
	{ CH_L130_W9, 6, 0 },
	{ CH_L130_W10, 8, 0 },
	{ CH_L130_W11, 7, 0 },
	{ CH_L130_W12, 10, 0 },
	{ CH_L130_W13, 10, 0 },
	{ CH_L130_W14, 12, 0 },
	{ CH_L130_W15, 8, 0 },
	{ CH_L130_W16, 11, 0 },
	{ CH_L130_W17, 12, 0 },
	{ CH_L130_W18, 12, 0 },
	{ CH_L130_W19, 15, 0 },
	{ CH_L130_W20, 14, 0 },
	{ CH_L130_W21, 19, 0 },
};

/* ---- [131] 鬼影魅惑菇 挑战 6 | Challenge_Level_Diamond12_6 | Choose | RoofNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L131_W2[] = { { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W3[] = { { "ZombieImpCone", -1, 2 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W4[] = { { "ZombieImpCone", -1, 3 }, { "ZombieImp", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W5[] = { { "ZombieImpCone", -1, 3 }, { "ZombieImp", -1, 3 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W6[] = { { "ZombieImpCone", -1, 4 }, { "ZombieImp", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W7[] = { { "ZombieNormal", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieSleeper", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W8[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieDiamond", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieGargantuarRedEyesArmed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W10[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W11[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarRedEyesArmed", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W12[] = { { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 4 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W13[] = { { "ZombieNormal", -1, 2 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalLmitater", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W14[] = { { "ZombieGargantuarRedEyesArmed", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W15[] = { { "ZombieSleeper", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombieAngel", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W16[] = { { "ZombieGargantuarRedEyesArmed", -1, 2 }, { "ZombieSleeper", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W17[] = { { "ZombieDiamond", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W18[] = { { "ZombieGargantuarRedEyesArmed", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 1 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W19[] = { { "ZombieGargantuarRedEyesArmed", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieNormal", -1, 5 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W20[] = { { "ZombieGargantuarRedEyesArmed", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalLmitater", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W21[] = { { "ZombieGargantuarRedEyesArmed", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieSleeper", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieAngel", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W22[] = { { "ZombieNormalLmitater", -1, 2 }, { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W23[] = { { "ZombieAngel", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarRedEyesArmed", -1, 2 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombieSleeper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W24[] = { { "ZombieSleeper", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W25[] = { { "ZombieGargantuarRedEyesArmed", -1, 1 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieSleeper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W26[] = { { "ZombieDiamond", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieSleeper", -1, 4 }, { "ZombieAngel", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W27[] = { { "ZombieGargantuarRedEyesArmed", -1, 2 }, { "ZombieNormalLmitater", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieNormal", -1, 4 }, { "ZombieSleeper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L131_W28[] = { { "ZombieGargantuarRedEyesArmed", -1, 3 }, { "ZombieNormalLmitater", -1, 1 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieSleeper", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L131_WAVES[] = {
	{ CH_L054_W3, 1, 0 },
	{ CH_L131_W2, 1, 0 },
	{ CH_L131_W3, 2, 0 },
	{ CH_L131_W4, 2, 0 },
	{ CH_L131_W5, 3, 0 },
	{ CH_L131_W6, 3, 0 },
	{ CH_L131_W7, 4, 0 },
	{ CH_L131_W8, 3, 0 },
	{ CH_L131_W9, 4, 0 },
	{ CH_L131_W10, 4, 0 },
	{ CH_L131_W11, 6, 0 },
	{ CH_L131_W12, 4, 0 },
	{ CH_L131_W13, 7, 0 },
	{ CH_L131_W14, 5, 0 },
	{ CH_L131_W15, 6, 0 },
	{ CH_L131_W16, 6, 0 },
	{ CH_L131_W17, 5, 0 },
	{ CH_L131_W18, 6, 0 },
	{ CH_L131_W19, 5, 0 },
	{ CH_L131_W20, 7, 0 },
	{ CH_L131_W21, 6, 0 },
	{ CH_L131_W22, 6, 0 },
	{ CH_L131_W23, 5, 0 },
	{ CH_L131_W24, 4, 0 },
	{ CH_L131_W25, 6, 0 },
	{ CH_L131_W26, 4, 0 },
	{ CH_L131_W27, 7, 0 },
	{ CH_L131_W28, 7, 0 },
};

/* ---- [132] 基因寒冰菇 挑战 1 | Challenge_Level_Diamond13_1 | Preset | FrontlawnNightEmpty | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L132_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W6[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W7[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W8[] = { { "ZombieNormalTallnut", -1, 1 }, { "ZombieBed", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W9[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieNormalSunflower", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W10[] = { { "ZombieNormal", -1, 4 }, { "ZombieBed", -1, 1 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W11[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W12[] = { { "ZombieYetiDigger", -1, 1 }, { "ZombieBalloonColourBucket", -1, 1 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W13[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloonColourBucket", -1, 2 }, { "ZombieNormalTallnut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W14[] = { { "ZombieNormalTallnut", -1, 3 }, { "ZombieBed", -1, 2 }, { "ZombieBalloonColourBucket", -1, 3 }, { "ZombieYetiDigger", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W15[] = { { "ZombieBalloonColourBucket", -1, 3 }, { "ZombieJacksonX", -1, 2 }, { "ZombieYetiDigger", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W16[] = { { "ZombieYetiDigger", -1, 2 }, { "ZombieBalloonColourBucket", -1, 4 }, { "ZombieBed", -1, 3 }, { "ZombieNormalSunflower", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W17[] = { { "ZombieJacksonX", -1, 3 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieNormalTallnut", -1, 8 }, { "ZombieBalloonColourBucket", -1, 7 }, { "ZombieBed", -1, 2 }, { "ZombieYetiDigger", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W18[] = { { "ZombieBalloonColourBucket", -1, 4 }, { "ZombieYetiDigger", -1, 5 }, { "ZombieJacksonX", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W19[] = { { "ZombieJacksonX", -1, 2 }, { "ZombieYetiDigger", -1, 7 }, { "ZombieBalloonColourBucket", -1, 5 }, { "ZombieNormalTallnut", -1, 7 }, { "ZombieNormalSunflower", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W20[] = { { "ZombieNormalSunflower", -1, 3 }, { "ZombieYetiDigger", -1, 6 }, { "ZombieJacksonX", -1, 2 }, { "ZombieNormalTallnut", -1, 6 }, { "ZombieBed", -1, 4 }, { "ZombieBalloonColourBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L132_W21[] = { { "ZombieBalloonColourBucket", -1, 5 }, { "ZombieJacksonX", -1, 5 }, { "ZombieNormalSunflower", -1, 7 }, { "ZombieNormalTallnut", -1, 7 }, { "ZombieYetiDigger", -1, 7 }, { "ZombieBed", -1, 8 } };
static const TowerDefenseLevelWaveConfig CH_L132_WAVES[] = {
	{ CH_L003_W1, 1, 0 },
	{ CH_L003_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L132_W5, 2, 0 },
	{ CH_L132_W6, 2, 0 },
	{ CH_L132_W7, 2, 0 },
	{ CH_L132_W8, 2, 0 },
	{ CH_L132_W9, 2, 0 },
	{ CH_L132_W10, 3, 0 },
	{ CH_L132_W11, 2, 0 },
	{ CH_L132_W12, 3, 0 },
	{ CH_L132_W13, 3, 0 },
	{ CH_L132_W14, 4, 0 },
	{ CH_L132_W15, 3, 0 },
	{ CH_L132_W16, 4, 0 },
	{ CH_L132_W17, 6, 0 },
	{ CH_L132_W18, 4, 0 },
	{ CH_L132_W19, 5, 0 },
	{ CH_L132_W20, 6, 0 },
	{ CH_L132_W21, 6, 0 },
};
static const char *const CH_L132_CARDS[] = { "PlantIceShroomGene", "PlantIceShroomGene", "PlantIceShroomGene", "PlantPeaPot", "PlantSunShroom", "PlantHypnoShroom", "PlantPumpkin", "PlantSunflowerPea", "PlantSnowShroom", "PlantChomperBlow", "PlantCorntrop", "PlantIceSunShroom", "PlantReCactus", "PlantIcenut", "PlantGloompult", "PlantWinterMelonShroom" };

/* ---- [133] 基因寒冰菇 挑战 2 | Challenge_Level_Diamond13_2 | Choose | Frontlawn | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L133_W6[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W8[] = { { "ZombieNormalCone", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W9[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W10[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieBed", -1, 1 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W11[] = { { "ZombieBed", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W12[] = { { "ZombieFootball", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W13[] = { { "ZombieJacksonX", -1, 1 }, { "ZombieBed", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombiePogoJackson", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W14[] = { { "ZombieJacksonX", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieShieldArmor", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W15[] = { { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieJacksonX", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieBed", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W16[] = { { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieJacksonX", -1, 3 }, { "ZombieBed", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W17[] = { { "ZombieGargantuarZamboni", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootball", -1, 2 }, { "ZombieShieldArmor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W18[] = { { "ZombieGargantuarZamboni", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieShieldArmor", -1, 3 }, { "ZombieBed", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W19[] = { { "ZombieGargantuarZamboni", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieBed", -1, 3 }, { "ZombieFootball", -1, 3 }, { "ZombieShieldArmor", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W20[] = { { "ZombieGargantuarZamboni", -1, 3 }, { "ZombieJacksonX", -1, 4 }, { "ZombieFootball", -1, 4 }, { "ZombieBed", -1, 3 }, { "ZombieShieldArmor", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L133_W21[] = { { "ZombieGargantuarZamboni", -1, 5 }, { "ZombieJacksonX", -1, 5 }, { "ZombieFootball", -1, 5 }, { "ZombieShieldArmor", -1, 5 }, { "ZombieBed", -1, 5 }, { "ZombiePogoJackson", -1, 5 } };
static const TowerDefenseLevelWaveConfig CH_L133_WAVES[] = {
	{ CH_L113_W4, 1, 0 },
	{ CH_L005_W2, 1, 0 },
	{ CH_L002_W1, 1, 0 },
	{ CH_L105_W3, 2, 0 },
	{ CH_L055_W1, 1, 0 },
	{ CH_L133_W6, 2, 0 },
	{ CH_L051_W3, 2, 0 },
	{ CH_L133_W8, 3, 0 },
	{ CH_L133_W9, 3, 0 },
	{ CH_L133_W10, 3, 0 },
	{ CH_L133_W11, 3, 0 },
	{ CH_L133_W12, 3, 0 },
	{ CH_L133_W13, 4, 0 },
	{ CH_L133_W14, 4, 0 },
	{ CH_L133_W15, 5, 0 },
	{ CH_L133_W16, 4, 0 },
	{ CH_L133_W17, 4, 0 },
	{ CH_L133_W18, 5, 0 },
	{ CH_L133_W19, 5, 0 },
	{ CH_L133_W20, 5, 0 },
	{ CH_L133_W21, 6, 0 },
};
static const char *const CH_L133_CARDS[] = { "PlantIceShroomGene" };

/* ---- [134] 基因寒冰菇 挑战 3 | Challenge_Level_Diamond13_3 | Conveyor | FrontlawnCold | 16 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L134_W2[] = { { "ZombieSleeper", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W3[] = { { "ZombieSleeper", -1, 2 }, { "ZombieGargantuarZamboni", 3, 1 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W4[] = { { "ZombieSleeper", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarZamboni", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W5[] = { { "ZombieSleeper", -1, 3 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W6[] = { { "ZombieSleeper", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W7[] = { { "ZombieDiscopaper", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieFootballGargantuar", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W8[] = { { "ZombieSleeper", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieFootballGargantuar", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W9[] = { { "ZombieSleeper", -1, 2 }, { "ZombieRobot", -1, 1 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieDiscopaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W10[] = { { "ZombieSleeper", -1, 1 }, { "ZombieRobot", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieDiscopaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W11[] = { { "ZombieSleeper", -1, 3 }, { "ZombieRobot", -1, 3 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W12[] = { { "ZombieSleeper", -1, 3 }, { "ZombieRobot", -1, 3 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W13[] = { { "ZombieSleeper", -1, 3 }, { "ZombieRobot", -1, 2 }, { "ZombieGargantuarZamboni", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W14[] = { { "ZombieSleeper", -1, 3 }, { "ZombieRobot", -1, 2 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieFootballBlack", -1, 3 }, { "ZombieDiscopaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W15[] = { { "ZombieSleeper", -1, 3 }, { "ZombieRobot", -1, 1 }, { "ZombieGargantuarZamboni", -1, 2 }, { "ZombieFootballBlack", -1, 5 }, { "ZombieDiscopaper", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L134_W16[] = { { "ZombieSleeper", -1, 3 }, { "ZombieRobot", -1, 4 }, { "ZombieGargantuarZamboni", -1, 3 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieDiscopaper", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L134_WAVES[] = {
	{ CH_L053_W3, 1, 0 },
	{ CH_L134_W2, 3, 0 },
	{ CH_L134_W3, 3, 0 },
	{ CH_L134_W4, 5, 0 },
	{ CH_L134_W5, 5, 0 },
	{ CH_L134_W6, 5, 0 },
	{ CH_L134_W7, 4, 0 },
	{ CH_L134_W8, 5, 0 },
	{ CH_L134_W9, 5, 0 },
	{ CH_L134_W10, 5, 0 },
	{ CH_L134_W11, 5, 0 },
	{ CH_L134_W12, 6, 0 },
	{ CH_L134_W13, 5, 0 },
	{ CH_L134_W14, 5, 0 },
	{ CH_L134_W15, 5, 0 },
	{ CH_L134_W16, 5, 0 },
};

/* ---- [135] 基因寒冰菇 挑战 4 | Challenge_Level_Diamond13_4 | Choose | TreasureIslandFrontLawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L135_W1[] = { { "ZombieFootball", 3, 1 }, { "ZombieNormal", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W3[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieImp", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W4[] = { { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W6[] = { { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W7[] = { { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieImp", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W8[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombiePogo", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W9[] = { { "ZombiePolevaulter", -1, 2 }, { "ZombieDiscopaper", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W10[] = { { "ZombieNormalSunflower", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieFootball", -1, 1 }, { "ZombieDiscopaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W11[] = { { "ZombieDiscopaper", -1, 2 }, { "ZombieImp", -1, 4 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W12[] = { { "ZombieLadderFB", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombiePolevaulter", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W13[] = { { "ZombieDiscopaper", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombiePolevaulter", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieImp", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W14[] = { { "ZombieLadderFB", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombiePogo", -1, 2 }, { "ZombieFootballGargantuar", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W15[] = { { "ZombiePogoJackson", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieImp", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W16[] = { { "ZombieFootball", -1, 1 }, { "ZombiePogo", -1, 1 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieDiscopaper", -1, 2 }, { "ZombieImp", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W17[] = { { "ZombiePogo", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieImp", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W18[] = { { "ZombieLadderFB", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieImp", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W19[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieFootball", -1, 3 }, { "ZombieImp", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W20[] = { { "ZombieLadderFB", -1, 1 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootball", -1, 2 }, { "ZombieImp", -1, 1 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalSunflower", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L135_W21[] = { { "ZombieLadderFB", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieImp", -1, 2 }, { "ZombiePogo", -1, 2 }, { "ZombieNormalSunflower", -1, 2 }, { "ZombieFootballGargantuar", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L135_WAVES[] = {
	{ CH_L135_W1, 2, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L135_W3, 2, 0 },
	{ CH_L135_W4, 2, 0 },
	{ CH_L078_W6, 3, 0 },
	{ CH_L135_W6, 3, 0 },
	{ CH_L135_W7, 4, 0 },
	{ CH_L135_W8, 4, 0 },
	{ CH_L135_W9, 3, 0 },
	{ CH_L135_W10, 4, 0 },
	{ CH_L135_W11, 4, 0 },
	{ CH_L135_W12, 5, 0 },
	{ CH_L135_W13, 5, 0 },
	{ CH_L135_W14, 4, 0 },
	{ CH_L135_W15, 5, 0 },
	{ CH_L135_W16, 6, 0 },
	{ CH_L135_W17, 6, 0 },
	{ CH_L135_W18, 6, 0 },
	{ CH_L135_W19, 5, 0 },
	{ CH_L135_W20, 6, 0 },
	{ CH_L135_W21, 7, 0 },
};

/* ---- [136] 基因寒冰菇 挑战 5 | Challenge_Level_Diamond13_5 | Choose | Laboratory | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L136_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W5[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W8[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadderFB", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W9[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieLadderFB", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W10[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W11[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieNano", -1, 1 }, { "ZombieLadderFB", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W12[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDiamond", -1, 1 }, { "ZombieLadderFB", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W13[] = { { "ZombieNormal", -1, 4 }, { "ZombieNormalCone", -1, 4 }, { "ZombieDiamond", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W14[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W15[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaper", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W16[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieNano", -1, 1 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W17[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDiamond", -1, 3 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaper", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W18[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNano", -1, 2 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W19[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W20[] = { { "ZombieNormal", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieDiamond", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieLadderFB", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieMagnetron", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L136_W21[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieDiamond", -1, 2 }, { "ZombieNano", -1, 2 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieMagnetron", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L136_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L024_W1, 2, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L136_W4, 3, 0 },
	{ CH_L136_W5, 3, 0 },
	{ CH_L136_W6, 3, 0 },
	{ CH_L136_W7, 4, 0 },
	{ CH_L136_W8, 4, 0 },
	{ CH_L136_W9, 5, 0 },
	{ CH_L136_W10, 4, 0 },
	{ CH_L136_W11, 6, 0 },
	{ CH_L136_W12, 5, 0 },
	{ CH_L136_W13, 5, 0 },
	{ CH_L136_W14, 7, 0 },
	{ CH_L136_W15, 6, 0 },
	{ CH_L136_W16, 7, 0 },
	{ CH_L136_W17, 5, 0 },
	{ CH_L136_W18, 6, 0 },
	{ CH_L136_W19, 6, 0 },
	{ CH_L136_W20, 7, 0 },
	{ CH_L136_W21, 7, 0 },
};

/* ---- [137] 基因寒冰菇 挑战 6 | Challenge_Level_Diamond13_6 | Choose | FrontlawnNight | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L137_W1[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W3[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W4[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W5[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W6[] = { { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W7[] = { { "ZombieNormal", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombieFootball", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W8[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieBossDave", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W9[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W10[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W11[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W12[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W13[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W14[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W15[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W16[] = { { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W17[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W18[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W19[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W20[] = { { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W21[] = { { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombiePaper", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W22[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W23[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W24[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W25[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W26[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W27[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L137_W28[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieShieldArmor", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieLadderPult", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieFootball", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L137_WAVES[] = {
	{ CH_L137_W1, 2, 0 },
	{ CH_L135_W4, 2, 0 },
	{ CH_L137_W3, 3, 0 },
	{ CH_L137_W4, 3, 0 },
	{ CH_L137_W5, 4, 0 },
	{ CH_L137_W6, 4, 0 },
	{ CH_L137_W7, 6, 0 },
	{ CH_L137_W8, 7, 0 },
	{ CH_L137_W9, 9, 0 },
	{ CH_L137_W10, 8, 0 },
	{ CH_L137_W11, 9, 0 },
	{ CH_L137_W12, 8, 0 },
	{ CH_L137_W13, 9, 0 },
	{ CH_L137_W14, 12, 0 },
	{ CH_L137_W15, 10, 0 },
	{ CH_L137_W16, 12, 0 },
	{ CH_L137_W17, 11, 0 },
	{ CH_L137_W18, 12, 0 },
	{ CH_L137_W19, 13, 0 },
	{ CH_L137_W20, 15, 0 },
	{ CH_L137_W21, 18, 0 },
	{ CH_L137_W22, 12, 0 },
	{ CH_L137_W23, 11, 0 },
	{ CH_L137_W24, 12, 0 },
	{ CH_L137_W25, 13, 0 },
	{ CH_L137_W26, 14, 0 },
	{ CH_L137_W27, 16, 0 },
	{ CH_L137_W28, 17, 0 },
};

/* ---- [138] 魔方盒子 挑战 1 | Challenge_Level_Diamond14_1 | Preset | Backyard | 14 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L138_W1[] = { { "ZombieDuck", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W3[] = { { "ZombieDuck", -1, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W6[] = { { "ZombieDuck", -1, 2 }, { "ZombieDolphinrider", 3, 1 }, { "ZombiePolevaulter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W7[] = { { "ZombieDolphinrider", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W8[] = { { "ZombieDuck", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W9[] = { { "ZombieDiamond", -1, 2 }, { "ZombieJacksonX", -1, 1 }, { "ZombieBalloonColourCone", -1, 2 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W10[] = { { "ZombieDuck", -1, 4 }, { "ZombieBalloonColourCone", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W11[] = { { "ZombieDuck", 1, 2 }, { "ZombieDuck", -1, 4 }, { "ZombieDuck", -1, 2 }, { "ZombieDuck", -1, 2 }, { "ZombieDolphinrider", -1, 2 }, { "ZombieJacksonX", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W12[] = { { "ZombieDuck", -1, 4 }, { "ZombieDuck", -1, 2 }, { "ZombieDiamond", -1, 3 }, { "ZombieDolphinrider", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W13[] = { { "ZombieDuck", -1, 4 }, { "ZombieDuck", -1, 2 }, { "ZombieDiamond", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L138_W14[] = { { "ZombieDiamond", -1, 3 }, { "ZombieJacksonX", -1, 3 }, { "ZombieDuck", -1, 5 }, { "ZombieBalloonColourCone", -1, 4 }, { "ZombieDolphinrider", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L138_WAVES[] = {
	{ CH_L138_W1, 1, 0 },
	{ CH_L138_W1, 1, 0 },
	{ CH_L138_W3, 2, 0 },
	{ CH_L043_W1, 1, 0 },
	{ CH_L043_W1, 1, 0 },
	{ CH_L138_W6, 3, 0 },
	{ CH_L138_W7, 3, 0 },
	{ CH_L138_W8, 2, 0 },
	{ CH_L138_W9, 4, 0 },
	{ CH_L138_W10, 4, 0 },
	{ CH_L138_W11, 6, 0 },
	{ CH_L138_W12, 4, 0 },
	{ CH_L138_W13, 3, 0 },
	{ CH_L138_W14, 5, 0 },
};
static const char *const CH_L138_CARDS[] = { "PlantCubeBox", "PlantCubeBox", "PlantCubeBox", "PlantSunMine", "PlantSunFlower", "PlantGarlic", "PlantPeaLilyPad", "PlantSunBean", "PlantSpringFumeShroom", "PlantCoffeebean", "PlantTanglekelpH", "PlantHypnoShroom", "PlantJalapeno", "PlantThreeCornpult", "PlantSquidGloomShroom" };

/* ---- [139] 魔方盒子 挑战 2 | Challenge_Level_Diamond14_2 | Choose | LaboratoryRuins | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L139_W6[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W8[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePogoJackson", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W9[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W10[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieRobot", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W11[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W12[] = { { "ZombieAngel", -1, 1 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieRobot", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W13[] = { { "ZombieAngel", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W14[] = { { "ZombiePogoJackson", -1, 2 }, { "ZombieRobot", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W15[] = { { "ZombieAngel", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieRobot", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W16[] = { { "ZombieRobot", -1, 3 }, { "ZombiePogoJackson", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W17[] = { { "ZombiePogoJackson", -1, 3 }, { "ZombieRobot", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W18[] = { { "ZombieRobot", -1, 3 }, { "ZombiePogoJackson", -1, 3 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieAngel", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W19[] = { { "ZombieAngel", -1, 2 }, { "ZombieRobot", -1, 3 }, { "ZombiePogoJackson", -1, 4 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungiSP", -1, 1 }, { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W20[] = { { "ZombiePogoJackson", -1, 5 }, { "ZombieRobot", -1, 3 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieAngel", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L139_W21[] = { { "ZombieRobot", -1, 3 }, { "ZombiePogoJackson", -1, 5 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieAngel", -1, 3 }, { "ZombieNormalCone", -1, 3 }, { "ZombieBungiSP", -1, 1 }, { "ZombieBungiSP", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L139_WAVES[] = {
	{ CH_L003_W1, 1, 0 },
	{ CH_L000_W1, 1, 0 },
	{ CH_L024_W2, 2, 0 },
	{ CH_L000_W6, 2, 0 },
	{ CH_L078_W3, 2, 0 },
	{ CH_L139_W6, 2, 0 },
	{ CH_L133_W6, 2, 0 },
	{ CH_L139_W8, 3, 0 },
	{ CH_L139_W9, 3, 0 },
	{ CH_L139_W10, 3, 0 },
	{ CH_L139_W11, 4, 0 },
	{ CH_L139_W12, 4, 0 },
	{ CH_L139_W13, 5, 0 },
	{ CH_L139_W14, 5, 0 },
	{ CH_L139_W15, 5, 0 },
	{ CH_L139_W16, 6, 0 },
	{ CH_L139_W17, 5, 0 },
	{ CH_L139_W18, 6, 0 },
	{ CH_L139_W19, 7, 0 },
	{ CH_L139_W20, 5, 0 },
	{ CH_L139_W21, 7, 0 },
};
static const char *const CH_L139_CARDS[] = { "PlantCubeBox" };

/* ---- [140] 魔方盒子 挑战 3 | Challenge_Level_Diamond14_3 | Preset | FrontlawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L140_W2[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieBalloonColour", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W4[] = { { "ZombieNormal", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W5[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormal", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W6[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W7[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 1 }, { "ZombieLadder", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W8[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W9[] = { { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W10[] = { { "ZombieLadder", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W11[] = { { "ZombieNormalScreendoor", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieJackGene", 3, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W12[] = { { "ZombieLadder", -1, 1 }, { "ZombieBalloonColour", -1, 1 }, { "ZombieNormalCone", -1, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W13[] = { { "ZombieLadder", -1, 1 }, { "ZombieNormalScreendoor", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W14[] = { { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalCone", -1, 3 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalBucket", -1, 1 }, { "ZombieNormal", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W15[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", 5, 1 }, { "ZombiePaper", 5, 1 }, { "ZombieNormalScreendoor", 4, 1 }, { "ZombieNormalBucket", 4, 1 }, { "ZombiePaper", 2, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W16[] = { { "ZombieBalloonColour", -1, 2 }, { "ZombieNormalCone", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieJackGene", 3, 1 }, { "ZombieLadder", -1, 1 }, { "ZombieNormal", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W17[] = { { "ZombieNormalCone", -1, 1 }, { "ZombieLadder", -1, 2 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W18[] = { { "ZombieBalloonColour", -1, 2 }, { "ZombieLadder", -1, 1 }, { "ZombieNormalCone", -1, 4 }, { "ZombiePaper", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W19[] = { { "ZombieBalloonColour", -1, 1 }, { "ZombieJackGene", 1, 1 }, { "ZombieNormalScreendoor", 4, 1 }, { "ZombieNormalScreendoor", 2, 1 }, { "ZombieNormal", 4, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieLadder", 1, 1 }, { "ZombiePaper", 2, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W20[] = { { "ZombieBalloonColour", -1, 2 }, { "ZombieLadder", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombiePaper", -1, 2 }, { "ZombieNormalScreendoor", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L140_W21[] = { { "ZombieLadder", 2, 1 }, { "ZombieLadder", 4, 1 }, { "ZombieJackGene", 3, 1 }, { "ZombieBalloonColour", 1, 1 }, { "ZombieBalloonColour", 5, 1 }, { "ZombiePaper", 3, 1 }, { "ZombieNormalScreendoor", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L140_WAVES[] = {
	{ CH_L000_W1, 1, 0 },
	{ CH_L140_W2, 2, 0 },
	{ CH_L039_W3, 2, 0 },
	{ CH_L140_W4, 2, 0 },
	{ CH_L140_W5, 3, 0 },
	{ CH_L140_W6, 3, 0 },
	{ CH_L140_W7, 4, 0 },
	{ CH_L140_W8, 4, 0 },
	{ CH_L140_W9, 5, 0 },
	{ CH_L140_W10, 5, 0 },
	{ CH_L140_W11, 4, 0 },
	{ CH_L140_W12, 6, 0 },
	{ CH_L140_W13, 5, 0 },
	{ CH_L140_W14, 5, 0 },
	{ CH_L140_W15, 6, 0 },
	{ CH_L140_W16, 6, 0 },
	{ CH_L140_W17, 4, 0 },
	{ CH_L140_W18, 4, 0 },
	{ CH_L140_W19, 8, 0 },
	{ CH_L140_W20, 5, 0 },
	{ CH_L140_W21, 8, 0 },
};
static const char *const CH_L140_CARDS[] = { "PlantCubeBox", "PlantSunPot", "PlantScaredySunShroom", "PlantCabbagepult", "PlantThreeCornpult", "PlantCabbageCob", "PlantCabbageCobX", "PlantIceShroom", "PlantSunMine", "PlantCoffeeBlover" };

/* ---- [141] 魔方盒子 挑战 4 | Challenge_Level_Diamond14_4 | Choose | BackyardNightFull | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L141_W1[] = { { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W3[] = { { "ZombieSnorkle", -1, 3 }, { "ZombieNormal", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W4[] = { { "ZombieSnorkle", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W5[] = { { "ZombieSnorkle", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W6[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormal", -1, 2 }, { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W7[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W8[] = { { "ZombieFootballBlack", -1, 1 }, { "ZombieNormalCone", -1, 2 }, { "ZombieSnorkle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W9[] = { { "ZombieDolphiSNHelmet", -1, 1 }, { "ZombieNormalCone", -1, 3 }, { "ZombieSnorkle", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W10[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieSnorkle", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W11[] = { { "ZombieCat", -1, 2 }, { "ZombieNormalCone", -1, 1 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphiSNHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W12[] = { { "ZombieDolphiSNHelmet", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W13[] = { { "ZombieFootballBlack", -1, 3 }, { "ZombieDolphiSNHelmet", -1, 1 }, { "ZombieSnorkle", -1, 2 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W14[] = { { "ZombieCat", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDolphiSNHelmet", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W15[] = { { "ZombieNormalCone", -1, 4 }, { "ZombieDolphiSNHelmet", -1, 1 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieSnorkle", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W16[] = { { "ZombieDolphiSNHelmet", -1, 2 }, { "ZombieDolphinriderGatlingPea", -1, 2 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieSnorkle", -1, 3 }, { "ZombieCat", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W17[] = { { "ZombieCat", -1, 3 }, { "ZombieDolphinriderGatlingPea", -1, 3 }, { "ZombieFootballGargantuarBlackWhiteEyes", -1, 1 }, { "ZombieDolphiSNHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W18[] = { { "ZombieCat", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDolphiSNHelmet", -1, 2 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphinriderGatlingPea", -1, 1 }, { "ZombieFootballBlack", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W19[] = { { "ZombieFootballGargantuarBlackWhiteEyes", -1, 1 }, { "ZombieCat", -1, 2 }, { "ZombieDolphinriderGatlingPea", -1, 2 }, { "ZombieDolphiSNHelmet", -1, 1 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W20[] = { { "ZombieDolphiSNHelmet", -1, 2 }, { "ZombieCat", -1, 3 }, { "ZombieSnorkle", -1, 3 }, { "ZombieFootballGargantuarBlackWhiteEyes", -1, 1 }, { "ZombieFootballBlack", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W21[] = { { "ZombieFootballGargantuarBlackWhiteEyes", -1, 2 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieCat", -1, 2 }, { "ZombieDolphinriderGatlingPea", -1, 3 }, { "ZombieNormalCone", -1, 4 }, { "ZombieSnorkle", -1, 3 }, { "ZombieDolphiSNHelmet", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W22[] = { { "ZombieDolphiSNHelmet", -1, 3 }, { "ZombieFootballGargantuarBlackWhiteEyes", -1, 1 }, { "ZombieDolphinriderGatlingPea", -1, 3 }, { "ZombieCat", -1, 2 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W23[] = { { "ZombieCat", -1, 4 }, { "ZombieFootballGargantuarBlackWhiteEyes", -1, 2 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieDolphiSNHelmet", -1, 3 }, { "ZombieNormalCone", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W24[] = { { "ZombieCat", -1, 1 }, { "ZombieDolphiSNHelmet", -1, 3 }, { "ZombieDolphinriderGatlingPea", -1, 4 }, { "ZombieDolphiSNHelmet", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W25[] = { { "ZombieCat", -1, 2 }, { "ZombieDolphinriderGatlingPea", -1, 3 }, { "ZombieSeaDemon", -1, 1 }, { "ZombieFootballGargantuarBlackWhiteEyes", -1, 2 }, { "ZombieNormalCone", -1, 5 }, { "ZombieDolphiSNHelmet", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W26[] = { { "ZombieFootballBlack", -1, 2 }, { "ZombieDolphinriderGatlingPea", -1, 3 }, { "ZombieCat", -1, 3 }, { "ZombieDolphiSNHelmet", -1, 3 }, { "ZombieSnorkle", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W27[] = { { "ZombieFootballGargantuarBlackWhiteEyes", -1, 2 }, { "ZombieSeaDemon", -1, 2 }, { "ZombieCat", -1, 4 }, { "ZombieDolphinriderGatlingPea", -1, 2 }, { "ZombieSnorkle", -1, 5 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieDolphiSNHelmet", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L141_W28[] = { { "ZombieFootballGargantuarBlackWhiteEyes", -1, 1 }, { "ZombieCat", -1, 5 }, { "ZombieDolphinriderGatlingPea", -1, 3 }, { "ZombieSnorkle", -1, 5 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieDolphiSNHelmet", -1, 3 }, { "ZombieNormalCone", -1, 4 } };
static const TowerDefenseLevelWaveConfig CH_L141_WAVES[] = {
	{ CH_L141_W1, 1, 0 },
	{ CH_L039_W3, 2, 0 },
	{ CH_L141_W3, 2, 0 },
	{ CH_L141_W4, 2, 0 },
	{ CH_L141_W5, 2, 0 },
	{ CH_L141_W6, 3, 0 },
	{ CH_L141_W7, 3, 0 },
	{ CH_L141_W8, 3, 0 },
	{ CH_L141_W9, 3, 0 },
	{ CH_L141_W10, 3, 0 },
	{ CH_L141_W11, 4, 0 },
	{ CH_L141_W12, 4, 0 },
	{ CH_L141_W13, 4, 0 },
	{ CH_L141_W14, 5, 0 },
	{ CH_L141_W15, 4, 0 },
	{ CH_L141_W16, 6, 0 },
	{ CH_L141_W17, 4, 0 },
	{ CH_L141_W18, 6, 0 },
	{ CH_L141_W19, 5, 0 },
	{ CH_L141_W20, 5, 0 },
	{ CH_L141_W21, 7, 0 },
	{ CH_L141_W22, 5, 0 },
	{ CH_L141_W23, 5, 0 },
	{ CH_L141_W24, 5, 0 },
	{ CH_L141_W25, 6, 0 },
	{ CH_L141_W26, 5, 0 },
	{ CH_L141_W27, 7, 0 },
	{ CH_L141_W28, 7, 0 },
};

/* ---- [142] 魔方盒子 挑战 5 | Challenge_Level_Diamond14_5 | Choose | TreasureIslandFrontLawnNight | 21 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L142_W1[] = { { "ZombieImpBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W2[] = { { "ZombieImpBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W4[] = { { "ZombieImpBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W5[] = { { "ZombieDiamond", -1, 1 }, { "ZombieImpBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W7[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W8[] = { { "ZombieNormalBucket", -1, 2 }, { "ZombieDiamond", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W9[] = { { "ZombieNormalBucket", -1, 3 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W10[] = { { "ZombieDiamond", -1, 2 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W11[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W12[] = { { "ZombieLadderFB", -1, 1 }, { "ZombieNormalBucket", -1, 2 }, { "ZombieNormalCone", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W14[] = { { "ZombieCaptain", -1, 1 }, { "ZombieDiamond", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W15[] = { { "ZombieLadderFB", -1, 1 }, { "ZombieDiamond", -1, 2 }, { "ZombieNormalCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W16[] = { { "ZombiePaperball", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieNormalCone", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W17[] = { { "ZombieLadderFB", -1, 2 }, { "ZombieCaptain", -1, 2 }, { "ZombieAxe", -1, 1 }, { "ZombieDiamond", -1, 1 }, { "ZombieBalloonJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W18[] = { { "ZombieAxe", -1, 2 }, { "ZombieGargantuarDiamond", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieDiamond", -1, 1 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W19[] = { { "ZombieGargantuarDiamond", -1, 1 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaperball", -1, 2 }, { "ZombieAxe", -1, 1 }, { "ZombieCaptain", -1, 2 }, { "ZombieBalloonJackson", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W20[] = { { "ZombieDiamond", -1, 2 }, { "ZombieLadderFB", -1, 2 }, { "ZombiePaperball", -1, 3 }, { "ZombieAxe", -1, 2 }, { "ZombieNormalBucket", -1, 3 }, { "ZombieCaptain", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L142_W21[] = { { "ZombieCaptain", -1, 2 }, { "ZombieGargantuarDiamond", -1, 2 }, { "ZombieLadderFB", -1, 1 }, { "ZombiePaperball", -1, 2 }, { "ZombieBalloonJackson", -1, 1 }, { "ZombieDiamond", -1, 2 }, { "ZombieAxe", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L142_WAVES[] = {
	{ CH_L142_W1, 1, 0 },
	{ CH_L142_W2, 1, 0 },
	{ CH_L142_W2, 1, 0 },
	{ CH_L142_W4, 1, 0 },
	{ CH_L142_W5, 2, 0 },
	{ CH_L142_W4, 1, 0 },
	{ CH_L142_W7, 2, 0 },
	{ CH_L142_W8, 2, 0 },
	{ CH_L142_W9, 2, 0 },
	{ CH_L142_W10, 2, 0 },
	{ CH_L142_W11, 2, 0 },
	{ CH_L142_W12, 3, 0 },
	{ CH_L142_W7, 2, 0 },
	{ CH_L142_W14, 3, 0 },
	{ CH_L142_W15, 3, 0 },
	{ CH_L142_W16, 3, 0 },
	{ CH_L142_W17, 5, 0 },
	{ CH_L142_W18, 5, 0 },
	{ CH_L142_W19, 6, 0 },
	{ CH_L142_W20, 6, 0 },
	{ CH_L142_W21, 7, 0 },
};

/* ---- [143] 魔方盒子 挑战 6 | Challenge_Level_Diamond14_6 | Preset | Frontlawn | 28 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L143_W2[] = { { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalPeaShooter", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W3[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W4[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalFirenut", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W5[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 2 }, { "ZombieNormalFirenut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W6[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalFirenut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W7[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalCobCannon", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W8[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalMelonpult", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W9[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalMelonpult", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W10[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W11[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 3 }, { "ZombieFootballFumeShroom", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W12[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 3 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 3 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W13[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalWallnutABC", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W14[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalPeaShooterSingle", -1, 4 }, { "ZombieNormalFirenut", -1, 3 }, { "ZombieNormalMelonpult", -1, 4 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W15[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 4 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieZamboniGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W16[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 3 }, { "ZombieFootballFumeShroom", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W17[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 5 }, { "ZombieFootballFumeShroom", -1, 2 }, { "ZombieNormalMelonpult", -1, 4 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W18[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 3 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalMelonpult", -1, 3 }, { "ZombieNormalWildPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W19[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 4 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalWildPea", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 3 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W20[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieFootballFumeShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W21[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 4 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieFootballFumeShroom", -1, 3 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W22[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalIcenut", -1, 5 }, { "ZombieNormalWallnutABC", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 3 }, { "ZombieNormalCobCannon", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W23[] = { { "ZombieNormalPeaShooter", -1, 3 }, { "ZombieNormalSnowPea", -1, 4 }, { "ZombieNormalIcenut", -1, 4 }, { "ZombieZamboniGatlingPea", -1, 4 }, { "ZombieFootballFumeShroom", -1, 3 }, { "ZombieNormalCobCannon", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W24[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 5 }, { "ZombieZamboniGatlingPea", -1, 3 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalWildPea", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W25[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 4 }, { "ZombieNormalMelonpult", -1, 5 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalWildPea", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W26[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 3 }, { "ZombieNormalCobCannon", -1, 2 }, { "ZombieNormalWallnutABC", -1, 2 }, { "ZombieNormalWildPea", -1, 2 }, { "ZombieFootballFumeShroom", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W27[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 3 }, { "ZombieFootballFumeShroom", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 4 }, { "ZombieNormalMelonpult", -1, 5 } };
static const TowerDefenseLevelSpawnConfig CH_L143_W28[] = { { "ZombieNormalPeaShooter", -1, 2 }, { "ZombieNormalSnowPea", -1, 3 }, { "ZombieNormalIcenut", -1, 5 }, { "ZombieFootballFumeShroom", -1, 3 }, { "ZombieZamboniGatlingPea", -1, 2 }, { "ZombieNormalWildPea", -1, 4 }, { "ZombieNormalCobCannon", -1, 3 } };
static const TowerDefenseLevelWaveConfig CH_L143_WAVES[] = {
	{ CH_L120_W3, 1, 0 },
	{ CH_L143_W2, 2, 0 },
	{ CH_L143_W3, 2, 0 },
	{ CH_L143_W4, 3, 0 },
	{ CH_L143_W5, 3, 0 },
	{ CH_L143_W6, 3, 0 },
	{ CH_L143_W7, 5, 0 },
	{ CH_L143_W8, 4, 0 },
	{ CH_L143_W9, 4, 0 },
	{ CH_L143_W10, 6, 0 },
	{ CH_L143_W11, 5, 0 },
	{ CH_L143_W12, 6, 0 },
	{ CH_L143_W13, 5, 0 },
	{ CH_L143_W14, 7, 0 },
	{ CH_L143_W15, 5, 0 },
	{ CH_L143_W16, 5, 0 },
	{ CH_L143_W17, 6, 0 },
	{ CH_L143_W18, 6, 0 },
	{ CH_L143_W19, 7, 0 },
	{ CH_L143_W20, 6, 0 },
	{ CH_L143_W21, 7, 0 },
	{ CH_L143_W22, 6, 0 },
	{ CH_L143_W23, 6, 0 },
	{ CH_L143_W24, 6, 0 },
	{ CH_L143_W25, 6, 0 },
	{ CH_L143_W26, 7, 0 },
	{ CH_L143_W27, 6, 0 },
	{ CH_L143_W28, 7, 0 },
};
/* v306：卡池原本 16 张正好顶满 APP_MAX_SEEDS / CHB_MAX_CARDS，而
 * PlantFumeShroomC 从本轮起必须坐大喷菇底座 —— chb_augment_cards() 在
 * m==room 时补不进卡，这张卡会在本关永远种不下去。把重复的一张
 * PlantCubeBox 换成底座 PlantFumeShroom，卡数不变、补卡判据直接满足。 */
static const char *const CH_L143_CARDS[] = { "PlantFumeShroom", "PlantCubeBox", "PlantCoffeebean", "PlantIceCactus", "PlantFumeShroomC", "PlantTabooBean", "PlantPeaPot", "PlantPotQX", "PlantCoffeeBlover", "PlantWallnut", "PlantWallnut", "PlantGarlic", "PlantCaltropSnow", "PlantIceSquash", "PlantCherryBomb", "PlantSnowBlover" };

/* ---- [144] 魅惑花盆 | HybridPark_Level1_1 | Preset | FrontlawnNightEmpty | 18 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L144_W6[] = { { "ZombieFootballBlack", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L144_W13[] = { { "ZombieNormalWallnutABC", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L144_W18[] = { { "ZombiePolestriker", -1, 1 } };
static const TowerDefenseLevelWaveConfig CH_L144_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L144_W6, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L144_W6, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L144_W13, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L059_W5, 1, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L144_W18, 1, 0 },
};
static const char *const CH_L144_CARDS[] = { "PlantHypnoPot", "PlantPuffPot", "PlantSunPot", "PlantPeaPot", "PlantCatPot", "PlantPotSpike", "PlantPotGarlic", "PlantSunBean", "PlantCherryPea", "PlantMagicBean" };

/* ---- [145] 海叶伞 | HybridPark_Level1_2 | Preset | BackyardNightFull | 18 波 ---- */
static const TowerDefenseLevelWaveConfig CH_L145_WAVES[] = {
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
	{ CH_L035_W1, 0, 0 },
};
static const char *const CH_L145_CARDS[] = { "PlantSunPad", "PlantJalaSunShroom", "PlantSunBean", "PlantSealeaf", "PlantSeaShroom", "PlantIceSeaShroom", "PlantFumeSeaShroom", "PlantSWC", "PlantTanglekelp", "PlantTanglekelpH", "PlantSeaStar" };

/* ---- [146] 大蒜火炬树桩 | HybridPark_Level1_3 | Preset | Frontlawn | 18 波 ---- */
static const TowerDefenseLevelSpawnConfig CH_L146_W2[] = { { "ZombieNormalCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W3[] = { { "ZombiePolevaulterCone", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W4[] = { { "ZombieNormalWallnut", -1, 2 }, { "ZombieFootball", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W5[] = { { "ZombiePolevaulterCone", -1, 3 }, { "ZombieYetiFootball", -1, 2 }, { "ZombieNormalBucket", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W6[] = { { "ZombieGargantuar", -1, 1 }, { "ZombieNormal", -1, 3 }, { "ZombieNormalWallnut", -1, 2 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W7[] = { { "ZombieFootball", -1, 2 }, { "ZombieFootballBlack", -1, 1 }, { "ZombieYetiFootball", -1, 3 }, { "ZombieNormalBucket", -1, 4 }, { "ZombiePolevaulterCone", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W8[] = { { "ZombieGargantuar", -1, 2 }, { "ZombieNormalWallnut", -1, 2 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieLadderFB", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W9[] = { { "ZombieLadderFB", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieYetiFootball", -1, 3 }, { "ZombiePolevaulterCone", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W11[] = { { "ZombieLadderFB", -1, 2 }, { "ZombieNormalWallnut", -1, 3 }, { "ZombieYetiFootball", -1, 4 }, { "ZombiePolevaulterCone", -1, 4 }, { "ZombieFootballBlack", -1, 2 }, { "ZombieZamboni", -1, 2 }, { "ZombieGargantuarBucket", -1, 1 }, { "ZombieJacksonBlackHelmet", -1, 1 }, { "ZombieDiamond", -1, 3 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W13[] = { { "ZombieLadderFB", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieYetiFootball", -1, 6 }, { "ZombiePolevaulterCone", -1, 6 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieZamboni", -1, 4 }, { "ZombieGargantuarBucket", -1, 2 }, { "ZombieJacksonBlackHelmet", -1, 2 }, { "ZombieDiamond", -1, 4 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W16[] = { { "ZombieLadderFB", -1, 3 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieYetiFootball", -1, 6 }, { "ZombiePolevaulterCone", -1, 6 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieZamboni", -1, 4 }, { "ZombieGargantuarBucket", -1, 2 }, { "ZombieJacksonBlackHelmet", -1, 2 }, { "ZombieDiamond", -1, 4 }, { "ZombieGargantuarDiamond", -1, 1 } };
static const TowerDefenseLevelSpawnConfig CH_L146_W18[] = { { "ZombieLadderFB", -1, 5 }, { "ZombieNormalWallnut", -1, 4 }, { "ZombieYetiFootball", -1, 6 }, { "ZombiePolevaulterCone", -1, 6 }, { "ZombieFootballBlack", -1, 4 }, { "ZombieZamboni", -1, 4 }, { "ZombieGargantuarBucket", -1, 2 }, { "ZombieJacksonBlackHelmet", -1, 2 }, { "ZombieDiamond", -1, 4 }, { "ZombieGargantuarDiamond", -1, 2 } };
static const TowerDefenseLevelWaveConfig CH_L146_WAVES[] = {
	{ CH_L002_W1, 1, 0 },
	{ CH_L146_W2, 2, 0 },
	{ CH_L146_W3, 2, 0 },
	{ CH_L146_W4, 2, 0 },
	{ CH_L146_W5, 3, 0 },
	{ CH_L146_W6, 3, 0 },
	{ CH_L146_W7, 5, 0 },
	{ CH_L146_W8, 4, 0 },
	{ CH_L146_W9, 7, 0 },
	{ CH_L146_W9, 7, 0 },
	{ CH_L146_W11, 9, 0 },
	{ CH_L146_W11, 9, 0 },
	{ CH_L146_W13, 9, 0 },
	{ CH_L146_W13, 9, 0 },
	{ CH_L146_W13, 9, 0 },
	{ CH_L146_W16, 10, 0 },
	{ CH_L146_W16, 10, 0 },
	{ CH_L146_W18, 10, 0 },
};
static const char *const CH_L146_CARDS[] = { "PlantSunShroom", "PlantSunPot", "PlantCoffeebeanSale", "PlantThreePeaterG", "PlantSunMine", "PlantWildPea", "PlantCoffeeBlover", "PlantPumpkinPea", "PlantImitaterW", "PlantSunBomb", "PlantGarlicWood", "PlantMagnetBomb", "PlantDisguiserSunFlower" };

static const TowerDefenseLevelConfig CHALLENGE_LEVELS[] = {
	/* [0] 向日葵女王 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level1_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L000_WAVES, 21 } },
	/* [1] 向日葵女王 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level1_2", "FrontlawnCold", "Frontlawn", "GeneralPlant",
	  { 1, 600.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L001_WAVES, 21 } },
	/* [2] 向日葵女王 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level1_3", "Roof", "Roof", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L002_WAVES, 28 } },
	/* [3] 狂野机枪射手 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level2_1", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L003_WAVES, 21 } },
	/* [4] 狂野机枪射手 挑战 2 */
	{ 0, 0x3F, 0x3F, "Challenge_Level2_2", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L004_WAVES, 28 } },
	/* [5] 狂野机枪射手 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level2_3", "FrontlawnBig", "FireMode", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.4500f, 0.5000f, 6.0000f, 10.0000f, 25.0000f,
	    CH_L005_WAVES, 60 } },
	/* [6] 高冰果 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level3_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L006_WAVES, 30 } },
	/* [7] 高冰果 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level3_1D", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L007_WAVES, 30 } },
	/* [8] 高冰果 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level3_2", "FrontlawnNightCold", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L008_WAVES, 30 } },
	/* [9] 高冰果 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level3_2D", "FrontlawnNightCold", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L009_WAVES, 30 } },
	/* [10] 高冰果 挑战 3 */
	{ 0, 0x3F, 0x3F, "Challenge_Level3_3", "BackyardFull", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L010_WAVES, 30 } },
	/* [11] 高冰果 挑战 3 */
	{ 0, 0x3F, 0x3F, "Challenge_Level3_3D", "BackyardFull", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L011_WAVES, 30 } },
	/* [12] 汉堡射手 挑战 1 */
	{ 0, 0x3F, 0x3F, "Challenge_Level4_1", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L012_WAVES, 30 } },
	/* [13] 汉堡射手 挑战 1 */
	{ 0, 0x3F, 0x3F, "Challenge_Level4_1D", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L013_WAVES, 30 } },
	/* [14] 汉堡射手 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level4_2", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L014_WAVES, 30 } },
	/* [15] 汉堡射手 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level4_2D", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L015_WAVES, 30 } },
	/* [16] 汉堡射手 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level4_3", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L016_WAVES, 30 } },
	/* [17] 汉堡射手 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level4_3D", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L017_WAVES, 30 } },
	/* [18] 热狗射手 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level5_1", "FrontlawnNightBig", "UltimateBattle", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L018_WAVES, 30 } },
	/* [19] 热狗射手 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level5_2", "FrontlawnNightCold", "FrontlawnNight", "GeneralPlant",
	  { 1, 1500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L019_WAVES, 30 } },
	/* [20] 热狗射手 挑战 3 */
	{ 0, 0x3F, 0x3F, "Challenge_Level5_3", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L020_WAVES, 30 } },
	/* [21] 毁灭加农炮 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level6_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.1500f, 0.2000f, 20.0000f, 15.0000f, 20.0000f,
	    CH_L021_WAVES, 30 } },
	/* [22] 毁灭加农炮 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level6_2", "FrontlawnBig", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L022_WAVES, 30 } },
	/* [23] 毁灭加农炮 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level6_3", "FrontlawnNight", "FrontlawnNight", "GeneralPlantNoSun",
	  { 0, 8000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L023_WAVES, 21 } },
	/* [24] 豌豆大炮 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level7_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L024_WAVES, 21 } },
	/* [25] 豌豆大炮 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level7_2", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 100.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L025_WAVES, 14 } },
	/* [26] 豌豆大炮 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level7_3", "FrontlawnBig", "Frontlawn", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L026_WAVES, 21 } },
	/* [27] 冰瓜香蒲 挑战 1 */
	{ 0, 0x3F, 0x3F, "Challenge_Level8_1", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 600.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L027_WAVES, 21 } },
	/* [28] 冰瓜香蒲 挑战 2 */
	{ 0, 0x3F, 0x3F, "Challenge_Level8_2", "BackyardFull", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L028_WAVES, 21 } },
	/* [29] 冰瓜香蒲 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level8_3", "FrontlawnCold", "UltimateBattle", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L029_WAVES, 28 } },
	/* [30] 至尊VIP坚果 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level9_1", "TreasureIslandFrontLawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L030_WAVES, 21 } },
	/* [31] 至尊VIP坚果 挑战 2 */
	{ 0, 0x3F, 0x3F, "Challenge_Level9_2", "TreasureIslandBackyard", "UltimateBattle", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L031_WAVES, 21 } },
	/* [32] 至尊VIP坚果 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level9_3", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L032_WAVES, 14 } },
	/* [33] 黄油忧郁菇 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level10_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L033_WAVES, 21 } },
	/* [34] 黄油忧郁菇 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level10_2", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L034_WAVES, 14 } },
	/* [35] 黄油忧郁菇 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level10_3", "FrontlawnThreePart", "Frontlawn", "GeneralPlantNoLeaf",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L035_WAVES, 21 } },
	/* [36] 雷果子 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level11_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L036_WAVES, 21 } },
	/* [37] 雷果子 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level11_2", "Chess", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 5.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    CH_L037_WAVES, 20 } },
	/* [38] 雷果子 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level11_3", "Vampire", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L038_WAVES, 21 } },
	/* [39] 浴火三线射手 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level12_1", "FrontlawnCold", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L039_WAVES, 21 } },
	/* [40] 浴火三线射手 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level12_2", "FrontlawnNightCold", "FrontlawnNight", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L040_WAVES, 21 } },
	/* [41] 浴火三线射手 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level12_3", "FrontlawnColdBig", "UltimateBattle", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L041_WAVES, 28 } },
	/* [42] 猫猫星机枪 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level13_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L042_WAVES, 21 } },
	/* [43] 猫猫星机枪 挑战 2 */
	{ 0, 0x3F, 0x3F, "Challenge_Level13_2", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L043_WAVES, 21 } },
	/* [44] 猫猫星机枪 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level13_3", "Heaven", "Loonboon", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L044_WAVES, 21 } },
	/* [45] 黄金西瓜投手 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level14_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalCone", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L045_WAVES, 21 } },
	/* [46] 黄金西瓜投手 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level14_2", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.4000f, 0.4000f, 15.0000f, 5.0000f, 15.0000f,
	    CH_L046_WAVES, 20 } },
	/* [47] 黄金西瓜投手 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level14_3", "Heaven", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L047_WAVES, 24 } },
	/* [48] 大王钢齿花 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level15_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L048_WAVES, 21 } },
	/* [49] 大王钢齿花 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level15_2", "FrontlawnThreePart", "Roof", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L049_WAVES, 21 } },
	/* [50] 大王钢齿花 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level15_3", "FrontlawnBig", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L050_WAVES, 21 } },
	/* [51] 寒冰加农炮 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level16_1", "FrontlawnNightCold", "Frontlawn", "GeneralPlant",
	  { 0, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 4.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L051_WAVES, 12 } },
	/* [52] 寒冰加农炮 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level16_2", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L052_WAVES, 28 } },
	/* [53] 寒冰加农炮 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level16_3", "FrontlawnNightCold", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 4.0000f, 0.3000f, 0.1500f, 20.0000f, 20.0000f, 25.0000f,
	    CH_L053_WAVES, 12 } },
	/* [54] 骄阳仙人掌 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level17_1", "FrontlawnCold", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L054_WAVES, 21 } },
	/* [55] 骄阳仙人掌 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level17_2", "FrontlawnBig", "Frontlawn", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L055_WAVES, 28 } },
	/* [56] 骄阳仙人掌 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level17_3", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 0, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    CH_L056_WAVES, 21 } },
	/* [57] 僵尸加农炮 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level18_1", "UndeadVillageLawn", "FrontlawnNight", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L057_WAVES, 14 } },
	/* [58] 僵尸加农炮 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level18_2", "UndeadVillageHalfLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L058_WAVES, 21 } },
	/* [59] 僵尸加农炮 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level18_3", "UndeadVillageEmpty", "FrontlawnNight", "GeneralPlant",
	  { 0, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L059_WAVES, 28 } },
	/* [60] 魅惑菇射手 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond1_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L060_WAVES, 21 } },
	/* [61] 魅惑菇射手 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond1_2", "FrontlawnNightEmpty", "UltimateBattle", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L061_WAVES, 21 } },
	/* [62] 魅惑菇射手 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond1_3", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L062_WAVES, 14 } },
	/* [63] 魅惑菇射手 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond1_4", "FrontlawnBig", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "LAND" },
	  { "ZombieFlag", 10.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    CH_L063_WAVES, 40 } },
	/* [64] 魅惑菇射手 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond1_5", "FrontlawnNightEmpty", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.1500f, 0.2000f, 15.0000f, 10.0000f, 20.0000f,
	    CH_L064_WAVES, 20 } },
	/* [65] 魅惑菇射手 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond1_6", "FrontlawnNightCold", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.1500f, 0.2000f, 6.0000f, 5.0000f, 20.0000f,
	    CH_L065_WAVES, 40 } },
	/* [66] 魅惑毁灭菇 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond2_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L066_WAVES, 21 } },
	/* [67] 魅惑毁灭菇 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond2_2", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L067_WAVES, 14 } },
	/* [68] 魅惑毁灭菇 挑战 3 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond2_3", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L068_WAVES, 21 } },
	/* [69] 魅惑毁灭菇 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond2_4", "FrontlawnBig", "Frontlawn", "GeneralPlantNoSun",
	  { 0, 8000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.2500f, 0.3000f, 1.0000f, 10.0000f, 20.0000f,
	    CH_L069_WAVES, 20 } },
	/* [70] 魅惑毁灭菇 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond2_5", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L070_WAVES, 21 } },
	/* [71] 魅惑毁灭菇 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond2_6", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    CH_L071_WAVES, 30 } },
	/* [72] 财神金盏花 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond3_1", "TreasureIslandFrontLawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L072_WAVES, 14 } },
	/* [73] 财神金盏花 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond3_2", "Frontlawn", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L073_WAVES, 21 } },
	/* [74] 财神金盏花 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond3_3", "FrontlawnThreePart", "Roof", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L074_WAVES, 35 } },
	/* [75] 财神金盏花 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond3_4", "OutsideFrontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L075_WAVES, 28 } },
	/* [76] 财神金盏花 挑战 5 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond3_5", "TreasureIslandBackyardNight", "FrontlawnNight", "GeneralPlantNoSun",
	  { 0, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L076_WAVES, 21 } },
	/* [77] 财神金盏花 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond3_6", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L077_WAVES, 14 } },
	/* [78] 太阳神咖啡豆 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond4_1", "Heaven", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L078_WAVES, 21 } },
	/* [79] 太阳神咖啡豆 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond4_2", "Heaven", "Frontlawn", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    CH_L079_WAVES, 28 } },
	/* [80] 太阳神咖啡豆 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond4_3", "Heaven", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L080_WAVES, 21 } },
	/* [81] 太阳神咖啡豆 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond4_4", "Chess", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L081_WAVES, 21 } },
	/* [82] 太阳神咖啡豆 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond4_5", "Chess", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L082_WAVES, 21 } },
	/* [83] 太阳神咖啡豆 挑战 6 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond4_6", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 2000.0000f, 6.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L083_WAVES, 21 } },
	/* [84] 宝藏吞噬者 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond5_1", "TreasureIslandFrontLawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L084_WAVES, 24 } },
	/* [85] 宝藏吞噬者 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond5_2", "TreasureIslandFrontLawnNight", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L085_WAVES, 21 } },
	/* [86] 宝藏吞噬者 挑战 3 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond5_3", "TreasureIslandBackyard", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 15.0000f, 20.0000f,
	    CH_L086_WAVES, 28 } },
	/* [87] 宝藏吞噬者 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond5_4", "FrontlawnNight", "Loonboon", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.4500f, 0.2000f, 18.0000f, 12.0000f, 21.0000f,
	    CH_L087_WAVES, 21 } },
	/* [88] 宝藏吞噬者 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond5_5", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 700.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L088_WAVES, 21 } },
	/* [89] 宝藏吞噬者 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond5_6", "FrontlawnNightBig", "Loonboon", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 24.0000f, 0.2000f, 0.2500f, 10.0000f, 15.0000f, 15.0000f,
	    CH_L089_WAVES, 24 } },
	/* [90] 消消乐糖果 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond6_1", "TreasureIslandFrontLawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L090_WAVES, 14 } },
	/* [91] 消消乐糖果 挑战 2 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond6_2", "TreasureIslandBackyard", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2500f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L091_WAVES, 28 } },
	/* [92] 消消乐糖果 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond6_3", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 1500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 1.0000f, 10.0000f, 20.0000f,
	    CH_L092_WAVES, 21 } },
	/* [93] 消消乐糖果 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond6_4", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L093_WAVES, 40 } },
	/* [94] 消消乐糖果 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond6_5", "FrontlawnThreePart", "Backyard", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L094_WAVES, 24 } },
	/* [95] 消消乐糖果 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond6_6", "RoofNight", "RoofNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L095_WAVES, 28 } },
	/* [96] 全息卡牌投影 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond7_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L096_WAVES, 16 } },
	/* [97] 全息卡牌投影 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond7_2", "FrontlawnBig", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 6.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L097_WAVES, 24 } },
	/* [98] 全息卡牌投影 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond7_3", "FrontlawnNightBig", "FrontlawnNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L098_WAVES, 21 } },
	/* [99] 全息卡牌投影 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond7_4", "FrontlawnNightThreePart", "RoofNight", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L099_WAVES, 21 } },
	/* [100] 全息卡牌投影 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond7_5", "OutsideFrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 100.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L100_WAVES, 28 } },
	/* [101] 全息卡牌投影 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond7_6", "FrontlawnColdBig", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 3.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.3000f, 40.0000f, 40.0000f, 60.0000f,
	    CH_L101_WAVES, 21 } },
	/* [102] 生命重塑者 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond8_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 4.0000f, 0.1500f, 0.1000f, 15.0000f, 35.0000f, 35.0000f,
	    CH_L102_WAVES, 8 } },
	/* [103] 生命重塑者 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond8_2", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 0.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L103_WAVES, 21 } },
	/* [104] 生命重塑者 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond8_3", "Roof", "Roof", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L104_WAVES, 21 } },
	/* [105] 生命重塑者 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond8_4", "Vampire", "FrontlawnNight", "GeneralPlant",
	  { 0, 0.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L105_WAVES, 21 } },
	/* [106] 生命重塑者 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond8_5", "Heaven", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L106_WAVES, 21 } },
	/* [107] 生命重塑者 挑战 6 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond8_6", "BackyardFull", "Backyard", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 3.0000f, 0.3000f, 0.1500f, 20.0000f, 15.0000f, 20.0000f,
	    CH_L107_WAVES, 12 } },
	/* [108] 寒冰菇王 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond9_1", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 10.0000f, 0.3500f, 0.3500f, 15.0000f, 5.0000f, 20.0000f,
	    CH_L108_WAVES, 30 } },
	/* [109] 寒冰菇王 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond9_2", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieNormalBucket", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L109_WAVES, 21 } },
	/* [110] 寒冰菇王 挑战 3 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond9_3", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 3.0000f, 0.3000f, 0.1500f, 20.0000f, 15.0000f, 20.0000f,
	    CH_L110_WAVES, 9 } },
	/* [111] 寒冰菇王 挑战 4 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond9_4", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L111_WAVES, 21 } },
	/* [112] 寒冰菇王 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond9_5", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 5.0000f, 0.3000f, 0.1500f, 20.0000f, 30.0000f, 40.0000f,
	    CH_L112_WAVES, 10 } },
	/* [113] 寒冰菇王 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond9_6", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 6.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L113_WAVES, 24 } },
	/* [114] 护盾咖啡豆 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond10_1", "FrontlawnEmpty", "Frontlawn", "GeneralPlant",
	  { 1, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L114_WAVES, 14 } },
	/* [115] 护盾咖啡豆 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond10_2", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagCone", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L115_WAVES, 21 } },
	/* [116] 护盾咖啡豆 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond10_3", "FrontlawnThreePart", "Roof", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L116_WAVES, 21 } },
	/* [117] 护盾咖啡豆 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond10_4", "FrontlawnNight", "UltimateBattle", "GeneralPlant",
	  { 0, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L117_WAVES, 21 } },
	/* [118] 护盾咖啡豆 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond10_5", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 1000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.1500f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    CH_L118_WAVES, 21 } },
	/* [119] 护盾咖啡豆 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond10_6", "Vampire", "FrontlawnNight", "GeneralPlant",
	  { 0, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L119_WAVES, 28 } },
	/* [120] 月神咖啡豆 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond11_1", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L120_WAVES, 14 } },
	/* [121] 月神咖啡豆 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond11_2", "UndeadVillageLawn", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlagBucket", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L121_WAVES, 21 } },
	/* [122] 月神咖啡豆 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond11_3", "UndeadVillageHalfLawn", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L122_WAVES, 28 } },
	/* [123] 月神咖啡豆 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond11_4", "UndeadVillageEmpty", "FrontlawnNight", "GeneralPlantNoSun",
	  { 0, 7500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L123_WAVES, 21 } },
	/* [124] 月神咖啡豆 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond11_5", "UndeadVillageBroken", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.2000f, 20.0000f, 5.0000f, 20.0000f,
	    CH_L124_WAVES, 21 } },
	/* [125] 月神咖啡豆 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond11_6", "RoofNight", "UltimateBattle", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 5.0000f, 0.2500f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L125_WAVES, 15 } },
	/* [126] 鬼影魅惑菇 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond12_1", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 50.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L126_WAVES, 21 } },
	/* [127] 鬼影魅惑菇 挑战 2 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond12_2", "BackyardNight", "BackyardNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L127_WAVES, 21 } },
	/* [128] 鬼影魅惑菇 挑战 3 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond12_3", "TreasureIslandBackyardNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L128_WAVES, 21 } },
	/* [129] 鬼影魅惑菇 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond12_4", "UndeadVillageBroken", "FrontlawnNight", "GeneralPlant",
	  { 0, 10000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L129_WAVES, 24 } },
	/* [130] 鬼影魅惑菇 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond12_5", "Chess", "UltimateBattle", "GeneralPlant",
	  { 0, 14000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L130_WAVES, 21 } },
	/* [131] 鬼影魅惑菇 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond12_6", "RoofNight", "RoofNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L131_WAVES, 28 } },
	/* [132] 基因寒冰菇 挑战 1 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond13_1", "FrontlawnNightEmpty", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L132_WAVES, 21 } },
	/* [133] 基因寒冰菇 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond13_2", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 25.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.2000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L133_WAVES, 21 } },
	/* [134] 基因寒冰菇 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond13_3", "FrontlawnCold", "UltimateBattle", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 8.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L134_WAVES, 16 } },
	/* [135] 基因寒冰菇 挑战 4 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond13_4", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 300.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 10.0000f, 10.0000f, 20.0000f,
	    CH_L135_WAVES, 21 } },
	/* [136] 基因寒冰菇 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond13_5", "Laboratory", "BrainiacManiac", "GeneralPlant",
	  { 1, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 1.0000f, 10.0000f, 20.0000f,
	    CH_L136_WAVES, 21 } },
	/* [137] 基因寒冰菇 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond13_6", "FrontlawnNight", "BrainiacManiac", "GeneralPlant",
	  { 0, 2000.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.1500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L137_WAVES, 28 } },
	/* [138] 魔方盒子 挑战 1 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond14_1", "Backyard", "Backyard", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 20.0000f, 15.0000f, 25.0000f,
	    CH_L138_WAVES, 14 } },
	/* [139] 魔方盒子 挑战 2 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond14_2", "LaboratoryRuins", "RoofNight", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.2000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L139_WAVES, 21 } },
	/* [140] 魔方盒子 挑战 3 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond14_3", "FrontlawnNight", "FrontlawnNight", "GeneralPlant",
	  { 0, 200.0000f, 12.0000f, 15.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.2000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L140_WAVES, 21 } },
	/* [141] 魔方盒子 挑战 4 */
	{ 0, 0x3F, 0x3F, "Challenge_Level_Diamond14_4", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 0, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L141_WAVES, 28 } },
	/* [142] 魔方盒子 挑战 5 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond14_5", "TreasureIslandFrontLawnNight", "FrontlawnNight", "GeneralPlant",
	  { 1, 300.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.3000f, 0.2500f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L142_WAVES, 21 } },
	/* [143] 魔方盒子 挑战 6 */
	{ 0, 0x1F, 0x1F, "Challenge_Level_Diamond14_6", "Frontlawn", "UltimateBattle", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 7.0000f, 0.2000f, 0.3000f, 5.0000f, 10.0000f, 20.0000f,
	    CH_L143_WAVES, 28 } },
	/* [144] 魅惑花盆 */
	{ 0, 0x1F, 0x1F, "HybridPark_Level1_1", "FrontlawnNightEmpty", "FrontlawnNight", "GeneralPlant",
	  { 0, 500.0000f, 8.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 9.0000f, 0.2500f, 0.2500f, 20.0000f, 15.0000f, 15.0000f,
	    CH_L144_WAVES, 18 } },
	/* [145] 海叶伞 */
	{ 0, 0x3F, 0x3F, "HybridPark_Level1_2", "BackyardNightFull", "BackyardNight", "GeneralPlant",
	  { 0, 800.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 9.0000f, 0.3000f, 0.3000f, 20.0000f, 15.0000f, 15.0000f,
	    CH_L145_WAVES, 18 } },
	/* [146] 大蒜火炬树桩 */
	{ 0, 0x1F, 0x1F, "HybridPark_Level1_3", "Frontlawn", "Frontlawn", "GeneralPlant",
	  { 1, 500.0000f, 12.0000f, 50.0000f, "Land" },
	  { "ZombieFlag", 9.0000f, 0.2000f, 0.3000f, 20.0000f, 10.0000f, 20.0000f,
	    CH_L146_WAVES, 18 } },
};
#define CHALLENGE_LEVEL_COUNT 147

static const ChallengeDeck CHALLENGE_DECKS[] = {
	{ "Challenge_Level1_1", "Preset", CH_L000_CARDS, 9 },
	{ "Challenge_Level1_2", "Preset", CH_L001_CARDS, 6 },
	{ "Challenge_Level1_3", "Choose", CH_L002_CARDS, 2 },
	{ "Challenge_Level2_1", "Preset", CH_L003_CARDS, 9 },
	{ "Challenge_Level2_2", "Choose", CH_L004_CARDS, 1 },
	{ "Challenge_Level2_3", "Preset", CH_L005_CARDS, 7 },
	{ "Challenge_Level3_1", "Preset", CH_L006_CARDS, 11 },
	{ "Challenge_Level3_1D", "Preset", CH_L006_CARDS, 11 },
	{ "Challenge_Level3_2", "Choose", CH_L008_CARDS, 1 },
	{ "Challenge_Level3_2D", "Choose", CH_L008_CARDS, 1 },
	{ "Challenge_Level3_3", "Choose", CH_L008_CARDS, 1 },
	{ "Challenge_Level3_3D", "Choose", CH_L008_CARDS, 1 },
	{ "Challenge_Level4_1", "Preset", CH_L012_CARDS, 11 },
	{ "Challenge_Level4_1D", "Preset", CH_L012_CARDS, 11 },
	{ "Challenge_Level4_2", "Choose", CH_L014_CARDS, 1 },
	{ "Challenge_Level4_2D", "Choose", CH_L014_CARDS, 1 },
	{ "Challenge_Level4_3", "Choose", CH_L014_CARDS, 1 },
	{ "Challenge_Level4_3D", "Choose", CH_L014_CARDS, 1 },
	{ "Challenge_Level5_1", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level5_2", "Choose", CH_L019_CARDS, 1 },
	{ "Challenge_Level5_3", "Choose", CH_L019_CARDS, 1 },
	{ "Challenge_Level6_1", "Preset", CH_L021_CARDS, 11 },
	{ "Challenge_Level6_2", "Choose", CH_L022_CARDS, 1 },
	{ "Challenge_Level6_3", "Choose", CH_L022_CARDS, 1 },
	{ "Challenge_Level7_1", "Preset", CH_L024_CARDS, 8 },
	{ "Challenge_Level7_2", "Preset", CH_L025_CARDS, 3 },
	{ "Challenge_Level7_3", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level8_1", "Preset", CH_L027_CARDS, 9 },
	{ "Challenge_Level8_2", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level8_3", "Choose", CH_L029_CARDS, 3 },
	{ "Challenge_Level9_1", "Preset", CH_L030_CARDS, 15 },
	{ "Challenge_Level9_2", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level9_3", "Choose", CH_L032_CARDS, 1 },
	{ "Challenge_Level10_1", "Preset", CH_L033_CARDS, 9 },
	{ "Challenge_Level10_2", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level10_3", "Choose", CH_L035_CARDS, 3 },
	{ "Challenge_Level11_1", "Preset", CH_L036_CARDS, 10 },
	{ "Challenge_Level11_2", "Choose", CH_L037_CARDS, 1 },
	{ "Challenge_Level11_3", "Choose", CH_L038_CARDS, 2 },
	{ "Challenge_Level12_1", "Preset", CH_L039_CARDS, 11 },
	{ "Challenge_Level12_2", "Choose", CH_L040_CARDS, 1 },
	{ "Challenge_Level12_3", "Choose", CH_L040_CARDS, 1 },
	{ "Challenge_Level13_1", "Preset", CH_L042_CARDS, 10 },
	{ "Challenge_Level13_2", "Choose", CH_L043_CARDS, 1 },
	{ "Challenge_Level13_3", "Choose", CH_L043_CARDS, 1 },
	{ "Challenge_Level14_1", "Preset", CH_L045_CARDS, 13 },
	{ "Challenge_Level14_2", "Preset", CH_L046_CARDS, 12 },
	{ "Challenge_Level14_3", "Choose", CH_L047_CARDS, 1 },
	{ "Challenge_Level15_1", "Preset", CH_L048_CARDS, 13 },
	{ "Challenge_Level15_2", "Choose", CH_L049_CARDS, 1 },
	{ "Challenge_Level15_3", "Choose", CH_L049_CARDS, 1 },
	{ "Challenge_Level16_1", "Preset", CH_L051_CARDS, 9 },
	{ "Challenge_Level16_2", "Choose", CH_L052_CARDS, 1 },
	{ "Challenge_Level16_3", "Choose", CH_L052_CARDS, 1 },
	{ "Challenge_Level17_1", "Preset", CH_L054_CARDS, 11 },
	{ "Challenge_Level17_2", "Choose", CH_L055_CARDS, 1 },
	{ "Challenge_Level17_3", "Choose", CH_L055_CARDS, 1 },
	{ "Challenge_Level18_1", "Preset", CH_L057_CARDS, 10 },
	{ "Challenge_Level18_2", "Choose", CH_L058_CARDS, 1 },
	{ "Challenge_Level18_3", "Choose", CH_L058_CARDS, 1 },
	{ "Challenge_Level_Diamond1_1", "Preset", CH_L060_CARDS, 12 },
	{ "Challenge_Level_Diamond1_2", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond1_3", "Choose", CH_L062_CARDS, 1 },
	{ "Challenge_Level_Diamond1_4", "Choose", CH_L062_CARDS, 1 },
	{ "Challenge_Level_Diamond1_5", "Preset", CH_L064_CARDS, 12 },
	{ "Challenge_Level_Diamond1_6", "Choose", CH_L062_CARDS, 1 },
	{ "Challenge_Level_Diamond2_1", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond2_2", "Preset", CH_L067_CARDS, 13 },
	{ "Challenge_Level_Diamond2_3", "Choose", CH_L068_CARDS, 2 },
	{ "Challenge_Level_Diamond2_4", "Choose", CH_L068_CARDS, 2 },
	{ "Challenge_Level_Diamond2_5", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond2_6", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond3_1", "Preset", CH_L072_CARDS, 12 },
	{ "Challenge_Level_Diamond3_2", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond3_3", "Choose", CH_L074_CARDS, 3 },
	{ "Challenge_Level_Diamond3_4", "Choose", CH_L075_CARDS, 3 },
	{ "Challenge_Level_Diamond3_5", "Choose", CH_L076_CARDS, 1 },
	{ "Challenge_Level_Diamond3_6", "Choose", CH_L076_CARDS, 1 },
	{ "Challenge_Level_Diamond4_1", "Preset", CH_L078_CARDS, 16 },
	{ "Challenge_Level_Diamond4_2", "Choose", CH_L079_CARDS, 1 },
	{ "Challenge_Level_Diamond4_3", "Preset", CH_L080_CARDS, 10 },
	{ "Challenge_Level_Diamond4_4", "Choose", CH_L079_CARDS, 1 },
	{ "Challenge_Level_Diamond4_5", "Choose", CH_L079_CARDS, 1 },
	{ "Challenge_Level_Diamond4_6", "Preset", CH_L083_CARDS, 16 },
	{ "Challenge_Level_Diamond5_1", "Preset", CH_L084_CARDS, 16 },
	{ "Challenge_Level_Diamond5_2", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond5_3", "Preset", CH_L086_CARDS, 16 },
	{ "Challenge_Level_Diamond5_4", "Choose", CH_L087_CARDS, 1 },
	{ "Challenge_Level_Diamond5_5", "Rain", CH_L087_CARDS, 1 },
	{ "Challenge_Level_Diamond5_6", "Preset", CH_L089_CARDS, 16 },
	{ "Challenge_Level_Diamond6_1", "Preset", CH_L090_CARDS, 11 },
	{ "Challenge_Level_Diamond6_2", "Choose", CH_L091_CARDS, 1 },
	{ "Challenge_Level_Diamond6_3", "Choose", CH_L091_CARDS, 1 },
	{ "Challenge_Level_Diamond6_4", "Preset", CH_L093_CARDS, 12 },
	{ "Challenge_Level_Diamond6_5", "Choose", CH_L091_CARDS, 1 },
	{ "Challenge_Level_Diamond6_6", "Choose", CH_L091_CARDS, 1 },
	{ "Challenge_Level_Diamond7_1", "Preset", CH_L096_CARDS, 10 },
	{ "Challenge_Level_Diamond7_2", "Choose", CH_L097_CARDS, 1 },
	{ "Challenge_Level_Diamond7_3", "Choose", CH_L097_CARDS, 1 },
	{ "Challenge_Level_Diamond7_4", "Choose", CH_L097_CARDS, 1 },
	{ "Challenge_Level_Diamond7_5", "Choose", CH_L097_CARDS, 1 },
	{ "Challenge_Level_Diamond7_6", "Choose", CH_L097_CARDS, 1 },
	{ "Challenge_Level_Diamond8_1", "Preset", CH_L102_CARDS, 16 },
	{ "Challenge_Level_Diamond8_2", "Choose", CH_L103_CARDS, 1 },
	{ "Challenge_Level_Diamond8_3", "Choose", CH_L103_CARDS, 1 },
	{ "Challenge_Level_Diamond8_4", "Choose", CH_L103_CARDS, 1 },
	{ "Challenge_Level_Diamond8_5", "Choose", CH_L103_CARDS, 1 },
	{ "Challenge_Level_Diamond8_6", "Choose", CH_L103_CARDS, 1 },
	{ "Challenge_Level_Diamond9_1", "Preset", CH_L108_CARDS, 16 },
	{ "Challenge_Level_Diamond9_2", "Choose", CH_L109_CARDS, 2 },
	{ "Challenge_Level_Diamond9_3", "Choose", CH_L109_CARDS, 2 },
	{ "Challenge_Level_Diamond9_4", "Choose", CH_L109_CARDS, 2 },
	{ "Challenge_Level_Diamond9_5", "Preset", CH_L112_CARDS, 16 },
	{ "Challenge_Level_Diamond9_6", "Choose", CH_L109_CARDS, 2 },
	{ "Challenge_Level_Diamond10_1", "Preset", CH_L114_CARDS, 16 },
	{ "Challenge_Level_Diamond10_2", "Choose", CH_L115_CARDS, 1 },
	{ "Challenge_Level_Diamond10_3", "Choose", CH_L115_CARDS, 1 },
	{ "Challenge_Level_Diamond10_4", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond10_5", "Choose", CH_L115_CARDS, 1 },
	{ "Challenge_Level_Diamond10_6", "Choose", CH_L115_CARDS, 1 },
	{ "Challenge_Level_Diamond11_1", "Preset", CH_L120_CARDS, 6 },
	{ "Challenge_Level_Diamond11_2", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond11_3", "Choose", CH_L122_CARDS, 1 },
	{ "Challenge_Level_Diamond11_4", "Choose", CH_L122_CARDS, 1 },
	{ "Challenge_Level_Diamond11_5", "Preset", CH_L124_CARDS, 15 },
	{ "Challenge_Level_Diamond11_6", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond12_1", "Preset", CH_L126_CARDS, 9 },
	{ "Challenge_Level_Diamond12_2", "Preset", CH_L127_CARDS, 12 },
	{ "Challenge_Level_Diamond12_3", "Choose", CH_L128_CARDS, 2 },
	{ "Challenge_Level_Diamond12_4", "Preset", CH_L129_CARDS, 13 },
	{ "Challenge_Level_Diamond12_5", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond12_6", "Choose", CH_L128_CARDS, 2 },
	{ "Challenge_Level_Diamond13_1", "Preset", CH_L132_CARDS, 16 },
	{ "Challenge_Level_Diamond13_2", "Choose", CH_L133_CARDS, 1 },
	{ "Challenge_Level_Diamond13_3", "Conveyor", CH_L018_CARDS, 0 },
	{ "Challenge_Level_Diamond13_4", "Choose", CH_L133_CARDS, 1 },
	{ "Challenge_Level_Diamond13_5", "Choose", CH_L133_CARDS, 1 },
	{ "Challenge_Level_Diamond13_6", "Choose", CH_L133_CARDS, 1 },
	{ "Challenge_Level_Diamond14_1", "Preset", CH_L138_CARDS, 15 },
	{ "Challenge_Level_Diamond14_2", "Choose", CH_L139_CARDS, 1 },
	{ "Challenge_Level_Diamond14_3", "Preset", CH_L140_CARDS, 10 },
	{ "Challenge_Level_Diamond14_4", "Choose", CH_L139_CARDS, 1 },
	{ "Challenge_Level_Diamond14_5", "Choose", CH_L139_CARDS, 1 },
	{ "Challenge_Level_Diamond14_6", "Preset", CH_L143_CARDS, 16 },
	{ "HybridPark_Level1_1", "Preset", CH_L144_CARDS, 10 },
	{ "HybridPark_Level1_2", "Preset", CH_L145_CARDS, 11 },
	{ "HybridPark_Level1_3", "Preset", CH_L146_CARDS, 13 },
};
#define CHALLENGE_DECK_COUNT 147
/* v125 兼容名：app_seed_capacity() 仍用这个名字取卡表数量 */
#define CHALLENGE_PRESET_DECKS CHALLENGE_DECKS
#define CHALLENGE_PRESET_DECK_COUNT CHALLENGE_DECK_COUNT

static const ChallengeReward CHALLENGE_REWARDS[] = {
	{ "Challenge_Level1_1", "Coin", 2000, "" },
	{ "Challenge_Level1_2", "Coin", 2000, "" },
	{ "Challenge_Level1_3", "Packet", 0, "PlantQueenSunFlower" },
	{ "Challenge_Level2_1", "Coin", 2000, "" },
	{ "Challenge_Level2_2", "Coin", 2000, "" },
	{ "Challenge_Level2_3", "Packet", 0, "PlantWildPea" },
	{ "Challenge_Level3_1", "Packet", 0, "PlantIceTallnut" },
	{ "Challenge_Level3_1D", "Packet", 0, "PlantIceTallnut" },
	{ "Challenge_Level3_2", "Coin", 2000, "" },
	{ "Challenge_Level3_2D", "Coin", 2000, "" },
	{ "Challenge_Level3_3", "Coin", 2000, "" },
	{ "Challenge_Level3_3D", "Coin", 2000, "" },
	{ "Challenge_Level4_1", "Coin", 2000, "" },
	{ "Challenge_Level4_1D", "Coin", 2000, "" },
	{ "Challenge_Level4_2", "Coin", 2000, "" },
	{ "Challenge_Level4_2D", "Coin", 2000, "" },
	{ "Challenge_Level4_3", "Packet", 0, "PlantHamburger" },
	{ "Challenge_Level4_3D", "Packet", 0, "PlantHamburger" },
	{ "Challenge_Level5_1", "Coin", 2000, "" },
	{ "Challenge_Level5_2", "Coin", 2000, "" },
	{ "Challenge_Level5_3", "Packet", 0, "PlantHotDog" },
	{ "Challenge_Level6_1", "Coin", 2000, "" },
	{ "Challenge_Level6_2", "Coin", 2000, "" },
	{ "Challenge_Level6_3", "Packet", 0, "PlantDoomCobCannon" },
	{ "Challenge_Level7_1", "Coin", 2000, "" },
	{ "Challenge_Level7_2", "Coin", 2000, "" },
	{ "Challenge_Level7_3", "Packet", 0, "PlantPeaCannon" },
	{ "Challenge_Level8_1", "Coin", 2000, "" },
	{ "Challenge_Level8_2", "Coin", 2000, "" },
	{ "Challenge_Level8_3", "Packet", 0, "PlantWinterMelonCat" },
	{ "Challenge_Level9_1", "Coin", 2000, "" },
	{ "Challenge_Level9_2", "Coin", 2000, "" },
	{ "Challenge_Level9_3", "Packet", 0, "PlantVIPNut" },
	{ "Challenge_Level10_1", "Coin", 2000, "" },
	{ "Challenge_Level10_2", "Coin", 2000, "" },
	{ "Challenge_Level10_3", "Packet", 0, "PlantButterGloomShroom" },
	{ "Challenge_Level11_1", "Coin", 2000, "" },
	{ "Challenge_Level11_2", "Coin", 2000, "" },
	{ "Challenge_Level11_3", "Packet", 0, "PlantSpikeShroom" },
	{ "Challenge_Level12_1", "Coin", 2000, "" },
	{ "Challenge_Level12_2", "Coin", 2000, "" },
	{ "Challenge_Level12_3", "Packet", 0, "PlantThreePeaterU" },
	{ "Challenge_Level13_1", "Coin", 2000, "" },
	{ "Challenge_Level13_2", "Coin", 2000, "" },
	{ "Challenge_Level13_3", "Packet", 0, "PlantCatGatlingPea" },
	{ "Challenge_Level14_1", "Coin", 2000, "" },
	{ "Challenge_Level14_2", "Coin", 2000, "" },
	{ "Challenge_Level14_3", "Packet", 0, "PlantGoldMelonpult" },
	{ "Challenge_Level15_1", "Coin", 2000, "" },
	{ "Challenge_Level15_2", "Coin", 2000, "" },
	{ "Challenge_Level15_3", "Packet", 0, "PlantSpikeChomper" },
	{ "Challenge_Level16_1", "Coin", 2000, "" },
	{ "Challenge_Level16_2", "Coin", 2000, "" },
	{ "Challenge_Level16_3", "Packet", 0, "PlantIceCobCannon" },
	{ "Challenge_Level17_1", "Coin", 2000, "" },
	{ "Challenge_Level17_2", "Coin", 2000, "" },
	{ "Challenge_Level17_3", "Packet", 0, "PlantSunCactus" },
	{ "Challenge_Level18_1", "Coin", 2000, "" },
	{ "Challenge_Level18_2", "Coin", 2000, "" },
	{ "Challenge_Level18_3", "Packet", 0, "PlantGarCobCannon" },
	{ "Challenge_Level_Diamond1_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond1_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond1_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond1_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond1_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond1_6", "Packet", 0, "PlantHypnoShroomShooter" },
	{ "Challenge_Level_Diamond2_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond2_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond2_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond2_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond2_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond2_6", "Packet", 0, "PlantHypnoDoomShroom" },
	{ "Challenge_Level_Diamond3_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond3_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond3_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond3_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond3_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond3_6", "Packet", 0, "PlantMarigoldG" },
	{ "Challenge_Level_Diamond4_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond4_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond4_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond4_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond4_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond4_6", "Packet", 0, "PlantSunGodBean" },
	{ "Challenge_Level_Diamond5_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond5_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond5_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond5_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond5_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond5_6", "Packet", 0, "PlantGravebusterG" },
	{ "Challenge_Level_Diamond6_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond6_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond6_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond6_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond6_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond6_6", "Packet", 0, "PlantPinata" },
	{ "Challenge_Level_Diamond7_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond7_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond7_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond7_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond7_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond7_6", "Packet", 0, "PlantCardless" },
	{ "Challenge_Level_Diamond8_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond8_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond8_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond8_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond8_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond8_6", "Packet", 0, "PlantRelife" },
	{ "Challenge_Level_Diamond9_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond9_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond9_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond9_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond9_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond9_6", "Packet", 0, "PlantIceKing" },
	{ "Challenge_Level_Diamond10_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond10_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond10_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond10_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond10_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond10_6", "Packet", 0, "PlantCoffeeSheild" },
	{ "Challenge_Level_Diamond11_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond11_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond11_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond11_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond11_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond11_6", "Packet", 0, "PlantMoonGodBean" },
	{ "Challenge_Level_Diamond12_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond12_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond12_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond12_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond12_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond12_6", "Packet", 0, "PlantHypnoShroomGhost" },
	{ "Challenge_Level_Diamond13_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond13_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond13_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond13_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond13_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond13_6", "Packet", 0, "PlantIceShroomGene" },
	{ "Challenge_Level_Diamond14_1", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond14_2", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond14_3", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond14_4", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond14_5", "Coin", 2000, "" },
	{ "Challenge_Level_Diamond14_6", "Packet", 0, "PlantCubeBox" },
	{ "HybridPark_Level1_1", "Packet", 0, "PlantHypnoPot" },
	{ "HybridPark_Level1_2", "Packet", 0, "PlantSealeaf" },
	{ "HybridPark_Level1_3", "Packet", 0, "PlantGarlicWood" },
};
#define CHALLENGE_REWARD_COUNT 147

/* 与 CHALLENGE_LEVELS 同序的 UI 真名（本地化优先，缺失回退 MODE_LEVELS_TAB3） */
static const char *const CHALLENGE_LABELS[] = {
	"向日葵女王 挑战 1",
	"向日葵女王 挑战 2",
	"向日葵女王 挑战 3",
	"狂野机枪射手 挑战 1",
	"狂野机枪射手 挑战 2",
	"狂野机枪射手 挑战 3",
	"高冰果 挑战 1",
	"高冰果 挑战 1",
	"高冰果 挑战 2",
	"高冰果 挑战 2",
	"高冰果 挑战 3",
	"高冰果 挑战 3",
	"汉堡射手 挑战 1",
	"汉堡射手 挑战 1",
	"汉堡射手 挑战 2",
	"汉堡射手 挑战 2",
	"汉堡射手 挑战 3",
	"汉堡射手 挑战 3",
	"热狗射手 挑战 1",
	"热狗射手 挑战 2",
	"热狗射手 挑战 3",
	"毁灭加农炮 挑战 1",
	"毁灭加农炮 挑战 2",
	"毁灭加农炮 挑战 3",
	"豌豆大炮 挑战 1",
	"豌豆大炮 挑战 2",
	"豌豆大炮 挑战 3",
	"冰瓜香蒲 挑战 1",
	"冰瓜香蒲 挑战 2",
	"冰瓜香蒲 挑战 3",
	"至尊VIP坚果 挑战 1",
	"至尊VIP坚果 挑战 2",
	"至尊VIP坚果 挑战 3",
	"黄油忧郁菇 挑战 1",
	"黄油忧郁菇 挑战 2",
	"黄油忧郁菇 挑战 3",
	"雷果子 挑战 1",
	"雷果子 挑战 2",
	"雷果子 挑战 3",
	"浴火三线射手 挑战 1",
	"浴火三线射手 挑战 2",
	"浴火三线射手 挑战 3",
	"猫猫星机枪 挑战 1",
	"猫猫星机枪 挑战 2",
	"猫猫星机枪 挑战 3",
	"黄金西瓜投手 挑战 1",
	"黄金西瓜投手 挑战 2",
	"黄金西瓜投手 挑战 3",
	"大王钢齿花 挑战 1",
	"大王钢齿花 挑战 2",
	"大王钢齿花 挑战 3",
	"寒冰加农炮 挑战 1",
	"寒冰加农炮 挑战 2",
	"寒冰加农炮 挑战 3",
	"骄阳仙人掌 挑战 1",
	"骄阳仙人掌 挑战 2",
	"骄阳仙人掌 挑战 3",
	"僵尸加农炮 挑战 1",
	"僵尸加农炮 挑战 2",
	"僵尸加农炮 挑战 3",
	"魅惑菇射手 挑战 1",
	"魅惑菇射手 挑战 2",
	"魅惑菇射手 挑战 3",
	"魅惑菇射手 挑战 4",
	"魅惑菇射手 挑战 5",
	"魅惑菇射手 挑战 6",
	"魅惑毁灭菇 挑战 1",
	"魅惑毁灭菇 挑战 2",
	"魅惑毁灭菇 挑战 3",
	"魅惑毁灭菇 挑战 4",
	"魅惑毁灭菇 挑战 5",
	"魅惑毁灭菇 挑战 6",
	"财神金盏花 挑战 1",
	"财神金盏花 挑战 2",
	"财神金盏花 挑战 3",
	"财神金盏花 挑战 4",
	"财神金盏花 挑战 5",
	"财神金盏花 挑战 6",
	"太阳神咖啡豆 挑战 1",
	"太阳神咖啡豆 挑战 2",
	"太阳神咖啡豆 挑战 3",
	"太阳神咖啡豆 挑战 4",
	"太阳神咖啡豆 挑战 5",
	"太阳神咖啡豆 挑战 6",
	"宝藏吞噬者 挑战 1",
	"宝藏吞噬者 挑战 2",
	"宝藏吞噬者 挑战 3",
	"宝藏吞噬者 挑战 4",
	"宝藏吞噬者 挑战 5",
	"宝藏吞噬者 挑战 6",
	"消消乐糖果 挑战 1",
	"消消乐糖果 挑战 2",
	"消消乐糖果 挑战 3",
	"消消乐糖果 挑战 4",
	"消消乐糖果 挑战 5",
	"消消乐糖果 挑战 6",
	"全息卡牌投影 挑战 1",
	"全息卡牌投影 挑战 2",
	"全息卡牌投影 挑战 3",
	"全息卡牌投影 挑战 4",
	"全息卡牌投影 挑战 5",
	"全息卡牌投影 挑战 6",
	"生命重塑者 挑战 1",  /* [102] 隐藏 */
	"生命重塑者 挑战 1",  /* [103] 原挑战 2 */
	"生命重塑者 挑战 2",  /* [104] 原挑战 3 */
	"生命重塑者 挑战 3",  /* [105] 原挑战 4 */
	"生命重塑者 挑战 4",  /* [106] 原挑战 5 */
	"生命重塑者 挑战 5",  /* [107] 原挑战 6 */
	"寒冰菇王 挑战 1",
	"寒冰菇王 挑战 2",
	"寒冰菇王 挑战 3",
	"寒冰菇王 挑战 4",
	"寒冰菇王 挑战 5",
	"寒冰菇王 挑战 6",
	"护盾咖啡豆 挑战 1",
	"护盾咖啡豆 挑战 2",
	"护盾咖啡豆 挑战 3",
	"护盾咖啡豆 挑战 4",
	"护盾咖啡豆 挑战 5",
	"护盾咖啡豆 挑战 6",
	"月神咖啡豆 挑战 1",
	"月神咖啡豆 挑战 2",
	"月神咖啡豆 挑战 3",
	"月神咖啡豆 挑战 4",
	"月神咖啡豆 挑战 5",
	"月神咖啡豆 挑战 6",
	"鬼影魅惑菇 挑战 1",
	"鬼影魅惑菇 挑战 2",
	"鬼影魅惑菇 挑战 3",
	"鬼影魅惑菇 挑战 4",
	"鬼影魅惑菇 挑战 5",
	"鬼影魅惑菇 挑战 6",
	"基因寒冰菇 挑战 1",
	"基因寒冰菇 挑战 2",
	"基因寒冰菇 挑战 3",
	"基因寒冰菇 挑战 4",
	"基因寒冰菇 挑战 5",
	"基因寒冰菇 挑战 6",
	"魔方盒子 挑战 1",
	"魔方盒子 挑战 2",
	"魔方盒子 挑战 3",
	"魔方盒子 挑战 4",
	"魔方盒子 挑战 5",
	"魔方盒子 挑战 6",
	"魅惑花盆",
	"海叶伞",
	"大蒜火炬树桩",
};
#define CHALLENGE_LABEL_COUNT 147

/* 开局预置植物（屋顶花盆 / 挑战关预置炮台等），按关卡名查表 */
static const TDPreplant CHALLENGE_PREPLANTS[] = {
	{ "Challenge_Level1_3", 0, 0, "PlantPot" },
	{ "Challenge_Level1_3", 1, 0, "PlantPot" },
	{ "Challenge_Level1_3", 2, 0, "PlantPot" },
	{ "Challenge_Level1_3", 3, 0, "PlantPot" },
	{ "Challenge_Level1_3", 4, 0, "PlantPot" },
	{ "Challenge_Level1_3", 0, 1, "PlantPot" },
	{ "Challenge_Level1_3", 1, 1, "PlantPot" },
	{ "Challenge_Level1_3", 2, 1, "PlantPot" },
	{ "Challenge_Level1_3", 3, 1, "PlantPot" },
	{ "Challenge_Level1_3", 4, 1, "PlantPot" },
	{ "Challenge_Level1_3", 0, 2, "PlantPot" },
	{ "Challenge_Level1_3", 1, 2, "PlantPot" },
	{ "Challenge_Level1_3", 2, 2, "PlantPot" },
	{ "Challenge_Level1_3", 3, 2, "PlantPot" },
	{ "Challenge_Level1_3", 4, 2, "PlantPot" },
	{ "Challenge_Level2_1", 0, 0, "PlantPot" },
	{ "Challenge_Level2_1", 1, 0, "PlantPot" },
	{ "Challenge_Level2_1", 2, 0, "PlantPot" },
	{ "Challenge_Level2_1", 3, 0, "PlantPot" },
	{ "Challenge_Level2_1", 4, 0, "PlantPot" },
	{ "Challenge_Level2_1", 0, 1, "PlantPot" },
	{ "Challenge_Level2_1", 1, 1, "PlantPot" },
	{ "Challenge_Level2_1", 2, 1, "PlantPot" },
	{ "Challenge_Level2_1", 3, 1, "PlantPot" },
	{ "Challenge_Level2_1", 4, 1, "PlantPot" },
	{ "Challenge_Level2_1", 0, 2, "PlantPot" },
	{ "Challenge_Level2_1", 1, 2, "PlantPot" },
	{ "Challenge_Level2_1", 2, 2, "PlantPot" },
	{ "Challenge_Level2_1", 3, 2, "PlantPot" },
	{ "Challenge_Level2_1", 4, 2, "PlantPot" },
	{ "Challenge_Level2_3", 3, 0, "PlantPeaShooterSingle" },
	{ "Challenge_Level7_2", 0, 0, "PlantPeaCannon" },
	{ "Challenge_Level7_2", 1, 0, "PlantPeaCannon" },
	{ "Challenge_Level7_2", 2, 0, "PlantPeaCannon" },
	{ "Challenge_Level7_2", 3, 0, "PlantPeaCannon" },
	{ "Challenge_Level7_2", 4, 0, "PlantPeaCannon" },
	{ "Challenge_Level9_3", 0, 0, "PlantVIPNut" },
	{ "Challenge_Level9_3", 1, 0, "PlantVIPNut" },
	{ "Challenge_Level9_3", 2, 0, "PlantVIPNut" },
	{ "Challenge_Level9_3", 3, 0, "PlantVIPNut" },
	{ "Challenge_Level9_3", 4, 0, "PlantVIPNut" },
	{ "Challenge_Level10_2", 0, 1, "PlantPot" },
	{ "Challenge_Level10_2", 0, 2, "PlantPot" },
	{ "Challenge_Level10_2", 1, 1, "PlantPot" },
	{ "Challenge_Level10_2", 0, 0, "PlantPot" },
	{ "Challenge_Level10_2", 1, 0, "PlantPot" },
	{ "Challenge_Level10_2", 1, 2, "PlantPot" },
	{ "Challenge_Level10_2", 2, 1, "PlantPot" },
	{ "Challenge_Level10_2", 2, 0, "PlantPot" },
	{ "Challenge_Level10_2", 2, 2, "PlantPot" },
	{ "Challenge_Level10_2", 3, 2, "PlantPot" },
	{ "Challenge_Level10_2", 3, 1, "PlantPot" },
	{ "Challenge_Level10_2", 3, 0, "PlantPot" },
	{ "Challenge_Level10_2", 4, 0, "PlantPot" },
	{ "Challenge_Level10_2", 4, 1, "PlantPot" },
	{ "Challenge_Level10_2", 4, 2, "PlantPot" },
	{ "Challenge_Level10_3", 0, 0, "PlantPot" },
	{ "Challenge_Level10_3", 1, 0, "PlantPot" },
	{ "Challenge_Level10_3", 2, 0, "PlantPot" },
	{ "Challenge_Level10_3", 3, 0, "PlantPot" },
	{ "Challenge_Level10_3", 4, 0, "PlantPot" },
	{ "Challenge_Level10_3", 0, 1, "PlantPot" },
	{ "Challenge_Level10_3", 1, 1, "PlantPot" },
	{ "Challenge_Level10_3", 2, 1, "PlantPot" },
	{ "Challenge_Level10_3", 3, 1, "PlantPot" },
	{ "Challenge_Level10_3", 4, 1, "PlantPot" },
	{ "Challenge_Level13_2", 1, 1, "PlantCatGatlingPea" },
	{ "Challenge_Level13_2", 4, 1, "PlantCatGatlingPea" },
	{ "Challenge_Level15_1", 1, 6, "PlantSpikeChomper" },
	{ "Challenge_Level15_1", 3, 6, "PlantSpikeChomper" },
	{ "Challenge_Level15_1", 2, 6, "PlantSpikeChomper" },
	{ "Challenge_Level15_1", 0, 6, "PlantSpikeChomper" },
	{ "Challenge_Level15_1", 4, 6, "PlantSpikeChomper" },
	{ "Challenge_Level18_1", 2, 0, "PlantGarCobCannon" },
	{ "Challenge_Level18_1", 2, 0, "PlantPot" },
	{ "Challenge_Level18_1", 2, 1, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 0, 0, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 1, 0, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 2, 0, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 3, 0, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 4, 0, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 0, 1, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 1, 1, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 2, 1, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 3, 1, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 4, 1, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 0, 2, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 1, 2, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 2, 2, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 3, 2, "PlantPot" },
	{ "Challenge_Level_Diamond1_2", 4, 2, "PlantPot" },
	{ "Challenge_Level_Diamond2_4", 0, 3, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 0, 2, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 0, 1, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 0, 0, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 1, 3, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 1, 2, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 1, 1, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 1, 0, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 2, 0, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 3, 0, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 4, 0, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 5, 0, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 6, 0, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 6, 1, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 6, 2, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 6, 3, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 5, 3, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 5, 2, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 5, 1, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 4, 1, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 4, 2, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 4, 3, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 3, 3, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 3, 1, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 2, 1, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 2, 2, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 3, 2, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 2, 3, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 0, 7, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 0, 10, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 0, 9, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 0, 8, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 1, 10, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 2, 10, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 3, 10, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 4, 10, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 4, 7, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 4, 8, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 4, 9, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 3, 8, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 3, 7, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 3, 9, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 6, 10, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 6, 9, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 6, 8, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 6, 7, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 5, 7, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 5, 8, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 5, 9, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 5, 10, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 1, 9, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 2, 9, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 2, 8, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 1, 8, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 1, 7, "CraterDayGround" },
	{ "Challenge_Level_Diamond2_4", 2, 7, "CraterDayGround" },
	{ "Challenge_Level_Diamond3_4", 0, 0, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 1, 0, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 2, 0, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 3, 0, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 4, 0, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 0, 1, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 1, 1, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 2, 1, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 3, 1, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 4, 1, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 0, 2, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 1, 2, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 2, 2, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 3, 2, "PlantPot" },
	{ "Challenge_Level_Diamond3_4", 4, 2, "PlantPot" },
	{ "Challenge_Level_Diamond3_5", 1, 2, "PlantMarigoldG" },
	{ "Challenge_Level_Diamond4_6", 2, 0, "PlantLilyPad" },
	{ "Challenge_Level_Diamond4_6", 2, 1, "PlantLilyPad" },
	{ "Challenge_Level_Diamond4_6", 3, 0, "PlantLilyPad" },
	{ "Challenge_Level_Diamond4_6", 3, 1, "PlantLilyPad" },
	{ "Challenge_Level_Diamond4_6", 2, 2, "PlantLilyPad" },
	{ "Challenge_Level_Diamond4_6", 3, 2, "PlantLilyPad" },
	{ "Challenge_Level_Diamond4_6", 2, 0, "PlantSunShroom" },
	{ "Challenge_Level_Diamond4_6", 3, 0, "PlantSunShroom" },
	{ "Challenge_Level_Diamond5_5", 0, 8, "CraterG" },
	{ "Challenge_Level_Diamond5_5", 1, 8, "CraterG" },
	{ "Challenge_Level_Diamond5_5", 2, 8, "CraterG" },
	{ "Challenge_Level_Diamond5_5", 3, 8, "CraterG" },
	{ "Challenge_Level_Diamond5_5", 4, 8, "CraterG" },
	{ "Challenge_Level_Diamond6_4", 0, 0, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 0, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 0, 1, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 0, 2, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 0, 3, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 0, 4, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 0, 5, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 0, 6, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 0, 7, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 0, 8, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 8, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 7, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 6, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 5, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 4, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 3, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 2, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 1, 1, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 0, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 1, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 2, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 3, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 4, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 5, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 6, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 7, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 2, 8, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 8, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 7, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 6, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 5, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 4, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 3, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 2, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 1, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 3, 0, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 0, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 1, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 2, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 3, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 4, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 5, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 6, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 7, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_4", 4, 8, "GraveStoneDefault" },
	{ "Challenge_Level_Diamond6_6", 0, 0, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 1, 0, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 2, 0, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 3, 0, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 4, 0, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 4, 1, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 3, 1, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 2, 1, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 1, 1, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 0, 1, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 0, 2, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 1, 2, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 2, 2, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 3, 2, "PlantPot" },
	{ "Challenge_Level_Diamond6_6", 4, 2, "PlantPot" },
	{ "Challenge_Level_Diamond7_5", 1, 0, "PlantPot" },
	{ "Challenge_Level_Diamond7_5", 2, 0, "PlantPot" },
	{ "Challenge_Level_Diamond7_5", 3, 0, "PlantPot" },
	{ "Challenge_Level_Diamond7_5", 1, 0, "PlantJalaSunShroom" },
	{ "Challenge_Level_Diamond7_5", 2, 0, "PlantJalaSunShroom" },
	{ "Challenge_Level_Diamond7_5", 3, 0, "PlantJalaSunShroom" },
	{ "Challenge_Level_Diamond7_5", 0, 0, "PlantPot" },
	{ "Challenge_Level_Diamond7_5", 0, 0, "PlantJalaSunShroom" },
	{ "Challenge_Level_Diamond7_5", 4, 0, "PlantPot" },
	{ "Challenge_Level_Diamond7_5", 4, 0, "PlantJalaSunShroom" },
	{ "Challenge_Level_Diamond8_2", 0, 0, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 1, 0, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 2, 0, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 4, 0, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 3, 0, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 4, 1, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 0, 1, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 1, 1, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 2, 1, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 3, 1, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 0, 2, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 1, 2, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 2, 2, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 3, 2, "PlantTallnut" },
	{ "Challenge_Level_Diamond8_2", 4, 2, "PlantTallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 0, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 0, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 1, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 1, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 2, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 2, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 3, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 3, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 4, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 4, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 6, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 6, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 7, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 7, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 0, 8, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 8, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 1, 8, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 7, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 6, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 4, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 3, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 2, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 1, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 2, 0, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 0, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 1, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 2, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 3, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 4, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 6, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 7, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 3, 8, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 8, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 7, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 6, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 4, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 3, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 2, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 1, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_2", 4, 0, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_3", 0, 5, "RuneStonesLow" },
	{ "Challenge_Level_Diamond10_3", 1, 5, "RuneStonesLow" },
	{ "Challenge_Level_Diamond10_3", 2, 5, "RuneStonesLow" },
	{ "Challenge_Level_Diamond10_3", 3, 5, "RuneStonesLow" },
	{ "Challenge_Level_Diamond10_3", 4, 5, "RuneStonesLow" },
	{ "Challenge_Level_Diamond10_3", 0, 6, "RuneStones" },
	{ "Challenge_Level_Diamond10_3", 1, 6, "RuneStones" },
	{ "Challenge_Level_Diamond10_3", 2, 6, "RuneStones" },
	{ "Challenge_Level_Diamond10_3", 3, 6, "RuneStones" },
	{ "Challenge_Level_Diamond10_3", 4, 6, "RuneStones" },
	{ "Challenge_Level_Diamond10_3", 0, 7, "ChestCoin" },
	{ "Challenge_Level_Diamond10_3", 1, 7, "ChestCoin" },
	{ "Challenge_Level_Diamond10_3", 2, 7, "ChestCoin" },
	{ "Challenge_Level_Diamond10_3", 4, 7, "ChestCoin" },
	{ "Challenge_Level_Diamond10_3", 3, 7, "ChestCoin" },
	{ "Challenge_Level_Diamond10_3", 0, 8, "ChestCoinGold" },
	{ "Challenge_Level_Diamond10_3", 1, 8, "ChestCoinGold" },
	{ "Challenge_Level_Diamond10_3", 2, 8, "ChestCoinGold" },
	{ "Challenge_Level_Diamond10_3", 3, 8, "ChestCoinGold" },
	{ "Challenge_Level_Diamond10_3", 4, 8, "ChestCoinGold" },
	{ "Challenge_Level_Diamond10_4", 0, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_4", 1, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_4", 2, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_4", 3, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond10_4", 4, 5, "PlantWallnut" },
	{ "Challenge_Level_Diamond11_5", 0, 0, "PlantSunFlowerZ" },
	{ "Challenge_Level_Diamond11_5", 1, 0, "PlantSunFlowerZ" },
	{ "Challenge_Level_Diamond11_5", 2, 0, "PlantSunFlowerZ" },
	{ "Challenge_Level_Diamond11_5", 4, 0, "PlantSunFlowerZ" },
	{ "Challenge_Level_Diamond11_5", 0, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_5", 1, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_5", 2, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_5", 3, 0, "PlantSunFlowerZ" },
	{ "Challenge_Level_Diamond11_5", 3, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_5", 4, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_5", 1, 1, "PlantPot" },
	{ "Challenge_Level_Diamond11_5", 2, 1, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 0, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 0, 1, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 0, 2, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 1, 1, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 1, 2, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 1, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 2, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 2, 1, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 2, 2, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 3, 1, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 3, 0, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 3, 2, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 4, 1, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 4, 2, "PlantPot" },
	{ "Challenge_Level_Diamond11_6", 4, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_1", 0, 2, "PlantSunShroom" },
	{ "Challenge_Level_Diamond12_1", 1, 2, "PlantSunShroom" },
	{ "Challenge_Level_Diamond12_1", 2, 2, "PlantSunShroom" },
	{ "Challenge_Level_Diamond12_1", 3, 2, "PlantSunShroom" },
	{ "Challenge_Level_Diamond12_1", 4, 2, "PlantSunShroom" },
	{ "Challenge_Level_Diamond12_3", 1, 7, "RuneStonesD" },
	{ "Challenge_Level_Diamond12_3", 3, 7, "RuneStonesD" },
	{ "Challenge_Level_Diamond12_3", 0, 4, "GraveStoneTargetSun" },
	{ "Challenge_Level_Diamond12_3", 1, 4, "GraveStoneTargetSun" },
	{ "Challenge_Level_Diamond12_3", 2, 4, "GraveStoneTargetSun" },
	{ "Challenge_Level_Diamond12_3", 3, 4, "Duckytube" },
	{ "Challenge_Level_Diamond12_3", 4, 4, "Duckytube" },
	{ "Challenge_Level_Diamond12_4", 0, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_4", 1, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_4", 2, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_4", 3, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_4", 4, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 0, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 1, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 2, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 3, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 4, 0, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 0, 1, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 1, 1, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 2, 1, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 3, 1, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 4, 1, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 0, 2, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 1, 2, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 2, 2, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 3, 2, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 4, 2, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 1, 3, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 2, 3, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 3, 3, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 4, 3, "PlantPot" },
	{ "Challenge_Level_Diamond12_6", 0, 3, "PlantPot" },
	{ "Challenge_Level_Diamond13_4", 0, 5, "RuneStonesDLow" },
	{ "Challenge_Level_Diamond13_4", 2, 5, "PlantPlantern" },
	{ "Challenge_Level_Diamond13_4", 2, 5, "ItemSheild" },
	{ "Challenge_Level_Diamond13_4", 2, 5, "PlantSunPot" },
	{ "Challenge_Level_Diamond13_4", 2, 5, "PlantSunBean" },
	{ "Challenge_Level_Diamond13_4", 4, 5, "RuneStonesDLow" },
	{ "Challenge_Level_Diamond13_5", 0, 5, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 0, 6, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 1, 5, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 1, 6, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 2, 5, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 2, 6, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 3, 5, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 3, 6, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 4, 5, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond13_5", 4, 6, "GraveStoneTargetQX" },
	{ "Challenge_Level_Diamond14_4", 0, 0, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 1, 0, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 2, 0, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 3, 0, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 4, 0, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 5, 0, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 0, 1, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 1, 1, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 2, 1, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 3, 1, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 4, 1, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 5, 1, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 0, 2, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 1, 2, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 2, 2, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 3, 2, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 4, 2, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 5, 2, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 0, 3, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 1, 3, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 2, 3, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 3, 3, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 4, 3, "PlantLilyPad" },
	{ "Challenge_Level_Diamond14_4", 5, 3, "PlantLilyPad" },
	{ 0, 0, 0, 0 },
};
#define CHALLENGE_PREPLANT_COUNT 435

/* ---- 运行时动态出怪：Wave.Dynamic 点数池 + Event 空投/墓碑出怪 ---- */
typedef struct {
    const char *zombie;
    int line;   /* 1-based，-1 = 随机行 */
    int col;    /* 1-based 落点列，0 = 常规右侧入场 */
    int hypno;  /* 1 = 友军（原作 Override.Hypnoses） */
    int mode;   /* v337：来源模式。2 = 蹦极空投（BungiSpawnZombie），
                 * 其余按落点直接生成。调用方据此选生成路径。 */
} ChallengeWaveSpawn;
typedef struct {
    const char *level;
    int wave;        /* 0-based */
    int mode;        /* 0 = 按 Point 预算抽，1 = 固定 ZombieNum 抽，
                      * 2 = 固定数量空投（原作 BungiSpawnZombie：蹦极把
                      *     僵尸放到 SpawnPos 矩形里的格子上） */
    int budget;
    int col0, row0, col1, row1;  /* SpawnPos 矩形（1-based，0=未指定） */
    int hypno;
    const char *const *pool;
    int pool_count;
    const int *costs;   /* mode=0 时每种僵尸的点数成本 */
} ChallengeDynamicWave;

static const char *const CH_D6_0_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieDiscopaper" };



static const char *const CH_D7_0_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieDiscopaper", "ZombieFootballBlack" };



static const char *const CH_D8_0_POOL[] = { "ZombieNormal", "ZombiePaper", "ZombieJacksonX" };



static const char *const CH_D9_0_POOL[] = { "ZombieNormal", "ZombiePaper", "ZombieJacksonX", "ZombieNormalWallnutABC" };



static const char *const CH_D18_0_POOL[] = { "ZombiePolevaulter", "ZombiePogo", "ZombieJacksonX" };






static const char *const CH_D35_0_POOL[] = { "ZombieNormal" };


static const char *const CH_D35_2_POOL[] = { "ZombieNormalCone" };



static const char *const CH_D35_5_POOL[] = { "ZombieNormal", "ZombieNormalCone" };

static const char *const CH_D35_6_POOL[] = { "ZombieNormalBucket", "ZombiePolevaulter" };

static const char *const CH_D35_7_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieSnorkle" };



static const char *const CH_D35_10_POOL[] = { "ZombiePolevaulter", "ZombiePaper" };


static const char *const CH_D35_12_POOL[] = { "ZombieNormalBucket" };

static const char *const CH_D35_13_POOL[] = { "ZombiePolevaulter", "ZombieSleeper" };

static const char *const CH_D35_14_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePaper" };


static const char *const CH_D35_16_POOL[] = { "ZombieSnorkle", "ZombieDuck" };

static const char *const CH_D35_17_POOL[] = { "ZombieNormalCone", "ZombiePaper" };


static const char *const CH_D35_19_POOL[] = { "ZombieSnorkle" };

static const char *const CH_D35_20_POOL[] = { "ZombieNormal", "ZombiePolevaulter", "ZombieNormalCone" };

static const char *const CH_D35_21_POOL[] = { "ZombieDuck" };

static const char *const CH_D35_22_POOL[] = { "ZombieLadder" };


static const char *const CH_D35_24_POOL[] = { "ZombieLadder", "ZombieNormalBucket" };




static const char *const CH_D35_28_POOL[] = { "ZombiePaper", "ZombiePolevaulter" };

static const char *const CH_D35_29_POOL[] = { "ZombieNormalBucket", "ZombieLadder" };


static const char *const CH_D35_31_POOL[] = { "ZombiePaper", "ZombiePolevaulter", "ZombieNormal" };

static const char *const CH_D35_32_POOL[] = { "ZombieFootball" };

static const char *const CH_D35_33_POOL[] = { "ZombieDolphinrider", "ZombieSnorkle" };

static const char *const CH_D35_34_POOL[] = { "ZombieNormalCone", "ZombieNormal", "ZombieDuck" };

static const char *const CH_D35_35_POOL[] = { "ZombieDolphinrider" };

static const char *const CH_D35_36_POOL[] = { "ZombieSnorkle", "ZombieNormalCone", "ZombieNormalBucket" };

static const char *const CH_D35_37_POOL[] = { "ZombiePolevaulter" };



static const char *const CH_D35_40_POOL[] = { "ZombiePaper", "ZombieSleeper", "ZombieNormal" };

static const char *const CH_D35_41_POOL[] = { "ZombieFootball", "ZombieDolphinrider" };

static const char *const CH_D35_42_POOL[] = { "ZombieNormalCone", "ZombieLadder" };

static const char *const CH_D35_43_POOL[] = { "ZombieSnorkle", "ZombieDuck", "ZombiePolevaulter" };



static const char *const CH_D35_46_POOL[] = { "ZombieNormalCone", "ZombieNormal" };







static const char *const CH_D35_53_POOL[] = { "ZombieNormalCone", "ZombiePaper", "ZombieNormal", "ZombieDuck" };




static const char *const CH_D35_57_POOL[] = { "ZombiePolevaulter", "ZombieLadder" };

static const char *const CH_D35_58_POOL[] = { "ZombieNormalCone", "ZombiePaper", "ZombieNormalBucket" };

static const char *const CH_D38_0_POOL[] = { "ZombieNormalStarfruit" };

static const int CH_D46_0_COST[] = { 100, 100 };


static const char *const CH_D46_2_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieJackson" };
static const int CH_D46_2_COST[] = { 100, 100, 100, 166 };


static const char *const CH_D46_4_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieJackson", "ZombieBalloonColour" };
static const int CH_D46_4_COST[] = { 100, 100, 100, 166, 100 };



static const char *const CH_D46_7_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieJackson", "ZombieBalloonColour", "ZombieNormalTallnut" };
static const int CH_D46_7_COST[] = { 100, 100, 100, 166, 100, 1200 };

static const char *const CH_D46_8_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieJackson", "ZombieBalloonColour", "ZombieNormalTallnut", "ZombiePaper", "ZombieSleeper" };
static const int CH_D46_8_COST[] = { 100, 100, 100, 166, 100, 1200, 100, 100 };

static const char *const CH_D46_9_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieJackson", "ZombieBalloonJackson", "ZombieBalloonColour", "ZombieNormalTallnut", "ZombiePaper", "ZombieSleeper" };
static const int CH_D46_9_COST[] = { 100, 100, 100, 166, 100, 100, 1200, 100, 100 };

static const char *const CH_D46_10_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieJackson", "ZombieBalloonJackson", "ZombieBalloonColour", "ZombieNormalTallnut", "ZombieFootball", "ZombieSeaDemon", "ZombiePaper", "ZombieSleeper" };
static const int CH_D46_10_COST[] = { 100, 100, 100, 166, 100, 100, 1200, 100, 2000, 100, 100 };

static const char *const CH_D46_11_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieJackson", "ZombieBalloonJackson", "ZombieBalloonColour", "ZombieNormalTallnut", "ZombieNormalWallnutABC", "ZombieFootball", "ZombieSeaDemon", "ZombieGargantuarWallnutZ", "ZombiePaper", "ZombieSleeper" };
static const int CH_D46_11_COST[] = { 100, 100, 100, 166, 100, 100, 1200, 1850, 100, 2000, 2000, 100, 100 };








static const char *const CH_D46_19_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieJackson", "ZombieBalloonJackson", "ZombieBalloonColour", "ZombieNormalTallnut", "ZombieNormalWallnutABC", "ZombieFootball", "ZombieSeaDemon", "ZombiePaper", "ZombieSleeper" };
static const int CH_D46_19_COST[] = { 100, 100, 100, 166, 100, 100, 1200, 1850, 100, 2000, 100, 100 };

static const int CH_D51_0_COST[] = { 100 };


static const char *const CH_D60_0_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieFootball" };



static const char *const CH_D63_0_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

static const char *const CH_D65_0_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalSnowPea", "ZombieNormalPeaShooterSingle" };
static const int CH_D65_0_COST[] = { 100, 100, 100, 100 };











static const char *const CH_D65_11_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieNormalSnowPea", "ZombieNormalPeaShooterSingle" };
static const int CH_D65_11_COST[] = { 100, 100, 100, 100, 100 };

static const char *const CH_D65_12_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalSnowPea", "ZombieNormalPeaShooterSingle", "ZombieNormalWallnut" };
static const int CH_D65_12_COST[] = { 100, 100, 100, 100, 650 };

static const char *const CH_D65_13_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieNormalSnowPea", "ZombieNormalPeaShooterSingle", "ZombieNormalSunflower", "ZombieNormalWallnut" };
static const int CH_D65_13_COST[] = { 100, 100, 100, 100, 100, 100, 650 };

static const char *const CH_D65_14_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalSnowPea", "ZombieNormalPeaShooterSingle", "ZombieNormalSunflower", "ZombieNormalWallnut" };
static const int CH_D65_14_COST[] = { 100, 100, 100, 100, 100, 650 };












static const char *const CH_D65_26_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombieNormalSnowPea", "ZombieNormalPeaShooterSingle", "ZombieNormalSunflower", "ZombieNormalWallnut", "ZombieYetiDigger" };
static const int CH_D65_26_COST[] = { 100, 100, 100, 100, 100, 100, 650, 365 };














static const char *const CH_D71_0_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombiePolevaulter", "ZombieNormalScreendoor", "ZombieNormalPeaShooterSingle" };
static const int CH_D71_0_COST[] = { 100, 100, 100, 166, 100, 100 };

































static const char *const CH_D87_0_POOL[] = { "ZombieNormalPeaShooterSingle", "ZombiePaper", "ZombieFootball" };
static const int CH_D87_0_COST[] = { 100, 100, 100 };

static const char *const CH_D87_1_POOL[] = { "ZombieGargantuar", "ZombieFootball", "ZombieShieldArmor", "ZombieNormalGatlingPea", "ZombieNormalPeaShooterSingle" };
static const int CH_D87_1_COST[] = { 1500, 100, 100, 100, 100 };

static const char *const CH_D87_2_POOL[] = { "ZombieGargantuar", "ZombieFootball", "ZombieShadow" };
static const int CH_D87_2_COST[] = { 1500, 100, 166 };

static const char *const CH_D87_3_POOL[] = { "ZombieGargantuar", "ZombieFootball", "ZombieShieldArmor", "ZombieNormalGatlingPea" };
static const int CH_D87_3_COST[] = { 1500, 100, 100, 100 };

static const char *const CH_D87_4_POOL[] = { "ZombieNormalGatlingPea", "ZombieNormalPeaShooterSingle" };

static const char *const CH_D87_5_POOL[] = { "ZombieShieldArmor", "ZombieNormalGatlingPea" };

static const char *const CH_D87_6_POOL[] = { "ZombieGargantuar", "ZombieFootball", "ZombieFootballBlack" };
static const int CH_D87_6_COST[] = { 1500, 100, 100 };

static const char *const CH_D87_7_POOL[] = { "ZombieNormalPeaShooterSingle", "ZombiePaper" };











static const char *const CH_D89_10_POOL[] = { "ZombieNormalBucket", "ZombieShadow" };


static const char *const CH_D89_12_POOL[] = { "ZombieNormalCone", "ZombieNormalBucket" };

static const char *const CH_D89_13_POOL[] = { "ZombieShadow" };




static const char *const CH_D89_17_POOL[] = { "ZombieNormal", "ZombieShadow" };

static const char *const CH_D89_18_POOL[] = { "ZombieNormalBucket", "ZombieNormalCone" };











static const char *const CH_D89_29_POOL[] = { "ZombieGargantuar" };













































static const char *const CH_D93_0_POOL[] = { "ZombieNormalScreendoor", "ZombieNormal", "ZombieNormalCone" };


static const char *const CH_D93_2_POOL[] = { "ZombieNormalScreendoor", "ZombieNormal", "ZombieNormalCone", "ZombieBalloon" };






static const char *const CH_D93_8_POOL[] = { "ZombieNormalScreendoor", "ZombieNormal", "ZombieNormalCone", "ZombieBalloon", "ZombieNormalBucket" };







static const char *const CH_D93_15_POOL[] = { "ZombieNormalScreendoor", "ZombieNormal", "ZombieNormalCone", "ZombieBalloon", "ZombieNormalBucket", "ZombieImphacker", "ZombieFootball" };
static const int CH_D93_15_COST[] = { 100, 100, 100, 100, 100, 100, 100 };







static const char *const CH_D93_22_POOL[] = { "ZombieCat", "ZombieNormalScreendoor", "ZombieNormal", "ZombieNormalCone", "ZombieBalloon", "ZombieNormalBucket", "ZombieImphacker", "ZombieFootball" };
static const int CH_D93_22_COST[] = { 183, 100, 100, 100, 100, 100, 100, 100 };

static const char *const CH_D93_23_POOL[] = { "ZombieNormalScreendoor", "ZombieNormal", "ZombieNormalCone", "ZombieBalloon", "ZombieNormalBucket", "ZombieImphacker", "ZombieFootball", "ZombieCat" };
static const int CH_D93_23_COST[] = { 100, 100, 100, 100, 100, 100, 100, 183 };


static const char *const CH_D93_25_POOL[] = { "ZombieNormalScreendoor", "ZombieNormal", "ZombieNormalCone", "ZombieBalloon", "ZombieNormalBucket", "ZombieImphacker", "ZombieFootball", "ZombieGargantuarArmed", "ZombieCat" };
static const int CH_D93_25_COST[] = { 100, 100, 100, 100, 100, 100, 100, 1500, 183 };


















static const char *const CH_D100_3_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePolevaulter" };
static const int CH_D100_3_COST[] = { 100, 100, 166 };


























static const char *const CH_D103_0_POOL[] = { "ZombieNormalPeaShooterSingle", "ZombieNormalCone" };



static const char *const CH_D103_3_POOL[] = { "ZombieNormalScreendoor", "ZombieNormalPeaShooterSingle", "ZombieNormalCone" };




































static const char *const CH_D104_18_POOL[] = { "ZombieNormalCone", "ZombieFootball" };



static const char *const CH_D108_0_POOL[] = { "ZombieNormalCone", "ZombieNormal", "ZombieNormalScreendoor" };




static const char *const CH_D108_4_POOL[] = { "ZombieNormalCone", "ZombieNormal", "ZombieNormalBucket", "ZombieNormalScreendoor", "ZombiePolevaulter" };
static const int CH_D108_4_COST[] = { 100, 100, 100, 100, 166 };

static const char *const CH_D108_5_POOL[] = { "ZombieNormalCone", "ZombieNormal", "ZombieNormalBucket", "ZombieNormalScreendoor", "ZombiePolevaulter", "ZombieFootball", "ZombieZamboni", "ZombieSleeper" };
static const int CH_D108_5_COST[] = { 100, 100, 100, 100, 166, 100, 540, 100 };





static const char *const CH_D108_10_POOL[] = { "ZombieNormalBucket", "ZombieNormalScreendoor", "ZombiePolevaulter", "ZombieZamboni", "ZombieSleeper", "ZombieBed", "ZombieGargantuar", "ZombieGardener", "ZombieBalloonJackson" };
static const int CH_D108_10_COST[] = { 100, 100, 166, 540, 100, 700, 1500, 166, 100 };

static const char *const CH_D108_11_POOL[] = { "ZombieNormalBucket", "ZombieNormalScreendoor", "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieSleeper", "ZombieBed", "ZombieGargantuar", "ZombieGardener", "ZombieBalloonJackson" };
static const int CH_D108_11_COST[] = { 100, 100, 166, 100, 166, 540, 100, 700, 1500, 166, 100 };

static const char *const CH_D108_12_POOL[] = { "ZombieNormalBucket", "ZombieNormalScreendoor", "ZombiePolevaulter", "ZombiePolestriker", "ZombieSleeper", "ZombieBed", "ZombieGargantuar", "ZombieGardener", "ZombieBalloonJackson" };
static const int CH_D108_12_COST[] = { 100, 100, 166, 166, 100, 700, 1500, 166, 100 };

static const char *const CH_D108_13_POOL[] = { "ZombieNormalBucket", "ZombieNormalScreendoor", "ZombiePolevaulter", "ZombiePolestriker", "ZombieZamboni", "ZombieSleeper", "ZombieBed", "ZombieGargantuar", "ZombieGardener", "ZombieBalloonJackson" };
static const int CH_D108_13_COST[] = { 100, 100, 166, 166, 540, 100, 700, 1500, 166, 100 };


static const char *const CH_D108_15_POOL[] = { "ZombieNormalBucket", "ZombieNormalScreendoor", "ZombiePolevaulter", "ZombiePolestriker", "ZombieZamboni", "ZombieSleeper", "ZombieBed", "ZombieGargantuar", "ZombieGardener", "ZombieBalloonJackson", "ZombieZamboniIceShroom", "ZombieYetiDigger" };
static const int CH_D108_15_COST[] = { 100, 100, 166, 166, 540, 100, 700, 1500, 166, 100, 540, 365 };


static const char *const CH_D108_17_POOL[] = { "ZombieNormalScreendoor", "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieSleeper", "ZombieBed", "ZombieGargantuar", "ZombieGardener", "ZombieBalloonJackson", "ZombieZamboniIceShroom", "ZombieYetiDigger" };
static const int CH_D108_17_COST[] = { 100, 166, 100, 166, 540, 100, 700, 1500, 166, 100, 540, 365 };


static const char *const CH_D108_19_POOL[] = { "ZombieNormalScreendoor", "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieSleeper", "ZombieBed", "ZombieBalloonJackson", "ZombieZamboniIceShroom", "ZombieYetiDigger" };
static const int CH_D108_19_COST[] = { 100, 166, 100, 166, 540, 100, 700, 100, 540, 365 };

static const char *const CH_D108_20_POOL[] = { "ZombieFootball", "ZombiePolestriker", "ZombieAxe", "ZombieZamboni", "ZombieNecromancerB", "ZombieZamboniIceShroom", "ZombieYetiDigger", "ZombieGargantuarRedEyes", "ZombieDiggerPotatoMine", "ZombieFootballBlack" };
static const int CH_D108_20_COST[] = { 100, 166, 1000, 540, 1500, 540, 365, 3000, 100, 100 };

static const char *const CH_D108_21_POOL[] = { "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieBed", "ZombieZamboniIceShroom", "ZombieYetiDigger", "ZombieDiggerPotatoMine", "ZombieFootballBlack" };
static const int CH_D108_21_COST[] = { 166, 100, 166, 540, 700, 540, 365, 100, 100 };

static const char *const CH_D108_22_POOL[] = { "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieBed", "ZombieZamboniIceShroom", "ZombieYetiDigger", "ZombieGargantuarRedEyes", "ZombieDiggerPotatoMine" };
static const int CH_D108_22_COST[] = { 166, 100, 166, 540, 700, 540, 365, 3000, 100 };

static const char *const CH_D108_23_POOL[] = { "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieBed", "ZombieZamboniIceShroom", "ZombieYetiDigger", "ZombieGargantuarRedEyes", "ZombieDiggerPotatoMine", "ZombieFootballBlack" };
static const int CH_D108_23_COST[] = { 166, 100, 166, 540, 700, 540, 365, 3000, 100, 100 };

static const char *const CH_D108_24_POOL[] = { "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieBed", "ZombieBalloonJackson", "ZombieZamboniIceShroom", "ZombieYetiDigger", "ZombieDiggerPotatoMine", "ZombieGargantuarZamboni", "ZombieFootballBlack" };
static const int CH_D108_24_COST[] = { 166, 100, 166, 540, 700, 100, 540, 365, 100, 1500, 100 };

static const char *const CH_D108_25_POOL[] = { "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieBed", "ZombieBalloonJackson", "ZombieFootballGargantuar", "ZombieZamboniIceShroom", "ZombieYetiDigger", "ZombieGargantuarRedEyes", "ZombieDiggerPotatoMine", "ZombieGargantuarZamboni", "ZombieDuckRider", "ZombieFootballBlack" };
static const int CH_D108_25_COST[] = { 166, 100, 166, 540, 700, 100, 1500, 540, 365, 3000, 100, 1500, 400, 100 };



static const char *const CH_D108_28_POOL[] = { "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker", "ZombieZamboni", "ZombieBed", "ZombieBalloonJackson", "ZombieFootballGargantuar", "ZombieZamboniIceShroom", "ZombieYetiDigger", "ZombieDiggerPotatoMine", "ZombieGargantuarZamboni", "ZombieDuckRider", "ZombieFootballBlack" };
static const int CH_D108_28_COST[] = { 166, 100, 166, 540, 700, 100, 1500, 540, 365, 100, 1500, 400, 100 };




static const char *const CH_D122_0_POOL[] = { "ZombieSkeleton" };




static const char *const CH_D122_4_POOL[] = { "ZombieSkeleton", "ZombieNormal" };









static const char *const CH_D122_13_POOL[] = { "ZombieGargantuarArmed" };






































static const char *const CH_D125_19_POOL[] = { "ZombiePolestriker" };




















static const char *const CH_D127_0_POOL[] = { "ZombieNormalCone", "ZombieSleeper" };









static const char *const CH_D127_9_POOL[] = { "ZombieSleeper", "ZombieNormalBucket", "ZombieFootballGloomShroom" };


static const char *const CH_D127_11_POOL[] = { "ZombieSleeper", "ZombieNormalBucket" };




static const char *const CH_D128_0_POOL[] = { "ZombieNormalCone", "ZombieImp", "ZombieLadder" };

static const char *const CH_D128_1_POOL[] = { "ZombieNormalCone", "ZombieMerchant", "ZombieLadder" };
static const int CH_D128_1_COST[] = { 100, 325, 166 };

static const char *const CH_D128_2_POOL[] = { "ZombieGardener", "ZombieNormalCone", "ZombieImp" };
static const int CH_D128_2_COST[] = { 166, 100, 100 };

static const char *const CH_D130_0_POOL[] = { "ZombieDiamond", "ZombieNormalFirenut", "ZombieNormalCone", "ZombieFootballBlackGloomShroom", "ZombieGargantuarArmed", "ZombieChess", "ZombieDigger" };
static const int CH_D130_0_COST[] = { 100, 650, 100, 100, 1500, 166, 100 };

static const char *const CH_D131_0_POOL[] = { "ZombieGargantuarRedEyesArmed" };

static const char *const CH_D131_1_POOL[] = { "ZombieNecromancer" };

static const char *const CH_D131_2_POOL[] = { "ZombieFootballBlack" };

static const char *const CH_D131_3_POOL[] = { "ZombieDiamond" };

static const char *const CH_D134_0_POOL[] = { "ZombieGargantuarZamboni", "ZombieFootballGargantuar", "ZombieFootballGargantuarBlackWhiteEyes" };
static const int CH_D134_0_COST[] = { 1500, 1500, 1500 };













static const char *const CH_D141_5_POOL[] = { "ZombieSeaDemon" };





static const char *const CH_D142_1_POOL[] = { "ZombieNormalWallnut" };











static const char *const CH_D142_12_POOL[] = { "ZombieNormalTallnut" };













static const char *const CH_D144_3_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePolevaulter", "ZombiePaper", "ZombieNormalPeaShooterSingle" };
static const int CH_D144_3_COST[] = { 100, 100, 166, 100, 100 };


static const char *const CH_D144_5_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePolevaulter", "ZombiePaper", "ZombieNormalPeaShooterSingle", "ZombieShadow", "ZombieBalloon", "ZombieSleeper" };
static const int CH_D144_5_COST[] = { 100, 100, 166, 100, 100, 166, 100, 100 };




static const char *const CH_D144_9_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePolevaulter", "ZombiePaper", "ZombieNormalPeaShooterSingle", "ZombieShadow", "ZombieBalloon", "ZombieSleeper", "ZombieBalloonColour", "ZombieNormalBucket", "ZombieNormalWildPea", "ZombieSleeper" };
static const int CH_D144_9_COST[] = { 100, 100, 166, 100, 100, 166, 100, 100, 100, 100, 166, 100 };



static const char *const CH_D144_12_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePolevaulter", "ZombiePaper", "ZombieNormalPeaShooterSingle", "ZombieShadow", "ZombieBalloon", "ZombieSleeper", "ZombieBalloonColour", "ZombieNormalBucket", "ZombieNormalWildPea", "ZombieSleeper", "ZombieJackson", "ZombieZamboni", "ZombieFootball" };
static const int CH_D144_12_COST[] = { 100, 100, 166, 100, 100, 166, 100, 100, 100, 100, 166, 100, 166, 540, 100 };









static const char *const CH_D145_3_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", "ZombiePolevaulter", "ZombieBungi" };
static const int CH_D145_3_COST[] = { 100, 100, 100, 166, 225 };



static const char *const CH_D145_6_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", "ZombiePolevaulter", "ZombieBungi", "ZombieNormalScreendoor", "ZombieNormalPeaShooterSingle", "ZombieSleeper", "ZombieSnorkle" };
static const int CH_D145_6_COST[] = { 100, 100, 100, 166, 225, 100, 100, 100, 100 };



static const char *const CH_D145_9_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", "ZombiePolevaulter", "ZombieBungi", "ZombieNormalScreendoor", "ZombieNormalPeaShooterSingle", "ZombieSleeper", "ZombieSnorkle", "ZombieDolphinrider", "ZombieDolphiSN", "ZombieDiamond" };
static const int CH_D145_9_COST[] = { 100, 100, 100, 166, 225, 100, 100, 100, 100, 183, 183, 100 };



static const char *const CH_D145_12_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", "ZombiePolevaulter", "ZombieBungi", "ZombieNormalScreendoor", "ZombieNormalPeaShooterSingle", "ZombieSleeper", "ZombieSnorkle", "ZombieDolphinrider", "ZombieDolphiSN", "ZombieDiamond", "ZombieSnorkleTanglekelp", "ZombieNormalSquash", "ZombieFootball" };
static const int CH_D145_12_COST[] = { 100, 100, 100, 166, 225, 100, 100, 100, 100, 183, 183, 100, 100, 100, 100 };



static const char *const CH_D145_15_POOL[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", "ZombiePolevaulter", "ZombieBungi", "ZombieNormalScreendoor", "ZombieNormalPeaShooterSingle", "ZombieSleeper", "ZombieSnorkle", "ZombieDolphinrider", "ZombieDolphiSN", "ZombieDiamond", "ZombieSnorkleTanglekelp", "ZombieNormalSquash", "ZombieFootball", "ZombieGargantuar", "ZombieBungi" };
static const int CH_D145_15_COST[] = { 100, 100, 100, 166, 225, 100, 100, 100, 100, 183, 183, 100, 100, 100, 100, 1500, 225 };




/* v335: Level8_9 GridSpawnZombie 事件召唤池（一次性补丁生成，勿重生成整表） */
static const char *const L8_9_GS_POOL_0[] = { "ZombieNormal" };
static const char *const L8_9_GS_POOL_1[] = { "ZombieNormalBucket" };
static const char *const L8_9_GS_POOL_2[] = { "ZombieSkeleton" };
static const char *const L8_9_GS_POOL_3[] = { "ZombieGargantuar" };
static const char *const L8_9_GS_POOL_4[] = { "ZombieFarmer" };
static const char *const L8_9_GS_POOL_5[] = { "ZombieNecromancer" };
static const char *const L8_9_GS_POOL_6[] = { "ZombieNormal", "ZombieNormalBucket" };

/* v336: Level9_15 GridSpawnZombie 事件召唤池（一次性补丁生成，勿重生成整表） */
static const char *const L9_15_GS_POOL_0[] = { "ZombieNormal" };
static const char *const L9_15_GS_POOL_1[] = { "ZombieNormal", "ZombieNormalCone" };
static const char *const L9_15_GS_POOL_2[] = { "ZombieNormalScreendoor", "ZombieNormalBucket" };
static const char *const L9_15_GS_POOL_3[] = { "ZombieFootball" };
static const char *const L9_15_GS_POOL_4[] = { "ZombieNormalScreendoor" };
static const char *const L9_15_GS_POOL_5[] = { "ZombieNano", "ZombieRobot" };
static const char *const L9_15_GS_POOL_6[] = { "ZombiePortal" };
static const char *const L9_15_GS_POOL_7[] = { "ZombieRobot" };
static const char *const L9_15_GS_POOL_8[] = { "ZombieNano" };

/* v336: Level10_19 GridSpawnZombie 事件召唤池（一次性补丁生成，勿重生成整表） */
static const char *const L10_19_GS_POOL_0[] = { "ZombieNormal" };
static const char *const L10_19_GS_POOL_1[] = { "ZombieDuck" };
static const char *const L10_19_GS_POOL_2[] = { "ZombieEvoker" };
static const char *const L10_19_GS_POOL_3[] = { "ZombieDuckCone" };
static const char *const L10_19_GS_POOL_4[] = { "ZombieSeaDemon" };

/* v337: Level5_1 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_1_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level5_2 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_2_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieSleeper" };

/* v337: Level5_3 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_3_AD_POOL_0[] = { "ZombieNormal", "ZombiePaper", "ZombieNormalBucket" };

/* v337: Level5_4 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_4_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level5_5 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_5_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombiePaper" };
static const char *const L5_5_AD_POOL_1[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombiePaper", "ZombiePolevaulter", "ZombieFootball" };
static const char *const L5_5_AD_POOL_2[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", "ZombiePaper", "ZombiePolevaulter", "ZombieFootball", "ZombiePolestriker" };

/* v337: Level5_6 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_6_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieFootball" };

/* v337: Level5_7 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_7_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieSleeper" };

/* v337: Level5_8 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_8_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombiePolevaulter" };

/* v337: Level5_9 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_9_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level5_10 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_10_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level5_11 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_11_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalScreendoor" };

/* v337: Level5_12 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_12_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level5_13 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_13_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level5_14 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_14_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level5_15 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L5_15_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieBalloonColour" };

/* v337: Level6_1 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_1_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level6_2 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_2_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone" };

/* v337: Level6_3 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_3_AD_POOL_0[] = { "ZombieJackbox" };
static const char *const L6_3_AD_POOL_1[] = { "ZombieDiscopaper" };
static const char *const L6_3_AD_POOL_2[] = { "ZombieNormal", "ZombieNormalScreendoor" };

/* v337: Level6_4 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_4_AD_POOL_0[] = { "ZombieNormal", "ZombiePaper" };

/* v337: Level6_6 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_6_AD_POOL_0[] = { "ZombieNormalCone", "ZombieNormal" };

/* v337: Level6_7 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_7_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone" };

/* v337: Level6_8 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_8_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket" };

/* v337: Level6_9 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_9_AD_POOL_0[] = { "ZombieGargantuar" };
static const char *const L6_9_AD_POOL_1[] = { "ZombieGargantuar", "ZombieFootballGargantuar" };

/* v337: Level6_11 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_11_AD_POOL_0[] = { "ZombieNormalCone", "ZombieNormal", "ZombieDuck" };

/* v337: Level6_12 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_12_AD_POOL_0[] = { "ZombieNormalCone", "ZombieNormal" };

/* v337: Level6_13 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_13_AD_POOL_0[] = { "ZombieNormal", "ZombieNormalCone" };

/* v337: Level6_14 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_14_AD_POOL_0[] = { "ZombieNormalScreendoor", "ZombieNormal", "ZombieNormalBucket" };

/* v337: Level6_15 BungiSpawnZombie 空投池（一次性补丁生成，勿重生成整表） */
static const char *const L6_15_AD_POOL_0[] = { "ZombieNormalWallnut", "ZombieNormal", "ZombieNormalCone" };

static const ChallengeDynamicWave CHALLENGE_DYNAMIC[] = {
	{ "Challenge_Level3_1", 9, 1, 2, 0, 0, 0, 0, 0, CH_D6_0_POOL, 3, 0 },
	{ "Challenge_Level3_1", 19, 1, 4, 0, 0, 0, 0, 0, CH_D6_0_POOL, 3, 0 },
	{ "Challenge_Level3_1", 29, 1, 6, 0, 0, 0, 0, 0, CH_D6_0_POOL, 3, 0 },
	{ "Challenge_Level3_1D", 9, 1, 3, 0, 0, 0, 0, 0, CH_D7_0_POOL, 4, 0 },
	{ "Challenge_Level3_1D", 19, 1, 6, 0, 0, 0, 0, 0, CH_D7_0_POOL, 4, 0 },
	{ "Challenge_Level3_1D", 29, 1, 6, 0, 0, 0, 0, 0, CH_D7_0_POOL, 4, 0 },
	{ "Challenge_Level3_2", 9, 1, 2, 0, 0, 0, 0, 0, CH_D8_0_POOL, 3, 0 },
	{ "Challenge_Level3_2", 19, 1, 4, 0, 0, 0, 0, 0, CH_D8_0_POOL, 3, 0 },
	{ "Challenge_Level3_2", 29, 1, 6, 0, 0, 0, 0, 0, CH_D8_0_POOL, 3, 0 },
	{ "Challenge_Level3_2D", 9, 1, 3, 0, 0, 0, 0, 0, CH_D9_0_POOL, 4, 0 },
	{ "Challenge_Level3_2D", 19, 1, 6, 0, 0, 0, 0, 0, CH_D9_0_POOL, 4, 0 },
	{ "Challenge_Level3_2D", 29, 1, 6, 0, 0, 0, 0, 0, CH_D9_0_POOL, 4, 0 },
	{ "Challenge_Level5_1", 9, 1, 2, 0, 0, 0, 0, 0, CH_D18_0_POOL, 3, 0 },
	{ "Challenge_Level5_1", 19, 1, 4, 0, 0, 0, 0, 0, CH_D18_0_POOL, 3, 0 },
	{ "Challenge_Level5_1", 29, 1, 6, 0, 0, 0, 0, 0, CH_D18_0_POOL, 3, 0 },
	{ "Challenge_Level5_2", 9, 1, 2, 0, 0, 0, 0, 0, CH_D6_0_POOL, 3, 0 },
	{ "Challenge_Level5_2", 19, 1, 4, 0, 0, 0, 0, 0, CH_D6_0_POOL, 3, 0 },
	{ "Challenge_Level5_2", 29, 1, 6, 0, 0, 0, 0, 0, CH_D6_0_POOL, 3, 0 },
	{ "Challenge_Level10_3", 0, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level10_3", 1, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level10_3", 1, 1, 1, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level10_3", 2, 1, 2, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level10_3", 2, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level10_3", 3, 1, 3, 6, 1, 9, 5, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level10_3", 3, 1, 1, 6, 1, 9, 5, 0, CH_D35_6_POOL, 2, 0 },
	{ "Challenge_Level10_3", 4, 1, 3, 6, 1, 9, 5, 0, CH_D35_7_POOL, 3, 0 },
	{ "Challenge_Level10_3", 4, 1, 2, 6, 1, 9, 5, 0, CH_D35_6_POOL, 2, 0 },
	{ "Challenge_Level10_3", 5, 1, 3, 6, 1, 9, 5, 0, CH_D35_7_POOL, 3, 0 },
	{ "Challenge_Level10_3", 5, 1, 2, 6, 1, 9, 5, 0, CH_D35_10_POOL, 2, 0 },
	{ "Challenge_Level10_3", 6, 1, 3, 6, 1, 9, 5, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level10_3", 6, 1, 1, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level10_3", 6, 1, 2, 6, 1, 9, 5, 0, CH_D35_13_POOL, 2, 0 },
	{ "Challenge_Level10_3", 7, 1, 3, 6, 1, 9, 5, 0, CH_D35_14_POOL, 3, 0 },
	{ "Challenge_Level10_3", 7, 1, 1, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level10_3", 7, 1, 2, 6, 1, 9, 5, 0, CH_D35_16_POOL, 2, 0 },
	{ "Challenge_Level10_3", 8, 1, 2, 6, 1, 9, 5, 0, CH_D35_17_POOL, 2, 0 },
	{ "Challenge_Level10_3", 8, 1, 2, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level10_3", 8, 1, 2, 6, 1, 9, 5, 0, CH_D35_19_POOL, 1, 0 },
	{ "Challenge_Level10_3", 9, 1, 2, 6, 1, 9, 5, 0, CH_D35_20_POOL, 3, 0 },
	{ "Challenge_Level10_3", 9, 1, 2, 6, 1, 9, 5, 0, CH_D35_21_POOL, 1, 0 },
	{ "Challenge_Level10_3", 9, 1, 1, 6, 1, 9, 5, 0, CH_D35_22_POOL, 1, 0 },
	{ "Challenge_Level10_3", 10, 1, 3, 6, 1, 9, 5, 0, CH_D35_19_POOL, 1, 0 },
	{ "Challenge_Level10_3", 10, 1, 2, 6, 1, 9, 5, 0, CH_D35_24_POOL, 2, 0 },
	{ "Challenge_Level10_3", 10, 1, 3, 6, 1, 9, 5, 0, CH_D35_17_POOL, 2, 0 },
	{ "Challenge_Level10_3", 11, 1, 3, 6, 1, 9, 5, 0, CH_D35_7_POOL, 3, 0 },
	{ "Challenge_Level10_3", 11, 1, 2, 6, 1, 9, 5, 0, CH_D35_21_POOL, 1, 0 },
	{ "Challenge_Level10_3", 11, 1, 2, 6, 1, 9, 5, 0, CH_D35_28_POOL, 2, 0 },
	{ "Challenge_Level10_3", 12, 1, 3, 6, 1, 9, 5, 0, CH_D35_29_POOL, 2, 0 },
	{ "Challenge_Level10_3", 12, 1, 2, 6, 1, 9, 5, 0, CH_D35_19_POOL, 1, 0 },
	{ "Challenge_Level10_3", 12, 1, 3, 6, 1, 9, 5, 0, CH_D35_31_POOL, 3, 0 },
	{ "Challenge_Level10_3", 13, 1, 1, 6, 1, 9, 5, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level10_3", 13, 1, 2, 6, 1, 9, 5, 0, CH_D35_33_POOL, 2, 0 },
	{ "Challenge_Level10_3", 13, 1, 4, 6, 1, 9, 5, 0, CH_D35_34_POOL, 3, 0 },
	{ "Challenge_Level10_3", 14, 1, 2, 6, 1, 9, 5, 0, CH_D35_35_POOL, 1, 0 },
	{ "Challenge_Level10_3", 14, 1, 3, 6, 1, 9, 5, 0, CH_D35_36_POOL, 3, 0 },
	{ "Challenge_Level10_3", 14, 1, 2, 6, 1, 9, 5, 0, CH_D35_37_POOL, 1, 0 },
	{ "Challenge_Level10_3", 15, 1, 1, 6, 1, 9, 5, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level10_3", 15, 1, 3, 6, 1, 9, 5, 0, CH_D35_29_POOL, 2, 0 },
	{ "Challenge_Level10_3", 15, 1, 3, 6, 1, 9, 5, 0, CH_D35_40_POOL, 3, 0 },
	{ "Challenge_Level10_3", 16, 1, 3, 6, 1, 9, 5, 0, CH_D35_41_POOL, 2, 0 },
	{ "Challenge_Level10_3", 16, 1, 2, 6, 1, 9, 5, 0, CH_D35_42_POOL, 2, 0 },
	{ "Challenge_Level10_3", 16, 1, 3, 6, 1, 9, 5, 0, CH_D35_43_POOL, 3, 0 },
	{ "Challenge_Level10_3", 17, 1, 3, 6, 1, 9, 5, 0, CH_D35_21_POOL, 1, 0 },
	{ "Challenge_Level10_3", 17, 1, 4, 6, 1, 9, 5, 0, CH_D35_29_POOL, 2, 0 },
	{ "Challenge_Level10_3", 17, 1, 2, 6, 1, 9, 5, 0, CH_D35_46_POOL, 2, 0 },
	{ "Challenge_Level10_3", 18, 1, 2, 6, 1, 9, 5, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level10_3", 18, 1, 2, 6, 1, 9, 5, 0, CH_D35_37_POOL, 1, 0 },
	{ "Challenge_Level10_3", 18, 1, 2, 6, 1, 9, 5, 0, CH_D35_17_POOL, 2, 0 },
	{ "Challenge_Level10_3", 18, 1, 2, 6, 1, 9, 5, 0, CH_D35_19_POOL, 1, 0 },
	{ "Challenge_Level10_3", 19, 1, 3, 6, 1, 9, 5, 0, CH_D35_35_POOL, 1, 0 },
	{ "Challenge_Level10_3", 19, 1, 3, 6, 1, 9, 5, 0, CH_D35_29_POOL, 2, 0 },
	{ "Challenge_Level10_3", 19, 1, 4, 6, 1, 9, 5, 0, CH_D35_53_POOL, 4, 0 },
	{ "Challenge_Level10_3", 20, 1, 2, 6, 1, 9, 5, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level10_3", 20, 1, 4, 6, 1, 9, 5, 0, CH_D35_16_POOL, 2, 0 },
	{ "Challenge_Level10_3", 20, 1, 2, 6, 1, 9, 5, 0, CH_D35_35_POOL, 1, 0 },
	{ "Challenge_Level10_3", 20, 1, 2, 6, 1, 9, 5, 0, CH_D35_57_POOL, 2, 0 },
	{ "Challenge_Level10_3", 20, 1, 3, 6, 1, 9, 5, 0, CH_D35_58_POOL, 3, 0 },
	{ "Challenge_Level11_3", 20, 1, 6, 0, 0, 0, 0, 0, CH_D38_0_POOL, 1, 0 },
	{ "Challenge_Level14_2", 0, 0, 300, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level14_2", 1, 0, 400, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level14_2", 2, 0, 500, 0, 0, 0, 0, 0, CH_D46_2_POOL, 4, CH_D46_2_COST },
	{ "Challenge_Level14_2", 3, 0, 650, 0, 0, 0, 0, 0, CH_D46_2_POOL, 4, CH_D46_2_COST },
	{ "Challenge_Level14_2", 4, 0, 800, 0, 0, 0, 0, 0, CH_D46_4_POOL, 5, CH_D46_4_COST },
	{ "Challenge_Level14_2", 5, 0, 950, 0, 0, 0, 0, 0, CH_D46_4_POOL, 5, CH_D46_4_COST },
	{ "Challenge_Level14_2", 6, 0, 1150, 0, 0, 0, 0, 0, CH_D46_4_POOL, 5, CH_D46_4_COST },
	{ "Challenge_Level14_2", 7, 0, 1350, 0, 0, 0, 0, 0, CH_D46_7_POOL, 6, CH_D46_7_COST },
	{ "Challenge_Level14_2", 8, 0, 1600, 0, 0, 0, 0, 0, CH_D46_8_POOL, 8, CH_D46_8_COST },
	{ "Challenge_Level14_2", 9, 0, 1850, 0, 0, 0, 0, 0, CH_D46_9_POOL, 9, CH_D46_9_COST },
	{ "Challenge_Level14_2", 10, 0, 2100, 0, 0, 0, 0, 0, CH_D46_10_POOL, 11, CH_D46_10_COST },
	{ "Challenge_Level14_2", 11, 0, 2000, 0, 0, 0, 0, 0, CH_D46_11_POOL, 13, CH_D46_11_COST },
	{ "Challenge_Level14_2", 12, 0, 2400, 0, 0, 0, 0, 0, CH_D46_11_POOL, 13, CH_D46_11_COST },
	{ "Challenge_Level14_2", 13, 0, 2700, 0, 0, 0, 0, 0, CH_D46_11_POOL, 13, CH_D46_11_COST },
	{ "Challenge_Level14_2", 14, 0, 3000, 0, 0, 0, 0, 0, CH_D46_11_POOL, 13, CH_D46_11_COST },
	{ "Challenge_Level14_2", 15, 0, 3300, 0, 0, 0, 0, 0, CH_D46_11_POOL, 13, CH_D46_11_COST },
	{ "Challenge_Level14_2", 16, 0, 3600, 0, 0, 0, 0, 0, CH_D46_11_POOL, 13, CH_D46_11_COST },
	{ "Challenge_Level14_2", 17, 0, 3900, 0, 0, 0, 0, 0, CH_D46_11_POOL, 13, CH_D46_11_COST },
	{ "Challenge_Level14_2", 18, 0, 4000, 0, 0, 0, 0, 0, CH_D46_11_POOL, 13, CH_D46_11_COST },
	{ "Challenge_Level14_2", 19, 0, 4000, 0, 0, 0, 0, 0, CH_D46_19_POOL, 12, CH_D46_19_COST },
	{ "Challenge_Level16_1", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level17_2", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond1_1", 6, 1, 4, 0, 0, 0, 0, 0, CH_D60_0_POOL, 3, 0 },
	{ "Challenge_Level_Diamond1_1", 13, 1, 4, 0, 0, 0, 0, 0, CH_D60_0_POOL, 3, 0 },
	{ "Challenge_Level_Diamond1_1", 20, 1, 4, 0, 0, 0, 0, 0, CH_D60_0_POOL, 3, 0 },
	{ "Challenge_Level_Diamond1_4", 20, 1, 5, 0, 0, 0, 0, 0, CH_D63_0_POOL, 3, 0 },
	{ "Challenge_Level_Diamond1_6", 0, 0, 200, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 1, 0, 300, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 2, 0, 400, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 3, 0, 500, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 4, 0, 600, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 5, 0, 700, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 6, 0, 800, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 7, 0, 900, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 8, 0, 1000, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 9, 0, 1500, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 10, 0, 1400, 0, 0, 0, 0, 0, CH_D65_0_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond1_6", 11, 0, 1600, 0, 0, 0, 0, 0, CH_D65_11_POOL, 5, CH_D65_11_COST },
	{ "Challenge_Level_Diamond1_6", 12, 0, 1800, 0, 0, 0, 0, 0, CH_D65_12_POOL, 5, CH_D65_12_COST },
	{ "Challenge_Level_Diamond1_6", 13, 0, 2000, 0, 0, 0, 0, 0, CH_D65_13_POOL, 7, CH_D65_13_COST },
	{ "Challenge_Level_Diamond1_6", 14, 0, 2200, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 15, 0, 2400, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 16, 0, 2600, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 17, 0, 2800, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 18, 0, 3000, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 19, 0, 3500, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 20, 0, 3400, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 21, 0, 3600, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 22, 0, 3800, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 23, 0, 4000, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 24, 0, 4200, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 25, 0, 4400, 0, 0, 0, 0, 0, CH_D65_14_POOL, 6, CH_D65_14_COST },
	{ "Challenge_Level_Diamond1_6", 26, 0, 4600, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 27, 0, 4800, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 28, 0, 5000, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 29, 0, 6000, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 30, 0, 6200, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 31, 0, 6400, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 32, 0, 6800, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 33, 0, 7000, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 34, 0, 7200, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 35, 0, 7400, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 36, 0, 7600, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 37, 0, 7800, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 38, 0, 8000, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond1_6", 39, 0, 9000, 0, 0, 0, 0, 0, CH_D65_26_POOL, 8, CH_D65_26_COST },
	{ "Challenge_Level_Diamond2_6", 0, 0, 400, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 1, 0, 400, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 2, 0, 400, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 3, 0, 400, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 4, 0, 400, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 5, 0, 500, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 6, 0, 600, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 7, 0, 700, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 8, 0, 700, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 9, 0, 1100, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 10, 0, 1000, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 11, 0, 1000, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 12, 0, 1100, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 13, 0, 1200, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 14, 0, 1300, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 15, 0, 1400, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 16, 0, 1500, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 17, 0, 1600, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 18, 0, 1700, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 19, 0, 2300, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 20, 0, 2000, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 21, 0, 2100, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 22, 0, 2200, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 23, 0, 2400, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 24, 0, 2300, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 25, 0, 2400, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 26, 0, 2500, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 27, 0, 2600, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 28, 0, 2600, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond2_6", 29, 0, 2600, 0, 0, 0, 0, 0, CH_D71_0_POOL, 6, CH_D71_0_COST },
	{ "Challenge_Level_Diamond3_5", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond3_6", 6, 1, 5, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond3_6", 13, 1, 5, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_4", 0, 0, 600, 0, 0, 0, 0, 0, CH_D87_0_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond5_4", 2, 0, 1000, 0, 0, 0, 0, 0, CH_D87_1_POOL, 5, CH_D87_1_COST },
	{ "Challenge_Level_Diamond5_4", 4, 0, 800, 0, 0, 0, 0, 0, CH_D87_2_POOL, 3, CH_D87_2_COST },
	{ "Challenge_Level_Diamond5_4", 7, 0, 600, 0, 0, 0, 0, 0, CH_D87_3_POOL, 4, CH_D87_3_COST },
	{ "Challenge_Level_Diamond5_4", 11, 0, 900, 0, 0, 0, 0, 0, CH_D87_4_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond5_4", 14, 0, 600, 0, 0, 0, 0, 0, CH_D87_5_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond5_4", 17, 0, 900, 0, 0, 0, 0, 0, CH_D87_6_POOL, 3, CH_D87_6_COST },
	{ "Challenge_Level_Diamond5_4", 20, 1, 5, 0, 0, 0, 0, 0, CH_D87_7_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 0, 1, 4, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 1, 1, 3, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 1, 1, 2, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 2, 1, 3, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 2, 1, 3, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 3, 1, 4, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 3, 1, 1, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 4, 1, 3, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 4, 1, 2, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 5, 1, 3, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 5, 1, 3, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 6, 1, 2, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 6, 1, 3, 0, 0, 0, 0, 0, CH_D89_12_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 6, 1, 2, 0, 0, 0, 0, 0, CH_D89_13_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 7, 1, 4, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 7, 1, 2, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 7, 1, 1, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 8, 1, 2, 0, 0, 0, 0, 0, CH_D89_17_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 8, 1, 3, 0, 0, 0, 0, 0, CH_D89_18_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 8, 1, 2, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 9, 1, 4, 0, 0, 0, 0, 0, CH_D89_17_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 9, 1, 3, 0, 0, 0, 0, 0, CH_D89_18_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 9, 1, 2, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 10, 1, 5, 0, 0, 0, 0, 0, CH_D89_17_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 10, 1, 4, 0, 0, 0, 0, 0, CH_D89_18_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 10, 1, 1, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 11, 1, 3, 0, 0, 0, 0, 0, CH_D89_17_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 11, 1, 3, 0, 0, 0, 0, 0, CH_D89_18_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 11, 1, 1, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 11, 1, 1, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 12, 1, 2, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 12, 1, 4, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 12, 1, 2, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 12, 1, 1, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 13, 1, 3, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 13, 1, 4, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 13, 1, 3, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 14, 1, 5, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 14, 1, 2, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 14, 1, 4, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 15, 1, 5, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 15, 1, 3, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 15, 1, 2, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 15, 1, 2, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 16, 1, 3, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 16, 1, 3, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 16, 1, 3, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 16, 1, 2, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 17, 1, 5, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 17, 1, 4, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 17, 1, 3, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 17, 1, 2, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 18, 1, 3, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 18, 1, 4, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 18, 1, 5, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 19, 1, 4, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 19, 1, 5, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 19, 1, 4, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 19, 1, 2, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 20, 1, 5, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 20, 1, 5, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 20, 1, 3, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 20, 1, 2, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 21, 1, 6, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 21, 1, 3, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 21, 1, 2, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 21, 1, 3, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 22, 1, 6, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 22, 1, 5, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 22, 1, 5, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 23, 1, 5, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 23, 1, 5, 0, 0, 0, 0, 0, CH_D89_10_POOL, 2, 0 },
	{ "Challenge_Level_Diamond5_6", 23, 1, 4, 0, 0, 0, 0, 0, CH_D35_32_POOL, 1, 0 },
	{ "Challenge_Level_Diamond5_6", 23, 1, 3, 0, 0, 0, 0, 0, CH_D89_29_POOL, 1, 0 },
	{ "Challenge_Level_Diamond6_4", 0, 0, 400, 0, 0, 0, 0, 0, CH_D93_0_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond6_4", 1, 0, 500, 0, 0, 0, 0, 0, CH_D93_0_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond6_4", 2, 0, 600, 0, 0, 0, 0, 0, CH_D93_2_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond6_4", 3, 0, 700, 0, 0, 0, 0, 0, CH_D93_2_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond6_4", 4, 0, 800, 0, 0, 0, 0, 0, CH_D93_2_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond6_4", 5, 0, 900, 0, 0, 0, 0, 0, CH_D93_2_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond6_4", 6, 0, 1000, 0, 0, 0, 0, 0, CH_D93_2_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond6_4", 7, 0, 1100, 0, 0, 0, 0, 0, CH_D93_2_POOL, 4, CH_D65_0_COST },
	{ "Challenge_Level_Diamond6_4", 8, 0, 1200, 0, 0, 0, 0, 0, CH_D93_8_POOL, 5, CH_D65_11_COST },
	{ "Challenge_Level_Diamond6_4", 9, 0, 1300, 0, 0, 0, 0, 0, CH_D93_8_POOL, 5, CH_D65_11_COST },
	{ "Challenge_Level_Diamond6_4", 10, 0, 1400, 0, 0, 0, 0, 0, CH_D93_8_POOL, 5, CH_D65_11_COST },
	{ "Challenge_Level_Diamond6_4", 11, 0, 1500, 0, 0, 0, 0, 0, CH_D93_8_POOL, 5, CH_D65_11_COST },
	{ "Challenge_Level_Diamond6_4", 12, 0, 1600, 0, 0, 0, 0, 0, CH_D93_8_POOL, 5, CH_D65_11_COST },
	{ "Challenge_Level_Diamond6_4", 13, 0, 1700, 0, 0, 0, 0, 0, CH_D93_8_POOL, 5, CH_D65_11_COST },
	{ "Challenge_Level_Diamond6_4", 14, 0, 1800, 0, 0, 0, 0, 0, CH_D93_8_POOL, 5, CH_D65_11_COST },
	{ "Challenge_Level_Diamond6_4", 15, 0, 1900, 0, 0, 0, 0, 0, CH_D93_15_POOL, 7, CH_D93_15_COST },
	{ "Challenge_Level_Diamond6_4", 16, 0, 2000, 0, 0, 0, 0, 0, CH_D93_15_POOL, 7, CH_D93_15_COST },
	{ "Challenge_Level_Diamond6_4", 17, 0, 2200, 0, 0, 0, 0, 0, CH_D93_15_POOL, 7, CH_D93_15_COST },
	{ "Challenge_Level_Diamond6_4", 18, 0, 2400, 0, 0, 0, 0, 0, CH_D93_15_POOL, 7, CH_D93_15_COST },
	{ "Challenge_Level_Diamond6_4", 19, 0, 2600, 0, 0, 0, 0, 0, CH_D93_15_POOL, 7, CH_D93_15_COST },
	{ "Challenge_Level_Diamond6_4", 20, 0, 2800, 0, 0, 0, 0, 0, CH_D93_15_POOL, 7, CH_D93_15_COST },
	{ "Challenge_Level_Diamond6_4", 21, 0, 3000, 0, 0, 0, 0, 0, CH_D93_15_POOL, 7, CH_D93_15_COST },
	{ "Challenge_Level_Diamond6_4", 22, 0, 3200, 0, 0, 0, 0, 0, CH_D93_22_POOL, 8, CH_D93_22_COST },
	{ "Challenge_Level_Diamond6_4", 23, 0, 3400, 0, 0, 0, 0, 0, CH_D93_23_POOL, 8, CH_D93_23_COST },
	{ "Challenge_Level_Diamond6_4", 24, 0, 3600, 0, 0, 0, 0, 0, CH_D93_23_POOL, 8, CH_D93_23_COST },
	{ "Challenge_Level_Diamond6_4", 25, 0, 3500, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 26, 0, 3600, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 27, 0, 3700, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 28, 0, 3800, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 29, 0, 3900, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 30, 0, 4000, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 31, 0, 4100, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 32, 0, 4200, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 33, 0, 4300, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 34, 0, 4400, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 35, 0, 4500, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 36, 0, 4600, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 37, 0, 4700, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 38, 0, 4800, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond6_4", 39, 0, 5000, 0, 0, 0, 0, 0, CH_D93_25_POOL, 9, CH_D93_25_COST },
	{ "Challenge_Level_Diamond7_5", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond7_5", 1, 0, 200, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond7_5", 2, 0, 200, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond7_5", 3, 0, 300, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 4, 0, 200, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 5, 0, 200, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 6, 0, 400, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 7, 0, 300, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 8, 0, 400, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 9, 0, 400, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 10, 0, 400, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 11, 0, 500, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 12, 0, 600, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 13, 0, 700, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 14, 0, 600, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 15, 0, 600, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 16, 0, 600, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 17, 0, 600, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 18, 0, 600, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 19, 0, 700, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 20, 0, 900, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 21, 0, 800, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 22, 0, 900, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 23, 0, 900, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 24, 0, 900, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 25, 0, 1100, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 26, 0, 1100, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_5", 27, 0, 1300, 0, 0, 0, 0, 0, CH_D100_3_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond7_6", 0, 0, 1, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_2", 0, 0, 450, 0, 0, 0, 0, 0, CH_D103_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond8_2", 1, 0, 450, 0, 0, 0, 0, 0, CH_D103_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond8_2", 2, 0, 450, 0, 0, 0, 0, 0, CH_D103_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond8_2", 3, 0, 650, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 4, 0, 650, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 5, 0, 700, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 6, 0, 800, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 7, 0, 900, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 8, 0, 1000, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 9, 0, 1100, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 10, 0, 1200, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 11, 0, 1300, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 12, 0, 1300, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 13, 0, 1400, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 14, 0, 1300, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 15, 0, 1500, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 16, 0, 1600, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 17, 0, 1700, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 18, 0, 1800, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 19, 0, 1900, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_2", 20, 0, 2000, 0, 0, 0, 0, 0, CH_D103_3_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond8_3", 0, 0, 400, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 1, 0, 400, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 2, 0, 400, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 3, 0, 600, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 4, 0, 400, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 5, 0, 400, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 6, 0, 600, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 7, 0, 600, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 8, 0, 600, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 9, 0, 600, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 10, 0, 600, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 11, 0, 600, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 12, 0, 600, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 13, 0, 800, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 14, 0, 800, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 15, 0, 1000, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 16, 0, 1000, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 17, 0, 1200, 0, 0, 0, 0, 0, CH_D35_2_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond8_3", 18, 0, 1400, 0, 0, 0, 0, 0, CH_D104_18_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond8_3", 19, 0, 1400, 0, 0, 0, 0, 0, CH_D104_18_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond8_3", 20, 0, 1600, 0, 0, 0, 0, 0, CH_D104_18_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond9_1", 0, 0, 300, 0, 0, 0, 0, 0, CH_D108_0_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond9_1", 1, 0, 500, 0, 0, 0, 0, 0, CH_D108_0_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond9_1", 2, 0, 800, 0, 0, 0, 0, 0, CH_D108_0_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond9_1", 3, 0, 1200, 0, 0, 0, 0, 0, CH_D108_0_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond9_1", 4, 0, 1600, 0, 0, 0, 0, 0, CH_D108_4_POOL, 5, CH_D108_4_COST },
	{ "Challenge_Level_Diamond9_1", 5, 0, 2400, 0, 0, 0, 0, 0, CH_D108_5_POOL, 8, CH_D108_5_COST },
	{ "Challenge_Level_Diamond9_1", 6, 0, 2800, 0, 0, 0, 0, 0, CH_D108_5_POOL, 8, CH_D108_5_COST },
	{ "Challenge_Level_Diamond9_1", 7, 0, 3200, 0, 0, 0, 0, 0, CH_D108_5_POOL, 8, CH_D108_5_COST },
	{ "Challenge_Level_Diamond9_1", 8, 0, 3300, 0, 0, 0, 0, 0, CH_D108_5_POOL, 8, CH_D108_5_COST },
	{ "Challenge_Level_Diamond9_1", 9, 0, 3400, 0, 0, 0, 0, 0, CH_D108_5_POOL, 8, CH_D108_5_COST },
	{ "Challenge_Level_Diamond9_1", 10, 0, 3500, 0, 0, 0, 0, 0, CH_D108_10_POOL, 9, CH_D108_10_COST },
	{ "Challenge_Level_Diamond9_1", 11, 0, 3500, 0, 0, 0, 0, 0, CH_D108_11_POOL, 11, CH_D108_11_COST },
	{ "Challenge_Level_Diamond9_1", 12, 0, 3500, 0, 0, 0, 0, 0, CH_D108_12_POOL, 9, CH_D108_12_COST },
	{ "Challenge_Level_Diamond9_1", 13, 0, 3500, 0, 0, 0, 0, 0, CH_D108_13_POOL, 10, CH_D108_13_COST },
	{ "Challenge_Level_Diamond9_1", 14, 0, 3500, 0, 0, 0, 0, 0, CH_D108_13_POOL, 10, CH_D108_13_COST },
	{ "Challenge_Level_Diamond9_1", 15, 0, 3700, 0, 0, 0, 0, 0, CH_D108_15_POOL, 12, CH_D108_15_COST },
	{ "Challenge_Level_Diamond9_1", 16, 0, 3700, 0, 0, 0, 0, 0, CH_D108_15_POOL, 12, CH_D108_15_COST },
	{ "Challenge_Level_Diamond9_1", 17, 0, 3700, 0, 0, 0, 0, 0, CH_D108_17_POOL, 12, CH_D108_17_COST },
	{ "Challenge_Level_Diamond9_1", 18, 0, 3700, 0, 0, 0, 0, 0, CH_D108_17_POOL, 12, CH_D108_17_COST },
	{ "Challenge_Level_Diamond9_1", 19, 0, 3700, 0, 0, 0, 0, 0, CH_D108_19_POOL, 10, CH_D108_19_COST },
	{ "Challenge_Level_Diamond9_1", 20, 0, 3900, 0, 0, 0, 0, 0, CH_D108_20_POOL, 10, CH_D108_20_COST },
	{ "Challenge_Level_Diamond9_1", 21, 0, 3900, 0, 0, 0, 0, 0, CH_D108_21_POOL, 9, CH_D108_21_COST },
	{ "Challenge_Level_Diamond9_1", 22, 0, 3900, 0, 0, 0, 0, 0, CH_D108_22_POOL, 9, CH_D108_22_COST },
	{ "Challenge_Level_Diamond9_1", 23, 0, 3900, 0, 0, 0, 0, 0, CH_D108_23_POOL, 10, CH_D108_23_COST },
	{ "Challenge_Level_Diamond9_1", 24, 0, 3900, 0, 0, 0, 0, 0, CH_D108_24_POOL, 11, CH_D108_24_COST },
	{ "Challenge_Level_Diamond9_1", 25, 0, 4000, 0, 0, 0, 0, 0, CH_D108_25_POOL, 14, CH_D108_25_COST },
	{ "Challenge_Level_Diamond9_1", 26, 0, 4000, 0, 0, 0, 0, 0, CH_D108_25_POOL, 14, CH_D108_25_COST },
	{ "Challenge_Level_Diamond9_1", 27, 0, 4000, 0, 0, 0, 0, 0, CH_D108_25_POOL, 14, CH_D108_25_COST },
	{ "Challenge_Level_Diamond9_1", 28, 0, 4000, 0, 0, 0, 0, 0, CH_D108_28_POOL, 13, CH_D108_28_COST },
	{ "Challenge_Level_Diamond9_1", 29, 0, 4000, 0, 0, 0, 0, 0, CH_D108_28_POOL, 13, CH_D108_28_COST },
	{ "Challenge_Level_Diamond9_3", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond9_5", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, CH_D51_0_COST },
	{ "Challenge_Level_Diamond11_3", 2, 1, 2, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 2, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 4, 1, 3, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 4, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 5, 1, 5, 6, 1, 9, 5, 0, CH_D122_4_POOL, 2, 0 },
	{ "Challenge_Level_Diamond11_3", 6, 1, 3, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 6, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 10, 1, 4, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 10, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 12, 1, 4, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 12, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 13, 1, 3, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 13, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 13, 1, 2, 8, 1, 9, 5, 0, CH_D122_13_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 15, 1, 5, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 15, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 15, 1, 2, 8, 1, 9, 5, 0, CH_D122_13_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 17, 1, 4, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 17, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 17, 1, 2, 8, 1, 9, 5, 0, CH_D122_13_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 20, 1, 4, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 20, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 20, 1, 1, 8, 1, 9, 5, 0, CH_D122_13_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 24, 1, 5, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 24, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 24, 1, 2, 8, 1, 9, 5, 0, CH_D122_13_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 26, 1, 5, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 26, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 26, 1, 1, 8, 1, 9, 5, 0, CH_D122_13_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 27, 1, 5, 6, 1, 9, 5, 0, CH_D122_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 27, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_3", 27, 1, 2, 8, 1, 9, 5, 0, CH_D122_13_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 0, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 1, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 2, 1, 2, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 3, 1, 2, 6, 1, 9, 5, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond11_6", 3, 1, 2, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 4, 1, 2, 6, 1, 9, 5, 0, CH_D35_37_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 4, 1, 2, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 4, 1, 1, 6, 1, 9, 5, 0, CH_D35_22_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 5, 1, 2, 6, 1, 9, 5, 0, CH_D35_37_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 5, 1, 3, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 6, 1, 2, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 6, 1, 3, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 7, 1, 2, 6, 1, 9, 5, 0, CH_D35_22_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 7, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 7, 1, 2, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 8, 1, 4, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 8, 1, 3, 6, 1, 9, 5, 0, CH_D35_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 8, 1, 2, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 9, 1, 4, 6, 1, 9, 5, 0, CH_D35_46_POOL, 2, 0 },
	{ "Challenge_Level_Diamond11_6", 9, 1, 2, 6, 1, 9, 5, 0, CH_D125_19_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 9, 1, 3, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 10, 1, 4, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 10, 1, 2, 6, 1, 9, 5, 0, CH_D125_19_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 10, 1, 4, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 10, 1, 2, 6, 1, 9, 5, 0, CH_D35_37_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 11, 1, 4, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 11, 1, 2, 6, 1, 9, 5, 0, CH_D125_19_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 11, 1, 3, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 11, 1, 3, 6, 1, 9, 5, 0, CH_D35_57_POOL, 2, 0 },
	{ "Challenge_Level_Diamond11_6", 12, 1, 5, 6, 1, 9, 5, 0, CH_D35_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 12, 1, 4, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 12, 1, 4, 6, 1, 9, 5, 0, CH_D35_57_POOL, 2, 0 },
	{ "Challenge_Level_Diamond11_6", 13, 1, 6, 6, 1, 9, 5, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond11_6", 13, 1, 4, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 13, 1, 4, 6, 1, 9, 5, 0, CH_D35_57_POOL, 2, 0 },
	{ "Challenge_Level_Diamond11_6", 14, 1, 5, 6, 1, 9, 5, 0, CH_D35_5_POOL, 2, 0 },
	{ "Challenge_Level_Diamond11_6", 14, 1, 2, 6, 1, 9, 5, 0, CH_D125_19_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 14, 1, 4, 6, 1, 9, 5, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond11_6", 14, 1, 3, 6, 1, 9, 5, 0, CH_D35_57_POOL, 2, 0 },
	{ "Challenge_Level_Diamond12_2", 2, 0, 200, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 3, 0, 400, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 4, 0, 400, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 5, 0, 400, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 6, 0, 400, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 7, 0, 400, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 8, 0, 400, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 9, 0, 400, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 13, 0, 600, 0, 0, 0, 0, 0, CH_D127_0_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 14, 0, 800, 0, 0, 0, 0, 0, CH_D127_9_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond12_2", 15, 0, 800, 0, 0, 0, 0, 0, CH_D127_9_POOL, 3, CH_D87_0_COST },
	{ "Challenge_Level_Diamond12_2", 17, 0, 1600, 0, 0, 0, 0, 0, CH_D127_11_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 18, 0, 1200, 0, 0, 0, 0, 0, CH_D127_11_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 19, 0, 1200, 0, 0, 0, 0, 0, CH_D127_11_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_2", 20, 0, 1200, 0, 0, 0, 0, 0, CH_D127_11_POOL, 2, CH_D46_0_COST },
	{ "Challenge_Level_Diamond12_3", 9, 0, 400, 0, 0, 0, 0, 0, CH_D128_0_POOL, 3, CH_D100_3_COST },
	{ "Challenge_Level_Diamond12_3", 11, 0, 1200, 0, 0, 0, 0, 0, CH_D128_1_POOL, 3, CH_D128_1_COST },
	{ "Challenge_Level_Diamond12_3", 13, 0, 1000, 0, 0, 0, 0, 0, CH_D128_2_POOL, 3, CH_D128_2_COST },
	{ "Challenge_Level_Diamond12_5", 0, 0, 1, 0, 0, 0, 0, 0, CH_D130_0_POOL, 7, CH_D130_0_COST },
	{ "Challenge_Level_Diamond12_6", 20, 1, 1, 0, 0, 0, 0, 0, CH_D131_0_POOL, 1, 0 },
	{ "Challenge_Level_Diamond12_6", 20, 1, 1, 0, 0, 0, 0, 0, CH_D131_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond12_6", 20, 1, 1, 0, 0, 0, 0, 0, CH_D131_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond12_6", 20, 1, 1, 0, 0, 0, 0, 0, CH_D131_3_POOL, 1, 0 },
	{ "Challenge_Level_Diamond13_3", 8, 0, 2700, 0, 0, 0, 0, 0, CH_D134_0_POOL, 3, CH_D134_0_COST },
	{ "Challenge_Level_Diamond13_3", 9, 0, 2800, 0, 0, 0, 0, 0, CH_D134_0_POOL, 3, CH_D134_0_COST },
	{ "Challenge_Level_Diamond13_3", 10, 0, 3000, 0, 0, 0, 0, 0, CH_D134_0_POOL, 3, CH_D134_0_COST },
	{ "Challenge_Level_Diamond13_3", 11, 0, 3400, 0, 0, 0, 0, 0, CH_D134_0_POOL, 3, CH_D134_0_COST },
	{ "Challenge_Level_Diamond13_3", 12, 0, 2600, 0, 0, 0, 0, 0, CH_D134_0_POOL, 3, CH_D134_0_COST },
	{ "Challenge_Level_Diamond13_3", 13, 0, 2800, 0, 0, 0, 0, 0, CH_D134_0_POOL, 3, CH_D134_0_COST },
	{ "Challenge_Level_Diamond13_3", 14, 0, 2800, 0, 0, 0, 0, 0, CH_D134_0_POOL, 3, CH_D134_0_COST },
	{ "Challenge_Level_Diamond13_3", 15, 0, 3300, 0, 0, 0, 0, 0, CH_D134_0_POOL, 3, CH_D134_0_COST },
	{ "Challenge_Level_Diamond14_4", 6, 1, 2, 7, 1, 9, 6, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_4", 13, 1, 3, 7, 1, 9, 6, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_4", 13, 1, 2, 7, 1, 9, 6, 0, CH_D131_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_4", 20, 1, 4, 7, 1, 9, 6, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_4", 20, 1, 2, 7, 1, 9, 6, 0, CH_D131_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_4", 20, 1, 1, 7, 1, 9, 6, 0, CH_D141_5_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_4", 27, 1, 4, 7, 1, 9, 6, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_4", 27, 1, 2, 7, 1, 9, 6, 0, CH_D131_2_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_4", 27, 1, 2, 7, 1, 9, 6, 0, CH_D141_5_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 6, 1, 1, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 6, 1, 1, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 8, 1, 1, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 8, 1, 1, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 10, 1, 1, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 10, 1, 2, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 12, 1, 1, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 12, 1, 2, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 13, 1, 1, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 13, 1, 2, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 15, 1, 2, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 15, 1, 2, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 15, 1, 1, 0, 0, 0, 0, 0, CH_D142_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 17, 1, 2, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 17, 1, 2, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 17, 1, 1, 0, 0, 0, 0, 0, CH_D142_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 19, 1, 2, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 19, 1, 2, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 19, 1, 1, 0, 0, 0, 0, 0, CH_D142_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 20, 1, 2, 0, 0, 0, 0, 0, CH_D35_12_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 20, 1, 2, 0, 0, 0, 0, 0, CH_D142_1_POOL, 1, 0 },
	{ "Challenge_Level_Diamond14_5", 20, 1, 1, 0, 0, 0, 0, 0, CH_D142_12_POOL, 1, 0 },
	{ "HybridPark_Level1_1", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "HybridPark_Level1_1", 1, 0, 300, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "HybridPark_Level1_1", 2, 0, 400, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "HybridPark_Level1_1", 3, 0, 500, 0, 0, 0, 0, 0, CH_D144_3_POOL, 5, CH_D144_3_COST },
	{ "HybridPark_Level1_1", 4, 0, 600, 0, 0, 0, 0, 0, CH_D144_3_POOL, 5, CH_D144_3_COST },
	{ "HybridPark_Level1_1", 5, 0, 700, 0, 0, 0, 0, 0, CH_D144_5_POOL, 8, CH_D144_5_COST },
	{ "HybridPark_Level1_1", 6, 0, 800, 0, 0, 0, 0, 0, CH_D144_5_POOL, 8, CH_D144_5_COST },
	{ "HybridPark_Level1_1", 7, 0, 900, 0, 0, 0, 0, 0, CH_D144_5_POOL, 8, CH_D144_5_COST },
	{ "HybridPark_Level1_1", 8, 0, 1000, 0, 0, 0, 0, 0, CH_D144_5_POOL, 8, CH_D144_5_COST },
	{ "HybridPark_Level1_1", 9, 0, 1000, 0, 0, 0, 0, 0, CH_D144_9_POOL, 12, CH_D144_9_COST },
	{ "HybridPark_Level1_1", 10, 0, 1200, 0, 0, 0, 0, 0, CH_D144_9_POOL, 12, CH_D144_9_COST },
	{ "HybridPark_Level1_1", 11, 0, 1200, 0, 0, 0, 0, 0, CH_D144_9_POOL, 12, CH_D144_9_COST },
	{ "HybridPark_Level1_1", 12, 0, 1200, 0, 0, 0, 0, 0, CH_D144_12_POOL, 15, CH_D144_12_COST },
	{ "HybridPark_Level1_1", 13, 0, 1400, 0, 0, 0, 0, 0, CH_D144_12_POOL, 15, CH_D144_12_COST },
	{ "HybridPark_Level1_1", 14, 0, 1400, 0, 0, 0, 0, 0, CH_D144_12_POOL, 15, CH_D144_12_COST },
	{ "HybridPark_Level1_1", 15, 0, 1400, 0, 0, 0, 0, 0, CH_D144_12_POOL, 15, CH_D144_12_COST },
	{ "HybridPark_Level1_1", 16, 0, 1500, 0, 0, 0, 0, 0, CH_D144_12_POOL, 15, CH_D144_12_COST },
	{ "HybridPark_Level1_1", 17, 0, 1500, 0, 0, 0, 0, 0, CH_D144_12_POOL, 15, CH_D144_12_COST },
	{ "HybridPark_Level1_2", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "HybridPark_Level1_2", 1, 0, 300, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "HybridPark_Level1_2", 2, 0, 400, 0, 0, 0, 0, 0, CH_D35_5_POOL, 2, CH_D46_0_COST },
	{ "HybridPark_Level1_2", 3, 0, 600, 0, 0, 0, 0, 0, CH_D145_3_POOL, 5, CH_D145_3_COST },
	{ "HybridPark_Level1_2", 4, 0, 800, 0, 0, 0, 0, 0, CH_D145_3_POOL, 5, CH_D145_3_COST },
	{ "HybridPark_Level1_2", 5, 0, 1000, 0, 0, 0, 0, 0, CH_D145_3_POOL, 5, CH_D145_3_COST },
	{ "HybridPark_Level1_2", 6, 0, 1200, 0, 0, 0, 0, 0, CH_D145_6_POOL, 9, CH_D145_6_COST },
	{ "HybridPark_Level1_2", 7, 0, 1400, 0, 0, 0, 0, 0, CH_D145_6_POOL, 9, CH_D145_6_COST },
	{ "HybridPark_Level1_2", 8, 0, 1500, 0, 0, 0, 0, 0, CH_D145_6_POOL, 9, CH_D145_6_COST },
	{ "HybridPark_Level1_2", 9, 0, 1750, 0, 0, 0, 0, 0, CH_D145_9_POOL, 12, CH_D145_9_COST },
	{ "HybridPark_Level1_2", 10, 0, 2000, 0, 0, 0, 0, 0, CH_D145_9_POOL, 12, CH_D145_9_COST },
	{ "HybridPark_Level1_2", 11, 0, 2200, 0, 0, 0, 0, 0, CH_D145_9_POOL, 12, CH_D145_9_COST },
	{ "HybridPark_Level1_2", 12, 0, 2400, 0, 0, 0, 0, 0, CH_D145_12_POOL, 15, CH_D145_12_COST },
	{ "HybridPark_Level1_2", 13, 0, 2600, 0, 0, 0, 0, 0, CH_D145_12_POOL, 15, CH_D145_12_COST },
	{ "HybridPark_Level1_2", 14, 0, 2800, 0, 0, 0, 0, 0, CH_D145_12_POOL, 15, CH_D145_12_COST },
	{ "HybridPark_Level1_2", 15, 0, 3000, 0, 0, 0, 0, 0, CH_D145_15_POOL, 17, CH_D145_15_COST },
	{ "HybridPark_Level1_2", 16, 0, 3250, 0, 0, 0, 0, 0, CH_D145_15_POOL, 17, CH_D145_15_COST },
	{ "HybridPark_Level1_2", 17, 0, 3500, 0, 0, 0, 0, 0, CH_D145_15_POOL, 17, CH_D145_15_COST },
	{ "HybridPark_Level1_3", 0, 0, 200, 0, 0, 0, 0, 0, CH_D35_0_POOL, 1, CH_D51_0_COST },
	/* v335: Level8_9 GridSpawnZombie —— pck 原始 78 处格内召唤事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level8_9", 0, 1, 2, 8, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 1, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 2, 1, 3, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 3, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 3, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_1, 1, 0 },
	{ "Level8_9", 4, 1, 1, 6, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 4, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 4, 1, 1, 7, 1, 8, 5, 0, L8_9_GS_POOL_1, 1, 0 },
	{ "Level8_9", 5, 1, 3, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 5, 1, 1, 6, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 5, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_1, 1, 0 },
	{ "Level8_9", 6, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 6, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 6, 1, 1, 7, 1, 8, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 7, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 7, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 7, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 8, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 8, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 8, 1, 1, 7, 1, 8, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 9, 1, 2, 8, 1, 9, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 9, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 9, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 10, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 11, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 11, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 12, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 12, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 12, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 13, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 13, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 13, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 13, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 13, 1, 2, 7, 1, 9, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 14, 1, 2, 6, 1, 6, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 14, 1, 1, 6, 1, 6, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 14, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 15, 1, 4, 7, 1, 7, 5, 0, L8_9_GS_POOL_6, 2, 0 },
	{ "Level8_9", 15, 1, 2, 7, 1, 7, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 15, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 15, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 16, 1, 4, 8, 1, 8, 5, 0, L8_9_GS_POOL_6, 2, 0 },
	{ "Level8_9", 16, 1, 2, 7, 1, 7, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 16, 1, 1, 7, 1, 7, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 18, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 18, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 18, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 19, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 19, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 19, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 19, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 19, 1, 2, 6, 1, 8, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 20, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 20, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 20, 1, 2, 7, 1, 9, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 21, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 21, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 21, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 21, 1, 1, 6, 1, 7, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 22, 1, 4, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 22, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 22, 1, 2, 7, 1, 7, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 23, 1, 5, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 23, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 23, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 23, 1, 3, 7, 1, 9, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 24, 1, 2, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 24, 1, 1, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 24, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 24, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 24, 1, 2, 7, 1, 9, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 26, 1, 4, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 26, 1, 2, 7, 1, 7, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	{ "Level8_9", 27, 1, 5, 6, 1, 9, 5, 0, L8_9_GS_POOL_0, 1, 0 },
	{ "Level8_9", 27, 1, 2, 7, 1, 9, 5, 0, L8_9_GS_POOL_2, 1, 0 },
	{ "Level8_9", 27, 1, 2, 7, 1, 8, 5, 0, L8_9_GS_POOL_4, 1, 0 },
	{ "Level8_9", 27, 1, 1, 8, 1, 9, 5, 0, L8_9_GS_POOL_5, 1, 0 },
	{ "Level8_9", 27, 1, 3, 7, 1, 9, 5, 0, L8_9_GS_POOL_3, 1, 0 },
	/* v336: Level9_15 GridSpawnZombie —— pck 原始 65 处格内召唤事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level9_15", 0, 1, 1, 7, 1, 9, 4, 0, L9_15_GS_POOL_0, 1, 0 },
	{ "Level9_15", 1, 1, 2, 7, 1, 9, 4, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 2, 1, 2, 7, 1, 9, 4, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 3, 1, 2, 7, 1, 9, 4, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 3, 1, 1, 7, 1, 9, 4, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 4, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 4, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 5, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 5, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 5, 1, 1, 7, 1, 9, 4, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 6, 1, 3, 6, 2, 6, 4, 0, L9_15_GS_POOL_4, 1, 0 },
	{ "Level9_15", 6, 1, 1, 7, 1, 7, 1, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 6, 1, 1, 7, 5, 7, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 7, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 7, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 7, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 8, 1, 3, 7, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 8, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 8, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 9, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 9, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 9, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_5, 2, 0 },
	{ "Level9_15", 10, 1, 3, 7, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 10, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 10, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_5, 2, 0 },
	{ "Level9_15", 11, 1, 3, 7, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 11, 1, 3, 7, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 12, 1, 3, 7, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 12, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 12, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_5, 2, 0 },
	{ "Level9_15", 13, 1, 1, 6, 3, 6, 3, 0, L9_15_GS_POOL_6, 1, 0 },
	{ "Level9_15", 13, 1, 1, 7, 1, 7, 1, 0, L9_15_GS_POOL_7, 1, 0 },
	{ "Level9_15", 13, 1, 1, 7, 5, 7, 5, 0, L9_15_GS_POOL_7, 1, 0 },
	{ "Level9_15", 13, 1, 1, 8, 2, 8, 2, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 13, 1, 1, 8, 4, 8, 4, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 13, 1, 5, 9, 1, 9, 5, 0, L9_15_GS_POOL_0, 1, 0 },
	{ "Level9_15", 14, 1, 2, 6, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 14, 1, 2, 6, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 14, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 14, 1, 1, 6, 1, 8, 5, 0, L9_15_GS_POOL_6, 1, 0 },
	{ "Level9_15", 15, 1, 2, 6, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 15, 1, 2, 6, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 15, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 15, 1, 1, 6, 1, 8, 5, 0, L9_15_GS_POOL_6, 1, 0 },
	{ "Level9_15", 16, 1, 3, 6, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 16, 1, 1, 6, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 16, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_5, 2, 0 },
	{ "Level9_15", 16, 1, 1, 6, 1, 8, 5, 0, L9_15_GS_POOL_6, 1, 0 },
	{ "Level9_15", 17, 1, 5, 6, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 17, 1, 3, 6, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 17, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_5, 2, 0 },
	{ "Level9_15", 18, 1, 3, 6, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 18, 1, 1, 6, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 18, 1, 1, 7, 1, 9, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 18, 1, 2, 6, 1, 8, 5, 0, L9_15_GS_POOL_6, 1, 0 },
	{ "Level9_15", 19, 1, 3, 6, 1, 9, 5, 0, L9_15_GS_POOL_1, 2, 0 },
	{ "Level9_15", 19, 1, 1, 6, 1, 9, 5, 0, L9_15_GS_POOL_2, 2, 0 },
	{ "Level9_15", 19, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_3, 1, 0 },
	{ "Level9_15", 19, 1, 2, 7, 1, 9, 5, 0, L9_15_GS_POOL_5, 2, 0 },
	{ "Level9_15", 20, 1, 1, 7, 2, 7, 2, 0, L9_15_GS_POOL_6, 1, 0 },
	{ "Level9_15", 20, 1, 1, 6, 1, 6, 1, 0, L9_15_GS_POOL_7, 1, 0 },
	{ "Level9_15", 20, 1, 1, 6, 5, 6, 5, 0, L9_15_GS_POOL_7, 1, 0 },
	{ "Level9_15", 20, 1, 1, 7, 4, 7, 4, 0, L9_15_GS_POOL_6, 1, 0 },
	{ "Level9_15", 20, 1, 1, 8, 5, 8, 5, 0, L9_15_GS_POOL_8, 1, 0 },
	{ "Level9_15", 20, 1, 1, 8, 1, 8, 1, 0, L9_15_GS_POOL_8, 1, 0 },
	/* v336: Level10_19 GridSpawnZombie —— pck 原始 59 处格内召唤事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level10_19", 0, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 1, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 1, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 2, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 2, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 3, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 4, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 4, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 6, 1, 3, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 7, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 7, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 8, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 8, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 8, 1, 1, 8, 1, 9, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 9, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 9, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 10, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 10, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 11, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 11, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 13, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 13, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 13, 1, 1, 8, 1, 9, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 14, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 14, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 14, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 14, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_3, 1, 0 },
	{ "Level10_19", 15, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 15, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 15, 1, 1, 8, 1, 9, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 16, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 16, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 16, 1, 1, 8, 1, 8, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 17, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 17, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 17, 1, 2, 8, 1, 9, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 18, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 18, 1, 1, 8, 1, 8, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 18, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_4, 1, 0 },
	{ "Level10_19", 19, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 19, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 19, 1, 1, 8, 1, 9, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 20, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 20, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 20, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_4, 1, 0 },
	{ "Level10_19", 21, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 21, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 21, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 22, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 22, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 22, 1, 1, 8, 1, 9, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 22, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_4, 1, 0 },
	{ "Level10_19", 23, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 23, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 23, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_4, 1, 0 },
	{ "Level10_19", 27, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_0, 1, 0 },
	{ "Level10_19", 27, 1, 2, 7, 1, 8, 5, 0, L10_19_GS_POOL_1, 1, 0 },
	{ "Level10_19", 27, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_2, 1, 0 },
	{ "Level10_19", 27, 1, 1, 7, 1, 8, 5, 0, L10_19_GS_POOL_4, 1, 0 },
	/* v337: Level5_1 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_1", 13, 2, 4, 6, 1, 9, 5, 0, L5_1_AD_POOL_0, 3, 0 },
	/* v337: Level5_2 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_2", 13, 2, 4, 6, 1, 9, 5, 0, L5_2_AD_POOL_0, 3, 0 },
	/* v337: Level5_3 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_3", 13, 2, 4, 6, 1, 9, 5, 0, L5_3_AD_POOL_0, 3, 0 },
	/* v337: Level5_4 BungiSpawnZombie —— pck 原始 2 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_4", 13, 2, 4, 6, 1, 9, 5, 0, L5_4_AD_POOL_0, 3, 0 },
	{ "Level5_4", 20, 2, 4, 6, 1, 9, 5, 0, L5_4_AD_POOL_0, 3, 0 },
	/* v337: Level5_5 BungiSpawnZombie —— pck 原始 16 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_5", 0, 2, 2, 6, 1, 9, 5, 0, L5_5_AD_POOL_0, 4, 0 },
	{ "Level5_5", 1, 2, 2, 6, 1, 9, 5, 0, L5_5_AD_POOL_0, 4, 0 },
	{ "Level5_5", 2, 2, 3, 6, 1, 9, 5, 0, L5_5_AD_POOL_0, 4, 0 },
	{ "Level5_5", 3, 2, 3, 6, 1, 9, 5, 0, L5_5_AD_POOL_0, 4, 0 },
	{ "Level5_5", 4, 2, 4, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	{ "Level5_5", 5, 2, 4, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	{ "Level5_5", 6, 2, 5, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	{ "Level5_5", 7, 2, 5, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	{ "Level5_5", 8, 2, 6, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	{ "Level5_5", 9, 2, 6, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	{ "Level5_5", 10, 2, 6, 6, 1, 9, 5, 0, L5_5_AD_POOL_2, 7, 0 },
	{ "Level5_5", 11, 2, 6, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	{ "Level5_5", 12, 2, 8, 6, 1, 9, 5, 0, L5_5_AD_POOL_2, 7, 0 },
	{ "Level5_5", 13, 2, 8, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	{ "Level5_5", 14, 2, 10, 6, 1, 9, 5, 0, L5_5_AD_POOL_2, 7, 0 },
	{ "Level5_5", 15, 2, 10, 6, 1, 9, 5, 0, L5_5_AD_POOL_1, 6, 0 },
	/* v337: Level5_6 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_6", 13, 2, 4, 6, 1, 9, 5, 0, L5_6_AD_POOL_0, 3, 0 },
	/* v337: Level5_7 BungiSpawnZombie —— pck 原始 2 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_7", 13, 2, 4, 6, 1, 9, 5, 0, L5_7_AD_POOL_0, 3, 0 },
	{ "Level5_7", 20, 2, 4, 6, 1, 9, 5, 0, L5_7_AD_POOL_0, 3, 0 },
	/* v337: Level5_8 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_8", 13, 2, 4, 6, 1, 9, 5, 0, L5_8_AD_POOL_0, 3, 0 },
	/* v337: Level5_9 BungiSpawnZombie —— pck 原始 2 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_9", 13, 2, 4, 6, 1, 9, 5, 0, L5_9_AD_POOL_0, 3, 0 },
	{ "Level5_9", 20, 2, 4, 6, 1, 9, 5, 0, L5_9_AD_POOL_0, 3, 0 },
	/* v337: Level5_10 BungiSpawnZombie —— pck 原始 2 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_10", 13, 2, 4, 6, 1, 9, 5, 0, L5_10_AD_POOL_0, 3, 0 },
	{ "Level5_10", 20, 2, 4, 6, 1, 9, 5, 0, L5_10_AD_POOL_0, 3, 0 },
	/* v337: Level5_11 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_11", 13, 2, 4, 6, 1, 9, 5, 0, L5_11_AD_POOL_0, 3, 0 },
	/* v337: Level5_12 BungiSpawnZombie —— pck 原始 2 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_12", 13, 2, 4, 6, 1, 9, 5, 0, L5_12_AD_POOL_0, 3, 0 },
	{ "Level5_12", 20, 2, 4, 6, 1, 9, 5, 0, L5_12_AD_POOL_0, 3, 0 },
	/* v337: Level5_13 BungiSpawnZombie —— pck 原始 2 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_13", 13, 2, 4, 6, 1, 9, 5, 0, L5_13_AD_POOL_0, 3, 0 },
	{ "Level5_13", 20, 2, 4, 6, 1, 9, 5, 0, L5_13_AD_POOL_0, 3, 0 },
	/* v337: Level5_14 BungiSpawnZombie —— pck 原始 2 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_14", 13, 2, 4, 6, 1, 9, 5, 0, L5_14_AD_POOL_0, 3, 0 },
	{ "Level5_14", 20, 2, 4, 6, 1, 9, 5, 0, L5_14_AD_POOL_0, 3, 0 },
	/* v337: Level5_15 BungiSpawnZombie —— pck 原始 2 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level5_15", 13, 2, 4, 6, 1, 9, 5, 0, L5_15_AD_POOL_0, 3, 0 },
	{ "Level5_15", 20, 2, 4, 6, 1, 9, 5, 0, L5_15_AD_POOL_0, 3, 0 },
	/* v337: Level6_1 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_1", 13, 2, 3, 4, 1, 8, 5, 0, L6_1_AD_POOL_0, 3, 0 },
	/* v337: Level6_2 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_2", 20, 2, 4, 4, 1, 8, 5, 0, L6_2_AD_POOL_0, 2, 0 },
	/* v337: Level6_3 BungiSpawnZombie —— pck 原始 6 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_3", 6, 2, 2, 6, 1, 9, 5, 0, L6_3_AD_POOL_0, 1, 0 },
	{ "Level6_3", 6, 2, 1, 6, 1, 9, 5, 0, L6_3_AD_POOL_1, 1, 0 },
	{ "Level6_3", 10, 2, 2, 6, 1, 9, 5, 0, L6_3_AD_POOL_0, 1, 0 },
	{ "Level6_3", 10, 2, 6, 6, 1, 9, 5, 0, L6_3_AD_POOL_2, 2, 0 },
	{ "Level6_3", 13, 2, 2, 6, 1, 9, 5, 0, L6_3_AD_POOL_0, 1, 0 },
	{ "Level6_3", 13, 2, 3, 6, 1, 9, 5, 0, L6_3_AD_POOL_1, 1, 0 },
	/* v337: Level6_4 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_4", 16, 2, 3, 4, 1, 8, 5, 0, L6_4_AD_POOL_0, 2, 0 },
	/* v337: Level6_6 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_6", 15, 2, 4, 4, 1, 8, 5, 0, L6_6_AD_POOL_0, 2, 0 },
	/* v337: Level6_7 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_7", 20, 2, 4, 4, 1, 8, 5, 0, L6_7_AD_POOL_0, 2, 0 },
	/* v337: Level6_8 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_8", 20, 2, 3, 4, 1, 8, 5, 0, L6_8_AD_POOL_0, 3, 0 },
	/* v337: Level6_9 BungiSpawnZombie —— pck 原始 7 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_9", 5, 2, 1, 7, 1, 8, 5, 0, L6_9_AD_POOL_0, 1, 0 },
	{ "Level6_9", 8, 2, 1, 7, 1, 8, 5, 0, L6_9_AD_POOL_0, 1, 0 },
	{ "Level6_9", 10, 2, 1, 7, 1, 8, 5, 0, L6_9_AD_POOL_0, 1, 0 },
	{ "Level6_9", 12, 2, 1, 7, 1, 8, 5, 0, L6_9_AD_POOL_0, 1, 0 },
	{ "Level6_9", 16, 2, 2, 7, 1, 8, 5, 0, L6_9_AD_POOL_0, 1, 0 },
	{ "Level6_9", 24, 2, 1, 7, 1, 8, 5, 0, L6_9_AD_POOL_0, 1, 0 },
	{ "Level6_9", 27, 2, 1, 4, 1, 8, 5, 0, L6_9_AD_POOL_1, 2, 0 },
	/* v337: Level6_11 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_11", 19, 2, 2, 4, 1, 8, 5, 0, L6_11_AD_POOL_0, 3, 0 },
	/* v337: Level6_12 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_12", 17, 2, 2, 4, 1, 8, 5, 0, L6_12_AD_POOL_0, 2, 0 },
	/* v337: Level6_13 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_13", 23, 2, 3, 4, 1, 8, 5, 0, L6_13_AD_POOL_0, 2, 0 },
	/* v337: Level6_14 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_14", 27, 2, 3, 4, 1, 8, 5, 0, L6_14_AD_POOL_0, 3, 0 },
	/* v337: Level6_15 BungiSpawnZombie —— pck 原始 1 处蹦极空投事件，原表从未收录；纯追加，不改任何关卡本来的波次出怪 */
	{ "Level6_15", 27, 2, 3, 4, 1, 8, 5, 0, L6_15_AD_POOL_0, 3, 0 },
};
#define CHALLENGE_DYNAMIC_COUNT 836

/* ---- 魅惑僵尸卡：卡名 -> 运行时僵尸类型 + 费用/冷却（近似） ---- */
typedef struct {
    const char *card;
    const char *zombie;
    int cost;
    float cd;
} ChallengeZombieCard;
static const ChallengeZombieCard CHALLENGE_ZOMBIE_CARDS[] = {
	{ "ZombieCrew", "ZombieCrew", 66, 6.67f },
	{ "ZombieDiscoFire", "ZombieDiscoFire", 96, 9.66f },
	{ "ZombieFootball", "ZombieFootball", 60, 6.00f },
	{ "ZombieFootballBlackGloomShroom", "ZombieFootballBlackGloomShroom", 60, 6.00f },
	{ "ZombieGargantuar", "ZombieGargantuar", 200, 20.00f },
	{ "ZombieJackson", "ZombieJackson", 66, 6.67f },
	{ "ZombieNormal", "ZombieNormal", 60, 6.00f },
	{ "ZombieNormalBucket", "ZombieNormalBucket", 60, 6.00f },
	{ "ZombieNormalCone", "ZombieNormalCone", 60, 6.00f },
	{ "ZombieNormalCornpult", "ZombieNormalCornpult", 60, 6.00f },
	{ "ZombieNormalGatlingPea", "ZombieNormalGatlingPea", 60, 6.00f },
	{ "ZombieNormalIceTallnut", "ZombieNormalIceTallnut", 225, 22.50f },
	{ "ZombieNormalJalapeno", "ZombieNormalJalapeno", 66, 6.67f },
	{ "ZombieNormalPeaShooterSingle", "ZombieNormalPeaShooterSingle", 150, 15.00f },
	{ "ZombieNormalScreendoor", "ZombieNormalScreendoor", 60, 6.00f },
	{ "ZombieNormalSnowPea", "ZombieNormalSnowPea", 60, 6.00f },
	{ "ZombieNormalSquash", "ZombieNormalSquash", 60, 6.00f },
	{ "ZombieNormalSunflower", "ZombieNormalSunflower", 100, 10.00f },
	{ "ZombieNormalThreePeater", "ZombieNormalThreePeater", 60, 6.00f },
	{ "ZombieNormalWallnut", "ZombieNormalWallnut", 115, 11.50f },
	{ "ZombiePolevaulter", "ZombiePolevaulter", 66, 6.67f },
	{ "ZombieShieldArmor", "ZombieShieldArmor", 60, 6.00f },
	{ "ZombieSleeper", "ZombieSleeper", 60, 6.00f },
	{ "ZombieVampire", "ZombieVampire", 90, 9.00f },
};
#define CHALLENGE_ZOMBIE_CARD_COUNT 24

/* ---- 波次墓碑生成事件（挑战关，结构复用 TDGraveEvent） ---- */
static const TDGraveEvent CHALLENGE_GRAVE_EVENTS[] = {
	{ "Challenge_Level3_1", 9, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_1", 19, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_1", 29, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_1D", 9, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_1D", 19, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_1D", 29, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_2", 9, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_2", 19, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_2", 29, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_2D", 9, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_2D", 19, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level3_2D", 29, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level5_1", 9, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level5_1", 19, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level5_1", 29, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level5_2", 9, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level5_2", 19, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level5_2", 29, 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level7_2", 0, 4, 1, 9, 5, 6, 4, { "GraveStoneTarget", "GraveStoneTargetSun", "GraveStoneTargetCold", "GraveStoneTargetBomb" } },
	{ "Challenge_Level7_2", 3, 4, 1, 9, 5, 6, 4, { "GraveStoneTarget", "GraveStoneTargetSun", "GraveStoneTargetCold", "GraveStoneTargetBomb" } },
	{ "Challenge_Level7_2", 6, 4, 1, 9, 5, 8, 4, { "GraveStoneTarget", "GraveStoneTargetSun", "GraveStoneTargetCold", "GraveStoneTargetBomb" } },
	{ "Challenge_Level7_2", 8, 4, 1, 9, 5, 8, 4, { "GraveStoneTarget", "GraveStoneTargetSun", "GraveStoneTargetCold", "GraveStoneTargetBomb" } },
	{ "Challenge_Level7_2", 10, 4, 1, 9, 5, 8, 4, { "GraveStoneTarget", "GraveStoneTargetSun", "GraveStoneTargetCold", "GraveStoneTargetBomb" } },
	{ "Challenge_Level7_2", 12, 4, 1, 9, 5, 8, 4, { "GraveStoneTarget", "GraveStoneTargetSun", "GraveStoneTargetCold", "GraveStoneTargetBomb" } },
	{ "Challenge_Level7_2", 13, 4, 1, 9, 5, 8, 4, { "GraveStoneTarget", "GraveStoneTargetSun", "GraveStoneTargetCold", "GraveStoneTargetBomb" } },
	{ "Challenge_Level8_1", 20, 4, 3, 8, 4, 3, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0 } },
	{ "Challenge_Level8_3", 13, 6, 1, 9, 5, 4, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level8_3", 20, 6, 1, 9, 5, 4, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level8_3", 27, 6, 1, 9, 5, 4, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 6, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 7, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 8, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 9, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 10, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 11, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 12, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 13, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 14, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 15, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 16, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 17, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 18, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 19, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level11_3", 20, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level18_2", 6, 6, 1, 9, 5, 5, 3, { "GraveStoneTargetHealth", "GraveStoneTargetSkeleton", "GraveStoneTargetMagnet", 0 } },
	{ "Challenge_Level18_2", 13, 6, 1, 9, 5, 7, 3, { "GraveStoneTargetHealth", "GraveStoneTargetSkeleton", "GraveStoneTargetMagnet", 0 } },
	{ "Challenge_Level18_2", 20, 5, 1, 9, 5, 9, 3, { "GraveStoneTargetHealth", "GraveStoneTargetSkeleton", "GraveStoneTargetMagnet", 0 } },
	{ "Challenge_Level_Diamond1_4", 20, 3, 1, 9, 5, 5, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond3_6", 6, 5, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond3_6", 13, 5, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond5_4", 6, 5, 1, 9, 5, 3, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond5_4", 13, 5, 1, 9, 5, 3, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond5_6", 3, 5, 1, 11, 7, 7, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond5_6", 7, 5, 1, 11, 7, 7, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond5_6", 11, 5, 1, 11, 7, 7, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond5_6", 15, 5, 1, 11, 7, 7, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_3", 6, 6, 1, 9, 5, 2, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_3", 13, 6, 1, 9, 5, 2, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_3", 20, 6, 1, 9, 5, 2, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 0, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 1, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 2, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 3, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 4, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 5, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 6, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 7, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 8, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 9, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 10, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 11, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 12, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 13, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 14, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 15, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 16, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 17, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 18, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 19, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 20, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 21, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 22, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 23, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 24, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 25, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 26, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 27, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 28, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 29, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 30, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 31, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 32, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 33, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 34, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 35, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 36, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 37, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 38, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond6_4", 39, 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond8_6", 2, 4, 1, 7, 6, 2, 2, { "ZombieDuck", "ZombieDuckCone", 0, 0 } },
	{ "Challenge_Level_Diamond8_6", 3, 4, 1, 7, 6, 3, 2, { "ZombieDuck", "ZombieDuckCone", 0, 0 } },
	{ "Challenge_Level_Diamond8_6", 4, 4, 1, 7, 6, 3, 2, { "ZombieDuck", "ZombieDuckBucket", 0, 0 } },
	{ "Challenge_Level_Diamond8_6", 5, 4, 1, 7, 6, 5, 3, { "ZombieDuck", "ZombieDuckBucket", "ZombieDuckCone", 0 } },
	{ "Challenge_Level_Diamond8_6", 6, 4, 1, 7, 6, 6, 3, { "ZombieDuck", "ZombieDuckBucket", "ZombieDuckCone", 0 } },
	{ "Challenge_Level_Diamond8_6", 7, 4, 1, 7, 6, 6, 3, { "ZombieDuck", "ZombieDuckBucket", "ZombieDuckCone", 0 } },
	{ "Challenge_Level_Diamond8_6", 8, 4, 1, 7, 6, 7, 3, { "ZombieDuck", "ZombieDuckBucket", "ZombieDuckCone", 0 } },
	{ "Challenge_Level_Diamond8_6", 10, 4, 1, 7, 6, 9, 3, { "ZombieDuck", "ZombieDuckBucket", "ZombieDuckCone", 0 } },
	{ "Challenge_Level_Diamond8_6", 11, 4, 1, 7, 6, 12, 4, { "ZombieDuck", "ZombieDuckBucket", "ZombieDuckCone", "ZombieDuckHelmet" } },
	{ "Challenge_Level_Diamond10_3", 6, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 7, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 8, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 9, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 10, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 11, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 12, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 13, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 14, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 15, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 16, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 17, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 18, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 19, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond10_3", 20, 5, 1, 9, 5, 1, 2, { "RuneStonesLow", "RuneStones", 0, 0 } },
	{ "Challenge_Level_Diamond11_1", 6, 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_1", 13, 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 0, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 0, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 0, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 3, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 3, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 3, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 6, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 6, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 6, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 9, 6, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 9, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 9, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 11, 6, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 11, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 11, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 13, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 13, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 13, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 16, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 16, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 16, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 16, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetGargantuar", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 19, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 19, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 19, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 19, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetGargantuar", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 20, 6, 1, 9, 5, 2, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 20, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 20, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 20, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetGargantuar", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 24, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 24, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 24, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 24, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetGargantuar", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 25, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 25, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 25, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 25, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetGargantuar", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 27, 6, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 27, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 27, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetMagnet", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_3", 27, 6, 1, 9, 5, 1, 1, { "GraveStoneTargetGargantuar", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_4", 6, 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_4", 13, 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0 } },
	{ "Challenge_Level_Diamond11_4", 20, 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0 } },
	{ "Challenge_Level_Diamond12_3", 7, 6, 1, 9, 5, 3, 2, { "GraveStoneTargetMagnet", "GraveStoneTargetHealth", 0, 0 } },
	{ "Challenge_Level_Diamond12_3", 11, 6, 1, 9, 5, 4, 3, { "GraveStoneTargetMagnet", "GraveStoneTargetHealth", "GraveStoneTargetSun", 0 } },
	{ "Challenge_Level_Diamond12_3", 11, 6, 4, 9, 5, 2, 2, { "RuneStones", "RuneStonesD", 0, 0 } },
	{ "Challenge_Level_Diamond12_3", 14, 7, 1, 9, 3, 4, 3, { "GraveStoneTargetHealth", "GraveStoneTargetBomb", "GraveStoneTargetCold", 0 } },
	{ "Challenge_Level_Diamond12_3", 17, 7, 1, 9, 3, 4, 3, { "GraveStoneTargetHealth", "GraveStoneTargetBomb", "GraveStoneTargetCold", 0 } },
	{ "Challenge_Level_Diamond12_3", 19, 7, 1, 9, 3, 4, 3, { "GraveStoneTargetHealth", "GraveStoneTargetBomb", "GraveStoneTargetCold", 0 } },
	{ "Challenge_Level_Diamond12_6", 4, 7, 1, 9, 5, 5, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond12_6", 7, 7, 1, 9, 5, 5, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond12_6", 10, 7, 1, 9, 5, 5, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond12_6", 13, 7, 1, 9, 5, 5, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond12_6", 16, 7, 1, 9, 5, 5, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond12_6", 19, 7, 1, 9, 5, 5, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond12_6", 22, 7, 1, 9, 5, 5, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond12_6", 25, 7, 1, 9, 5, 5, 1, { "RuneStones", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_2", 6, 6, 1, 9, 5, 2, 2, { "GraveStoneTargetQX", "TimeBomb", 0, 0 } },
	{ "Challenge_Level_Diamond14_2", 13, 6, 1, 9, 5, 3, 2, { "GraveStoneTargetQX", "TimeBomb", 0, 0 } },
	{ "Challenge_Level_Diamond14_2", 20, 6, 1, 9, 5, 2, 1, { "GraveStoneTargetQX", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_2", 20, 6, 1, 9, 5, 2, 1, { "TimeBomb", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 6, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 7, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 8, 5, 1, 9, 5, 1, 1, { "GraveStoneTargetGhost", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 9, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 10, 5, 1, 9, 5, 1, 1, { "GraveStoneTargetGhost", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 11, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 12, 5, 1, 9, 5, 1, 1, { "GraveStoneTargetGhost", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 13, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 14, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 15, 5, 1, 9, 5, 1, 1, { "GraveStoneTargetGhost", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 16, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 17, 5, 1, 9, 5, 1, 1, { "GraveStoneTargetGhost", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 18, 5, 1, 9, 5, 1, 1, { "GraveStoneDefault", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 19, 5, 1, 9, 5, 1, 1, { "GraveStoneTargetGhost", 0, 0, 0 } },
	{ "Challenge_Level_Diamond14_5", 20, 5, 1, 9, 5, 1, 1, { "GraveStoneTargetGhost", 0, 0, 0 } },
};
#define CHALLENGE_GRAVE_EVENT_COUNT 203

#endif /* TD_CHALLENGE_LEVELS_H */
