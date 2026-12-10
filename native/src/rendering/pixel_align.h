/* 屏幕像素对齐 —— 消除「全场贴图发虚」的最后一环。
 *
 * vita2d 的 *_draw_texture_* 走 GPU 双线性采样。只要目标矩形的左上角落在
 * 半像素上，即使 scale == 1.0，每个源像素也会被四个屏幕像素加权平均，
 * 整张图看起来就是蒙了一层雾。战斗里的 cx / cell_bottom / S() 全是浮点，
 * 以前从不做对齐，于是 120 株植物和 199 种僵尸**全部**落在半像素上。
 *
 * v80 起烘焙页按「源画布 x WORLD_SCALE」输出（见 bake_plant_*.py 的
 * --target-scale），运行时 scale 恰好 1.0；配合这里把左上角 snap 到整数，
 * 就是真正的 1 美术像素 -> 1 屏幕像素，没有任何插值。
 *
 * 只对**左上角**取整，不改宽高、不改 scale：取整尺寸会让相邻帧之间出现
 * ±1px 的呼吸感，取整位置最多让整只角色偏移半像素，肉眼不可见。
 * 镜像绘制（负 x scale）时 x 是右边界，只要宽是整数像素，左边界同样对齐。
 */
#ifndef PIXEL_ALIGN_H
#define PIXEL_ALIGN_H
#include <math.h>

/* round-half-up。坐标恒为正（屏幕空间），不需要处理负数分支。 */
static inline float px_snap(float v) { return floorf(v + 0.5f); }

#endif /* PIXEL_ALIGN_H */
