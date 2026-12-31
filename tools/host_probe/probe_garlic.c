/* probe_garlic.c —— v82 大蒜演出时间线的宿主探针（不依赖 vitasdk）
 *
 * gcc -std=c11 -O2 -o /tmp/probe_garlic tools/host_probe/probe_garlic.c
 * 输出由 tools/verify_v82.py 解析。
 */
#include <stdio.h>
#include "../../native/src/battle/battle_garlic.h"

static void snapshot(const char *tag, float t, const GarlicState *g,
                     int row, float x, float anim) {
    printf("%s t=%.3f phase=%d row=%d x=%.3f anim=%.3f prog=%.6f\n",
           tag, t, g->phase, row, x, anim, garlic_progress(g));
}

int main(void) {
    printf("TOTAL=%.3f\n", GARLIC_TOTAL_SEC);
    printf("DUR=%.3f,%.3f,%.3f,%.3f\n", GARLIC_REACTION_SEC,
           GARLIC_GROSSOUT_SEC, GARLIC_CHANGE_SEC, GARLIC_COOLDOWN_SEC);
    printf("EASE=%.6f,%.6f,%.6f,%.6f,%.6f\n",
           garlic_ease(0.0f), garlic_ease(0.25f), garlic_ease(0.5f),
           garlic_ease(0.75f), garlic_ease(1.0f));
    printf("EASE_CLAMP=%.6f,%.6f\n", garlic_ease(-1.0f), garlic_ease(2.0f));

    GarlicState g;
    garlic_abort(&g);
    int row = 2;
    float x = 500.0f, anim = 3.0f, spd = 15.0f;
    printf("CAN_IDLE=%d\n", garlic_can_trigger(&g));
    garlic_trigger(&g, 2, 3, 4, 2);
    printf("TRIGGER phase=%d from=%d to=%d src=%d,%d can=%d\n",
           g.phase, g.from_row, g.move_row, g.src_col, g.src_row,
           garlic_can_trigger(&g));

    /* 以 1/60 秒推进，在关键时间点打印状态 */
    const float dt = 1.0f / 60.0f;
    float t = 0.0f;
    float marks[] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f};
    int mi = 1;
    snapshot("AT", t, &g, row, x, anim);
    for (int step = 1; step <= 180; ++step) {
        garlic_step(&g, dt, &row, &x, &anim, spd);
        t += dt;
        while (mi < (int)(sizeof(marks) / sizeof(marks[0])) && t + 1e-5f >= marks[mi]) {
            snapshot("AT", marks[mi], &g, row, x, anim);
            ++mi;
        }
    }
    printf("END phase=%d row=%d can=%d cooldown=%.3f\n",
           g.phase, row, garlic_can_trigger(&g), g.cooldown);

    /* 摇晃：反应段内应能取到 -1 和 +1 两端 */
    GarlicState w;
    garlic_abort(&w);
    garlic_trigger(&w, 0, 1, 0, 0);
    float wmin = 1.0f, wmax = -1.0f;
    for (int i = 0; i < 100; ++i) {
        w.t = (float)i / 100.0f * GARLIC_REACTION_SEC;
        float v = garlic_wobble(&w);
        if (v < wmin) wmin = v;
        if (v > wmax) wmax = v;
    }
    printf("WOBBLE=%.3f,%.3f\n", wmin, wmax);

    /* 大 dt 掉帧：一次推进 3 秒也不能跳过任何一段 */
    GarlicState big;
    garlic_abort(&big);
    garlic_trigger(&big, 2, 1, 3, 2);
    int brow = 2; float bx = 900.0f, banim = 0.0f;
    garlic_step(&big, 3.0f, &brow, &bx, &banim, spd);
    printf("BIGDT phase=%d row=%d x=%.3f\n", big.phase, brow, bx);

    return 0;
}
