#include "plant_sprite.h"
#include "battle_achievements.h"
#include "battle_night_rules.h"
#include <string.h>
#include <stdio.h>
#include "battle_actions.h"
#include "audio_sfx.h"
#include "battle_geometry.h"
#include "battle_plants.h"   /* v91 battle_cannon_ready() 就绪判定（inline，无链接依赖） */
#include "battle_plant_life.h" /* v111 统一销毁入口 */
#include "plant_behavior.h"
#include "battle_tutorial.h"  /* v224：1-5 铲子教程计数 */
#include "battle_common.h"
#include "battle_render.h"   /* v115 PACKET_CARD_HIT_RADIUS：绘制放大 50%，拾取同步 */
#include "battle_map.h"      /* 水池行判定（种植限制） */
#include "battle_field_stripe.h"
#include "orig/td_preplant.h" /* 关卡预置植物表（gen_levels.py 生成） */
#include "gameplay/challenge_wave.h"  /* v129：魅惑僵尸卡配置 */

/* v129：由 battle.c 在 battle_set_seeds() 里挂上。 */
BattleSpawnAllyFn battle_actions_spawn_ally = 0;
#include "battle_world.h"    /* v74 墓碑占位判定 */
#include "battle_zombies.h"  /* v190 铲坑洞 -> 立即塌陷放出僵尸 */
#include "battle_vase.h"     /* v165 罐子占格（砸罐子关） */
#include "battle_hammer.h"   /* v167 锤僵尸：✕ 键在光标处挥锤 */
#include "battle_izm.h"      /* v193 我是僵尸：僵尸卡落点限制在分界列右侧 */
#include "shop_rules.h"
#include "battle_nut_bandage.h"
#include "orig/td_challenge_levels.h"   /* 挑战关预置花盆 */
#include "orig/td_minigame_levels.h"    /* 小游戏关预置（287 个） */
#include "orig/td_preplant_extra.h"    /* v133：Feature[] 新格式关卡预置 */

/* v92：模仿卡种下时先长成模仿者本体，这里按名字取它的 type。
 * 主表顺序会在生成脚本重跑后变化，所以缓存一次而不是写死下标。 */
static int imitater_base_type(void) {
    static int cached = -1;
    if (cached < 0) {
        cached = 0;
        for (int i = 0; i < TD_PLANT_COUNT; i++)
            if (!strcmp(TD_PLANTS[i].saveName, "PlantLmitater")) { cached = i + 1; break; }
    }
    return cached;
}

/* ---- v222 紫卡替换的跨代状态继承 ---------------------------------------
 * 维护者 2026-11-11：「紫卡替换植物时候不会继承前面的植物状态，比如忧郁菇
 * 不会继承睡觉的大喷菇。」
 *
 * 两条落位路径都用 memset 把槽位整块清零（槽位复用必须清，见
 * plant_place_init 顶上的注释），替换型种植因此连底座的**状态**一起抹掉了：
 *   · 白天睡着的大喷菇升成忧郁菇 —— 忧郁菇自己不在 SLEEP_PLANTS[] 里
 *     （它的 pck 资源没有 sleep 剪辑，tools/check_v127.py 逐条对过账），
 *     于是这次升级反而把它「叫醒」了；
 *   · 反过来，被咖啡豆唤醒的大喷菇升级后，on_placed 那道会按新株规则重跑
 *     plant_apply_day_sleep()，又睡回去 —— 场上唯一能清 asleep 的入口
 *     plant_wake_one() 的结果被一次升级无声撤销。
 *
 * 口径：替换时继承「格子上那株的状态」，不继承「那株自己的进度」——
 *   asleep / hypno_sleep            睡眠（白天蘑菇 / 催眠永久沉睡）
 *   freeze / cold_t / cold_weak_t   冻结与深寒（按剩余秒数带过去）
 * 血量、成长、各攻击计时、亡语阶段仍是新株自己的初值：原作替换出来的
 * 是一株满血的新植物，不是旧植物的延续。
 *
 * 恢复点必须在落位入口（on_placed）**之后**：那里会按新株自己的规则重算
 * 一遍白天睡眠，先恢复会被它覆盖。
 *
 * 金卡（sd->gold > 0）不继承 —— 金卡 spawnEvent 自带 WakeUp，「落位即醒」
 * 正是它存在的意义（battle_plants_on_placed 里唯一保留的例外）。
 */
typedef struct {
    int   asleep, hypno_sleep;
    /* v340：cold_guard_t 一起带过去 —— 替换/升级不能把免疫窗口抹掉。 */
    float freeze, cold_t, cold_weak_t, cold_guard_t, night_frost_t;
} PlantCarryState;

/* 槽位空着（不是替换）时返回 0，调用方据此跳过恢复。 */
static int plant_carry_take(const Plant *old, PlantCarryState *st) {
    if (!old || !st || !old->used) return 0;
    st->asleep      = old->asleep;
    st->hypno_sleep = old->hypno_sleep;
    st->freeze      = old->freeze;
    st->cold_t      = old->cold_t;
    st->cold_weak_t = old->cold_weak_t;
    st->cold_guard_t = old->cold_guard_t;
    st->night_frost_t = old->night_frost_t;
    return 1;
}

static void plant_carry_apply(Plant *p, const PlantCarryState *st, int ok) {
    if (!ok || !p || !p->used || !st) return;
    p->asleep      = st->asleep;
    p->hypno_sleep = st->hypno_sleep;
    /* A sleep-immune upgrade should not inherit environmental night sleep.
     * Preserve hypnotist sleep and Sun Peashooter's separate charging sleep. */
    /* v318：与 battle_plants_dark_sleep 同口径 —— 天亮后不再按夜晚处理搬运。 */
    if(battle_map_is_night(g_level) && battle_night_darkness(g_level)>0 && !p->hypno_sleep &&
       !battle_plants_dark_sleep(g_level,p->type) &&
       strcmp(pdef(p->type)->saveName,"PlantSunPeashooter"))p->asleep=0;
    p->freeze      = st->freeze;
    p->cold_t      = st->cold_t;
    p->cold_weak_t = st->cold_weak_t;
    p->cold_guard_t = st->cold_guard_t;
    if (p->night_frost_t > 0.0f && st->night_frost_t != 0.0f)
        p->night_frost_t = st->night_frost_t;
}

/* 排山倒海（MiniGames_Level11_1..5）：种一株 -> 整列铺满同种植株。
 * 定义在 plant_place_init 之后（需要调用它），这里前置声明。 */
static void paishan_fill_column(BattleActions *ctx, int type, int r, int c);

static int plant_ok_level(const TowerDefenseLevelConfig *lv,int row) {
	if (!lv) return (row >= 0 && row < ROWS);
	/* 行数由地图决定（前院 5 / 后院 6）。plantMask 与 lineMask 一样按 5 行烘焙，
	 * 6 行地图多出的高位行（后院第 6 行）默认可用——否则最后一行种不了
	 * （原线只修了 line_ok，漏掉这张 plantMask，导致泳池关最后一行被拒）。 */
	int rc = battle_map_row_count(lv);
	if (row < 0 || row >= rc) return 0;
	unsigned m = lv->plantMask;
	if (m == 0) return 1;
	int bits = 0; unsigned mm = m; while (mm) { bits++; mm >>= 1; }
	if (rc > 5 && row >= bits) return 1;
	if (row >= 31) return 1;
	return (m >> row) & 1;
}
static int plant_ok(BattleActions *ctx,int row) {
	return plant_ok_level(ctx->level, row);
}

/* v221：算这一格的「种植地形条件」，把「护盾自己就是底座」这件事并进来。
 *
 * 猫窝是唯一会走到这里的植物：它以莲叶为底座、落位时把莲叶撤掉，所以
 * 落位之后这一格的原生 cond 又变回「水」，普通植物（要求草地/花盆/莲叶）
 * 反而种不进去 ——「里面可以种植别的植物」就落空了。凡是格子里站着
 * 「接替莲叶」的护盾（pb_shell_gives_lily_base），一律把水换成莲叶，
 * 与莲叶在场时的口径完全一致（pb_can_place 里那条
 * `(cond & WATER) && occupied&LILYPAD -> LILYPAD` 的同一换算）。 */
static unsigned cell_cond_for_plant(const Game *w, const TowerDefenseLevelConfig *lv,
                                    int r, int c) {
	unsigned cond = battle_map_cell_condition(lv, r, c);
	if (!(cond & MAP_COND_WATER)) return cond;
	if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return cond;
	const Plant *shell = &w->plants[r][c][TD_SLOT_SURROUND];
	if (!shell->used || shell->type < 1 || shell->type > TD_PLANT_COUNT) return cond;
	if (!pb_shell_gives_lily_base(shell->type)) return cond;
	/* v323（用户 2026-11-22）：「让猫窝里可以直接种水生植物和猫尾草」。
	 * 原来只把水换成莲叶 —— 陆生植物能种，但海蘑菇 / 缠绕海草这类
	 * gridMask 只有 0x08(WATER) 位的水生植物在猫窝里一律被拒；
	 * 猫尾草一族另有一道底座校验，见 shell_serves_as_lily_base()。
	 * 猫窝是「盛着水的窝」，水与莲叶两种支撑同时成立，故两位并给：
	 * 水生植物看 WATER 位，陆生植物看 LILYPAD 位，互不影响。 */
	return cond | MAP_COND_LILYPAD;
}

/* v323：猫窝接替莲叶之后，莲叶类升级植物（猫尾草一族）还要能种进猫窝里。
 *
 * 「底座存在」的校验（battle_actions_plant 的 has_base）只认 s_upgrade_base[]
 * 里的名字，而莲叶在猫窝落位那一刻就被 plant_destroy 掉了 —— 于是
 * 「猫窝里种不了传送猫尾草」。这里补一条等价认定：本格 SURROUND 槽站着
 * 「接替莲叶」的护盾（pb_shell_gives_lily_base），且这株升级植物的底座里
 * 有莲叶类，就算底座满足。猫窝留在 SURROUND 槽、不清不换，与莲叶并不同槽。
 *
 * 【别把猫窝登记进 s_upgrade_base[]】那张表的落位流程会把命中的底座
 * plant_destroy 掉（本文件末尾的 upg_bases 段），猫窝一旦被登记，
 * 种一株猫尾草就等于顺手把猫窝拆了。猫窝是接替者，不是被替换者。 */
static int shell_serves_as_lily_base(const Game *w, int r, int c,
                                     const char *const *bases, int n) {
	if (!w || !bases || n <= 0) return 0;
	if (r < 0 || r >= w->rows || c < 0 || c >= COLS) return 0;
	const Plant *shell = &w->plants[r][c][TD_SLOT_SURROUND];
	if (!shell->used || shell->type < 1 || shell->type > TD_PLANT_COUNT) return 0;
	if (!pb_shell_gives_lily_base(shell->type)) return 0;
	static const char *const LILIES[] = {
		"PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad"
	};
	for (int i = 0; i < n; ++i)
		for (unsigned k = 0; k < sizeof(LILIES) / sizeof(LILIES[0]); ++k)
			if (!strcmp(bases[i], LILIES[k])) return 1;
	return 0;
}

/* v210：两格植物「扩展格」的可种判定 —— 允许底座（花盆 / 莲叶）。
 *
 * 维护者 2026-11-11：「让两格植物可以种在花盆上」，并列举了
 * 草地|草地、花盆|草地、草地|花盆、花盆|花盆、莲叶|花盆 这些组合。
 *
 * 原作 extendGrid 覆盖的格子与本体格是同一株植物的两块地盘，两块地各自
 * 按**自己那格**的底座算地形：有花盆 -> 花盆格，水面有莲叶 -> 莲叶格。
 * 所以扩展格不能要求「必须全空」，而是：
 *   · 底座槽（POT / LILYPAD）不算占用；其余槽（主位 / 水生 / 漂浮 / 壳）
 *     有植物才算占用 —— 扩展格里不许再站第二株植物；
 *   · 有底座时地形条件按底座改写，且不再要求「可落地层」——
 *     花盆本来就能摆在屋顶瓦片上、莲叶本来就浮在水面上；
 *   · 没有底座时才走空地口径：非水面、有地面层、行掩码允许。
 * 墓碑 / 罐子 / 弹坑仍由调用方逐格检查，这里不重复。
 *
 * 本格（左格）不调它：本格走 pb_can_place()，那里已经处理
 * 「occupied 有 POT -> cond 改写成 MAP_COND_POT」「水面 + 莲叶 -> LILYPAD」。 */
