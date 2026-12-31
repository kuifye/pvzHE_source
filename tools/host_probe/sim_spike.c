
/* sim_spike.c —— 用真实 pb_spike 参数模拟「普通僵尸走过地刺」
 * 复刻 battle.c 里的地刺结算片段（同一套公式），在 PC 上跑 60fps 时步。 */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "plant_behavior.h"

#define WORLD_SCALE (544.0f/600.0f)

static void sim(const char *name, float hp, float spd_world) {
    int t = -1;
    for (int i = 1; i <= TD_PLANT_COUNT; i++)
        if (strcmp(TD_PLANTS[i-1].saveName, name) == 0) { t = i; break; }
    PbSpike sk;
    if (t < 0 || !pb_spike(t, &sk)) { printf("%s: NOT A SPIKE\n", name); return; }

    float px = 400.0f;                       /* 地刺所在格中心（屏幕坐标） */
    float half = (sk.width * 0.5f + 18.0f) * WORLD_SCALE;
    float x = px + half + 4.0f;              /* 从右侧进入判定框 */
    float zspd = spd_world * WORLD_SCALE;    /* 屏幕 px/s */
    float timer = 0.0f, dt = 1.0f/60.0f;
    int hits = 0; float dist = 0.0f;

    while (x > px - half - 4.0f) {
        int in_box = (fabsf(x - px) <= half);
        timer += dt;
        if (!in_box) {
            timer = sk.interval;
        } else if (timer >= sk.interval) {
            timer = 0.0f;
            hp -= (float)sk.damage;
            hits++;
        }
        x -= zspd * dt;
        dist += zspd * dt;
    }
    printf("%-16s ivl=%.2f box=%.0fpx  pass=%.1fs  hits=%d  dmg=%d  hp %.0f -> %.0f  %s\n",
           name, sk.interval, half * 2, dist / zspd, hits, hits * sk.damage,
           hp + hits * sk.damage, hp, hp <= 0 ? "KILLED" : "survived");
}

int main(void) {
    printf("== 普通僵尸 300HP / 17px/s ==\n");
    sim("PlantCorntrop",   300, 17);
    sim("PlantPotSpike",   300, 17);
    printf("== 铁桶僵尸 1300HP / 15px/s ==\n");
    sim("PlantCorntrop",  1300, 15);
    printf("== 巨人 3000HP / 12px/s ==\n");
    sim("PlantPotSpike",  3000, 12);
    return 0;
}
