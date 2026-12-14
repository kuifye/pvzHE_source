#ifndef BATTLE_PROJECTILE_WALL_H
#define BATTLE_PROJECTILE_WALL_H
#include <math.h>
#include "battle_geometry.h"
/* Earliest entry into the platform interior. A projectile born inside may
 * leave; edge tangents do not hit. Coordinates are all in screen space. */
static inline int battle_segment_rect_entry(float x0,float y0,float x1,float y1,
        float left,float top,float right,float bottom,float *at) {
    if(right<=left || bottom<=top) return 0;
    if(x0>left && x0<right && y0>top && y0<bottom) return 0;
    float enter=-INFINITY,leave=INFINITY;
    float pos[2]={x0,y0},delta[2]={x1-x0,y1-y0};
    float lo[2]={left,top},hi[2]={right,bottom};
    for(int a=0;a<2;++a){
        if(fabsf(delta[a])<1e-7f){
            if(pos[a]<=lo[a] || pos[a]>=hi[a]) return 0;
        }else{
            float t0=(lo[a]-pos[a])/delta[a],t1=(hi[a]-pos[a])/delta[a];
            if(t0>t1){float tmp=t0;t0=t1;t1=tmp;}
            enter=fmaxf(enter,t0);leave=fminf(leave,t1);
        }
    }
    if(enter<0.0f || enter>1.0f || leave<=enter) return 0;
    *at=enter;return 1;
}
/* Planar projectiles keep their altitude as their lawn position changes.
 * Unproject the lane coordinate before testing the raised platform footprint. */
static inline int battle_projectile_ground_hit(const Game *map, Bullet *b,
                                                float old_x, float old_y) {
    if (!map) return 0;
    if (projectile_hit_roof(map->is_roof ? map : NULL, b)) return 1;
    if (!terrain_is_dave_highland()) return 0;
    /* v316：仙人掌族置 terrain_lock 直穿台阶。这个位过去是死的 —— 它们其实靠
     * 出膛抬 63/77 屏幕像素把 fly_z 顶过旧门槛才「穿」过去；墙顶统一到 100
     * 之后必须真在这里放行。屋顶判定在本句之前，不受影响。 */
    if (b->terrain_lock) return 0;

    const float left = W2SX(DAVE_HIGHLAND_X0);
    const float right = W2SX(DAVE_HIGHLAND_X0 + DAVE_HIGHLAND_COLS * DAVE_HIGHLAND_COL_W);
    if (fmaxf(old_x, b->x) < left || fminf(old_x, b->x) > right) return 0;
    /* Use the lower edge of a normal 28-unit projectile. The enemy contact
     * radius can be much larger than the projectile, so cap it for terrain. */
    const float body_radius = fmaxf(0.0f, fminf(b->hit_radius / WORLD_SCALE, 14.0f));
    const float row_offset = S(b->fly_z + 6.0f - 0.5f * CELL_H);
    const float from_y = old_y + row_offset;
    const float to_y = b->y + row_offset;
    /* One continuous deck in lawn coordinates. Different projected row
     * heights are NOT interior walls. Only intersect the exterior; an exit
     * or an internal step is free, but a later re-entry is tested afresh. */
    const float top = W2SY(GRID_Y);
    const float bottom = W2SY(GRID_Y + DAVE_HIGHLAND_ROWS * CELL_H);
    float first;
    if (!battle_segment_rect_entry(old_x, from_y, b->x, to_y,
                                   left, top, right, bottom, &first)) return 0;
    float y = from_y + first * (to_y - from_y);
    int row = (int)((y - top) / S(CELL_H));
    if (row < 0) row = 0;
    if (row >= DAVE_HIGHLAND_ROWS) row = DAVE_HIGHLAND_ROWS - 1;
    /* v361（2026-12-14）：墙顶必须是与投影无关的常量 100，不能用逐行投影
     * 高度 terrain_hl_dy(row)=43/35.45/27.9。后者让同一道挡墙沿纵深倾斜 15
     * world，花盆+24 弹 eff=51.77 三行全穿；裸豌豆在 row2 只差 0.131 world
     * 取决于浮点末位。常量墙顶的定义与依据见 battle_geometry.h 的
     * terrain_hl_wall_dy()。连续台面矩形本身保留，行间假墙已由它消除。 */
    if (b->fly_z - body_radius >= -terrain_hl_wall_dy(row)) return 0;
    b->x = old_x + (b->x - old_x) * first;
    b->y = old_y + (b->y - old_y) * first;
    b->used = 0;
    return 1;
}
#endif
