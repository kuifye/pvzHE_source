/* v228：底座挂载抬高量的唯一判定入口。
 *
 * 原作 SlotComponent.cs:258 把「父植物逻辑 Y - Marker2D 逻辑 Y」写进
 * occupant 的 groundHeight，渲染层按该高度抬高站在底座上的植物；移植版
 * 没有 Godot 节点树，改成按底座类型查表（pb_slot_mount_lift，当前所有
 * 底座统一 24 世界单位）。
 *
 * 以前这段判定只内联在 battle_render.c::plant_visual_pose() 里，负责把
 * 立绘底边上移；而 battle_plants.c 的所有出膛 y 都直接从 cell_shot_y()
 * 起算，完全没读这一项 —— 于是植物站在花盆/莲叶上时，子弹仍从地面高度
 * 冒出来，看起来像从脚下发射。v228 把判定抽到这里，绘制侧与发射侧共用，
 * 两边不可能再漂移（沿用 v140「预览与战场共用锚点」的纪律）。
 */
#ifndef BATTLE_MOUNT_LIFT_H
#define BATTLE_MOUNT_LIFT_H

#include "battle_internal.h"   /* Game / Plant / TD_SLOT_* / ROWS / COLS */
#include "plant_behavior.h"    /* pb_slot_mount_lift() */

/* 返回该格植物应「向上」平移的世界单位（+ 向上，0 = 不用抬）。
 * slot 是被绘制/被发射的那株自己的槽位，不是底座的槽位。
 *
 * v297：v288 允许「盛水陶盆(POT) + 莲叶(LILYPAD)」同格共存之后，原来
 * 「底座槽一律不抬」的短路把莲叶钉在格底，又被后画的陶盆整个盖住，
 * 看起来像不渲染。现在莲叶在盆比自己深时跟着盆里的水面浮起。
 *   - 底座自身（LILYPAD / POT 槽）不抬，否则花盆会自己浮起来；
 *     唯一例外是莲叶坐在盛水陶盆里（盆 40 > 莲叶 24，见 plant_behavior.c）。
 *   - 站在底座上的植物取同格两个底座抬升量的较大值，绘制侧与发射侧
 *     共用，立绘和子弹不会漂移；
 *   - 漂浮类(AIR) 的 pb_floating_offset 是另一份独立偏移，由调用方叠加，
 *     这里不重复计算；
 *   - 主位(GROUND)/水生(WATER)/南瓜壳(SURROUND)/漂浮(AIR) 都跟着底座抬。
 */
static inline float plant_mount_lift_at(const Game *world, int r, int c, int slot) {
    /* 用数组定长做越界保护，不用运行时的 ROWS/COLS：开局前 g.rows 可能
     * 还是 0，会把合法的绘制/预览格误判成越界。 */
    if (!world || r < 0 || r >= GRID_MAX_ROWS || c < 0 || c >= GRID_MAX_COLS)
        return 0.0f;
    const Plant *lily = &world->plants[r][c][TD_SLOT_LILYPAD];
    const Plant *pot  = &world->plants[r][c][TD_SLOT_POT];
    float lily_lift = lily->used ? pb_slot_mount_lift(lily->type) : 0.0f;
    float pot_lift  = pot->used  ? pb_slot_mount_lift(pot->type)  : 0.0f;
    if (slot == TD_SLOT_POT) return 0.0f;
    /* 莲叶自己不浮（普通水面仍贴格底），只有坐在更深的盛水陶盆里才抬。 */
    if (slot == TD_SLOT_LILYPAD)
        return (pot_lift > lily_lift) ? pot_lift : 0.0f;
    float lift = lily_lift > pot_lift ? lily_lift : pot_lift;
    return (lift > 0.0f) ? lift : 0.0f;
}

/* 发射侧专用：开火的永远是站在底座上的 occupant，不会是底座自己，
 * 故 slot 固定传 GROUND（LILYPAD/POT 的底座特例不会命中；v297 起
 * GROUND 取同格两个底座抬升量的较大值，与立绘仍然同源）。
 * 返回值可直接乘 S() 加到屏幕 y 上（做减法 = 上移）。 */
static inline float plant_fire_lift_at(const Game *world, int r, int c) {
    return plant_mount_lift_at(world, r, c, TD_SLOT_GROUND);
}

#endif /* BATTLE_MOUNT_LIFT_H */
