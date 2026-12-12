/* battle_fog.h —— 战场迷雾（v204）
 *
 * 算法整体照抄原版逆向：ports/PVZ-XPLAT-main/src/Lawn/Board.cpp
 *   StageHasFog() / LeftFogColumn() / UpdateFog() / ClearFogAroundPlant() / DrawFog()
 * 「哪些关卡有雾」不在这里判，走 orig/td_fog_levels.h 的表（pck 的 FogManager）。
 * 渲染在 battle_render.c::draw_fog()，本模块只管数值与几何。
 */
#ifndef BATTLE_FOG_H
#define BATTLE_FOG_H

#include "battle_internal.h"

/* 本关的雾起始列：返回 pck FogManager.BeginColumn 的**原始 1-based** 值，
 * -1 = 本关无雾。生存关按移植版中文关卡名匹配。 */
int battle_fog_begin_column(const TowerDefenseLevelConfig *lv);

/* 当前局是否在跑迷雾（渲染层/其它组件用，省得每处重复判空）。 */
int battle_fog_enabled(void);

/* 开局：按关卡决定有无雾、首雾列、逐格形状种子，并把雾设成「刚入场」状态。 */
void battle_fog_reset(Game *w, const TowerDefenseLevelConfig *lv);

/* 每帧推进：整片雾的横向位移 + 逐格浓度涨落 + 路灯花/火炬树桩清雾。
 * 由 battle.c 在植物更新之后调用（原版 UpdateGame 的顺序）。 */
void battle_fog_update(Game *w, float dt);
int battle_fog_retreat(Game *w);
/* 按指定步长右移首雾列：step 列/次，limit 是上限列号（传 w->cols = 可以撤到全屏无雾）。
 * 返回 1 = 本次真的推进了，0 = 已到上限或本关无雾。
 * battle_fog_retreat() 等价于 step=2 / limit=cols-2 的旧行为，留给 6-1..6-3 引导关。 */
int battle_fog_retreat_step(Game *w, int step, int limit);

/* 以 (col,row) 为心清雾。size 语义与原版 ClearFogAroundPlant() 完全一致：
 *   size == 4 → 宽 7 高 5 的扁平菱形（|dx|<=3 且 |dy|<=2 且 |dx|+|dy|<=4，31 格几何上限）
 *   size != 4 → 曼哈顿距离 <= size（size=1 即十字 5 格，火炬树桩用）
 * 实际生效格还会被首雾列与网格边界裁掉，和原版一致。 */
void battle_fog_clear_around(Game *w, int col, int row, int size, float dt);

/* 以 (col,row) 为心的正方块清雾（|dx|<=radius 且 |dy|<=radius）。
 * 原版没有这个形状，是 v203「骄阳睡莲驱散 3x3 迷雾」的挂点：
 * 用户要的是整块 3x3，不是路灯花那种扁平菱形。radius=1 → 9 格。 */
void battle_fog_clear_box(Game *w, int col, int row, int radius, float dt);

/* 三叶草吹散：整片雾被推向右屏外，20 秒后缓慢回填。
 * 原版 Plant::BlowAwayFliers() 里 `mBoard->mFogBlownCountDown = 4000;`。 */
void battle_fog_blow(Game *w);

/* 整片雾被完全推出屏幕所需的横向位移（原版 1065 - LeftFogColumn*80）。 */
float battle_fog_max_offset(const Game *w);

#endif /* BATTLE_FOG_H */