static int span_cell_ok(BattleActions *ctx, int r, int cc, int type, int floating) {
	Game *w = ctx->world;
	int pot = 0, lily = 0, pot_water = 0;
	for (int s = 0; s < TD_SLOT_COUNT; ++s) {
		const Plant *q = &w->plants[r][cc][s];
		if (!q->used) continue;
		if (s == TD_SLOT_POT)     { pot = 1;  pot_water = pb_is_water_pot(q->type); continue; }
		if (s == TD_SLOT_LILYPAD) { lily = 1; continue; }
		return 0;   /* 主位 / 水生 / 漂浮 / 保护壳：扩展格不能再站第二株 */
	}
	if (battle_map_cell_plant_locked(ctx->level, r, cc)) return 0;
	int layers = battle_map_cell_layers(ctx->level, r, cc);
	/* 漂浮类与 pb_can_place() 的 AIR 分支同口径：只看该格有没有空中层。
	 * extendGrid 表里目前没有漂浮植物，这条是防以后加进来时落到「条件求交」上
	 * —— 漂浮植物的 pb_plant_condition() 恒为 0，会被误判成拒绝。 */
	if (floating) return (layers & MAP_LAYER_AIR) != 0;
	unsigned cond = cell_cond_for_plant(ctx->world, ctx->level, r, cc);
	if (pot) {
		/* v267：盛水陶盆同时提供花盆与水两种语义（与 pb_can_place 同口径）。
		 * v279：改成**只给水**——盛水陶盆只能种水生植物（见 pb_can_place
		 * 主位植物那段的说明），陆生植物在盆里没有土。 */
		cond = pot_water ? MAP_COND_WATER : MAP_COND_POT;
	} else if (lily) {
		/* 莲叶把「水」换成「莲叶」；草地上的莲叶同理（cond 里没有 WATER 也要换）。 */
		cond = (cond & ~MAP_COND_WATER) | MAP_COND_LILYPAD;
	}
	/* 没有底座：走空地口径（非水面 + 有地面层）。有底座时这两条都不适用 ——
	 * 花盆本来就能摆在屋顶瓦片上、莲叶本来就浮在水面上。 */
	if (!pot && !lily) {
		if (layers & MAP_LAYER_WATER) return 0;      /* 水面必须先垫莲叶 */
		if (!(layers & MAP_LAYER_GROUND)) return 0;  /* 弹坑 / 废墟 */
	}
	if (!(layers & MAP_LAYER_WATER) && !plant_ok(ctx, r)) return 0;
	/* 与 pb_can_place() 同一口径：地形条件与 plantGridType 必须有交集。 */
	return (pb_plant_condition(type) & cond) != 0;
}

/* 排山倒海：某格还能不能再长一株同种植物（克隆落位与整列虚影共用这一条判据）。
 * 判据与玩家单格种植一致：槽位未占、无墓碑/弹坑、pb_can_place 通过。
 * 渲染层拿它决定整列虚影画不画，保证「有虚影 = 真能种」——
 * 屋顶关没有花盆的格子 pb_can_place 不通过，虚影就不出现。 */
int battle_actions_paishan_clonable(const Game *w, const TowerDefenseLevelConfig *lv,
                                    int type, int r, int c) {
	if (!w || !lv || type < 1 || type > TD_PLANT_COUNT) return 0;
	if (r < 0 || r >= w->rows) return 0;
	if (c < 0 || c >= battle_map_col_count(lv)) return 0;
	int slot = pb_slot_of(type);
	if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
	if (w->plants[r][c][slot].used) return 0;          /* 不覆盖已有植物 */
	if (battle_world_crater_at(w, r, c)) return 0;     /* v164 弹坑格不铺 */
	if (battle_world_zcrater_at(w, r, c)) return 0;    /* v190 亡语坑洞格不铺 */
	int floating = pb_is_floating(type);
	if (battle_map_cell_plant_locked(lv, r, c)) return 0;
	int layers = battle_map_cell_layers(lv, r, c);
	if (floating && !line_ok(lv, r)) return 0;
	if (!floating && !(layers & MAP_LAYER_WATER) && !plant_ok_level(lv, r)) return 0;
	PBCellState placement;
	placement.cond     = cell_cond_for_plant(w, lv, r, c);
	placement.layers   = (unsigned)layers;
	placement.blocked  = battle_world_grave_at(w, r, c) != 0 ||
	                     vase_blocks_cell(w, r, c) != 0;
	placement.occupied = 0;
	/* v267：花盆槽是不是盛水陶盆（决定本格对上层植物算不算「有水」）。 */
	placement.pot_water = w->plants[r][c][TD_SLOT_POT].used &&
	                      pb_is_water_pot(w->plants[r][c][TD_SLOT_POT].type);
	for (int s = 0; s < TD_SLOT_COUNT; ++s)
		if (w->plants[r][c][s].used) placement.occupied |= 1u << s;
	return pb_can_place(type, &placement);
}

static int collect_sun_at(BattleActions *ctx, float cx, float cy, float radius) {
	for (int i = 0; i < SUN_POOL_MAX; i++) {
		Sun *s = &ctx->world->suns[i];
		if (!s->used || s->flying || s->insp) continue;
		float dx = s->x - cx, dy = s->y - cy;
		/* 大阳光画得大，命中范围也要跟着放大（原作 TowerDefenseSunBase：
		 * IsPointInCircle(mouse, sprite.GlobalPosition, 40f * Scale.X)）。
		 * 倍率与 draw_suns() 共用 sun_visual_scale()，避免两边漂移。 */
		float r = radius * sun_visual_scale(s->value);
		if (dx * dx + dy * dy < r * r) {
			/* v114：不再瞬间入账消失，而是飞向阳光卡槽（左上角阳光图标处）
			 * 到达后由 battle_world_update_pickups 入账并消失。 */
			s->flying = 1;
			s->fly_t = 0.0f;
			s->fly_x0 = s->x;
			s->fly_y0 = s->y;
			audio_sfx_play_pick("Sun", 4);
			return 1;
		}
	}
	return 0;
}

/* ---- 铲子（v33）----
 * UI 按钮几何（屏幕坐标）：顶栏右下缘，44x44。
 * 顶栏内已满（8 张卡到 x940 + 波次文字），压在草坪右上角最稳。 */

/* 原作 shovel 是个独立工具：选中后点植物把它挖掉，不退阳光，
 * 挖一次自动收回。这里照搬语义：
 *   点右上角铲子按钮进入/取消；铲子模式下点格子（或 X）= 挖掉该格植物。
 *
 * 同格多槽位（原作 slot 字典允许异类共存）挖谁？按「视觉从上到下」
 * 的覆盖顺序取第一个有植物的槽：漂浮(伞/咖啡豆) 盖在最上面 ->
 * 南瓜壳套在外面 -> 普通植物 -> 水生 -> 花盆 -> 莲叶(最底下)。
 * 只挖一个槽：莲叶被铲掉上面的水生还站着（原作也允许）。
 *
 * 这份顺序不再本地维护，直接用渲染层次表 BAT_PLANT_DRAW_LAYER
 * （battle_render_order.c）的逆序——两处各写一份迟早会对不上，
 * 出现「看着是南瓜壳、挖掉的是盆」。 */
/* v143：把「这一格会被铲掉的是哪一株」抽成唯一查询。
 * 高亮（渲染层）和拖选（输入层）都消费它，与下面的 dig 同源，
 * 不会出现「亮的是 A、铲掉的是 B」。
 *   · 渲染层：对应原作 ShovelManager.ProcessShovelPick() 取
 *     GetShovelCharacter() 后只给这一株 SetToolHighlight()；
 *   · 输入层：拖选划过空格时静默跳过，不每格刷一次 ShovelDeny。 */
static Plant *shovel_plant_at(Game *w, int r, int c) {
	if (!w || r < 0 || r >= ROWS || c < 0 || c >= COLS) return NULL;
    if(w->shovel_air && w->plants[r][c][TD_SLOT_AIR].used)return &w->plants[r][c][TD_SLOT_AIR];
    if(!w->shovel_inner && !w->shovel_air && w->plants[r][c][TD_SLOT_SURROUND].used)
        return &w->plants[r][c][TD_SLOT_SURROUND];
	/* v210：扩展格上可能摆着底座（花盆 / 莲叶）。原作 extendGrid 覆盖的格子
	 * 与本体格是同一株植物，所以点那里要铲的是**那株两格植物**，不是它脚下
	 * 的盆。这条必须排在本格扫描之前，否则 v210 放开「右半格可以放花盆」之后，
	 * 玩家点右半格会先把花盆铲掉、炮还杵在左格。 */
	if (c > 0 && grid_extended_into(w, r, c)) {
		for (int i = TD_SLOT_COUNT - 1; i >= 0; i--) {
			Plant *q = &w->plants[r][c - 1][BAT_PLANT_DRAW_LAYER[i]];
			if (q->used && pb_plant_col_span(q->type) > 1) return q;
		}
	}
	/* v315：盛水陶盆里坐着莲叶时，这一格的绘制顺序是「盆 -> 莲叶」
	 * （battle_render.c::draw_plants），铲子必须跟着先挖莲叶 —— 否则按原表
	 * 逆序扫，莲叶还没轮到就先撞上盆，挖完留下陆地上孤零零一片莲叶。
	 * 只交换这两层，其余槽位顺序一字不动。 */
	int shovel_order[TD_SLOT_COUNT];
	for (int i = 0; i < TD_SLOT_COUNT; ++i) shovel_order[i] = BAT_PLANT_DRAW_LAYER[i];
	if (pb_pot_under_pad(w->plants[r][c][TD_SLOT_POT].used ? w->plants[r][c][TD_SLOT_POT].type : 0,
	                     w->plants[r][c][TD_SLOT_LILYPAD].used ? w->plants[r][c][TD_SLOT_LILYPAD].type : 0)) {
		for (int i = 0; i < TD_SLOT_COUNT; ++i) {
			if (shovel_order[i] == TD_SLOT_POT) shovel_order[i] = TD_SLOT_LILYPAD;
			else if (shovel_order[i] == TD_SLOT_LILYPAD) shovel_order[i] = TD_SLOT_POT;
		}
	}
	for (int i = TD_SLOT_COUNT - 1; i >= 0; i--) {
		Plant *p = &w->plants[r][c][shovel_order[i]];
        if(shovel_order[i]==TD_SLOT_AIR&&!w->shovel_air)continue;
        if(shovel_order[i]==TD_SLOT_SURROUND&&w->shovel_inner)continue;
		if (p->used) return p;
	}
	/* v79 两格植物：右半格没有实体（不建影子），但玩家点在那里铲的就是
	 * 这一株。原作 extendGrid 覆盖的格子都算同一株植物，铲掉后两格一起
	 * 释放 —— 这里只要把本体 used 清零，右半格自动重新可种。 */
	if (c > 0) {
		for (int i = TD_SLOT_COUNT - 1; i >= 0; i--) {
			Plant *q = &w->plants[r][c - 1][BAT_PLANT_DRAW_LAYER[i]];
			if (q->used && pb_plant_col_span(q->type) > 1) return q;
		}
	}
	return NULL;
}

const Plant *battle_actions_shovel_plant_at(const Game *w, int r, int c) {
	/* 纯查询、不改世界；渲染层手里是 const Game*。 */
	return shovel_plant_at((Game *)w, r, c);
}

int battle_actions_dig(BattleActions *ctx, int r, int c) {
	Game *w = ctx ? ctx->world : NULL;
	/* v197 我是僵尸：玩家扮演僵尸方，没有铲子。原作
	 * ProduceComponent.FlushAuthoritativePreDestroyProduction() 也明确排除
	 * parent.isShovel（铲掉向日葵不该吐脑子）。若不拦，铲掉一株预置向日葵
	 * 会触发 izm_tick 的死亡补齐白送 6 段 BrainSun，直接刷爆脑子经济。 */
	if (w && w->izm_mode) return 0;
	Plant *p = shovel_plant_at(w, r, c);
	if (!p) {
		/* v190：坑洞不是植物（不在 plants[] 里），铲子单独处理。
		 * 原作 TowerDefenseCellInstance.Shovel()：
		 *     if (shovelCharacter is TowerDefenseCrater)
		 *         ((TowerDefenseCrater)shovelCharacter).DieDown();
		 * 即铲一下等于让它「立刻塌完」——剩余风化时间跳过，僵尸当场
		 * 爬出来。这不是「白铲」，所以不播 ShovelDeny。 */
		if (battle_zombies_zcrater_shovel(w, r, c)) {
			audio_sfx_play("ShovelDig");
			return 1;
		}
		audio_sfx_play("ShovelDeny");
		return 0;
	}
	/* v111：铲除走统一销毁入口。
	 *   · cause = SHOVEL 表示不跑亡语 —— 铲掉樱桃炸弹不该当场炸一片
	 *     （原作 DestroyComponent 里铲除走 freeInstance=false，
	 *      压根不进 ExecuteDeathEvents）。
	 *   · 护盾解绑（宿主的 shield 字段 / 壳实体）由 plant_destroy 内部
	 *     完成，这里不再手工回查宿主，少一处会漏的平行逻辑。 */
	/* v208 坑洞坚果：铲掉之后**当场塌坑**（毁灭菇那套弹坑，禁种 180 秒）
	 * 并埋掉本格其它植物。铲除走 PLANT_DIE_SHOVEL，不跑亡语，所以这条
	 * 必须在 destroy 之后显式补一次；self 传 NULL —— 本体已经没了，
	 * 只剩「同格其它植物 + 弹坑」要结算。
	 * 名字先存好：plant_destroy 之后 p->type 已经是空槽的 0。 */
    /* Long press removes the host only; leave its living shell as a standalone
     * shield rather than letting host destruction erase both layers. */
    if(w->shovel_inner && p->slot!=TD_SLOT_SURROUND){p->shield=0;p->shield_hp=0;}
	int dug_hole = 0;
	if (p->type >= 1 && p->type <= TD_PLANT_COUNT) {
		const char *nm = TD_PLANTS[p->type - 1].saveName;
		if (nm && !strcmp(nm, "PlantWallnutHole")) dug_hole = 1;
	}
	plant_destroy(w, p, PLANT_DIE_SHOVEL, NULL);
	/* v224：1-5 铲子教程。原作 Board.cpp:4218 挖掉一株就数一次 Peashooter
	 * （杂交版 1-5 预置的是豌豆向日葵），数到 0 才算教程完成。必须排在
	 * plant_destroy 之后 —— 它已经把这一株的 type 清成空槽了。 */
	battle_tutorial_dig_done(w);
	if (dug_hole) battle_plants_wallnuthole_pit(w, r, c, NULL);
	audio_sfx_play("ShovelDig");
	return 1;
}

