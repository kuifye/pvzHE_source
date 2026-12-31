/* Battle presentation extracted without changing draw order or animation rules. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <vita2d.h>
#include "battle_render.h"
#include "battle_geometry.h"
#include "render.h"
#include "debug_cheat.h"
#include "plant_behavior.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"

#define PROJ_VIS_SCALE 1.0f

static const TowerDefensePlantRow *pdef(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return &TD_PLANTS[0];
	return &TD_PLANTS[type - 1];
}

static inline const TowerDefenseZombieDef *zdef_of(int type) {
	/* 越界兜底也要落回普通僵尸，不能是 DEFS[0]——第 0 条是 ZombieAngel，
	 * 那是空中单位（会飞、600 血），兜底成它比兜底成普通僵尸更离谱。 */
	if (type < 0 || type >= TD_ZOMBIE_DEF_COUNT)
		return td_zombie_find("ZombieNormal");
	return &TD_ZOMBIE_DEFS[type];
}

static inline const TowerDefenseZombieDef *zdef(const Zombie *z) {
	return zdef_of(z ? z->type : 0);
}

static int line_ok(const TowerDefenseLevelConfig *level, int row) {
	if (row < 0 || row >= ROWS) return 0;
	if (!level) return 1;
	return (level->lineMask >> row) & 1;
}

static void draw_ui(const Game *world, const TowerDefenseLevelConfig *level) {
	/* 顶部条（原作卡片栏压在草坪上沿；这里压到 46px，避免遮住第一行植物） */
	vita2d_draw_rectangle(0, 0, SCREEN_W, 46, RGBA8(20, 26, 18, 168));
	vita2d_draw_rectangle(0, 44, SCREEN_W, 2, RGBA8(90, 120, 70, 255));

	/* 阳光数 */
	{
		Sprite *sunsp = spr(S_SUN);
		if (sunsp && sunsp->tex) draw_sprite_center(sunsp, 30.0f, 3.0f, 40.0f, 0);
		else vita2d_draw_fill_circle(30.0f, 23.0f, 16.0f, RGBA8(250, 220, 60, 255));
	}
	char buf[32];
	sprintf(buf, "%d", (int)world->sun);
	draw_text(58, 10, 3.0f, RGBA8(255, 255, 230, 255), buf);

	/* 种子卡 */
	float x0 = 140.0f;
	const float cw = 96.0f, ch = 40.0f;
	for (int i = 1; i <= world->seed_count; i++) {
		const Seed *sd = &world->seeds[i];
		float x = x0 + (float)(i - 1) * (cw + 4.0f);
		int affordable = (world->sun >= (float)sd->cost) && (sd->cd <= 0);
		vita2d_draw_rectangle(x, 4, cw, ch, affordable ? RGBA8(58, 74, 46, 255) : RGBA8(38, 40, 34, 255));
		vita2d_draw_rectangle(x, 4, cw, 2, RGBA8(20, 24, 18, 255));

		{
			const TowerDefensePlantRow *cd = pdef(sd->plant_type);
			draw_plant_at(cd->ax, cd->ay, cd->aw, cd->ah,
					x + 26.0f, 42.0f, 34.0f);
		}

		sprintf(buf, "%d", sd->cost);
		draw_text(x + 52.0f, 20, 2.0f, affordable ? RGBA8(240, 240, 210, 255) : RGBA8(150, 150, 140, 255), buf);

		/* 冷却遮罩 */
		if (sd->cd > 0) {
			float h = ch * (sd->cd / sd->cd_max);
			vita2d_draw_rectangle(x, 4, cw, h, RGBA8(0, 0, 0, 150));
		}
		if (i - 1 == world->selected) {
			vita2d_draw_rectangle(x, 4, cw, 3, RGBA8(255, 230, 60, 255));
			vita2d_draw_rectangle(x, 4 + ch - 3, cw, 3, RGBA8(255, 230, 60, 255));
		}
	}

	/* 铲子按钮（v33）：点一下拿起铲子，再点植物挖掉。
	 * 激活时橙色高亮，与光标/提示条同色系。 */
	{
		int on = world->shovel;
		unsigned int border = on ? RGBA8(255, 150, 40, 255)
		                         : RGBA8(90, 120, 70, 255);
		vita2d_draw_rectangle(SHOVEL_BTN_X, SHOVEL_BTN_Y, SHOVEL_BTN_S, SHOVEL_BTN_S,
				on ? RGBA8(120, 70, 20, 235) : RGBA8(40, 48, 36, 235));
		vita2d_draw_rectangle(SHOVEL_BTN_X, SHOVEL_BTN_Y, SHOVEL_BTN_S, 3, border);
		vita2d_draw_rectangle(SHOVEL_BTN_X, SHOVEL_BTN_Y + SHOVEL_BTN_S - 3, SHOVEL_BTN_S, 3, border);
		vita2d_draw_rectangle(SHOVEL_BTN_X, SHOVEL_BTN_Y, 3, SHOVEL_BTN_S, border);
		vita2d_draw_rectangle(SHOVEL_BTN_X + SHOVEL_BTN_S - 3, SHOVEL_BTN_Y, 3, SHOVEL_BTN_S, border);
		/* 图标：木柄 + 铲头（居中） */
		{
			float ix = (float)SHOVEL_BTN_X + 14.0f;
			float iy = (float)SHOVEL_BTN_Y + 5.0f;
			vita2d_draw_rectangle(ix + 8.0f, iy, 4.0f, 14.0f, RGBA8(150, 100, 55, 255));
			vita2d_draw_rectangle(ix, iy + 13.0f, 16.0f, 5.0f, RGBA8(180, 180, 190, 255));
			vita2d_draw_rectangle(ix + 2.0f, iy + 18.0f, 12.0f, 3.0f, RGBA8(180, 180, 190, 255));
		}
	}

	/* 波次 */
	sprintf(buf, "第 %d/%d 波", world->wave_idx, level->waveManager.waveCount);
	draw_text_right(950, 6, 2.0f, RGBA8(230, 230, 200, 255), buf);
	sprintf(buf, "僵尸 %d", world->zombie_alive_count);
	draw_text_right(950, 26, 2.0f, RGBA8(200, 160, 160, 255), buf);
}

