/* probe_ice_fx.c —— v95 冷冻特效的纯几何/时序自检（宿主 gcc，无 vita2d）
 *
 * 只 include battle_ice.h，复算：
 *   1) 命中碎雪 4 片的方向 / 速度 / 重力累积是否与雪豌豆粒子材质一致
 *   2) scale_curve 是否真的 1 -> 0（最后一帧收没）
 *   3) 帧号是否落在 0..3、是否随 age 推进
 *   4) 冰壳随僵尸渲染高缩放后的实际宽高（v100：0.56×身高，54:30）
 *
 * 编译：gcc -std=c11 -O2 -Wall -I native/src -I native/src/battle \
 *          -o /tmp/probe_ice_fx tools/host_probe/probe_ice_fx.c -lm
 */
#include <stdio.h>
#include <math.h>
#include "battle_ice.h"

static int fails = 0;

static void check(const char *what, int ok, const char *detail) {
    printf("%-52s %s %s\n", what, ok ? "PASS" : "FAIL", detail ? detail : "");
    if (!ok) fails++;
}

int main(void) {
    char buf[160];

    /* ---- A. 4 片碎雪在 t = 0.30 的落点 ---- */
    float ex = ICE_SPLAT_SPEED * ICE_SPLAT_SEC;               /* 44.53 */
    float eg = 0.5f * ICE_SPLAT_GRAVITY * ICE_SPLAT_SEC * ICE_SPLAT_SEC; /* 4.41 */
    float dx[4], dy[4];
    int i;
    for (i = 0; i < ICE_SPLAT_COUNT; ++i) ice_splat_offset(i, ICE_SPLAT_SEC, &dx[i], &dy[i]);

    check("A1 碎雪寿命 = 0.3s（原作 lifetime）",
          fabsf(ICE_SPLAT_SEC - 0.3f) < 1e-6f, "0.300");
    check("A2 4 片碎雪水平位移均值≈0（全向散开，不是单向）",
          fabsf((dx[0] + dx[1] + dx[2] + dx[3]) * 0.25f) < 1.0f,
          (snprintf(buf, sizeof buf, "mean dx=%.2f", (dx[0]+dx[1]+dx[2]+dx[3])*0.25f), buf));
    check("A3 竖直位移均值≈重力项（整体下坠）",
          fabsf((dy[0] + dy[1] + dy[2] + dy[3]) * 0.25f - eg) < 2.0f,
          (snprintf(buf, sizeof buf, "mean dy=%.2f grav=%.2f",
                    (dy[0]+dy[1]+dy[2]+dy[3])*0.25f, eg), buf));
    check("A4 单片刻度 ≈ 初速×时间（148.44 × 0.3 ≈ 44.5）",
          fabsf(sqrtf(dx[0]*dx[0] + (dy[0]-eg)*(dy[0]-eg)) - ex) < 1.0f,
          (snprintf(buf, sizeof buf, "r=%.2f want=%.2f",
                    sqrtf(dx[0]*dx[0] + (dy[0]-eg)*(dy[0]-eg)), ex), buf));
    check("A5 4 片方向互不相同（相邻两片夹角 = 90°）",
          fabsf((dx[0]*dx[1] + dy[0]*dy[1])) < 400.0f,
          (snprintf(buf, sizeof buf, "dot=%.1f", dx[0]*dx[1] + dy[0]*dy[1]), buf));

    /* ---- B. 缩放曲线 ---- */
    check("B1 t=0 时 scale = 1", fabsf(ice_splat_scale(0.0f) - 1.0f) < 1e-6f, "1.000");
    check("B2 t=0.15 时 scale = 0.5", fabsf(ice_splat_scale(0.15f) - 0.5f) < 1e-5f, "0.500");
    check("B3 t=0.3 时 scale = 0（收没）", ice_splat_scale(0.3f) <= 1e-6f, "0.000");
    check("B4 超时后仍夹在 0（不翻转）", ice_splat_scale(1.0f) <= 1e-6f, "0.000");

    /* ---- C. 帧序 ---- */
    int f0 = ice_splat_frame(0.0f, 0);
    int fmid = ice_splat_frame(0.15f, 0);
    int fend = ice_splat_frame(0.29f, 0);
    int in_range = 1, j;
    for (j = 0; j < 32; ++j) {
        float a = (float)j / 32.0f * ICE_SPLAT_SEC;
        int fr = ice_splat_frame(a, j);
        if (fr < 0 || fr > 3) in_range = 0;
    }
    check("C1 起手帧 = 0", f0 == 0, (snprintf(buf, sizeof buf, "f=%d", f0), buf));
    check("C2 中段帧前进", fmid >= 1 && fmid <= 2, (snprintf(buf, sizeof buf, "f=%d", fmid), buf));
    check("C3 收尾帧接近末帧", fend == 3, (snprintf(buf, sizeof buf, "f=%d", fend), buf));
    check("C4 任意时刻帧号都在 0..3（4 帧素材）", in_range, "");

    /* ---- D. 冰壳兜底几何（v99：有精灵条的僵尸走 zombie_trap_sizes.h 实测表，
     *      这里只验「无表可查」的车类/UFO 走的 0.56×身高 兜底路径） ---- */
    float w130 = 0.0f, h130 = 0.0f, w100 = 0.0f, h100 = 0.0f, w258 = 0.0f, h258 = 0.0f;
    ice_trap_size(130.0f, &w130, &h130);   /* 普通僵尸 world_h */
    ice_trap_size(100.0f, &w100, &h100);   /* 小鬼 */
    ice_trap_size(258.0f, &w258, &h258);   /* 巨人 */
    check("D1 冰壳宽/高 = 54/30（保持原作比例）",
          fabsf(ICETRAP_ART_W / ICETRAP_ART_H - 1.8f) < 1e-5f &&
          fabsf(w130 / h130 - 1.8f) < 1e-4f, "1.800");
    check("D2 兜底：普通僵尸 0.56×130 = 72.8（不再是固定 93.6）",
          w130 > 68.0f && w130 < 78.0f, (snprintf(buf, sizeof buf, "w=%.1f", w130), buf));
    check("D3 冰壳高只到小腿（< 0.35 × 僵尸渲染高）",
          h130 < 130.0f * 0.35f, (snprintf(buf, sizeof buf, "h=%.1f", h130), buf));
    check("D4 兜底仍随体型缩放：小鬼 < 普通 < 巨人，且与身高同比例",
          w100 < w130 && w130 < w258 &&
          fabsf(w258 / w130 - 258.0f / 130.0f) < 1e-3f,
          (snprintf(buf, sizeof buf, "%.1f/%.1f/%.1f", w100, w130, w258), buf));
    ice_trap_size(15.0f, &w100, &h100);
    check("D5 极小体型不缩成点（MIN_W 兜底）",
          w100 >= ICETRAP_MIN_W - 1e-4f,
          (snprintf(buf, sizeof buf, "w=%.1f", w100), buf));

    /* ---- E. 染色系数 ---- */
    check("E1 冰蓝 R<G<B，且 B=1（原作 0.2/0.35/1.0 的比例）",
          ICE_TINT_R < ICE_TINT_G && ICE_TINT_G < ICE_TINT_B &&
          fabsf(ICE_TINT_B - 1.0f) < 1e-6f, "");
    check("E2 冰蓝保住 30% 以上红通道（不压成剪影）", ICE_TINT_R >= 0.30f, "");
    check("E3 冻结色比减速色更亮（霜白）",
          FROZEN_TINT_R > ICE_TINT_R && FROZEN_TINT_G > ICE_TINT_G, "");

    printf("\nRESULT: %s (fails=%d)\n", fails ? "FAIL" : "ALL PASS", fails);
    return fails ? 1 : 0;
}
