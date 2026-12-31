#include "battle_perf.h"
#include "zombie_sprite.h"
#include "plant_sprite.h"
#include "png_sprite_cache.h"
#include "mode_ui.h"
/* app.c —— 应用层：场景状态机 + 进度存档
 *
 * 场景之间不直接调用，全部经由 app_goto()；数据通过 App 结构体传递。
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <malloc.h>

#include "app.h"
#include "profile.h"
#include "save_record.h"
#include "audio_settings.h"
#include "achievements.h"
#include "almanac_progress.h"
#include "scene.h"
#include "battle.h"
#include "battle_night_rules.h"
#include "boss_meter.h"
#include "battle_level_override.h"
#include "orig/td_preplant.h"
#include "battle_checkpoint.h"  /* v194：生存模式断点续玩（战斗世界快照） */
#include "battle_map.h"   /* v132：切场景时清 MapChange 覆盖 */
#include "battle_render_assets.h"
#include "battle_entry_preview.h"
#include "dave_sprite.h"
#include "battle_tutorial.h"
#include "texture_retire.h"
#include "battle_render_background.h"
#include "battle_render.h" /* v141：战斗内 HUD 钩子（钱袋层次） */
#include "debug_cheat.h"
#include "input.h"
#include "render.h"
#include "coin_hud.h"     /* v118 金币收集系统：钱袋 HUD */
#include "coin_art.h"     /* v133 钱币原作动画的全局时钟 */
#include "orig/td_levels_data.h"
#include "orig/td_level_order.h"   /* v238：主线顺序表（唯一手改顺序源） */
#include "orig/td_minigame_levels.h"   /* 小游戏页 58 关数据表（pck 生成） */
#include "gameplay/beghouled.h"        /* v159 宝石迷阵（原版玩法，独立场景） */
#include "orig/td_challenge_levels.h"
#include "gameplay/challenge_balance.h"  /* v245：挑战卡池补底座植物 */
#include "orig/td_vase_levels.h"        /* v165 砸罐子 40 关 */
#include "orig/td_izm_levels.h"         /* v193 解谜页「我是僵尸」40 关 */
#include "orig/td_survival_levels.h"    /* v166 生存模式 60 关（数据驱动重建） */
#include "orig/td_mode_levels.h"        /* v201 MODE_TAB_COUNT（模式页签数） */
#include "orig/td_plant.h"
#include "orig/td_plant_unlocks.h"
typedef struct {const char *level,*method;const char *const *cards;int count;} LevelSeedBankMeta;
#include "orig/td_level_seedbank.h"
#include "challenge_wave.h"
#include "orig/td_challenge_special.h"
#include "orig/td_zombie.h"
#include "rain_rules.h"
#include "conveyor_rules.h"
#include "plant_sources.h"   /* v317：植物获取途径登记（与种子雨/传送带卡池过滤共用） */
/* v384：选卡两槽（普通/原版）与存档恢复共用的卡组整理辅助。 */
static int app_card_add_type(int type);
static void app_cards_reset(void);
#include "shop_rules.h"
#include "zen_garden.h"
#include "audio/audio.h"
#include "audio/audio_sfx.h"

App app;
extern void pvz_log_scene_transition(int scene, int completed);


/* 当前关卡指针（供 battle / 界面共用） */
/* 小游戏关卡覆盖：NULL = 正常走 TD_LEVEL_TABLE[level_index]。
 * 小游戏关卡（td_minigame_levels.h）不在总表里，靠这层指针接管。 */
static const TowerDefenseLevelConfig *s_level_override;

/* v189：生存模式「续战选卡」进行中。置位期间 SCENE_PICK 不得调用
 * battle_start()（它会 memset 整个 Game 世界，把上一轮的阵形清光），
 * 且选卡界面按返回应当回到生存页签而不是掉进冒险选关。 */
static int s_survival_resume;

/* A failed checkpoint operation must not be acknowledged by a scene change.
 * Hold the battle state and retry the SAME event without advancing gameplay,
 * paying out rewards again or calling battle_update() repeatedly. */
static int s_checkpoint_retry_active;
static int s_checkpoint_retry_event;
static float s_checkpoint_retry_t;
/* Never hand a pending retry to a newly selected profile or a new scene. */
static void app_checkpoint_reset_pending(void) {
    s_checkpoint_retry_active = 0;
    s_checkpoint_retry_event = 0;
    s_checkpoint_retry_t = 0.0f;
}
static void app_checkpoint_defer(int event) {
    s_checkpoint_retry_active = 1;
    s_checkpoint_retry_event = event;
    s_checkpoint_retry_t = 0.0f;
}

/* v194：从存档直接回战场时，SCENE_BATTLE 分支必须整段跳过 —— 快照里已经
 * 带着完整卡组、卡片冷却、耙子状态，若照常 battle_set_seeds(app.picked)+
 * app_apply_rake()，会用空卡组覆盖阵形并白扣一次耙子。 */
static int s_skip_seed_setup;

/* v276：戴夫商店「返回」的通配回退目标 —— 进入商店之前的那个场景。
 * 由 app_goto() 在真正切进 SCENE_SHOP 时记下，app_shop_back() 消费。
 * 之所以要「软返回」开关：app_goto(SCENE_PICK) 会重跑 battle_start() +
 * pick_enter()，把玩家在选卡界面已勾好的卡清空、入场动画重播一遍；从商店
 * 回来只应该把 app.scene 切回去，让选卡界面的内存状态原样接着用。 */
static int s_shop_return_scene = SCENE_MENU;
static int s_goto_skip_enter;

/* v141：钱袋 HUD 的余额口径与场景开关（实现在 app_update 之前，这里先声明
 * 是因为 app_init 要注册战斗内 HUD 钩子）。 */
static int64_t app_coin_balance(void);

const TowerDefenseLevelConfig *app_level(void) {
	if (s_level_override) return s_level_override;
	/* v238：app.level_index 现在是 TD_MAIN_ORDER 的下标，内容库下标解析
	 * 统一走 app_level_at()，别再直接索引 TD_LEVEL_TABLE。 */
	return app_level_at(app.level_index);
}

int app_level_has_boss(const TowerDefenseLevelConfig *level){
 if(!level)return 0;
 const TowerDefenseLevelWaveManagerConfig *wm=level_wave_manager(level);
 if(wm && wm->wave)for(int i=0;i<wm->waveCount;i++){
  const TowerDefenseLevelWaveConfig *wave=&wm->wave[i];
  if(wave->spawn)for(int j=0;j<wave->spawnCount;j++)
   if(wave->spawn[j].num>0 && boss_meter_is_boss(wave->spawn[j].zombie))return 1;
 }
 if(level->name){
  for(int i=0;i<TD_PREPLANT_COUNT;i++)
   if(!strcmp(TD_PREPLANTS[i].level,level->name) && boss_meter_is_boss(TD_PREPLANTS[i].plant))return 1;
  for(int i=0;i<MINIGAME_PREPLANT_COUNT;i++)
   if(!strcmp(MINIGAME_PREPLANTS[i].level,level->name) && boss_meter_is_boss(MINIGAME_PREPLANTS[i].plant))return 1;
 }
 return 0;
}

int app_level_is_minigame(void) {
 if(battle_perf_active())return 0;
	/* v166：生存模式走独立多段式调度，不再是「小游戏」语义。 */
	if (!s_level_override) return 0;
	if (battle_survival_active_for(s_level_override)) return 0;
	return 1;
}

/* 进入小游戏关卡：设置 override 后走正常的选卡→战斗流程。
 * 小游戏 58 关的卡组方法由 MINIGAME_DECKS 提供（Choose/Preset/Conveyor/Rain），
 * 传送带/种子雨关卡由选卡界面自动识别并跳过选卡。 */
int app_enter_minigame(int index) {
    if(!app_mode_level_available(0,index))return 0;
	if (index < 0 || index >= MINIGAME_LEVEL_COUNT) return 0;
	if (!minigame_unlocked(index) && !cheat_all_levels()) return 0;   /* 系列未解锁：作弊「打开全部关卡」可强行进 */
	s_level_override = &MINIGAME_LEVELS[index];
	app.picked_count = 0;
	/* v159：小游戏 18/19「宝石迷阵」按原版 Beghouled / Beghouled Twist 做，
	 * 是独立的 8x5 棋盘玩法，不走选卡 -> 战斗。杂交版那两关在
	 * td_minigame_levels.h 里是 42 波夜间战斗，这里只保留关卡名用于
	 * 完成记录（app_level()->name），不读它的波次与卡组。 */
	if (index == BGH_MINIGAME_INDEX_SWAP ||
	    index == BGH_MINIGAME_INDEX_TWIST) {
		beghouled_request(index == BGH_MINIGAME_INDEX_TWIST
		                  ? BGH_MODE_TWIST : BGH_MODE_SWAP);
		app_goto(SCENE_BEGHOULED);
		return 1;
	}
	app_goto(SCENE_PICK);
	return 1;
}

/* 挑战关卡同样借用「关卡 override」，但结算后要回到「挑战」页签。 */
int app_level_is_challenge(void) {
 if(battle_perf_active())return 0;
	if (!s_level_override) return 0;
	uintptr_t p = (uintptr_t)s_level_override;
	uintptr_t b = (uintptr_t)CHALLENGE_LEVELS;
	return p >= b && p < b + sizeof(CHALLENGE_LEVELS);
}

/* v168（用户 2026-11-09）：挑战关按「系列」顺序解锁。
 * 一个挑战系列（如「向日葵女王 挑战 1/2/3」）一开始只解锁第一关，通了 N 才能通 N+1。
 * 系列归属由关卡名推导：去掉末尾的 'D'（困难变体）再去掉最后一个 _数字 段，
 * 例如 Challenge_Level1_1 / 1_2 / 1_3 → 同系列键 "Challenge_Level1"；
 * Challenge_Level3_1D / 3_2 → 同系列键 "Challenge_Level3"；
 * Challenge_Level_Diamond1_1 / 1_2 → "Challenge_Level_Diamond1"。
 * CHALLENGE_LEVELS 已按系列连续排列，故同一系列的关在数组里相邻。 */
static void series_key_of_name(const char *name, char *out, int outsz) {
	char buf[64];
	int n = (int)strlen(name);
	snprintf(buf, sizeof(buf), "%s", name);
	if (n > 0 && buf[n - 1] == 'D') buf[n - 1] = '\0';   /* 去掉困难变体后缀 D */
	char *us = strrchr(buf, '_');
	if (us && us != buf) {                                 /* 去掉最后一个 _数字 段 */
		const char *q = us + 1;
		int allnum = (*q != '\0');
		for (const char *c = q; *c; c++)
			if (*c < '0' || *c > '9') { allnum = 0; break; }
		if (allnum) *us = '\0';
	}
	snprintf(out, outsz, "%s", buf);
}

/* Series are contiguous in the source table. */
static void build_series_starts(const TowerDefenseLevelConfig *levels, int count,
                                int *first) {
    char previous[64] = "";
    for (int i = 0; i < count; ++i) {
        char key[64];
        series_key_of_name(levels[i].name, key, sizeof(key));
        first[i] = i == 0 || strcmp(key, previous) ? i : first[i - 1];
        snprintf(previous, sizeof(previous), "%s", key);
    }
}

static int challenge_first_in_series(int index) {
    static int first[CHALLENGE_LEVEL_COUNT];
    static int initialized;
    if (!initialized) {
        build_series_starts(CHALLENGE_LEVELS, CHALLENGE_LEVEL_COUNT, first);
        initialized = 1;
    }
    return first[index];
}

/* v288（维护者 2026-11-14「把魅惑花盆的挑战关卡隐藏了」）：
 * 挑战关的**隐藏名单**。td_challenge_levels.h 是生成物（重跑 gen_challenge_level.py
 * 会整表重建），所以潜藏规则写在这里，按关卡名（稳定 ID）匹配，不按下标。
 *
 * 一处判定、四处生效：
 *   · mode_level_locked()      恒锁定 -> 网格里连格子都不画（可见槽位自动压缩）
 *   · challenge_unlocked()     不算进度：系列内往前找最近的**未隐藏**关当门槛，
 *                              所以隐藏系列首关时，下一关会自动变成新的首关，
 *                              不会把整条系列锁死
 *   · app_enter_challenge()    直接拒绝，防存档遗留记录 / 调试入口绕进来
 *   · app_mode_level_key()     返回 NULL -> 金向日葵「全模式通关」不再等这一关
 *
 * 副作用（刻意留档）：HybridPark_Level1_1 同时是 CHALLENGE_REWARDS 里
 * 魅惑花盆（PlantHypnoPot）的唯一发放点，隐藏后这张卡没有其他来源 ——
 * 要发就得挪到别处（主线奖励 / 商店货架），不要静默加在这里。
 *
 * v313（维护者 2026-11-15「把挑战关里的海叶伞和大蒜火炬树桩挑战关了」）：
 * 名单再加 _1_2 / _1_3，HybridPark 三关系列**整条隐藏**（挑战页可见槽位
 * 147 -> 144，模式页奖杯分母同步 144）。该系列因此没有任何可见关，
 * challenge_unlocked() 对三关全部直接拒绝，不存在「新首关」。
 *
 * 副作用（这次是三张卡一起断供）：三关分别是 CHALLENGE_REWARDS 里
 * 魅惑花盆 PlantHypnoPot / 海叶伞 PlantSealeaf / 大蒜火炬树桩
 * PlantGarlicWood 的唯一发放点（td_plant_unlocks.h 同源），隐藏后三张卡
 * 都没有其他来源 —— 要发就得挪到别处（主线奖励 / 商店货架），
 * 不要静默加在这里。
 *
 * v314（维护者 2026-11-15「模仿盒子 / 基因寒冰菇 / 护盾咖啡豆 / 消消乐糖果 /
 * 宝藏吞食者 / 太阳神咖啡豆 / 月神咖啡豆 / 骄阳仙人掌 / 浴火三线射手 /
 * 猫猫星机枪 这些挑战关也关了」）：这 10 个系列都是**整条系列**一起关，
 * 51 关逐个列精确名既脆又容易漏，改用 HIDDEN_PREFIX[] 前缀匹配
 * （系列名 + 尾下划线）。挑战页可见槽位 147 -> 93。
 * 前缀同时管住「以后同系列再生成新关」—— 新关自动跟着系列一起隐藏。
 * 注意 Diamond1 / Diamond10 / Diamond11 / Diamond12 / Diamond13 / Diamond14
 * 前缀互不为前缀（尾下划线卡住位），Diamond1 系列不会被 Diamond10..14 误伤。
 *
 * 副作用（本批 10 张卡一起断供，与 v288/v313 同性质）：每个系列最后一关
 * 是唯一发放点 ——
 *   浴火三线射手 PlantThreePeaterU    猫猫星机枪 PlantCatGatlingPea
 *   骄阳仙人掌   PlantSunCactus        太阳神咖啡豆 PlantSunGodBean
 *   宝藏吞噬者   PlantGravebusterG     消消乐糖果 PlantPinata
 *   护盾咖啡豆   PlantCoffeeSheild     月神咖啡豆 PlantMoonGodBean
 *   基因寒冰菇   PlantIceShroomGene    魔方盒子 PlantCubeBox
 * 连同 v288/v313 的 魅惑花盆 / 海叶伞 / 大蒜火炬树桩，合计 13 张卡暂时没有
 * 任何获取路径 —— 要发就得挪到别处（主线奖励 / 商店货架），不要静默加。 */
