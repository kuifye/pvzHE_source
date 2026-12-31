#ifndef HOST_VITA2D_H
#define HOST_VITA2D_H
#include <stdint.h>
typedef struct {int id;} vita2d_texture;
#define RGBA8(r,g,b,a) (((uint32_t)(r)&255u)|(((uint32_t)(g)&255u)<<8)|(((uint32_t)(b)&255u)<<16)|(((uint32_t)(a)&255u)<<24))
void vita2d_draw_rectangle(float,float,float,float,unsigned int);
/* v143：与真机 libvita2d 同名同语义的全局混合态。
 * 铲子悬停高亮用「同一张精灵加法混合再画一遍」实现原作 1.5x 亮度。 */
void vita2d_set_blend_mode_add(int enable);
void vita2d_draw_fill_circle(float,float,float,unsigned int);
void vita2d_draw_texture_scale(const vita2d_texture*,float,float,float,float);
void vita2d_draw_texture_part_scale(const vita2d_texture*,float,float,float,float,float,float,float,float);
#endif
