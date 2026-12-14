#ifndef BATTLE_GEOMETRY_H
#define BATTLE_GEOMETRY_H
#include <string.h>
#include <math.h>
#include <stddef.h>       /* NULL：grid_plant_at() 在不带 stdio 的编译单元里也要用 */
#include "battle_internal.h"

/* ---------------- 坐标 ---------------- */
/* 原作 TowerDefenseManager.GetMapCellPlantPos()（1-based 入参，内部减一）：
 *   x = gridBeginPos.X + col*gridSize.X + gridSize.X/2
 *   y = gridBeginPos.Y + row*gridSize.Y + plantOffset
 * 返回屏幕坐标。 */
#define LAWN_RIGHT_S W2SX(GRID_X + (float)COLS * CELL_W)
/* 草坪左缘（屏幕坐标）= 原作 TowerDefenseManager.GetMapGroundLeft()
 *   -> gridBeginPos.X（TowerDefenseManager.cs:2751）。
 * 气球僵尸的破裂判定正是用它：TowerDefenseZombieBalloon.cs:226
 *   if (globalPosition.X < GetMapGroundLeft() - 20.0) ArmorDelete("Balloon")
 * v140：气球必须越过这条线再往外 20 世界单位才落地，不能提前落回第 0 列。 */
#define LAWN_LEFT_S W2SX(GRID_X)
/* 索敌右边界（屏幕坐标）——对齐原作 FireComponent.groundRight。
 *
 * 原作 groundRight = GetMapGroundRight() + gridSize.X * offscreenTargetMarginColumns，
 * offscreenTargetMarginColumns 默认 1（FireComponentDefinition.cs:1762），
 * 即「草坪右缘再往右 1 列」。僵尸的 spawnColStart=10 也正好在草坪 9 列之外
 * 的第 10 列，所以原作里僵尸**一出生就 ≤ groundRight、立刻被植物索敌**。
 *
 * 旧实现把 checkRay 射线终点钉在 LAWN_RIGHT_S（正好草坪右缘，世界 980），
 * 而僵尸生成在 x=1060（世界），从出生走到踩上草坪（x<980）约 73 屏幕像素、
 * 按普通僵尸速度 S(17)≈15.4px/s 要 4.7 秒 —— 这 4.7 秒里植物对「已经
 * 走到草坪前」的僵尸完全不开火，正是用户反馈的现象。 */
#define GROUND_RIGHT_S W2SX(GRID_X + (float)(COLS + 1) * CELL_W)

/* ---------------- 向右离场：完全出屏才回收（v122） ---------------- */
/* 被魅惑的僵尸（BuffHypnoses 把 camp 翻成 PLANT、ApplyCharacterFacingSign(-1)
 * 掉头向右）与小推车，原作都是「一路向右、走出画面」才 Destroy：
 *   TowerDefenseZombie.cs:1041
 *       cachedLocalScaleX < 0 且 X > GetMapGroundRight() + 150.0 -> Destroy()；
 *       GetMapGroundRight() = gridBeginPos.X + gridNum.X * gridSize.X（草坪右缘），
 *       +150 world 已越过整张背景的可见右缘。
 *   TowerDefenseMower.cs:233-238
 *       X > mapFeature.config.edge.Z -> Destroy()；
 *       FrontlawnMap*.tres / TowerDefenseMapConfig.cs:175 的
 *       edge = Vector4(200, 0, 1100, 600)，1100 即地图/画面右缘。
 * 移植版却把阈值钉在「草坪右缘」：LAWN_RIGHT_S（前院 ≈913 屏幕像素）
 * +40（友军僵尸）/ +20（小推车），而 SCREEN_W = 960 —— 实体还有大半个身子
 * 在画面里就 used = 0（用户 2026-11-07 反馈「没走出屏幕就消失」）。
 * 统一改成 max(草坪右缘, 屏幕右缘) + 150 world：
 *   S(150) = 136 屏幕像素 > 最大僵尸整帧半宽（巨人 ≈98）与推车半宽（32），
 *   保证回收时精灵左缘也在屏幕右缘之外；取 max 是为了背景左移的地图
 *   （宝藏岛 bg_dx = -205）不会反而比旧阈值更早回收。 */
#define OFFSCREEN_CLEAR_MARGIN_W 150.0f
static inline float battle_offscreen_right_limit(void) {
    float base = LAWN_RIGHT_S;
    if (base < (float)SCREEN_W) base = (float)SCREEN_W;
    return base + S(OFFSCREEN_CLEAR_MARGIN_W);
}