static int challenge_level_hidden(int index) {
	/* 单关（完整名精确匹配）—— HybridPark 三关系列名不带统一尾号，只能逐个列 */
	static const char *const HIDDEN[] = {
		"HybridPark_Level1_1",   /* [144] 魅惑花盆（v288） */
		"HybridPark_Level1_2",   /* [145] 海叶伞（v313） */
		"HybridPark_Level1_3",   /* [146] 大蒜火炬树桩（v313） */
		"Challenge_Level_Diamond8_1", /* [102] 生命重塑者 挑战 1（v378 隐藏，原 2 变 1） */
	};
	/* 整条系列（前缀匹配）—— v314 一次关掉 10 个系列 51 关。
	 * 尾下划线是边界，保证 Diamond1_ 不会被 Diamond10_..14_ 误伤。 */
	static const char *const HIDDEN_PREFIX[] = {
		"Challenge_Level12_",           /*  39- 41 浴火三线射手 1..3 */
		"Challenge_Level13_",           /*  42- 44 猫猫星机枪   1..3 */
		"Challenge_Level17_",           /*  54- 56 骄阳仙人掌   1..3 */
		"Challenge_Level_Diamond4_",    /*  78- 83 太阳神咖啡豆 1..6 */
		"Challenge_Level_Diamond5_",    /*  84- 89 宝藏吞噬者   1..6 */
		"Challenge_Level_Diamond6_",    /*  90- 95 消消乐糖果   1..6 */
		"Challenge_Level_Diamond10_",   /* 114-119 护盾咖啡豆   1..6 */
		"Challenge_Level_Diamond11_",   /* 120-125 月神咖啡豆   1..6 */
		"Challenge_Level_Diamond13_",   /* 132-137 基因寒冰菇   1..6 */
		"Challenge_Level_Diamond14_",   /* 138-143 魔方盒子     1..6 */
	};
	if (index < 0 || index >= CHALLENGE_LEVEL_COUNT) return 0;
	const char *name = CHALLENGE_LEVELS[index].name;
	for (unsigned i = 0; i < sizeof(HIDDEN) / sizeof(HIDDEN[0]); i++)
		if (!strcmp(name, HIDDEN[i])) return 1;
	for (unsigned i = 0; i < sizeof(HIDDEN_PREFIX) / sizeof(HIDDEN_PREFIX[0]); i++)
		if (!strncmp(name, HIDDEN_PREFIX[i], strlen(HIDDEN_PREFIX[i]))) return 1;
	/* ---- v400（用户）：系列奖励前置 —— 17 条系列只保留指定关可见，其余全隐藏。
	 * 发卡由 CHALLENGE_REWARD_ALIAS 提前：热狗射手/毁灭加农炮/冰瓜香蒲/雷果子/
	 * 黄金西瓜投手/大王钢齿花/寒冰加农炮/僵尸加农炮/魅惑菇射手/魅惑毁灭菇/
	 * 财神金盏花/寒冰菇王/鬼影魅惑菇=首关；高冰果=两关(3_1/3_2)；
	 * 汉堡射手=三关(4_1/4_2/4_3)；黄油忧郁菇/生命重塑者=原第 2 关变第 1 关。
	 * 进度/奖杯分母经 app_mode_level_key() 返 NULL 自动收缩。D 变体全隐藏。 */
	static const struct {
		const char *prefix;
		const char *const keep[3];
	} VISIBLE_SERIES[] = {
		{ "Challenge_Level3_", { "Challenge_Level3_1", "Challenge_Level3_2", 0 } },
		{ "Challenge_Level4_", { "Challenge_Level4_1", "Challenge_Level4_2", "Challenge_Level4_3" } },
		{ "Challenge_Level5_", { "Challenge_Level5_1", 0, 0 } },
		{ "Challenge_Level6_", { "Challenge_Level6_1", 0, 0 } },
		{ "Challenge_Level8_", { "Challenge_Level8_1", 0, 0 } },
		{ "Challenge_Level10_", { "Challenge_Level10_2", 0, 0 } },
		{ "Challenge_Level11_", { "Challenge_Level11_1", 0, 0 } },
		{ "Challenge_Level14_", { "Challenge_Level14_1", 0, 0 } },
		{ "Challenge_Level15_", { "Challenge_Level15_1", 0, 0 } },
		{ "Challenge_Level16_", { "Challenge_Level16_1", 0, 0 } },
		{ "Challenge_Level18_", { "Challenge_Level18_1", 0, 0 } },
		{ "Challenge_Level_Diamond1_", { "Challenge_Level_Diamond1_1", 0, 0 } },
		{ "Challenge_Level_Diamond2_", { "Challenge_Level_Diamond2_1", 0, 0 } },
		{ "Challenge_Level_Diamond3_", { "Challenge_Level_Diamond3_1", 0, 0 } },
		{ "Challenge_Level_Diamond8_", { "Challenge_Level_Diamond8_2", 0, 0 } },
		{ "Challenge_Level_Diamond9_", { "Challenge_Level_Diamond9_1", 0, 0 } },
		{ "Challenge_Level_Diamond12_", { "Challenge_Level_Diamond12_1", 0, 0 } },
	};
	for (unsigned i = 0; i < sizeof(VISIBLE_SERIES) / sizeof(VISIBLE_SERIES[0]); i++) {
		if (strncmp(name, VISIBLE_SERIES[i].prefix, strlen(VISIBLE_SERIES[i].prefix)))
			continue;
		int kept = 0;
		for (unsigned k = 0; k < 3 && VISIBLE_SERIES[i].keep[k]; ++k)
			if (!strcmp(name, VISIBLE_SERIES[i].keep[k])) { kept = 1; break; }
		if (!kept) return 1; /* 系列内未保留的关全部隐藏 */
	}
	return 0;
}

/* 挑战关是否可进入：系列第一关恒解锁；其余需同系列上一关已通关。
 * 注意：cheat_all_levels()（调试「打开全部关卡」）会绕过本判定，强行可进。
 * v288：隐藏关恒不可进，且不计入解锁链（见 challenge_level_hidden）。 */
int challenge_unlocked(int index) {
	if (index < 0 || index >= CHALLENGE_LEVEL_COUNT) return 0;
	if (!app_mode_level_available(3,index)) return 0;
	/* 系列连续，往前扫到系列首关为止，跳过隐藏关。扫不到任何前置
	 * （自己就是系列里第一个可见关）时恒解锁，与旧的首关语义一致。 */
	int first = challenge_first_in_series(index);
	for (int p = index - 1; p >= first; p--) {
		if (!app_mode_level_available(3,p)) continue;
		return app_level_completed(CHALLENGE_LEVELS[p].name);
	}
	return 1;
}

/* 小游戏按「系列」顺序解锁：植物僵尸 1..10 / 坚果保龄球 1..3 / 老虎机 … 各系列
 * 第一关默认开放，其余需同系列上一关通关。系列键由名字 MiniGames_LevelN_M 推导
 * （见 series_key_of_name）。cheat_all_levels() 会绕过本判定，强行可进。 */
static int minigame_first_in_series(int index) {
    static int first[MINIGAME_LEVEL_COUNT];
    static int initialized;
    if (!initialized) {
        build_series_starts(MINIGAME_LEVELS, MINIGAME_LEVEL_COUNT, first);
        initialized = 1;
    }
    return first[index];
}
/* v379：小游戏「僵王博士的复仇」只保留第 1 关（MiniGames_Level17_1，index 54）。
 * 另外 3 关（夜间前院 / 泳池 / 泳池夜间）隐藏且不可进入，cheat 也不放行。
 * 与 challenge_level_hidden 同口径：从可用性层直接剔除，卡片不画、解锁链跳过。 */
static int minigame_level_hidden(int index) {
    return index == 55 || index == 56 || index == 57;
}
int minigame_unlocked(int index){
 if(!app_mode_level_available(0,index))return 0;
 for(int p=index-1;p>=minigame_first_in_series(index);p--)if(app_mode_level_available(0,p))return app_level_completed(MINIGAME_LEVELS[p].name);
 return 1;
}

/* 砸罐子（解密页）按「系列」顺序解锁：原版 10 关 Vase_Orig1..10 即为一个系列
 *（第 10 关是「破罐者·无尽」，也在同一解锁序列，
 * 所以无尽关需要第 9 关通关才解锁，不会被当成新系列白送）。
 * 第一关默认开放，需逐关通关才能解锁下一关。旧杂交版 40 关表（含 unsupported
 * 的第 15 关「幸运罐子」）已移除；下面跳过 unsupported 关的兜底逻辑保留。
 * cheat_all_levels() 会绕过本判定，强行可进。 */
int vase_unlocked(int index) {
    if (index < 0 || index >= VASE_LEVEL_COUNT || VASE_LEVELS[index].unsupported) return 0;
    /* Vase levels form one list, including endless at the end. */
    for (int previous = index - 1; previous >= 0; --previous)
        if (!VASE_LEVELS[previous].unsupported)
            return app_level_completed(VASE_LEVELS[previous].name);
    return 1;
}

/* v274：我是僵尸 10 关（原版 9 关 + 无尽）是解谜页第 2 个独立系列，与小游戏 / 挑战同构 ——
 * 系列首关默认开放，其余需上一关通关（键 = IZM_LEVELS[].level）。
 * 不把「砸罐子 9 关全通」当门槛：那样新存档在解谜页只能看到 1 张卡，
 * 已实现的 IZM 完全摸不到；维持「前置关卡通关才解锁」的既有语义即可。
 * cheat_all_levels() 会绕过本判定，强行可进。 */
int izm_unlocked(int index) {
	if (index < 0 || index >= IZM_LEVEL_COUNT) return 0;
	if (index == 0) return 1;
	return app_level_completed(IZM_LEVELS[index - 1].level);
}

/* 生存关按「顺序」解锁：index 0（白天生存·基础）默认开放，其余需上一关已通关。
 * 与砸罐子同构（单一长链）。完成记录键是 SURVIVAL_LEVELS[i].cfg->name，
 * 与结算时 app_mark_level_completed(app_level()->name) 写入的键一致。
 * cheat_all_levels() 会绕过本判定，强行可进。 */
int survival_unlocked(int index){
 if(!app_mode_level_available(2,index))return 0;
 for(int p=index-1;p>=0;p--)if(app_mode_level_available(2,p))return app_level_completed(SURVIVAL_LEVELS[p].cfg->name);
 return 1;
}

/* v173：模式页「隐藏未解锁关卡」的统一判定与映射，供 scene_modes.c 渲染与翻页使用。
 * - 非真实关卡（未实现占位，如解谜页的「我是僵尸·进阶 / 有奖竞猜」）恒隐藏；
 * - 真实关卡未解锁即隐藏；
 * - 作弊「打开全部关卡」(cheat_all_levels) 时强制可见可进。
 * v193：解谜页真实关卡扩成两段 —— [0, VASE_LEVEL_COUNT) 砸罐子、
 * [VASE_LEVEL_COUNT, VASE_LEVEL_COUNT+IZM_LEVEL_COUNT) 我是僵尸。 */
typedef struct {
    unsigned char *availability;
    int count;
} ModeTabCache;

static unsigned char minigame_availability[MINIGAME_LEVEL_COUNT];
static unsigned char puzzle_availability[VASE_LEVEL_COUNT + IZM_LEVEL_COUNT];
static unsigned char survival_availability[SURVIVAL_LEVEL_COUNT];
static unsigned char challenge_availability[CHALLENGE_LEVEL_COUNT];

static const ModeTabCache mode_tabs[] = {
    {minigame_availability, sizeof(minigame_availability)},
    {puzzle_availability, sizeof(puzzle_availability)},
    {survival_availability, sizeof(survival_availability)},
    {challenge_availability, sizeof(challenge_availability)},
};
_Static_assert(sizeof(mode_tabs) / sizeof(mode_tabs[0]) == MODE_TAB_COUNT,
               "mode tab cache must cover every tab");

int mode_tab_real_count(int tab) {
    return tab >= 0 && tab < MODE_TAB_COUNT ? mode_tabs[tab].count : 0;
}
/* Shared seed-bank contract for entry checks and fixed/mandatory slot capacity. */
static int app_seed_meta(const char *level,LevelSeedBankMeta *out){
 if(!level)return 0;
 for(unsigned i=0;i<sizeof(LEVEL_SEEDBANK_META)/sizeof(LEVEL_SEEDBANK_META[0]);i++)if(!strcmp(level,LEVEL_SEEDBANK_META[i].level)){*out=LEVEL_SEEDBANK_META[i];return 1;}
 for(int i=0;i<CHALLENGE_DECK_COUNT;i++)if(!strcmp(level,CHALLENGE_DECKS[i].level)){
  static const char *cards[CHB_MAX_CARDS];out->level=level;out->method=CHALLENGE_DECKS[i].method;
  out->count = chb_augment_cards(CHALLENGE_DECKS[i].cards, CHALLENGE_DECKS[i].count,
                                  cards, CHB_MAX_CARDS);
  out->cards = cards;
  return 1;
 }
 for(int i=0;i<MINIGAME_DECK_COUNT;i++)if(!strcmp(level,MINIGAME_DECKS[i].level)){
  out->level=level;out->method=MINIGAME_DECKS[i].method;out->count=MINIGAME_DECKS[i].count;out->cards=MINIGAME_DECKS[i].cards;return 1;
 }
 return 0;
}
static int seed_meta_required_slots(const LevelSeedBankMeta *meta) {
    if (!strcmp(meta->method, "Preset")) return meta->count;
    if (strcmp(meta->method, "Choose")) return 0;
    if (meta->count > APP_MAX_SEEDS) return meta->count;

    int slots = 0;
    for (int i = 0; i < meta->count; ++i) {
        int first = 0;
        while (first < i && strcmp(meta->cards[first], meta->cards[i])) ++first;
        if (first == i) ++slots;
    }
    return slots;
}

