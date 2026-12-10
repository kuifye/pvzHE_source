#ifndef PVZ_PC_VITA2D_H
#define PVZ_PC_VITA2D_H

#include <stddef.h>

/* Opaque handles (implementation in vita2d_pc.c). */
typedef struct vita2d_texture vita2d_texture;
typedef struct vita2d_font    vita2d_font;

/* Pack r,g,b,a (each 0..255) into a 32-bit color (matches vita2d convention). */
#define RGBA8(r, g, b, a) ((unsigned int)( \
    (unsigned int)(unsigned char)(r) | \
    ((unsigned int)(unsigned char)(g) << 8) | \
    ((unsigned int)(unsigned char)(b) << 16) | \
    ((unsigned int)(unsigned char)(a) << 24)))

/* Textured vertex (matches the real libvita2d struct: position + UV, no color;
 * tint is passed separately to the draw call). */
typedef struct vita2d_texture_vertex {
    float x;
    float y;
    float z;
    float u;
    float v;
} vita2d_texture_vertex;

/* SceGxmPrimitiveType subset used by the game. The numeric value only needs to
 * be self-consistent within this shim (SDL2 always draws a full quad). */
typedef int SceGxmPrimitiveType;
#define SCE_GXM_PRIMITIVE_TRIANGLE_STRIP 0
#define SCE_GXM_PRIMITIVE_TRIANGLES 1

/* Texture filter modes. Real values come from psp2/gxm.h; only equality
 * with SCE_GXM_TEXTURE_FILTER_LINEAR matters inside this shim. */
#ifndef SCE_GXM_TEXTURE_FILTER_POINT
#define SCE_GXM_TEXTURE_FILTER_POINT  0
#endif
#ifndef SCE_GXM_TEXTURE_FILTER_LINEAR
#define SCE_GXM_TEXTURE_FILTER_LINEAR 1
#endif

/* Pixel format token. The shim keeps every texture as RGBA8888, so the
 * value is only an opaque tag that vita2d_texture_get_format() echoes
 * back (scene_shop.c clones a texture with the source format). */
#ifndef SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR
#define SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR 0
#endif
typedef int SceGxmTextureFormat;

void  vita2d_init(void);
void  vita2d_set_clear_color(unsigned int color);
void  vita2d_start_drawing(void);
void  vita2d_clear_screen(void);
void  vita2d_end_drawing(void);
void  vita2d_swap_buffers(void);
void  vita2d_wait_rendering_done(void);
void  vita2d_fini(void);

vita2d_texture *vita2d_load_PNG_file(const char *filename);
vita2d_texture *vita2d_load_PNG_buffer(const void *buffer);
/* v276：按需切换采样方式。SDL2 没有逐纹理过滤 API，实现在创建纹理时
 * 通过 SDL_HINT_RENDER_SCALE_QUALITY 决定，所以本函数会重建内部纹理。 */
void  vita2d_texture_set_filters(vita2d_texture *texture,
            unsigned int min_filter, unsigned int mag_filter);
/* v276：v260 商店灰卡缓存用「按源格式建空纹理 + 原始字节拷贝」。 */
vita2d_texture *vita2d_create_empty_texture_format(unsigned int w, unsigned int h,
            SceGxmTextureFormat format);
SceGxmTextureFormat vita2d_texture_get_format(const vita2d_texture *texture);
vita2d_font    *vita2d_load_font_file(const char *filename);
int   vita2d_texture_get_width(const vita2d_texture *texture);
int   vita2d_texture_get_height(const vita2d_texture *texture);
/* Raw pixel access. Real libvita2d hands back a pointer into texture memory
 * (writable, takes effect immediately); the PC shim keeps the decoded RGBA
 * buffer and re-uploads it to the SDL texture on the next draw call. */
void *vita2d_texture_get_datap(const vita2d_texture *texture);
unsigned int vita2d_texture_get_stride(const vita2d_texture *texture);
void  vita2d_free_texture(vita2d_texture *texture);

