#include "battle_night_rules.h"
#include "battle_plants.h"
#include "battle_map.h"
/* battle_fog.c —— 战场迷雾（v204）
 *
 * 逐条对应原版逆向（ports/PVZ-XPLAT-main/src/Lawn/Board.cpp）：
 *   UpdateFog()            :7583   每帧全场增浓 + 路灯花/火炬树桩清雾
 *   ClearFogAroundPlant()  :7530   菱形/十字裁剪与逐格递减
 *   DrawFog()              :7627   逐格 cel + 相位正弦 tint（在 battle_render.c）
 *   StageHasFog()          :9023   本关是否有雾（本移植版改走 pck FogManager 表）
 *   LeftFogColumn()        :9039   首雾列（本移植版直接用 FogManager.BeginColumn-1）
 *   UpdateGame()           :5869   整片雾的横向位移曲线（入场滑入 / 三叶草吹散 / 回填）
 *   Plant::BlowAwayFliers()        三叶草把 mFogBlownCountDown 设成 4000 帧
 *
 * 原版是固定 100Hz 逐帧常量（mMainCounter 一帧一加），移植版的 dt 是变量，
 * 所以下面把「每帧 N」统一换算成「每秒 N*100」。所有换算系数都写在
 * FOG_*_PER_SEC 里，改手感只改这几个数。
 *
 * 素材（无手绘，原样取自原版逆向资源，可逐字节核对 md5）：
 *   ports/PVZ-XPLAT-main/Resources/images/fog.jpg   1680x190 RGB  1fce028e78ec71c2bcd69443ca6a220a
 *   ports/PVZ-XPLAT-main/Resources/images/fog_.jpg  1680x190 RGB  288ec729691489c474e270cbee36be1b
 *   PvZ 资源惯例「颜色图 + `_` 后缀 alpha 遮罩」：fog.jpg 出 RGB、fog_.jpg 的
 *   亮度当 alpha，合成后是 8 个 210x190 的柔和云团 cel（对应 DrawFog 的
 *   aCelLook % 8）。成品：native/assets/game/effects/fog/fog.png。
 */
#include <math.h>
#include <string.h>

#include "battle_fog.h"
#include "battle_common.h"   /* pdef()：按 type 取植物数据行（含 saveName） */
#include "orig/td_fog_levels.h"

/* ---- 速率（原版逐帧值 -> 每秒）---- */
#define FOG_FADE_IN_PER_SEC      300.0f   /* 原版 min(+3/帧, 上限)      */
#define FOG_FADE_OUT_PER_SEC     600.0f   /* 原版 max(-6/帧, 0)         */
#define FOG_BLOW_FADE_IN_SEC     100.0f   /* 吹散期（倒计时 <2000）1/帧  */
#define FOG_BLOW_FADE_OUT_SEC    200.0f   /* 吹散期 2/帧                */
#define FOG_RUSH_FADE_IN_SEC    2000.0f   /* 吹飞瞬间 20/帧             */
#define FOG_RUSH_FADE_OUT_SEC   4000.0f   /* 吹飞瞬间 40/帧             */
/* 「整片雾被推走」的指数速率：原版每帧 mFogOffset *= 1.1 左右（见 UpdateGame），
 * 100Hz 下约 0.3 秒推完，这里取等效时间常数 1/12 秒。 */
#define FOG_RUSH_OUT_PER_SEC      12.0f
/* 关卡开场：原版 mFogBlownCountDown = 200（2 秒），雾由淡到浓慢慢浮起来。 */
#define FOG_ENTER_SEC              2.0f
/* 三叶草吹散总倒计时：原版 Plant::BlowAwayFliers() 给 4000 帧 = 40 秒，
 * 其中前 20 秒雾被推在屏外，后 20 秒按 EASE_OUT 缓慢回填。 */
#define FOG_BLOW_SEC               40.0f
/* 原版 LeftFogColumn 的常规值（非冒险 / 冒险 4-6~4-10 用的 5），
 * 只作为 max_offset 公式里的常数基准，实际起点仍由 FogManager.BeginColumn 决定。 */
