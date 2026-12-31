
/* sim_blover.c —— 复刻 battle.c 的僵尸移动 + 击退叠加，验证实际后退格数 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "plant_behavior.h"

#define WORLD_SCALE (544.0f/600.0f)
#define CELL_W 80.0f
#define S(v) ((v)*WORLD_SCALE)

static int find(const char *n) {
    for (int i = 1; i <= TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i-1].saveName, n)) return i;
    return 0;
}

static void run(const char *plant, int huge, float spd_world) {
    int t = find(plant);
    if (!t) { printf("%s not found\n", plant); return; }
    PbBlover b; pb_blover(t, &b);

    /* 目标筛选（与原作 CanProcessTarget 同口径） */
    float dist;
    if (huge && !b.hugeAllowed) {
        printf("%-20s %-12s -> 推不动（checkPhysiqueHuge=false）\n",
               plant, huge ? "巨人/冰车" : "普通");
        return;
    }
    dist = huge ? b.hugeLength : b.length;
    if (dist <= 0.0f) {
        printf("%-20s %-12s -> blowLength=0，不推\n", plant, huge ? "巨人/冰车" : "普通");
        return;
    }

    float px = S(CELL_W * dist);
    float push_v = 0, push_t = 0;
    if (b.time > 0.05f) { push_v = px / b.time; push_t = b.time; }
    else push_t = -1;

    float dt = 1.0f/60.0f, x = 500.0f, x_ref = 500.0f;
    float zspd = spd_world * WORLD_SCALE;
    float mark[3] = {0.5f, 2.0f, 3.0f};
    int mi = 0;

    for (int f = 0; f < 60*3; f++) {
        float now = f * dt;
        x_ref -= zspd * dt;
        x -= zspd * dt;
        if (push_t > 0) {
            x += push_v * dt;
            push_t -= dt;
            if (push_t <= 0) push_t = 0;
        } else if (push_t < 0) {
            x += px;      /* 瞬移型（time<=0） */
            push_t = 0;
        }
        if (mi < 3 && now >= mark[mi]) {
            float d = (x - x_ref) / (CELL_W * WORLD_SCALE);
            printf("%-20s %-10s t=%.1fs 后退 %.2f 格（%.1f px）\n",
                   plant, huge ? "巨人/冰车" : "普通", now, d, x - x_ref);
            mi++;
        }
    }
}

int main(void) {
    printf("== 新实现：击退是「time 秒内匀速推 dist 格」，与僵尸前行叠加 ==\n");
    printf("（普通僵尸 17 世界单位/s，巨人 12）\n\n");
    run("PlantSnowBlover",   0, 17);
    run("PlantSnowBlover",   1, 12);
    printf("\n");
    run("PlantCactusBlover", 0, 17);
    run("PlantCactusBlover", 1, 12);
    printf("\n== 对照：旧实现（瞬移 0.5 格，所有人包括巨人）==\n");
    printf("所有僵尸 t=0 立即后退 %.2f 格（%.1f px），之后照常前进\n",
           0.5f, S(CELL_W*0.5f));
    return 0;
}