/* ---- v282 戴夫后院高台：独立网格 ----------------------------------------
 * 高台 = 第 1~3 行 × 第 5~9 列。它**不是**平地网格整体上移一块：
 * 背景贴图 bg_dave_highland_*.png（1793x600，1 图素 = 1 world 单位）里这块
 * 草地自己量出来是 x 618..1035 / y 27..348 —— 5 列 83.4、3 行 107，
 * 与平地网格的 cell_w / cell_h 都不是同一个值。
 * 所以高台格给一套绝对坐标，绘制 / 点选按格换算，不做「平地 + 常数」。
 *
 * 实测（维护者 2026-11-14 给的四点 + 贴图量测）：
 *   (1,9)(3,9)(3,5) 三点右移 12~30、贴图格顶贴住栅栏下沿 27；
 *   行高比平地大 7 左右，第三行底边才是石墙顶 348。
 */
#define DAVE_HIGHLAND_X0     618.0f   /* 第 5 列左缘（world） */
#define DAVE_HIGHLAND_COL_W   83.4f
#define DAVE_HIGHLAND_Y0      27.0f   /* 第 1 行顶边（world） */
#define DAVE_HIGHLAND_ROW_H  107.0f
#define DAVE_HIGHLAND_C0       4      /* 第 5 列的 0-based 列号 */
#define DAVE_HIGHLAND_ROWS     3
#define DAVE_HIGHLAND_COLS     5
/* v284 起实际高度统一由 terrain_hl_dy(row) 逐行算（三行落差各不相同：
 * −43 / −35.45 / −27.9），这个宏只作第 1 行落差的文档性常量保留。 */
#define DAVE_HIGHLAND_RISE    43.0f   /* 第 1 行的落差：平地顶 70 → 高台顶 27 */

static inline int terrain_is_dave_highland(void) {
    return g_level && g_level->map && !strncmp(g_level->map,"DaveHighland",12);
}
static inline int terrain_is_highland_cell(int row, int col) {
    return terrain_is_dave_highland() &&
           row >= 0 && row < DAVE_HIGHLAND_ROWS &&
           col >= DAVE_HIGHLAND_C0 && col < DAVE_HIGHLAND_C0 + DAVE_HIGHLAND_COLS;
}
/* 高台格相对平地网格的**绝对**偏移（world 单位）。绘制 / 点选共用。 */
static inline float terrain_dx_cell(int row, int col) {
    if (!terrain_is_highland_cell(row, col)) return 0.0f;
    return DAVE_HIGHLAND_X0 + (float)(col - DAVE_HIGHLAND_C0) * DAVE_HIGHLAND_COL_W
           - (GRID_X + (float)col * CELL_W);
}
static inline float terrain_dy_cell(int row, int col) {
    if (!terrain_is_highland_cell(row, col)) return 0.0f;
    return DAVE_HIGHLAND_Y0 + (float)row * DAVE_HIGHLAND_ROW_H
           - (GRID_Y + (float)row * CELL_H);
}
/* v284：高台两侧的**坡度带** ---------------------------------------------
 * 贴图上高台左右都是垂直立面（左边石砌挡墙、右边木挡墙），旧实现里
 * terrain_dy_x() 是个阶跃函数：僵尸走到 x=618 那一帧整体下坠 43px，
 * 看着像「掉下来」而不是「走下来」。这里在立面**外侧**各铺一条 40 世界
 * 单位宽的陡坡，高度沿水平线性插值：
 *   43 / 40 ≈ 47°，比贴图里的垂直墙缓、又比任何斜坡陡，肉眼就是走下去。
 *
 * 坡道放在台面外侧而不是内侧：外侧是平地/泥地，僵尸踏在坡上时不会与
 * 台面草皮的边缘互相穿插（放内侧会在草皮下面「陷进去」）。
 *
 * 左坡：x ∈ [X0-40, X0)，t = 0 → 1 由外向内升高；
 * 右坡：x ∈ [X1, X1+40)，t = 1 → 0 由内向外降低。
 * 只作用于第 1~3 行（DAVE_HIGHLAND_ROWS），第 4/5 行恒为平地。 */
#define DAVE_HIGHLAND_SLOPE_W 40.0f

/* 高台第 row 行的**完整**落差（world，负值 = 更高）。
 * 注意每行不一样：高台行高 107 ≠ 平地 99.45，所以第 1 行差 43、
 * 第 3 行只差 28 —— 这是 V282 按贴图实测之后必然的结果。 */
static inline float terrain_hl_dy(int row) {
    return DAVE_HIGHLAND_Y0 + (float)row * DAVE_HIGHLAND_ROW_H
           - (GRID_Y + (float)row * CELL_H);
}

