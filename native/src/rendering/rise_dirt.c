#include "asset_path.h"
/* rise_dirt.c —— v86 伴舞破口贴原作破土尘土。
 *
 * 原作 RiseDirt / RiseDirtBig 是 Godot 粒子材质（ParticleProcessMaterial），
 * 没有可烘焙的帧；PSV 侧改用同一演出的 Adobe Animate 资源
 * DiggerRisingDirt（121 帧 / 60fps / 89x30），由 tools/extract_rise_dirt.py
 * 烤成 12x11 网格。这样破口用的是原作美术，不是自绘占位。
 * 第 120 帧本来就是空画面，尘土收尾时正好自然消失。
 */
#include <vita2d.h>
#include "rise_dirt.h"
#include "rise_dirt_cells.h"

#define ART_PATH "app0:assets/game/rise_dirt.png"

static vita2d_texture *s_art;
static int s_load_attempted;

static void rise_dirt_load(void) {
    if (s_load_attempted) return;
    s_load_attempted = 1;
    s_art = asset_load_png(ART_PATH);
}

int rise_dirt_ready(void) {
    rise_dirt_load();
    return s_art != NULL;
}

int rise_dirt_draw(float cx, float ground_y, float w, float h, float elapsed) {
    if (!rise_dirt_ready() || w <= 0.0f || h <= 0.0f) return 0;
    if (elapsed < 0.0f) elapsed = 0.0f;

    int frame = (int)(elapsed * RISE_DIRT_FPS);
    if (frame >= RISE_DIRT_FRAMES) frame = RISE_DIRT_FRAMES - 1;
    float sx = (float)(frame % RISE_DIRT_COLS) * RISE_DIRT_CELL_W;
    float sy = (float)(frame / RISE_DIRT_COLS) * RISE_DIRT_CELL_H;
    float kx = w / (float)RISE_DIRT_CELL_W;
    float ky = h / (float)RISE_DIRT_CELL_H;
    /* 土粒压在地面线上：大半截露在地面，下缘被地面「吞掉」 */
    vita2d_draw_texture_part_scale(s_art, cx - w * 0.5f, ground_y - h * 0.62f,
                                   sx, sy, (float)RISE_DIRT_CELL_W,
                                   (float)RISE_DIRT_CELL_H, kx, ky);
    return 1;
}
