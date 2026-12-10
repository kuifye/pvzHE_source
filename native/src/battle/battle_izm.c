/* battle_izm.c —— v193「我是僵尸」核心玩法（规则逐条见 battle_izm.h） */
#include <string.h>
#include "achievements.h"

#include "battle_izm.h"
#include "audio_sfx.h"
#include "battle_geometry.h"   /* v197 cell_cx/cell_cy：BrainSun 落在植物脚边 */
#include "battle_world.h"      /* v197 battle_world_spawn_brain_sun */
#include "plant_behavior.h"    /* v197 pb_grow：成长后的阳光菇产量 */
#include "orig/td_plant.h"
#include "orig/td_zombie.h"

/* v197：每格每槽的「血量分段产阳光」状态。原作挂在 ProduceComponent 实例里
 * （hpNext / hpNextInterval / num），移植版没有组件实例，用一张与植物池同形的
 * 私有表代替，izm_init_level() 每关清零。不放进 Game/Plant 结构体，是为了
 * 不碰多实例并行开发共用的核心结构。
 * 维度必须用 GRID_MAX_ROWS / GRID_MAX_COLS 这对**编译期**上限：
 * COLS 是 battle_grid_cols() 运行时值，拿它做静态数组维度会变成 VLA，
 * GCC 报 "variably modified at file scope"。遍历时仍用运行时 COLS。 */
typedef struct {
	int   seen;      /* 这一槽登记过产阳光植物 */
	int   type;      /* 复查槽位复用：type 变了必须重新初始化 */
	float hp_next;   /* 下一条血量阈值，对应原作 hpNext */
	float step;      /* max_hp / 6，对应原作 hpNextInterval */
	int   num;       /* 每次产量（含成长后的 sun_after） */
} IzmProdSlot;
static IzmProdSlot s_prod[GRID_MAX_ROWS][GRID_MAX_COLS][TD_SLOT_COUNT];

/* v274：无尽关要在「吃光一轮」的那一刻重新铺阵，而 izm_init_level 的
 * IzmEffects 是 battle.c 传进来的栈上临时量。这里留一份副本给
 * izm_next_stage() 用（同一时刻只会有一场战斗，与 s_prod 同口径）。 */
static const IzmLevel *s_cfg;
static IzmEffects s_fx;
/* v274：无尽关「清掉第一轮」的一次性标记，与生存模式的
 * g_surv_first_clear 同口径 —— 无尽没有终局，但通关徽章要有个上报时机。 */
static int s_endless_first_clear;

/* ------------------------------------------------------------- 查表 ---- */

const IzmLevel *izm_level(const char *name) {
	if (!name) return 0;
	for (int i = 0; i < IZM_LEVEL_COUNT; ++i)
		if (!strcmp(IZM_LEVELS[i].level, name)) return &IZM_LEVELS[i];
	return 0;
}

int izm_level_index(const char *name) {
	if (!name) return -1;
	for (int i = 0; i < IZM_LEVEL_COUNT; ++i)
		if (!strcmp(IZM_LEVELS[i].level, name)) return i;
	return -1;
}

int izm_is_mode(const char *name) {
	return izm_level(name) ? 1 : 0;
}

/* 预置植物名 -> TD_PLANTS 的 1-based 下标（battle_actions_preplant 的口径）。
 * 数据表里保留配置名而不是数字下标，是为了不把 td_plant.h 的行序烘死：
 * 那张表是正式源码、会随手工修正增删，运行时查名字永远对得上。 */
int izm_plant_type(const char *name) {
	if (!name || !*name) return 0;
	for (int i = 0; i < TD_PLANT_COUNT; ++i)
		if (!strcmp(TD_PLANTS[i].saveName, name)) return i + 1;
	return 0;
}

/* 僵尸卡名 -> TD_ZOMBIE_DEFS 下标。td_zombie_find 自带「剥装饰层」别名
 * （ZombieNormalSpecialHelmet / ZombiePogoBucket 这类 IZM 变体都能落回本体），
 * 最后兜底 ZombieNormal，与波次出怪同一口径。 */
int izm_zombie_type(const char *name) {
	if (!name || !*name) return 0;
	const TowerDefenseZombieDef *d = td_zombie_find(name);
	if (!d) return 0;
	int i = (int)(d - TD_ZOMBIE_DEFS);
	return (i >= 0 && i < TD_ZOMBIE_DEF_COUNT) ? i : 0;
}