#define FOG_BASE_LEFT_COL           5

/* 会清雾的植物。原版 UpdateFog 只认两个种子类型：SEED_PLANTERN(size=4) 与
 * SEED_TORCHWOOD(size=1)；杂交版把两者各扩成一族变体，这里按「同一套机制」
 * 逐株登记（路灯花系 = 发光体，火炬树桩系 = 明火）。 */
static const char *const s_fog_planterns[] = {
	"PlantPlantern",        /* 路灯花      */
	"PlantPlanternSix",     /* 6号路灯花   */
	"PlantEMPlantern",      /* 电磁路灯花  */
	"PlantMedicPlantern",   /* 治愈路灯花  */
	"PlantPlanternTime",    /* 时光路灯花  */
	/* v302：南瓜灯 —— 维护者把它简化成「4000 血的普通路灯花」，
	 * 只保留驱雾（半径同路灯花 size=4），原作那套 8 格护盾不接。 */
	"PlantPumpLantern",     /* 南瓜灯      */
};
static const char *const s_fog_torchwoods[] = {
	"PlantTorchwood",       /* 火炬树桩    */
	"PlantTorchwoodStar",   /* 杨桃树桩    */
	"PlantTorchwoodZ",      /* 僵尸火炬树桩 */
};

static int in_name_table(const char *const *tab, int n, const char *name) {
	if (!name) return 0;
	for (int i = 0; i < n; ++i)
		if (strcmp(tab[i], name) == 0) return 1;
	return 0;
}

int battle_fog_begin_column(const TowerDefenseLevelConfig *lv) {
	if (!lv || !lv->name) return -1;
    /* Chapter 5 is the clear night-pool arc; fog starts in the new bridge. */
    if(lv->chapter==5 && !strncmp(lv->name,"Level4_",7))return -1;
    /* 第六章的浓雾由地图类型决定，避免依赖旧关卡编号。 */
    int covered=battle_night_fog_columns(lv);
    if(covered>0){int cols=battle_map_col_count(lv);if(covered>cols)covered=cols;return cols-covered+1;}
	for (unsigned i = 0; i < sizeof(TD_FOG_LEVELS) / sizeof(TD_FOG_LEVELS[0]); ++i) {
		if (strcmp(TD_FOG_LEVELS[i].name, lv->name) == 0)
			return TD_FOG_LEVELS[i].begin_column;
	}
	return -1;
}

int battle_fog_enabled(void) {
	return g.fog_on;
}

float battle_fog_max_offset(const Game *w) {
	if (!w) return 0.0f;
	/* 原版：1065.0f - LeftFogColumn() * 80.0f。80 是原作格宽，这里换成
	 * 本关实际格宽，保证不同地图（后院 78 / 前院 80）都能把首雾列推出屏幕。 */
	return 1065.0f - (float)w->fog_left * CELL_W;
}

/* 逐格形状种子。原版 mGridCelLook[i][j] = Rand(20)，只影响 cel 选型与明暗，
 * 下面用确定性哈希代替 RNG：同一关卡每次进来雾形一致，也不会扰动战斗 RNG
 * （g.rng_state 决定出怪抽签，绝不能被纯表现层消费掉）。 */
static void fog_look_seed(Game *w) {
	for (int x = 0; x < FOG_GRID_X; ++x) {
		for (int y = 0; y < FOG_GRID_Y; ++y) {
			unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
			h ^= h >> 13; h *= 0x85EBCA6Bu; h ^= h >> 16;
			w->fog_look[x][y] = (unsigned char)(h % (unsigned)FOG_LOOK_COUNT);
			w->fog_cel[x][y] = 0.0f;
		}
	}
}

