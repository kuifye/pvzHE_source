#include "asset_path.h"
/* grave_art.c —— v85 用 Adobe Animate 烘焙出的原作帧画占格障碍。
 *
 * 「从地里钻出来」参考 PVZ-Godot-Dream 的 tombstone.gd / tombstone.tscn：
 *   TombstoneMask + MoundMask 两层 clip_children，生成时把石碑沉到地下，
 *   0.5s 后土堆 0.1s 归位、石碑 0.5s tween 升到原位。
 * 这里没有节点遮罩，用等价做法：只绘制纹理**露出地面线的上半段**，
 * 再在破口盖一垄土；rise=0 只有土，rise=1 是完整精灵。
 */
#include <vita2d.h>
#include "grave_art.h"
#include "grave_art_cells.h"
#include "orig/td_gravestone.h"

#define ART_PATH "app0:assets/game/grave_obstacles.png"

static vita2d_texture *s_art;
static int s_load_attempted;
/* v175：按**纹理实际尺寸**取样。
 * 历史坑：native/assets/game/grave_obstacles.png 曾经是 640x128（5 格）的旧版，
 * 而常量按 20x2=40 格取图，variant 5..19 全落在图外 -> 画出来是空的，
 * 于是「很多墓碑不渲染」。grave_art_draw 又返回 1 把几何占位也跳过了。
 * 这里在加载后按真实宽高算列数/总格数，越界一律回退到有效格，
 * 图集再不对也不会出现「有 used、有 variant、却什么都不画」。 */
static int s_cols = GRAVE_ART_COLS;
static int s_cells = GRAVE_ART_TOTAL_CELLS;

static void grave_art_load(void) {
    if (s_load_attempted) return;
    s_load_attempted = 1;
    s_art = asset_load_png(ART_PATH);
    if (s_art) {
        int w = vita2d_texture_get_width(s_art);
        int h = vita2d_texture_get_height(s_art);
        int cols = w / GRAVE_ART_CELL;
        int rows = h / GRAVE_ART_CELL;
        if (cols > 0 && rows > 0) {
            s_cols = cols;
            s_cells = cols * rows;
        }
    }
}

/* 图集实际格数（诊断 / 单测用）。 */
int grave_art_cell_count(void) {
    grave_art_load();
    return s_art ? s_cells : 0;
}

int grave_art_ready(void) {
    grave_art_load();
    return s_art != NULL;
}

static int fallback_cell(int kind) {
    switch (kind) {
    case TD_GRAVE_LOOK_RUNE:        return GRAVE_ART_FALLBACK_CELL_RUNE;
    case TD_GRAVE_LOOK_CHEST_COIN:  return GRAVE_ART_FALLBACK_CELL_CHEST_COIN;
    case TD_GRAVE_LOOK_CHEST_GOLD:  return GRAVE_ART_FALLBACK_CELL_CHEST_GOLD;
    default:                        return GRAVE_ART_FALLBACK_CELL_STONE;
    }
}

int grave_art_draw(int kind, int variant, float x, float y, float w, float h, float rise) {
    if (!grave_art_ready() || w <= 0.0f || h <= 0.0f) return 0;
    if (rise < 0.0f) rise = 0.0f;
    if (rise > 1.0f) rise = 1.0f;

    int cell = variant;
    if (cell < 0 || cell >= s_cells) cell = fallback_cell(kind);
    /* 图集比常量声明的小（旧 5 格版）时，fallback 也可能越界；再兜一层到 0，
     * 保证「只要有墓碑就一定画得出东西」。 */
    if (cell < 0 || cell >= s_cells) cell = 0;
    float c = (float)GRAVE_ART_CELL;
    float cx = (float)(cell % s_cols) * c;
    float cy = (float)(cell / s_cols) * c;
    float sx = w / c, sy = h / c;

    if (rise >= 1.0f) {
        vita2d_draw_texture_part_scale(s_art, x, y, cx, cy, c, c, sx, sy);
        return 1;
    }

    /* 精灵整体从地下 (1-rise)*h 处往上顶：可见的是纹理上部 rise 比例，
     * 贴在地面线 y+h 之上。没有 clip API 也能得到与遮罩一致的结果。 */
    float visible = rise * c;
    if (visible > 0.2f) {
        vita2d_draw_texture_part_scale(s_art, x, y + (1.0f - rise) * h,
                                       cx, cy, c, visible, sx, sy);
    }
    /* 破土口盖一小垄土，钻完就撤；参考工程的 mound 也是先于石碑归位。 */
    float mx = (float)(GRAVE_ART_MOUND_CELL % GRAVE_ART_COLS) * c;
    float my = (float)(GRAVE_ART_MOUND_CELL / GRAVE_ART_COLS) * c;
    float mound_h = h * 0.22f * (1.0f - rise * 0.35f);
    vita2d_draw_texture_part_scale(s_art, x, y + h - mound_h,
                                   mx, my, c, c, sx, mound_h / c);
    return 1;
}