/* v38 前置声明：定义在触摸输入区（battle_actions_collect_sun_point 旁） */
static int collect_packet_at(BattleActions *ctx, float cx, float cy, float radius);
/* v74 前置声明 */
static int collect_coin_at(BattleActions *ctx, float cx, float cy, float radius);

/* 放下手里的卡。原作 ClearCursor：种下、种不下、按 ○、换工具都会清焦点，
 * 一张卡只能被种一次，之后草坪点击才归阳光 / 加农炮。 */
void battle_actions_clear_focus(Game *w) {
	if (!w) return;
	w->card_focus = 0;
	w->selected_packet = 0;
	/* v140：取消选取要一并作废正在进行的拖放。否则手指还按在屏上时
	 * 按 ○ / 再点卡，抬手那一帧仍会按 drag_mode=1/3 走
	 * battle_actions_plant()，看起来就是「取消没生效、还是种下去了」。 */
	w->drag_mode = 0;
}

/* ---- 种下后消耗卡（v38 一次性 packet / once 卡 / 常规卡）----
 * v124 抽出来：保龄球种植在半路就 return（它不写植物槽位），
 * 卡消耗这一步必须和普通种植完全一致，复制一份迟早会走歪。 */
static void plant_consume_card(BattleActions *ctx, Seed *sd, Packet *selected_packet) {
    /* v303：科技阳光降价池在「这张卡真的种下去了」的这一刻结算消耗 ——
     * 与扣卡同一处，种植失败 / 保龄球池满回滚都不会白扣。
     * 无限阳光作弊下没真扣钱，也就不动这个池。 */
    if (ctx->rules && !ctx->rules->cheat_sun_free())
        battle_tech_discount_spend(sd);
    if (selected_packet) {
        selected_packet->used=0;
        ctx->world->selected_packet=0;
    } else if (sd->once) {
		int idx = ctx->world->selected + 1;
		for (int k = idx; k < ctx->world->seed_count; k++) ctx->world->seeds[k] = ctx->world->seeds[k + 1];
		memset(&ctx->world->seeds[ctx->world->seed_count], 0, sizeof(Seed));
		ctx->world->seed_count--;
		ctx->world->selected = 0;  /* 上一张是已耗掉的一次性卡，重新拿第一张。 */
	}
	battle_actions_clear_focus(ctx->world);
}

int battle_actions_cursor(BattleActions *ctx) {
	if (ctx->world->state != ST_PLAY) return 0;
	/* v165 砸罐子：手里没卡时，确认键落在罐子上就是起锤砸它
	 * （原作 HandleVasePressed 要求没有正在拖的卡）。 */
	if (!ctx->world->card_focus && !ctx->world->selected_packet &&
	    vase_try_break(ctx->world, ctx->world->cursor_row, ctx->world->cursor_col))
		return 1;
	/* v167 锤僵尸：✕ 就在锤子当前位置挥一下。手柄玩家靠方向键挪格，
	 * battle_input.c 已经把锤子同步到那一格；触屏玩家则是最后按下的位置。 */
	if (!ctx->world->card_focus && !ctx->world->selected_packet &&
	    ctx->world->hammer_mode) {
		float hx, hy;
		hammer_pos(ctx->world, &hx, &hy);
		if (hammer_strike(ctx->world, hx, hy, 0)) return 1;
	}
	float cx = cell_cx(ctx->world->cursor_col), cy = cell_cy(ctx->world->cursor_row);
	/* 拿起临时卡后，确认键必须优先尝试种植，不能被附近的掉落物截获。 */
	if (!ctx->world->selected_packet && !ctx->world->card_focus) {
		if (collect_sun_at(ctx, cx, cy, 70.0f)) return 1;
	}
	if (battle_actions_plant(ctx, ctx->world->cursor_row, ctx->world->cursor_col)) return 1;
    return collect_sun_at(ctx, cx, cy, 70.0f);
}

/* 在 (row,col) 种下手里的卡；成功即交出焦点。
 * 原 battle_actions_cursor 的种植主体原样搬到此处，只把「落点」变成参数，
 * 好让触摸（点格 / 拖放）与键盘共用同一套校验。 */
