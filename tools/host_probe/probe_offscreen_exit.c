/* probe_offscreen_exit.c —— v122「向右离场必须完全出屏」的纯几何自检
 *（宿主 gcc，无 vita2d / 无 PS Vita 依赖）
 *
 * 只 include battle_geometry.h（内含 battle_offscreen_right_limit），
 * 复算 9 类地图的：
 *   1) 旧阈值 LAWN_RIGHT_S+40 / +20 落在屏幕内（还有半身可见）
 *   2) 新阈值 = max(草坪右缘, SCREEN_W) + S(150)，且精灵左缘已 > 屏幕右缘
 *   3) 原作边界换算：groundRight+150 = 1130 world、edge.Z = 1100 world
 *   4) 时间线：友军僵尸 23 px/s、小推车 520 px/s，各自多显示多久
 *
 * 编译：gcc -std=c11 -O2 -Wall -I native/src -I native/src/battle \
 *          -o /tmp/probe_offscreen_exit tools/host_probe/probe_offscreen_exit.c -lm
 */
#include <stdio.h>
#include <math.h>
#include <string.h>

#include "battle_geometry.h"

/* battle.c 里的全局几何变量：探针自己定义一份，按地图逐项赋值。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, GRID_X = 260.0f;
float CAM_X = 0.0f, MOWER_WORLD_X = 230.0f;

static int g_pass = 0, g_fail = 0;
static void check(const char *name, int ok, const char *detail) {
    printf("%-58s %s %s\n", name, ok ? "PASS" : "FAIL", detail ? detail : "");
    if (ok) g_pass++; else g_fail++;
}

/* 与 native/src/battle/battle_map.c 的 MAP_GEOM 一致（只取 x 相关字段）。 */
typedef struct { const char *name; float cell_w, grid_dx, bg_dx; } MapGeom;
static const MapGeom MAPS[] = {
    {"FRONTLAWN",     81.625f,   0.0f,  -12.0f},
    {"BACKYARD",      78.875f,   0.0f,    0.0f},
    {"BACKYARD_FULL", 78.0f,     0.0f,    0.0f},
    {"ROOF",          80.0f,     0.0f,    0.0f},
    {"TREASURE",      81.125f, -205.0f, -205.0f},
    {"UNDEAD",        80.0f,     0.0f,   -6.0f},
    {"LABORATORY",    81.75f,    0.0f,  -14.0f},
    {"MAGIC_GARDEN",  80.25f,    0.0f,    3.0f},
    {"MAGIC_POOL",    78.0f,     0.0f,    0.0f},
};

/* 精灵绘制半宽（屏幕像素）：
 * 巨人整帧不透明宽 ≈ 0.84 × 渲染高，渲染高 = S(258) ⇒ 半宽 ≈ 98；
 * 小推车 draw_sprite_center(高 S(58))，mower.png 78×64 ⇒ 半宽 = 78/64*S(58)/2。 */
#define ZOMBIE_MAX_HALF 98.0f
#define MOWER_HALF      (78.0f / 64.0f * S(58.0f) * 0.5f)

