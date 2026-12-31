
/* sim_mine.c —— 复刻 battle.c「植物循环(先) -> 僵尸循环(后)」，
 * 验证土豆雷的上膛/啃食/引爆时序。
 * 用真实 pb_is_potato_mine / pb_mine_arm_time / pb_explode 参数。 */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "plant_behavior.h"

#define SCREEN_W 960
#define GRID_X 260.0f
#define CELL_W 80.0f
#define CELL_H 98.0f
#define COLS 9
#define WORLD_SCALE (544.0f/600.0f)
#define LAWN_CENTER_X (GRID_X + COLS*CELL_W*0.5f)
#define CAM_X (LAWN_CENTER_X - (SCREEN_W*0.5f)/WORLD_SCALE)
#define W2SX(wx) (((wx)-CAM_X)*WORLD_SCALE)
#define LAWN_RIGHT_S W2SX(GRID_X + COLS*CELL_W)

static float cell_cx(int col){ return W2SX(GRID_X + col*CELL_W + CELL_W*0.5f); }
static int zombie_col(float x){ return (int)(((x-24.0f)/WORLD_SCALE + CAM_X - GRID_X)/CELL_W); }

#define BITE_DPS 100.0f
#define MINE_HP  300.0f

/* legacy=1 复刻旧实现（无上膛、无啃食免疫） */
static void run(const char *tag, int ptype, int C, float spd_world,
                float hp0, float zspawn_delay, int legacy)
{
    PbExplode ex;
    if (!pb_explode(ptype, &ex)) { printf("%s: no explode\n", tag); return; }
    float arm = legacy ? 0.0f : pb_mine_arm_time(ptype);

    float bx = cell_cx(C);
    float rx = ex.rangeX * CELL_W;             /* 爆炸判定半宽 */
    float eat_x = bx + 50.0f;                  /* 僵尸啃食触发点 z->x - 24 < cx + 26 */
    float zspd = spd_world * WORLD_SCALE;
    float dt = 1.0f / 60.0f;

    float zx = LAWN_RIGHT_S;
    int   zstarted = 0;
    float php = MINE_HP, zhp = hp0;
    float arm_t = arm;
    int   armed = (arm <= 0.0f);
    int   plant_used = 1, z_used = 1;
    float boom_t = -1.0f, first_bite_t = -1.0f;
    int   exploded = 0, eaten = 0;
    int   bite_blocked = 0;

    for (int f = 0; f < 60 * 60; f++) {
        float t = f * dt;
        if (!zstarted && t >= zspawn_delay) { zstarted = 1; zx = LAWN_RIGHT_S; }

        /* ---------- 植物循环（battle.c 里植物在僵尸之前）---------- */
        if (plant_used) {
            if (arm_t > 0.0f) { arm_t -= dt; if (arm_t <= 0.0f) { arm_t = 0; armed = 1; } }
            int mine_unarmed = pb_is_potato_mine(ptype) && !armed;
            if (!legacy && !mine_unarmed && zstarted && z_used) {
                if (fabsf(zx - bx) <= rx) {
                    exploded = 1; boom_t = t;
                    zhp -= ex.hurt;
                    if (zhp <= 0) z_used = 0;
                    plant_used = 0;
                }
            } else if (legacy && zstarted && z_used) {
                if (fabsf(zx - bx) <= rx) {
                    exploded = 1; boom_t = t; zhp -= ex.hurt;
                    if (zhp <= 0) z_used = 0;
                    plant_used = 0;
                }
            }
        }

        /* ---------- 僵尸循环 ---------- */
        if (zstarted && z_used) {
            int col = zombie_col(zx);
            int target = 0;   /* 1 = 选中了土豆雷 */
            if (col >= 0 && col < COLS && col == C) {
                if (zx - 24.0f < bx + 26.0f) {
                    int blocks = (!legacy) && pb_is_potato_mine(ptype) && armed;
                    if (blocks) bite_blocked = 1;
                    else target = 1;
                }
            }
            if (plant_used && target) {
                if (first_bite_t < 0) first_bite_t = t;
                php -= BITE_DPS * dt;
                if (php <= 0) { plant_used = 0; eaten = 1; }
            } else {
                zx -= zspd * dt;
            }
            if (zx < W2SX(GRID_X) + 20.0f) break;
        }
    }

    printf("%-30s %s | 僵尸%s | 植物%s%s | %s\n", tag,
           legacy ? "旧" : "新",
           z_used ? "存活" : "被炸死",
           plant_used ? "存活" : (exploded ? "已引爆" : "被啃光"),
           exploded ? "" : "",
           (exploded && !z_used) ? "✔ 踩炸" : (eaten ? "✘ 被啃光没炸" : "-"));
    if (first_bite_t > 0)
        printf("   首次被啃 t=%.1fs%s\n", first_bite_t,
               bite_blocked ? "（但已上膛，应被免疫）" : "");
    if (exploded) printf("   引爆 t=%.1fs，僵尸剩余 hp=%.0f\n", boom_t, zhp + ex.hurt);
}

static int find(const char *n) {
    for (int i = 1; i <= TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i-1].saveName, n)) return i;
    return 0;
}

int main(void) {
    int sm = find("PlantSunMine");
    PbExplode ex; pb_explode(sm, &ex);
    printf("PlantSunMine: range=%.1fx%.1f 格, hurt=%.0f, 判定半宽=%.0fpx, 上膛=%.1fs\n\n",
           ex.rangeX, ex.rangeY, ex.hurt, ex.rangeX*CELL_W, pb_mine_arm_time(sm));

    printf("== 旧实现（无上膛、无啃食免疫）==\n");
    run("僵尸 0s 出发 (300HP/17)", sm, 4, 17, 300, 0.0f, 1);
    run("僵尸 20s 出发",            sm, 4, 17, 300, 20.0f, 1);

    printf("\n== 新实现 ==\n");
    run("上膛前就到达 (0s 出发)",   sm, 4, 17, 300, 0.0f, 0);
    run("上膛前后到达 (13s 出发)",  sm, 4, 17, 300, 13.0f, 0);
    run("上膛后到达 (20s 出发)",    sm, 4, 17, 300, 20.0f, 0);
    printf("\n== 新实现：最右列 / 铁桶 ==\n");
    run("最右列 c8, 20s 出发",      sm, 8, 17, 300, 20.0f, 0);
    run("铁桶 1300HP, 20s 出发",    sm, 4, 15, 1300, 20.0f, 0);
    run("巨人 3000HP, 20s 出发",    sm, 4, 12, 3000, 20.0f, 0);
    return 0;
}
