#ifndef VITA2D_STUB_H
#define VITA2D_STUB_H
#include <stdint.h>
typedef struct vita2d_texture vita2d_texture;
typedef struct vita2d_font vita2d_font;
/* v143：与真机 libvita2d 同名同语义的全局混合态。
 * 铲子悬停高亮用「同一张精灵加法混合再画一遍」实现原作 1.5x 亮度。 */
void vita2d_set_blend_mode_add(int enable);
#endif
