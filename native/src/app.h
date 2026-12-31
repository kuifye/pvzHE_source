/* app.h —— 应用层：场景状态机 + 玩家进度
 * 场景之间只通过 App 结构体传参（低耦合）。
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "orig/td_level.h"

/* 原作默认 7 格，购买后最多 16 格。 */
#define APP_MAX_SEEDS 16
/* v384（用户）：戴夫商店普通卡槽可买到 11 格（原 10）。 */
#define APP_PLAYABLE_MAX_SEEDS 11
/* v384：原版卡槽（只收狭义原版植物，独立于普通卡槽）的格数上限。
 * 商店最多卖两份：第一份开出 1 格，第二份扩到 2 格。 */
#define APP_ORIG_SEEDS_MAX 2
/* v389（用户）：底座卡槽（只收花盆/莲叶/盛水陶盆家族）的格数上限。
 * 戴夫商店 3000 金币买断一份，开 1 格，不可再加购。 */
#define APP_BASE_SEEDS_MAX 1
/* 原版 4 页货架（orig/td_shop_original.h 的 SHOP_ORIG_ITEMS）已购次数数组长度：
 * 取值必须 >= SHOP_ORIG_COUNT，check_v195.py 会核对，免得加货时忘了改这里。 */
#define APP_SHOP_ORIG_MAX 40
/* v197：戴夫商店里 3 盆盆栽金盏花各记一个「最后购买日」。 */
#define APP_MARIGOLD_SLOTS 3
/* v221：杂交版 Packet 货架（第 9 页起的植物卡）的买断位数组长度。
 * 取值必须 >= shop_packet_count()（当前 29），超出部分只是留白。 */
#define APP_SHOP_PACKET_MAX 64
#define APP_SHOP_CUSTOM_MAX 64

/* ---- v92 模仿者卡编码 ----
 * picked[] 一直是「植物 type（1..TD_PLANT_COUNT）」，模仿者需要额外携带
 * 「被模仿的目标」，又不想给数组换结构（存档、卡组、选卡、战斗全在用 int），
 * 所以用高位当标记：低 14 位仍是 type，高位表示这是一张模仿卡。
 *
 *   picked[i] = PICK_IMITATER_FLAG | <target type>
 *
 * 这样所有既有的 int 比较/复制逻辑不用改，只有「渲染成灰色」「种下后变身」
 * 两类消费点需要先解标记。 */
#define PICK_IMITATER_FLAG 0x4000
#define PICK_TYPE(v)         ((v) & 0x3FFF)
#define PICK_IS_IMITATER(v)  (((v) & PICK_IMITATER_FLAG) != 0)
#define PICK_MAKE_IMITATER(t) (PICK_IMITATER_FLAG | ((t) & 0x3FFF))

/* ---- v129 魅惑僵尸卡（挑战关 Diamond1_5 / 11_5 / 12_4 / 2_6）----
 * 原作 PacketBank.Value 里 Override.Hypnoses=true 的 Zombie* 卡是玩家
 * 种下去的友军僵尸，不是植物。picked[] 仍用一个 int，另起一个高位：
 *   picked[i] = PICK_ZOMBIE_FLAG | TD_ZOMBIE_DEFS 下标
 * 低 14 位与 PICK_TYPE 兼容，所有 existing int 比较/复制照旧。 */
#define PICK_ZOMBIE_FLAG  0x8000
#define PICK_IS_ZOMBIE(v)  (((v) & PICK_ZOMBIE_FLAG) != 0)
#define PICK_ZOMBIE_TYPE(v) ((v) & 0x3FFF)
#define PICK_MAKE_ZOMBIE(t) (PICK_ZOMBIE_FLAG | ((t) & 0x3FFF))
/* Complete, named win records in the current progress schema. */
#define APP_MAX_COMPLETED_LEVELS 512
#define APP_LEVEL_NAME_SIZE 32
/* v286：一关最多发几张植物卡。奖励页按顺序一页一张展示，
 * 场上掉落卡与奖励页卡堆也按这个上限取前几张。
 * 目前真实数据最多 2 张（2-3 / 3-8 / 3-10），留到 6 是余量。 */
#define APP_MAX_AWARD_PLANTS 6