void battle_fog_reset(Game *w, const TowerDefenseLevelConfig *lv) {
	if (!w) return;
	w->fog_on = 0;
	w->fog_left = 0;
	w->fog_offset = 0.0f;
	w->fog_blow_t = 0.0f;
	w->fog_phase = 0.0f;
	/* v317：撤退动画状态必须每局从零开始，否则上一局没播完就退出会带脏值进来。 */
	w->fog_retreat_left = 0;
	w->fog_retreat_t = 0.0f;
	w->fog_retreat_step = 0;
	fog_look_seed(w);

	int begin = battle_fog_begin_column(lv);
	if (begin < 0) return;
	/* BeginColumn 是 1-based（GetMapCellPosCenter 内部减一），换成 0-based 列号。 */
	int left = begin - 1;
	if (left < 0) left = 0;
	if (left > FOG_GRID_X - 1) left = FOG_GRID_X - 1;
	w->fog_on = 1;
	w->fog_left = left;
	w->fog_retreat_left = left;
	/* 和原版 Board::StartLevel 一样：雾先整片推到屏外，再用 2 秒滑进来。 */
	w->fog_blow_t = FOG_ENTER_SEC;
	w->fog_offset = battle_fog_max_offset(w);
}

/* TodAnimateCurveFloatTime(..., CURVE_EASE_OUT) 的等价式：
 *   warped = 1 - (1-t)^2  （TodCurveInvQuad），t 已夹到 [0,1]。 */
static float fog_curve_ease_out(float t) {
	if (t <= 0.0f) return 0.0f;
	if (t >= 1.0f) return 1.0f;
	return 1.0f - (1.0f - t) * (1.0f - t);
}

void battle_fog_blow(Game *w) {
	if (!w || !w->fog_on) return;
	w->fog_blow_t = FOG_BLOW_SEC;
}

/* 清雾递减速率：吹散期间更慢（原版 2/帧 vs 常规 6/帧），吹飞瞬间最快（40/帧）。 */
static float fog_fade_out_rate(const Game *w) {
	if (w->fog_blow_t > 0.0f) {
		if (w->fog_blow_t < FOG_BLOW_SEC * 0.5f) return FOG_BLOW_FADE_OUT_SEC;
		return FOG_RUSH_FADE_OUT_SEC;
	}
	return FOG_FADE_OUT_PER_SEC;
}

static float fog_fade_in_rate(const Game *w) {
	if (w->fog_blow_t > 0.0f) {
		if (w->fog_blow_t < FOG_BLOW_SEC * 0.5f) return FOG_BLOW_FADE_IN_SEC;
		return FOG_RUSH_FADE_IN_SEC;
	}
	return FOG_FADE_IN_PER_SEC;
}

static void fog_clear_around(Game *w, int col, int row, int size, int skip_center, float dt) {
	if (!w || !w->fog_on || dt <= 0.0f) return;
	int cols = w->cols;
	if (cols > FOG_GRID_X) cols = FOG_GRID_X;
	int rows = w->rows + 1;
	if (rows > FOG_GRID_Y) rows = FOG_GRID_Y;
	if (col < 0 || col >= cols || row < 0 || row >= rows) return;

	/* 雾整片被推开时，屏幕上的雾列 = 网格列 - 偏移格数，清雾范围要跟着走
	 * （原版 aFogOffsetX 就是这个用途）。 */
	int off_x = (int)((w->fog_offset + 50.0f) / 100.0f);
	int start_x = col - size - off_x;
	int end_x = col + size - off_x;
	if (start_x < w->fog_left) start_x = w->fog_left;
	if (end_x > cols - 1) end_x = cols - 1;
	int start_y = row - size;
	int end_y = row + size;
	if (start_y < 0) start_y = 0;
	if (end_y > rows - 1) end_y = rows - 1;

	float step = fog_fade_out_rate(w) * dt;
	for (int x = start_x; x <= end_x; ++x) {
		for (int y = start_y; y <= end_y; ++y) {
			int dist_x = x + off_x - col;
			int dist_y = y - row;
			if (dist_x < 0) dist_x = -dist_x;
			if (dist_y < 0) dist_y = -dist_y;
			if (skip_center && !dist_x && !dist_y) continue;
			if (size == 4) {
				/* 原版：|dx|>3 或 |dy|>2 跳过；|dx|+|dy|==5 也跳过（削掉四角）。 */
				if (dist_x > 3 || dist_y > 2) continue;
				if (dist_x + dist_y == 5) continue;
			} else if (dist_x + dist_y > size) {
				continue;
			}
			float v = w->fog_cel[x][y] - step;
			if (v < 0.0f) v = 0.0f;
			w->fog_cel[x][y] = v;
		}
	}
}