/* v316：判定专用墙顶高度（world，正值）—— 只和挡子弹有关，不参与渲染。
 *
 * 物理上台面是一块平面，高度 Z 处处相同；但高台贴图行高 107、平地网格 99.45，
 * 同一个 Z 投影到屏幕上就变成 43 / 35.45 / 27.9（每行漂移 7.55）。判定若跟着
 * 投影走，同一道挡墙会沿纵深倾斜 15 世界单位，于是「第 1 行被打穿、第 3 行却
 * 被吃掉」—— 豌豆炸弹只消失一部分、双发穿墙，都是这一条造成的。
 *
 * 这里给判定一个与投影无关的常量 = 台子的真实高度。取值依据：62 株有枪口植物
 * 里最高的出膛点是 96.79（花盆 +24 之上的豌豆向日葵），取 100 留余量。
 * 绘制 / 落位 / 出膛一律仍用 terrain_hl_dy()，画面逐像素不变。 */
#define DAVE_HIGHLAND_WALL_Z 100.0f
static inline float terrain_hl_wall_dy(int row) {
    (void)row;                     /* 三行同一个墙顶：台子是一块平面 */
    return -DAVE_HIGHLAND_WALL_Z;  /* 符号沿用 terrain_hl_dy（负值 = 更高） */
}

/* 世界 x 是否落在高台**台面**上（不含两侧坡道）。
 * 判「僵尸是不是站上了高台」必须用这个：坡道上的僵尸高度非 0，
 * 拿 terrain_dy_x()!=0 当判据会把「正在爬坡」的也算成高台单位。 */
static inline int terrain_on_highland_x(float world_x) {
    return terrain_is_dave_highland() &&
           world_x >= DAVE_HIGHLAND_X0 &&
           world_x < DAVE_HIGHLAND_X0 + (float)DAVE_HIGHLAND_COLS * DAVE_HIGHLAND_COL_W;
}

/* 连续 x 版本：给僵尸 / 弹道这类只知道「行 + 世界 x」的对象用。
 * 左右都用高台贴图自己的边（618 / 1035），不用平地列边界 —— 高台右缘本来
 * 就比平地草坪右缘更靠右，拿平地格子算会把最右一列判成平地。 */
static inline float terrain_dy_x(int row, float screen_x) {
    if (!terrain_is_dave_highland() || row < 0 || row >= DAVE_HIGHLAND_ROWS) return 0.0f;
    float dy = terrain_hl_dy(row);
    float world_x = screen_x / WORLD_SCALE + CAM_X;
    float x0 = DAVE_HIGHLAND_X0;
    float x1 = x0 + (float)DAVE_HIGHLAND_COLS * DAVE_HIGHLAND_COL_W;
    if (world_x >= x0 && world_x < x1) return dy;              /* 台面 */
    if (world_x >= x0 - DAVE_HIGHLAND_SLOPE_W && world_x < x0)  /* 左侧下坡 */
        return dy * ((world_x - (x0 - DAVE_HIGHLAND_SLOPE_W)) / DAVE_HIGHLAND_SLOPE_W);
    if (world_x >= x1 && world_x < x1 + DAVE_HIGHLAND_SLOPE_W)  /* 右侧上坡 */
        return dy * (1.0f - (world_x - x1) / DAVE_HIGHLAND_SLOPE_W);
    return 0.0f;
}

static inline float cell_cx(int col) { return W2SX(GRID_X + (float)col * CELL_W + CELL_W * 0.5f); }
/* Cell-attached effects share the exact translation used by plant_visual_pose.
 * Keep flat logical geometry intact for lane and range calculations. */
static inline float terrain_cell_cx(int row,int col){
    return cell_cx(col)+S(terrain_dx_cell(row,col));
}
static inline float cell_foot(int row) { return W2SY(GRID_Y + (float)row * CELL_H + PLANT_OFFSET); }
static inline float cell_cy(int row) { return cell_foot(row) - S(CELL_H * 0.42f); }
/* 绘制锚点：原作 GetMapCellPlantPos() 的 y = 格顶 + plantOffset(=50)，
 * 那是「格子中心」而不是「地面」。换算一下：植物/僵尸/小推车都站在格子下沿，
 * 所以绘制用的底边线 = 格底往上 6 个世界单位（留一点不压到下一格）。 */
static inline float cell_bottom(int row) {
	return W2SY(GRID_Y + (float)(row + 1) * CELL_H - 6.0f);
}
/* 弹丸出膛高度（屏幕坐标，是弹丸精灵的中心 y）。
 *
 * 不要用 cell_cy()：cell_cy 是「格子中心」高度，换算下来比植物顶端还高
 * 二十多像素，弹丸从那里飞出等于贴着格子上沿出膛，看着像从植物头顶飘过。
 * 植物绘制是「底边 = cell_bottom，高度 S(70)」，所以躯干中部 = 距地
 * S(CELL_H*0.42) ≈ 0.42 格，正是豌豆从嘴部/投手从手里抛出的位置。 */
static inline float cell_shot_y(int row) {
	return cell_bottom(row) - S(CELL_H * 0.42f);
}

