/* zombie_crater_art.h —— 由 tools/export_zombie_crater_art.py 生成，勿手改。
 *
 * 图集 native/assets/game/zombie_craters.png 的格号布局。每个坑洞有两张（两阶段），
 * 四套地形各一列 —— 与毁灭菇弹坑（v163）同一套「水面 > 夜间 > 白天」四选一。
 * 数据出处：TowerDefenseCraterN/K/NG/Imp.res 的 dieDownFliters
 * = ["CraterWhole","CraterHalf"]、dieDownTime = 30.0。
 */
#ifndef ZOMBIE_CRATER_ART_H
#define ZOMBIE_CRATER_ART_H

#define ZCR_ART_CELL_W   96
#define ZCR_ART_CELL_H   96
#define ZCR_ART_TERRAINS 4   /* 0 Day / 1 Night / 2 Water / 3 WaterNight */
#define ZCR_ART_STAGES   2   /* 0 whole / 1 half */

/* 行号 = kind * ZCR_ART_STAGES + stage */
#define ZCR_ART_KIND_NECROMANCER   0
#define ZCR_ART_KIND_SKELETON      1
#define ZCR_ART_KIND_NECROMANCER_G 2
#define ZCR_ART_KIND_IMP_SKELETON  3
#define ZCR_ART_KINDS              4

#endif
