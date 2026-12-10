#ifndef ZOMBIE_IMP_FLIGHT_H
#define ZOMBIE_IMP_FLIGHT_H
/* Single source for Giant / Imppult flight parameters. The giant's target
 * columns are absolute map columns, not relative to its current position. */
#define GARG_IMP_LAND_MIN   3.0f   /* 1-indexed 绝对地图列，含端点 */
#define GARG_IMP_LAND_MAX   5.0f
#define GARG_IMP_START_Z  200.0f   /* 出手高度（世界单位，约等于巨人抬手肩线） */
#define GARG_IMP_ARC_Z     70.0f   /* 抛物线额外抬升，让轨迹看得出来是「抛」 */
#define GARG_IMP_ARC_SEC   0.55f   /* 飞行基础时长（GetFallTime 的量级）*/
#define GARG_IMP_SEC_CELL  0.12f   /* 每多一格加长，保证远近落点水平速度一致 */

#endif