/* Actual player planting failures only; preview checks never call this. */
static int plant_deny(BattleActions *ctx,const char *message) {
    if (ctx->preview) return 0;
    snprintf(ctx->world->wave_tip,sizeof(ctx->world->wave_tip),"%s",message);
    ctx->world->wave_tip_t=3.0f;
    audio_sfx_play("ShovelDeny");
    return 0;
}
static int plant_base_deny(BattleActions *ctx,int type) {
    const char *name=pb_save_name(type);
    if(strstr(name,"CatTail") || !strcmp(name,"PlantCattailMagic") || !strcmp(name,"PlantCatPumpkin"))
        return plant_deny(ctx,"猫尾草类植物必须种在荷叶上");
    if(!strcmp(name,"PlantSpikeShroom")) return plant_deny(ctx,"雷果子必须种在大喷菇上");
    if(!strcmp(name,"PlantFireSnowPeaG")) return plant_deny(ctx,"冰火裂荚机枪射手必须种在冰火裂荚豌豆上");
    if(!strcmp(name,"PlantTwinKabbage")) return plant_deny(ctx,"双重玉米卷香蒲必须种在玉米卷香蒲上");
    return plant_deny(ctx,"必须先种下对应的底座植物");
}
int battle_actions_plant(BattleActions *ctx, int r, int c) {
	if (ctx->world->state != ST_PLAY) return 0;
	/* 种植物。
	 * 落点合法性由 plant_behavior 统一判定（能力标签驱动）：
	 *   - 地面植物要求该行 gridType 含 GROUND（plant_ok）
	 *   - 漂浮植物（TD_AF_FLOAT，plantGridType 含 AIR）不受行的 GROUND 限制，
	 *     它是空中单位，落在格子上方
	 *   原作依据：TowerDefenseCellInstance.CanPacketPlant:989
	 *            （植物 plantGridType 与格子 gridType 有交集即可种） */
    int packet_index=ctx->preview_seed ? -1 : ctx->world->selected_packet-1;
    Packet *selected_packet=NULL;
    Seed packet_seed={0};
    if (packet_index>=0 && packet_index<PACKET_POOL_MAX && ctx->world->packets[packet_index].used) {
        selected_packet=&ctx->world->packets[packet_index];
        packet_seed.plant_type=selected_packet->plant_type;
        packet_seed.zombie_type=selected_packet->zombie_type;
        packet_seed.cost=0; /* 备用物资的 SpawnPacket 使用免费卡 */
    } else if (ctx->world->selected_packet && !ctx->preview) ctx->world->selected_packet=0;
    /* 23:6x：没有焦点就不种。焦点由选卡建立，
     * 所以 selected 只是一个「上次停在哪」的记忆，不再代表手里有货。 */
    if (selected_packet) { if (!ctx->preview) ctx->world->card_focus=0; }
    else if (!ctx->world->card_focus && !ctx->preview_seed) return 0;
    int seed = ctx->preview_seed ? ctx->preview_seed : ctx->world->selected + 1;
    if (!selected_packet && (seed < 1 || seed > ctx->world->seed_count)) return 0;
    Seed *sd=selected_packet ? &packet_seed : &ctx->world->seeds[seed];
    const int relife = pb_is_relife(sd->plant_type);
    if (sd->plant_type<1 || sd->plant_type>TD_PLANT_COUNT || sd->cd>0) return 0;
    /* Preview and touch/controller placement use this same gate, before any
     * ball spawn, seed consumption or sun debit. Keep the card on rejection. */
    if (pb_is_bowling(sd->plant_type) &&
        !battle_bowling_column_allowed(ctx->level ? ctx->level->name : NULL, c))
        return plant_deny(ctx, "请在线左侧放置保龄球");

	/* ---- v129：魅惑僵尸卡 --------------------------------------------
	 * 原作这几关的卡槽全是 Override.Hypnoses=true 的僵尸卡，种下后是帮
	 * 玩家打僵尸的友军单位，不占植物槽。校验落点后走钩子生成僵尸，
	 * 消耗卡/扣阳光/冷却与保龄球卡走同一套动作层语义。 */
	if (sd->zombie_type > 0) {
		if (r < 0 || r >= ctx->world->rows || c < 0 || c >= COLS) return 0;
		/* v193 我是僵尸：僵尸卡只能落在分界列右侧（原作 PacketPickControl）。
		 * 同时跳过 battle_map_cell_condition —— 那是「能不能种地面植物」的
		 * 判定，泳池关水面照样能放僵尸，拿它卡会把整行封死。 */
		if (ctx->world->izm_mode) {
			if (!izm_can_place(ctx->world, r, c)) return 0;
		} else {
			if (battle_world_grave_at(ctx->world, r, c)) return 0;
			if (vase_blocks_cell(ctx->world, r, c)) return 0;
			if (!battle_map_cell_condition(ctx->level, r, c)) return 0;
		}
		if (!ctx->rules->cheat_sun_free() &&
		    ctx->world->sun < (float)sd->cost) return 0;
		if (ctx->preview) return battle_actions_spawn_ally != NULL;
        if (!battle_actions_spawn_ally ||
		    !battle_actions_spawn_ally(ctx->world, sd->zombie_type - 1, r, c)) return 0;
		if (!ctx->rules->cheat_sun_free()) ctx->world->sun -= (float)sd->cost;
		sd->cd = ctx->rules->cheat_no_cd() ? 0.0f : sd->cd_max * battle_map_cd_multiplier(ctx->level, sd->gold > 0);
		plant_consume_card(ctx, sd, selected_packet);
		audio_sfx_play("Plant");
		ctx->world->drag_mode = 0;
		return 1;
	}

	/* ---- 槽位判定（照抄原作 TowerDefenseCellInstance 的 slot 字典）----
	 *
	 * 原作每个格子按 PLANTGRIDTYPE 分槽：植物占用自己 plantGridType
	 * 对应类型的那个槽；同类型槽被占用时 CanPacketPlant 返回 false，
	 * 不同类型的槽则可以共存。
	 *
	 * 这就是用户描述的规则：
	 *   种了飘浮类 -> 不能再种飘浮类
	 *   种了花盆   -> 不能再种花盆
	 *   种了普通类 -> 不能再种普通类
	 *   种了保护类 -> 不能再种保护类
	 *   但别的种类照种不误
	 */
	int slot = pb_slot_of(sd->plant_type);
	if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
	if (r < 0 || r >= ctx->world->rows || c < 0 || c >= battle_map_col_count(ctx->level)) return 0;

	/* 坚果包扎直接修复现有实体，保留同格南瓜壳和植物当前状态。 */
	Plant *repair = &ctx->world->plants[r][c][slot];
	if (nut_bandage_ready(ctx->world, repair, sd->plant_type, pdef(sd->plant_type)->physiqueTypeFlags)) {
        if (ctx->preview) return ctx->rules->cheat_sun_free() || ctx->world->sun >= (float)sd->cost;
		if (!ctx->rules->cheat_sun_free()) {
			if (ctx->world->sun < (float)sd->cost) return 0;
			ctx->world->sun -= (float)sd->cost;
		}
		nut_bandage_restore(ctx->world, repair, r, c, slot);
		sd->cd = ctx->rules->cheat_no_cd() ? 0.0f : sd->cd_max * battle_map_cd_multiplier(ctx->level, sd->gold > 0);
		if (sd->gold > 0) battle_world_spawn_sun(ctx->world, cell_cx(c), cell_cy(r) - 10.0f, 50 * sd->gold);
		plant_consume_card(ctx, sd, selected_packet);
		audio_sfx_play("Plant");
		ctx->world->drag_mode = 0;
		return 1;
	}

	/* ---- 覆盖类落在两格植物的扩展格上 --------------------------------
	 *
	 * 原作 extendGrid 覆盖的格子都算**同一株**植物，所以覆盖类（南瓜壳 /
	 * 咖啡豆 / 咖啡伞这类套在别的植物上的槽）点到右半扩展格时，落点回落到
	 * 本体格，宿主判定与画面都只按本体格算一次。普通地面植物不回落——
	 * 扩展格本来就不能再种第二株。
	 * 注意：加农炮的宿主会在下面的互斥检查里直接被拒，这里的回落只是让
	 * 「点哪一半」都能走到同一处判定，不再单独给炮套壳。 */
	int overlay = (slot == TD_SLOT_SURROUND || slot == TD_SLOT_AIR);
	if (overlay && c > 0 && grid_extended_into(ctx->world, r, c)) c -= 1;

	/* ---- 23:6x 加农炮家族与保护壳完全不兼容（双向互斥）-----------------
	 *
	 * 维护者口径：玉米炮这类两格炮身上不能套南瓜壳，已经罩了壳的格子也不能
	 * 再种炮——两者互斥，不做「壳挂在炮上」这种共存。所以这里两个方向都拦：
	 *   · 种壳（SURROUND）时，本体格若已是加农炮 -> 拒绝；
	 *   · 种炮（GROUND 且是加农炮）时，该格 SURROUND 槽已有壳 -> 拒绝。
	 * 两格炮的扩展格已在上面的 overlay 回落里折算到本体格，因此点右半格
	 * 套壳同样会被拒。普通植物与壳的叠加不受影响（原作南瓜壳的本职）。 */
	if (slot == TD_SLOT_SURROUND) {
		Plant *host = &ctx->world->plants[r][c][TD_SLOT_GROUND];
		if (host->used && pb_is_cannon(host->type)) {
			/* v384（用户）：巨型南瓜壳自身是 extendGrid=[[1,0]] 的两格罩子，
			 * 可以套在两格加农炮这类两格植物上；一格南瓜壳与炮仍双向互斥。 */
			if (pb_plant_col_span(sd->plant_type) <= 1) return 0;
		}
	} else if (slot == TD_SLOT_GROUND && pb_is_cannon(sd->plant_type)) {
		if (ctx->world->plants[r][c][TD_SLOT_SURROUND].used) return 0;
	}

	Plant *p = &ctx->world->plants[r][c][slot];

	/* 23:5x：宿主还在、但壳已经破了的「残壳」允许被顶掉。
	 * 南瓜壳被打碎后（宿主的 shield 清零）SURROUND 槽里的 used 仍为 1，
	 * 不清理的话这一格永远种不下第二个壳。空格子上单独摆着的壳不动它
	 * （同槽互斥的老规则照旧）。 */
	int stale_shell = 0;
    if (slot == TD_SLOT_SURROUND && p->used) {
		Plant *host = &ctx->world->plants[r][c][TD_SLOT_GROUND];
		stale_shell = host->used && (host->shield != p->type || host->shield_hp <= 0.0f);
	}

	/* 原作 PotReplacement 允许不同的花盆类或不同的莲叶类互换。
	 * 当前格子的各层独立保存，替换同一槽时不会移除上层植物。 */
	int replacing_support=0;
	/* ---- v208 双底座植物（热狗射手）------------------------------------
	 * 维护者 2026-11-10：「热狗射手必需造在两个豌豆射手上（类似玉米大炮
	 * 必需种在两个玉米上）」。底座表在 gameplay/plant_behavior.c 的
	 * s_dual_base[]，这里只做消费。
	 *
	 * 与 v206 的升级底座（猫尾草压莲叶）不同：热狗射手和它的底座**同属
	 * GROUND 槽**，所以既走不到下面那条花盆/莲叶互换，也不能靠「另一槽
	 * 有宿主」放行。规则因此拆成三处：
	 *   ① 本格必须站着合格底座（下面这一行；空地直接拒绝）；
	 *   ② 右半格（extendGrid 覆盖格）必须站着另一只合格底座，见 span 段；
	 *   ③ 落位后把右半格那只 REPLACE 掉（本格那只被 plant_place_init
	 *      的 memset 顶掉，等价替换，且它就在我们马上要写的那块内存上，
	 *      不能对它调 plant_destroy）。 */
	int dual_n = 0;
	const char *const *dual_bases = pb_dual_bases(sd->plant_type, &dual_n);
	/* v380（用户）：让豌豆大炮也能把「豌豆花盆」当底座。旧判据只看目标
	 * 槽位 p（GROUND）那一株，而花盆在 POT 槽，于是永远判「缺底座」。
	 * 改成逐槽扫描，与下面 has_base 的口径一致（PB_BASE_ANY_PEA 本就认
	 * PlantPeaPot）。 */
	int dual_here = 0;
	if (dual_bases) {
		for (int s = 0; s < TD_SLOT_COUNT && !dual_here; ++s) {
			Plant *b = &ctx->world->plants[r][c][s];
			if (!b->used) continue;
			const char *bn = pb_save_name(b->type);
			for (int i = 0; i < dual_n; ++i)
				if (pb_base_match(dual_bases[i], bn)) { dual_here = 1; break; }
		}
	}
	/* v206：升级植物（猫尾草 / 猫蒲，v208 起还有忧郁菇投手）必须种在
	 * 特定底座上，且种下后替换该底座。底座表在 gameplay/plant_behavior.c
	 * 的 s_upgrade_base[]。
	 *
	 * v208：这张表提前到这里算。忧郁菇投手的三个底座（大喷菇 / 增压大喷菇
	 * / 忧郁菇）与它**同属 GROUND 槽**，若仍按 v206 的旧顺序（先判 p->used
	 * 再看底座），它会在 p->used 那一关被当成「同槽已占用」直接拒绝，永远
	 * 种不下去。先算「本格这只到底是不是合格底座」，是就放行 —— 落位时
	 * plant_place_init 的 memset 会把它顶掉，等价替换；也不能对它调
	 * plant_destroy，它就在马上要写的那块内存上。 */
	int upg_n = 0;
	const char *const *upg_bases = pb_upgrade_bases(sd->plant_type, &upg_n);
	int upg_here = 0;
	if (upg_bases && p->used) {
		const char *bn = pb_save_name(p->type);
		for (int i = 0; i < upg_n; ++i)
			if (pb_base_match(upg_bases[i], bn)) { upg_here = 1; break; }
	}
	/* v301：记住「被这次落位替换掉的那只底座是哪一株」。同槽底座（树根与
	 * 钢刺果都占 GROUND 槽）会在下面 plant_place_init 的 memset 里被直接
	 * 顶掉，事后 p->type 已经是新株，读不出来了；魔法树根的
	 * MagicRootHaste 又要靠这个类型来判断该不该发。 */
	int upg_base_type = upg_here ? p->type : 0;
	if (dual_bases && !dual_here) return plant_deny(ctx,"必须种在两株对应的底座植物上");
	if (!relife && p->used && !stale_shell && !dual_here && !upg_here) {
		const TowerDefensePlantRow *old=pdef(p->type), *incoming=pdef(sd->plant_type);
		int flags=old->physiqueTypeFlags & incoming->physiqueTypeFlags;
		int water=(battle_map_cell_layers(ctx->level,r,c)&MAP_LAYER_WATER)!=0;
		if((ctx->world->shop_features & SHOP_POT_REPLACEMENT) && p->type!=sd->plant_type &&
		   (((flags & 2) && (!(old->physiqueTypeFlags & 0x200) || !water)) || (flags & 4)))
			replacing_support=1;
		else return plant_deny(ctx,"这里已经有植物了");
	}

	/* v206：升级植物（如猫尾草/猫蒲）必须种在特定底座上，且种下后替换该底座。
	 * 原版紫卡语义：不能直接落空地。这里只针对登记过的植物（当前仅猫尾草）。
	 * 没有对应底座 -> 拒绝，与「不能直接种、只能种在特定植物上」完全一致
	 * （用户 2026-11-10 规格：只能种在莲叶或豌豆莲叶上）。底座可能在任意槽位，
	 * 故逐槽扫描比对 saveName。 */
	/* 底座存在性校验。upg_bases / upg_n 已在上面提前算好（v208 为了让
	 * 同槽底座能被顶掉而提前）。底座可能在任意槽位，故逐槽扫描比对 saveName。 */
	int has_base = 0;
	if (upg_bases) {
		for (int s = 0; s < TD_SLOT_COUNT; ++s) {
			Plant *b = &ctx->world->plants[r][c][s];
			if (!b->used) continue;
			const char *bn = pb_save_name(b->type);
			for (int i = 0; i < upg_n; ++i)
				if (pb_base_match(upg_bases[i], bn)) { has_base = 1; break; }
			if (has_base) break;
		}
		/* v323：猫窝里的猫尾草一族 —— 莲叶已被猫窝接替，按名字找不到底座，
		 * 但猫窝本身就提供莲叶支撑，等价放行（实现见 shell_serves_as_lily_base）。 */
		if (!has_base && shell_serves_as_lily_base(ctx->world, r, c, upg_bases, upg_n))
			has_base = 1;
		if (!has_base) return plant_base_deny(ctx,sd->plant_type);
	}

	/* v74：墓碑占位 -> 拒绝种植（原作 TowerDefenseGravestone 挡种植）。
	 * v90 例外：墓碑吞噬者 GravebusterComponent.requireGravestoneTarget=true，
	 * 原作**必须**种在墓碑格上，5 秒后把墓碑吞掉、自身消失、留下空地。
	 * 此前这里无条件拒绝，导致 PlantGravebuster / PlantGraveMine 等永远种不下去
	 * （旧注释「必须先清掉墓碑才能种」把原作语义写反了），这里对它们放行。 */
	if (!relife && battle_world_grave_at(ctx->world, r, c) &&
	    !pb_is_gravebuster(sd->plant_type)) return plant_deny(ctx,"不能种在墓碑上");
	/* v194（维护者 2026-11-12）：「墓碑吞食者类植物应该只能种在墓碑上，
	 * 现在平地也能种」。反过来这一半以前是缺的 —— 只做了「有墓碑时放行
	 * 墓碑吞噬者」，没做「没有墓碑时拒绝它」。GravebusterComponent 的
	 * requireGravestoneTarget=true 就是这个语义，PlantGravebuster /
	 * PlantGravebusterG / PlantGraveMine 三株都带 PBOV_GRAVE，一起收紧。 */
	if (pb_is_gravebuster(sd->plant_type) &&
	    !battle_world_grave_at(ctx->world, r, c)) return plant_deny(ctx,"墓碑吞噬者必须种在墓碑上");
	/* v197：冰道挡种植（原作 TowerDefenseCellInstance.cs:1020
	 * `GetMapGridPos(iceCapSprite).GlobalPosition.X <= gridPos.X -> return false`）。
	 * 雪橇车压过的格子会留下冰面，冰面消失前（90 秒）不能种东西。
	 * 原作给两类植物开了例外，都在 plantGridType 里查：
	 *   GRAVESTONE -> 墓碑吞噬者（否则冰上的碑就永远清不掉，死锁）
	 *   AIR        -> 飞行 / 飘浮植物（本工程即 pb_is_floating 那一族）
	 * 其余一律拒绝 —— 图鉴写的就是「留下妨碍种植的冰道」。 */
	if (!relife && battle_world_ice_at(ctx->world, r, c) &&
	    !pb_is_floating(sd->plant_type) &&
	    !pb_is_gravebuster(sd->plant_type)) return plant_deny(ctx,"不能种在冰道上");
	/* v165：罐子占格。原作 TowerDefenseVase 是 groundItem，没有「吞罐植物」，
	 * 因此不像墓碑那样给任何植物开例外 —— 必须先砸开才能种。
	 * v378：生命重塑者无视门禁，罐子格/墓碑格同样可叠种。 */
	if (!relife && vase_blocks_cell(ctx->world, r, c)) return 0;

	/* ---- v79 多格占位（extendGrid）----------------------------------
	 *
	 * 原作 TowerDefensePlantConfig.extendGrid = [[1,0]] 的植物（玉米加农炮
	 * 家族 / 热狗射手）占自身格 + 右邻一格。之前完全没读这个字段，于是
	 * 右邻格还能再种一株、炮身两株叠在一起，最右列也能种（半个炮出界）。
	 *
	 * 规则（对齐 CanPacketPlant 对 extendGrid 覆盖格的检查）：
	 *   · 本格若已经是左邻两格植物的扩展区 -> 一律拒绝；
	 *   · 两格植物要求右邻格在草坪内、无墓碑、地形与植物条件相容；
	 *   · 反过来，普通植物也不能种进别人的扩展区（上一条已覆盖）。
	 * 不建影子实体：右半格的占用状态由 grid_extended_into() 动态解析。
	 *
	 * v210（维护者 2026-11-11）：扩展格不再要求「全空」——底座（花盆 /
	 * 莲叶）算支撑不算占用，判定收在 span_cell_ok()。之前这里是
	 * `for (s) if (used) return 0` 加「非水 + 有地面层」，于是花盆 / 莲叶
	 * 只要落在右半格就整发拒绝，两格植物只能长在「草地|草地」上。 */
	int floating = pb_is_floating(sd->plant_type) || relife;
	int span = pb_plant_col_span(sd->plant_type);
	/* v384：巨型南瓜壳套在两格宿主上时，两者占的正是同一对格子 ——
	 * 右半格被宿主 extendGrid 占住不算冲突，跳过扩展格的空位校验。 */
	int span_overlay_host = slot == TD_SLOT_SURROUND && span > 1 &&
	    ctx->world->plants[r][c][TD_SLOT_GROUND].used &&
	    pb_plant_col_span(ctx->world->plants[r][c][TD_SLOT_GROUND].type) == span;
	if (!relife && !span_overlay_host && grid_extended_into(ctx->world, r, c)) return 0;
	if (span > 1) {
		if (c + span > COLS) return 0;     /* 最右列不许种两格植物 */
		for (int k = 1; k < span && !span_overlay_host; ++k) {
			int cc = c + k;
			if (grid_extended_into(ctx->world, r, cc)) return 0;
			if (dual_bases) {
				/* v208 双底座：右半格不再是「必须全空」，而是「必须站着一只
				 * 合格底座」。底座列表与前端校验同源，改表即改两端。 */
				int base_ok = 0;
				for (int s = 0; s < TD_SLOT_COUNT; ++s) {
					Plant *b = &ctx->world->plants[r][cc][s];
					if (!b->used) continue;
					const char *bn = pb_save_name(b->type);
					for (int i = 0; i < dual_n; ++i)
						if (pb_base_match(dual_bases[i], bn)) { base_ok = 1; break; }
					if (base_ok) break;
				}
				if (!base_ok) return 0;
			} else if (!span_cell_ok(ctx, r, cc, sd->plant_type, floating)) {
				return 0;
			}
			if (battle_world_grave_at(ctx->world, r, cc)) return 0;
			if (vase_blocks_cell(ctx->world, r, cc)) return 0;
		}
	}

	/* —— 落点合法性：统一交给 pb_can_place()（v79 规则引擎）——
	 * 原作 TowerDefenseCellInstance.CanPacketPlant:989：植物 plantGridType
	 * 与格子 gridType 须有交集。此前这里的内联门禁靠槽位白名单判
	 * 「水生直接进水面」（TD_SLOT_WATER 放行），但 pb_slot_of 对齐原作后
	 * 水生植物占的是 GROUND 主槽、TD_SLOT_WATER 恒为空，白名单成了死代码：
	 * 猫尾草/香蒲系在水面一律被当成「地面类须先垫莲叶」拒绝；反过来
	 * 海蘑菇这类纯水生又能乱种草地。pb_can_place 按 gridMask 换算的地形
	 * 条件判定：水面格放行带 WATER 位的植物、莲叶/花盆改写格子条件、
	 * 保护壳按宿主优先级找宿主、废墟坑只留漂浮，水面/陆地两个方向的
	 * 错误一次收口，与 plant_behavior.h「全部规则收在 pb_can_place」的
	 * 设计意图对齐。 */
	/* floating 已在上面的多格占位校验里算好，这里直接用。 */
	/* 本格的层位（原作 gridType）：GROUND/WATER/AIR 的组合。
	 * 注意必须按「格」判而不是按「行」：三段式地图同一行里左瓦/中水/右草并存。 */
	if (!relife && battle_map_cell_plant_locked(ctx->level, r, c)) return plant_deny(ctx, "此处无法种植");
	int layers = battle_map_cell_layers(ctx->level, r, c);
	/* 行级掩码不属于 pb_can_place 的职责，按旧口径保留：漂浮要有车道；
	 * plantMask 只在非水面格检查（水面行不受地面掩码限制，与旧实现一致）。 */
	if (!relife && floating && !line_ok(ctx->level, r)) return 0;
	if (!relife && !floating && !(layers & MAP_LAYER_WATER) && !plant_ok(ctx, r)) return 0;
	PBCellState placement;
	placement.cond     = cell_cond_for_plant(ctx->world, ctx->level, r, c);
	placement.layers   = (unsigned)layers;
	placement.blocked  = battle_world_grave_at(ctx->world, r, c) != 0 ||
	                     vase_blocks_cell(ctx->world, r, c) != 0;
	placement.occupied = 0;
	/* v267：同上 —— 盛水陶盆让本格对上层植物算「有花盆 + 有水」。 */
	placement.pot_water = ctx->world->plants[r][c][TD_SLOT_POT].used &&
	                      pb_is_water_pot(ctx->world->plants[r][c][TD_SLOT_POT].type);
	for (int s = 0; s < TD_SLOT_COUNT; ++s) {
		/* 花盆/莲叶互换（replacing_support）马上要清空本格该槽，不算占用 */
		if (s == slot && (replacing_support || stale_shell)) continue;
		if (ctx->world->plants[r][c][s].used) placement.occupied |= 1u << s;
	}
	/* ---- v164：毁灭菇弹坑禁种（原版 Board.cpp:2907 PLANTING_NOT_ON_CRATER）----
	 * GetCraterAt() 落在 CanPlantAt() 里，只管**玩家主动种植**；关卡预置 /
	 * 亡语接替 / 模仿者变身走 AddPlant，原版同样不查这一条。所以拦在
	 * pb_can_place 之前，不塞进 PBCellState.blocked —— 那是墓碑语义，
	 * 墓碑吞噬者会豁免，而坑上并没有可啃的障碍。魅惑僵尸卡在更上面
	 * 已 return（对应原版 Challenge::IsZombieSeedType 的提前返回），不受影响。 */
	if (!relife && battle_world_crater_at(ctx->world, r, c)) return plant_deny(ctx,"不能种在弹坑上");
	/* v190：僵尸亡语坑洞同样占格禁种（见 battle_world_zcrater_at）。 */
	if (!relife && battle_world_zcrater_at(ctx->world, r, c)) return plant_deny(ctx,"不能种在坑洞上");
	/* v209：紫卡/升级植物替换同槽底座时，本格「升级植物自己的槽位」已被底座
	 * 占用，pb_can_place() 的「同槽互斥」总闸门会把它误判为「同槽已有一株」
	 * 直接拒绝，于是所有登记过的升级植物都种不下去。这里在确认本格确有合格
	 * 底座（upg_bases && has_base）后，把升级植物自身槽位从 occupied 里摘掉——
	 * 它要替换的正是这一槽的底座，不算冲突。异槽底座（如猫尾草压在莲叶上）本就
	 * 不占升级植物的槽位，摘掉的是 0，无副作用。
	 *
	 * v220（维护者 2026-11-11）：双底座植物（热狗射手）同一个死法 ——
	 * 它的底座（豌豆类）和它同属 GROUND 槽，上面 dual_here 已经验过本格确实
	 * 站着合格底座、落位时 plant_place_init 的 memset 会把它顶掉，可这里若
	 * 不清掉槽位，pb_can_place() 的同槽互斥仍会直接拒绝 —— 表现就是
	 * 「两株豌豆都摆好了，热狗射手还是种不上」。判据与 dual_here 同源。 */
	if ((upg_bases && has_base) || (dual_bases && dual_here))
		placement.occupied &= ~(1u << slot);
	if (relife) placement.blocked = 0;
	if (!pb_can_place(sd->plant_type, &placement)) {
        if((layers & MAP_LAYER_WATER) && !ctx->world->plants[r][c][TD_SLOT_LILYPAD].used && !placement.pot_water)
            return plant_deny(ctx,"水面上必须先种荷叶");
        return plant_deny(ctx,"这株植物不能种在这里");
    }

	/* ---- v124 坚果保龄球：不占格子，生成游离球后立即返回 ----------------
	 *
	 * 原作手感（TowerDefensePlantBowling* → BowlingComponent.RollEntered）：
	 * 种下瞬间就滚出去，**格子立刻空出来**，所以能对着同一格连点连发。
	 * v122/v123 把球留在 plants 槽位里，于是有两个硬伤：
	 *   · 球滚走后槽位仍 used=1，同一格再也种不下第二颗；
	 *   · 僵尸索敌遍历 plants，会把滚到脚边的球当植物啃（球不该有生命）。
	 * 现在球进 balls[] 独立池（battle_world_spawn_bowling），这里只做
	 * 「扣阳光 → 生成球 → 扣卡 → 清焦点」。落点仍要走完上面的全部合法性
	 * 校验（草地/水面/墓碑/两格占位），只是最后不产生 Plant 实体。
	 * 注意顺序：先生成再扣卡。池满时直接判失败，不白扣一张卡。 */
    if (ctx->preview) {
        if (!ctx->rules->cheat_sun_free() && ctx->world->sun < (float)sd->cost) return 0;
        if (!pb_is_bowling(sd->plant_type)) return 1;
        for (int i = 0; i < BOWLING_POOL_MAX; ++i)
            if (!ctx->world->balls[i].used) return 1;
        return 0;
    }
	if (pb_is_bowling(sd->plant_type)) {
		if (!ctx->rules->cheat_sun_free()) {
			if (ctx->world->sun < (float)sd->cost) return 0;
			ctx->world->sun -= (float)sd->cost;
		}
		if (!battle_world_spawn_bowling(ctx->world, sd->plant_type, r, c)) {
			if (!ctx->rules->cheat_sun_free()) ctx->world->sun += (float)sd->cost;
			return 0;
		}
		/* [CHEAT] 植物无 CD：种完立刻回满，卡片不刷遮罩 */
		sd->cd = ctx->rules->cheat_no_cd() ? 0.0f : sd->cd_max * battle_map_cd_multiplier(ctx->level, sd->gold > 0);
		plant_consume_card(ctx, sd, selected_packet);
		/* 滚动音由球的首次更新播（那里才知道球真的开始滚了）；这里只补
		 * 一记种植音，与普通种植的听感统一。 */
		/* v127：无 Plant 实体，仍要结算金卡的 50 阳光。 */
		battle_plants_on_placed(ctx->world, r, c, -1, sd);
		audio_sfx_play("Plant");
		ctx->world->drag_mode = 0;
		return 1;
	}

	/* [CHEAT] 无限阳光 */
	if (!ctx->rules->cheat_sun_free()) {
		if (ctx->world->sun < (float)sd->cost) return 0;
		ctx->world->sun -= (float)sd->cost;
	}
	/* v222：替换型种植（紫卡升级 / 双底座 / 花盆互换）先记下旧株的跨代
	 * 状态，落位并跑完 on_placed 之后再还原 —— 见文件头 PlantCarryState。
	 * 快照必须早于下面两处 memset（replacing_support 那处与槽位复用那处）。 */
	PlantCarryState carry;
	int carry_ok = plant_carry_take(p, &carry) && !(sd->gold > 0);
	if(replacing_support)memset(p,0,sizeof(*p));
	/* [CHEAT] 植物无 CD：种完立刻回满，卡片不刷遮罩 */
	sd->cd = ctx->rules->cheat_no_cd() ? 0.0f : sd->cd_max * battle_map_cd_multiplier(ctx->level, sd->gold > 0);

	/* 槽位复用：先整体清空，再按下面逐项赋值。
	 * 只清已知字段会漏（sun_seeded / grow_timer / freeze 等），
	 * 新植物会继承上一株的剩余状态。 */
	memset(p, 0, sizeof(*p)); plant_sprite_new_instance(p);
	p->used = 1;
	/* v134：本体格位。渲染按 plants[r][c][slot] 下标画，漏写看不出来，
	 * 但 plant_destroy() 的亡语 / 砸扁 / 护盾解绑直接读 p->row、p->col，
	 * 之前恒为 0 —— 火爆坚果死在第几行，火都烧第一行就是这么来的。 */
	p->row = r; p->col = c;
	/* v92 模仿卡：先种出模仿者本体（外观），把目标记在 imitater_target 上，
	 * 由 plant_update_one 计时后换成目标并染灰。血量仍按目标植物算 ——
	 * 变身后它就是那株植物，中途被打掉也应该按目标的耐久来结算。 */
	if (sd->imitater) {
		int base = imitater_base_type();
		p->type = base > 0 ? base : sd->plant_type;
		p->imitater_target = sd->plant_type;
		p->imitater_timer = 0.0f;
		p->imitater_gray = 0;
	} else {
		p->type = sd->plant_type;
		p->imitater_target = 0;
		p->imitater_timer = 0.0f;
		p->imitater_gray = 0;
	}
	p->visual_time = 0.0f;
	p->visual_action = (PlantVisualAction){0};
    p->squash_phase=0; p->squash_elapsed=0.0f;
    p->squash_target_x=0.0f; p->squash_target=(ZombieHandle){0};
	/* [CHEAT] 植物血量 x10 */
	achievements_battle_plant(sd->plant_type);
	p->hp = p->max_hp = pdef(sd->plant_type)->hitpoints * (float)ctx->rules->cheat_hp_multiplier();
	/* v215：受伤的高坚果出场只有 400 血，但上限仍是数据表里的 8000。
	 * 血量条按 hp/max_hp 画，所以一落地就显示为「重伤」状态。 */
	if (!strcmp(pdef(sd->plant_type)->saveName, "PlantHurtTallnut"))
		p->hp = 400.0f * (float)ctx->rules->cheat_hp_multiplier();
	p->fire_timer = 0;
	p->sun_timer = 0;
	p->burst_left = 0;
	p->burst_timer = 0;
	/* 槽位会被复用（前一株死了这个槽还留着旧计时），
	 * 所有计时器必须在这里清零，否则新种下的植物会「继承」上一株的冷却。 */
	p->melee_timer = 0;
	/* v163：加农炮的第一次装填只等 firstRestTime（3 秒），不是整整一个
	 * restTime。原作 CannonComponent.InitializeRuntime() 里
	 *   StartRestTimer(Math.Max(0.0, firstRestTime));
	 * 其余植物 act_timer 仍是 0。 */
	p->act_timer = pb_cannon_initial_charge(p->type);
	p->act_done = 0;
	p->magnet_timer = 0;
	/* v122：吸金磁从 0 开始蓄，满 5s 才能吸第一口（原作 timer 初值 0）。 */
	p->coin_magnet_timer = 0.0f;
	p->chew_timer = 0;
	p->patch_timer = 0;
	p->haste = 0;
	p->splat_left = 0;
	p->splat_timer = 0;
	p->spike_timer = 0;
	p->rain_timer = 0.0f;
	p->rain_left = 0;
	p->rain_tick = 0; p->rain_total = 0; p->rain_seed = 0;  /* v188 */
	/* v87：Z 系列植物落地即开始生成计时
	 * （原作 BatchUpdate 首帧 Run("Spawn")；映射见 ALLY_SPAWN_DEFS）
	 * v311：间隔改由 pb_ally_spawn_interval() 给（默认 25s，僵尸猫尾草 20s）。 */
	p->spawn_timer = pb_is_ally_spawn(p->type) ? pb_ally_spawn_interval(p->type) : 0.0f;
	/* 土豆雷：种下开始上膛倒计时（原作 readyTime=15s）。
	 * 非土豆雷 arm_timer=0 且 armed=1，下面所有判定都直接放过。 */
	p->arm_timer = pb_mine_arm_time(p->type);
	p->armed = (p->arm_timer > 0.0f) ? 0 : 1;
	/* Self-detonating plants use the source clip duration as a fallback.
     * If the clip is registered, battle_plants starts it immediately. */
	p->explode_timer = pb_explode_fuse(p->type);
	p->floating = floating;
	p->slot = slot;
	p->shield = 0;
	p->shield_hp = 0;

	/* v135：壳与宿主的绑定统一交给 plant_shield_bind_cell(w, r, c)。
	 * 原作保护壳是套在别的植物上的（plantCover 列表），宿主可能是主位、
	 * 水生、莲叶或花盆。这里以前写死 GROUND 槽，后三类宿主一律绑不上，
	 * 罩了壳也照样啃里面那株；而且「先有壳、后种宿主」的方向要单独补。
	 * 现在两个方向一次算完，下面任何槽位落位都走同一条规则。
	 * 加农炮与壳完全互斥，在上面入口已双向拒绝，不会走到这里。 */
	/* ---- v221：猫窝这类「护盾 + 必须替换底座」的植物，底座要先撤再绑定 ----
	 * 它落在 SURROUND 槽，而底座（莲叶）在 LILYPAD 槽。若先绑再撤：
	 * plant_shield_bind_cell() 会把刚种下的壳挂到莲叶身上，紧接着下面
	 * upg_bases 那段 plant_destroy(莲叶, REPLACE) 走 plant_shield_unbind()，
	 * 一看「宿主身上的 shield == 这个壳」就把壳实体一起清掉 —— 刚种下的
	 * 猫窝当场消失。所以这里先撤底座，再让 bind_cell 走「孤壳」路径
	 * （没有宿主就不绑定）；等玩家往里种东西时，那条落位路径会再绑一次。
	 * 非 SURROUND 的升级植物（猫尾草等）不受影响，仍走原来的顺序。 */
	if (slot == TD_SLOT_SURROUND && upg_bases) {
		for (int s = 0; s < TD_SLOT_COUNT; ++s) {
			Plant *b = &ctx->world->plants[r][c][s];
			if (!b->used || b == p) continue;
			const char *bn = pb_save_name(b->type);
			for (int i = 0; i < upg_n; ++i)
				if (pb_base_match(upg_bases[i], bn)) {
					if (!upg_base_type) upg_base_type = b->type; /* v301 */
					plant_destroy(ctx->world, b, PLANT_DIE_REPLACE, NULL);
					break;
				}
		}
	}
	plant_shield_bind_cell(ctx->world, r, c);

	/* v38：一次性免费卡（备用物资掉的种子包）种掉后从卡槽移除。
	 * 原作拾取的 packet 是一张独立的一次性卡，不是常驻卡位。 */
	/* v127：落位后规则（睡眠 / 金卡 / 咖啡豆 / 促销豆 PreSpawn）。
	 * 必须在 plant_consume_card 之前读 sd —— once 卡会搬移整个 seeds 数组。 */
	battle_plants_on_placed(ctx->world, r, c, slot, sd);
	/* v222：还原旧株的睡眠 / 冻结状态（顺序在 on_placed 之后，否则会被
	 * 它按新株规则重算的白天睡眠覆盖）。 */
	plant_carry_apply(p, &carry, carry_ok);
	/* v206：升级植物替换底座。刚落位的升级植物已在 GROUND 槽，底座在另一槽，
	 * 这里清掉它（不跑亡语），实现「种下即替换莲叶」。upg_bases 在上面的
	 * 前置校验里已经算好，没登记过的植物为 NULL -> 整段跳过。 */
	if (upg_bases) {
		for (int s = 0; s < TD_SLOT_COUNT; ++s) {
			Plant *b = &ctx->world->plants[r][c][s];
			if (!b->used) continue;
			const char *bn = pb_save_name(b->type);
			for (int i = 0; i < upg_n; ++i)
				if (pb_base_match(upg_bases[i], bn)) {
					if (!upg_base_type) upg_base_type = b->type; /* v301 */
					plant_destroy(ctx->world, b, PLANT_DIE_REPLACE, NULL);
					break;
				}
		}
	}
	/* v301：底座是魔法树根 -> 换上来的这株吃 MagicRootHaste（×2 攻速 30s）。
	 * 原作是 MagicRoot 的 coverEvents（CoverAddBuff）在「被覆盖」那一刻触发，
	 * 见 battle_plants.c::battle_plants_apply_magic_root_haste 的说明。 */
	battle_plants_apply_magic_root_haste(ctx->world, p, upg_base_type);
	/* v208：双底座植物替换**右半格**那只底座。本格那只已在上面
	 * plant_place_init 的 memset 里被顶掉，这里只管扩展格。
	 * REPLACE 死法 = 不跑亡语（豌豆射手本来也没有），与升级底座同口径。 */
	if (dual_bases) {
		int span2 = pb_plant_col_span(p->type);
		/* v380（用户）：同格那只底座不再保证被 memset 顶掉（豌豆花盆在 POT
		 * 槽，豌豆大炮在 GROUND 槽），所以从 k=0 起扫两格、跳过刚落位的自己，
		 * 让「两格底座都被替换掉」的口径对花盆底座同样成立。 */
		for (int k = 0; k < span2; ++k) {
			int cc = c + k;
			if (cc < 0 || cc >= COLS) continue;
			for (int s = 0; s < TD_SLOT_COUNT; ++s) {
				Plant *b = &ctx->world->plants[r][cc][s];
				if (!b->used || b == p) continue;
				const char *bn = pb_save_name(b->type);
				for (int i = 0; i < dual_n; ++i)
					if (pb_base_match(dual_bases[i], bn)) {
						plant_destroy(ctx->world, b, PLANT_DIE_REPLACE, NULL);
						break;
					}
			}
		}
	}
    plant_consume_card(ctx, sd, selected_packet);
	audio_sfx_play("Plant");
	ctx->world->drag_mode = 0;
	/* 排山倒海（MiniGames_Level11_1..5）：种一株 -> 整列铺满同种植株（免费、不递归）。 */
	if (level_is_paishan_daohai(ctx->level))
		paishan_fill_column(ctx, p->type, r, c);
	return 1;
}