enum {
	SCENE_MENU = 0,
	SCENE_SELECT,
	SCENE_PICK,
	SCENE_BATTLE,
	SCENE_GALLERY,
    SCENE_SHOP,
    SCENE_ZEN,
    SCENE_MODES,
    SCENE_PROFILES,
    SCENE_AWARD,
    SCENE_ALMANAC,
	SCENE_BEGHOULED,   /* v159 宝石迷阵（原版 Beghouled / Beghouled Twist） */
    SCENE_ACHIEVEMENTS,
    SCENE_OPTIONS,
    SCENE_HELP,
	SCENE_COUNT
};

typedef struct {
	int scene;

	/* 选关 */
	int level_index;      /* 当前选中/进入的关卡下标 */
	int max_unlocked;     /* 已解锁到第几关（含） */
    int completed_count, adventure_clear_count;
    char completed_levels[APP_MAX_COMPLETED_LEVELS][APP_LEVEL_NAME_SIZE];
    int seed_slot_capacity; /* 存档中的已解锁槽位数，默认 7、最多 16 */
    int64_t coins;          /* 独立于关卡阳光的持久金币 */
    /* v201：巧克力库存（禅境花园用掉一个少一个）。获取途径目前是战斗掉落；
     * 库存随当前用户进度保存。 */
    int chocolate;
    uint32_t shop_features; /* 已购买的商店能力 */
    int rake_stock[2]; /* 普通 / 阳光叉剩余数量 */
    /* 原版戴夫商店 4 页货架的已购次数，下标 = SHOP_ORIG_ITEMS[] 下标。
     * 紫卡的持有状态也在这里（kind==SHOP_ORIG_PLANT），见 app_plant_shop_owned()。 */
    int shop_orig_owned[APP_SHOP_ORIG_MAX];
    /* v197：3 盆盆栽金盏花各自「最后一次购买的日期」（天 = 1/86400 秒，0 = 没买过）。
     * 原版 IsItemSoldOut 对盆栽花有两条：温室满了、或当天已经买过。 */
    int shop_marigold_day[APP_MARIGOLD_SLOTS];
    /* v221：杂交版 Packet 货架的买断位，下标 = Packet 货位在 SHOP_STAGES 里的
     * 出现顺序，1 = 已买。只有 kind=="Packet" 的植物卡走这里；
     * kind=="Custom"（植物换装 / 皮肤）不在这条线上。 */
    unsigned char shop_packet_owned[APP_SHOP_PACKET_MAX];
    unsigned char shop_custom_owned[APP_SHOP_CUSTOM_MAX];

	/* 选卡 */
	int picked[APP_MAX_SEEDS];   /* 选中的植物 type（1..TD_PLANT_COUNT） */
	int picked_count;
	/* v384：原版卡槽里的卡（只放狭义原版植物）。战斗时拼在普通卡槽后面
	 * 一起进卡组，选卡界面则显示在普通卡槽右侧的独立一条。 */
	int orig_picked[APP_ORIG_SEEDS_MAX];
	int orig_picked_count;
	/* v389：底座卡槽里的卡（只放花盆/莲叶/盛水陶盆家族）。战斗时继续
	 * 拼在最后；选卡界面显示在原版卡槽右侧的又一条。 */
	int base_picked[APP_BASE_SEEDS_MAX];
	int base_picked_count;
    char previous_cards[APP_MAX_SEEDS][64];
    int previous_count;
    char card_groups[3][APP_MAX_SEEDS][64];
    int card_group_count[3];

	/* 战斗结果回传 */
	int last_result;      /* 0=未打完 1=胜 -1=负 */
    /* v286：一关可以发多张植物卡（奖励表同一关登记多条）。
     * award_plants[] 是本关全部奖励，award_plant 恒等于 award_plants[0]
     * —— 老代码只认单个字符串，保持原语义不变。 */
    char award_plant[64];
    char award_plants[APP_MAX_AWARD_PLANTS][64];
    int  award_plant_count;
} App;

extern App app;

void app_init(void);
void app_reload_profile(void);
void app_goto(int scene);
/* v276：戴夫商店「返回」—— 回到进入商店前的那个界面（通配，不是固定主菜单）。
 * 来源由 app_goto() 在切进 SCENE_SHOP 时记录；来源为 SCENE_PICK 时只切场景、
 * 不重跑 battle_start()+pick_enter()，已选卡组不丢。 */
void app_shop_back(void);
void app_update(float dt);
void app_draw(void);

/* 关卡表访问 */
const TowerDefenseLevelConfig *app_level(void);
const TowerDefenseLevelConfig *app_level_at(int i);
int app_level_thumbnail_index(int i);
int app_level_count(void);