void  vita2d_draw_texture(const vita2d_texture *texture, float x, float y);
void  vita2d_draw_texture_scale(const vita2d_texture *texture, float x, float y, float x_scale, float y_scale);
/* 真机 libvita2d 的整图 scale+rotate+hotspot：以纹理内 (center_x, center_y) 像素为
 * 旋转锚点，把该锚点放到屏幕 (x, y)，并以锚点为旋转中心按 rad(弧度) 旋转整图。
 * PC shim 之前缺失此声明，battle_render.c / main.c 调用时触发隐式声明硬错误。 */
void  vita2d_draw_texture_scale_rotate_hotspot(const vita2d_texture *texture, float x, float y,
            float x_scale, float y_scale, float rad, float center_x, float center_y);
/* v229：并行实例在 scene_menu.c 用到了 Vita 原生的整图 tint+scale，
 * PC shim 之前只有 *_tint_part_scale，补一个整图版本（实现见 vita2d_pc.c）。 */
void  vita2d_draw_texture_tint_scale(const vita2d_texture *texture, float x, float y,
            float x_scale, float y_scale, unsigned int color);
void  vita2d_draw_texture_part(const vita2d_texture *texture, float x, float y,
        float tx, float ty, float tw, float th);
void  vita2d_draw_texture_part_scale(const vita2d_texture *texture, float x, float y,
            float tex_x, float tex_y, float tex_w, float tex_h, float x_scale, float y_scale);
void  vita2d_draw_texture_tint_part_scale(const vita2d_texture *texture, float x, float y,
            float tex_x, float tex_y, float tex_w, float tex_h, float x_scale, float y_scale, unsigned int color);
void  vita2d_draw_texture_part_tint_scale_rotate(const vita2d_texture *texture, float x, float y,
            float tex_x, float tex_y, float tex_w, float tex_h, float x_scale, float y_scale, float rad, unsigned int color);
void  vita2d_draw_rectangle(float x, float y, float w, float h, unsigned int color);
void  vita2d_draw_fill_circle(float cx, float cy, float radius, unsigned int color);
/* v245：真机 libvita2d 有、PC shim 之前缺失。禅境金浇水壶的水波圈
 * （scene_zen.c::zen_draw，64 段折线拼圆）在用。 */
void  vita2d_draw_line(float x0, float y0, float x1, float y1, unsigned int color);

/* v143：与真机 libvita2d 同名同语义的全局混合态。
 * 铲子悬停高亮用「同一张精灵加法混合再画一遍」实现原作 1.5x 亮度。 */
void vita2d_set_blend_mode_add(int enable);

/* Clipping (matches real libvita2d semantics: global state). */
void  vita2d_enable_clipping(void);
void  vita2d_disable_clipping(void);
int   vita2d_get_clipping_enabled(void);
void  vita2d_set_clip_rectangle(int left, int top, int right, int bottom);
void  vita2d_unset_clip_rectangle(void);
void  vita2d_get_clip_rectangle(int *left, int *top, int *right, int *bottom);

/* Temporary per-frame vertex pool (real vita2d resets it each frame; our shim
 * can just malloc since it's not GPU memory). */
void *vita2d_pool_memalign(unsigned int size, unsigned int alignment);

/* Draw a textured triangle strip / fan from a vertex array. The game only uses
 * this for an axis-aligned textured quad (mirrored UV), which we render as a
 * single SDL_RenderCopyEx with optional horizontal flip. */
void  vita2d_draw_array_textured(vita2d_texture *texture, SceGxmPrimitiveType type,
            const vita2d_texture_vertex *vertices, size_t count, unsigned int tint);

int   vita2d_font_draw_text(vita2d_font *font, int x, int y, unsigned int color, float scale, const char *text);
int   vita2d_font_text_width(vita2d_font *font, float scale, const char *text);
void  vita2d_free_font(vita2d_font *font);

#endif /* PVZ_PC_VITA2D_H */
