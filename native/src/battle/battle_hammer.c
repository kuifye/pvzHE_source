/* battle_hammer.c —— v167「锤僵尸」小游戏
 *
 * 规则逐条对应见 battle_hammer.h 的注释（原作 TowerDefenseHammerMode.cs）。
 *
 * 与原作的两处**有意的移植差异**：
 *  1. 命中结算放在 HAMMER_HIT_AT（挥锤进度的 60% 处）而不是按下后一帧 ——
 *     让「砸下去」和「僵尸被打」在观感上同步。
 *  2. 原作 Destroy() 瞬时消失，这里改走 battle_damage_start_death 的死亡
 *     演出（保留断肢 / 死亡音 / 掉币），否则一锤下去连尸体都不见了。
 */
#include <string.h>

#include "battle_hammer.h"
#include "battle_geometry.h"
#include "battle_world.h"
#include "audio_sfx.h"
#include "orig/td_hammer_levels.h"   /* 三关的开局墓碑（gen_hammer_levels.py 生成） */

/* MODE_GROUPS_TAB0 第 11 组「锤僵尸」48..50 → MiniGames_Level14_1/2/3。
 * 三关的 FinishMethod 都是 None（打光波次即通关），所以不需要像砸罐子
 * 那样额外记 vase_win 之类的自定义胜负。
 * 关卡名 / 地图 / 波数 / 僵尸数 / 开局碑全部来自 orig/td_hammer_levels.h
 * （tools/gen_hammer_levels.py 从 pck 生成），这里不再抄一份。 */

int hammer_is_mode(const char *name) {
	if (!name) return 0;
	if (!strcmp(name, "Level2_5")) return 1;
	for (int i = 0; i < HAMMER_LEVEL_COUNT; ++i)
		if (!strcmp(HAMMER_LEVELS[i].level, name)) return 1;
	return 0;
}

/* --------------------------------------------------------------- 铺碑 ---- */

void hammer_prepare(Game *world, const char *level, unsigned int (*random)(void)) {
	if (!world || !level) return;
	for (int i = 0; i < HAMMER_START_GRAVE_COUNT; ++i) {
		const HammerStartGrave *g = &HAMMER_START_GRAVES[i];
		if (strcmp(g->level, level)) continue;
		if (g->num <= 0 || g->x1 < g->x0 || g->y1 < g->y0) continue;
		float hp = 0.0f;
		int look = 0;
		if (!battle_world_grave_info(g->name, &hp, &look)) continue;
		int cw = g->x1 - g->x0 + 1, chh = g->y1 - g->y0 + 1;
		if (cw <= 0 || chh <= 0) continue;
		/* 随机挑格。battle_world_spawn_grave_kind 自带同格判重，所以撞格
		 * 等于白抽一次；多给 4 倍尝试次数把 num 铺满（原作也是「在矩形里
		 * 随机找空格」，只是它的空格判定更宽松）。 */
		int placed = 0;
		for (int k = 0; k < g->num * 4 && placed < g->num; ++k) {
			int col = g->x0 - 1 + (random ? (int)(random() % (unsigned)cw) : (k % cw));
			int row = g->y0 - 1 + (random ? (int)(random() % (unsigned)chh) : ((k / cw) % chh));
			if (col < 0 || col >= COLS || row < 0 || row >= world->rows) continue;
			if (battle_world_spawn_grave_kind(world, row, col, hp, look, g->name) > 0)
				++placed;
		}
	}
}

/* ------------------------------------------------------------- 位置 ---- */

