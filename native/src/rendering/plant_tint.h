/* v229：植物「按名染色」与 tint 乘法的唯一判定入口。
 *
 * 原版没有「爆炸坚果」独立素材。反编译里两处给出同一个颜色：
 *   Lawn/Plant.cpp:395            战场本体 mColorOverride = Color(255,64,64)
 *   Lawn/ReanimationLawn.cpp:411  卡面 / 预览图 SetColorizeImages(true)
 *                                 + SetColor(255,64,64)
 * 两者都作用在 REANIM_WALLNUT 上，属于**乘法染色**。所以移植版也必须让
 * 「传送带/选卡卡面」「手持种植虚影」「场上滚动的球」共用一份判定；
 * 只要有一处漏掉，就会看到「卡上是棕坚果、种下去变红坚果」。
 *
 * 放在 rendering/ 是为了让 render.c（plant_cards_original 图集）、
 * plant_card.c（选卡卡面）、battle_render.c（战场球 + 虚影）都能包含，
 * 不引入跨模块链接依赖（沿用 v228 battle_mount_lift.h 的做法）。
 */
#ifndef PLANT_TINT_H
#define PLANT_TINT_H

#include <string.h>
#include <vita2d.h>

/* 返回该植物应叠的乘法 tint；白色 = 不染。 */
static inline unsigned int plant_tint_for(const char *save_name) {
    if (save_name && !strcmp(save_name, "PlantBowlingWallnutShooterBoom"))
        return RGBA8(255, 64, 64, 255);
    return RGBA8(255, 255, 255, 255);
}

/* 把 tint 的 RGB 乘到 color 上，alpha 原样保留。
 *
 * vita2d 的 RGBA8(r,g,b,a) 是小端打包：r 在最低 8 位、a 在最高 8 位。
 * alpha 绝不能跟着乘 —— 卡面飞卡淡出、种植虚影的半透明全靠它；若把
 * 64/255 也乘进去，红坚果会变成 25% 透明，比色差本身更显眼。
 * 其它植物拿到的 tint 是纯白 (255,255,255)，逐通道 r*255/255 == r，
 * 因此本函数对所有非染色植物是恒等变换，零回归。 */
static inline unsigned int plant_tint_mul_rgb(unsigned int color, unsigned int tint) {
    unsigned int r  = (color      ) & 0xFFu;
    unsigned int g  = (color >>  8) & 0xFFu;
    unsigned int b  = (color >> 16) & 0xFFu;
    unsigned int a  = (color >> 24) & 0xFFu;
    unsigned int tr = (tint       ) & 0xFFu;
    unsigned int tg = (tint >>  8) & 0xFFu;
    unsigned int tb = (tint >> 16) & 0xFFu;
    return RGBA8((r * tr + 127u) / 255u,
                 (g * tg + 127u) / 255u,
                 (b * tb + 127u) / 255u, a);
}

#endif /* PLANT_TINT_H */