/* ---- 小游戏关卡 override（v122）----
 * 小游戏关卡（td_minigame_levels.h）不在 TD_LEVEL_TABLE 里，用一层指针覆盖
 * app_level() 的返回值；进冒险选关（SCENE_SELECT）时自动清空。
 * index 是小游戏关卡表下标（0 = 植物僵尸 1，共 58 关）。成功返回 1。 */
int app_enter_minigame(int index);
int app_enter_challenge(int index);
/* 挑战关是否可进入（v168）：系列第一关恒解锁，其余需同系列上一关已通关。
 * cheat_all_levels()（调试「打开全部关卡」）会绕过本判定，强行可进。 */
int challenge_unlocked(int index);
/* 小游戏是否可进入（v168 扩展）：同 challenge_unlocked，系列第一关恒解锁，
 * 其余需同系列上一关已通关。cheat_all_levels() 会绕过本判定。 */
int minigame_unlocked(int index);
/* 砸罐子（解密页）是否可进入：整条砸罐子为一个系列，第一关解锁、逐关解锁；
 * unsupported 关（幸运罐子）恒不可进。cheat_all_levels() 会绕过本判定。 */
int vase_unlocked(int index);
/* 生存关是否可进入（v173）：顺序解锁，index 0 恒解锁，其余需上一关通关。
 * cheat_all_levels() 会绕过本判定，强行可进。 */
int survival_unlocked(int index);
/* v173：模式页隐藏未解锁关卡的支持。
 * mode_tab_real_count  返回该页签真实（已实现）关卡数；
 * mode_level_locked    该关是否应隐藏（未解锁 / 未实现占位）；cheat 时恒 0；
 * mode_tab_visible_count / mode_tab_visible_index  在「仅可见（已解锁）关卡」
 * 空间里做计数与「可见槽位 -> 真实下标」映射，供 scene_modes.c 翻页与绘制。 */
int mode_tab_real_count(int tab);
int app_mode_level_available(int tab,int index);
int app_level_required_slots(const char *level);
int app_plant_obtainable(const char *name);
int mode_level_locked(int tab, int index);
int mode_tab_visible_count(int tab);
int mode_tab_visible_index(int tab, int slot);
/* ---- 破罐者（原版 PVZ 一代 9 关 + 无尽） ----
 * v287：第 10 关 Vase_Orig10 =「破罐者·无尽」(GAMEMODE_SCARY_POTTER_ENDLESS)。
 * v286：数据表 td_vase_levels.h 由原版逆向 Challenge.cpp::ScaryPotterPopulate()
 * 生成 10 关（Vase_Orig1..10），不再是杂交版 40 关。这些关没有选卡
 * （原版卡片只从罐子里出），所以进入时直接跳战斗场景。
 * index 是 VASE_LEVEL_CONFIGS 下标（0 = 破罐者 1）。成功返回 1。 */
int app_enter_vase(int index);
/* ---- v274 解谜页第 2 组「我是僵尸」(IZM) 原版 9 关 + 无尽 -------------
 * 真实下标从 VASE_LEVEL_COUNT 起顺延到 VASE_LEVEL_COUNT+IZM_LEVEL_COUNT-1；
 * 通关记录键是 IZM_LEVELS[].level（"IZM_LevelN"），与
 * app_mark_level_completed(app_level()->name) 写入的键一致。
 * 卡组是关卡预设的僵尸卡（不进选卡界面），进入时直接跳战斗。 */
int app_enter_izm(int index);
int izm_unlocked(int index);
int app_level_is_izm(void);
/* 小游戏关卡的内部关卡名（如 MiniGames_Level1_1），作为通关记录键；
 * 模式界面「小游戏」页用它查 app_level_completed。 */
const char *app_minigame_name(int index);
/* 当前关卡是否来自 CHALLENGE_LEVELS（奖励页据此返回挑战页签） */
int app_level_is_challenge(void);
int app_level_is_minigame(void);
/* Effective waves and initial placements, across every campaign/mode. */
int app_level_has_boss(const TowerDefenseLevelConfig *level);
/* 当前关卡是否来自 VASE_LEVEL_CONFIGS（砸罐子关：不选卡、自带罐子） */
int app_level_is_vase(void);
/* ---- v166 生存模式（数据驱动重建）---- */
int app_enter_survival(int index);
int app_level_is_survival(void);
/* v194 生存模式断点续玩：模式页查有没有可续的存档（wave/loop 可为 NULL），
 * 以及从存档直接恢复战斗。返回值同 app_enter_survival。 */
