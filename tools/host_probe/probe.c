/* probe.c —— 在 PC 上把 plant_behavior.c 编出来跑，直接看行为参数
 *
 * 用法（在 tools/host_probe 下）：
 *   sh build.sh
 *   ./probe                 列出所有有近战/范围攻击的植物
 *   ./probe PlantGloomShroom 打印单株的全部行为参数（含行偏移）
 */
#include <stdio.h>
#include <string.h>
#include "plant_behavior.h"

static void dump_one(int i) {
    const TowerDefensePlantRow *p = &TD_PLANTS[i-1];
    PbMelee ml; PbShot sh; PbExplode ex;
    int has_melee = pb_melee(i, &ml);
    int has_shot  = pb_shot(i, &sh);
    int has_exp   = pb_explode(i, &ex);

    printf("%-28s %-12s flags=%08x slot=%d traj=%d fireIvl=%.2f proj=%d\n",
           p->saveName, p->cnName, (unsigned)p->flags, pb_slot_of(i),
           pb_trajectory(i), p->fireInterval, p->projectile);
    if (has_melee)
        printf("    melee   interval=%.2f dmg=%d grid=%dx%d checkLine=%d smash=%d splat=%d\n",
               ml.interval, ml.damage, ml.gridCols, ml.gridRows, ml.checkLine,
               ml.smash, pb_is_splat(i));
    if (has_shot && pb_is_shooter(i))
        printf("    shot    speed=%.0f track=%d lob=%d radius=%d lanes=%d per_lane=%d\n",
               sh.speed, sh.track, sh.lob, sh.hitRadius,
               pb_shot_lane_count(i), pb_shot_per_lane(i));
    if (has_exp)
        printf("    explode method=%d range=%.2fx%.2f hurt=%.0f\n",
               ex.method, ex.rangeX, ex.rangeY, ex.hurt);
    if (has_shot || pb_shot_lane_count(i) > 1) {
        int sc = p->shotCount;
        for (int k = 0; k < sc && k < 5; k++)
            printf("        lane[%d] offset=%d\n", k, pb_shot_row_offset(i, k, 2));
    }
}

int main(int argc, char **argv) {
    if (argc > 1) {
        for (int i = 1; i <= TD_PLANT_COUNT; i++)
            if (strcmp(TD_PLANTS[i-1].saveName, argv[1]) == 0) { dump_one(i); return 0; }
        printf("%s NOT FOUND\n", argv[1]);
        return 1;
    }
    int n = 0;
    printf("%-28s %-12s %-6s %-5s %-8s %s\n", "saveName", "中文名", "间隔", "伤害", "格范围", "标记");
    for (int i = 1; i <= TD_PLANT_COUNT; i++) {
        PbMelee ml;
        if (!pb_melee(i, &ml)) continue;
        n++;
        printf("%-28s %-12s %-6.1f %-5d %-8s %s%s%s%s\n",
               TD_PLANTS[i-1].saveName, TD_PLANTS[i-1].cnName, ml.interval, ml.damage,
               (ml.gridCols || ml.gridRows) ? "grid" : "px",
               ml.smash ? "smash " : "", ml.checkLine ? "line " : "",
               pb_is_splat(i) ? "splat " : "",
               (TD_PLANTS[i-1].flags & 0x8000) ? "MINE" : "");
    }
    printf("total melee = %d\n", n);
    return 0;
}
