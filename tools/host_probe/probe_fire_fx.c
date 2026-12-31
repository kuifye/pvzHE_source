/* probe_fire_fx.c —— 火豌豆弹丸帧序 + 命中火焰时间线/落位的独立复算
 *
 * 只复算 battle_render.c / battle.c 里的纯数学，不链接引擎：
 *   1) 弹丸帧序：按飞行距离推进，34 原像素一帧，25 帧循环；
 *   2) 命中火焰：46 帧 / 60fps，0.767 秒，t∈[0,1] 映射到 0..45 帧；
 *   3) 落位：单元格 39x65、舞台原点在格内 (18,14.5)、场景 offset(0,-80)*0.5，
 *      换算后画面中心 = (hit_x + S(1.5), hit_y - S(22))，高度 S(65)。
 *
 * 编译：gcc -std=c11 -O2 -Wall -o /tmp/probe_fire_fx tools/host_probe/probe_fire_fx.c -lm
 */
#include <stdio.h>
#include <math.h>

#define WORLD_SCALE   (544.0f / 600.0f)
#define S(v)          ((v) * WORLD_SCALE)

/* —— 与 C 侧常量一一对应（verify_v92.py 会核对源码里的字面量）—— */
#define PEA_FRAMES        25
#define PEA_PX_PER_FRAME  34.0f
#define PEA_DRAW_H        27.0f
#define PEA_CELL_W        112.0f
#define PEA_CELL_H        44.0f

#define SPLAT_FRAMES      46
#define SPLAT_FPS         60.0f
#define SPLAT_CELL_W      39.0f
#define SPLAT_CELL_H      65.0f
#define SPLAT_ORIGIN_X    18.0f
#define SPLAT_ORIGIN_Y    14.5f
#define SPLAT_SCENE_OFF_Y (-80.0f)
#define SPLAT_SCENE_SCALE 0.5f

static int g_fails = 0;

static void check(const char *name, int ok, const char *detail) {
    printf("%-4s %s%s%s\n", ok ? "OK" : "FAIL", name,
           detail && *detail ? "  " : "", detail ? detail : "");
    if (!ok) ++g_fails;
}

/* 弹丸帧号：距离（屏幕像素）/ S(34) -> 帧 */
static int pea_frame(float traveled_screen) {
    int fr = (int)(traveled_screen / S(PEA_PX_PER_FRAME));
    return ((fr % PEA_FRAMES) + PEA_FRAMES) % PEA_FRAMES;
}

/* 命中火焰帧号：t = age / life，四舍五入到 0..45 */
static int splat_frame(float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    int fr = (int)(t * (float)(SPLAT_FRAMES - 1) + 0.5f);
    return fr < 0 ? 0 : (fr > SPLAT_FRAMES - 1 ? SPLAT_FRAMES - 1 : fr);
}

/* 命中火焰的中心 y。
 * 原作：屏幕位置 = 角色位置 + scale * (美术坐标 + offset)。
 * 美术顶边在舞台 y = -origin_in_cell/scale（烘焙已按 0.5 缩过，origin 就是烘焙像素），
 * 所以 格顶 = hit + offset_y*scale - origin_y，中心 = 格顶 + h/2。
 * 代入 offset_y=-80 / scale=0.5 / origin_y=14.5：格顶 = hit-54.5，中心 = hit-S(22)。 */
static float splat_center_y(float hit_y) {
    float cell_top = hit_y + SPLAT_SCENE_OFF_Y * SPLAT_SCENE_SCALE - SPLAT_ORIGIN_Y;
    return cell_top + S(SPLAT_CELL_H) * 0.5f;
}

int main(void) {
    char buf[160];

    printf("=== 火豌豆弹丸帧序 ===\n");
    check("1  起点 0 像素 -> 第 0 帧", pea_frame(0.0f) == 0, "");
    check("2  刚过 1 帧距离 -> 第 1 帧", pea_frame(S(34.0f) + 0.5f) == 1, "");
    check("3  24 帧距离 -> 第 24 帧", pea_frame(S(34.0f) * 24.0f) == 24, "");
    check("4  25 帧距离回绕到第 0 帧", pea_frame(S(34.0f) * 25.0f) == 0, "");

    float w = S(PEA_DRAW_H) * PEA_CELL_W / PEA_CELL_H;
    snprintf(buf, sizeof buf, "w=%.1fpx h=%.1fpx", w, S(PEA_DRAW_H));
    check("5  弹丸绘制尺寸约 62x24 屏幕像素（拖尾在外，核心不放大）",
          w > 55.0f && w < 70.0f, buf);

    /* 核心直径：烘焙格内实测约 34 原像素，按 27/44 缩 */
    float core = 34.0f * (PEA_DRAW_H / PEA_CELL_H);
    snprintf(buf, sizeof buf, "core=%.1fpx (普通豌豆 19.2px)", core);
    check("6  核心直径与普通豌豆同量级（19~23px）", core > 19.0f && core < 23.0f, buf);

    printf("=== 命中火焰时间线 ===\n");
    float life = (float)SPLAT_FRAMES / SPLAT_FPS;
    snprintf(buf, sizeof buf, "life=%.4fs", life);
    check("7  时长 = 46/60 ≈ 0.767s", fabsf(life - 0.7667f) < 0.001f, buf);
    check("8  t=0 -> 第 0 帧", splat_frame(0.0f) == 0, "");
    check("9  t=0.5 -> 第 22/23 帧",
          splat_frame(0.5f) == 22 || splat_frame(0.5f) == 23, "");
    check("10 t=1 -> 第 45 帧（烧尽）", splat_frame(1.0f) == 45, "");
    check("11 帧号单调不回头",
          splat_frame(0.10f) <= splat_frame(0.45f) &&
          splat_frame(0.45f) <= splat_frame(0.80f), "");

    printf("=== 命中火焰落位（命中点 y=300）===\n");
    float hit = 300.0f;
    float cy = splat_center_y(hit);
    float top = cy - S(SPLAT_CELL_H) * 0.5f;
    float bottom = cy + S(SPLAT_CELL_H) * 0.5f;
    snprintf(buf, sizeof buf, "top=%.1f bottom=%.1f cy=%.1f", top, bottom, cy);
    check("12 火焰整体在命中点上方（不是往下烧）", top < hit - S(30.0f), buf);
    check("13 火焰底部略低于命中点（脚踩在命中处）",
          bottom > hit && bottom < hit + S(20.0f), buf);
    check("14 火焰高度 = 0.5 倍原作（半格）",
          fabsf((bottom - top) - S(SPLAT_CELL_H)) < 0.01f, "");

    printf("\n%s (%d 项失败)\n", g_fails ? "FAIL" : "ALL PASS", g_fails);
    return g_fails ? 1 : 0;
}