/* 原版 Lawn/Plant.cpp::GetCost() 的僵尸卡部分逐条照抄（IZ 关直接吃这张表）。
 * 旧实现按本体 hp 现算「50 + hp/20」，同一只僵尸和原作差出一截：
 * 路障在原版 75，按血量算成 68；橄榄球 175，算成 60；舞王 350，算成 60。 */
static const struct { const char *name; int cost; } IZM_CARD_COST[] = {
	{ "ZombieNormal",           50 },
	{ "ZombieImp",              50 },   /* 小鬼 50 */
	{ "ZombieNormalCone",       75 },   /* 路障 75 */
	{ "ZombiePolevaulter",      75 },   /* 撑杆 75 */
	{ "ZombieNormalScreendoor", 100 },  /* 铁门 100 */
	{ "ZombieNormalBucket",     125 },  /* 铁桶 125 */
	{ "ZombieDigger",           125 },  /* 矿工 125 */
	{ "ZombieBungi",            125 },  /* 蹦极 125 */
	{ "ZombieLadder",           150 },  /* 梯子 150（不是 100） */
	{ "ZombieBalloon",          150 },  /* 气球 150 */
	{ "ZombieFootball",         175 },  /* 橄榄球 175 */
	{ "ZombieZamboni",          175 },  /* 冰车 175（原版 SEED_ZOMBONI） */
	{ "ZombiePogo",             200 },  /* 跳跳 200 */
	{ "ZombieGargantuar",       300 },  /* 巨人 300 */
	{ "ZombieDancer",           350 },  /* 舞王 350 */
};

static int izm_card_cost(const char *name, int ztype) {
	for (int i = 0; i < (int)(sizeof(IZM_CARD_COST) / sizeof(IZM_CARD_COST[0])); ++i)
		if (name && !strcmp(IZM_CARD_COST[i].name, name)) return IZM_CARD_COST[i].cost;
	/* 表外（杂交卡 / 万一拼错）：退回按血脂近似，至少不会变成 0 价。 */
	float hp = TD_ZOMBIE_DEFS[ztype].hp;
	int cost = (int)(50.0f + hp / 20.0f);
	if (cost < 50) cost = 50;
	if (cost > 350) cost = 350;
	return cost;
}

/* ------------------------------------------------- 预置阵（原作随机铺）---- */

/* 用战斗主 RNG（world->rng_state，和出怪同一条 LCG），这样阵形也是
 * 断点续玩状态的一部分，不会因为读档而和画面上的植物对不上。 */
