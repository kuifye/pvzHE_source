
/* sim_gloom.c —— 用真实 pb_melee 参数 + 复刻 battle.c 的近战段，
 * 验证忧郁菇 3x3 的命中形状与节奏（含「身后」）。 */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "plant_behavior.h"

#define SCREEN_W 960
#define GRID_X 260.0f
#define GRID_Y 75.0f
#define CELL_W 80.0f
#define CELL_H 98.0f
#define COLS 9
#define ROWS 5
#define WORLD_SCALE (544.0f/600.0f)
#define LAWN_CENTER_X (GRID_X + COLS*CELL_W*0.5f)
#define CAM_X (LAWN_CENTER_X - (SCREEN_W*0.5f)/WORLD_SCALE)
#define W2SX(wx) (((wx)-CAM_X)*WORLD_SCALE)
#define W2SY(wy) ((wy)*WORLD_SCALE)

static float cell_cx(int col){ return W2SX(GRID_X + col*CELL_W + CELL_W*0.5f); }
static int zombie_col(float x){ return (int)(((x-24.0f)/WORLD_SCALE + CAM_X - GRID_X)/CELL_W); }

typedef struct { int used, row; float x, hp; } Z;

static int melee_in_range(const PbMelee *ml, int r, int c, const Z *z) {
    if (ml->checkLine && z->row != r) return 0;
    if (ml->gridCols > 0 || ml->gridRows > 0) {
        int zc = zombie_col(z->x);
        return (abs(zc - c) <= ml->gridCols) && (abs(z->row - r) <= ml->gridRows);
    }
    return 0;
}

int main(void) {
    int t = 0;
    for (int i = 1; i <= TD_PLANT_COUNT; i++)
        if (strcmp(TD_PLANTS[i-1].saveName, "PlantGloomShroom") == 0) { t = i; break; }
    PbMelee ml; pb_melee(t, &ml);
    printf("GloomShroom type=%d cols=%d rows=%d checkLine=%d dmg=%d ivl=%.2f\n\n",
           t, ml.gridCols, ml.gridRows, ml.checkLine, ml.damage, ml.interval);

    int R = 2, C = 4;
    printf("== 命中矩阵（僵尸放在各格中心, P=植物, .=打不到, X=打到）==\n");
    printf("     ");
    for (int c = 0; c < COLS; c++) printf("c%d ", c);
    printf("\n");
    for (int r = 0; r < ROWS; r++) {
        printf("r%d : ", r);
        for (int c = 0; c < COLS; c++) {
            if (r == R && c == C) { printf(" P "); continue; }
            Z z = {1, r, cell_cx(c), 300};
            printf(" %c ", melee_in_range(&ml, R, C, &z) ? 'X' : '.');
        }
        printf("\n");
    }

    printf("\n== 攻击节奏（同一行 8 只僵尸铺满，每只 300HP）==\n");
    Z zs[128]; int n = 0;
    for (int c = 0; c < COLS; c++) {
        zs[n].used = 1; zs[n].row = R; zs[n].x = cell_cx(c); zs[n].hp = 300; n++;
    }
    float timer = 0, dt = 1.0f/60.0f;
    int splat_left = 0; float splat_t = 0;
    float t_total = 0; int volleys = 0;
    int hits[128]; for (int i=0;i<n;i++) hits[i]=0;
    for (int f = 0; f < 60*20; f++) {   /* 20 秒 */
        t_total += dt;
        if (splat_left > 0) {
            splat_t -= dt;
            if (splat_t <= 0) {
                for (int i = 0; i < n; i++) if (zs[i].used && melee_in_range(&ml,R,C,&zs[i])) { zs[i].hp -= ml.damage; hits[i]++; if (zs[i].hp<=0) zs[i].used=0; }
                splat_left--; splat_t = 0.2f;
            }
        }
        timer += dt;
        if (splat_left <= 0 && timer >= ml.interval) {
            int has = 0;
            for (int i = 0; i < n; i++) if (zs[i].used && melee_in_range(&ml,R,C,&zs[i])) { has=1; break; }
            if (!has) timer = ml.interval;
            else { timer = 0; splat_left = 4; splat_t = 0; volleys++; }
        }
    }
    printf("20s 内开火轮数=%d（理论 %.0f 轮）, 期望总伤=%d\n", volleys, 20.0/ml.interval, volleys*4*ml.damage);
    for (int i = 0; i < n; i++)
        printf("  c%d: 命中 %2d 次  伤害 %3d  hp %.0f\n", i, hits[i], hits[i]*ml.damage, zs[i].hp);
    return 0;
}