int app_survival_has_checkpoint(int index, int *wave, int *loop);
int app_resume_survival(int index);
struct SurvivalLevel;
void battle_survival_begin(const struct SurvivalLevel *sl);
TowerDefenseLevelConfig *battle_survival_level(void);
int battle_survival_active_for(const TowerDefenseLevelConfig *lv);
int battle_survival_first_clear(void);
/* v287 破罐者·无尽：清掉第一轮即算这一关通关（之后继续循环，没有终局）。 */
int battle_vase_take_first_clear(void);
/* v274 我是僵尸·无尽：清掉第一轮即算这一关通关（之后继续循环，没有终局）。 */
int battle_izm_take_first_clear(void);
int battle_survival_round_end(void);   /* v189 一轮攻势清空 -> 回选卡 */
void battle_survival_resume(void);     /* v189 选卡确认 -> 继续下一轮 */
void battle_survival_on_start(void);
void battle_survival_reset(void);
int app_seed_capacity(void);
/* v384：原版卡槽已购份数（0..2）。0 份时选卡界面不出现原版卡槽。
 * 第 1 份给 1 格，第 2 份扩到 2 格——可用格数就等于已购份数。 */
int app_orig_slot_capacity(void);
/* v389：底座卡槽已购份数（0..1）。0 份时选卡界面不出现底座卡槽。
 * 3000 金币买断一份，开 1 格。 */
int app_base_slot_capacity(void);
/* 普通卡槽（picked[]）+ 原版卡槽（orig_picked[]）+ 底座卡槽
 * （base_picked[]）合并成战斗用卡组，返回总数（<= APP_MAX_SEEDS）。 */
int app_pick_all(int *out);
int app_purchase_next_slot(void);
int app_purchase_shop_feature(int item);
int app_purchase_rake(int item);
/* ---- 原版 4 页货架（戴夫商店后半段，page 为「原版第几页 - 1」） ----
 * 卡槽升级复用 app_purchase_next_slot() 的阶梯；耙子记在 rake_stock[0]
 * （战场起手就插一根，见 app.c 的 battle 起手段）；其余走 shop_orig_owned[]。 */
int app_shop_orig_owned(int page,int slot);       /* 已购数量（耙子 = 库存） */
int app_shop_orig_sold_out(int page,int slot);    /* 1 = 售罄 */
int app_zen_garden_full(void);                     /* 1 = 温室没有空盆了 */
int app_zen_unlocked(void);                        /* 1 = 禅境已解锁（现恒为 1） */
int app_zen_loot_ok(void);                         /* 1 = 战斗里可以掉禅境礼盒 */
int app_shop_orig_cost_now(int page,int slot);    /* 当前售价（卡槽走阶梯） */
int app_purchase_shop_orig(int page,int slot);
/* 紫卡是否已从戴夫那儿买过（app_plant_unlocked 的唯一放行口）。 */
int app_plant_shop_owned(const char *name);
/* v221：杂交版 Packet 货架（买断制植物卡）。下标口径同商店货位，见 shop_rules.h。 */
int app_shop_packet_owned(int index);
int app_plant_packet_owned(const char *name);
int app_plant_collection_complete(void);
int app_purchase_shop_packet(int index);
/* 植物 saveName -> 中文名；查不到返回 ""。商店 / 奖励页显示用，
 * 免得每个场景各拷一份 TD_PLANTS。 */
const char *app_plant_cn(const char *saveName);
/* 按货架 ID 查已购次数：禅境花园拿它判蘑菇园 / 水族园 / 园艺手套有没有买。 */
int app_shop_orig_owned_key(const char *key);
/* v304：战斗内直接发放原版商店消耗品（宝石炸弹掉树肥）。
 * 只加分发口，不走扣金币路径；上限沿用货架的 max_owned（TreeFood = 10）。
 * 返回实际增加的数量（0 = 已达上限 / 没有这件货）。
 * 不在这里主动写盘 —— 战斗中写盘会卡帧；持有数跟着下一次
 * app_save_progress()（通关 / 回主菜单）一起落盘。 */