static unsigned izm_rnd(Game *w) {
	w->rng_state = w->rng_state * 1103515245u + 12345u;
	return (w->rng_state >> 16) & 0x7FFF;
}
static int izm_rand_range(Game *w, int a, int b) {
	if (b <= a) return a;
	return a + (int)(izm_rnd(w) % (unsigned)(b - a + 1));
}
static int izm_clampi(int v, int lo, int hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

/* CanPlantAt 的本移植版：格子上没有任何槽位的植物就算空。
 * IZ 关的预置植物全占地面槽，判全部槽位比只判 GROUND 更保守，也不会
 * 误把花盆之类的挂载槽当成空。 */
static int izm_cell_empty(const Game *w, int r, int c) {
	if (r < 0 || r >= GRID_MAX_ROWS || c < 0 || c >= GRID_MAX_COLS) return 0;
	for (int s = 0; s < TD_SLOT_COUNT; ++s)
		if (w->plants[r][c][s].used) return 0;
	return 1;
}

/* 原作 IZombiePlacePlants：坚果墙与火炬树桩只出现在最右 3 列
 * （`aColumns - aCol <= 3`）。其余植物没有这条限制。 */
static int izm_right_three_only(int type) {
	const char *n = TD_PLANTS[type - 1].saveName;
	return !strcmp(n, "PlantWallnut") || !strcmp(n, "PlantTorchwood");
}

/* 原作 IZombiePlacePlants(seed, count, row)：
 *   · 候选格 = row 范围内、0..cols-1 列、当前为空、（坚果/火炬）且在最右 3 列；
 *   · 每次从剩余候选里均匀抽一格，抽到就把它的权重置 0（这里用「换到末尾」
 *     实现，等价于原作 TodWeightedGridArray 的 mWeight=0）。
 * 顺序敏感：先铺的占格会让后面的候选变少，所以 pre[] 必须按原版调用序排。 */
#define IZM_MAX_CAND (GRID_MAX_ROWS * GRID_MAX_COLS)
static void izm_place_random(Game *w, const IzmEffects *fx, int type,
                             int count, int row, int cols) {
	if (!fx || !fx->spawn_plant || count <= 0) return;
	int r0 = (row < 0) ? 0 : row;
	int r1 = (row < 0) ? w->rows - 1 : row;
	int right3 = izm_right_three_only(type);
	int cc[IZM_MAX_CAND], rr[IZM_MAX_CAND], n = 0;
	for (int r = r0; r <= r1 && r < GRID_MAX_ROWS; ++r) {
		for (int c = 0; c < cols && c < COLS && c < GRID_MAX_COLS; ++c) {
			if (right3 && cols - c > 3) continue;
			if (!izm_cell_empty(w, r, c)) continue;
			if (n < IZM_MAX_CAND) { cc[n] = c; rr[n] = r; ++n; }
		}
	}
	if (count > n) count = n;
	for (int i = 0; i < count; ++i) {
		int k = (int)(izm_rnd(w) % (unsigned)(n - i));
		int c = cc[k], r = rr[k];
		cc[k] = cc[n - 1 - i]; rr[k] = rr[n - 1 - i];
		if (izm_cell_empty(w, r, c)) fx->spawn_plant(w, type, r, c);
	}
}

/* 照 IZM_LEVELS[].pre 顺序铺：count==0 是钉死格，count>0 是随机铺。 */
static void izm_apply_formation(Game *w, const IzmLevel *cfg, const IzmEffects *fx) {
	if (!cfg || !fx || !fx->spawn_plant) return;
	for (int i = 0; i < cfg->pre_count; ++i) {
		const IzmPlantSpec *sp = &cfg->pre[i];
		int t = izm_plant_type(sp->plant);
		if (t <= 0) continue;
		if (sp->count <= 0) {
			if (sp->row >= 0 && sp->col >= 0 && izm_cell_empty(w, sp->row, sp->col))
				fx->spawn_plant(w, t, sp->row, sp->col);
		} else {
			izm_place_random(w, fx, t, sp->count, sp->row, cfg->plant_cols);
		}
	}
}

/* 原作 IZombieInitLevel 的 GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS 分支：
 * 先铺 8 株产脑植物（向日葵 + 小喷菇，随轮次越来越多小喷菇），
 * 再按 aFormationHit 抽一个阵型；第 0 轮只出基础阵（不打额外阵型）。 */
static void izm_endless_formation(Game *w, const IzmLevel *cfg, const IzmEffects *fx) {
	if (!w || !cfg || !fx || !fx->spawn_plant) return;
	int stage = w->izm_stage;
	int puff;
	if (stage == 0) puff = 0;
	else if (stage == 1) puff = 1;
	else if (stage >= 10)
		puff = izm_rand_range(w, izm_clampi(2 + stage / 3, 2, 5),
		                         izm_clampi(3 + stage / 2, 2, 7));
	else
		puff = izm_rand_range(w, izm_clampi(2 + stage / 3, 2, 4),
		                         izm_clampi(3 + stage / 2, 2, 6));
	int sun = 8 - puff;
#define IZM_P(name, cnt, row) do { int t_ = izm_plant_type(name); \
		if (t_ > 0) izm_place_random(w, fx, t_, (cnt), (row), cfg->plant_cols); } while (0)
	IZM_P("PlantSunFlower", sun, -1);
	IZM_P("PlantPuffShroom", puff, -1);

	if (izm_rand_range(w, 0, 4) == 0 && stage >= 1) {
		switch (izm_rand_range(w, 0, 4)) {
		case 0:  /* 输出阵 */
			IZM_P("PlantSnowPea", 9, -1);
			IZM_P("PlantSplitPea", 4, -1);
			IZM_P("PlantPeaShooter", 4, -1);   /* 原作 SEED_REPEATER = 双发射手 */
			break;
		case 1:  /* 爆炸阵 */
			IZM_P("PlantPotatoMine", 9, -1);
			IZM_P("PlantChomper", 8, -1);
			break;
		case 2:  /* 倾斜阵 */
			IZM_P("PlantCaltrop", 9, -1);
			IZM_P("PlantStarfruit", 8, -1);
			break;
		case 3:  /* 穿刺阵 */
			IZM_P("PlantFumeShroom", 9, -1);
			IZM_P("PlantMagnetsShroom", 8, -1);
			break;
		default: /* 回复阵 */
			IZM_P("PlantScaredyShroom", 12, -1);
			IZM_P("PlantSunFlower", 5, -1);
			break;
		}
	} else {
		switch (izm_rand_range(w, 0, 5)) {
		case 0: case 1: case 2:  /* 综合阵 */
			IZM_P("PlantWallnut", 1, -1);
			IZM_P("PlantTorchwood", 1, -1);
			IZM_P("PlantPotatoMine", 1, -1);
			IZM_P("PlantChomper", 2, -1);
			IZM_P("PlantPeaShooterSingle", 1, -1);
			IZM_P("PlantSplitPea", 1, -1);
			IZM_P("PlantCornpult", 1, -1);
			IZM_P("PlantThreePeater", 1, -1);
			IZM_P("PlantSnowPea", 1, -1);
			IZM_P("PlantSquash", 1, -1);
			IZM_P("PlantFumeShroom", 1, -1);
			IZM_P("PlantUmbrellaleaf", 1, -1);
			IZM_P("PlantStarfruit", 1, -1);
			IZM_P("PlantMagnetsShroom", 1, -1);
			IZM_P("PlantCaltrop", 2, -1);
			break;
		case 3: case 4:  /* 控制阵 */
			IZM_P("PlantTorchwood", 1, -1);
			IZM_P("PlantSplitPea", 3, -1);
			IZM_P("PlantPeaShooter", 1, -1);
			IZM_P("PlantCornpult", 3, -1);
			IZM_P("PlantThreePeater", 1, -1);
			IZM_P("PlantSnowPea", 3, -1);
			IZM_P("PlantUmbrellaleaf", 1, -1);
			IZM_P("PlantMagnetsShroom", 1, -1);
			IZM_P("PlantCaltrop", 3, -1);
			break;
		default:  /* 即死阵 */
			IZM_P("PlantPotatoMine", 4, -1);
			IZM_P("PlantChomper", 3, -1);
			IZM_P("PlantSquash", 3, -1);
			IZM_P("PlantFumeShroom", 4, -1);
			IZM_P("PlantCaltrop", 3, -1);
			break;
		}
	}
#undef IZM_P
}