/* ---- 植物落位初始化（唯一入口）----
 *
 * 任何「把一株植物放到格子上」的路径都必须走这里：玩家种植、关卡预置植物
 * （屋顶花盆、泳池莲叶…）。这样槽位复用时旧状态一定被彻底清掉。
 *
 * 为什么必须 memset：格子内存是复用的，前一株被铲/被打死后字段还留着。
 * 以前逐个字段手动清零，每加一个状态变量就得记得补一行 —— 漏掉的那些
 * （sun_seeded 首产阳光、grow_timer/grown 成长、freeze 冻结剩余）会被新
 * 植物继承，表现为「新种的阳光菇不产第一个阳光」「成长植物提前成熟」
 * 「刚种下就僵在那儿不动」。整体清空之后不再有这类遗漏。
 *
 * hp_mul 是作弊倍率（[CHEAT] 植物血量 x10），普通路径传 1。
 */
static void plant_place_init(Game *w, int type, int r, int c, int slot,
                             int floating, int hp_mul) {
	Plant *p = &w->plants[r][c][slot];
	/* v222：槽位若已有植物（亡语接替 / 覆盖落位 / 排山倒海整列铺），先记下
	 * 它的跨代状态，落位并跑完 on_placed 后再还原。 */
	PlantCarryState carry;
	int carry_ok = plant_carry_take(p, &carry);
	memset(p, 0, sizeof(*p)); plant_sprite_new_instance(p);
	p->used = 1;
	p->type = type;
	p->row = r; p->col = c;   /* v134：见玩家种植路径的同名注释 */
	p->visual_time = 0.0f;
	p->visual_action = (PlantVisualAction){0};
	/* [CHEAT] 植物血量 x10 */
	p->hp = p->max_hp = pdef(p->type)->hitpoints * (float)hp_mul;
	/* v215：受伤的高坚果出场只有 400 血，但上限仍是数据表里的 8000。 */
	if (!strcmp(pdef(p->type)->saveName, "PlantHurtTallnut"))
		p->hp = 400.0f * (float)hp_mul;
	/* 僵尸坚果：落地即开始生成计时（原作 BatchUpdate 首帧 Run("Spawn")）
	 * v311：间隔同上，读 pb_ally_spawn_interval()。 */
	p->spawn_timer = pb_is_ally_spawn(p->type) ? pb_ally_spawn_interval(p->type) : 0.0f;
	/* 土豆雷：种下开始上膛倒计时（原作 readyTime=15s）。
	 * 非土豆雷 arm_timer=0 且 armed=1，下面所有判定都直接放过。 */
	p->arm_timer = pb_mine_arm_time(p->type);
	p->armed = (p->arm_timer > 0.0f) ? 0 : 1;
	/* v163：与玩家种植同一条首装填规则（预置的加农炮也是 3 秒可开炮）。 */
	p->act_timer = pb_cannon_initial_charge(p->type);
	/* 灰烬型自爆引信（v66）：樱桃炸弹/辣椒这类种下后倒计时自爆，
	 * 时长取原作 Explode 剪辑长度；非自爆型为 0。 */
	p->explode_timer = pb_explode_fuse(p->type);
	p->floating = floating;
	p->slot = slot;

	/* v135：与玩家种植同一条绑定规则（含「先有壳、后落宿主」的接管）。
	 * 关卡预置 / 亡语接替 / 魔术豆复原都经这里，缺了这一步壳就只是贴图。 */
	plant_shield_bind_cell(w, r, c);
	/* v127：关卡预置的蘑菇同样按昼夜入睡（没有卡，sd = NULL）。 */
	battle_plants_on_placed(w, r, c, slot, NULL);
	/* v222：还原旧株的睡眠 / 冻结状态（必须在 on_placed 之后）。 */
	plant_carry_apply(p, &carry, carry_ok);
}

