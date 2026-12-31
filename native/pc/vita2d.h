/*
 * vita2d.h —— PC 移植用的 vita2d 兼容头（子集）
 *
 * 仅声明本工程实际用到的 vita2d API。游戏代码（render.c / ui.c / scenes /
 * battle_render.c / zombie_sprite.c / png_sprite_cache.c 等）直接 #include
 * <vita2d.h>，编译 PC 版时通过 -I native/pc 让这个文件顶替原 Vita 头。
 *
 * 真正的实现在 vita2d_pc.c，后端是 SDL2 + stb_image(加载PNG) + stb_truetype(字体)。
 */
#ifndef PVZ_PC_VITA2D_H
#define PVZ_PC_VITA2D_H

#include <stdint.h>

/* 与 Vita 版一致的 ABGR 内存布局：byte0=R, byte1=G, byte2=B, byte3=A */
#define RGBA8(r, g, b, a)                                           \
    ((((unsigned int)(a)) << 24) | (((unsigned int)(b)) << 16) |     \
     (((unsigned int)(g)) << 8)  |  ((unsigned int)(r)))

typedef struct vita2d_texture vita2d_texture;
typedef struct vita2d_font    vita2d_font;

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化 / 主循环 */
int    vita2d_init(void);
void   vita2d_fini(void);
void   vita2d_set_clear_color(unsigned int color);
void   vita2d_start_drawing(void);
void   vita2d_clear_screen(void);
void   vita2d_end_drawing(void);
void   vita2d_swap_buffers(void);
void   vita2d_wait_rendering_done(void);

/* 纹理 */
vita2d_texture *vita2d_load_PNG_file(const char *filename);
void            vita2d_free_texture(vita2d_texture *texture);
unsigned int    vita2d_texture_get_width(const vita2d_texture *texture);
unsigned int    vita2d_texture_get_height(const vita2d_texture *texture);
/* v135 运行时降饱和滤镜：与 Vita 版同名同语义（stride 为每行字节数）。 */
unsigned int    vita2d_texture_get_stride(const vita2d_texture *texture);
void           *vita2d_texture_get_datap(const vita2d_texture *texture);

/* 绘制：子区域 + 缩放 */
void vita2d_draw_texture_part_scale(vita2d_texture *texture,
        float x, float y, float tex_x, float tex_y,
        float tex_w, float tex_h, float x_scale, float y_scale);

/* 绘制：子区域 + 缩放 + 染色 */
void vita2d_draw_texture_tint_part_scale(vita2d_texture *texture,
        float x, float y, float tex_x, float tex_y,
        float tex_w, float tex_h, float x_scale, float y_scale,
        unsigned int color);

/* 绘制：子区域 + 缩放 + 染色 + 旋转（绕图像中心 cx,cy） */
void vita2d_draw_texture_part_tint_scale_rotate(vita2d_texture *texture,
        float cx, float cy, float tex_x, float tex_y,
        float tex_w, float tex_h, float x_scale, float y_scale,
        float rad, unsigned int color);

/* 绘制：整张 + 缩放 */
void vita2d_draw_texture_scale(vita2d_texture *texture,
        float x, float y, float x_scale, float y_scale);

/* 矩形 / 实心圆（屏幕坐标，逻辑分辨率 960x544） */
/* v143：与真机 libvita2d 同名同语义的全局混合态。
 * 铲子悬停高亮用「同一张精灵加法混合再画一遍」实现原作 1.5x 亮度。 */
void vita2d_set_blend_mode_add(int enable);
void vita2d_draw_rectangle(float x, float y, float w, float h, unsigned int color);
/* 裁剪矩形（与真机 libvita2d 同名同语义）：把绘制限制在 [x, x+w) × [y, y+h)。
 * 真机由 libvita2d 提供实现；PC 桩若未单独实现则为空操作，仅影响开发预览。 */
void vita2d_set_clip_rectangle(float x, float y, float w, float h);
void vita2d_unset_clip_rectangle(void);
void vita2d_draw_fill_circle(float x, float y, float radius, unsigned int color);

/* 字体（TrueType，方正卡通体 fzkt.ttf） */
vita2d_font *vita2d_load_font_file(const char *filename);
int          vita2d_font_draw_text(vita2d_font *font, int x, int y,
                 unsigned int color, unsigned int size, const char *text);
int          vita2d_font_text_width(vita2d_font *font, unsigned int size, const char *text);

#ifdef __cplusplus
}
#endif

#endif /* PVZ_PC_VITA2D_H */