/* 屋顶斜坡的逐列向下偏移（world 单位）。非屋顶 world->roof_dy 全 0，故恒返 0。 */
static inline float roof_dy_col(const Game *w, int col) {
	if (col < 0) col = 0;
	if (col >= COLS) col = COLS - 1;
	return w->roof_dy[col];
}

/* 屏幕 x 处的屋顶向下偏移（world 单位），列间线性插值（斜坡是连续的）。
 * 非屋顶全 0 → 恒返 0，平坦关卡的绘制指令与改动前逐字节一致。 */
static inline float roof_dy_x(const Game *w, float sx) {
	float wx = sx / WORLD_SCALE + CAM_X;
	float fc = (wx - GRID_X) / CELL_W;
	if (fc <= 0.0f) return w->roof_dy[0];
	int c = (int)fc;
	if (c >= COLS - 1) return w->roof_dy[COLS - 1];
	float t = fc - (float)c;
	return w->roof_dy[c] + (w->roof_dy[c + 1] - w->roof_dy[c]) * t;
}

/* One projection contract for terrain users. Fixed objects follow their cell
 * (roof column, not a half-column interpolation); moving objects sample the
 * surface at their current x. dy is in world units; *_shot_y returns screen y.
 * A screen point already projected here must never be lifted again at spawn. */
/* v361（2026-12-14）：屋顶与高台是两套互斥的高度场，terrain_surface_dy_*
 * 靠 is_roof 二选一。若新增地图同时踩中两套，这里只会取屋顶分支，而挡弹侧
 * projectile_hit_roof + terrain_is_dave_highland() 两套都会生效 —— 高度相加、
 * 阈值双重判定，静默且极难定位。由 battle_start 启动时检查一次（不放热路径）。 */
static inline int terrain_surface_system_conflict(const Game *w) {
    return w && w->is_roof && terrain_is_dave_highland();
}
static inline float terrain_surface_dy_cell(const Game *w, int row, int col) {
    return w && w->is_roof ? roof_dy_col(w,col) : terrain_dy_cell(row,col);
}
static inline float terrain_surface_dy_x(const Game *w, int row, float screen_x) {
    return w && w->is_roof ? roof_dy_x(w,screen_x) : terrain_dy_x(row,screen_x);
}
static inline float terrain_cell_shot_y(const Game *w,int row,int col) {
    return cell_shot_y(row) + S(terrain_surface_dy_cell(w,row,col));
}
static inline float terrain_shot_y_x(const Game *w,int row,float screen_x) {
    return cell_shot_y(row) + S(terrain_surface_dy_x(w,row,screen_x));
}

/* v361（2026-12-14）契约 —— fly_z 反算的合法前提：
 *
 * 本函数是「屏幕 y -> 世界高度」的反投影，只有在 screen_y 是**已投影、
 * 但未被随机散布 / 瞄准像素 / 炮口外移污染**的炮口 y 时才成立。原因：
 * 屏幕 y 同时编码了草坪纵深、地形抬升和炮口抬升；一旦再叠加 aim 像素、
 * spread 随机偏移或 spawnTween 外移，反算出的 fly_z 就不再是物理高度，
 * 挡弹判定（battle_projectile_wall.h / projectile_hit_roof）会随之出错。
 *
 * 合法（当前 10 处的口径）：
 *   - 用 by / 出生基线反算，即便实际 b->y 另加随机散布：
 *     battle_plants.c:4532 用 by 而非 by+oy（垂直扇面）、
 *     :4676/:4749 用 by 而非 by+S(50)*dir（炮口外移）。
 *   - 用已含地形投影的 terrain_shot_y_x() 结果反算：
 *     battle_projectiles.c:1386、battle_zombie_fire_projectile.c:62、
 *     battle.c:1075（先加 terrain_surface_dy_x 再反算）。
 *   - 出膛 finalize 阶段，b->y 已经过所有合法抬升：
 *     battle_plants.c:730、battle_richwood.c:101、:2577、:2781。
 *
 * 禁止：把 aimed_px / spread 随机量 / S(50.0f) 外移量之后的 b->y 传进来。
 * 若确实需要在散布后的高度上判定，应像 fire_volley_at_z() 那样显式传 z，
 * 不要在这里反算。改任一调用点前请先看 tools/check_v361_*.py 的模式断言。 */
static inline float projectile_launch_z(int launch_row, float screen_y) {
    return (cell_bottom(launch_row) - screen_y) / WORLD_SCALE;
}

static inline int projectile_hit_roof(const Game *roof, Bullet *b) {
    if (!roof || b->fly_z >= -terrain_surface_dy_x(roof, b->row, b->x)) return 0;
    b->used = 0;
    return 1;
}

/* 僵尸屏幕 x -> 所在列（脚点对齐：僵尸锚点比格子中心靠前 24 屏幕像素）。
 * 攻击范围按格判定时用它换算，避免再写一遍像素公式导致两处漂移。 */