/* 排山倒海（MiniGames_Level11_1..5）：种一株 -> 整列铺满同种植株。
 * 用户口径：是「一列」（同一个 col、所有 row），不是「一行」——之前遍历
 * cols 写成了横向铺满，方向反了 90 度。
 * 直接复用 plant_place_init 落位，不消耗阳光/卡片/CD；plant_place_init 内部
 * 不回调 battle_actions_plant，因此不会递归触发整列铺满。
 * 克隆只填「合法空位」，判据全部收在 battle_actions_paishan_clonable()：
 * 渲染层的整列虚影调同一个函数，保证「有虚影 = 真能种」。 */
static void paishan_fill_column(BattleActions *ctx, int type, int r, int c) {
	if (!ctx || !ctx->world || !ctx->level) return;
	if (type < 1 || type > TD_PLANT_COUNT) return;
	int slot = pb_slot_of(type);
	if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
	int floating = pb_is_floating(type);
	for (int rr = 0; rr < ctx->world->rows; rr++) {
		if (rr == r) continue;                   /* 玩家已种的那株跳过 */
		if (!battle_actions_paishan_clonable(ctx->world, ctx->level, type, rr, c)) continue;
		plant_place_init(ctx->world, type, rr, c, slot, floating, 1);
	}
}

/* ---- 开局预置植物（原作关卡 PreSpawn.Packet[]）----
 * 杂交版把「屋顶关 3 列花盆」「裸地关的花盆/向日葵」「泳池预置莲叶」都写在这张表里
 * （Chapter1~10 共 42 关、578 条，其中 540 条是花盆）。屋顶瓦片格不能直接种，
 * 这些预置花盆就是玩家的落脚点，缺了整关没法种。
 * 非植物条目（ChestCoinGold 金币箱、ZombieBoss 僵王）由各自系统处理，这里跳过。 */