/* ------------------------------------------------------------- 开局 ---- */

void izm_init_level(Game *world, const char *level, const IzmEffects *fx) {
	const IzmLevel *cfg = izm_level(level);
	if (!world || !cfg) return;

	world->izm_mode = 1;
	world->izm_stripe = cfg->stripe;
	/* v274：无尽标记与轮次（原版 mSurvivalStage，0 起）。 */
	world->izm_endless = cfg->endless;
	world->izm_stage = 0;
	s_endless_first_clear = 0;
	s_cfg = cfg;
	if (fx) s_fx = *fx; else memset(&s_fx, 0, sizeof(s_fx));
	/* 上一关残留的血量分段状态必须清干净，否则新关第一株产阳光植物会
	 * 继承旧的 hp_next，开局就白吐一串脑子。 */
	memset(s_prod, 0, sizeof(s_prod));
	/* IZM 的 Sun.Begin 就是初始脑子；10 关 Sun.Open 全 false（原作 IZ 关
	 * 也不天降阳光，钱只来自啃植物掉的脑子）。 */
	world->sun = (float)cfg->begin;

	/* 原作 BrainInit()：lineUse 的每一行在最左端放一个脑子，吃光即胜。 */
	world->izm_brain_mask = 0u;
	int rows = world->rows;
	if (rows > MAX_ROWS) rows = MAX_ROWS;
	for (int r = 0; r < rows; ++r) world->izm_brain_mask |= (1u << r);
	world->izm_brain_total = rows;
	world->izm_brain_eaten = 0;
	/* v276：上一关残留的「被啃进度 / 受击闪白」必须清干净，
	 * 否则新关第一行脑子一进场就带着半截进度、或者一直白着。 */
	memset(world->izm_brain_eat, 0, sizeof(world->izm_brain_eat));
	memset(world->izm_brain_flash, 0, sizeof(world->izm_brain_flash));
	world->izm_fail_grace = IZM_FAIL_GRACE_SEC;

	/* 没有割草机：僵尸走到最左端是吃脑子，不是被推车拦 / 判负。 */
	for (int r = 0; r < MAX_ROWS; ++r) {
		world->mower_alive[r] = 0;
		world->mower_running[r] = 0;
	}

	/* 关卡预置植物阵（敌方火力）：v274 起照原版 IZombieInitLevel 现铺 ——
	 * 固定格先钉死，再按 count 随机铺（列数、行限制、坚果/火炬只进最右 3 列
	 * 都由 battle_izm.c 的 izm_place_random 复刻）。无尽关没有静态阵，
	 * 改由 izm_endless_formation() 按轮次生成。 */
	if (cfg->endless) izm_endless_formation(world, cfg, &s_fx);
	else izm_apply_formation(world, cfg, &s_fx);

	/* 预设僵尸卡槽（SeedBank.Method=Preset，不进选卡界面）。
	 * zombie_type>0 走 battle_actions.c 的僵尸卡分支；once=0 让卡可重复使用，
	 * 限制只来自脑子与 cd（ColdDownUse=false 的关卡 cd_max=0，可连放）。 */
	int n = cfg->card_count;
	if (n > MAX_SEED_CARDS) n = MAX_SEED_CARDS;
	for (int i = 0; i < n; ++i) {
		Seed *sd = &world->seeds[i + 1];
		memset(sd, 0, sizeof(*sd));
		int zt = izm_zombie_type(cfg->cards[i]);
		sd->plant_type = 1;             /* 占位：只用于卡框 / 槽位 */
		sd->zombie_type = zt + 1;       /* 0 = 普通植物卡 */
		sd->cost = sd->base_cost = izm_card_cost(cfg->cards[i], zt);
		sd->cd_max = cfg->cd_use ? IZM_CARD_CD_SEC : 0.0f;
		sd->cd = 0.0f;
		sd->once = 0;
	}
	world->seed_count = n;
	world->selected = 0;
	world->card_focus = 0;
	world->izm_plant_alive = 0;   /* 由 izm_tick 每帧统计；不参与经济 */
}

