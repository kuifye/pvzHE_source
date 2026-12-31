
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

static int find(const char *n) {
    for (int i = 1; i <= TD_PLANT_COUNT; i++)
        if (strcmp(TD_PLANTS[i-1].saveName, n) == 0) return i;
    return 0;
}

int main(void) {
    int hb = find("PlantHamburger");
    printf("PlantHamburger type=%d is_hamburger=%d burst=%d\n",
           hb, pb_is_hamburger(hb), pb_hamburger_burst(hb));

    int bg = find("PlantButterGloomShroom");
    int pg = find("PlantGloomShroom");
    printf("ButterGloom: type=%d butter_gloom=%d splat=%d\n", bg, pb_is_butter_gloom(bg), pb_is_splat(bg));
    printf("GloomShroom : type=%d butter_gloom=%d splat=%d\n", pg, pb_is_butter_gloom(pg), pb_is_splat(pg));

    /* 分布统计 */
    const int N = 200000;
    int cnt[512] = {0};
    long dmg_sum = 0; int butter_n = 0;
    for (int i = 0; i < N; i++) {
        int d = 0, b = 0;
        int pj = pb_hamburger_pick(&d, &b);
        if (pj >= 0 && pj < 512) cnt[pj]++;
        dmg_sum += d;
        butter_n += b;
    }
    printf("\n%d 次抽取：黄油 %d 次 (%.2f%%，期望 3.00%%)\n", N, butter_n, 100.0*butter_n/N);
    printf("平均伤害 %.2f\n\n", (double)dmg_sum/N);
    printf("%-14s %8s %8s\n", "projectile", "count", "pct");
    for (int i = 1; i < TD_PROJECTILE_COUNT; i++) {
        if (!cnt[i]) continue;
        printf("%-14s %8d %7.2f%%\n", TD_PROJECTILES[i].name, cnt[i], 100.0*cnt[i]/N);
    }
    return 0;
}