/* v164：强制落位（见 battle_actions.h 的说明）。孤壳南瓜 / 孤立阳光雷
 * 都是原作落点脚本直接 Plant() 出来的，不受「必须有宿主」限制。 */
int battle_actions_pick_for_cell(BattleActions *ctx, int row, int col) {
    Game *world = ctx->world;
    if (world->card_focus || world->selected_packet || world->hammer_mode ||
        world->shovel || world->cannon_armed || world->seed_count <= 0 ||
        row < 0 || row >= world->rows || col < 0 || col >= COLS) return 0;
    unsigned cond = cell_cond_for_plant(world, ctx->level, row, col);
    int support = -1;
    if (cond & MAP_COND_ROOF) support = TD_SLOT_POT;
    const Plant *pot = &world->plants[row][col][TD_SLOT_POT];
    if ((cond & MAP_COND_WATER) && !(cond & MAP_COND_LILYPAD) &&
        !(pot->used && pb_is_water_pot(pot->type))) support = TD_SLOT_LILYPAD;
    if (support >= 0 && world->plants[row][col][support].used) support = -1;
    int start = world->selected >= 0 && world->selected < world->seed_count ? world->selected : 0;
    BattleActions preview = *ctx;
    preview.preview = 1;
    for (int pass = support >= 0 ? 0 : 1; pass < 2; ++pass) {
        for (int offset = 0; offset < world->seed_count; ++offset) {
            int index = (start + offset) % world->seed_count;
            if (pass == 0 && pb_slot_of(world->seeds[index+1].plant_type) != support) continue;
            preview.preview_seed = index + 1;
            if (!battle_actions_plant(&preview, row, col)) continue;
            world->selected = index;
            world->card_focus = 1;
            return 1;
        }
    }
    return 0;
}

static int preview_sun_free(void) { return 1; }
static int preview_sun_limited(void) { return 0; }

int battle_actions_can_plant(const Game *world, const TowerDefenseLevelConfig *level,
                             int row, int col, int sun_free) {
    BattleActionRules rules = {.cheat_sun_free = sun_free ? preview_sun_free : preview_sun_limited};
    BattleActions ctx = {.world = (Game *)world, .level = level, .rules = &rules, .preview = 1};
    return battle_actions_plant(&ctx, row, col);
}

int battle_actions_plant_forced(Game *w, int type, int r, int c) {
	if (!w || type < 1 || type > TD_PLANT_COUNT) return 0;
	if (r < 0 || r >= w->rows || c < 0 || c >= COLS) return 0;
	int slot = pb_slot_of(type);
	if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
	if (w->plants[r][c][slot].used) return 0;
	/* 弹坑 / 水面这类硬地形仍然拒绝（原作 CanPacketPlant 的等价判定）；
	 * 只跳过 SURROUND 的宿主检查。 */
	if (battle_map_cell_is_blocked(g_level, r, c)) return 0;
	plant_place_init(w, type, r, c, slot, pb_is_floating(type), 1);
	return w->plants[r][c][slot].used ? 1 : 0;
}

/* v304：覆盖式落位（见头文件）。与 plant_forced 唯一的差别是不看
 * 「目标槽已占用」—— 宝石炸弹原地变宝藏树桩时，占着那一格的就是它自己。 */
int battle_actions_plant_replace(Game *w, int type, int r, int c) {
	if (!w || type < 1 || type > TD_PLANT_COUNT) return 0;
	if (r < 0 || r >= w->rows || c < 0 || c >= COLS) return 0;
	int slot = pb_slot_of(type);
	if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
	if (battle_map_cell_is_blocked(g_level, r, c)) return 0;
	plant_place_init(w, type, r, c, slot, pb_is_floating(type), 1);
	return w->plants[r][c][slot].used ? 1 : 0;
}

void battle_actions_preplant(Game *w, int type, int r, int c) {
	if (!w || type < 1 || type > TD_PLANT_COUNT) return;
	if (r < 0 || r >= w->rows || c < 0 || c >= COLS) return;
	int slot = pb_slot_of(type);
	if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
	/* v137 特例：只有「玩家拿卡主动种」才允许在空地上放一个孤壳
	 * （pb_can_place() 已放开，孤壳是合法实体）。本函数是另外三条路径
	 * 的统一入口，都不经过 pb_can_place()：
	 *   1) 关卡预置   battle_actions_apply_preplants()
	 *   2) 亡语接替   death_respawn_consume()   (battle_plants.c)
	 *   3) 魔术豆复原 magic_restore_consume()   (battle_plants.c)
	 * 按需求这三条一律要求同格已有可保护的宿主，否则直接丢弃这次落位，
	 * 绝不在空地上造出没有保护对象的孤壳。玩家自己种的孤壳不受这里影响。 */
	if (slot == TD_SLOT_SURROUND) {
		unsigned occ = 0;
		for (int k = 0; k < TD_SLOT_COUNT; k++)
			if (k != TD_SLOT_SURROUND && w->plants[r][c][k].used)
				occ |= 1u << k;
		if (pb_shield_host_slot(occ) < 0) return;
	}
	if (w->plants[r][c][slot].used) return;
	plant_place_init(w, type, r, c, slot, pb_is_floating(type), 1);
}

/* ---- 预置的非植物实体：占格障碍 ----
 *
 * 数据只有一处：orig/td_gravestone.h 的 TD_GRAVESTONES[]（16 种墓碑/符文石/宝箱，
 * 名字 -> hitpoints + 外观，由 tools/gen_grave_tables.py 从角色 .res 生成）。
 * 本文件只负责把它翻成运行时动作：命中就落一座 Grave，不命中（僵王这类纯角色）不管。
 *
 * 为什么这层必须有：这些名字不在 TD_PLANTS 里，pb_type_of_name() 返回 0。
 * v79 及以前对 type<=0 的条目直接 continue，于是第 7 章宝藏岛 4 关的 17 个宝箱
 * 全被静默丢弃 —— 格子看着是空的，但原作里宝箱占着、种不了。 */
int battle_actions_preplant_blocker(const char *name, float *hp, int *kind) {
	return battle_world_grave_info(name, hp, kind);
}

void battle_actions_apply_preplants(Game *w, const char *level_name) {
	if (!w || !level_name) return;
    if (battle_is_dave_frost_intro(level_name))
        battle_actions_preplant(w, pb_type_of_name("PlantJalaSunShroom"), 1, 1);
	for (int i = 0; i < TD_PREPLANT_COUNT; i++) {
		const TDPreplant *pp = &TD_PREPLANTS[i];
		if (strcmp(pp->level, level_name)) continue;
		/* v223（维护者 2026-11-12）：第一章不再预置花盆。
		 * 第 11~15 关的 json 里 PreSpawn 铺了 5 行 x 3 列 = 15 个 PlantPot，
		 * 可前院草坪本来就能直接种，这些花盆只是白占格子。
		 * 只砍 Chapter1：第 2/5/6/8 章的同类预置是屋顶瓦片 / 水面 / 禅境
		 * 的落脚点，去掉会让那些格子直接种不了。
		 * 关卡名形如 Level1_11；"Level1_" 前缀不会误伤 Level10_*。 */
		if (!strncmp(level_name, "Level1_", 7) && !strcmp(pp->plant, "PlantPot"))
			continue;
		int type = pb_type_of_name(pp->plant);
		if (type > 0) {
			battle_actions_preplant(w, type, pp->row, pp->col);
			continue;
		}
		/* 非植物：占格障碍（宝箱）落位，其余（僵王）忽略。 */
		float hp = 0.0f;
		int kind = 0;
		if (battle_actions_preplant_blocker(pp->plant, &hp, &kind))
			battle_world_spawn_grave_kind(w, pp->row, pp->col, hp, kind, pp->plant);
	}
    /* 挑战关卡不在主线 TD_PREPLANTS 表里：屋顶关(1_3)开局 3 列花盆，
     * 瓦片格本身不能种，少了这些花盆整关无处落脚。 */
    for (int i = 0; i < CHALLENGE_PREPLANT_COUNT; i++) {
        const TDPreplant *pp = &CHALLENGE_PREPLANTS[i];
        if (!pp->level || strcmp(pp->level, level_name)) continue;
        int type = pb_type_of_name(pp->plant);
        if (type > 0) {
            battle_actions_preplant(w, type, pp->row, pp->col);
            continue;
        }
        /* v129：挑战关的 146 个非植物预置（弹坑/墓碑/符文石/宝箱/
         * 泳圈/护盾道具）同样占格挡种植，走与主线一致的占格障碍分支。 */
        float hp = 0.0f;
        int kind = 0;
        if (battle_actions_preplant_blocker(pp->plant, &hp, &kind))
            battle_world_spawn_grave_kind(w, pp->row, pp->col, hp, kind, pp->plant);
    }
    /* 小游戏 58 关的开局预置（花盆 / 保龄球 / 传送门 / 墓碑等），
     * 与挑战关同结构，按关卡名查表。 */
    for (int i = 0; i < MINIGAME_PREPLANT_COUNT; i++) {
        const TDPreplant *pp = &MINIGAME_PREPLANTS[i];
        if (!pp->level || strcmp(pp->level, level_name)) continue;
        int type = pb_type_of_name(pp->plant);
        if (type > 0) { battle_actions_preplant(w, type, pp->row, pp->col); continue; }
        float hp = 0.0f;
        int kind = 0;
        if (battle_actions_preplant_blocker(pp->plant, &hp, &kind))
            battle_world_spawn_grave_kind(w, pp->row, pp->col, hp, kind, pp->plant);
    }
    /* v133：新格式（Feature[]）关卡的开局预置。gen_levels.py 只读顶层
     * PreSpawn.Packet，第 9/10 章这批花盆/莲叶/路障此前整批丢失：
     * 瓦片格没花盆就无处落脚，CloneTank / FloorQX 没落位就凭空多出可种格。
     * 表里只含已移植且不在上面三张表里的关卡，不会重复放置。 */
    for (int i = 0; i < TD_PREPLANT_EXTRA_COUNT; i++) {
        const TDPreplantExtra *pp = &TD_PREPLANTS_EXTRA[i];
        if (strcmp(pp->level, level_name)) continue;
        int type = pb_type_of_name(pp->plant);
        if (type > 0) { battle_actions_preplant(w, type, pp->row, pp->col); continue; }
        float hp = 0.0f;
        int kind = 0;
        if (battle_actions_preplant_blocker(pp->plant, &hp, &kind))
            battle_world_spawn_grave_kind(w, pp->row, pp->col, hp, kind, pp->plant);
    }
}

void battle_actions_collect_suns(BattleActions *ctx) {
	if (ctx->world->state != ST_PLAY) return;
	/* v114：圈键收集全部阳光改为「全部飞向卡槽」，到达后逐个入账。
	 * 飞行结束才 +sun，视觉与数值同步，避免「瞬间满阳光」的突兀。 */
	int any = 0;
	for (int i = 0; i < SUN_POOL_MAX; i++) {
		Sun *s = &ctx->world->suns[i];
		if (!s->used || s->flying || s->insp) continue;
		s->flying = 1;
		s->fly_t = 0.0f;
		s->fly_x0 = s->x;
		s->fly_y0 = s->y;
		any = 1;
	}
	if (any) audio_sfx_play_pick("Sun", 4);
}


int battle_actions_collect_sun_point(BattleActions *ctx, int sx, int sy) {
	float rad = S(52.0f);
	for (int i = 0; i < SUN_POOL_MAX; i++) {
		Sun *s = &ctx->world->suns[i];
		if (!s->used || s->flying) continue;
		float dx = s->x - (float)sx;
		float dy = s->y - (float)sy;
		if (dx * dx + dy * dy < rad * rad) {
			/* v114：与圈键拾取一致，触发飞向阳光卡槽的动画，到达后入账。 */
			s->flying = 1;
			s->fly_t = 0.0f;
			s->fly_x0 = s->x;
			s->fly_y0 = s->y;
			audio_sfx_play_pick("Sun", 4);
			return 1;
		}
	}
	return 0;
}