/* ------------------------------------------------------------- 落点 ---- */

int izm_can_place(const Game *world, int row, int col) {
	if (!world || !world->izm_mode) return 1;
	if (row < 0 || row >= world->rows) return 0;
	if (col < 0 || col >= COLS) return 0;
	/* 原作 PacketPickControl.cs:311-331：僵尸卡要求
	 * cell.gridPos.X (1-based) > stripeRow；左侧是关卡预置植物阵。 */
	if (col + 1 <= world->izm_stripe) return 0;
	return 1;
}

/* --------------------------------------------------------- 吃脑子 ---- */

int izm_brain_alive(const Game *world, int row) {
	if (!world || row < 0 || row >= MAX_ROWS) return 0;
	return (world->izm_brain_mask & (1u << row)) ? 1 : 0;
}

void izm_on_zombie_house(Game *world, Zombie *z) {
	if (!world || !z || !world->izm_mode) return;
	int row = z->row;
	/* 原作 ZombieEnterHouse()：!hypnoses 且该行仍有脑子 -> brain.Destroy()，
	 * 播 "Chomp"；脑子已吃光的行，僵尸进屋什么都不做、直接淡出。
	 * v276：这条路现在只是**兜底** —— 会啃的僵尸早在 izm_brain_reach()
	 * 触发时就停在脑子前啃完了。走到这儿还带着脑子的只有不啃东西的类型
	 * （巨人/车类：原作走 IZombieSquishBrain 压扁；飞行类：原版会先落地）。 */
	if (izm_brain_alive(world, row)) {
		world->izm_brain_mask &= ~(1u << row);
		world->izm_brain_eaten++;
		world->izm_brain_eat[row] = 0.0f;
		world->izm_brain_flash[row] = 0.0f;
		audio_sfx_play("Chomp");
	}
	/* 原作 enterHouseFadeDuration=1.0 淡出再 Destroy；这里直接出池，
	 * 否则残留僵尸会一直顶着 zombie_alive_count，CheckFail 永远不成立。 */
	z->used = 0;
}

