/* bgm_tracks.h —— 关卡 BGM 逻辑键 -> 曲目名映射表
 *
 * 本文件由 tools/gen_bgm_tracks.py 从 assets-src/audio/bgm_map.json 生成，
 * 数据源头是 pck 内的 Asset/Config/BGM/Config/TowerDefense*.tres，请勿手改。
 *
 * entry  选卡/开局    flag1  战斗主曲    drums  分层鼓(可空)    win  胜利乐
 */
#ifndef BGM_TRACKS_H
#define BGM_TRACKS_H

typedef struct {
	const char *key;      /* TD_LEVEL_TABLE.bgm 的取值 */
	const char *entry;
	const char *battle;
	const char *win;
	const char *drums;
} BgmLevelTrack;

static const BgmLevelTrack BGM_LEVEL_TRACKS[] = {
    { "Backyard",      "ChooseYourSeeds", "WateryGraves",    "Win",   NULL },
    { "BackyardNight", "ChooseYourSeeds", "RigorMormist",    "Win",   NULL },
    { "BrainiacManiac", "ChooseYourSeeds", "BrainiacManiac",  "Win",   NULL },
    { "Cerebraw",      "ChooseYourSeeds", "Cerebraw",        "Win",   NULL },
    { "FireMode",      "ChooseYourSeeds", "FireModeBGM",     "Win",   NULL },
    { "Frontlawn",     "ChooseYourSeeds", "Grasswalk",       "Win",   "GrasswalkDrums" },
    { "FrontlawnNight", "ChooseYourSeeds", "Moongrains",      "Win",   NULL },
    { "Loonboon",      "ChooseYourSeeds", "Loonboon",        "Win",   NULL },
    { "PvzheMain",     "ChooseYourSeeds", "PvzheMain",       "Win",   NULL },
    { "Roof",          "ChooseYourSeeds", "GrazeTheRoof",    "Win",   NULL },
    { "RoofNight",     "ChooseYourSeeds", "Zombotany",       "Win",   NULL },
    { "UltimateBattle", "ChooseYourSeeds", "UltimateBattle",  "Win",   NULL },
};
#define BGM_LEVEL_TRACK_COUNT ((int)(sizeof(BGM_LEVEL_TRACKS) / sizeof(BGM_LEVEL_TRACKS[0])))

#endif /* BGM_TRACKS_H */