int app_level_required_slots(const char *level) {
    LevelSeedBankMeta meta;
    return app_seed_meta(level, &meta) ? seed_meta_required_slots(&meta) : 0;
}
static int app_deck_playable(const TowerDefenseLevelConfig *lv){
 if(!lv || !lv->name || !battle_map_supported(lv))return 0;
 if(!strncmp(lv->name,"Dave3_",6) || !strncmp(lv->name,"Dave6_",6))return 1;
 LevelSeedBankMeta m;if(!app_seed_meta(lv->name,&m))return 0;
 if(!strcmp(m.method,"Rain"))return rain_level_supported(rain_level_config(lv->name));
 if(!strcmp(m.method,"Conveyor"))return conveyor_level_supported(conveyor_level_config(lv->name));
 if(strcmp(m.method,"Choose") && strcmp(m.method,"Preset"))return 0;
 if(seed_meta_required_slots(&m)>APP_MAX_SEEDS || (!strcmp(m.method,"Preset") && m.count<1))return 0;
 for(int i=0;i<m.count;i++){
  int found=0;for(int j=0;j<TD_PLANT_COUNT;j++)if(!strcmp(m.cards[i],TD_PLANTS[j].saveName)){found=1;break;}
  if(!found){const ChallengeZombieCard *zc=challenge_zombie_card(m.cards[i]);
   if(strcmp(m.method,"Preset") || !zc || !td_zombie_find(zc->zombie))return 0;
  }
 }
 return 1;
}
int app_mode_level_available(int tab,int index){
 if(tab < 0 || tab >= MODE_TAB_COUNT || index < 0 || index >= mode_tabs[tab].count) return 0;
 unsigned char *cached = &mode_tabs[tab].availability[index];
 if (*cached) return *cached == 2;
 int ok=0;
 if(tab==0)ok=!minigame_level_hidden(index) &&
            (index==BGH_MINIGAME_INDEX_SWAP || index==BGH_MINIGAME_INDEX_TWIST || app_deck_playable(&MINIGAME_LEVELS[index]));
 else if(tab==1)ok=index<VASE_LEVEL_COUNT?!VASE_LEVELS[index].unsupported:1;
 else if(tab==2)ok=SURVIVAL_LEVELS[index].cfg && battle_map_supported(SURVIVAL_LEVELS[index].cfg);
 else ok=!challenge_level_hidden(index) && app_deck_playable(&CHALLENGE_LEVELS[index]);
 *cached = ok ? 2 : 1;
 return ok;
}

int mode_level_locked(int tab, int index) {
	if (!app_mode_level_available(tab,index)) return 1;
	/* v288：隐藏关连格子都不画 —— 优先于 cheat，隐藏是维护者意志而不是进度。
	 * （调试要看到它，把名字从 challenge_level_hidden() 的名单里拿掉即可。） */
	if (tab == 0 && minigame_level_hidden(index)) return 1;
	if (tab == 3 && challenge_level_hidden(index)) return 1;
	if (cheat_all_levels()) return 0;
	int u;
	if (tab == 0) u = minigame_unlocked(index);
	else if (tab == 1) u = (index < VASE_LEVEL_COUNT)
	                       ? vase_unlocked(index)
	                       : izm_unlocked(index - VASE_LEVEL_COUNT);
	else if (tab == 2) u = survival_unlocked(index);
	else u = challenge_unlocked(index);
	return !u;
}
int mode_tab_visible_count(int tab) {
	int n = mode_tab_real_count(tab), c = 0;
	for (int i = 0; i < n; i++) if (!mode_level_locked(tab, i)) ++c;
	return c;
}
int mode_tab_visible_index(int tab, int slot) {
	int n = mode_tab_real_count(tab), c = 0;
	for (int i = 0; i < n; i++) {
		if (!mode_level_locked(tab, i)) { if (c == slot) return i; ++c; }
	}
	return -1;
}

int app_enter_challenge(int index) {
    if(!app_mode_level_available(3,index))return 0;
	if (index < 0 || index >= CHALLENGE_LEVEL_COUNT) return 0;
	if (challenge_level_hidden(index)) return 0;   /* v288：隐藏关不可进（cheat 也不放行） */
	if (!challenge_unlocked(index) && !cheat_all_levels()) return 0;   /* 未解锁：作弊「打开全部关卡」可强行进 */
	s_level_override = &CHALLENGE_LEVELS[index];
	app.picked_count = 0;
	app_goto(SCENE_PICK);
	return 1;
}

/* 破罐者 9 关全部自带罐子、没有选卡环节（原版卡片只从罐子里出）。
 * 这里仍走 SCENE_PICK，因为 battle_start() 是在那个分支里调用的；该分支
 * 发现是砸罐子关就清空卡组并直接跳进战斗。
 *
 * v286：旧杂交版第 15 关「幸运罐子」的 unsupported 分支随 40 关表一并移除，
 * 原版 9 关没有 unsupported 关；下面的判定保留作以后扩展的兜底。 */
int app_enter_vase(int index) {
    if(!app_mode_level_available(1,index))return 0;
	if (index < 0 || index >= VASE_LEVEL_COUNT) return 0;
	if (VASE_LEVELS[index].unsupported) return 0;
	if (!vase_unlocked(index) && !cheat_all_levels()) return 0;       /* 系列未解锁：作弊「打开全部关卡」可强行进 */
	s_level_override = &VASE_LEVEL_CONFIGS[index];
	app.picked_count = 0;
	app_goto(SCENE_PICK);
	return 1;
}

int app_level_is_vase(void) {
 if(battle_perf_active())return 0;
	if (!s_level_override) return 0;
	uintptr_t p = (uintptr_t)s_level_override;
	uintptr_t b = (uintptr_t)VASE_LEVEL_CONFIGS;
	return p >= b && p < b + sizeof(VASE_LEVEL_CONFIGS);
}

/* v193 我是僵尸：与砸罐子一样走 SCENE_PICK（battle_start 在那个分支里），
 * 但**不能** battle_clear_seeds() —— IZM 的卡槽是 izm_init_level() 按
 * SeedBank.Packet 预设的僵尸卡，清掉就一张卡都没有了。SCENE_PICK 发现
 * IZM 关会直接跳战斗，SCENE_BATTLE 也不再用 app.picked 覆盖。
 * cheat_all_levels()（调试「打开全部关卡」）可绕过解锁强制进入。 */
int app_enter_izm(int index) {
    if(!app_mode_level_available(1,VASE_LEVEL_COUNT+index))return 0;
	if (index < 0 || index >= IZM_LEVEL_COUNT) return 0;
	if (!izm_unlocked(index) && !cheat_all_levels()) return 0;
	s_level_override = &IZM_LEVEL_CONFIGS[index];
	app.picked_count = 0;
	app_goto(SCENE_PICK);
	return 1;
}

int app_level_is_izm(void) {
 if(battle_perf_active())return 0;
	if (!s_level_override) return 0;
	uintptr_t p = (uintptr_t)s_level_override;
	uintptr_t b = (uintptr_t)IZM_LEVEL_CONFIGS;
	return p >= b && p < b + sizeof(IZM_LEVEL_CONFIGS);
}

/* v166 生存模式（数据驱动重建）：复用 s_level_override，但走独立的多段式
 * 波次调度（battle_wave.c）。完成后回到「生存」页签。 */
int app_enter_survival(int index) {
    if(!app_mode_level_available(2,index))return 0;
	if (index < 0 || index >= SURVIVAL_LEVEL_COUNT) return 0;
	if (!survival_unlocked(index) && !cheat_all_levels()) return 0;   /* 顺序解锁：作弊可强行进 */
	/* Never start a replacement game while old primary/backup remains
	 * resumable. Clearing happens before overwriting the survival route. */
	if (!battle_checkpoint_clear()) return 0;
	battle_survival_begin(&SURVIVAL_LEVELS[index]);
	s_level_override = battle_survival_level();
	battle_checkpoint_begin(index);
	app.picked_count = 0;
	app_goto(SCENE_PICK);
	return 1;
}

/* v194：模式页查询该生存关是否有可续的断点存档。 */
int app_survival_has_checkpoint(int index, int *wave, int *loop) {
    if(!app_mode_level_available(2,index))return 0;
	BattleCheckpointInfo info;
	if (!battle_checkpoint_query(index, &info)) return 0;
	if (wave) *wave = info.wave_idx;
	if (loop) *loop = info.loop;
	return 1;
}

/* v194：从断点存档恢复一局生存。
 * 顺序很讲究：先 begin 让波次模块认到这关，再 battle_start 把地图几何 /
 * 昼夜 / 渲染基础 / g_level 建起来，最后 load 用快照整块覆盖 Game 并重建
 * 波表。中间任何一步校验失败都安全退回「正常选卡重开」。 */
int app_resume_survival(int index) {
    if(!app_mode_level_available(2,index))return 0;
	BattleCheckpointInfo info;
	if (index < 0 || index >= SURVIVAL_LEVEL_COUNT) return 0;
	if (!survival_unlocked(index) && !cheat_all_levels()) return 0;
	battle_survival_begin(&SURVIVAL_LEVELS[index]);
	s_level_override = battle_survival_level();
	if (!battle_checkpoint_query(index, &info)) {
		if (!battle_checkpoint_clear()) {
			battle_survival_reset(); s_level_override = NULL;
			return 0;
		}
		battle_checkpoint_begin(index);
		app.picked_count = 0;
		app_goto(SCENE_PICK);
		return 1;
	}
	battle_start(s_level_override, NULL, 0);
	if (!battle_checkpoint_load(index)) {
		/* Invalid snapshot: never destroy the only recovery copy silently. */
		if (!battle_checkpoint_clear()) {
			battle_survival_reset(); s_level_override = NULL;
			return 0;
		}
		battle_checkpoint_begin(index);
		app.picked_count = 0;
		app_goto(SCENE_PICK);
		return 1;
	}
	/* 持久金币与商店能力以进度存档为准（玩家退出后可能逛过商店）。 */
	battle_set_coin_balance(app.coins);
	battle_set_shop_features(app.shop_features);
	/* 把存档卡组回填给选卡界面：如果这份档停在「回选卡」状态，玩家
	 * 能直接看到上一轮卡组并继续挑；否则也保证 app.picked 不为空。 */
	{
		const int *cards = battle_checkpoint_seeds(&app.picked_count);
		if (app.picked_count > APP_MAX_SEEDS) app.picked_count = APP_MAX_SEEDS;
		if (app.picked_count < 0) app.picked_count = 0;
		/* v384：存档里的卡组按「原版优先进原版卡槽」重新分回两条槽。 */
		int saved_count = app.picked_count;
		int saved[APP_MAX_SEEDS];
		for (int i = 0; i < saved_count; ++i) saved[i] = cards[i];
		app_cards_reset();
		for (int i = 0; i < saved_count; ++i) app_card_add_type(saved[i]);
	}
	/* 恢复当帧不要再写一次档：这个波/轮已有存档点了。 */
	battle_checkpoint_mark_saved();
	if (info.at_pick) {
		/* 存档停在「一轮打完、等重新选卡」：照 v189 续战链路回选卡界面，
		 * 世界保持不动，玩家确认后由 SCENE_BATTLE 换新卡组继续。 */
		s_survival_resume = 1;
		app_goto(SCENE_PICK);
	} else {
		/* 正常续战：直接回战场，跳过选卡与 seed/rake 的重复初始化。 */
		s_skip_seed_setup = 1;
		app_goto(SCENE_BATTLE);
	}
	return 1;
}

int app_level_is_survival(void) {
 if(battle_perf_active())return 0;
	return s_level_override != NULL && battle_survival_active_for(s_level_override);
}

/* 挑战关首次通关的金币奖励（原作 Reward.RewardFirst，只在首通发放）。 */
static void app_challenge_grant_coins(const char *level) {
    for (int i=0;i<CHALLENGE_REWARD_COUNT;++i) {
        const ChallengeReward *r=&CHALLENGE_REWARDS[i];
        if (strcmp(level,r->level) || r->coin<=0) continue;
        if (app.coins > INT64_MAX - r->coin) app.coins = INT64_MAX;
        else app.coins += r->coin;
        return;
    }
}

/* ---- v238 主线顺序表：顺序下标 <-> 内容库下标 ------------------------
 * TD_MAIN_ORDER[] 的排列就是主线推进顺序 / 选关卡片顺序；TD_LEVEL_TABLE[]
 * 只当内容库，名字是稳定 ID（奖励 / 预置花盆 / 卡槽 / 删波裁剪 / 事件都
 * 按 ID 查，从此不用跟着关卡顺序改）。
 * app_level_at() 在 UI 与战斗路径里调用很密，必须缓存映射，不能每次线性查表。
 * 章节边界顺手扫 chapter 字段生成 —— TD_CHAPTER_INDEX[] 的手写 first/count
 * 就此停用（数据保留，旧工具/测试仍可比对）。 */
#define APP_CHAPTER_MAX_CACHE 32
static int s_order_map[TD_MAIN_ORDER_COUNT];
static TowerDefenseLevelConfig s_order_levels[TD_MAIN_ORDER_COUNT];
static int s_order_ready;
static int s_chap_no[APP_CHAPTER_MAX_CACHE];
static int s_chap_first[APP_CHAPTER_MAX_CACHE];
static int s_chap_len[APP_CHAPTER_MAX_CACHE];
static int s_chap_count;

static void order_prepare(void) {
	if (s_order_ready) return;
	s_order_ready = 1;   /* 先置位：下面只查 TD_LEVEL_TABLE，不会递归回来 */
    for (int i = 0; i < TD_MAIN_ORDER_COUNT; ++i) {
        const char *id = TD_MAIN_ORDER[i];
        int chapter = 0, n = 0, is_new = 0;
        if (sscanf(id, "Dave%d_%d", &chapter, &n) == 2 &&
            ((chapter == 3 && n >= 1 && n <= 10) || (chapter == 6 && n >= 1 && n <= 25))) is_new = 1;
        char src[32];
        if(is_new && chapter==6 && n>=21)snprintf(src,sizeof(src),"Level4_%d",n-20);
        else if (is_new) snprintf(src, sizeof(src), "Level5_%d", (n - 1) % 10 + 1);
        else snprintf(src, sizeof(src), "%s", id);
        int k = -1;
        for (int j = 0; j < TD_LEVEL_TABLE_COUNT; ++j)
            if (!strcmp(TD_LEVEL_TABLE[j].name, src)) { k = j; break; }
        s_order_map[i] = k;
        if (k < 0) continue;
        s_order_levels[i] = TD_LEVEL_TABLE[k];
        s_order_levels[i].name = id;
        if (is_new) {
            s_order_levels[i].chapter = chapter;
            s_order_levels[i].map = chapter == 3 ? (n <= 5 ? "DaveHighlandDay" : "DaveHighlandNight")
                                                 : (n>=21 ? "FogBackyardNight" : n <= 10 ? "DaveFogBackyardNight" : "DaveHighlandSnow");
            s_order_levels[i].packetBankType = "GeneralPlant";
            if (chapter == 6 && (n <= 10 || n>=21)) {
                s_order_levels[i].lineMask = 0x3f;
                s_order_levels[i].plantMask = 0x3f;
            }
            s_order_levels[i].sunManager.open = chapter == 3 && n <= 5;
            s_order_levels[i].bgm = chapter == 3 && n <= 5 ? "Frontlawn" : "BackyardNight";
        } else {
            int ch = s_order_levels[i].chapter;
            if (ch == 3 || ch == 4) s_order_levels[i].chapter = ch + 1;
            else if (ch == 5 || ch == 6) s_order_levels[i].chapter = 7;
            else if (ch == 7 || ch == 8) s_order_levels[i].chapter = 8;
            else if (ch == 9 || ch == 10) s_order_levels[i].chapter = 9;
        }
    }
	s_chap_count = 0;
	for (int i = 0; i < TD_MAIN_ORDER_COUNT; ++i) {
		int k = s_order_map[i];
		if (k < 0) continue;
		int ch = s_order_levels[i].chapter;
		if (s_chap_count == 0 || s_chap_no[s_chap_count - 1] != ch) {
			if (s_chap_count >= APP_CHAPTER_MAX_CACHE) break;
			s_chap_no[s_chap_count] = ch;
			s_chap_first[s_chap_count] = i;
			s_chap_len[s_chap_count] = 0;
			++s_chap_count;
		}
		++s_chap_len[s_chap_count - 1];
	}
}

