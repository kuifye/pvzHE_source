/* grave_art_cells.h —— 由 tools/extract_grave_art.py 生成，勿手改。
 * 图集 assets-src/grave_obstacles.png 的格号布局与 C 侧取图坐标。 */
#ifndef GRAVE_ART_CELLS_H
#define GRAVE_ART_CELLS_H

#define GRAVE_ART_CELL 128
#define GRAVE_ART_COLS 20
#define GRAVE_ART_ROWS 2
#define GRAVE_ART_STONE_VARIANTS 20
#define GRAVE_ART_OTHER_BASE 20
#define GRAVE_ART_MOUND_CELL 36
#define GRAVE_ART_TOTAL_CELLS 40

/* variant 无效时按 look 兜底，格号来自 td_gravestone.h 的条序。 */
#define GRAVE_ART_FALLBACK_CELL_STONE 0
#define GRAVE_ART_FALLBACK_CELL_RUNE 32
#define GRAVE_ART_FALLBACK_CELL_CHEST_COIN 20
#define GRAVE_ART_FALLBACK_CELL_CHEST_GOLD 21

#endif
