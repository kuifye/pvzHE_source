
/* sim_gloom2.c —— 僵尸从右向左穿过忧郁菇的完整时序 */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "plant_behavior.h"

#define SCREEN_W 960
#define GRID_X 260.0f
#define CELL_W 80.0f
#define COLS 9
#define ROWS 5
#define WORLD_SCALE (544.0f/600.0f)
#define LAWN_CENTER_X (GRID_X + COLS*CELL_W*0.5f)
#define CAM_X (LAWN_CENTER_X - (SCREEN_W*0.5f)/WORLD_SCALE)
#define W2SX(wx) (((wx)-CAM_X)*WORLD_SCALE)
#define LAWN_RIGHT_S W2SX(GRID_X + COLS*CELL_W)

static float cell_cx(int col){ return W2SX(GRID_X + col*CELL_W + CELL_W*0.5f); }
static int zombie_col(float x){ return (int)(((x-24.0f)/WORLD_SCALE + CAM_X - GRID_X)/CELL_W); }

static int in_range(const PbMelee *ml,int r,int c,int zr,float zx){
    if (ml->checkLine && zr != r) return 0;
    int zc = zombie_col(zx);
    return (abs(zc-c) <= ml->gridCols) && (abs(zr-r) <= ml->gridRows);
}

static void run(const char *tag, int R,int C,int zrow,float hp0,float spd_world){
    int t=0;
    for (int i=1;i<=TD_PLANT_COUNT;i++) if(!strcmp(TD_PLANTS[i-1].saveName,"PlantGloomShroom")){t=i;break;}
    PbMelee ml; pb_melee(t,&ml);
    float dt=1.0f/60.0f, x=LAWN_RIGHT_S, hp=hp0;
    float timer=0; int sl=0; float st=0;
    int rounds=0, hits=0; float enter_t=-1;
    for (int f=0; f<60*120; f++){
        float tt=f*dt;
        if (sl>0){ st-=dt; if(st<=0){ if(in_range(&ml,R,C,zrow,x)){hp-=ml.damage;hits++;} sl--; st=0.2f; } }
        timer+=dt;
        if (sl<=0 && timer>=ml.interval){
            if(!in_range(&ml,R,C,zrow,x)) timer=ml.interval;
            else { timer=0; sl=4; st=0; rounds++; }
        }
        if (enter_t<0 && in_range(&ml,R,C,zrow,x)) enter_t=tt;
        x -= spd_world*WORLD_SCALE*dt;
        if (x < W2SX(GRID_X)-40) break;
    }
    printf("%-22s row=%d  hp %.0f  轮数=%2d 命中=%2d 伤害=%3d 结果=%s\n",
           tag, zrow, hp0, rounds, hits, hits*ml.damage, hp<=0?"KILLED":"PASSED(剩余hp)");
    if (hp>0) printf("                       >>> 漏了！僵尸走出范围时还剩 %.0f 血\n", hp);
}

int main(void){
    int t=0; for(int i=1;i<=TD_PLANT_COUNT;i++) if(!strcmp(TD_PLANTS[i-1].saveName,"PlantGloomShroom")){t=i;break;}
    PbMelee ml; pb_melee(t,&ml);
    printf("GloomShroom: cols=%d rows=%d dmg=%d ivl=%.2f\n",ml.gridCols,ml.gridRows,ml.damage,ml.interval);
    printf("普通僵尸速度 17 world/s -> %.1f px/s\n\n", 17*WORLD_SCALE);
    /* 忧郁菇放在不同列，僵尸走上下两行 */
    for (int C=0; C<9; C+=2){
        run("下邻行 300HP", 2, C, 3, 300, 17);
        run("上邻行 300HP", 2, C, 1, 300, 17);
    }
    printf("\n-- 铁桶 1300HP --\n");
    for (int C=0; C<9; C+=4){ run("下邻行 1300HP",2,C,3,1300,15); run("上邻行 1300HP",2,C,1,1300,15); }
    return 0;
}
