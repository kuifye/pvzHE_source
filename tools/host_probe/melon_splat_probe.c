/* melon_splat_probe.c —— 西瓜碎裂粒子的宿主探针（v103）
 *
 * 直接编译 native/src/battle/battle_melon_splat.h 里的真函数，验证：
 *   1) 粒子数 / 存活时间 / 速度 / 重力与 MelonpultSplats.tscn 一致；
 *   2) 12 颗粒子的方向真的散开（不是像旧的 else 分支那样只会左右两组）；
 *   3) 同一颗 j 跨帧调用结果一致（绘制每帧重算，抖动就废了）；
 *   4) alpha_curve 的拐点 (0,1)(0.502,1)(1,0)；
 *   5) 帧号落在 0..8 且分布不单一。
 *
 * 编译（在 tools/host_probe 下，无需 vitasdk）：
 *   cl /nologo /utf-8 /std:c11 -I../../native/src/battle melon_splat_probe.c \
 *      /Fe:build/melon_splat_probe.exe /Fo:build/
 */
#include <math.h>
#include <stdio.h>
#include "battle_melon_splat.h"

static int fails;
#define CHECK(cond, ...) do {                     \
    if (!(cond)) { ++fails; printf("FAIL: ");     \
                   printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    /* ---- 参数与 .tscn 对齐 ---- */
    CHECK(MELON_SPLAT_COUNT == 12, "amount 应为 12，实际 %d", MELON_SPLAT_COUNT);
    CHECK(MELON_SPLAT_COUNT_GOLD == 4, "黄金西瓜 amount 应为 4，实际 %d",
          MELON_SPLAT_COUNT_GOLD);
    CHECK(fabsf(MELON_SPLAT_SEC - 0.3f) < 1e-6f, "lifetime 应为 0.3");
    CHECK(fabsf(MELON_SPLAT_SPEED - 148.44f) < 1e-3f, "初速应为 148.44");
    CHECK(fabsf(MELON_SPLAT_GRAVITY - 490.0f) < 1e-3f, "重力应为 490");
    CHECK(fabsf(MELON_SPLAT_RADIUS - 20.0f) < 1e-3f, "发射球半径应为 20");
    CHECK(MELON_SPLAT_FRAMES == 9, "纹理应为 9 帧");
    CHECK(melon_splat_count(0) == 12 && melon_splat_count(1) == 4,
          "melon_splat_count(gold) 分支错");

    /* ---- 方向确实散开：两两夹角至少 0.2 弧度 ---- */
    {
        float ang[12];
        for (int j = 0; j < 12; ++j) {
            float dx, dy;
            melon_splat_offset(j, 0.0f, &dx, &dy);
            ang[j] = atan2f(dy, dx);
        }
        float min_gap = 10.0f, max_gap = 0.0f;
        for (int a = 0; a < 12; ++a) {
            for (int b = a + 1; b < 12; ++b) {
                float d = fabsf(ang[a] - ang[b]);
                if (d > 3.14159265f) d = 6.2831853f - d;
                if (d < min_gap) min_gap = d;
                if (d > max_gap) max_gap = d;
            }
        }
        printf("angle min_gap=%.3f max_gap=%.3f\n", min_gap, max_gap);
        CHECK(min_gap > 0.25f, "有两颗粒子几乎同向（min_gap=%.3f）", min_gap);
        CHECK(max_gap > 2.5f, "粒子没有铺满一整圈（max_gap=%.3f）", max_gap);
    }

    /* ---- 确定性：同一 j、同一年龄，两次调用必须完全相等 ---- */
    for (int j = 0; j < 12; ++j) {
        float ax, ay, bx, by;
        melon_splat_offset(j, 0.12f, &ax, &ay);
        melon_splat_offset(j, 0.12f, &bx, &by);
        CHECK(ax == bx && ay == by, "第 %d 颗位移不确定（每帧会抖）", j);
        CHECK(melon_splat_frame(j) == melon_splat_frame(j), "第 %d 颗帧号不确定", j);
    }

    /* ---- 帧号范围与分布 ---- */
    {
        int seen[9] = {0}, distinct = 0;
        for (int j = 0; j < 12; ++j) {
            int fr = melon_splat_frame(j);
            CHECK(fr >= 0 && fr < 9, "第 %d 颗帧号越界：%d", j, fr);
            if (fr >= 0 && fr < 9 && !seen[fr]) { seen[fr] = 1; ++distinct; }
        }
        printf("distinct_frames=%d\n", distinct);
        CHECK(distinct >= 5, "12 颗只用到 %d 种碎片，看着像同一块复制", distinct);
    }

    /* ---- 位移量级：0.3 秒时碎块离命中点的距离 ----
     * 行程 148.44*0.3 = 44.5，起始球半径 0..20，重力在 0.3 秒内再往下
     * 拉 0.5*490*0.09 = 22。向上飞的那颗被重力抵掉一半 → 约 21；
     * 向下飞且半径最大的 → 约 86。 */
    {
        float lo = 1e9f, hi = -1e9f;
        for (int j = 0; j < 12; ++j) {
            float dx, dy;
            melon_splat_offset(j, MELON_SPLAT_SEC, &dx, &dy);
            float r = sqrtf(dx * dx + dy * dy);
            if (r < lo) lo = r;
            if (r > hi) hi = r;
        }
        printf("radius_at_life=[%.2f, %.2f]\n", lo, hi);
        CHECK(lo > 15.0f && lo < 45.0f, "最近碎块距离异常：%.2f", lo);
        CHECK(hi > 55.0f && hi < 90.0f, "最远碎块距离异常：%.2f", hi);
    }

    /* ---- 重力确实在生效 ----
     * 向上飞的那颗在 0.3 秒里本该到 -64.5（行程 44.5 + 球半径 20），
     * 重力往下拉 22，所以最上方不会低于 -50。没有重力项的话这条会挂。 */
    {
        float top = 1e9f, bottom = -1e9f;
        for (int j = 0; j < 12; ++j) {
            float dx, dy;
            melon_splat_offset(j, MELON_SPLAT_SEC, &dx, &dy);
            if (dy < top) top = dy;
            if (dy > bottom) bottom = dy;
        }
        printf("dy_range=[%.2f, %.2f]\n", top, bottom);
        CHECK(top > -50.0f, "最上方碎块到了 %.2f，重力项没生效", top);
        CHECK(bottom > 55.0f, "最下方碎块只有 %.2f，重力项没生效", bottom);
    }

    /* ---- alpha_curve ---- */
    CHECK(melon_splat_alpha(-1.0f) == 255, "负年龄应满不透明");
    CHECK(melon_splat_alpha(0.0f) == 255, "t=0 应满不透明");
    CHECK(melon_splat_alpha(0.15f) == 255, "t=0.5 之前应满不透明");
    CHECK(melon_splat_alpha(0.2f) < 255, "越过 0.502 之后应开始淡出");
    CHECK(melon_splat_alpha(0.2f) > melon_splat_alpha(0.25f), "淡出必须单调");
    CHECK(melon_splat_alpha(0.3f) == 0, "寿命结束应全透明");
    CHECK(melon_splat_alpha(0.5f) == 0, "超过寿命不应回亮");

    if (fails) { printf("MELON_SPLAT_FAILS = %d\n", fails); return 1; }
    printf("MELON_SPLAT_OK count=%d frames=%d sec=%.2f\n",
           MELON_SPLAT_COUNT, MELON_SPLAT_FRAMES, (double)MELON_SPLAT_SEC);
    return 0;
}