void battle_fog_clear_around(Game *w, int col, int row, int size, float dt) {
    fog_clear_around(w, col, row, size, 0, dt);
}

void battle_fog_clear_box(Game *w, int col, int row, int radius, float dt) {
	if (!w || !w->fog_on || radius < 0 || dt <= 0.0f) return;
	int cols = w->cols;
	if (cols > FOG_GRID_X) cols = FOG_GRID_X;
	int rows = w->rows + 1;
	if (rows > FOG_GRID_Y) rows = FOG_GRID_Y;
	float step = fog_fade_out_rate(w) * dt;
	for (int y = row - radius; y <= row + radius; ++y) {
		if (y < 0 || y >= rows) continue;
		for (int x = col - radius; x <= col + radius; ++x) {
			if (x < w->fog_left || x >= cols) continue;
			float v = w->fog_cel[x][y] - step;
			if (v < 0.0f) v = 0.0f;
			w->fog_cel[x][y] = v;
		}
	}
}

/* Fog sprites overlap more than two lawn cells. Dim each drawing cell
 * around the Mote's current position, including while it flies or wakes a plant. */
static void fog_clear_motes(Game *w, int cols, int rows, float dt) {
    const float reach = 1.7f;
    const float step = 3.0f * fog_fade_out_rate(w) * dt;
    const float x0 = W2SX(GRID_X + w->fog_offset + FOG_CEL_X_OFFSET + FOG_CEL_W * 0.5f);
    const float y0 = W2SY(GRID_Y + FOG_CEL_Y_OFFSET + FOG_CEL_H * 0.5f);
    for (int i = 0; i < BULLET_COUNT; ++i) {
        const Bullet *b = &w->bullets[i];
        if (!b->used || !b->mote) continue;
        float cx = (b->x - x0) / S(CELL_W);
        float cy = (b->y - y0) / S(CELL_H);
        int left = (int)fmaxf((float)w->fog_left, ceilf(cx - reach));
        int right = (int)fminf((float)(cols - 1), floorf(cx + reach));
        int top = (int)fmaxf(0.0f, ceilf(cy - reach));
        int bottom = (int)fminf((float)(rows - 1), floorf(cy + reach));
        for (int x = left; x <= right; ++x) {
            for (int y = top; y <= bottom; ++y) {
                float dx = x - cx, dy = y - cy;
                float strength = 1.0f - (dx * dx + dy * dy) / (reach * reach);
                if (strength > 0.0f)
                    w->fog_cel[x][y] = fmaxf(0.0f, w->fog_cel[x][y] - step * strength);
            }
        }
    }
}

int battle_fog_retreat_step(Game *w, int step, int limit) {
    if (!w || !w->fog_on) return 0;
    if (step <= 0) step = 1;
    /* limit<=0 / 越界 = 撤到屏幕尽头（fog_left==cols 时渲染循环自然不画）。 */
    if (limit <= 0 || limit > w->cols) limit = w->cols;
    int left = w->fog_retreat_t > 0.0f ? w->fog_retreat_left : w->fog_left;
    if (left >= limit) return 0;
    int next = left + step;
    if (next > limit) next = limit;
    w->fog_retreat_left = next;
    w->fog_retreat_step = next - left;
    if (w->fog_retreat_t <= 0.0f) w->fog_retreat_t = FOG_RETREAT_SEC;
    return 1;
}