/* ---- v276：脑子是「可以被吃」的目标 -------------------------------------
 * 原作 Lawn/Challenge.cpp:4918 IZombieGetBrainTarget()：
 *   Rect aZombieRect = theZombie->GetZombieAttackRect();
 *   if (aZombieRect.mX > 20) return nullptr;           // 还没够到房子那边
 *   return GetGridItemAt(GRIDITEM_IZOMBIE_BRAIN, 0, row);
 * 排除项（同函数 + Zombie::CheckIfPreyCaught）：BUNGEE、掉头走（被魅惑）、
 * 巨人 / 冰车（不在 CheckIfPreyCaught 的啃食列表里，走 Smash 分支）。
 *
 * 脑子血量口径见 Lawn/Challenge.cpp:4570 与 Zombie.h:30：
 *   mGridItemCounter = 70，每 TICKS_BETWEEN_EATS(=4) tick 减 1（100Hz）
 *   -> 70 × 0.04s = 2.8 秒啃完，然后 SOUND_GULP + GridItemDie()。 */
/* 脑子的屏幕中心 x。渲染（battle_render.c draw_izm_field）与
 * 「够不够得着」必须用同一套坐标，否则会出现「看着咬到了、判定没到」。 */
float izm_brain_cx(void) {
	return W2SX(MOWER_WORLD_X) - S(20.0f) + S(39.0f);
}

void izm_brain_flash_hit(Game *world, int row) {
	if (!world || row < 0 || row >= MAX_ROWS) return;
	world->izm_brain_flash[row] = IZM_BRAIN_FLASH_SEC;
}

int izm_brain_reach(const Game *world, const Zombie *z) {
	if (!world || !z || !world->izm_mode) return 0;
	if (z->row < 0 || z->row >= world->rows) return 0;
	if (!izm_brain_alive(world, z->row)) return 0;
	if (z->hypno) return 0;          /* 被魅惑 = 掉头向右，原作 IsWalkingBackwards */
	if (z->air) return 0;            /* 气球还在飞：原版落地后才啃 */
	const TowerDefenseZombieDef *zd = &TD_ZOMBIE_DEFS[z->type];
	if (zd->behave & TD_ZBF_SMASH) return 0;    /* 巨人：走 Smash，不啃 */
	if (td_zombie_is_vehicle(zd)) return 0;     /* 冰车：原作不在啃食列表里 */
	/* 僵尸前缘 = 锚点左移 24（与 battle_zombies.c::zombie_find_plant 的
	 * 「z->x - 24 对 cx + 26」接触口径同源）。脑子贴图 36x35 world，
	 * 半宽 ≈ 16 屏幕像素，这里再压进 4px 让嘴真的搭在脑子上。 */
	return (z->x - 24.0f <= izm_brain_cx() + 20.0f) ? 1 : 0;
}

int izm_eat_brain(Game *world, Zombie *z, float dt) {
	if (!izm_brain_reach(world, z)) return 0;
	int row = z->row;
	float *prog = &world->izm_brain_eat[row];
	if (dt > 0.0f) *prog += dt / IZM_BRAIN_EAT_SEC;
	if (*prog >= 1.0f) {
		/* 原作 IZombieEatBrain()：counter 归零 -> PlaySample(SOUND_GULP)
		 * -> GridItemDie() -> IZombieScoreBrain()（分数 +1，满分行则胜利）。 */
		world->izm_brain_mask &= ~(1u << row);
		world->izm_brain_eaten++;
		world->izm_brain_flash[row] = 0.0f;
		*prog = 0.0f;
		audio_sfx_play("Gulp");
	}
	return 1;
}

/* ------------------------------------------------------------- 推进 ---- */

/* 原作 ProduceComponent.CreateSunChunks()：一次产量超过 50 拆成多颗，每颗
 * 都能单独点击收集。掉落位置按格位做确定性抖动，避免一株一次吐一串全重叠。 */
static void izm_drop_brain_sun(Game *w, int r, int c, int s, int num) {
	float x = cell_cx(c) + (float)(((r * 31 + c * 17 + s * 7) % 17) - 8);
	float y = cell_cy(r) - 10.0f;
	int k = 0;
	while (num > 50) {
		battle_world_spawn_brain_sun(w, x + (float)(k++ * 8), y, 50);
		num -= 50;
	}
	if (num > 0)
		battle_world_spawn_brain_sun(w, x + (float)(k * 8), y, num);
}

/* 登记 / 刷新一槽「按血量分段产阳光」的状态。返回 0 = 本槽不参与。
 * 原作这套状态挂在 ProduceComponent 实例上（hpNext / hpNextInterval / num）。 */