/* ---------------- 场地背景 / 草坪层（依据原作 tscn） ----------------
 *
 * 原作前院有三种场景结构，草地来源完全不同：
 *
 *   场景                       背景贴图              有没有 sod 层
 *   ------------------------   -------------------   ------------
 *   Frontlawn      (白天普通)  Frontlawn.jpg         无（背景自带 5 行草）
 *   FrontlawnEmpty (白天裸地)  FrontlawnEmpty.jpg    有（1/3/5 行三种）
 *   FrontlawnNight (夜间，含
 *                  *NightEmpty) FrontlawnNight.jpg   无（背景自带草地）
 *
 * 注意：夜间**即使**地图名带 Empty 也没有 sod 节点
 * （TowerDefenseMapFrontlawnNight.tscn 只有一个 Sprite2D），
 * 所以不能用「名字含 Empty 就叠草坪」来判定。
 */
static int map_uses_sod(const char *map) {
	if (!map) return 0;
	if (strstr(map, "Night")) return 0;          /* 夜间场景没有 sod 层 */
	return strstr(map, "Empty") != NULL;
}

static int map_bg_sprite(const char *map) {
	if (!map) return S_BG_DAY;
	if (strstr(map, "Night")) return S_BG_NIGHT;
	if (strstr(map, "Empty")) return S_BG;       /* 白天裸地 */
	return S_BG_DAY;                             /* 白天普通前院 */
}

/* 气球贴图：引擎里没有气球图元，用几条矩形拼一个椭圆气球 + 吊绳。
 * 彩色气球（ZombieBalloonColour）画成三段不同颜色，普通气球是红橙色。 */
static void draw_balloon_icon(float cx, float cy, int colour) {
	const float rx = S(13.0f);
	const float ry = S(17.0f);
	unsigned int c1 = RGBA8(228, 62, 58, 255);
	unsigned int c2 = RGBA8(255, 150, 120, 255);
	if (colour) {
		c1 = RGBA8(90, 200, 250, 255);
		c2 = RGBA8(250, 220, 90, 255);
	}
	/* 椭圆：从上到下 5 条横带，宽度按 sin 分布 */
	for (int k = 0; k < 5; k++) {
		float t = ((float)k + 0.5f) / 5.0f;          /* 0..1 */
		float w = rx * 2.0f * sqrtf(1.0f - (2.0f * t - 1.0f) * (2.0f * t - 1.0f));
		float yy = cy - ry + 2.0f * ry * t;
		unsigned int col = (k == 1 || k == 3) ? c2 : c1;
		if (colour && k == 2) col = RGBA8(120, 220, 120, 255);
		vita2d_draw_rectangle(cx - w * 0.5f, yy - ry / 5.0f, w, ry * 0.42f, col);
	}
	/* 吊绳：气球底到僵尸头 */
	vita2d_draw_rectangle(cx - 1.0f, cy + ry * 0.85f, 2.0f, S(16.0f), RGBA8(210, 210, 210, 190));
	/* 结 */
	vita2d_draw_rectangle(cx - S(3.0f), cy + ry * 0.75f, S(6.0f), S(5.0f), c1);
}

