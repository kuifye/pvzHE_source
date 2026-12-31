/* 撑杆跳 / 跳跳僵尸「高植物」判据探针（host）
 *
 * 用途：pb_is_tall() 改成查数据表后，直接把主表 179 株全过一遍，
 *       输出每株的高度与判定结果，供
 *       tools/pvztool/tests/test_tall_jump_v101.py 断言。
 *
 * 为什么要有这个：静态断言只能检查「代码长什么样」，查不出
 * 「PlantTallnut 到底被判成什么」。这个探针跑的是真函数、真数据表。
 *
 * 编译（在 tools/host_probe 下，无需 vitasdk）。本机没有 gcc，用 MSVC：
 *
 *   SRC=../../native/src
 *   INC=$(for d in $(find $SRC -type d); do printf -- "-I%s " "$d"; done)
 *   cl /nologo /utf-8 /std:c11 -I stub $INC -Dinp=pvz_inp_sym \
 *      -D_CRT_SECURE_NO_WARNINGS \
 *      tall_jump_probe.c $SRC/gameplay/plant_behavior.c \
 *      /Fe:build/tall_jump_probe.exe /Fo:build/
 *
 * 输出末两行是断言锚点：
 *   TALL_IN_TABLE = 7     主表 179 株里被判为高植物的株数
 *   TD_PLANT_COUNT = 179
 */
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"
#include "orig/td_plant_height.h"

/* plant_behavior.c 直接引用了这两个全局（battle_geometry.h 的宏基址），
 * 真机上由 battle 层定义，探针里补一份。 */
float CELL_W = 80.0f, CELL_H = 98.0f;

int main(void) {
    int tall = 0;
    printf("%-30s %-8s %-6s %-6s\n", "saveName", "cn", "height", "tall");
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        const TowerDefensePlantRow *p = &TD_PLANTS[i - 1];
        int h = td_plant_height(p->saveName);
        int t = pb_is_tall(i);
        if (t) tall++;
        /* 只打高度非默认 或 被判为高植物的，避免 179 行噪音 */
        if (h == TD_HEIGHT_NORMAL && !t) continue;
        printf("%-30s %-8s %-6d %-6d\n", p->saveName, p->cnName, h, t);
    }
    printf("TALL_IN_TABLE = %d\n", tall);
    printf("TD_PLANT_COUNT = %d\n", TD_PLANT_COUNT);
    return 0;
}