static int izm_prod_slot(IzmProdSlot *st, const Plant *p) {
	if (!p->used || p->type < 1 || p->type > TD_PLANT_COUNT) {
		memset(st, 0, sizeof(*st));
		return 0;
	}
	const TowerDefensePlantRow *d = &TD_PLANTS[p->type - 1];
	/* 只有本来带 ProduceComponent 的植物才参与。普通豌豆射手 / 坚果
	 * 被啃光也不会吐脑子 —— 这正是「向日葵被啃才产阳光」的边界。 */
	if (d->produceInterval <= 0.0f || d->sunNum <= 0) {
		memset(st, 0, sizeof(*st));
		return 0;
	}
	float step = p->max_hp / (float)IZM_HEALTH_SEGMENTS;
	if (step <= 0.0f) {
		memset(st, 0, sizeof(*st));
		return 0;
	}
	int num = d->sunNum;
	/* 成长后的产量与 battle_plants.c 定时产用的同一张 pb_grow 表。 */
	if (p->grown) {
		PbGrow gw;
		if (pb_grow(p->type, &gw) && gw.sun_after >= 0) num = gw.sun_after;
	}
	if (!st->seen || st->type != p->type) {
		st->seen = 1;
		st->type = p->type;
		st->hp_next = p->max_hp - step;   /* 满血 - 一段 */
	}
	st->step = step;
	st->num = num;
	return 1;
}

void izm_tick(Game *world, float dt) {
	if (!world || !world->izm_mode || world->state != ST_PLAY) return;
	if (world->izm_fail_grace > 0.0f) {
		world->izm_fail_grace -= dt;
		if (world->izm_fail_grace < 0.0f) world->izm_fail_grace = 0.0f;
	}

	int rows = world->rows;
	if (rows > MAX_ROWS) rows = MAX_ROWS;
	/* v276：脑子受击叠加白逐帧衰减（原作 UpdateBrain 每 tick 减 1）。 */
	for (int r = 0; r < rows; ++r) {
		if (world->izm_brain_flash[r] <= 0.0f) continue;
		world->izm_brain_flash[r] -= dt;
		if (world->izm_brain_flash[r] < 0.0f) world->izm_brain_flash[r] = 0.0f;
	}
	int alive = 0;
	for (int r = 0; r < rows; ++r)
		for (int c = 0; c < COLS; ++c)
			for (int s = 0; s < TD_SLOT_COUNT; ++s) {
				Plant *p = &world->plants[r][c][s];
				IzmProdSlot *st = &s_prod[r][c][s];
				if (p->used) ++alive;

				if (!p->used) {
					/* 原作 ProduceComponent.FlushAuthoritativePreDestroyProduction()：
					 * 植物死亡时把剩余血量分段一次性补齐，否则啃到最后一口
					 * 反而拿不到那几颗脑子。emitEvent=false，纯掉落物。 */
					if (st->seen) {
						int guard = 0;
						while (st->hp_next >= 0.0f && st->step > 0.0f &&
						       guard < IZM_HEALTH_SEGMENTS) {
							st->hp_next -= st->step;
							izm_drop_brain_sun(world, r, c, s, st->num);
							++guard;
						}
						memset(st, 0, sizeof(*st));
					}
					continue;
				}

				if (!izm_prod_slot(st, p)) continue;
				/* 原作 ProcessHealthProduction()：hitpoints 每跨过一条 hpNext
				 * 就产一次，maxCatchUpProductions=1（单帧最多补一次）。
				 * 这里只掉 BrainSun 掉落物、**绝不碰 world->sun**：
				 * BrainSunDropItemHandler.cs 要玩家点一下才入账。 */
				if (p->hp <= st->hp_next && st->step > 0.0f) {
					st->hp_next -= st->step;
					izm_drop_brain_sun(world, r, c, s, st->num);
				}
			}
	world->izm_plant_alive = alive;   /* 仅统计，不再参与经济 */
}

/* ------------------------------------------------------------- 胜负 ---- */

int izm_win(const Game *world) {
	if (!world || !world->izm_mode) return 0;
	/* 原作 CheckFinal()：TryGetFirstAliveBrain() 为假即通关。 */
	return world->izm_brain_total > 0 &&
	       world->izm_brain_eaten >= world->izm_brain_total;
}