static inline int zombie_col(float x) {
	return (int)(((x - 24.0f) / WORLD_SCALE + CAM_X - GRID_X) / CELL_W);
}

/* Inverse of the highland cell translation for plant contact lookup.
 * Preserve the existing zombie anchor correction and flat-ground behavior. */
/* Convert actual body/effect points without applying the sprite-anchor offset. */
static inline int terrain_point_grid_col(int row,float x){
    float wx=x/WORLD_SCALE+CAM_X;
    if(terrain_is_dave_highland()&&row>=0&&row<DAVE_HIGHLAND_ROWS&&wx>=DAVE_HIGHLAND_X0&&wx<DAVE_HIGHLAND_X0+DAVE_HIGHLAND_COLS*DAVE_HIGHLAND_COL_W)
        return DAVE_HIGHLAND_C0+(int)floorf((wx-DAVE_HIGHLAND_X0)/DAVE_HIGHLAND_COL_W);
    return (int)floorf((wx-GRID_X)/CELL_W);
}
/* v359：与上者完全同口径的**连续**格列（不取整），只给需要亚格容差的
 * 接触框用。普通关仍是 (wx-GRID_X)/CELL_W；高原关仍按 DAVE_HIGHLAND_COL_W。 */
static inline float terrain_point_grid_col_f(int row, float x) {
    float wx = x / WORLD_SCALE + CAM_X;
    if (terrain_is_dave_highland() && row >= 0 && row < DAVE_HIGHLAND_ROWS &&
        wx >= DAVE_HIGHLAND_X0 && wx < DAVE_HIGHLAND_X0 + DAVE_HIGHLAND_COLS * DAVE_HIGHLAND_COL_W)
        return DAVE_HIGHLAND_C0 + (wx - DAVE_HIGHLAND_X0) / DAVE_HIGHLAND_COL_W;
    return (wx - GRID_X) / CELL_W;
}
static inline int terrain_zombie_col(int row,float x){
    float wx=(x-24.0f)/WORLD_SCALE+CAM_X;
    if(terrain_is_dave_highland() && row>=0 && row<DAVE_HIGHLAND_ROWS &&
       wx>=DAVE_HIGHLAND_X0 && wx<DAVE_HIGHLAND_X0+DAVE_HIGHLAND_COLS*DAVE_HIGHLAND_COL_W)
        return DAVE_HIGHLAND_C0+(int)((wx-DAVE_HIGHLAND_X0)/DAVE_HIGHLAND_COL_W);
    return zombie_col(x);
}

/* v132：爆炸取目标专用的格列。与原版 TowerDefenseManager.GetMapGridPos()
 * （TowerDefenseManager.cs:2642）同口径：Floor((pos - gridBeginPos)/gridSize)，
 * **不夹取到 [1,gridNum]**。原版角色表是按 character.gridPos.X 建字典的
 * （TowerDefenseBattleCharacterRegistry.cs:2219 GetColumnCharactersList），
 * 草坪右缘外刚出生的僵尸（spawnColStart=10）与走到左缘之外的僵尸都有条目；
 * TowerDefenseExplode.ExplosionCollect()（:606）的格窗口循环因此收得到它们。
 *
 * 索敌/啃食用 zombie_col() 的 (int) 截断 + 调用方的 [0,COLS) 夹取是对的，
 * 但爆炸不能复用：那样「草坪边缘外」的僵尸会被整批漏掉（用户 2026-11-07
 * 反馈「灰烬炸不到格子外面的僵尸」）。 */
static inline int zombie_grid_col(float x) {
	float fc = ((x - 24.0f) / WORLD_SCALE + CAM_X - GRID_X) / CELL_W;
	int c = (int)fc;
	if (fc < 0.0f && (float)c != fc) c--;   /* 负数向 -inf 取整，等价 Floor */
	return c;
}

/* v165：对象**本体**坐标 -> 格列（不做僵尸绘制锚点的 -24 补偿）。
 * 炮弹/特效这类非僵尸对象必须用这个：battle_projectiles.c 的落点判定
 * 一直是按本体坐标算格心的，battle.c 里若改用 zombie_grid_col()，
 * 两者会差 24/63 ≈ 0.38 格，在格边界上正好错开一格（落点附加效果
 * —— 弹坑/阳光/南瓜/花瓶 —— 就会种到隔壁去）。
 * 与原版 TowerDefenseManager.GetMapGridPos() 同口径，不夹取。 */
static inline int grid_col_of_x(float x) {
	float fc = (x / WORLD_SCALE + CAM_X - GRID_X) / CELL_W;
	int c = (int)fc;
	if (fc < 0.0f && (float)c != fc) c--;
	return c;
}

