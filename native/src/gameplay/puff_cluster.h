/* ==================== v246：小喷菇丛（三个小喷菇挤一格）====================
 *
 * 用户 2026-11-12 口径：
 *   「名字叫小喷菇丛，攻击距离 1.5，一次攻击三颗小喷菇子弹。使用待机动画和
 *     攻击动画为，三个小喷菇挤在一个格子里，分布结构：左下、右下，和稍微
 *     上面一点。用现成的小喷菇素材就可以了。价格 15，60 秒后退化成一个
 *     普通的小喷菇。立绘可以用三个小喷菇 + 一个默认卡图叠出来。」
 *
 * 实现约定：
 *  - 不新增任何烘焙素材：本体动画、卡面小图都**别名复用** PlantPuffShroom。
 *    animation/*_catalog.h、plant_card_art.h、plant_anchor_catalog.h、
 *    plant_muzzle_catalog.h 都是生成表（头注「自动生成」），一个字不动。
 *  - 一格三株靠绘制期循环 3 次实现（plant_sprite.c 的精灵入口接管），
 *    战场本体 / 种植虚影 / 图鉴 / 预览自动同时生效，不需要各自改一遍。
 *  - 退化 = 计时到点后把 p->type 换成 PlantPuffShroom 并重置时间线，
 *    与 v92 模仿者变身同一套路；计时复用空闲的 p->grow_timer
 *    （TD_PLANT_GROW[] 里没有本植物，grow_timer 永远不会被别处累加），
 *    因此**不给 Plant 结构加字段**，battle_checkpoint 的 Game 内存镜像不变。
 *  - 攻击距离 1.5 走 gameplay/plant_behavior.c::pb_shot_range() 的手写
 *    fireLength 表（单位：格）；三颗子弹靠 td_plant.h 的 fireNum=3 连发。
 *
 * 回退：删掉 PUFF_CLUSTER_PLANT 在 td_plant.h 的那一行 + 各文件的
 *       puff_cluster_* 分支即可，其余植物逐像素不受影响。
 */
#ifndef PUFF_CLUSTER_H
#define PUFF_CLUSTER_H

#include <string.h>

#define PUFF_CLUSTER_PLANT  "PlantPuffShroomCluster"  /* 新植物 saveName */
#define PUFF_CLUSTER_BASE   "PlantPuffShroom"         /* 复用素材 / 退化目标 */
#define PUFF_CLUSTER_SEC    60.0f                     /* 60 秒后退化 */
#define PUFF_CLUSTER_RANGE  1.5f                      /* fireLength，格 */
#define PUFF_CLUSTER_N      3                         /* 一格的株数 */
#define PUFF_CLUSTER_SHOTS  PUFF_CLUSTER_N            /* 一轮 3 颗 Puff，一株一颗 */

static inline int puff_cluster_is(const char *name) {
    return name && !strcmp(name, PUFF_CLUSTER_PLANT);
}

/* 品字布局，dx / dy / 缩放都相对本体 height（世界像素）。
 * dy < 0 = 脚底上移（屏幕上更高）。顺序刻意「先上排、后下排左右」：
 * 上排那株画在后面，下排两株盖住它一点点，才有挤在一格的层次感。
 * PH 是待机动画的相位偏移，避免三株完全同步摆动像复制粘贴。 */
static const float PUFF_CLUSTER_DX[3] = {  0.00f, -0.28f,  0.28f };
static const float PUFF_CLUSTER_DY[3] = { -0.26f,  0.02f,  0.02f };
static const float PUFF_CLUSTER_SC[3] = {  0.80f,  0.78f,  0.78f };
static const float PUFF_CLUSTER_PH[3] = {  0.00f,  0.37f,  0.73f };

/* v251：整丛等比缩小系数（用户 2026-11-13：「现在这个植物太大了」）。
 * DX / DY / SC 三个量都乘它，等于以 (cx, bottom) 为锚点把整丛缩到 80%：
 * 只改 SC 会让三株之间的间距按原尺寸不变而显得散开，必须一起乘。 */
#define PUFF_CLUSTER_SHRINK 0.80f
/* v253：尺寸的**基准**现在来自 plant_world_size_catalog.h 里的 PlantPuffShroom
 * （canvas_h 41 / pad 2 / dx -0.5），由 plant_sprite.c::plant_visual_size()
 * 做别名；在此之前本植物查不到条目、退回 70 世界单位缺省值，被放大 1.71 倍
 * 顶满并溢出格子。所以下面的 SHRINK 是「在正确基准上再缩 20%」，而不是
 * 用来抵消缺省值的补偿系数 —— 想让整丛再大/小，改这一个宏即可，
 * 1.0 ≈ 一格宽度的 74%，0.8 ≈ 59%。 */

/* v252：三株「轮流」开火的时间口径（用户 2026-11-13：「这个小喷菇丛缺少
 * 攻击动画，就是三个小喷菇轮流攻击」）。
 *
 * 战斗侧每株植物只有一份 p->visual_action，三株共享同一条开火时间轴，
 * 所以错峰只能在绘制期做：把开火动作总时长按 PUFF_CLUSTER_TURNS 均分成
 * N 个窗口，第 i 株只在第 i 个窗口里播自己的 Fire 剪辑，并把整条剪辑压进
 * 这个窗口（帧号照样从首帧走满到末帧），窗口外画待机。
 *
 * 不能改成「三株各播一整条完整速度的 Fire、依次延迟启动」：Fire 剪辑时长
 * 恰好等于开火动作总时长（都是 frames/fps），任何延迟都会让后两株被动作
 * 结束截断在喷环中途 —— 环闪一下就凭空消失，比不同步更难看。 */
#define PUFF_CLUSTER_TURNS  PUFF_CLUSTER_N

/* 卡面（v250）：用户提供的整张立绘——三株小喷菇 + 天空草地底，142x142。
 * 注意 `draw_original_plant_card_rect()` / `plant_card_draw_name()` 的语义是
 * **只画艺术窗内容**，卡框由调用方自己画；所以这里只填艺术窗，不再自己叠
 * PacketNormal（v246 那样叠会出「卡中卡」）。 */
#define PUFF_CARD_ART_PATH "app0:assets/game/pick/puff_cluster_card.png"

#endif /* PUFF_CLUSTER_H */
