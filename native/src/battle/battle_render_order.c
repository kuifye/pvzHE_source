#include "battle_render_order.h"

/* 同格多植物的绘制层次：底 -> 顶。
 *
 * 初衷（v70）：一个格子里最多能叠 6 株（槽位互不冲突时可共存），
 * 叠加时谁压谁必须固定，否则同一局里会出现「花盆盖住植物」
 * 「悬浮豆沉到花盆后面」这类穿帮。
 *
 * 层次依据实际观感而非槽位号：
 *   莲叶      —— 水里的底座，最先铺
 *   花盆/猫砂盆 —— 陆上底座，植物种在它里面
 *   水生植物   —— 长在莲叶上
 *   普通植物   —— 主体
 *   南瓜壳     —— 套在植物外面，前壳要压在植物身上
 *   悬浮类     —— 咖啡豆/咖啡伞挂在格子中上部，盖住底下的一切
 *
 * battle_actions 的铲子判定用它的逆序（从上往下挖第一株），
 * 两处共用这一张表，别再各写一份。
 *
 * v315 例外（唯一一处）：盛水陶盆里坐着莲叶时，这一格必须「先盆、后莲叶」。
 * 盆高 73 世界单位、水面约 43，莲叶按 v297 浮到水面之后仍会被后画的盆身
 * 整块盖住；铲子按逆序也会先撞上盆，挖完在陆地上留一片莲叶。
 * 判定统一走 plant_behavior.h::pb_pot_under_pad()，由
 * battle_render.c::draw_plants() 与 battle_actions.c::shovel_plant_at()
 * 各自交换这两层 —— 除了这一对，表里其余顺序一律不动。 */
const int BAT_PLANT_DRAW_LAYER[TD_SLOT_COUNT] = {
	TD_SLOT_LILYPAD,   /* 0 最底：莲叶 */
	TD_SLOT_POT,       /* 1 花盆 / 猫砂盆 */
	TD_SLOT_WATER,     /* 2 水生植物 */
	TD_SLOT_GROUND,    /* 3 普通植物 */
	TD_SLOT_SURROUND,  /* 4 南瓜壳等保护类 */
	TD_SLOT_AIR,       /* 5 悬浮 / 漂浮类 */
	TD_SLOT_RELIFE,    /* 6 最顶：生命重塑者（叠在任何植物之上） */
};

int battle_zombie_draw_order(const Zombie zombies[ZOMBIE_COUNT], int row_count, int out[ZOMBIE_COUNT]) {
    int first[ZOMBIE_COUNT],last[ZOMBIE_COUNT],next[ZOMBIE_COUNT],count=0;
    if(row_count<0) row_count=0;
    if(row_count>ZOMBIE_COUNT) row_count=ZOMBIE_COUNT;
    for (int row=0;row<row_count;++row) first[row]=last[row]=-1;
    for (int i=0;i<ZOMBIE_COUNT;++i) {
        int row=zombies[i].row;
        if (!zombies[i].used || row<0 || row>=row_count) continue;
        next[i]=-1;
        if(last[row]>=0) next[last[row]]=i;
        else first[row]=i;
        last[row]=i;
    }
    for (int row=0;row<row_count;++row)
        for (int i=first[row];i>=0;i=next[i]) out[count++]=i;
    return count;
}