int app_shop_orig_grant(const char *key,int count);
/* Based on original starting unlocks and individually completed level rewards. */
int app_plant_unlocked(const char *name);
/* v236：变身茄子（模仿者）的唯一放行判定 —— 只看戴夫商店的购买记录。
 * 没买下时选卡界面不给灰卡、卡组里的旧模仿卡会被清掉、战场也不收这张卡。 */
int app_imitater_owned(void);
/* v217：图鉴 / 选卡共用的排序口径。rank 越小越早获得。
 * 末段分两级：APP_PLANT_RANK_LAST 是「有卡但没登记获取途径」的植物
 * （debug 全植物 / 卡池里有但解锁表没登记），APP_PLANT_RANK_PURPLE
 * 比它更大 —— 紫卡（戴夫商店 9 张升级植物）要压在所有这些之后，
 * 真正排到最末位，见用户「优先放普通卡，紫卡往末位排」。 */
#define APP_PLANT_RANK_LAST   0x3ffffffe
#define APP_PLANT_RANK_PURPLE 0x3fffffff
int app_plant_unlock_rank(const char *name);
int app_level_completed(const char *name);
/* 第三章商店介绍结束后开放商店。 */
int app_shop_unlocked(void);
const char *app_level_reward_plant(const char *level);
/* v286：一关的全部奖励（按奖励表登记顺序，已去重）。
 * out 里存的是静态字符串指针，调用方不要改；返回条数。
 * 关卡未通关 / 无奖励返回 0。app_level_reward_plant() 等价于 out[0]。 */
int app_level_reward_plants(const char *level, const char **out, int max);
/* ---- v201 银 / 金向日葵奖章（主菜单成就台）---------------------------
 * 原版 PVZ 口径：银 = 通关冒险模式（这里取主线最后一关 Level10_20）；
 * 金 = 银 + 全部「未隐藏、可正确进入」的小游戏 / 解谜 / 生存 / 挑战通关。
 * 无尽生存没有终点，battle_wave.c 在首轮 20 波清空时会写一次通关记录
 * （app.c 的 battle_survival_first_clear 分支），所以两套条件都能由
 * app_level_completed() 推导，通过当前存档的明确通关记录判定。
 * app_mode_level_key() 是模式页通关记录键的唯一真源，NULL = 占位 /
 * 不可正确进入（不计入金奖章要求）。 */
const char *app_mode_level_key(int tab, int index);
int app_silver_sunflower(void);
int app_gold_sunflower(void);
/* 金奖章的模式关卡通关进度；done/total 可传 NULL。返回是否全部完成。 */
int app_sunflower_progress(int *done, int *total);
/* v226：铲子改成 1-4 通关奖励（原作 1-4 才给铲子），在此之前战斗里
 * 既不画铲子按钮也不吃点击。通关记录用于判定是否已持有。 */
int app_shovel_unlocked(void);
int app_mark_level_completed(const char *name);
/* v166：打通当前关后进入下一关（奖励页「下一关」与钱袋跳过奖励页共用）。 */
void app_goto_next_level(void);

/* 章节分组访问（章节目录由 tools/gen_levels.py 生成，只有 app.c 持有） */
int app_chapter_count(void);
int app_chapter_no(int ci);      /* 第 ci 个章节的章号（1..10） */
int app_chapter_first(int ci);   /* 该章第一关在总表里的下标 */
int app_chapter_len(int ci);     /* 该章关卡数 */

/* v156b：战斗层丢怪计数（平台层日志读取，只读接口）。
 * battle_zombies_spawn 找不到空槽时不再静默丢怪：累计值写进
 * main.c 周期日志的 spawn_drops，100/200/300 档压力测试可直接
 * 判断 ZOMBIE_COUNT 是否够用。计数器定义在 battle.c。 */
unsigned battle_spawn_drops(void);
/* v157：战斗内当前存活的敌方僵尸数（HUD / 波次判定用的是同一字段，
 * 不包括魅惑友军）。100/200/300 档测试的参照系：没有它，
 * spawn_drops 与帧时间都无法说明「这一档到底灌了多少只」。 */
int battle_alive_zombies(void);

/* 进度存档（ux0:data/PVZH/progress.dat） */
int app_save_progress(void);
/* Refuse account mutation while an earlier progress write is pending. */
int app_flush_pending_progress(void);
void app_load_progress(void);
void app_remember_cards(void);
void app_restore_cards(void);
void app_read_card_groups(void);
void app_save_card_group(int group);
void app_load_card_group(int group);

#endif