int izm_check_fail(const Game *world) {
	if (!world || !world->izm_mode || world->state != ST_PLAY) return 0;
	if (world->izm_fail_grace > 0.0f) return 0;
	/* 原作 CheckFail() 开头就查场上所有掉落物组（Sun / BrainSun /
	 * JalapenoSun / QXSun）：地上还有能捡的脑子，就还有翻盘的钱，不能判负。
	 * 移植版这些全部落在同一个 suns 池里。 */
	for (int i = 0; i < SUN_POOL_MAX; ++i)
		if (world->suns[i].used) return 0;
	/* 原作 CheckFail() 六条全过才判负，这里保留与本移植版相关的两条：
	 * 场上还有僵尸 -> 不判负；买得起任何一张卡 -> 不判负。
	 * （传送带 / 弹坑复活僵尸在 IZM 关都不存在。） */
	if (world->zombie_alive_count > 0) return 0;
	for (int i = 0; i < world->seed_count && i < MAX_SEED_CARDS; ++i) {
		const Seed *sd = &world->seeds[i + 1];
		if (sd->zombie_type <= 0) continue;
		if ((float)sd->cost <= world->sun) return 0;
	}
	return 1;
}

/* ------------------------------------------------------------- 无尽 ---- */

int izm_endless(const Game *world) {
	return world && world->izm_mode && world->izm_endless;
}

/* 原作 I,Zombie Endless 每轮清空重来：Board::InitLevel() 会重新跑一次
 * IZombieInitLevel()（新阵型、新脑子、mSunMoney 回 150），旧盘上的植物 /
 * 僵尸 / 掉落物全部消失。这里照同口径整盘重置。
 * 调用点在 battle_world.c 的结算分支：只有「吃光一轮脑子」才会进这里。 */
void izm_next_stage(Game *world) {
	if (!izm_endless(world) || !s_cfg) return;

	/* 清场：植物 / 僵尸 / 子弹 / 阳光（含未捡的脑子）全部回池。
	 * 先清植物再清 s_prod —— 顺序反了的话，下一帧 izm_tick 看到
	 * used=0 却还留着 seen 的槽，会把剩余血量段一次性补成一串脑子。 */
	for (int i = 0; i < ZOMBIE_COUNT; ++i) world->zombies[i].used = 0;
	for (int i = 0; i < BULLET_COUNT; ++i) world->bullets[i].used = 0;
	for (int i = 0; i < SUN_POOL_MAX; ++i) world->suns[i].used = 0;
	for (int r = 0; r < GRID_MAX_ROWS; ++r)
		for (int c = 0; c < GRID_MAX_COLS; ++c)
			for (int s = 0; s < TD_SLOT_COUNT; ++s)
				world->plants[r][c][s].used = 0;
	memset(s_prod, 0, sizeof(s_prod));
	world->zombie_alive_count = 0;
	world->izm_plant_alive = 0;

	/* 脑子重新铺满、钱回到开局值（原版每轮 InitLevel 都重置 mSunMoney=150）。 */
	int rows = world->rows;
	if (rows > MAX_ROWS) rows = MAX_ROWS;
	world->izm_brain_mask = 0u;
	for (int r = 0; r < rows; ++r) world->izm_brain_mask |= (1u << r);
	world->izm_brain_total = rows;
	world->izm_brain_eaten = 0;
	memset(world->izm_brain_eat, 0, sizeof(world->izm_brain_eat));
	memset(world->izm_brain_flash, 0, sizeof(world->izm_brain_flash));
	world->izm_fail_grace = IZM_FAIL_GRACE_SEC;
	world->sun = (float)s_cfg->begin;

	/* 卡冷却一并清零：原版每轮都是全新的 SeedBank，没有上一轮残留的冷却。 */
	for (int i = 0; i < world->seed_count && i < MAX_SEED_CARDS; ++i)
		world->seeds[i + 1].cd = 0.0f;

	world->izm_stage++;
    achievements_endless_round(0,world->izm_stage);
	/* 第一轮清掉 = 这一关算「通关」（之后继续循环，与原版一样没有终局）。 */
	if (world->izm_stage == 1) s_endless_first_clear = 1;
	izm_endless_formation(world, s_cfg, &s_fx);
}

int battle_izm_take_first_clear(void) {
	int f = s_endless_first_clear;
	s_endless_first_clear = 0;
	return f;
}