const TowerDefenseLevelConfig *app_level_at(int i) {
	if (!s_order_ready) order_prepare();
	if (i < 0 || i >= TD_MAIN_ORDER_COUNT) return &TD_LEVEL_TABLE[0];
	int k = s_order_map[i];
	if (k < 0 || k >= TD_LEVEL_TABLE_COUNT) return &TD_LEVEL_TABLE[0];
	return &s_order_levels[i];
}

int app_level_thumbnail_index(int i) {
    order_prepare();
    if (i < 0 || i >= TD_MAIN_ORDER_COUNT) return -1;
    const TowerDefenseLevelConfig *lv = &s_order_levels[i];
    if (lv->map && (!strcmp(lv->map,"DaveFogBackyardNight") || !strcmp(lv->map,"FogBackyardNight"))) {
        for (int j = 0; j < TD_LEVEL_TABLE_COUNT; ++j)
            if (!strcmp(TD_LEVEL_TABLE[j].name,"Level4_1")) return j;
    }
    return s_order_map[i];
}

/* Display labels are not save keys: long UTF-8 survival titles exceeded 31 bytes. */
static const char *app_completion_key(const char *name){
    static char keys[SURVIVAL_LEVEL_COUNT][16];
    if(!name)return NULL;
    if((unsigned char)name[0]<128)return name;
    for(int i=0;i<SURVIVAL_LEVEL_COUNT;i++)if(!strcmp(name,SURVIVAL_LEVELS[i].cfg->name)){
        if(!keys[i][0])snprintf(keys[i],sizeof(keys[i]),"Survival_%03d",i);
        return keys[i];
    }
    return name;
}
int app_level_completed(const char *name) {
    name=app_completion_key(name);
    if (!name) return 0;
    for (int i=0;i<app.completed_count;++i)
        if (!strcmp(app.completed_levels[i],name)) return 1;
    return 0;
}

/* Shop access is granted by the current chapter introduction. */
int app_shop_unlocked(void){return app_level_completed("SeenDaveShop");}

/* 独立关卡 ID 保证旧第三章的通关记录不会误触发新奖励。
 * v317（2026-11-15）：DAVE_REWARDS / DAVE_ORIGINAL_PLANTS 两张表搬到
 * gameplay/plant_sources.c —— 种子雨 / 传送带卡池过滤要用同一份「哪些植物
 * 玩家能拿到」的登记，两边共用一份数据，避免以后加卡只改一处。
 * 历史口径见那边的注释（v286 / v288 / v290 / v292）。 */

static int app_plant_legacy_reward_earned(const char *name) {
    for (unsigned i = 0; i < sizeof(PLANT_UNLOCK_LEGACY_REWARDS) /
                             sizeof(PLANT_UNLOCK_LEGACY_REWARDS[0]); ++i) {
        const PlantUnlockReward *reward = &PLANT_UNLOCK_LEGACY_REWARDS[i];
        if (!strcmp(name, reward->plant) && app_level_completed(reward->level)) return 1;
    }
    return 0;
}


/* ---- v400（用户）：挑战系列「前段通关即发卡」别名映射 ----------------
 * pck 的 RewardFirst 把植物卡挂在各系列末关（td_challenge_levels.h 是
 * 生成表不能手改）。这里登记「通关 done 关 ⇄ 视同完成 reward 关」：
 *   · 发放（app_level_reward_plants）：Packet 只在 done 关结算，
 *     reward 关自身的直发被抑制——高冰果是反向特例（3_1 -> 3_2）。
 *   · 解锁/图鉴（app_plant_unlocked / app_plant_obtainable）：
 *     查 app_challenge_reward_done()，done 关通了即视为奖励关已通。
 * 未登记的系列行为不变（汉堡射手 4_3 奖励本来就在第 3 关，只隐藏 D 变体）。
 */
typedef struct { const char *reward; const char *done; } ChallengeRewardAlias;
static const ChallengeRewardAlias CHALLENGE_REWARD_ALIAS[] = {
    { "Challenge_Level3_1",          "Challenge_Level3_2" },          /* 高冰果：两关后发卡 */
    { "Challenge_Level5_3",          "Challenge_Level5_1" },          /* 热狗射手 */
    { "Challenge_Level6_3",          "Challenge_Level6_1" },          /* 毁灭加农炮 */
    { "Challenge_Level8_3",          "Challenge_Level8_1" },          /* 冰瓜香蒲 */
    { "Challenge_Level10_3",         "Challenge_Level10_2" },         /* 黄油忧郁菇（原 1 隐藏，2 变 1） */
    { "Challenge_Level11_3",         "Challenge_Level11_1" },         /* 雷果子 */
    { "Challenge_Level14_3",         "Challenge_Level14_1" },         /* 黄金西瓜投手 */
    { "Challenge_Level15_3",         "Challenge_Level15_1" },         /* 大王钢齿花 */
    { "Challenge_Level16_3",         "Challenge_Level16_1" },         /* 寒冰加农炮 */
    { "Challenge_Level18_3",         "Challenge_Level18_1" },         /* 僵尸加农炮 */
    { "Challenge_Level_Diamond1_6",  "Challenge_Level_Diamond1_1" },  /* 魅惑菇射手 */
    { "Challenge_Level_Diamond2_6",  "Challenge_Level_Diamond2_1" },  /* 魅惑毁灭菇 */
    { "Challenge_Level_Diamond3_6",  "Challenge_Level_Diamond3_1" },  /* 财神金盏花 */
    { "Challenge_Level_Diamond8_6",  "Challenge_Level_Diamond8_2" },  /* 生命重塑者（原 1 已 v378 隐藏） */
    { "Challenge_Level_Diamond9_6",  "Challenge_Level_Diamond9_1" },  /* 寒冰菇王 */
    { "Challenge_Level_Diamond12_6", "Challenge_Level_Diamond12_1" }, /* 鬼影魅惑菇 */
};
/* 奖励卡的发放关：有别名则挪到 done 关，否则维持 reward 关本身。 */
static const char *app_challenge_reward_grant_level(const char *reward_level) {
    for (unsigned i = 0; i < sizeof(CHALLENGE_REWARD_ALIAS) / sizeof(CHALLENGE_REWARD_ALIAS[0]); ++i)
        if (!strcmp(reward_level, CHALLENGE_REWARD_ALIAS[i].reward))
            return CHALLENGE_REWARD_ALIAS[i].done;
    return reward_level;
}
/* 奖励关是否已达成（含别名：done 关通关即算）。 */
static int app_challenge_reward_done(const char *reward_level) {
    return app_level_completed(app_challenge_reward_grant_level(reward_level));
}

/* v286：一关的全部奖励。奖励表同一关可以登记多条（2-3 小喷菇丛 + 小喷菇、
 * 3-8 忧郁菇投手 + 大喷菇、3-10 豌豆睡莲 + 骄阳睡莲都是这一档），
 * 奖励页与场上掉落卡都按这个顺序展示。
 * 判定顺序与旧的单条版本完全一致：@CARKEY 特例 → DAVE 奖励 →
 * 挑战 Packet → PLANT_UNLOCK_REWARDS；同一关同一株只保留第一次出现。 */
int app_level_reward_plants(const char *level, const char **out, int max) {
    if (!level || !out || max <= 0) return 0;
    const TowerDefenseLevelConfig *final = app_level_at(app_level_count() - 1);
    /* v355（用户 2026-11-28）：重打冒险最后一关也要给 @SILVER_SUNFLOWER。
     * 奖励页的「僵尸来信 -> 通关影片」整条链都挂在这个奖励名上
     * （scene_award.c::award_enter 的 finale 判定）。过去已通关关卡在下面
     * 第一行就被整段挡掉，重打最后一关只剩白屏跳转，结局影片再也看不到。
     * 这里只补这一项，其余首通奖励（植物卡 / 车钥匙 / 纸条）照旧不发。 */
    if (final && final->name && !strcmp(level, final->name) && app_level_completed(level)) {
        out[0] = "@SILVER_SUNFLOWER";
        return 1;
    }
    if (app_level_completed(level)) return 0;
    int n = 0;
#define AWARD_PUSH(p)                                                      \
    do {                                                                   \
        const char *pv_ = (p);                                             \
        if (pv_ && pv_[0] && n < max && !plant_is_shop_only(pv_)) {                                     \
            int dup_ = 0;                                                   \
            for (int k_ = 0; k_ < n; ++k_)                                  \
                if (!strcmp(out[k_], pv_)) { dup_ = 1; break; }             \
            if (!dup_) out[n++] = pv_;                                      \
        }                                                                   \
    } while (0)
    int dave_count = 0;
    const PlantRewardPair *dave = plant_dave_rewards(&dave_count);
    if (final && final->name && !strcmp(level, final->name))
        AWARD_PUSH("@SILVER_SUNFLOWER");
    if (!strcmp(level, "Level2_15")) AWARD_PUSH("@CARKEY");
    for (int i = 0; i < dave_count; ++i)
        if (!strcmp(level, dave[i].level)) AWARD_PUSH(dave[i].plant);
    /* 挑战关首次通关：RewardType=Packet 才发植物卡（Coin 关没有） */    for (int i = 0; i < CHALLENGE_REWARD_COUNT; ++i)
        if (CHALLENGE_REWARDS[i].plant[0] &&
            !strcmp(level, app_challenge_reward_grant_level(CHALLENGE_REWARDS[i].level)))
            AWARD_PUSH(CHALLENGE_REWARDS[i].plant);
    for (unsigned i = 0; i < sizeof(PLANT_UNLOCK_REWARDS)/sizeof(PLANT_UNLOCK_REWARDS[0]); ++i)
        if (!strcmp(level, PLANT_UNLOCK_REWARDS[i].level) &&
            !app_plant_legacy_reward_earned(PLANT_UNLOCK_REWARDS[i].plant))
            AWARD_PUSH(PLANT_UNLOCK_REWARDS[i].plant);
#undef AWARD_PUSH
    return n;
}

const char *app_level_reward_plant(const char *level) {
    const char *first = NULL;
    return app_level_reward_plants(level, &first, 1) ? first : NULL;
}

/* v286：把本关全部奖励搬进 app（奖励页 / 掉落卡共用）。
 * 必须在 app_mark_level_completed() 之前调用 —— app_level_reward_plants()
 * 对已通关的关卡返回 0。 */
static void app_award_fill(const char *level) {
    const char *list[APP_MAX_AWARD_PLANTS];
    int n = app_level_reward_plants(level, list, APP_MAX_AWARD_PLANTS);
    if (n < 0) n = 0;
    app.award_plant_count = n;
    for (int i = 0; i < APP_MAX_AWARD_PLANTS; ++i)
        snprintf(app.award_plants[i], sizeof(app.award_plants[i]), "%s",
                 i < n ? list[i] : "");
    snprintf(app.award_plant, sizeof(app.award_plant), "%s", n > 0 ? list[0] : "");
}


/* Shovel ownership follows the current explicit 1-4 completion record. */
int app_shovel_unlocked(void){return app_level_completed("Level1_4");}

int app_mark_level_completed(const char *name) {
    name=app_completion_key(name);
    if (!name || !*name || strlen(name)>=APP_LEVEL_NAME_SIZE) return 0;
    if (app_level_completed(name)) return 1;
    if (app.completed_count>=APP_MAX_COMPLETED_LEVELS) return 0;
    snprintf(app.completed_levels[app.completed_count++],APP_LEVEL_NAME_SIZE,"%s",name);
    return 1;
}

/* ---- v201 银 / 金向日葵奖章 ------------------------------------------
 * 原版 PVZ：通关冒险模式得银向日葵奖杯；冒险 + 全部小游戏 / 解谜 /
 * 生存（无尽除外）通关后金向日葵自动替换银向日葵（同一位置，不并排）。
 * 本作按维护者口径把「冒险通关」收敛成「主线最后一关通关」，把
 * 「全模式」扩成移植版里所有未隐藏、可正确进入的小游戏 / 解谜 /
 * 生存 / 挑战关；无尽生存不要求通关，进去打完一轮就算（见下）。
 *
 * 「未隐藏」= mode_tab_real_count() 覆盖的真实关卡，不是
 * mode_level_locked() 的动态解锁状态：后者会随通关不断放出新关卡，
 * 拿它当门槛会永远差最后一关。MODE_TABS[].level_count 里那些未实现
 * 占位（解谜 121→49、生存 100→60）本来就不该计入。
 *
 * 「可正确进入」= 静态能进战斗的关卡；目前只有 VASE_LEVELS[].unsupported
 * 会把 app_enter_vase() 判死（旧第 15 关幸运罐子），这里返回 NULL 排除。
 * 其余页签的 app_enter_* 只查顺序解锁，没有静态不可进关。
 *
 * 无尽档：battle_wave.c 在 g_surv_loop==1（首轮 20 波清空）置
 * battle_survival_first_clear()，app 主循环据此调
 * app_mark_level_completed(app_level()->name)。所以无尽关也有通关记录，
 * 不需要新存档字段，也不会卡住 survival_unlocked() 的顺序解锁链。 */
const char *app_mode_level_key(int tab, int index) {
    if (!app_mode_level_available(tab, index)) return NULL;
    switch (tab) {
        case 0: return MINIGAME_LEVELS[index].name;
        case 1: return index < VASE_LEVEL_COUNT ? VASE_LEVELS[index].name
                                                : IZM_LEVELS[index - VASE_LEVEL_COUNT].level;
        case 2: return app_completion_key(SURVIVAL_LEVELS[index].cfg->name);
        case 3: return CHALLENGE_LEVELS[index].name;
        default: return NULL;
    }
}

int app_sunflower_progress(int *done, int *total) {
    int d = 0, t = 0;
    for (int tab = 0; tab < MODE_TAB_COUNT; ++tab) {
        int n = mode_tab_real_count(tab);
        for (int i = 0; i < n; ++i) {
            const char *key = app_mode_level_key(tab, i);
            if (!key || !*key) continue;         /* 占位 / 不可正确进入 */
            ++t;
            if (app_level_completed(key)) ++d;
        }
    }
    if (done) *done = d;
    if (total) *total = t;
    return t > 0 && d >= t;
}

int app_silver_sunflower(void) {
    /* TD_LEVEL_TABLE 按主线顺序排列，末行即「主线最后一关」Level10_20。
     * 不硬编码字符串，表格增删关卡时自动跟随。 */
    const TowerDefenseLevelConfig *last = app_level_at(app_level_count() - 1);
    return last && last->name ? app_level_completed(last->name) : 0;
}

