
/* sim_hamburger.c —— 复刻 battle.c 射击分支的 burst 逻辑，验证汉堡 8 连发节奏 */
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

int main(void) {
    int t = 0;
    for (int i = 1; i <= TD_PLANT_COUNT; i++)
        if (strcmp(TD_PLANTS[i-1].saveName, "PlantHamburger") == 0) { t = i; break; }
    const TowerDefensePlantRow *d = &TD_PLANTS[t-1];
    int burst_n = pb_hamburger_burst(t);
    printf("PlantHamburger: fireInterval=%.2f fireNum=%d 连发=%d\n\n",
           d->fireInterval, d->fireNum, burst_n);

    float dt = 1.0f/60.0f;
    float fire_timer = 0.0f, burst_timer = 0.0f;
    int burst_left = 0, shots = 0, rounds = 0;
    long dmg_total = 0;
    float first_t = -1, last_t = -1;
    float round_start = -1;
    float t_now = 0;

    printf("时刻(s)  弹种            伤害\n");
    for (int f = 0; f < 60*12; f++) {   /* 12 秒 */
        t_now = f * dt;
        fire_timer += dt;
        if (burst_left <= 0 && fire_timer >= d->fireInterval) {
            fire_timer = 0;
            burst_left = burst_n;
            burst_timer = 0;
            rounds++;
            round_start = t_now;
        }
        if (burst_left > 0) {
            burst_timer -= dt;
            if (burst_timer <= 0) {
                int dmg = 20, but = 0;
                int pj = pb_hamburger_pick(&dmg, &but);
                const char *nm = (pj > 0 && pj < TD_PROJECTILE_COUNT) ? TD_PROJECTILES[pj].name : "?";
                if (shots < 10)
                    printf("%6.2f   %-14s %3d%s\n", t_now, nm, dmg, but ? "  <- 黄油" : "");
                shots++;
                dmg_total += dmg;
                if (first_t < 0) first_t = t_now;
                last_t = t_now;
                burst_left--;
                burst_timer = 0.042f;
            }
        }
    }
    printf("\n12 秒内：%d 轮 x %d 发 = %d 发，总伤害 %ld，平均 DPS = %.1f\n",
           rounds, burst_n, shots, dmg_total, dmg_total / 12.0);
    printf("单轮跨度：%.2f s（原作 8 帧 @24fps = 0.29s）\n", last_t - round_start);
    return 0;
}