/* v132：爆炸格窗口，语义对齐原版
 * GetCharactersForGridWindowList(centerColumn, centerLine, rangeColumns, rangeLines)
 * —— range 是**格半径**（0 = 只有中心那一格），行列索引都不裁剪草坪边界。
 * 与 grid_window_contains() 的区别：行列半径分开，且不对调用方传进来的
 * 列/行做任何夹取。 */
static inline int grid_window_contains_xy(int r0, int c0, int range_rows,
                                          int range_cols, int r, int c) {
	if (range_rows < 0) range_rows = 0;
	if (range_cols < 0) range_cols = 0;
	return r >= r0 - range_rows && r <= r0 + range_rows &&
	       c >= c0 - range_cols && c <= c0 + range_cols;
}

/* 屏幕点 -> (行,列)。所有「点草坪」的入口（命中格 / 铲子 / 选炮 / 种植）
 * 都走这里，免得输入层与动作层各写一份像素公式漂移。
 *
 * 屋顶斜坡：该列地面在画面上整体下移 dy，回算行号前先扣掉，否则点视觉上的
 * 某一行会被算成下一行（越靠左 dy 越大）。非屋顶 roof_dy 全 0，与改动前等价。 */
static inline int grid_cell_at_screen(const Game *w, int sx, int sy, int *pr, int *pc) {
	if (!w) return 0;
	float wx = (float)sx / WORLD_SCALE + CAM_X;
	float wy = (float)sy / WORLD_SCALE;
	float lawn_right = GRID_X + (float)COLS * CELL_W;
	if (terrain_is_dave_highland()) {
		/* 高台最右一列比平地草坪更靠右（贴图如此），点选范围跟着放宽。 */
		float hl_right = DAVE_HIGHLAND_X0 + (float)DAVE_HIGHLAND_COLS * DAVE_HIGHLAND_COL_W;
		if (hl_right > lawn_right) lawn_right = hl_right;
	}
	if (wx < GRID_X || wx >= lawn_right) return 0;
	/* 高台走自己的网格反算（列宽 / 行高 / 起点都与平地不同）。 */
	if (terrain_is_dave_highland() && wx >= DAVE_HIGHLAND_X0 &&
	    wx < DAVE_HIGHLAND_X0 + (float)DAVE_HIGHLAND_COLS * DAVE_HIGHLAND_COL_W) {
		float hbot = DAVE_HIGHLAND_Y0 + (float)DAVE_HIGHLAND_ROWS * DAVE_HIGHLAND_ROW_H;
		if (wy < DAVE_HIGHLAND_Y0) return 0;              /* 栅栏，不可种 */
		if (wy < hbot) {
			int hc = DAVE_HIGHLAND_C0 + (int)((wx - DAVE_HIGHLAND_X0) / DAVE_HIGHLAND_COL_W);
			int hr = (int)((wy - DAVE_HIGHLAND_Y0) / DAVE_HIGHLAND_ROW_H);
			if (hc < DAVE_HIGHLAND_C0) hc = DAVE_HIGHLAND_C0;
			if (hc >= DAVE_HIGHLAND_C0 + DAVE_HIGHLAND_COLS)
				hc = DAVE_HIGHLAND_C0 + DAVE_HIGHLAND_COLS - 1;
			if (hr < 0) hr = 0;
			if (hr >= DAVE_HIGHLAND_ROWS) hr = DAVE_HIGHLAND_ROWS - 1;
			*pr = hr; *pc = hc;
			return 1;
		}
		if (wy < GRID_Y + (float)DAVE_HIGHLAND_ROWS * CELL_H) return 0;   /* 石墙，不可种 */
	}
	int c = (int)((wx - GRID_X) / CELL_W);
	if (c < 0) c = 0;
	if (c >= COLS) c = COLS - 1;
	float wy_adj = wy - roof_dy_col(w, c);
	if (wy_adj < GRID_Y || wy_adj >= GRID_Y + (float)ROWS * CELL_H) return 0;
	int r = (int)((wy_adj - GRID_Y) / CELL_H);
	if (r < 0) r = 0;
	if (r >= ROWS) r = ROWS - 1;
	*pr = r;
	*pc = c;
	return 1;
}

/* v170：手动炮弹道「像素落点」的两个换算 helper。
 * 原版发射位置与格子**解耦** —— 手指 / 鼠标在哪释放，炮弹就落在哪一点，
 * 可以落在两格之间甚至草坪边缘外（用户口径 2026-11-09）。这里只做两件事：
 *   1) 把落点夹进草坪矩形（x ∈ [草坪左缘, 草坪右缘]，y ∈ [顶行上方一格, 底行地面]），
 *      允许格子之间的空隙与最外侧边缘，但不允许飞进上方卡槽 / 下方 UI；
 *   2) 像素 y -> 行，供 AOE 行窗口中心使用（原版 CreateExplode 也按像素反算格）。 */