int app_gold_sunflower(void) {
    return app_silver_sunflower() && app_sunflower_progress(NULL, NULL);
}

/* 小游戏关卡的内部关卡名（如 MiniGames_Level1_1），作为通关记录键。
 * 模式界面「小游戏」页用它对每一格查 app_level_completed。 */
const char *app_minigame_name(int index) {
    if (index < 0 || index >= MINIGAME_LEVEL_COUNT) return "";
    return MINIGAME_LEVELS[index].name;
}

/* v166：进入「下一关」通用逻辑（奖励页「下一关」按钮与「钱袋奖励跳过奖励页」
 * 共用）。挑战关结算后回挑战页签；冒险关推进到下一关，越界 / 不支持则回选关。 */
void app_goto_next_level(void) {
    if (app_level_is_challenge()) { modes_request_tab(3); app_goto(SCENE_MODES); return; }
    /* v193：解谜页（砸罐子 / 我是僵尸）不参与冒险关的 level_index+1 推进，
     * 结算后一律回解谜页签。 */
    if (app_level_is_vase() || app_level_is_izm()) { modes_request_tab(1); app_goto(SCENE_MODES); return; }
    int next = app.level_index + 1;
    if (next >= app_level_count() || (next > app.max_unlocked && !cheat_all_levels())) { app_goto(SCENE_SELECT); return; }
    if (!battle_map_supported(app_level_at(next))) { app_goto(SCENE_SELECT); return; }
    app.level_index = next;
    app.picked_count = 0;
    app_goto(SCENE_PICK);
}

/* 9 张紫卡（升级植物）的名单与判定搬到 gameplay/plant_sources.c（v317）：
 * 种子雨 / 传送带卡池过滤要共用同一份「哪些植物玩家能拿到」的登记。
 * 语义不变：紫卡只认商店购买记录，先于一切关卡奖励判定。 */

/* v246：关卡奖励也能发「商店 Packet 货架」上的植物。
 * app_plant_unlocked() 的商店分支原先「先于一切关卡奖励判定」直接 return，
 * 于是 2-11 发冰炬魅惑菇（td_shop_config.h 第 12 页 Packet 商品）会被购买
 * 记录挡掉 —— 通关了也拿不到，用户明确要求这一关获得它。
 * 这里只给「确实在 PLANT_UNLOCK_REWARDS 里登记过」的植物开一个口子：
 *   require_done=0 只查是否登记（供选卡排序解除紫卡垫底）；
 *   require_done=1 还要该关已通关（供解锁判定）。
 * 其余 28 株纯商店商品的「商店优先」语义逐字不变。 */
static int app_plant_level_reward(const char *name,int require_done) {
    for(unsigned i=0;i<sizeof(PLANT_UNLOCK_REWARDS)/sizeof(PLANT_UNLOCK_REWARDS[0]);++i) {
        if(strcmp(name,PLANT_UNLOCK_REWARDS[i].plant)) continue;
        if(require_done && !app_level_completed(PLANT_UNLOCK_REWARDS[i].level)) continue;
        return 1;
    }
    return 0;
}

static int app_normal_reward_level(const char *level){
 if(!level)return 0;
 for(int i=0;i<app_level_count();i++){const TowerDefenseLevelConfig *lv=app_level_at(i);if(!strcmp(level,lv->name))return app_deck_playable(lv);}
 for(int tab=0;tab<MODE_TAB_COUNT;tab++)for(int i=0;i<mode_tab_real_count(tab);i++){
  const char *key=app_mode_level_key(tab,i);if(key && !strcmp(level,key))return 1;
 }
 return 0;
}
static int app_plant_obtainable_uncached(const char *name){
 if(!strcmp(name,"PlantJalaSunShroom") && app_normal_reward_level("Dave6_01"))return 1;
 int count=0;const PlantRewardPair *dave=plant_dave_rewards(&count);
 for(int i=0;i<count;i++)if(!strcmp(name,dave[i].plant) && app_normal_reward_level(dave[i].level))return 1;
 if(app_normal_reward_level("Dave3_09")){
  const char *const *orig=plant_dave_original_plants(&count);for(int i=0;i<count;i++)if(!strcmp(name,orig[i]))return 1;
 }
 int reward=0;
 for(unsigned i=0;i<sizeof(PLANT_UNLOCK_REWARDS)/sizeof(PLANT_UNLOCK_REWARDS[0]);i++)if(!strcmp(name,PLANT_UNLOCK_REWARDS[i].plant) && app_normal_reward_level(PLANT_UNLOCK_REWARDS[i].level)){reward=1;break;}
 int packet=shop_packet_plant_index(name),shop=shop_orig_plant_index(name);
 if(plant_is_shop_only(name) || packet>=0)return (packet>=0 && shop_packet_cost_at(packet)>=0) || shop>=0 || reward;
 if(shop>=0 || reward)return 1;
 for(unsigned i=0;i<sizeof(PLANT_UNLOCK_INITIAL)/sizeof(PLANT_UNLOCK_INITIAL[0]);i++)if(!strcmp(name,PLANT_UNLOCK_INITIAL[i]))return 1;
 for(int i=0;i<CHALLENGE_REWARD_COUNT;i++)if(!strcmp(name,CHALLENGE_REWARDS[i].plant) && app_normal_reward_level(app_challenge_reward_grant_level(CHALLENGE_REWARDS[i].level)))return 1;
 return 0;
}
int app_plant_obtainable(const char *name){
 static unsigned char cache[TD_PLANT_COUNT];if(!name)return 0;
 for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(name,TD_PLANTS[i].saveName)){
  if(!cache[i])cache[i]=app_plant_obtainable_uncached(name)?2:1;
  return cache[i]==2;
 }
 return 0;
}

int app_plant_unlocked(const char *name) {
    if (!name) return 0;
    /* v380（用户）：已下线植物隐藏 —— 先于 cheat_all_plants()，
     * 图鉴（scene_almanac）与选卡都跟着这个口子过滤。 */
    if (plant_is_hidden(name)) return 0;
    if (cheat_all_plants()) return 1;
    if (plant_is_shop_only(name))
        return app_plant_shop_owned(name) || app_plant_packet_owned(name);
    if (app_plant_legacy_reward_earned(name)) return 1;
    if (!strcmp(name,"PlantJalaSunShroom") && app_level_completed("GiftDave6")) return 1;
    /* v317：三张登记表来自 gameplay/plant_sources.c，与卡池过滤共用一份数据。 */
    int dave_count = 0;
    const PlantRewardPair *dave = plant_dave_rewards(&dave_count);
    for (int i = 0; i < dave_count; ++i)
        if (!strcmp(name,dave[i].plant) && app_level_completed(dave[i].level)) return 1;
    if (app_level_completed("Dave3_09")) {
        int orig_count = 0;
        const char *const *orig = plant_dave_original_plants(&orig_count);
        for (int i = 0; i < orig_count; ++i)
            if (!strcmp(name,orig[i])) return 1;
    }
    /* 杂交版 Packet 货架保留单独登记的关卡奖励。 */
    if (shop_packet_plant_index(name) >= 0)
        return app_plant_shop_owned(name) || app_plant_packet_owned(name) ||
               app_plant_level_reward(name,1);   /* v246：关卡也能发商店卡 */
    /* 挑战关 Packet 奖励：通关对应关卡后该植物进卡池 */
    for (int i=0;i<CHALLENGE_REWARD_COUNT;++i)
        if (CHALLENGE_REWARDS[i].plant[0] &&
            !strcmp(name,CHALLENGE_REWARDS[i].plant) &&
            app_challenge_reward_done(CHALLENGE_REWARDS[i].level)) return 1;
    for (unsigned i=0;i<sizeof(PLANT_UNLOCK_INITIAL)/sizeof(PLANT_UNLOCK_INITIAL[0]);++i)
        if (!strcmp(name,PLANT_UNLOCK_INITIAL[i])) return 1;
    for (unsigned i=0;i<sizeof(PLANT_UNLOCK_REWARDS)/sizeof(PLANT_UNLOCK_REWARDS[0]);++i)
        if (!strcmp(name,PLANT_UNLOCK_REWARDS[i].plant) &&
            app_level_completed(PLANT_UNLOCK_REWARDS[i].level)) return 1;
    return 0;
}

/* v236：变身茄子（模仿者）是否已从戴夫商店买下。
 * 模仿者在原版货架上，app_plant_unlocked() 只认购买记录
 * （调试器的「全植物」开关除外）。选卡界面、卡组恢复、战场卡组一律
 * 走这里，免得将来某个入口又漏检、没买也能白用。 */
int app_imitater_owned(void) {
    return app_plant_unlocked("PlantLmitater");
}

/* v217：把「关卡获得顺序 rank」提到 app 层，图鉴和选卡共用一套口径。
 *
 * rank 取值：
 *   0                       初始植物（开局就有）
 *   1..levels               主线关卡奖励，数值 = 关卡在 TD_LEVEL_TABLE 里的次序 + 1
 *   levels+1+r              奖励表里有登记、但关卡名不在主线表的兜底项
 *   levels+reward_count+r   挑战关 Packet 奖励
 *   APP_PLANT_RANK_LAST     有卡但查不到任何获取途径（debug 全植物等）
 *   APP_PLANT_RANK_PURPLE   紫卡（戴夫商店 9 张升级植物）—— 真正的最末位
 *
 * 紫卡必须垫底：它们只能花金币从戴夫那儿买，跟「关卡获得顺序」不是一条线，
 * 不能混在普通卡里。本函数只查静态奖励表，与玩家进度无关，调用方可安全缓存。 */
int app_plant_unlock_rank(const char *name) {
    if (!name || !*name) return APP_PLANT_RANK_LAST;
    /* 紫卡 + Packet 货架植物卡：商店专属，一律往末位排（v221 把 Packet 并入）。
     * v246：若这株同时登记了主线关卡奖励（如 2-11 冰炬魅惑菇），就按关卡
     * 获得顺序排，不再垫底 —— 否则选卡界面里它会和真正只能买的紫卡混在一起。 */
    if (plant_is_shop_only(name) ||
        (shop_packet_plant_index(name) >= 0 && !app_plant_level_reward(name,0)))
        return APP_PLANT_RANK_PURPLE;
    for (unsigned i=0;i<sizeof(PLANT_UNLOCK_INITIAL)/sizeof(PLANT_UNLOCK_INITIAL[0]);++i)
        if (!strcmp(name,PLANT_UNLOCK_INITIAL[i])) return 0;
    int levels=app_level_count();
    int best=APP_PLANT_RANK_LAST;
    /* v363：戴夫关卡奖励（DAVE_REWARDS，如仙人掌 Dave3_01 / 骄阳豌豆 Dave3_04）
     * 之前只登记在 gameplay/plant_sources.c 的 DAVE_REWARDS，没进这里的 rank 计算，
     * 导致它们返回 RANK_LAST 被排到选卡末尾。这里把 DAVE_REWARDS 也按主线关卡
     * 位次纳入取最早获得关，使选卡顺序真正按「关卡获得顺序」排列。 */
    int dave_count=0;
    const PlantRewardPair *dave=plant_dave_rewards(&dave_count);
    for (int li=0;li<levels;++li) {
        const char *lv=app_level_at(li)->name;
        for (unsigned r=0;r<sizeof(PLANT_UNLOCK_REWARDS)/sizeof(PLANT_UNLOCK_REWARDS[0]);++r) {
            if (strcmp(PLANT_UNLOCK_REWARDS[r].level,lv)) continue;
            if (strcmp(PLANT_UNLOCK_REWARDS[r].plant,name)) continue;
            if (best>li+1) best=li+1;
        }
        for (int dr=0; dr<dave_count; ++dr) {
            if (strcmp(dave[dr].level, lv)) continue;
            if (strcmp(dave[dr].plant, name)) continue;
            if (best>li+1) best=li+1;
        }
    }
    if (best!=APP_PLANT_RANK_LAST) return best;
    /* 兜底：有奖励登记、但关卡名不在主线表的（后续章节数据没进 TD_LEVEL_TABLE）。 */
    int reward_count=(int)(sizeof(PLANT_UNLOCK_REWARDS)/sizeof(PLANT_UNLOCK_REWARDS[0]));
    for (int r=0;r<reward_count;++r)
        if (PLANT_UNLOCK_REWARDS[r].plant[0] && !strcmp(PLANT_UNLOCK_REWARDS[r].plant,name))
            return levels+1+r;
    /* 挑战关奖励：排在全部主线 / 兜底奖励之后。 */
    for (int r=0;r<CHALLENGE_REWARD_COUNT;++r)
        if (CHALLENGE_REWARDS[r].plant[0] && !strcmp(CHALLENGE_REWARDS[r].plant,name))
            return levels+reward_count+r+1;
    return APP_PLANT_RANK_LAST;
}

/* v238：主线关数 = 顺序表长度（168），不是内容库的 170。 */
int app_level_count(void) { return TD_MAIN_ORDER_COUNT; }
int app_seed_capacity(void) {
    int cap=app.seed_slot_capacity<7?7:app.seed_slot_capacity;
    if(cap>APP_PLAYABLE_MAX_SEEDS)cap=APP_PLAYABLE_MAX_SEEDS;
    if(cheat_full_slots())cap=APP_PLAYABLE_MAX_SEEDS;
    /* Fixed and mandatory decks belong to the level, not purchased slot upgrades. */
    int need=app_level_required_slots(app_level()->name);if(cap<need)cap=need;
    if(cap>APP_MAX_SEEDS)cap=APP_MAX_SEEDS;
    /* These levels lend slots for their mandatory cards without persisting them. */
    const char *level=app_level()->name;
    if (level && (!strcmp(level, "Level2_13") || !strcmp(level, "Level2_14")))
        cap = cap + 2 < APP_PLAYABLE_MAX_SEEDS ? cap + 2 : APP_PLAYABLE_MAX_SEEDS;
    if(level && (!strcmp(level,"Dave3_01") || !strcmp(level,"Dave3_02"))){++cap;if(cap>APP_PLAYABLE_MAX_SEEDS)cap=APP_PLAYABLE_MAX_SEEDS;}
    return cap;
}
/* v384（用户）：原版卡槽。商店最多卖两份，买一份开一格（0/1/2）。 */
int app_orig_slot_capacity(void) {
    int idx = shop_orig_key_index("OrigSlot");
    if (idx < 0) return 0;
    int n = app.shop_orig_owned[idx];
    if (n < 0) n = 0;
    if (n > APP_ORIG_SEEDS_MAX) n = APP_ORIG_SEEDS_MAX;
    return n;
}
/* v389（用户）：底座卡槽。3000 金币买断一份，开 1 格（0/1）。 */
int app_base_slot_capacity(void) {
    int idx = shop_orig_key_index("BaseSlot");
    if (idx < 0) return 0;
    int n = app.shop_orig_owned[idx];
    if (n < 0) n = 0;
    if (n > APP_BASE_SEEDS_MAX) n = APP_BASE_SEEDS_MAX;
    return n;
}
int app_pick_all(int *out) {
    int n = 0;
    for (int i = 0; i < app.picked_count && n < APP_MAX_SEEDS; ++i) {
        int t = app.picked[i];
        if (t < 1 || t > TD_PLANT_COUNT) continue;
        if (out) out[n] = t;
        ++n;
    }
    for (int i = 0; i < app.orig_picked_count && n < APP_MAX_SEEDS; ++i) {
        int t = app.orig_picked[i];
        if (t < 1 || t > TD_PLANT_COUNT) continue;
        if (out) out[n] = t;
        ++n;
    }
    /* v389：底座卡槽继续拼在最后。 */
    for (int i = 0; i < app.base_picked_count && n < APP_MAX_SEEDS; ++i) {
        int t = app.base_picked[i];
        if (t < 1 || t > TD_PLANT_COUNT) continue;
        if (out) out[n] = t;
        ++n;
    }
    return n;
}