int main(void) {
    char buf[160];

    /* ---- A. 常量与屏幕几何 ---- */
    check("A1 屏幕宽 960 / WORLD_SCALE = 544/600",
          SCREEN_W == 960 && fabsf(WORLD_SCALE - 544.0f / 600.0f) < 1e-6f, "");
    check("A2 完全出屏余量 150 world = 136 屏幕像素",
          fabsf(OFFSCREEN_CLEAR_MARGIN_W - 150.0f) < 1e-5f &&
          fabsf(S(OFFSCREEN_CLEAR_MARGIN_W) - 136.0f) < 1e-3f,
          (snprintf(buf, sizeof buf, "S(150)=%.2f", S(150.0f)), buf));
    check("A3 余量大于最大僵尸/推车半宽（完全出屏才回收）",
          S(150.0f) > ZOMBIE_MAX_HALF && S(150.0f) > MOWER_HALF,
          (snprintf(buf, sizeof buf, "margin=%.1f zombie=%.1f mower=%.1f",
                    S(150.0f), ZOMBIE_MAX_HALF, MOWER_HALF), buf));

    /* ---- B. 原作边界（world 单位） ---- */
    /* GetMapGroundRight() = gridBeginPos.X + gridNum.X*gridSize.X = 260+9*80 = 980 */
    float orig_ground_right = 260.0f + 9.0f * 80.0f;
    float orig_zombie_destroy = orig_ground_right + 150.0f;
    float orig_mower_destroy = 1100.0f;   /* FrontlawnMap*.tres: edge = (200,0,1100,600) */
    check("B1 原作魅惑僵尸 Destroy 在 groundRight+150 = 1130 world",
          fabsf(orig_zombie_destroy - 1130.0f) < 1e-4f, "");
    check("B2 原作小推车 Destroy 在 edge.Z = 1100 world",
          fabsf(orig_mower_destroy - 1100.0f) < 1e-4f, "");
    check("B3 两者都大于草坪右缘 980（出场地≠出屏幕）",
          orig_ground_right < orig_mower_destroy && orig_ground_right < orig_zombie_destroy, "");

    /* ---- C. 逐地图：旧阈值在屏幕内、新阈值完全出屏 ---- */
    int all_old_inside = 1, all_new_clear = 1, all_new_later = 1;
    float min_gain_z = 1e9f, min_gain_m = 1e9f;
    for (unsigned i = 0; i < sizeof(MAPS) / sizeof(MAPS[0]); ++i) {
        const MapGeom *m = &MAPS[i];
        CELL_W = m->cell_w;
        GRID_X = 260.0f + m->grid_dx;
        CAM_X  = m->bg_dx;

        float lawn = LAWN_RIGHT_S;
        float old_z = lawn + 40.0f;
        float old_m = lawn + 20.0f;
        float lim = battle_offscreen_right_limit();

        printf("MAP %-14s LAWN=%.1f OLD_Z=%.1f OLD_M=%.1f LIMIT=%.1f SCREEN=%.1f\n",
               m->name, lawn, old_z, old_m, lim, (float)SCREEN_W);
        if (!(old_z < SCREEN_W && old_m < SCREEN_W)) all_old_inside = 0;
        if (!(lim - ZOMBIE_MAX_HALF >= SCREEN_W && lim - MOWER_HALF >= SCREEN_W)) all_new_clear = 0;
        if (!(lim > old_z && lim > old_m)) all_new_later = 0;
        if (lim - old_z < min_gain_z) min_gain_z = lim - old_z;
        if (lim - old_m < min_gain_m) min_gain_m = lim - old_m;
    }
    check("C1 9 张地图的旧阈值（僵尸+40/推车+20）全部仍在屏幕内",
          all_old_inside, "旧实现会半身消失");
    check("C2 9 张地图的新阈值都让最大僵尸与推车完全出屏",
          all_new_clear, "lim - half >= 960");
    check("C3 新阈值一律晚于旧阈值（背景左移的地图也不会更早）",
          all_new_later,
          (snprintf(buf, sizeof buf, "min +z=%.1f +m=%.1f px", min_gain_z, min_gain_m), buf));

    /* ---- D. 前院时间线（用户看到的那一帧） ---- */
    CELL_W = 81.625f; GRID_X = 260.0f; CAM_X = -12.0f;
    float lawn = LAWN_RIGHT_S, lim = battle_offscreen_right_limit();
    float old_z = lawn + 40.0f, old_m = lawn + 20.0f;
    /* 友军僵尸 speed = S(17)*1.5 ≈ 23.1 px/s；推车 520 px/s（battle_world.c） */
    float zombie_speed = S(17.0f) * 1.5f;
    float mower_speed = 520.0f;
    printf("FRONTLAWN LAWN=%.3f OLD_Z=%.3f OLD_M=%.3f LIMIT=%.3f\n", lawn, old_z, old_m, lim);
    printf("ZOMBIE_V=%.3f OLD_T=%.3f NEW_T=%.3f GAIN_T=%.3f\n",
           zombie_speed, (old_z - 900.0f) / zombie_speed,
           (lim - 900.0f) / zombie_speed, (lim - old_z) / zombie_speed);
    printf("MOWER_V=%.3f OLD_T=%.3f NEW_T=%.3f GAIN_T=%.3f\n",
           mower_speed, (old_m - 900.0f) / mower_speed,
           (lim - 900.0f) / mower_speed, (lim - old_m) / mower_speed);
    check("D1 前院草坪右缘 913 < 屏幕右缘 960（问题成立）",
          fabsf(lawn - 912.7f) < 1.0f && lawn < SCREEN_W, "");
    check("D2 新阈值 1096 = 960 + 136（屏幕右缘 + 150 world）",
          fabsf(lim - (960.0f + S(150.0f))) < 1e-3f, "");
    check("D3 友军僵尸多显示 >5 秒、推车多显示 >0.25 秒",
          (lim - old_z) / zombie_speed > 5.0f && (lim - old_m) / mower_speed > 0.25f, "");

    printf("RESULT pass=%d fail=%d\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