void hammer_aim(Game *world, float x, float y) {
	if (!world || !world->hammer_mode) return;
	/* v181：锤子**始终**跟随指针（原作 TowerDefenseHammerMode._Input 每帧
	 * 无条件 `hammer.GlobalPosition = GetGlobalMousePosition()`，按下与否都跟）。
	 * 旧版在挥锤窗口（HAMMER_STRIKE_SEC）里把位置定死：按下后手指还在动，
	 * 锤子却停在原地，正是用户反馈的「按下去就不跟手指了」。现移除该定身，
	 * 命中结算改读挥到中段（HAMMER_HIT_AT）那一刻的实时指针位置，
	 * 即「锤子砸在手指当前指着的僵尸身上」，视觉与判定一致。 */
	world->hammer_x = x;
	world->hammer_y = y;
	world->hammer_has = 1;
}

void hammer_pos(const Game *world, float *x, float *y) {
	float px = 0.0f, py = 0.0f;
	if (world) {
		if (world->hammer_has) {
			px = world->hammer_x;
			py = world->hammer_y;
		} else {
			/* 没有指针（PSV 松手后）就贴在当前光标格的中心偏上，
			 * 这样手柄玩家也能看见锤子在哪。 */
			px = cell_cx(world->cursor_col);
			py = cell_bottom(world->cursor_row) - S(40.0f);
		}
	}
	if (x) *x = px;
	if (y) *y = py;
}

/* ------------------------------------------------------------- 起锤 ---- */

int hammer_strike(Game *world, float x, float y, const HammerEffects *fx) {
	(void)fx;
	if (!world || !world->hammer_mode) return 0;
	if (world->state != ST_PLAY) return 0;
	/* 上一锤还在挥：原作 _Input 每次都重播，但 Attack() 的 isAttack 闸门
	 * 保证不会叠加命中；这里干脆不允许打断，手感更稳。 */
	if (world->hammer_t > 0.0f) return 0;
	world->hammer_x = x;
	world->hammer_y = y;
	world->hammer_has = 1;
	world->hammer_t = 0.0001f;     /* >0 = 正在挥（0 保留给「没在挥」） */
	world->hammer_struck = 0;
	/* TowerDefenseHammerMode._Input(): AudioPlay("Swing")，与起锤同帧。 */
	audio_sfx_play("Swing");
	return 1;
}

/* ------------------------------------------------------------- 命中 ---- */

/* 以锤心为中心取 40x80 的矩形（原作 AabbShapeUtil.RectFromCenter），
 * 与僵尸的 40x80 脚底盒求相交；重叠时取离锤心最近的那只。 */
static Zombie *hammer_pick(Game *world, float hx, float hy) {
	float hw = HAMMER_BOX_W, hh = HAMMER_BOX_H;
	float hl = hx - hw * 0.5f, hr = hx + hw * 0.5f;
	float ht = hy - hh * 0.5f, hb = hy + hh * 0.5f;
	Zombie *best = 0;
	float best_d = 1e18f;
	for (int i = 0; i < ZOMBIE_COUNT; ++i) {
		Zombie *z = &world->zombies[i];
		if (!z->used || z->dying) continue;
		/* 原作只打僵尸：`IsIZM2Mode() != (camp == PLANT)` 在普通模式下
		 * 等价于「跳过植物方」。移植版植物不在僵尸池，这里跳过友军。 */
		if (z->hypno) continue;
		/* 原作 `charactersIntersectingRect.isRise -> continue`：
		 * 正从墓碑里往上冒的这段时间打不到。 */
		if (z->rise_t > 0.0f) continue;
		/* 脚底对齐本行格底（三关地图都是平地：FrontlawnNight /
		 * FrontlawnNightBig / UndeadVillageHalfLawn，没有屋顶斜坡）。 */
		float cb = cell_bottom(z->row);
		float zl = z->x - hw * 0.5f, zr = z->x + hw * 0.5f;
		float zt = cb - hh, zb = cb;
		if (hr < zl || hl > zr || hb < zt || ht > zb) continue;
		float dx = z->x - hx;
		float dy = (zt + zb) * 0.5f - hy;
		float d = dx * dx + dy * dy;
		if (d < best_d) { best_d = d; best = z; }
	}
	return best;
}