/* v238：章节边界改为扫 TD_MAIN_ORDER 的 chapter 字段自动推导。
 * 删关 / 插关后不用再手改 TD_CHAPTER_INDEX[] 的 10 行 first/count ——
 * 那张表已停用，只留数据供旧工具比对。 */
int app_chapter_count(void) {
	if (!s_order_ready) order_prepare();
	return s_chap_count;
}

int app_chapter_no(int ci) {
	if (!s_order_ready) order_prepare();
	if (ci < 0 || ci >= s_chap_count) return 1;
	return s_chap_no[ci];
}

int app_chapter_first(int ci) {
	if (!s_order_ready) order_prepare();
	if (ci < 0 || ci >= s_chap_count) return 0;
	return s_chap_first[ci];
}

int app_chapter_len(int ci) {
	if (!s_order_ready) order_prepare();
	if (ci < 0 || ci >= s_chap_count) return 0;
	return s_chap_len[ci];
}

/* Current progress schema: no historical prefixes, split win lists or tail scans. */
typedef struct {
 int order_version,max_unlocked,seed_slot_capacity,completed_count,previous_count;
 int adventure_clear_count; /* Occupies the old alignment padding before coins. */
 int64_t coins;
 uint32_t shop_features;
 int chocolate,rake_stock[2],shop_orig_owned[APP_SHOP_ORIG_MAX],shop_marigold_day[APP_MARIGOLD_SLOTS];
 unsigned char shop_packet_owned[APP_SHOP_PACKET_MAX],shop_custom_owned[APP_SHOP_CUSTOM_MAX];
 char previous_cards[APP_MAX_SEEDS][64];
 char completed_levels[APP_MAX_COMPLETED_LEVELS][APP_LEVEL_NAME_SIZE];
} ProgressRecord;
#include <stddef.h>
_Static_assert(offsetof(ProgressRecord, coins) == 24, "progress layout");
#define PROGRESS_MAGIC 0x31524750u
#define PROGRESS_FIELDS(X) X(max_unlocked) X(seed_slot_capacity) X(completed_count) X(adventure_clear_count) X(previous_count) X(coins) X(shop_features) X(chocolate) X(rake_stock) X(shop_orig_owned) X(shop_marigold_day) X(shop_packet_owned) X(shop_custom_owned) X(previous_cards) X(completed_levels)
static void app_progress_snapshot(ProgressRecord *out){
 memset(out,0,sizeof(*out));out->order_version=TD_ORDER_VERSION;
 #define COPY_OUT(field) memcpy(&out->field,&app.field,sizeof(out->field));
 PROGRESS_FIELDS(COPY_OUT)
 #undef COPY_OUT
}
/* An interrupted write is retried with the LATEST App snapshot, never a
 * stale per-frame copy. The ordinary save record has one atomic payload:
 * coins, stock, achievements of completed levels and unlock frontier.
 * A failed shop purchase rolls its mutations back before this retry runs. */
static int s_progress_save_pending;
static float s_progress_retry_clock;
int app_save_progress(void){
 if(battle_perf_active())return 1;
 ProgressRecord s;app_progress_snapshot(&s);
 int ok=save_record_write(profile_path(0),PROGRESS_MAGIC,&s,sizeof(s));
 if(!ok){
  /* v395：存档失败必须留痕——记录尺寸 + newlib 堆余量。
   * 本单根因就是战斗末期堆耗尽（arena 仅剩 14.9KB < 记录校验缓冲 17.8KB），
   * 导致胜利流程被楔死成永久白屏；这条日志让同类问题一眼可见。 */
  extern void pvz_log_flow(const char *fmt,...);
  struct mallinfo mi=mallinfo();
  pvz_log_flow("save_progress FAILED size=%zu arena_free=%d",
               sizeof(ProgressRecord),mi.fordblks);
 }
 s_progress_save_pending=!ok;
 s_progress_retry_clock=ok?0.0f:2.0f;
 return ok;
}
int app_flush_pending_progress(void){
 return !s_progress_save_pending || app_save_progress();
}
static void app_progress_retry_tick(float dt){
 if(!s_progress_save_pending)return;
 s_progress_retry_clock-=dt;
 if(s_progress_retry_clock<=0.0f)(void)app_save_progress();
}
/* Transaction uses the saved capacity, never the temporary 16-slot cheat. */
/* Single-record shop purchases: success means the updated inventory and
 * debit were committed together. Save failure restores the live state too;
 * callers must never show the "bought" UI for a non-durable purchase. */
int app_purchase_next_slot(void) {
    int old_capacity=app.seed_slot_capacity;
    int64_t old_coins=app.coins;
    if(!shop_buy_slot(&app.seed_slot_capacity,&app.coins))return 0;
    if(app_save_progress())return 1;
    app.seed_slot_capacity=old_capacity;app.coins=old_coins;
    return 0;
}
int app_purchase_shop_feature(int item) {
    uint32_t old_features=app.shop_features;
    int64_t old_coins=app.coins;
    if(!shop_buy_feature(item,&app.shop_features,&app.coins))return 0;
    if(app_save_progress())return 1;
    app.shop_features=old_features;app.coins=old_coins;
    return 0;
}
int app_purchase_rake(int item) {
    int old_stock[2]={app.rake_stock[0],app.rake_stock[1]};
    int64_t old_coins=app.coins;
    if(!shop_buy_rake(item,app.rake_stock,&app.coins))return 0;
    if(app_save_progress())return 1;
    memcpy(app.rake_stock,old_stock,sizeof(old_stock));app.coins=old_coins;
    return 0;
}

/* ---------------- 原版 4 页货架 ---------------- */
/* v196：3 盆金盏花是唯一「买下就在温室内真的种一株」的商品
 * （原版 StoreScreen 购买后调 ZenGarden::AddPottedPlant），
 * 所以售罄条件不是「买过」，而是「温室没空位」。 */
static int marigold_seed(void) {
    for (int i = 0; i < TD_PLANT_COUNT; ++i)
        if (!strcmp(TD_PLANTS[i].saveName, "PlantMarigold")) return i;
    return -1;
}
/* v197：货位号 0..2 —— 3 盆花的 key 是 "PottedMarigold1/2/3"。 */
static int marigold_slot_index(const char *key) {
    if (!key || strncmp(key, "PottedMarigold", 14)) return -1;
    char c = key[14];
    return (c >= '1' && c <= '3') ? (c - '1') : -1;
}
/* 当前「天」：与禅境同一个时间源，存档里只存这个数。 */
static int marigold_today(void) { return (int)(zen_now() / 86400); }
int app_shop_orig_owned(int page,int slot) {
    int index=shop_orig_index(page,slot);
    if(index<0)return 0;
    /* 耙子是消耗品：库存就是 rake_stock[0]，用掉一根就又能买一根。 */
    const char *key=shop_orig_key(page,slot);
    if(key && !strcmp(key,"Rake"))return app.rake_stock[0];
    return app.shop_orig_owned[index];
}
/* 温室还有没有空盆 —— 商店里金盏花的第二条售罄限制（场景层要拿它区分提示）。 */
int app_zen_garden_full(void) { return !zen_has_room(ZEN_GARDEN_MAIN); }
/* 禅境花园是否已解锁。现在是**无条件开放**（主菜单直接能进 SCENE_ZEN），
 * 以后要挂关卡 / 商店条件，只改这一个函数 —— 商店、禅境、战斗掉落
 * 三处都从这里取答案，不会有人漏改。 */
int app_zen_unlocked(void) { return 1; }
/* 战斗里能不能掉禅境盆栽礼盒：已解锁 + 温室还有空位。
 * 对应原作 ZenGarden::CanDropPottedPlantLoot()。 */
int app_zen_loot_ok(void) { return app_zen_unlocked() && !app_zen_garden_full(); }
int app_shop_orig_sold_out(int page,int slot) {
    const char *stock_key=shop_orig_key(page,slot);
    if(stock_key&&!strcmp(stock_key,"Rake"))return app.rake_stock[0]>0;
    if(shop_orig_index(page,slot)<0)return 1;
    /* 盆栽金盏花：原版是「每天可重新买一轮」，所以不设永久限购（v197c 改回）。
     * 两条限制同时生效：
     *   ① 同一格今天已经买过 -> 售罄（`shop_marigold_day[]`，隔天自动恢复）；
     *   ② 温室没有空盆 -> 售罄（这条才是防止买超过花园容量的闸门，
     *      没买过的格子也一起拦住）。
     * 买过这一格不再是永久售罄：`shop_orig_owned[]` 只做统计，
     * 否则三盆花一辈子只能买三株，跟原版「一天一轮」的手感对不上。 */
    if(shop_orig_is_potted_marigold(page,slot)) {
        int mi=marigold_slot_index(shop_orig_key(page,slot));
        int today=marigold_today();
        if(mi>=0 && today>0 && app.shop_marigold_day[mi]==today)return 1;  /* ① 今天这一格买过了 */
        return !zen_has_room(ZEN_GARDEN_MAIN);                             /* ② 温室塞满了 */
    }
    /* 卡槽升级跟着杂交版那条 500/1000/2000 阶梯走，售罄 = 阶梯到头。 */
    if(shop_orig_is_slot(page,slot))return shop_next_slot_stage(app.seed_slot_capacity)==0;
    /* v384（用户）：原版卡槽最多两份（1 格 / 2 格）。
     * v389：底座卡槽 3000 金币一份（表里 max=1），同一条售罄口径。 */
    if(shop_orig_is_origslot(page,slot)||shop_orig_is_baseslot(page,slot))
        return app_shop_orig_owned(page,slot)>=shop_orig_max_owned(page,slot);
    return app_plant_packet_owned(shop_orig_plant(page,slot)) ||
           app_shop_orig_owned(page,slot)>=shop_orig_max_owned(page,slot);
}
int app_shop_orig_cost_now(int page,int slot) {
    if(shop_orig_is_slot(page,slot)) {
        const ShopStage *s=shop_next_slot_stage(app.seed_slot_capacity);
        return s?s->cost:0;
    }
    /* v384：原版卡槽阶梯 1000 -> 2000（最多两份）。 */
    if(shop_orig_is_origslot(page,slot)) {
        int n=app_shop_orig_owned(page,slot);
        return n<=0?1000:2000;
    }
    return shop_orig_cost(page,slot);
}
int app_purchase_shop_orig(int page,int slot) {
    if(shop_orig_is_slot(page,slot))return app_purchase_next_slot();
    int index=shop_orig_index(page,slot);
    if(index<0 || index>=APP_SHOP_ORIG_MAX)return 0;
    if(shop_orig_is_origslot(page,slot)||shop_orig_is_baseslot(page,slot)) {
        /* v384 / v389（用户）：原版卡槽 / 底座卡槽，每份扩一格，买完立即存档。
         * 底座卡槽售价直接用表值 3000（不走原版卡槽的阶梯）。 */
        int cost=app_shop_orig_cost_now(page,slot);
        int owned=app.shop_orig_owned[index];
        if(owned>=shop_orig_max_owned(page,slot) || cost<0 || app.coins<cost)return 0;
        int64_t old_coins=app.coins;
        app.coins-=cost;
        app.shop_orig_owned[index]=owned+1;
        if(app_save_progress())return 1;
        app.coins=old_coins;
        app.shop_orig_owned[index]=owned;
        return 0;
    }
    const char *key=shop_orig_key(page,slot);
    if(key && !strcmp(key,"Rake")) {
        int cost=shop_orig_cost(page,slot);
        if(app.rake_stock[0]>0)return 0;
        if(cost<0 || app.coins<cost)return 0;
        int64_t old_coins=app.coins;
        int old_stock=app.rake_stock[0];
        app.coins-=cost;app.rake_stock[0]+=3;
        if(app_save_progress())return 1;
        app.coins=old_coins;app.rake_stock[0]=old_stock;
        return 0;
    }
    if(shop_orig_is_potted_marigold(page,slot)) {
        /* 扣钱 + 真种一株发芽的金盏花进温室（原版 AddPottedPlant）。
         * 两条限制同时生效：同一格今天买过一次不再卖；温室没空盆也不卖。
         * 不设永久上限 —— 隔天同一格可以再买一轮（原版每日刷新）。 */
        int seed=marigold_seed();
        int cost=shop_orig_cost(page,slot);
        int mi=marigold_slot_index(key);
        int today=marigold_today();
        if(seed<0 || cost<0 || mi<0 || app.coins<cost)return 0;
        if(today>0 && app.shop_marigold_day[mi]==today)return 0;   /* 今天已经买过这一格 */
        if(!zen_has_room(ZEN_GARDEN_MAIN))return 0;   /* 温室满了 = 卖完了 */
        ZenState before=zen;
        int64_t old_coins=app.coins;int old_day=app.shop_marigold_day[mi],old_owned=app.shop_orig_owned[index];
        if(zen_place(seed,ZEN_GARDEN_MAIN)<0)return 0;
        app.coins-=cost;
        if(today>0)app.shop_marigold_day[mi]=today;
        ++app.shop_orig_owned[index];                 /* 只做统计：售罄看日期与空位 */
        ProgressRecord progress;app_progress_snapshot(&progress);
        if(!zen_save_with_progress(profile_path(0),PROGRESS_MAGIC,&progress,sizeof(progress))){
            zen=before;app.coins=old_coins;app.shop_marigold_day[mi]=old_day;app.shop_orig_owned[index]=old_owned;
            return 0;
        }
        return 1;
    }
    int64_t old_coins=app.coins;
    int old_owned=app.shop_orig_owned[index];
    uint32_t old_features=app.shop_features;
    if(app_plant_packet_owned(shop_orig_plant(page,slot)))return 0;
    if(!shop_buy_orig(index,app.shop_orig_owned,&app.coins))return 0;
    if(key && !strcmp(key,"Fertilizer")) app.shop_features |= SHOP_EVER_FERTILIZER;
    if(key && !strcmp(key,"BugSpray")) app.shop_features |= SHOP_EVER_BUGSPRAY;
    if(app_save_progress())return 1;
    app.coins=old_coins;app.shop_orig_owned[index]=old_owned;
    app.shop_features=old_features;
    return 0;
}

