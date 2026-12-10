/* 自动生成，勿手改 —— tools/gen_portal_levels.py 从 pck 关卡 json 提取。
 * 原作：TowerDefenseBattleFeaturePortal.PortalCreate(shape,posRange,changeTime)
 *       TowerDefenseLevelEventCreateProtal / ChangeProtalPos。
 * 本表独立于 td_wave_events.h：后者只收 Wave[i].Event，漏掉了 EventStart/Ready。
 * wave = -1 表示开局（battle_start 里一次性创建）；>=0 表示该波发波时创建。
 * shape: 0=Circle 1=Square 2=Rhombus；矩形为 1-based (x0,y0)-(x1,y1)。 */
#ifndef TD_PORTAL_LEVELS_H
#define TD_PORTAL_LEVELS_H

typedef struct {
    const char *level;
    short wave;
    unsigned char shape;
    short x0, y0, x1, y1;
    float change_time;
} TDPortalSpawn;

typedef struct { const char *level; short wave; } TDPortalChange;

static const TDPortalSpawn TD_PORTAL_SPAWNS[] = {
    { "Challenge_Level12_3", -1, 2, 5, 1, 10, 7, 80.00f },
    { "Challenge_Level12_3", -1, 1, 5, 1, 10, 7, 80.00f },
    { "Challenge_Level_Diamond2_5", -1, 1, 3, 1, 9, 5, 30.00f },
    { "Challenge_Level_Diamond2_5", -1, 0, 3, 1, 9, 5, 30.00f },
    { "Challenge_Level_Diamond3_4", -1, 0, 6, 1, 9, 5, 20.00f },
    { "Challenge_Level_Diamond3_4", -1, 1, 6, 1, 9, 5, 20.00f },
    { "Level2_15", -1, 0, 3, 1, 9, 5, 0.00f },
    { "Level2_15", -1, 1, 3, 1, 9, 5, 0.00f },
    { "Level9_5", 6, 1, 5, 1, 8, 5, 12.00f },
    { "MiniGames_Level10_1", -1, 0, 5, 1, 9, 5, 90.00f },
    { "MiniGames_Level10_1", -1, 1, 5, 1, 9, 5, 90.00f },
    { "MiniGames_Level10_2", -1, 1, 3, 1, 9, 6, 60.00f },
    { "MiniGames_Level10_2", -1, 0, 3, 1, 9, 6, 60.00f },
    { "MiniGames_Level10_3", -1, 0, 3, 1, 9, 7, 90.00f },
    { "MiniGames_Level10_3", -1, 1, 3, 1, 9, 7, 90.00f },
    { "MiniGames_Level10_3", -1, 2, 3, 1, 9, 7, 90.00f },
    { "PorTallnut", 2, 0, 3, 1, 9, 5, 30.00f },
    { "PorTallnut", 2, 1, 3, 1, 9, 5, 30.00f },
    { "Survival_Level_Entertainment7_1", -1, 1, 5, 1, 8, 5, 90.00f },
    { "Survival_Level_Entertainment7_2", -1, 0, 4, 1, 9, 7, 90.00f },
    { "Survival_Level_Entertainment7_2", -1, 1, 4, 1, 9, 7, 90.00f },
    { "Survival_Level_Entertainment7_3", -1, 0, 4, 1, 9, 7, 90.00f },
    { "Survival_Level_Entertainment7_3", -1, 1, 4, 1, 9, 7, 90.00f },
    { "Survival_Level_Entertainment7_3", -1, 2, 4, 1, 9, 7, 90.00f },
    { "TryLevel_PorTallnut", 2, 0, 3, 1, 9, 5, 30.00f },
    { "TryLevel_PorTallnut", 2, 1, 3, 1, 9, 5, 30.00f },
};
#define TD_PORTAL_SPAWN_COUNT ((int)(sizeof(TD_PORTAL_SPAWNS)/sizeof(TD_PORTAL_SPAWNS[0])))

static const TDPortalChange TD_PORTAL_CHANGES[] = {
    { "Challenge_Level_Diamond2_5", 3 },
    { "Challenge_Level_Diamond2_5", 7 },
    { "Challenge_Level_Diamond2_5", 11 },
    { "Challenge_Level_Diamond2_5", 15 },
    { "Level2_15", 4 },
    { "Level2_15", 9 },
    { "Level2_15", 14 },
    { "Level2_15", 19 },
    { "Level2_15", 24 },
    { "Level2_15", 29 },
};
#define TD_PORTAL_CHANGE_COUNT ((int)(sizeof(TD_PORTAL_CHANGES)/sizeof(TD_PORTAL_CHANGES[0])))

#endif /* TD_PORTAL_LEVELS_H */