int battle_fog_retreat(Game *w) {
    if (!w) return 0;
    return battle_fog_retreat_step(w, 2, w->cols - 2);
}

void battle_fog_update(Game *w, float dt) {
	if (!w || !w->fog_on || dt <= 0.0f) return;
	/* 原版 mMainCounter：渲染用的相位计时（100Hz 计数），这里按秒累积。 */
	w->fog_phase += dt;
    if (w->fog_retreat_t > 0.0f) {
        w->fog_retreat_t -= dt;
        if (w->fog_retreat_t <= 0.0f) {
            w->fog_retreat_t = 0.0f;
            w->fog_left = w->fog_retreat_left;
        }
    }

	float max_off = battle_fog_max_offset(w);
	if (w->fog_blow_t > 0.0f) {
		float frames = w->fog_blow_t * 100.0f;
		if (frames >= 2000.0f) {
			/* 吹飞阶段：整片雾指数式推向右屏外（原版 UpdateGame 第三个分支）。 */
			float k = 1.0f - expf(-FOG_RUSH_OUT_PER_SEC * dt);
			w->fog_offset += (max_off - w->fog_offset) * k;
			if (w->fog_offset > max_off) w->fog_offset = max_off;
		} else {
			/* 入场 / 回填：TodAnimateCurveFloat(2000, 0, countdown, max, 0, EASE_OUT)。
			 * 倒计时 2000 帧时偏移 = max（雾在屏外），归零时偏移 = 0（雾就位）。 */
			float t = (frames - 2000.0f) / -2000.0f;
			w->fog_offset = max_off * (1.0f - fog_curve_ease_out(t));
		}
		w->fog_blow_t -= dt;
		if (w->fog_blow_t < 0.0f) w->fog_blow_t = 0.0f;
	} else {
		w->fog_offset = 0.0f;
	}

	int cols = w->cols;
	if (cols > FOG_GRID_X) cols = FOG_GRID_X;
	int rows = w->rows + 1;
	if (rows > FOG_GRID_Y) rows = FOG_GRID_Y;

	/* 全场增浓：首雾列上限 200、其余 255（原版 aFogMax）。 */
	float in_step = fog_fade_in_rate(w) * dt;
	for (int x = w->fog_left; x < cols; ++x) {
		float cap = (x == w->fog_left) ? 200.0f : 255.0f;
		for (int y = 0; y < rows; ++y) {
			float v = w->fog_cel[x][y] + in_step;
			if (v > cap) v = cap;
			w->fog_cel[x][y] = v;
		}
	}

	fog_clear_motes(w, cols, rows, dt);

	/* 清雾：原版 UpdateFog 尾段遍历植物，只有路灯花(size=4) 与火炬树桩(size=1)。 */
    const int night_heat = battle_is_dave_chapter_six(g_level);
	for (int r = 0; r < w->rows; ++r) {
		for (int c = 0; c < cols; ++c) {
			for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
				const Plant *p = &w->plants[r][c][sl];
				if (!p->used || p->type <= 0) continue;
				const TowerDefensePlantRow *d = pdef(p->type);
				if (!d || !d->saveName) continue;
                if ((!strcmp(d->saveName, "PlantJalaSunShroom") || night_heat) &&
                    battle_night_plant_is_heat_source(p)) {
                    fog_clear_around(w, c, r, 1, 1, dt);
                } else if (in_name_table(s_fog_planterns,
				                  (int)(sizeof(s_fog_planterns) / sizeof(s_fog_planterns[0])),
				                  d->saveName)) {
					battle_fog_clear_around(w, c, r, 4, dt);
				} else if (in_name_table(s_fog_torchwoods,
				                         (int)(sizeof(s_fog_torchwoods) / sizeof(s_fog_torchwoods[0])),
				                         d->saveName)) {
					battle_fog_clear_around(w, c, r, 1, dt);
				}
			}
		}
	}
}