/* 点临时卡只切换选中；成功种植后才消耗，不占固定卡槽。 */
static int collect_packet_at(BattleActions *ctx, float cx, float cy, float radius) {
    for (int i=0;i<PACKET_POOL_MAX;++i) {
        Packet *pk=&ctx->world->packets[i];
        if (!pk->used) continue;
        float dx=pk->x-cx, dy=(pk->y - PACKET_CARD_H*0.5f)-cy;  /* 命中圆心移到 100x140 卡牌中心 */
        if (dx*dx+dy*dy<radius*radius) {
            ctx->world->selected_packet=(ctx->world->selected_packet==i+1) ? 0 : i+1;
            ctx->world->shovel=0;
            /* 23:6x 临时卡自己就是焦点，别和卡槽焦点并存；换工具同时取消瞄准。 */
            ctx->world->card_focus=0;
            battle_actions_cancel_cannon(ctx);
            audio_sfx_play("PacketPick");
            return 1;
        }
    }
    return 0;
}

int battle_actions_collect_packet_point(BattleActions *ctx, int sx, int sy) {
	/* v115：卡从 40 放大到 60（+50%），圆形命中半径也同步 52 -> 78 世界单位，
	 * 否则卡片上半截点不到。绘制与拾取共用 battle_render.h 的常量。 */
	return collect_packet_at(ctx, (float)sx, (float)sy, PACKET_CARD_HIT_RADIUS);
}

/* v118 拾取金币/钻石：点击瞬间只让钱袋亮起来、钱币起飞，不增加余额。
 * 账户要等 battle_world_update_pickups() 把钱送到 (554,524) 才记入
 * coin_balance/coin_credit（进而由 app.c 结算进 app.coins）。
 * 命中半径固定，钻石与金币同大小。 */
static int collect_coin_at(BattleActions *ctx, float cx, float cy, float radius) {
	for (int i = 0; i < COIN_POOL_MAX; i++) {
		Coin *c = &ctx->world->coins[i];
		if (!c->used || c->flying) continue;
		float dx = c->x - cx, dy = c->y - cy;
		if (dx * dx + dy * dy < radius * radius) {
			/* v202：礼盒不是钱 —— 点开就地入账，不飞钱袋。
			 * 原作 Coin::COIN_PRESENT_PLANT 也是点击 -> PresentOpen -> 进禅境，
			 * 让一个礼物盒飞进钱袋反而看不懂。flying==2 复用成「已入账、
			 * 原地淡出」状态，渲染那边据此换成打开的礼盒。 */
			if (c->kind == COIN_KIND_ZEN_PLANT) {
				battle_world_grant_coin(ctx->world, c);
				c->flying = 2;
				c->fly_t = 0.0f;
				ctx->world->coin_pick_events++;  /* v125：拾取事件脉冲 */
				audio_sfx_play(coin_pick_audio(c->kind));   /* 非币类播 Prize */
				return 1;
			}
			c->flying = 1;
			c->fly_t = 0.0f;
			c->fly_x0 = c->x;
			c->fly_y0 = c->y;
			ctx->world->coin_pick_events++;  /* v125：拾取事件脉冲 */
			/* v122：原作 pickAudio 默认 "CoinPick"，钻石有独立音效
			 * （pck 里 Asset/Audio/Sfx/GUI/Coin/Diamond.ogg）。 */
			audio_sfx_play(coin_pick_audio(c->kind));   /* v201：非币类播 Prize */
			return 1;
		}
	}
	return 0;
}

int battle_actions_collect_coin_point(BattleActions *ctx, int sx, int sy) {
	return collect_coin_at(ctx, (float)sx, (float)sy, S(52.0f));
}

/* ---- v91 加农炮手动开火（原作 CannonComponent.mode="Marker"）----------
 * 交互：点一下已装填的加农炮 -> 这门炮进入瞄准态 -> 再点草坪任意格即发射；
 *       再点自己 / 选卡 / 拿铲子 / ○ 取消。瞄准准星按钮与贴图暂不做
 *       （维护者明确可以先不做），场上用装填指示 + 炮身高亮代替。
 *
 * 两格炮的右半格没有实体（v79 起不建影子），grid_plant_at() 会把点在
 * 右半格的输入反查回左邻本体；瞄准态只记本体格与槽位。
 *
 * 与种植的优先级：手上选中的卡若还能种进这一格（例如南瓜壳套在炮身上、
 * 或卡槽是另一种槽位），保留原种植语义；只有「这格本来种不下去」才把
 * 点击解释成选炮，避免抢掉合法的同格叠加种植。 */
BattleCannonFireFn battle_actions_cannon_fire;   /* battle.c::battle_start 注册 */
BattleCannonFirePxFn battle_actions_cannon_fire_px; /* v170：像素落点版，同上注册 */

void battle_actions_cancel_cannon(BattleActions *ctx) {
	if (!ctx || !ctx->world) return;
	ctx->world->cannon_armed = 0;
	ctx->world->cannon_armed_slot = 0;
	ctx->world->cannon_drag = 0;
	ctx->world->cannon_drag_moved = 0;
	ctx->world->cannon_pending = 0;
}

/* 找出 (row,col) 实际指向的加农炮本体，回填本体格 + 槽位。
 *
 * 分两步：
 *   1. **按格**：本格有炮就用本格，本格空但左邻是两格炮就用左邻那株
 *      （grid_plant_at 已经把「点两格炮的右半格」反查成左邻本体）。
 *   2. **按炮身矩形**（只有触摸带坐标时）：炮身贴图比两格足迹宽、顶部也高出
 *      一格，点在炮身边缘会算成邻格而扑空 —— 见
 *      battle_geometry.h::grid_cannon_body_hit() 里的实测数字。
 *
 * 第 2 步只在**被点的那一格完全空着**时启用：邻格里真有植物就老实按格判定，
 * 绝不从别的植物手里抢这一点。调用方保证手里没有卡（有焦点时不会走到这里）。 */
static int cell_has_any_plant(const Game *w, int row, int col) {
	for (int s = 0; s < TD_SLOT_COUNT; ++s)
		if (w->plants[row][col][s].used) return 1;
	return 0;
}

/* 精确格取本体。 */
static Plant *cannon_at_cell(Game *w, int row, int col, int *pr, int *pc, int *slot) {
	if (!w || row < 0 || row >= w->rows || col < 0 || col >= COLS) return NULL;
	for (int s = 0; s < TD_SLOT_COUNT; ++s) {
		Plant *p = grid_plant_at(w, row, col, s);
		if (!p || !p->used || !pb_is_cannon(p->type)) continue;
		int own_col = w->plants[row][col][s].used ? col : col - 1;
		if (own_col < 0) continue;
		*pr = row; *pc = own_col; *slot = s;
		return &w->plants[row][own_col][s];
	}
	return NULL;
}

/* has_point=0 时纯按格（键盘 / 主机探针）；has_point=1 时带炮身矩形兜底。 */
static Plant *cannon_at(Game *w, int row, int col, float sx, float sy, int has_point,
                        int *pr, int *pc, int *slot) {
	Plant *p = cannon_at_cell(w, row, col, pr, pc, slot);
	if (p || !has_point || !w) return p;
	if (cell_has_any_plant(w, row, col)) return NULL;   /* 这格有别的植物：不抢 */
	for (int dr = -1; dr <= 1; ++dr) {
		int r = row + dr;
		if (r < 0 || r >= w->rows) continue;
		for (int dc = -2; dc <= 2; ++dc) {
			int c = col + dc;
			if (c < 0 || c >= COLS) continue;
			for (int s = 0; s < TD_SLOT_COUNT; ++s) {
				Plant *q = grid_plant_at(w, r, c, s);
				if (!q || !q->used || !pb_is_cannon(q->type)) continue;
				int own = w->plants[r][c][s].used ? c : c - 1;
				if (own < 0) continue;
				if (!grid_cannon_body_hit(r, own, pb_plant_col_span(q->type),
				                          terrain_surface_dy_cell(w, r, own), sx, sy)) continue;
				*pr = r; *pc = own; *slot = s;
				return &w->plants[r][own][s];
			}
		}
	}
	return NULL;
}

/* 23:6x：种植优先级改由「焦点」决定，不再在这里逐条推测。
 *
 * 原 cannon_plant_first 试图用「选中卡的槽位在这格是否已被占」预测这次
 * 点击该种植还是该开炮，结果咖啡豆 / 花盆这类能落到炮身上的卡把点击
 * 全吃成种植，装填好的炮永远选不中（用户 23:5x 反馈「种了覆盖植物就
 * 点不动炮」）。现在规则只有一条：
 *
 *   有焦点 → 调用方先试种，种不下就交出焦点（原作 ClearCursor）；
 *   无焦点 → 草坪点击才轮到开炮。
 *
 * 所以这里只保留一道硬闸：手里还拿着卡就绝不抢。
 */
static int cannon_tap_impl(BattleActions *ctx, int row, int col,
                           float sx, float sy, int has_point) {
	if (!ctx || !ctx->world) return 0;
	Game *w = ctx->world;
	/* v380（用户）：生命重塑者种植优先级高于开炮。手里拿着这张卡时，
	 * 点炮台格不该被 cannon_tap 先抢走 —— 返回 0 让 battle_input 落到
	 * drag_mode=3 的种植路径，松手时 battle_actions_plant 照常覆盖上去。 */
	if (w->card_focus && !w->selected_packet) {
		int si = w->selected + 1;
		if (si >= 1 && si <= w->seed_count && pb_is_relife(w->seeds[si].plant_type))
			return 0;
	}
	/* 钩子未注册（例如 host 差分探针）时完全退回改动前的语义。 */
	if (w->state != ST_PLAY || !battle_actions_cannon_fire) return 0;
	/* 未瞄准时必须有合法格号（选炮要按格 / 炮身矩形）；
	 * 瞄准态允许 row/col 为 -1 —— 像素落点可以落在草坪之外（v170）。 */
	if (!w->cannon_armed &&
	    (row < 0 || row >= w->rows || col < 0 || col >= COLS)) return 0;

	if (w->cannon_armed) {
		int idx = w->cannon_armed - 1;
		int pr = idx / COLS, pc = idx % COLS;
		int slot = w->cannon_armed_slot - 1;
		if (pr < 0 || pr >= w->rows || pc < 0 || pc >= COLS ||
		    slot < 0 || slot >= TD_SLOT_COUNT) {
			battle_actions_cancel_cannon(ctx);
			return 0;
		}
		/* 再点这门炮（含两格炮的右半格）= 取消瞄准，不浪费一发装填。 */
		Plant *own = &w->plants[pr][pc][slot];
		int span = (own->used && pb_is_cannon(own->type))
		           ? pb_plant_col_span(own->type) : 1;
		if (has_point && row == pr && col >= pc && col < pc + span) {
			battle_actions_cancel_cannon(ctx);
			return 1;
		}
		/* v170：触摸 / 鼠标带像素 → 落点直接用手点的那一点（与格子解耦）；
		 * 键盘 / 探针只有格号 → 仍走格心版本。 */
		if (has_point && battle_actions_cannon_fire_px)
			(void)battle_actions_cannon_fire_px(w, pr, pc, slot, sx, sy);
		else
			(void)battle_actions_cannon_fire(w, pr, pc, slot, row, col);
		battle_actions_cancel_cannon(ctx);
		return 1;   /* 瞄准态下的点击一律被消费，不退回去种植 */
	}

	int pr, pc, slot;
	Plant *p = cannon_at(w, row, col, sx, sy, has_point, &pr, &pc, &slot);
	if (!p || !battle_cannon_ready(w, pr, pc, slot)) return 0;
	w->cannon_armed = pr * COLS + pc + 1;
	w->cannon_armed_slot = slot + 1;
	return 1;
}

/* 纯按格（键盘 / 主机探针 / 拖放落点这类已经有格号的调用）。 */
int battle_actions_cannon_tap(BattleActions *ctx, int row, int col) {
	return cannon_tap_impl(ctx, row, col, 0.0f, 0.0f, 0);
}

/* 触摸入口：先按格，再按炮身矩形兜底（点炮身边缘也能选中）。 */
int battle_actions_cannon_tap_at(BattleActions *ctx, int sx, int sy) {
	if (!ctx || !ctx->world) return 0;
	int r = 0, c = 0;
	if (!grid_cell_at_screen(ctx->world, sx, sy, &r, &c)) return 0;
	return cannon_tap_impl(ctx, r, c, (float)sx, (float)sy, 1);
}

/* v170：像素落点入口 —— 触屏抬手位置直接作为落点（与格子解耦）。
 * row/col 只用于「再点炮本体 = 取消」的命中判定；草坪外取不到格时传 -1，
 * 瞄准态下照样按像素开炮（cannon_tap_impl 已放宽该闸门）。 */
int battle_actions_cannon_tap_px(BattleActions *ctx, float sx, float sy) {
	if (!ctx || !ctx->world) return 0;
	int r = 0, c = 0;
	int on = grid_cell_at_screen(ctx->world, (int)sx, (int)sy, &r, &c);
	return cannon_tap_impl(ctx, on ? r : -1, on ? c : -1, sx, sy, 1);
}

