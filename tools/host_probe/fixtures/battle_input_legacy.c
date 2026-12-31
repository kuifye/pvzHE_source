/* Frozen pre-extraction interaction and input code; test only. */
#include <string.h>
#include "battle.h"
#include "battle_geometry.h"
#include "battle_render.h"
#include "plant_behavior.h"
#include "input_probe_bindings.h"
extern BattleInputFrame inp;
extern const TowerDefenseLevelConfig *g_level;
extern int s_hp_mult,s_seeds[8],s_seed_n;
int cheat_sun_free(void);int cheat_no_cd(void);int cheat_hp_multiplier(void);int input_repeat(unsigned int);void battle_tick(float);
static const TowerDefensePlantRow *pdef(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return &TD_PLANTS[0];
	return &TD_PLANTS[type - 1];
}
static int line_ok(int row) {
	if (row < 0 || row >= ROWS) return 0;
	if (!g_level) return 1;
	return (g_level->lineMask >> row) & 1;
}
static int plant_ok(int row) {
	if (row < 0 || row >= ROWS) return 0;
	if (!g_level) return 1;
	return (g_level->plantMask >> row) & 1;
}
static void collect_sun_at(float cx, float cy, float radius) {
	for (int i = 0; i < 32; i++) {
		Sun *s = &g.suns[i];
		if (!s->used) continue;
		float dx = s->x - cx, dy = s->y - cy;
		if (dx * dx + dy * dy < radius * radius) {
			g.sun += s->value;
			s->used = 0;
			return;
		}
	}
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
 * 只挖一个槽：莲叶被铲掉上面的水生还站着（原作也允许）。 */
static const int DIG_SLOT_ORDER[TD_SLOT_COUNT] = {
	TD_SLOT_AIR, TD_SLOT_SURROUND, TD_SLOT_GROUND,
	TD_SLOT_WATER, TD_SLOT_POT, TD_SLOT_LILYPAD
};
static int dig_cell(int r, int c) {
	if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return 0;
	for (int i = 0; i < TD_SLOT_COUNT; i++) {
		Plant *p = &g.plants[r][c][DIG_SLOT_ORDER[i]];
		if (!p->used) continue;
		p->used = 0;
		return 1;
	}
	return 0;
}

/* v38 前置声明：定义在触摸输入区（collect_sun_point 旁） */
static int collect_packet_at(float cx, float cy, float radius);

static void battle_action_cursor(void) {
	if (g.state != ST_PLAY) return;
	float cx = cell_cx(g.cursor_col), cy = cell_cy(g.cursor_row);
	/* 优先收阳光 */
	float before = g.sun;
	collect_sun_at(cx, cy, 70.0f);
	if (g.sun != before) return;
	/* v38：再试捡草坪上的免费种子卡 */
	if (collect_packet_at(cx, cy, 70.0f)) return;

	/* 种植物。
	 * 落点合法性由 plant_behavior 统一判定（能力标签驱动）：
	 *   - 地面植物要求该行 gridType 含 GROUND（plant_ok）
	 *   - 漂浮植物（TD_AF_FLOAT，plantGridType 含 AIR）不受行的 GROUND 限制，
	 *     它是空中单位，落在格子上方
	 *   原作依据：TowerDefenseCellInstance.CanPacketPlant:989
	 *            （植物 plantGridType 与格子 gridType 有交集即可种） */
	int r = g.cursor_row, c = g.cursor_col;
	Seed *sd = &g.seeds[g.selected + 1];
	if (sd->cd > 0) return;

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
	Plant *p = &g.plants[r][c][slot];

	/* 同类槽已占用 -> 拒绝（这是「同类互斥」的核心判定） */
	if (p->used) return;

	int floating = pb_is_floating(sd->plant_type);
	if (!floating && !plant_ok(r)) return;
	if (floating && !line_ok(r)) return;   /* 漂浮也要有车道 */

	/* [CHEAT] 无限阳光 */
	if (!cheat_sun_free()) {
		if (g.sun < (float)sd->cost) return;
		g.sun -= (float)sd->cost;
	}
	/* [CHEAT] 植物无 CD：种完立刻回满，卡片不刷遮罩 */
	sd->cd = cheat_no_cd() ? 0.0f : sd->cd_max;

	p->used = 1;
	p->type = sd->plant_type;
	/* [CHEAT] 植物血量 x10 */
	p->hp = p->max_hp = pdef(p->type)->hitpoints * (float)cheat_hp_multiplier();
	p->fire_timer = 0;
	p->sun_timer = 0;
	p->burst_left = 0;
	p->burst_timer = 0;
	/* 槽位会被复用（前一株死了这个槽还留着旧计时），
	 * 所有计时器必须在这里清零，否则新种下的植物会「继承」上一株的冷却。 */
	p->melee_timer = 0;
	p->act_timer = 0;
	p->act_done = 0;
	p->magnet_timer = 0;
	p->chew_timer = 0;
	p->patch_timer = 0;
	p->haste = 0;
	p->splat_left = 0;
	p->splat_timer = 0;
	p->spike_timer = 0;
	p->rain_timer = 0.0f;
	p->rain_left = 0;
	/* 僵尸坚果：落地即开始 25s 生成计时（原作 BatchUpdate 首帧 Run("Spawn")） */
	p->spawn_timer = pb_is_ally_spawn(p->type) ? 25.0f : 0.0f;
	/* 土豆雷：种下开始上膛倒计时（原作 readyTime=15s）。
	 * 非土豆雷 arm_timer=0 且 armed=1，下面所有判定都直接放过。 */
	p->arm_timer = pb_mine_arm_time(p->type);
	p->armed = (p->arm_timer > 0.0f) ? 0 : 1;
	p->floating = floating;
	p->slot = slot;
	p->shield = 0;
	p->shield_hp = 0;

	/* 保护类（南瓜系列，plantGridType=[SURROUND]）：
	 *   原作是「套在别的植物上」——用 plantCover 列表判定能保护谁。
	 *   移植版：记下被保护者（同格 GROUND 槽），僵尸先啃保护壳。
	 */
	if (slot == TD_SLOT_SURROUND) {
		Plant *base = &g.plants[r][c][TD_SLOT_GROUND];
		if (base->used) {
			base->shield = sd->plant_type;
			base->shield_hp = (int)(pdef(sd->plant_type)->hitpoints *
			                        (float)cheat_hp_multiplier());
		}
	}

	/* v38：一次性免费卡（备用物资掉的种子包）种掉后从卡槽移除。
	 * 原作拾取的 packet 是一张独立的一次性卡，不是常驻卡位。 */
	if (sd->once) {
		int idx = g.selected + 1;
		for (int k = idx; k < g.seed_count; k++) g.seeds[k] = g.seeds[k + 1];
		memset(&g.seeds[g.seed_count], 0, sizeof(Seed));
		g.seed_count--;
		if (g.seed_count > 0 && g.selected >= g.seed_count)
			g.selected = g.seed_count - 1;
	}
}

static void battle_collect_all(void) {
	if (g.state != ST_PLAY) return;
	for (int i = 0; i < 32; i++) {
		if (g.suns[i].used) { g.sun += g.suns[i].value; g.suns[i].used = 0; }
	}
}

static int hit_cell(int sx, int sy, int *pr, int *pc) {
	float wx = (float)sx / WORLD_SCALE + CAM_X;
	float wy = (float)sy / WORLD_SCALE;
	if (wx < GRID_X || wx >= GRID_X + (float)COLS * CELL_W) return 0;
	if (wy < GRID_Y || wy >= GRID_Y + (float)ROWS * CELL_H) return 0;
	int c = (int)((wx - GRID_X) / CELL_W);
	int r = (int)((wy - GRID_Y) / CELL_H);
	if (c < 0) c = 0;
	if (c >= COLS) c = COLS - 1;
	if (r < 0) r = 0;
	if (r >= ROWS) r = ROWS - 1;
	*pr = r;
	*pc = c;
	return 1;
}
static int collect_sun_point(int sx, int sy) {
	float rad = S(52.0f);
	for (int i = 0; i < 32; i++) {
		Sun *s = &g.suns[i];
		if (!s->used) continue;
		float dx = s->x - (float)sx;
		float dy = s->y - (float)sy;
		if (dx * dx + dy * dy < rad * rad) {
			g.sun += (float)s->value;
			s->used = 0;
			return 1;
		}
	}
	return 0;
}

/* v38：点草坪上的免费种子卡 -> 收进卡槽（0 费、一次性）。
 * 卡槽满时折算 50 阳光兜底（原作卡槽有空位判定，移植版从简）。 */
static int collect_packet_at(float cx, float cy, float radius) {
	for (int i = 0; i < 8; i++) {
		Packet *pk = &g.packets[i];
		if (!pk->used) continue;
		float dx = pk->x - cx, dy = pk->y - cy;
		if (dx * dx + dy * dy < radius * radius) {
			pk->used = 0;
			if (g.seed_count < 8) {
				g.seed_count++;
				Seed *sd = &g.seeds[g.seed_count];
				sd->plant_type = pk->plant_type;
				sd->cost = 0;
				sd->cd = 0;
				sd->cd_max = 0;
				sd->once = 1;
				g.selected = g.seed_count - 1;  /* 顺手选中，直接种最方便 */
				g.shovel = 0;
			} else {
				g.sun += 50.0f;
			}
			return 1;
		}
	}
	return 0;
}

static int collect_packet_point(int sx, int sy) {
	return collect_packet_at((float)sx, (float)sy, S(52.0f));
}

static void tap_card(int sx, int sy) {
	const float cw = 96.0f, ch = 40.0f, gap = 4.0f, x0 = 140.0f;
	for (int i = 1; i <= g.seed_count; i++) {
		float x = x0 + (float)(i - 1) * (cw + gap);
		if (sx >= x && sx < x + cw && sy >= 4.0f && sy < 4.0f + ch) {
			g.selected = i - 1;
			g.shovel = 0;   /* 选卡包 = 收回铲子（原作同语义） */
			return;
		}
	}
}
int legacy_battle_update(float dt) {
	if (g.state == ST_PLAY) {
		/* [CHEAT] 血量倍率在面板里改了以后，对场上已有植物立即生效
		 * （否则改完还得重新种一遍才看得到效果，调试很别扭）。
		 * 扣血只发生在僵尸啃食那一处，血量比例保持不变即可。 */
		{
			int m = cheat_hp_multiplier();
			if (m != s_hp_mult) {
				s_hp_mult = m;
				for (int br = 0; br < ROWS; br++)
					for (int bc = 0; bc < COLS; bc++)
						for (int bs = 0; bs < TD_SLOT_COUNT; bs++) {
							Plant *q = &g.plants[br][bc][bs];
							if (!q->used) continue;
							float base = pdef(q->type)->hitpoints;
							if (base <= 0.0f) continue;
							float ratio = (q->max_hp > 0.0f)
									? q->hp / q->max_hp : 1.0f;
							q->max_hp = base * (float)m;
							q->hp = q->max_hp * ratio;
						}
			}
		}
		/* START 主动退出 */
		if (inp.pressed & SCE_CTRL_START) return BATTLE_QUIT;

		/* SELECT 重开本关（沿用同一套选卡）—— 已改为 □，见下方 */
		/* SEL 归调试面板，重开本关让给 □（以前两者都读 SELECT，
		 * 一按就既开面板又重开本关，看起来像"面板打不开"） */
		if (inp.pressed & SCE_CTRL_SQUARE) {
			battle_start(g_level, s_seeds, s_seed_n);
			return BATTLE_RUNNING;
		}

		if (input_repeat(SCE_CTRL_UP))    g.cursor_row = (g.cursor_row + ROWS - 1) % ROWS;
		if (input_repeat(SCE_CTRL_DOWN))  g.cursor_row = (g.cursor_row + 1) % ROWS;
		if (input_repeat(SCE_CTRL_LEFT))  g.cursor_col = (g.cursor_col + COLS - 1) % COLS;
		if (input_repeat(SCE_CTRL_RIGHT)) g.cursor_col = (g.cursor_col + 1) % COLS;

		if (g.seed_count > 0) {
			if (input_repeat(SCE_CTRL_LTRIGGER) || input_repeat(SCE_CTRL_L2))
				g.selected = (g.selected + g.seed_count - 1) % g.seed_count;
			if (input_repeat(SCE_CTRL_RTRIGGER) || input_repeat(SCE_CTRL_R2))
				g.selected = (g.selected + 1) % g.seed_count;
		}

		/* 铲子模式下 X = 挖掉光标格的植物（先于收阳光，
		 * 铲子不该被地上的阳光挡住）；挖一次自动收回，
		 * 空格不消耗铲子（保持铲子模式方便连挖）。 */
		if (inp.pressed & SCE_CTRL_CROSS) {
			if (g.shovel) {
				if (dig_cell(g.cursor_row, g.cursor_col)) g.shovel = 0;
			} else {
				battle_action_cursor();
			}
		}
		if (inp.pressed & SCE_CTRL_CIRCLE) battle_collect_all();

		/* 触摸 */
		if (inp.tap) {
			int sx = inp.tap_x, sy = inp.tap_y;
			if (sx >= SHOVEL_BTN_X && sx < SHOVEL_BTN_X + SHOVEL_BTN_S &&
			    sy >= SHOVEL_BTN_Y && sy < SHOVEL_BTN_Y + SHOVEL_BTN_S) {
				g.shovel = !g.shovel;   /* 铲子按钮：先拿铲子再点植物 */
			} else if (sy < 48) {
				tap_card(sx, sy);
			} else if (g.shovel) {
				/* 铲子：点谁挖谁，不收阳光（阳光会被铲子挡住很难受） */
				int r, c;
				if (hit_cell(sx, sy, &r, &c)) {
					g.cursor_row = r;
					g.cursor_col = c;
					if (dig_cell(r, c)) g.shovel = 0;
				}
			} else if (!collect_sun_point(sx, sy) && !collect_packet_point(sx, sy)) {
				int r, c;
				if (hit_cell(sx, sy, &r, &c)) {
					g.cursor_row = r;
					g.cursor_col = c;
					battle_action_cursor();
				}
			}
		}

		battle_tick(dt);
		return BATTLE_RUNNING;
	}

	/* ---- 结算画面：等玩家确认后返回事件 ---- */
	g.end_timer += dt;
	if (g.end_timer > 0.5f) {
		if (inp.pressed & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START | SCE_CTRL_SQUARE))
			return (g.state == ST_WIN) ? BATTLE_WIN : BATTLE_LOSE;
		if (inp.tap)
			return (g.state == ST_WIN) ? BATTLE_WIN : BATTLE_LOSE;
	}
	return BATTLE_RUNNING;
}