int app_plant_shop_owned(const char *name) {
    int index=shop_orig_plant_index(name);
    return index>=0 && app.shop_orig_owned[index]>0;
}
/* v221：杂交版 Packet 货架。买断制，买过即 1，不存在「买第二次」。 */
int app_shop_packet_owned(int index) {
    if (index < 0 || index >= APP_SHOP_PACKET_MAX) return 0;
    return app.shop_packet_owned[index] ? 1 : 0;
}
int app_plant_packet_owned(const char *name) {
    int index = shop_packet_plant_index(name);
    return index >= 0 && index < APP_SHOP_PACKET_MAX && app.shop_packet_owned[index];
}
int app_plant_collection_complete(void) {
    if(!app_silver_sunflower())return 0;
    for(int i=0;i<TD_PLANT_COUNT;i++){
        const char *name=TD_PLANTS[i].saveName;
        if(shop_plant_card_available(name) && !app_plant_shop_owned(name) && !app_plant_packet_owned(name))return 0;
    }
    return 1;
}
int app_purchase_shop_packet(int index) {
    int64_t old_coins=app.coins;
    if (shop_orig_plant_index(shop_packet_plant_at(index)) >= 0) return 0;
    if (!shop_buy_packet(index, app.shop_packet_owned, &app.coins)) return 0;
    /* shop_buy_packet only mutates a previously-unowned validated index. */
    if (app_save_progress()) return 1;
    app.shop_packet_owned[index]=0;app.coins=old_coins;
    return 0;
}
const char *app_plant_cn(const char *saveName) {
    if (!saveName || !saveName[0]) return "";
    for (int i = 0; i < TD_PLANT_COUNT; ++i)
        if (!strcmp(TD_PLANTS[i].saveName, saveName)) return TD_PLANTS[i].cnName;
    return "";
}
int app_shop_orig_owned_key(const char *key) {
    int index=shop_orig_key_index(key);
    if(index<0)return 0;
    /* 耙子的库存走 rake_stock[0]，这里是给禅境花园查买断货用的，
     * 所以只认 shop_orig_owned[]；耙子没人这么查。 */
    return app.shop_orig_owned[index];
}

/* v304：战斗内发放原版商店消耗品（宝石炸弹击杀彩蛋掉树肥）。
 * 与 app_purchase_shop_orig() 的区别：不扣金币、不判售罄界面状态，
 * 只按货架的 max_owned 封顶。返回值是**实际**加了几个。 */
int app_shop_orig_grant(const char *key,int count) {
    int index=shop_orig_key_index(key);
    if(index<0||count<=0)return 0;
    int cap=shop_orig_max_owned_key(key);
    if(cap<=0)return 0;
    int cur=app.shop_orig_owned[index];
    if(cur>=cap)return 0;
    int add=count;
    if(cur+add>cap)add=cap-cur;
    app.shop_orig_owned[index]=cur+add;
    return add;
}

static int progress_record_valid(ProgressRecord *s){
 /* v393：货架重排迁移要按「迁移入口版本」判定旧布局，链开始前先存一份。
  * 链内的 4->5->...->11->12 只处理关卡表，会逐级覆盖 order_version。 */
 int shop_layout_src = s->order_version;
 if (s->order_version == 4) {
    int frontier = s->max_unlocked;
    if (frontier < 0 || frontier >= TD_MAIN_ORDER_COUNT + TD_ORDER_V11_REMOVED_COUNT + TD_ORDER_V10_REMOVED_COUNT - TD_ORDER_V7_APPENDED_COUNT + TD_ORDER_V9_REMOVED_COUNT + TD_ORDER_V5_REMOVED_COUNT +
                                      TD_ORDER_V4_REMOVED_COUNT)
        return 0;
    for (int i = 0; i < TD_ORDER_V4_REMOVED_COUNT; ++i)
        if (TD_ORDER_V4_REMOVED[i] < frontier) --s->max_unlocked;
    s->order_version = 5;
 }
 if (s->order_version == 5) {
    int frontier = s->max_unlocked;
    if (frontier < 0 || frontier >= TD_MAIN_ORDER_COUNT + TD_ORDER_V11_REMOVED_COUNT + TD_ORDER_V10_REMOVED_COUNT - TD_ORDER_V7_APPENDED_COUNT + TD_ORDER_V9_REMOVED_COUNT + TD_ORDER_V5_REMOVED_COUNT)
        return 0;
    for (int i = 0; i < TD_ORDER_V5_REMOVED_COUNT; ++i)
        if (TD_ORDER_V5_REMOVED[i] < frontier) --s->max_unlocked;
    s->order_version = 6;
 }
 if (s->order_version == 6) {
    int old_count = TD_MAIN_ORDER_COUNT + TD_ORDER_V11_REMOVED_COUNT + TD_ORDER_V10_REMOVED_COUNT - TD_ORDER_V7_APPENDED_COUNT + TD_ORDER_V9_REMOVED_COUNT;
    if (s->max_unlocked < 0 || s->max_unlocked >= old_count ||
        s->completed_count < 0 || s->completed_count > APP_MAX_COMPLETED_LEVELS) return 0;
    if (s->max_unlocked == old_count - 1) {
        for (int i = 0; i < s->completed_count; ++i) {
            if (!strncmp(s->completed_levels[i], "Level10_10", sizeof("Level10_10"))) {
                s->max_unlocked = old_count;
                break;
            }
        }
    }
    s->order_version = 7;
 }
 if (s->order_version == 7) {
    if (s->completed_count < 0 || s->completed_count > APP_MAX_COMPLETED_LEVELS) return 0;
    int old_root = 0, old_fume = 0;
    for (int i = 0; i < s->completed_count; ++i) {
        old_root |= !strncmp(s->completed_levels[i], "Level10_10", sizeof("Level10_10"));
        old_fume |= !strncmp(s->completed_levels[i], "Level10_17", sizeof("Level10_17"));
    }
    if (old_root && s->completed_count < APP_MAX_COMPLETED_LEVELS)
        snprintf(s->completed_levels[s->completed_count++], sizeof(s->completed_levels[0]), "OldMagicRootReward");
    if (old_fume && s->completed_count < APP_MAX_COMPLETED_LEVELS)
        snprintf(s->completed_levels[s->completed_count++], sizeof(s->completed_levels[0]), "OldMagicFumeReward");
    s->order_version = 8;
 }
 if (s->order_version == 8) {
    if (s->completed_count < 0 || s->completed_count > APP_MAX_COMPLETED_LEVELS) return 0;
    s->adventure_clear_count = 0;
    for (int i = 0; i < s->completed_count; ++i) {
        if (!strncmp(s->completed_levels[i], "Level10_20", sizeof("Level10_20"))) {
            s->adventure_clear_count = 1;
            break;
        }
    }
    s->order_version = 9;
 }
 /* v10（2026-12-10，用户要求）：9-20（= Level10_10）下线，其后关卡整体前移一位。
  * max_unlocked 是 v9 顺序表的下标，落在那关之后的都要减 1；
  * 恰好停在 9-20 的（== 139）不减 —— 迁移后同一位置就是原 9-21。
  * completed_levels 存的是关卡名（稳定 ID），无需改动。 */
 if (s->order_version == 9) {
    if (s->max_unlocked < 0 || s->max_unlocked >= TD_MAIN_ORDER_COUNT + TD_ORDER_V11_REMOVED_COUNT + TD_ORDER_V10_REMOVED_COUNT + TD_ORDER_V9_REMOVED_COUNT) return 0;
    for (int i = 0; i < TD_ORDER_V9_REMOVED_COUNT; ++i)
        if (TD_ORDER_V9_REMOVED[i] < s->max_unlocked) --s->max_unlocked;
    s->order_version = 10;
 }
 /* v11（2026-12-12，用户要求）：第六章雪雾段 9 关压到 3 关，
  * Dave6_12/13/15/16/17/18 下线（第六章 20 关 -> 14 关）。
  * max_unlocked 是 v10 表（143 关）的下标；落在这 6 个位置之后、以及
  * 恰好停在被删关上的都要前移 —— 用 `<` 而非 `<=`，迁移后停在被删关的
  * 玩家会落到同一位置的下一关，不会卡死。
  * completed_levels 存关卡名（稳定 ID），被删关的通关记录保留但不再展示。 */
 if (s->order_version == 10) {
    if (s->max_unlocked < 0 || s->max_unlocked >= TD_MAIN_ORDER_COUNT + TD_ORDER_V11_REMOVED_COUNT + TD_ORDER_V10_REMOVED_COUNT) return 0;
    /* 必须拿原始 frontier 做比较：本层一次删 6 个，若边减边比，
     * 基准会随 --s->max_unlocked 一起漂移，后面的删除点会被漏算（off-by-one）。
     * v4/v5 两层历史上也是这种写法，但都已固化，不再改动。 */
    int frontier = s->max_unlocked;
    for (int i = 0; i < TD_ORDER_V10_REMOVED_COUNT; ++i)
        if (TD_ORDER_V10_REMOVED[i] < frontier) --s->max_unlocked;
    s->order_version = 11;
 }
 /* v12（2026-12-31，用户要求）：显示 7-25（Level6_10）下线，
  * 其后关卡整体前移一位。max_unlocked 是 v11 表（137 关）的下标；
  * 落在该关之后、或恰好停在其上的都要前移，用 `<` 避免卡死。
  * completed_levels 按稳定 ID 保存，被删关记录保留但不再展示。 */
 if (s->order_version == 11) {
    if (s->max_unlocked < 0 || s->max_unlocked >= TD_MAIN_ORDER_COUNT + TD_ORDER_V11_REMOVED_COUNT) return 0;
    int frontier = s->max_unlocked;
    for (int i = 0; i < TD_ORDER_V11_REMOVED_COUNT; ++i)
        if (TD_ORDER_V11_REMOVED[i] < frontier) --s->max_unlocked;
    s->order_version = 12;
 }
 /* v13（2026-12-31，用户报「原版卡槽没买就送了一个」）：货架表 v384 插入
  * OrigSlot、v389 又插入 BaseSlot，但 shop_orig_owned[] 一直按行号位置
  * 存取，迁移链从没重排过它 —— 老档里禅境页物品（盆栽金盏花等）的持有
  * 数整体错位，恰好顶到两个卡槽头上：金盏花数 -> 原版卡槽「默认有一个」。
  * 这里按迁移入口版本判定旧布局，从 OrigSlot 那行起右移补零：
  *   入口 <=10：v383 及更早的表，两行都要补（+2）；
  *   入口 ==11：v384 专用版（12-12 bump 后、12-31 v385 前），表里已有
  *              OrigSlot，只补 BaseSlot（+1）；
  *   入口 ==12：v385..v392 各版都写 12，版本号区分不了布局；本项目的
  *              长线存档在 v384 之后从未重排过（用户确认没买过卡槽、
  *              卡槽也从未进过迁移链），按最老口径补 2。
  * 数组 APP_SHOP_ORIG_MAX=40 > SHOP_ORIG_COUNT+2，右移不丢任何在售条目。 */
 if (s->order_version == 12) {
    int oi = shop_orig_key_index("OrigSlot");
    if (oi >= 0) {
        int shift = (shop_layout_src <= 10 || shop_layout_src >= 12) ? 2 : 1;
        for (int i = APP_SHOP_ORIG_MAX - 1; i >= oi + shift; --i)
            s->shop_orig_owned[i] = s->shop_orig_owned[i - shift];
        for (int i = 0; i < shift; ++i)
            s->shop_orig_owned[oi + i] = 0;
    }
    s->order_version = 13;
 }
 if (s->adventure_clear_count < 0) return 0;

 if(s->order_version!=TD_ORDER_VERSION || s->max_unlocked<0 || s->max_unlocked>=TD_MAIN_ORDER_COUNT || s->seed_slot_capacity<7 || s->seed_slot_capacity>APP_MAX_SEEDS || s->completed_count<0 || s->completed_count>APP_MAX_COMPLETED_LEVELS || s->previous_count<0 || s->previous_count>APP_MAX_SEEDS || s->coins<0 || s->chocolate<0 || s->chocolate>999999)return 0;
 for(int i=0;i<2;i++)if(s->rake_stock[i]<0 || s->rake_stock[i]>3)return 0;
 for(int i=0;i<APP_SHOP_ORIG_MAX;i++)if(s->shop_orig_owned[i]<0)return 0;
 for(int i=0;i<APP_MARIGOLD_SLOTS;i++)if(s->shop_marigold_day[i]<0)return 0;
 for(int i=0;i<APP_SHOP_PACKET_MAX;i++)if(s->shop_packet_owned[i]>1)return 0;
 for(int i=0;i<APP_SHOP_CUSTOM_MAX;i++)if(s->shop_custom_owned[i]>1)return 0;
 for(int i=0;i<s->previous_count;i++)if(!memchr(s->previous_cards[i],0,64))return 0;
 for(int i=0;i<s->completed_count;i++)if(!s->completed_levels[i][0] || !memchr(s->completed_levels[i],0,APP_LEVEL_NAME_SIZE))return 0;
 return 1;
}
void app_load_progress(void){
 ProgressRecord s;memset(&s,0,sizeof(s));s.seed_slot_capacity=7;
 #define COPY_IN(field) memcpy(&app.field,&s.field,sizeof(s.field));
 PROGRESS_FIELDS(COPY_IN)
 if(save_record_read(profile_path(0),PROGRESS_MAGIC,&s,sizeof(s)) && progress_record_valid(&s)){
  PROGRESS_FIELDS(COPY_IN)
 }
 #undef COPY_IN
}
#undef PROGRESS_FIELDS

/* v384（用户）：卡组放入规则 —— 狭义原版植物优先进原版卡槽（有空格时），
 * v389：底座类植物（花盆/莲叶/盛水陶盆家族）优先进底座卡槽（有空格时），
 * 其余一律进普通卡槽；三个卡槽都不重复收同一株。 */
static int app_card_add_type(int type) {
    if (type < 1 || type > TD_PLANT_COUNT) return 0;
    for (int i=0;i<app.picked_count;++i) if (app.picked[i]==type) return 0;
    for (int i=0;i<app.orig_picked_count;++i) if (app.orig_picked[i]==type) return 0;
    for (int i=0;i<app.base_picked_count;++i) if (app.base_picked[i]==type) return 0;
    const char *name = TD_PLANTS[type-1].saveName;
    if (plant_is_narrow_original(name) && app.orig_picked_count < app_orig_slot_capacity()) {
        app.orig_picked[app.orig_picked_count++] = type;
        return 1;
    }
    if (plant_is_base(name) && app.base_picked_count < app_base_slot_capacity()) {
        app.base_picked[app.base_picked_count++] = type;
        return 1;
    }
    if (app.picked_count < app_seed_capacity()) {
        app.picked[app.picked_count++] = type;
        return 1;
    }
    return 0;
}
static void app_cards_reset(void) {
    app.picked_count = 0;
    app.orig_picked_count = 0;
    app.base_picked_count = 0;
    memset(app.picked, 0, sizeof(app.picked));
    memset(app.orig_picked, 0, sizeof(app.orig_picked));
    memset(app.base_picked, 0, sizeof(app.base_picked));
}