static inline void cannon_clamp_target(const Game *w, float *tx, float *ty) {
	float lo_x = W2SX(GRID_X);
	/* A point on the exclusive right edge reprojects to column COLS. */
	float hi_x = W2SX(GRID_X + (float)COLS * CELL_W - 0.01f);
	int rows = (w && w->rows > 0) ? w->rows : ROWS;
	float lo_y = cell_bottom(0) - S(CELL_H);
	float hi_y = cell_bottom(rows - 1) + S(CELL_H * 0.5f);  /* 留半格，兼容屋顶下移 */
	/* The raised lawn extends both above and to the right of the ordinary
	 * grid. Do not extend the lower two rows or snap the aim to a cell. */
	if (terrain_is_dave_highland() &&
	    *ty < W2SY(DAVE_HIGHLAND_Y0 + DAVE_HIGHLAND_ROWS * DAVE_HIGHLAND_ROW_H) &&
	    *tx >= W2SX(DAVE_HIGHLAND_X0)) {
		/* One screen ULP can round right back to 1035 on unprojection. */
		hi_x = W2SX(DAVE_HIGHLAND_X0 + DAVE_HIGHLAND_COLS * DAVE_HIGHLAND_COL_W - 0.01f);
		lo_y = W2SY(DAVE_HIGHLAND_Y0);
	}
	if (*tx < lo_x) *tx = lo_x;
	if (*tx > hi_x) *tx = hi_x;
	if (*ty < lo_y) *ty = lo_y;
	if (*ty > hi_y) *ty = hi_y;
}

/* 像素 y -> 最近行（夹到 [0, rows)）。传该点所在列以扣掉屋顶斜坡的 roof_dy，
 * 与 grid_cell_at_screen() 同口径；只给落点 AOE 行窗口用，不反推炮口行。 */
static inline int cannon_row_of_y(const Game *w, float ty, int col) {
	int rows = (w && w->rows > 0) ? w->rows : ROWS;
	float wy = ty / WORLD_SCALE - roof_dy_col(w, col);
	int r = (int)((wy - GRID_Y) / CELL_H);
	if (r < 0) r = 0;
	if (r >= rows) r = rows - 1;
	return r;
}

static inline int cannon_row_at(const Game *w, float sx, float sy) {
    if (terrain_on_highland_x(sx / WORLD_SCALE + CAM_X)) {
        float ry = (sy / WORLD_SCALE + CAM_Y - DAVE_HIGHLAND_Y0) / DAVE_HIGHLAND_ROW_H;
        if (ry >= 0 && ry < DAVE_HIGHLAND_ROWS && w && ry < w->rows) return (int)ry;
    }
    return cannon_row_of_y(w, sy, grid_col_of_x(sx));
}

/* 方形格窗口判定 —— 原作 TowerDefenseExplode.GetCharactersForGridWindowList
 * (TowerDefenseExplode.cs:612) 的语义：以 (r0,c0) 为中心的**格**窗口，
 * range 是半径，range=0 就是单格（WildMineCannonLandingEvent.cs:181 传 (0,0)
 * 取「这一格里的角色」可证）。
 *
 * 玉米加农炮弹落点：TowerDefenseProjectileEffectCobCannonExplode.cs:34
 *   CreateExplode(pos, new Vector2(1.5f, 1.5f), ...)  → Vector2I 截断成 (1,1)
 *   → range=1 → **3×3 格**（含落点两侧的最外半格）。
 *
 * 不要再用「像素半径 ±range*CELL_W」判范围：那等于只有 2 格宽，落点左右
 * 两格靠外的那半格炸不到（2026-11-06 用户反馈「爆炸范围有问题」）。 */
static inline int grid_window_contains(int r0, int c0, int range, int r, int c) {
	if (range < 0) range = 0;
	int dr = r - r0, dc = c - c0;
	return dr >= -range && dr <= range && dc >= -range && dc <= range;
}

/* ==================================================================
 * 多格植物（原作 TowerDefensePlantConfig.extendGrid，v79）
 * ------------------------------------------------------------------
 * 玉米加农炮家族 / 热狗射手占自身格 + 右邻一格。移植版**不建影子实体**：
 * 影子会被渲染、植物更新、索敌当成第二株植物，反而更糟。统一用下面
 * 几个 helper 动态解析「这一格实际属于谁」，接入点只有四处：
 *   种植校验 battle_actions.c、铲子 battle_actions.c、
 *   僵尸啃食 battle_zombies.c、渲染/出膛 battle_render.c / battle_plants.c。
 *
 * 数据表 orig/td_plant_extend_grid.h 由 tools/gen_plant_extend_grid.py 生成。
 * 这里只前置声明查询函数，避免把整个行为层头拖进几何层。 */
int pb_plant_col_span(int type);