void legacy_battle_render_draw(const Game *world, const TowerDefenseLevelConfig *level) {
	/* 背景：按关卡地图类型选图（依据原作 tscn，见 map_bg_sprite 注释）
	 *
	 * 旧实现一律用 FrontlawnEmpty.jpg 再叠 sod，等于把普通前院和夜间也
	 * 当裸地画，于是出现「泥地 + 一块草坪」的错位观感。 */
	int is_empty = map_uses_sod(level ? level->map : NULL);
	Sprite *bg = spr(map_bg_sprite(level ? level->map : NULL));
	if (!bg || !bg->tex) bg = spr(S_BG);
	if (bg && bg->tex) {
		vita2d_draw_texture_scale(bg->tex, W2SX(0.0f), 0.0f,
				WORLD_SCALE, WORLD_SCALE);
	} else {
		vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, RGBA8(40, 90, 40, 255));
	}

	/* 草坪：只有裸地前院（FrontlawnEmpty）需要叠加草皮带。
	 *
	 * 原作三种草坪形态（TowerDefenseMapFrontlawnEmpty.tscn 的三个 Sprite2D）：
	 *   1 行：FrontlawnSod1Row  pos=(240.5, 265.5) region=(0,0,770,126)
	 *         -> 盖第 3 行
	 *   3 行：FrontlawnSod3Row  pos=(235, 150)     region=(0,0,771,354)
	 *         -> 盖第 2~4 行
	 *   5 行：FrontlawnSod5Row  pos=(230.25, 50.25)
	 *         region=(230, 50.5, 777.5, 535)  【贴图是 Frontlawn.jpg】
	 *         -> 盖第 1~5 行
	 *
	 * ⚠️ 5 行不能用 sod1+sod3+sod1 拼：两张图上下各带透明渐隐边，
	 *    硬拼会在 y=117~145 与 y=470~480 留下两道透明缝
	 *    （旧 sod5.png 771x606 就是这么拼的，草地下会漏出泥地）。
	 *    正确做法是从完整草地背景裁 region，见 tools 里生成脚本。
	 *
	 * 行数由关卡的 lineMask 决定：1 行=0x04，3 行=0x0E，5 行=0x1F
	 * （170 关实测分布：0x1F 167 关 / 0x0E 2 关 / 0x04 1 关）。 */
	if (is_empty) {
		int sod_rows = 0;
		for (int r = 0; r < ROWS; r++) {
			if (line_ok(level, r)) sod_rows++;
		}
		int n = 0;
		for (int r = 0; r < ROWS; r++) {
			if (line_ok(level, r)) n++;
		}
		sod_rows = n;

		/* 连续行区间（原作的三种形态都是连续的） */
		int first = -1, last = -1;
		for (int r = 0; r < ROWS; r++) {
			if (line_ok(level, r)) {
				if (first < 0) first = r;
				last = r;
			}
		}

		Sprite *sod = NULL;
		float sod_x = 0.0f, sod_y = 0.0f, sod_w = 0.0f, sod_h = 0.0f;
		if (first >= 0) {
			if (first == 2 && last == 2) {
				/* 1 行：只留第 3 行 */
				sod = spr(S_SOD);
				sod_x = 240.5f; sod_y = 265.5f; sod_w = 770.0f; sod_h = 126.0f;
			} else if (first == 1 && last == 3) {
				/* 3 行：第 2~4 行 */
				sod = spr(S_SOD3);
				sod_x = 235.0f; sod_y = 150.0f; sod_w = 771.0f; sod_h = 354.0f;
			} else if (first == 0 && last == 4) {
				/* 5 行：全开。贴图是从 Frontlawn.jpg 裁的
				 * region(230, 50.5, 777.5, 535)，尺寸按裁切结果给，
				 * 不能再用「126+354+126」那种拼接尺寸。 */
				sod = spr(S_SOD5);
				sod_x = 230.0f; sod_y = 50.0f;
				sod_w = 778.0f; sod_h = 535.0f;
			} else {
				/* 非标准组合（少见）：逐行铺 1 行图 */
				sod = spr(S_SOD);
			}
		}

		if (sod && sod->tex) {
			if (sod_w > 0.0f) {
				/* 原作：整幅按 1:1 世界像素绘制，位置即 tscn 里的 pos */
				vita2d_draw_texture_part_scale(sod->tex,
						W2SX(sod_x), W2SY(sod_y),
						0.0f, 0.0f, sod_w, sod_h,
						WORLD_SCALE, WORLD_SCALE);
			} else {
				/* 兜底：非标准行组合时逐行铺 */
				for (int r = first; r <= last; r++) {
					float sx = W2SX(GRID_X - 20.0f);
					float sw = W2SX(GRID_X + (float)COLS * CELL_W + 20.0f) - sx;
					float sy = W2SY(GRID_Y + (float)r * CELL_H - 14.0f);
					float sh = S(CELL_H + 28.0f);
					vita2d_draw_texture_part_scale(sod->tex, sx, sy,
							0.0f, 0.0f, (float)sod->w, (float)sod->h,
							sw / (float)sod->w, sh / (float)sod->h);
				}
			}
		}
	}

	/* 原作草坪不画网格线，只在光标所在格画一层淡高亮 */
	{
		float hx = W2SX(GRID_X + (float)world->cursor_col * CELL_W);
		float hy = W2SY(GRID_Y + (float)world->cursor_row * CELL_H);
		vita2d_draw_rectangle(hx, hy, S(CELL_W) - 1.0f, S(CELL_H) - 1.0f,
				RGBA8(255, 255, 255, 26));
	}

	/* 割草机 */
	for (int r = 0; r < ROWS; r++) {
		if (!world->mower_alive[r] && !world->mower_running[r]) continue;
		draw_sprite_center(spr(S_MOWER), world->mower_x[r], cell_bottom(r) - S(58.0f), S(58.0f), 0);
	}

	/* 植物（遍历每格的所有槽位：异类可同格共存） */
	for (int r = 0; r < ROWS; r++) {
		for (int c = 0; c < COLS; c++) {
		 for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
			const Plant *p = &world->plants[r][c][sl];
			if (!p->used) continue;
			const TowerDefensePlantRow *pd = pdef(p->type);
			/* 漂浮植物（TD_AF_FLOAT）绘制锚点上移：它是空中单位，
			 * 站在格子上方而不是地面。偏移量由 plant_behavior 统一给出。 */
			float fy = cell_bottom(r) - S(pb_floating_offset(p->type));
			/* 土豆雷没上膛时画小一号：原作这段时间它是埋在土里的
			 * 嫩芽，15 秒后 "rise"（ReadyRise / Rise 动画）才顶出土面。
			 * 玩家一眼能看出「这株还没好，现在被啃就没了」。 */
			float ph = S(70.0f);
			if (pb_is_potato_mine(p->type) && !p->armed) ph *= 0.72f;
			draw_plant_at(pd->ax, pd->ay, pd->aw, pd->ah,
					cell_cx(c), fy, ph);
			/* 护盾植物：在格子外圈画一个保护环，
			 * 表明它能保护别人（TD_AF_SHIELD）。
			 * 若本株是「覆盖在某植物上的护盾」，画在保护者位置。 */
			if ((pd->flags & TD_AF_SHIELD) && !p->shield) {
				float rr = S(46.0f);
				unsigned int sc = (pd->coverSelf)
						? RGBA8(255, 190, 90, 150)
						: RGBA8(130, 200, 255, 150);
				vita2d_draw_rectangle(cell_cx(c) - rr, fy - S(96.0f),
						rr * 2.0f, S(96.0f), sc);
			}
			/* 覆盖式护盾（南瓜套娃这类）：把护盾画在保护者上方 */
			if (p->shield) {
				const TowerDefensePlantRow *sh = pdef(p->shield);
				float rr = S(46.0f);
				vita2d_draw_rectangle(cell_cx(c) - rr, fy - S(96.0f),
						rr * 2.0f, S(96.0f), RGBA8(255, 190, 90, 160));
				draw_plant_at(sh->ax, sh->ay, sh->aw, sh->ah,
						cell_cx(c), fy - S(27.0f), S(50.0f));
			}
			/* 掉血条 */
			if (p->hp < p->max_hp) {
				float w = 50.0f * (p->hp / p->max_hp);
				float hy = cell_bottom(r) - S(102.0f);
				vita2d_draw_rectangle(cell_cx(c) - 25, hy, 50, 4, RGBA8(30, 30, 30, 180));
				vita2d_draw_rectangle(cell_cx(c) - 25, hy, w, 4, RGBA8(90, 220, 90, 255));
			}
		 }
		}
	}

	/* 抛射弹的地面影子（v30）
	 * 原作弹丸的 shadowSprite.Scale = 1 - z/600：影子钉在地面落点上，
	 * 弹体越高影子越小，落点提前量一眼可读。这里 z = target_y - y
	 * （弹体离地高度，屏幕像素），换算回原作世界单位后同样除以 600。
	 * 只画 lob 弹（投手 / 加农炮 / 黄油），直线弹贴着地面飞不用影子。
	 * 影子在僵尸之前画，保证被僵尸挡住时也不穿帮。 */
	for (int i = 0; i < BULLET_COUNT; i++) {
		const Bullet *b = &world->bullets[i];
		if (!b->used || !b->lob) continue;
		float z = b->target_y - b->y;
		if (z < 0.0f) z = 0.0f;
		float sc = 1.0f - z / S(600.0f);
		if (sc < 0.25f) sc = 0.25f;          /* 弧顶也别彻底消失 */
		Sprite *sh = spr(S_SHADOW);
		if (!sh->tex) continue;
		float hgt = S(26.0f) * sc * PROJ_VIS_SCALE;
		draw_proj_at(0, 0, sh->w, sh->h, b->x, b->target_y, hgt);
	}

	/* 僵尸（按行绘制保证遮挡顺序） */
	for (int r = 0; r < ROWS; r++) {
		for (int i = 0; i < ZOMBIE_COUNT; i++) {
			const Zombie *z = &world->zombies[i];
			if (!z->used || z->row != r) continue;
			const TowerDefenseZombieDef *zd = zdef(z);
			int frame = (int)(z->anim * 14.0f) % 32;  /* 32 帧走路循环，约 14fps */
			/* 贴图高度按体型分档（引擎只有一套僵尸走路图，
			 * 靠大小区分巨人/小鬼/车类，至少不会看起来一模一样）：
			 * v58 起数值与 ART2WORLD=1.0 的现实尺寸对齐 —— 普通僵尸
			 * 美术站立 166 世界单位，巨人 258，小鬼 93，车类贴地 140。 */
			float bh = 166.0f;
			if (zd->physique >= TD_ZP_HUGE)        bh = 258.0f;
			else if (zd->physique == TD_ZP_VEHICLE) bh = 140.0f;
			else if (zd->physique == TD_ZP_SMALL)   bh = 100.0f;
			float h = S(bh);
			/* 有独立贴图的僵尸用「艺术像素 × 统一系数」算出来的高度：
			 * 体型只有 4 档，光按档位会把幽灵僵尸和天使僵尸画成一样高。
			 * 没贴图的（folder=NULL）仍走上面对 physique 的兜底值。 */
			float hz = zombie_sprite_world_h(z->type);
			if (hz > 0.0f) h = S(hz);
			/* 空中单位整体抬高：气球僵尸飞在植物这一层之上，
			 * 玩家一眼能看出「这个得用打得到空中的植物」。
			 * 气球被打爆（z->air = 0）后自然落回地面高度。 */
			float lift = z->air ? S(54.0f) : 0.0f;
			/* 弹飞小上抛（v36）：原作 Hit() 里 ySpeed=-200 配默认重力 980
			 * （YBCreate/CoinCreate 的 _gravity 默认值同源），
			 * 跳起峰值 200²/(2*980)≈20.4 世界单位、0.408 秒落地，
			 * 之后 1.6 秒贴地滑行。给个 h = 200t - 490t² 的小弧线，
			 * 配合 Cubic Out 的横移才是「弹」的感觉。 */
			if (z->launch_t > 0.0f) {
				float tt = 1.0f - z->launch_t / 2.0f;
				float hh = 200.0f * tt - 490.0f * tt * tt;
				if (hh > 0.0f) lift += S(hh);
			}
			float foot = cell_bottom(r) - lift;
			/* v46 独立外观：优先用本僵尸自己的精灵条；
			 * 若 bake 阶段没为该类型抽到贴图（folder==NULL）回退到共享 zombie_walk.png。
			 * v49：死亡态（z->dying）切到 ZS_DEATH，用 die_t 推进帧，
			 * 并按 die_scale 快放（长死亡动画压缩到上限时长内放完）。 */
			int zst = ZS_WALK;
			if (z->dying) {
				/* v62：胳膊掉了就用无臂尸体条（素材按 DamagePoint 配置合成）。 */
				zst = z->arm_off ? ZS_DEATH_NOARM : ZS_DEATH;
			} else if (z->gasp_play) {
				/* v61 读报：报纸刚被撕掉，原地仰头喘气 */
				zst = ZS_GASP;
			} else if (z->attacking) {
				zst = ZS_ATTACK;
			} else if ((z->zbh & TD_ZBF_POLE) && !z->pole_done) {
				/* v60：撑杆跳的助跑/撑杆各有独立 clip；没有这两条贴图的
				 * 僵尸由 zs_pick 自动退回 WALK，不影响其它类型。 */
				zst = (z->pole_state == 2) ? ZS_JUMP : ZS_RUN;
			} else if (z->eating) {
				/* v61 读报：暴走后啃食换成 AngryEat（张牙舞爪那套） */
				zst = z->paper_angry ? ZS_ANGEREAT : ZS_EAT;
			} else if (z->paper_angry) {
				zst = ZS_ANGER;
			}
			/* v62：胳膊掉了（半血 DamagePoint "Arm"）后，走路/啃食都要切到
			 * 无臂条，否则胳膊碎片飞出去了、身体上还长着一条胳膊（重影）。
			 * 死亡态已在上面单独切 ZS_DEATH_NOARM，这里只映射活着时的
			 * WALK/EAT；没做 __noarm 素材的僵尸由 zs_pick 自动退回基础条。 */
			if (z->arm_off && !z->dying) {
				if (zst == ZS_WALK)      zst = ZS_WALK_NOARM;
				else if (zst == ZS_EAT)  zst = ZS_EAT_NOARM;
				/* 暴走啃食（读报）没有无臂暴走条，保持原状，避免退回走路。 */
			}
			float zanim = z->attacking ? z->atk_t
			            : (z->dying ? (z->die_t * z->die_scale)
			            : (z->gasp_play ? z->gasp_t : z->anim));
			if (!draw_zombie_sprite(z->type, z->x, foot - h, h, zst, z->zvar, zanim,
			                        z->armor_hp > 0.0f)) {
				Sprite *s = spr(S_ZOMBIE);
				/* 无独立贴图的僵尸：死亡时冻结在第 0 帧，不再播走路动画 */
				draw_sprite_center(s, z->x, foot - h, h, z->dying ? 0 : frame);
			}
			/* 气球（Armor = "Balloon"）：画在头顶，血量就是 armor_hp，
			 * 打爆后消失 —— 对应原作 ArmorHitpointsEmpty("Balloon") -> Pop。 */
			if (z->air && z->armor_hp > 0.0f &&
			    strstr(zd->name, "Balloon") != NULL) {
				int colour = (strstr(zd->name, "Colour") != NULL);
				draw_balloon_icon(z->x, foot - h - S(6.0f), colour);
			}
			/* 黄油定身提示：头上糊一块黄油
			 * （原作 BuffButter.ShowButterVisual 在头顶挂 splat 贴图；
			 *  这里没有单独图元，用两个矩形近似） */
			if (z->butter_time > 0.0f) {
				float by = foot - h + S(16.0f);
				vita2d_draw_rectangle(z->x - S(15.0f), by, S(30.0f), S(13.0f),
					RGBA8(250, 205, 65, 235));
				vita2d_draw_rectangle(z->x - S(9.0f), by + S(13.0f), S(18.0f), S(4.0f),
					RGBA8(232, 178, 38, 210));
			}
			/* 血条 + [调试] 僵尸类型名
			 *
			 * 调试开关打开时：满血也画血条（绿色），并在上方写出关卡里的
			 * 真实类型名（ZombieBalloonCone 这种），方便核对刷怪配置到底
			 * 刷出了什么。空中单位头顶有气球图标，名字再抬高一点免得盖住。 */
			{
				int dbg = cheat_show_zombie_name();
				if (dbg || z->hp < z->max_hp) {
					float bw = 46.0f * (z->hp / z->max_hp);
					float by = foot - h - 8.0f;
					vita2d_draw_rectangle(z->x - 23, by, 46, 4,
							RGBA8(20, 20, 20, 190));
					unsigned int bcol;
					if (z->slow > 0) bcol = RGBA8(120, 200, 255, 255);
					else if (dbg && z->hp >= z->max_hp) bcol = RGBA8(110, 210, 110, 255);
					else bcol = RGBA8(230, 70, 70, 255);
					vita2d_draw_rectangle(z->x - 23, by, bw, 4, bcol);
					if (dbg) {
						/* 名字最长 38 字符（ZombieFootballGargantuarBlackWhiteEyes），
						 * 固定字号会横跨四个格子，所以按目标宽度 76px 自适应缩，
						 * 地板 0.85（≈6pt）保证再长也还看得出字母，底下垫一层
						 * 半透明衬板，草坪底色上也能读。 */
						float ty = by - 12.0f - (z->air ? S(46.0f) : 0.0f);
						float px = 1.5f;
						float tw = text_width(zd->name, px);
						if (tw > 76.0f) {
							px *= 76.0f / tw;
							if (px < 0.85f) px = 0.85f;
							tw = text_width(zd->name, px);
						}
						vita2d_draw_rectangle(z->x - tw * 0.5f - 2.0f, ty - 1.5f,
								tw + 4.0f, px * 7.0f + 3.0f, RGBA8(0, 0, 0, 135));
						draw_text_center(z->x, ty, px,
								RGBA8(250, 246, 190, 255), zd->name);
					}
				}
			}
			/* v62：断肢碎片（头 / 胳膊）绘制。
			 * 物理更新在 zombie_update_parts 里已经推进（死亡态也推进），
			 * 这里把「还在飞 / 落地滚」的碎片画出来；落地后按 prt_t 淡出。
			 * 之前只做了物理没接绘制，碎片等于白飞，这是 v62 遗留 bug。 */
			for (int k = 0; k < 2; k++) {
				if (!z->prt_live[k]) continue;
				int alpha = 255;
				if (z->prt_live[k] == 2) {
					float t = z->prt_t[k];
					if (t >= 1.2f) continue;
					alpha = (int)(255.0f * (1.0f - t / 1.2f));
					if (alpha < 0) alpha = 0;
				}
				draw_zombie_part(z->type, k, z->prt_x[k], z->prt_y[k],
				                 z->prt_scl[k], z->prt_rot[k], alpha);
			}
		}
	}

	/* 子弹 */
	for (int i = 0; i < BULLET_COUNT; i++) {
		const Bullet *b = &world->bullets[i];
		if (!b->used) continue;
		{
			const TowerDefenseProjectileRow *pj =
					(b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT)
					? &TD_PROJECTILES[b->ptype] : NULL;
			if (pj && pj->aw > 0) {
				/* 原作弹种按原生像素 1:1 绘制（世界坐标即原图像素），
				 * 这里用 ow/oh 而不是写死高度，否则大图元（西瓜/玉米）
				 * 会被放大、小图元（豌豆）也会失真。
				 *
				 * PROJ_VIS_SCALE 是最后一道「观感系数」：按用户给的公式
				 *   原作屏幕像素 × PSV 屏高 / 杂交版 viewport 高
				 * 严格算下来是 24 × 544/600 = 21.8 px，正是 S(oh) 的结果
				 * （杂交版 project.binary 实测 viewport_width=1080、
				 *  viewport_height=600，PSV 960×544，纵向比 0.9067
				 *  与我们 WORLD_SCALE 完全一致，横向 960/1080=0.889 只差 2%）。
				 * 也就是说公式本身已经落实，收这一档纯粹是实机观感 ——
				 * 胶囊屏上 22px 的亮绿色实心圆比 PC 上同样占比的一颗显眼，
				 * 用户反馈「还是大了一点」。取 0.8 后豌豆 19.2 世界单位
				 * （约 0.24 格宽，接近 PvZ2 原作的观感比例）。
				 * 只影响绘制，不影响碰撞（原作 projectile size 默认 28）。 */
				float h = S((float)pj->oh * PROJ_VIS_SCALE);
				draw_proj_at(pj->ax, pj->ay, pj->aw, pj->ah, b->x, b->y, h);
			}
		}
	}

	/* 阳光 */
	for (int i = 0; i < 32; i++) {
		const Sun *s = &world->suns[i];
		if (!s->used) continue;
		/* 官方阳光贴图（尺寸按世界 70 单位），最后 1.5 秒淡出 */
		float side = S(70.0f);
		float k = (s->life < 1.5f) ? (s->life / 1.5f) : 1.0f;
		unsigned int tint = RGBA8(255, 255, 255, (int)(255 * k));
		draw_sprite_tint(spr(S_SUN), s->x - side * 0.5f, s->y - side * 0.5f, side, 0, tint);
	}

	/* v38 草坪上的免费种子卡（备用物资掉的 packet）：
	 * 一张小卡片立在地上，最后 3 秒闪烁提示快消失。
	 * 卡面直接用植物的图集区域，点一下收进卡槽。 */
	for (int i = 0; i < 8; i++) {
		const Packet *pk = &world->packets[i];
		if (!pk->used) continue;
		if (pk->life < 3.0f && (((int)(pk->life * 4.0f)) & 1)) continue;
		const TowerDefensePlantRow *cd = pdef(pk->plant_type);
		float w = 44.0f, h = 34.0f;
		float x = pk->x - w * 0.5f, y = pk->y - h - 6.0f;
		vita2d_draw_rectangle(x, y, w, h, RGBA8(238, 232, 205, 255));
		vita2d_draw_rectangle(x, y, w, 3, RGBA8(126, 100, 44, 255));
		draw_plant_at(cd->ax, cd->ay, cd->aw, cd->ah, pk->x, y + h - 3.0f, 26.0f);
	}

	/* 光标（铲子模式下变橙色，提示当前是挖不是种） */
	{
		float x = W2SX(GRID_X + (float)world->cursor_col * CELL_W);
		float y = W2SY(GRID_Y + (float)world->cursor_row * CELL_H);
		float cw = S(CELL_W), ch = S(CELL_H);
		unsigned int c = world->shovel ? RGBA8(255, 150, 40, 240)
		                          : RGBA8(255, 240, 80, 220);
		vita2d_draw_rectangle(x, y, cw - 1, 3, c);
		vita2d_draw_rectangle(x, y + ch - 4, cw - 1, 3, c);
		vita2d_draw_rectangle(x, y, 3, ch - 1, c);
		vita2d_draw_rectangle(x + cw - 4, y, 3, ch - 1, c);
		if (world->shovel) {
			/* 迷你铲子图标：柄 + 头，钉在格子右上角 */
			float ix = x + cw - 22.0f, iy = y + 4.0f;
			vita2d_draw_rectangle(ix + 8.0f, iy, 4.0f, 14.0f,
					RGBA8(150, 100, 55, 255));      /* 木柄 */
			vita2d_draw_rectangle(ix, iy + 13.0f, 16.0f, 5.0f,
					RGBA8(180, 180, 190, 255));     /* 铲头 */
			vita2d_draw_rectangle(ix + 2.0f, iy + 18.0f, 12.0f, 3.0f,
					RGBA8(180, 180, 190, 255));
		}
	}

	draw_ui(world, level);

	/* 铲子模式提示条 */
	if (world->state == ST_PLAY && world->shovel)
		draw_text_center(480, 524, 3.0f,
				RGBA8(255, 190, 90, 255),
				"SHOVEL  tap a plant to dig it up");

	/* 结算 */
	if (world->state == ST_WIN) {
		vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, RGBA8(0, 40, 0, 150));
		draw_text_center(480, 230, 10.0f, RGBA8(255, 255, 200, 255), "过关！");
	}
	if (world->state == ST_LOSE) {
		vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, RGBA8(60, 0, 0, 160));
		draw_text_center(480, 230, 10.0f, RGBA8(255, 220, 220, 255), "失败");
	}
	if (world->state != ST_PLAY) {
		draw_text_center(480, 330, 3.0f, RGBA8(255, 255, 255, 220), "按 X 返回选关");
	}
}