void app_remember_cards(void) {
    memset(app.previous_cards, 0, sizeof(app.previous_cards));
    app.previous_count = 0;
    int all[APP_MAX_SEEDS];
    int n = app_pick_all(all);
    for (int i=0; i<n && app.previous_count<APP_MAX_SEEDS; ++i) {
        int type=all[i];
        if (type < 1 || type > TD_PLANT_COUNT) continue;
        snprintf(app.previous_cards[app.previous_count++], 64, "%s", TD_PLANTS[type-1].saveName);
    }
    app_save_progress();
}

void app_restore_cards(void) {
    app_cards_reset();
    /* Load the complete saved list; the picker filters the level's bank and
     * mandatory cards before applying the current slot limit. */
    for (int i=0; i<app.previous_count; ++i) {
        for (int j=0; j<TD_PLANT_COUNT; ++j) {
            if (strcmp(app.previous_cards[i], TD_PLANTS[j].saveName)) continue;
            app_card_add_type(j+1);
            break;
        }
    }
}

/* Named cards are stable across changes in the generated plant table. */
typedef struct {int counts[3];char cards[3][APP_MAX_SEEDS][64];} CardGroupRecord;
void app_read_card_groups(void){
 CardGroupRecord s;
 memset(app.card_groups,0,sizeof(app.card_groups));memset(app.card_group_count,0,sizeof(app.card_group_count));
 if(!save_record_read(profile_path(1),0x33504743u,&s,sizeof(s)))return;
 for(int g=0;g<3;g++){
  if(s.counts[g]<0 || s.counts[g]>APP_MAX_SEEDS)return;
  for(int i=0;i<s.counts[g];i++)if(!memchr(s.cards[g][i],0,64))return;
 }
 memcpy(app.card_groups,s.cards,sizeof(s.cards));memcpy(app.card_group_count,s.counts,sizeof(s.counts));
}
void app_save_card_group(int group) {
    if(group<0 || group>=3) return;
    memset(app.card_groups[group],0,sizeof(app.card_groups[group]));
    app.card_group_count[group]=0;
    int all[APP_MAX_SEEDS];
    int n = app_pick_all(all);
    for(int i=0;i<n && app.card_group_count[group]<APP_MAX_SEEDS;++i) {
        int type=all[i];
        if(type<1 || type>TD_PLANT_COUNT) continue;
        snprintf(app.card_groups[group][app.card_group_count[group]++],64,"%s",TD_PLANTS[type-1].saveName);
    }
    CardGroupRecord s;memset(&s,0,sizeof(s));
    memcpy(s.counts,app.card_group_count,sizeof(s.counts));memcpy(s.cards,app.card_groups,sizeof(s.cards));
    (void)save_record_write(profile_path(1),0x33504743u,&s,sizeof(s));
}
void app_load_card_group(int group) {
    if(group<0 || group>=3) return;
    app_cards_reset();
    for(int i=0;i<app.card_group_count[group];++i) {
        for(int j=0;j<TD_PLANT_COUNT;++j) {
            if(strcmp(app.card_groups[group][i],TD_PLANTS[j].saveName)) continue;
            app_card_add_type(j+1);
            break;
        }
    }
}

void app_reload_profile(void) {
    player_setup_reset();
    /* No retry may leak an old account's snapshot into a different account. */
    s_progress_save_pending = 0;
    s_progress_retry_clock = 0.0f;
    app_checkpoint_reset_pending();
    debug_cheat_init();
    app.level_index=0; app.picked_count=0; app.orig_picked_count=0; app.base_picked_count=0; app.last_result=0;
    memset(app.picked,0,sizeof(app.picked));
    memset(app.orig_picked,0,sizeof(app.orig_picked));
    memset(app.base_picked,0,sizeof(app.base_picked));
    memset(app.card_groups,0,sizeof(app.card_groups));
    memset(app.card_group_count,0,sizeof(app.card_group_count));
    app_load_progress(); app_read_card_groups();
    almanac_progress_load();
    achievements_load();
    zen_set_save_path(profile_path(2)); zen_init();
    zen_profile_changed(zen_load()); zen_refresh_needs();
    achievements_sync();
}

/* v141：战斗里钱袋交给 battle_render 在结算遮罩之前画（层次正确），
 * 禅境 / 商店没有全屏遮罩，仍由 app_draw() 画在最上层。 */
static void app_battle_hud_draw(void) {
	coin_hud_draw(app_coin_balance());
}

/* 钱袋只属于「有金币收入的场景」：战斗 / 禅境 / 商店。奖励结算页
 * （「下一关」按钮那页）是独立界面，钱袋留在上面会抢戏。 */
static int app_coin_hud_scene(void) {
	return app.scene == SCENE_BATTLE || app.scene == SCENE_ZEN ||
	       app.scene == SCENE_SHOP;
}

void app_init(void) {
	/* [CHEAT] 作弊模块初始化（移除作弊时删掉这一行即可） */
	debug_cheat_init();
	memset(&app, 0, sizeof(app));
	app.scene = SCENE_MENU;
	app.level_index = 0;
	app.max_unlocked = 0;
	app.picked_count = 0;
	app.last_result = 0;
    profile_init();
    audio_settings_load();
    app_reload_profile();
    coin_hud_init();
    battle_render_set_hud_hook(app_battle_hud_draw);
}

/* v278：开局摆草耙不再立刻扣库存 —— 只有僵尸真的踩到（战斗侧
 * battle_take_rake_credit）才算用掉一根。买了没用就退出再进，耙子还在；
 * 摆不成（全水路 / 没有陆路出生点）同样不消耗。 */
static int s_rake_pending = -1;   /* 已摆放待踩的耙子类型：0 普通 / 1 阳光；-1 = 无 */
static void app_apply_rake(void) {
    s_rake_pending = -1;
    if(app.rake_stock[0]>0 || app.rake_stock[1]>0) {
        int kind=app.rake_stock[1]>0?1:0;
        if(battle_place_rake(kind)) s_rake_pending=kind;
    }
}
/* 场景音乐策略：与原作一致——选卡阶段放 entry 曲，进入战斗换成关卡主曲。
 * 用 app.scene 而不是入参 scene：SCENE_PICK 会在内部直接跳到 SCENE_BATTLE，
 * 用入参会把战斗音乐又覆盖回选卡曲。 */
static void app_scene_music(int scene) {
	switch (scene) {
	case SCENE_MENU:
		audio_bgm_play("MainMenu", 1);
		break;
	case SCENE_SELECT:
	case SCENE_MODES:
    case SCENE_ALMANAC:
		audio_bgm_play("ChooseYourSeeds", 1);
		break;
	case SCENE_SHOP:
		/* 商店不切歌：保持主菜单的 MainMenu（audio_bgm_play 对同曲是空操作） */
		audio_bgm_play("MainMenu", 1);
		break;
    case SCENE_OPTIONS:
    case SCENE_HELP:
    case SCENE_ACHIEVEMENTS:
        audio_bgm_play("MainMenu",1); break;
	case SCENE_GALLERY:
		audio_bgm_play("PvzheMain", 1);
		break;
	case SCENE_AWARD:
    case SCENE_ZEN:
		audio_bgm_play("ZenGarden", 1);
		break;
	case SCENE_PICK:
	case SCENE_BEGHOULED:
		audio_bgm_play("ChooseYourSeeds", 1);
		break;
	case SCENE_BATTLE:
		audio_bgm_play(audio_bgm_track_for_level(app_level()->bgm), 1);
		break;
	default:
		break;
	}
}

#include "app_scene_flow.inc"

void app_shop_back(void) {
    int back=s_shop_return_scene;
    /* 商店自身、战斗中途、越界值都不能作为回退目标，兜底回主菜单。 */
    if(back<0 || back>=SCENE_COUNT || back==SCENE_SHOP || back==SCENE_BATTLE)
        back=SCENE_MENU;
    if(back==SCENE_PICK) s_goto_skip_enter=1;
    app_goto(back);
}

/* v118：钱袋 HUD 唯一的余额口径。战斗里 app.coins 每帧由 coin_credit 结算，
 * 与 world->coin_balance 恒等；禅境要把本会话尚未结算的 earned_coins 算进来
 * （zen_leave() 把它并入 app.coins 后置 0，总额连续，不会误触发收入）。 */
static int64_t app_coin_balance(void) {
    if (app.scene == SCENE_ZEN) return app.coins + (int64_t)zen.earned_coins;
    return app.coins;
}

/* App-level battle orchestration only: plant/zombie logic remains in battle.c.
 * Keep the exact per-frame side-effect order. In particular, rewards/credits
 * must be consumed before mode completion and before the scene transition.
 *
 * The old inline SCENE_BATTLE switch arm used 'break' to exit the scene
 * dispatcher. These are 'return' from app_battle_finish_event() now; the
 * shared achievements/coin-HUD epilogue of app_update still runs afterward.
 */
#include "app_battle_flow.inc"

void app_update(float dt) {
    almanac_flush_seen();
	/* v133：钱币翻转/闪烁用全局单调时钟，飞行中的币也照常动。 */
	coin_art_advance(dt);
	/* v224：启动过场独占前几帧 —— 未结束时场景逻辑一帧都不跑，
	 * 也不会提前响应菜单的方向键 / 点击。 */
	if (boot_active()) { boot_update(dt); return; }
	if ((app.scene==SCENE_MENU || app.scene==SCENE_PROFILES) && profile_setup_pending()){
		player_setup_update();return;
	}
	/* [CHEAT] 作弊面板输入（移除作弊时删掉这一段即可）
	 * 面板打开时它会把本帧输入全部吃掉，这里直接返回 = 游戏暂停。
	 * 不返回的话，方向键/X 会同时操作面板和游戏（以前"面板里点一下就把植物
	 * 种下去"就是这个原因）。 */
	if (debug_cheat_update()) return;

	switch (app.scene) {
	case SCENE_PROFILES: profiles_update(dt); break;
    case SCENE_AWARD: award_update(dt); break;
    case SCENE_ALMANAC: almanac_update(dt); break;
    case SCENE_ACHIEVEMENTS: achievements_update_scene(dt); break;
    case SCENE_OPTIONS: options_update(dt); break;
    case SCENE_HELP: help_update(dt); break;
	case SCENE_MENU:
		menu_update(dt);
		break;
	case SCENE_SELECT:
		select_update(dt);
		break;
	case SCENE_PICK:
		pick_update(dt);
		break;
	case SCENE_BATTLE:
        achievements_batch_begin();
        app_update_battle(dt);
        achievements_batch_end();
        break;
	case SCENE_GALLERY: gallery_update(dt); break;
    case SCENE_SHOP: shop_update(dt); break;
    case SCENE_ZEN:  zen_update(dt); break;
    case SCENE_BEGHOULED: beghouled_update(dt); break;
    case SCENE_MODES: modes_update(dt); break;
	default: break;
	}
	/* v120 第二种情况：只要 app.scene == SCENE_SHOP，钱袋就常驻并换到
	 * 右边距 93px 的布局；离开商店按原作 StartHide() 恢复淡出。函数幂等，
	 * 每帧驱动即可。（debug_cheat_update 提前 return 时状态保持不变，无副作用） */
    app_progress_retry_tick(dt);
    achievements_update(dt);
	coin_hud_set_persistent(app.scene == SCENE_SHOP);
	/* v141：结算 / 选关 / 菜单这类没有金币收入的场景直接关掉钱袋，
	 * 否则从战斗带着 5s 计时进奖励页，「下一关」按钮旁边还挂着一个钱袋。 */
	coin_hud_set_enabled(app_coin_hud_scene());
	/* v125：钱袋显示改为「拾取事件驱动」。
	 * 旧实现只认战斗里 flying 状态的上升沿：禅境点钱完全不触发（要等 1 秒
	 * 到账才亮），战斗里连续拾取也会因为 pending 恒为 1 而拿不到边沿。
	 * 现在战斗 / 禅境各有单调递增的拾取计数，app 取「本帧计数变了」作脉冲；
	 * flying 状态只作自动收集 / 吸金磁这类没有点击事件的兜底。 */
	/* 战斗 / 禅境各存一份上帧计数，避免切场景时把两边数值交叉比较
	 * 而产生一次假的「点了钱」脉冲。 */
	static unsigned int s_prev_battle_picks, s_prev_zen_picks;
	int picked_now = 0;
	if (app.scene == SCENE_BATTLE) {
		unsigned int cur = (unsigned int)battle_coin_pick_events();
		picked_now = (cur != s_prev_battle_picks);
		s_prev_battle_picks = cur;
	} else if (app.scene == SCENE_ZEN) {
		unsigned int cur = zen_coin_pick_events();
		picked_now = (cur != s_prev_zen_picks);
		s_prev_zen_picks = cur;
	}
	coin_hud_update(dt, app_coin_balance(),
	                picked_now || (app.scene == SCENE_BATTLE && battle_coin_flying()));
}

void app_draw(void) {
	/* v224：过场铺满整屏，期间不画任何场景 UI / 钱袋 / 作弊面板。 */
	if (boot_active()) { boot_draw(); return; }
	if ((app.scene==SCENE_MENU || app.scene==SCENE_PROFILES) && profile_setup_pending()){
		menu_draw();player_setup_draw();return;
	}
	switch (app.scene) {
	case SCENE_MENU:   menu_draw(); break;
    case SCENE_PROFILES: profiles_draw(); break;
    case SCENE_AWARD: award_draw(); break;
    case SCENE_ALMANAC: almanac_draw(); break;
    case SCENE_ACHIEVEMENTS: achievements_draw(); break;
    case SCENE_OPTIONS: options_draw(); break;
    case SCENE_HELP: help_draw(); break;
	case SCENE_SELECT: select_draw(); break;
	case SCENE_PICK:   pick_draw(); break;
	case SCENE_BATTLE: battle_draw(); break;
	case SCENE_GALLERY: gallery_draw(); break;
    case SCENE_SHOP: shop_draw(); break;
    case SCENE_ZEN:  zen_draw(); break;
    case SCENE_BEGHOULED: beghouled_draw(); break;
    case SCENE_MODES: modes_draw(); break;
	default: break;
	}
	/* [CHEAT] 作弊面板绘制在最上层（移除作弊时删掉这一行即可） */
	debug_cheat_draw();
    achievements_draw_toast();
	/* 钱袋 HUD 盖在所有场景之上（靠屏幕下底面）：战斗/禅境是收入触发的
	 * 左侧 524 布局，商店是右边距 93px 的常驻布局。
	 * v141：战斗里改由 battle_render 的 HUD 钩子在结算遮罩之前绘制 ——
	 * 胜利白光 / 失败黑幕要能把它一起盖住，所以这里跳过战斗场景。 */
	if (app.scene != SCENE_BATTLE) coin_hud_draw(app_coin_balance());
}