static inline int grid_span(const Plant *p) {
	return (p && p->used) ? pb_plant_col_span(p->type) : 1;
}

/* 视觉/逻辑中心：单格 = 格中心；两格 = 两格中点。
 * 加农炮贴图本身是「两格宽的透明画布」，把内容中心放到两格中点才不会
 * 一半压在左邻格、一半漏在右边。 */
static inline float grid_plant_cx(int col, int span) {
	return cell_cx(col) + S(CELL_W * 0.5f * (float)(span - 1));
}

/* Same footprint centre as plant_visual_pose; art-specific padding is not
 * part of an attack range or a hit box. */
static inline float terrain_plant_cx(int row, int col, int span) {
    return grid_plant_cx(col,span) + S(terrain_dx_cell(row,col));
}

/* 加农炮炮身矩形命中 —— 只给「精确格取不到本体」时兜底。
 *
 * 实测烘焙页（`vpk/PVZH/assets/game/plants_anim/<角色>/Idle__part000.png`，
 * 2026-11-06 03:0x 逐帧量过）：
 *   CobCannon    Idle 帧 185×277，可视内容 157×93，内容 x=28..185（贴到帧右缘）
 *   IceCobCannon Idle 帧 195×292，可视内容 172×97，内容 x=19..191
 *   DoomCobCannon Idle 帧 206×273，可视内容 171×96，内容 x=28..202
 * 两格足迹只有 2*S(80)=145px 宽、一格只有 S(98)=89px 高，所以炮身：
 *   - 左右各比足迹宽 6..20px（帧是居中贴的，内容在帧里偏右 → 右侧溢出更多）；
 *   - 顶部比一格高出 4..8px。
 * 点这些边缘像素时 grid_cell_at_screen() 算出来的是**邻格**，按格精确取本体
 * 必然扑空。用户 2026-11-06 报的「点前半格不开火」就落在这一类（点的是炮身，
 * 落格却偏到了隔壁）。这里按炮身矩形再认一次，规则对称、不猜方向。
 *
 * 只给「被点那格完全空着」的情况用（调用方保证），不会从邻格植物手里抢点击。 */
#define CANNON_BODY_SLACK_X   S(CELL_W * 0.35f)   /* 左右各 25px，覆盖实测 20/6px */
#define CANNON_BODY_SLACK_TOP S(CELL_H * 0.12f)   /* 顶多 11px，覆盖实测 8px */

static inline int grid_cannon_body_hit(int row, int own_col, int span, float roof_dy,
                                       float sx, float sy) {
	if (span < 1) span = 1;
	float cx  = terrain_plant_cx(row,own_col,span);
	float half = S(CELL_W * 0.5f * (float)span) + CANNON_BODY_SLACK_X;
	float bot = cell_bottom(row) + S(roof_dy) + S(4.0f);
	float top = cell_bottom(row) + S(roof_dy) - S(CELL_H) - CANNON_BODY_SLACK_TOP;
	return sx >= cx - half && sx <= cx + half && sy >= top && sy <= bot;
}

/* 出膛点：单格仍是格中心 ±22px；两格则从右半格右缘（向左射时左缘）出膛，
 * 对应热狗射手 HeadRight / HeadLeft 两个头各占一格。 */
static inline float grid_plant_muzzle_x(int col, int span, int dir) {
	float half = S(CELL_W * 0.5f * (float)(span - 1));
	return grid_plant_cx(col, span) + (float)(dir >= 0 ? 1 : -1) * (22.0f + half);
}

/* 本格是否已被「左邻两格植物」的扩展区占住（任何槽都算）。
 * 扩展格禁止再种任何植物，否则会出现两株叠在一格里。 */
static inline int grid_extended_into(const Game *w, int row, int col) {
	if (!w || row < 0 || row >= w->rows || col <= 0 || col >= COLS) return 0;
	for (int s = 0; s < TD_SLOT_COUNT; ++s) {
		const Plant *q = &w->plants[row][col - 1][s];
		if (q->used && pb_plant_col_span(q->type) > 1) return 1;
	}
	return 0;
}

/* 点/站在 (row,col) 的某个槽时，真正该作用的植物：
 * 本格有植物就用本格；本格空但左邻是两格植物，就用左邻那株本体。
 * 铲子点右半格、僵尸啃右半格都走这里。 */
static inline Plant *grid_plant_at(Game *w, int row, int col, int slot) {
	if (!w || row < 0 || row >= w->rows || col < 0 || col >= COLS ||
	    slot < 0 || slot >= TD_SLOT_COUNT) return NULL;
	Plant *p = &w->plants[row][col][slot];
	if (p->used) return p;
	if (col > 0) {
		Plant *q = &w->plants[row][col - 1][slot];
		if (q->used && pb_plant_col_span(q->type) > 1) return q;
	}
	return NULL;
}

#endif
