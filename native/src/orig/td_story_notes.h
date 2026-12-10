/* v200：原作「实验记录纸条」按章节的剧情顺序表（只读数据，header-only）。
 *
 * 原作链路（pck 反编译 / 配置核对）：
 *   Asset/Config/Level/TowerDefense/ChapterN/LevelN_9.json
 *       "Reward": { "RewardType": "Collectable", "RewardFirst": "ChapterNPaper" }
 *   Asset/Config/Collectable/CollectableResource.json
 *       ChapterNPaper -> uid -> ChapterNPaper.tres (saveKey = ChapterNPaper)
 *   Asset/Config/Collectable/Config/Paper/AwardChapterNPaper.tres
 *       background = ExperimentalLogBackground.jpg   （结算页整屏背景）
 *       image      = ExperimentalLogNoteNN.png        （中央那张纸条大图）
 *       texture    = ZombieNoteSmall.png              （场上掉落的小纸条）
 *   AwardSettlement.cs::InitCollectable() 遇到 AwardSettlementConfig 时
 *       隐藏普通卡片框 / 标题 / 描述，铺 background，中央显示 image，
 *       两个按钮下移到 y=520；TowerDefenseAwardCollectable.Pressed() 里
 *       小纸条先放大 2 倍 + 淡出，再切到 AwardSettlement 场景。
 *
 * 「符合故事演出」= 章节顺序不能乱：实验记录编号 021→045→053→062→
 * 068→069→082→094→099，讲基因改良试剂 → 气体泄漏 → 大爆炸 → 变异
 * → 与植物结合 → 合作与赌博 → 最后一张是僵尸伪装成「魔法学院校长」
 * 发来的录取通知书（连落款都特意写「不是僵尸」）。第 5 张 068 下半幅
 * 本来就是烧焦遮罩（紧接着 069 写「那场爆炸造成了巨大损失」），不是贴图坏了。
 * ExperimentalLogNote06_2.png 在 pck 里没有任何配置引用，是废弃变体，不接。
 *
 * 结算页按原作只显示纯图（不额外画标题文字）；log_no / caption 供文档、
 * 调试和将来实现「纸条册」回看用，别拿去覆盖原作画面。 */
#ifndef TD_STORY_NOTES_H
#define TD_STORY_NOTES_H

#define STORY_NOTE_COUNT 10
/* 相对路径：animation_data_path() 先查 ux0:data/PVZH/<dir>，再回退
 * app0:<dir>（主 VPK 里由 CMake 的 STORY_NOTE_ARGS 打进同一路径）。 */
#define STORY_NOTE_DIR   "assets/game/effects/notes/"
#define STORY_NOTE_BG    "ExperimentalLogBackground.png"  /* 1080x600 */
#define STORY_NOTE_SMALL "ZombieNoteSmall.png"            /* 78x52    */

typedef struct {
    const char *level;    /* 首次通关发奖的关卡名 */
    const char *reward;   /* app.award_plant 的道具标记，'@' 前缀 */
    const char *image;    /* 该章的纸条大图，654x427 */
    const char *log_no;   /* 图上印的实验记录编号，末张为空 */
    const char *caption;  /* 一句话剧情摘要（不参与绘制） */
} StoryNote;

static const StoryNote STORY_NOTES[STORY_NOTE_COUNT] = {
    {"Level1_9",  "@PAPER1",  "ExperimentalLogNote01.png", "021", "第 XI 代基因改良试剂让僵尸学会使用工具与装备"},
    {"Level2_9",  "@PAPER2",  "ExperimentalLogNote02.png", "045", "第一套毒气投放装置将造成一次大规模进化"},
    {"Level3_9",  "@PAPER3",  "ExperimentalLogNote03.png", "053", "僵尸智能与社会性大幅提升，开始自主探索"},
    {"Level4_10", "@PAPER4",  "ExperimentalLogNote04.png", "062", "改良气体性质偏移，尚未发现对僵尸的异常影响"},
    {"Level5_9",  "@PAPER5",  "ExperimentalLogNote05.png", "068", "07:47 气体投放设施出现异常（记录下半幅被烧焦）"},
    {"Level6_9",  "@PAPER6",  "ExperimentalLogNote06.png", "069", "那场爆炸造成巨大损失，失控气体随大气飘散"},
    {"Level6_15", "@PAPER7",  "ExperimentalLogNote07.png", "082", "第 XII 代试剂能让植物基因与僵尸性状组合"},
    {"Level8_11", "@PAPER8",  "ExperimentalLogNote08.png", "094", "接触过气体的人类开始出现精神与思维层面的异常"},
    {"Level9_9",  "@PAPER9",  "ExperimentalLogNote09.png", "099", "博士决定与植物合作，这是一场赌博，我同意了"},
    {"Level10_9", "@PAPER10", "ExperimentalLogNote10.png", "",    "「魔法学院」录取通知书，落款：校长（不是僵尸）"},
};

#endif /* TD_STORY_NOTES_H */