static int hammer_repair_crater(Game *world, float x, float y) {
    int row, col;
    if (!grid_cell_at_screen(world, (int)x, (int)y, &row, &col)) return 0;
    for (int i = 0; i < CRATER_POOL_MAX; ++i) {
        Crater *crater = &world->craters[i];
        if (crater->used && crater->row == row && crater->col == col &&
            crater->age < CRATER_LIFE_SEC) {
            crater->used = 0;
            return 1;
        }
    }
    for (int i = 0; i < ZCR_POOL_MAX; ++i) {
        ZombieCrater *crater = &world->zcraters[i];
        if (crater->used && crater->row == row && crater->col == col &&
            crater->age < ZCR_LIFE_SEC) {
            crater->used = 0;
            return 1;
        }
    }
    return 0;
}

static void hammer_resolve(Game *world, const HammerEffects *fx) {
	if (!world || !fx) return;
	float hx, hy;
	hammer_pos(world, &hx, &hy);
    if (hammer_repair_crater(world, hx, hy)) {
        audio_sfx_play("Bonk");
        return;
    }
	Zombie *z = hammer_pick(world, hx, hy);
	if (!z) return;                /* 空挥：原作也只有音效 */

	/* PlayHammerHitEffect(): AudioPlay("Bonk")。 */
	audio_sfx_play("Bonk");

	/* 原作：num = 400；有护甲时 num = min(400, armorList[0].hitPoints)。
	 * 这样一锤最多打穿一层甲，铁桶/铁门要砸好几下。 */
	float dmg = HAMMER_DAMAGE;
	if (z->armor_hp > 0.0f && z->armor_hp < dmg) dmg = z->armor_hp;

	/* v277：fx->hurt 现在直接回答原作 `Hurt(num) > 0.0`——这一锤有没有
	 * 真的吃到本体血（或本体已在濒死线）。旧版用「护甲是否打光」反推，
	 * 路障（甲 370，一锤 370 刚好打光）就被判成一锤秒杀；
	 * 再叠上后面按 z->max_hp 算的濒死线（铁桶 max 1300 → 325，本体 200
	 * 天然低于它），导致铁桶也被一锤带走。两处都不再需要在这里判。 */
	int pierced = fx->hurt ? fx->hurt(z, dmg) : 0;
	world->hammer_hits++;

	if (!pierced) return;          /* 只削了一层甲，僵尸还在，得再砸 */
	if (z->used && !z->dying && fx->kill) fx->kill(z);

	/* 原作 10%：SunCreate(logicalPos, 25, GRAVITY, (-50..50, -400))，连掉 3 个。 */
	if (fx->random && (fx->random() % 100u) < HAMMER_SUN_CHANCE) {
		for (int i = 0; i < HAMMER_SUN_NUM; ++i) {
			int jx = (int)(fx->random() % 101u) - 50;
			battle_world_spawn_sun(world, z->x + (float)jx,
			                       cell_bottom(z->row) - S(20.0f),
			                       HAMMER_SUN_VALUE);
		}
	}
}

/* ------------------------------------------------------------- 推进 ---- */

void hammer_tick(Game *world, float dt, const HammerEffects *fx) {
	if (!world || !world->hammer_mode) return;
	if (dt <= 0.0f) return;
	if (world->hammer_t <= 0.0f) return;
	world->hammer_t += dt;
	if (!world->hammer_struck && world->hammer_t >= HAMMER_HIT_AT) {
		world->hammer_struck = 1;
		hammer_resolve(world, fx);
	}
	if (world->hammer_t >= HAMMER_STRIKE_SEC) world->hammer_t = 0.0f;
}

int hammer_swinging(const Game *world) {
	return (world && world->hammer_mode && world->hammer_t > 0.0f) ? 1 : 0;
}

int hammer_hit_count(const Game *world) {
	return world ? world->hammer_hits : 0;
}
