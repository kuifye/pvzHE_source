/* vita2d -> SDL2 compatibility shim for the PvZ Hybrid PC port.
 * Implements the bounded subset of the vita2d API that the game actually uses,
 * backed by SDL2 (window/renderer) + stb_image (PNG decode) + stb_truetype
 * (font rendering). No Vita/SDL2-specific game code is touched. */

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#include "stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include "vita2d.h"
#include "pc_path.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* px/stride keep the decoded RGBA pixels so vita2d_texture_get_datap() can
 * hand out a writable buffer (real vita2d maps texture memory directly).
 * dirty marks px as modified; the next draw re-uploads it. */
struct vita2d_texture { SDL_Texture *tex; int w, h; unsigned char *px; int stride; int dirty; int linear; };
struct vita2d_font    { stbtt_fontinfo info; unsigned char *ttf; };

static SDL_Window   *g_win = NULL;
static SDL_Renderer *g_ren = NULL;
static unsigned int  g_clear = 0x0010080C; /* RGBA8(12,16,10,255) */
static int           g_tex_count = 0;
static int           g_blend_add = 0;   /* v143 铲子高亮的加法混合态 */

static void split_color(unsigned int c, Uint8 *r, Uint8 *g, Uint8 *b, Uint8 *a) {
    *r = (Uint8)(c & 0xff);
    *g = (Uint8)((c >> 8) & 0xff);
    *b = (Uint8)((c >> 16) & 0xff);
    *a = (Uint8)((c >> 24) & 0xff);
}

void pc_window_size(int *w, int *h) {
    if (g_win) SDL_GetWindowSize(g_win, w, h);
    else { *w = 960; *h = 544; }
}

/* ---------------- lifecycle ---------------- */
void vita2d_init(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "[vita2d] SDL_Init failed: %s\n", SDL_GetError());
        exit(1);
    }
    atexit(SDL_Quit);

    int scale = 1;
    const char *sc = getenv("PVZ_SCALE");
    if (sc) { int s = atoi(sc); if (s >= 1 && s <= 4) scale = s; }
    int W = 1280 * scale, H = 720 * scale;

    g_win = SDL_CreateWindow("PVZH - Animation Page Diagnostics",
                             SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, 0);
    if (!g_win) { fprintf(stderr, "[vita2d] SDL_CreateWindow: %s\n", SDL_GetError()); exit(1); }

    g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_ren) g_ren = SDL_CreateRenderer(g_win, -1, 0);
    if (!g_ren) { fprintf(stderr, "[vita2d] SDL_CreateRenderer: %s\n", SDL_GetError()); exit(1); }

    SDL_RenderSetLogicalSize(g_ren, 1280, 720);
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
}

void vita2d_set_clear_color(unsigned int color) { g_clear = color; }
void vita2d_start_drawing(void);
void vita2d_end_drawing(void)   { /* nothing */ }
void vita2d_swap_buffers(void)  { SDL_RenderPresent(g_ren); }

void vita2d_clear_screen(void) {
    Uint8 r, g, b, a; split_color(g_clear, &r, &g, &b, &a);
    SDL_SetRenderDrawColor(g_ren, r, g, b, a);
    SDL_RenderClear(g_ren);
}
void vita2d_wait_rendering_done(void) { /* immediate mode: nothing */ }
void vita2d_fini(void) { /* SDL_Quit runs via atexit */ }

/* ---------------- clipping ----------------
 * Mirrors libvita2d's global clip state. SDL_RenderSetClipRect works in the
 * logical (960x544) coordinate space we set above, so the game's Vita pixel
 * coordinates apply unchanged. */
static int   g_clip_on = 0;
static SDL_Rect g_clip = { 0, 0, 960, 544 };

void vita2d_enable_clipping(void) {
    g_clip_on = 1;
    SDL_RenderSetClipRect(g_ren, &g_clip);
}
void vita2d_disable_clipping(void) {
    g_clip_on = 0;
    SDL_RenderSetClipRect(g_ren, NULL);
}
int vita2d_get_clipping_enabled(void) { return g_clip_on; }
void vita2d_set_clip_rectangle(int left, int top, int right, int bottom) {
    if (right < left) { int t = left; left = right; right = t; }
    if (bottom < top) { int t = top;  top  = bottom; bottom = t; }
    g_clip.x = left;
    g_clip.y = top;
    g_clip.w = right - left + 1;   /* Vita rect is inclusive on the far edge */
    g_clip.h = bottom - top + 1;
    if (g_clip_on) SDL_RenderSetClipRect(g_ren, &g_clip);
}
void vita2d_unset_clip_rectangle(void) {
    g_clip_on = 0;
    SDL_RenderSetClipRect(g_ren, NULL);
}
void vita2d_get_clip_rectangle(int *left, int *top, int *right, int *bottom) {
    if (left)   *left   = g_clip.x;
    if (top)    *top    = g_clip.y;
    if (right)  *right  = g_clip.x + g_clip.w - 1;
    if (bottom) *bottom = g_clip.y + g_clip.h - 1;
}

/* ---------------- textures ---------------- */
static vita2d_texture *make_tex(unsigned char *rgba, int w, int h) {
    if (!rgba) return NULL;
    SDL_Texture *t = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_RGBA32,
                                       SDL_TEXTUREACCESS_STATIC, w, h);
    if (!t) { free(rgba); return NULL; }
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    SDL_UpdateTexture(t, NULL, rgba, w * 4);
    vita2d_texture *vt = (vita2d_texture *)malloc(sizeof(vita2d_texture));
    if (!vt) { SDL_DestroyTexture(t); free(rgba); return NULL; }
    vt->tex = t; vt->w = w; vt->h = h;
    vt->px = rgba;      /* keep the decoded pixels for get_datap() */
    vt->stride = w * 4;
    vt->dirty = 0;
    vt->linear = 0;
    g_tex_count++;
    return vt;
}

vita2d_texture *vita2d_load_PNG_buffer(const void *buffer) {
    const unsigned char *p=buffer;
    if(!p || memcmp(p,"\211PNG\r\n\032\n",8))return NULL;
    size_t at=8;
    while(at+12<=16u*1024u*1024u){
        unsigned n=((unsigned)p[at]<<24)|((unsigned)p[at+1]<<16)|((unsigned)p[at+2]<<8)|p[at+3];
        if(n>16u*1024u*1024u-at-12)return NULL;
        int end=!memcmp(p+at+4,"IEND",4);at+=n+12u;
        if(end){int w,h,ch;unsigned char *rgba=stbi_load_from_memory(p,(int)at,&w,&h,&ch,4);return rgba?make_tex(rgba,w,h):NULL;}
    }
    return NULL;
}

vita2d_texture *vita2d_load_PNG_file(const char *filename) {
    char buf[2048];
    const char *path = pc_resolve_path(filename, buf, sizeof(buf));
    int w, h, ch;
    unsigned char *data = stbi_load(path, &w, &h, &ch, 4);
    if (!data) { fprintf(stderr, "[vita2d] PNG load failed: %s\n", path); return NULL; }
    vita2d_texture *t = make_tex(data, w, h);
    if (!t) fprintf(stderr, "[vita2d] texture create failed: %s\n", path);
    return t;
}

vita2d_font *vita2d_load_font_file(const char *filename) {
    char buf[2048];
    const char *path = pc_resolve_path(filename, buf, sizeof(buf));
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "[vita2d] font load failed: %s\n", path); return NULL; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *ttf = (unsigned char *)malloc(sz ? (size_t)sz : 1);
    if (!ttf) { fclose(f); return NULL; }
    if (fread(ttf, 1, (size_t)sz, f) != (size_t)sz) { free(ttf); fclose(f); return NULL; }
    fclose(f);

    vita2d_font *fnt = (vita2d_font *)malloc(sizeof(vita2d_font));
    if (!stbtt_InitFont(&fnt->info, ttf, 0)) {
        free(ttf); free(fnt);
        fprintf(stderr, "[vita2d] stbtt init failed: %s\n", path);
        return NULL;
    }
    fnt->ttf = ttf;
    return fnt;
}

void vita2d_free_font(vita2d_font *font) {
    if (!font) return;
    free(font->ttf);
    free(font);
}

int vita2d_texture_get_width(const vita2d_texture *t)  { return t ? t->w : 0; }
int vita2d_texture_get_height(const vita2d_texture *t) { return t ? t->h : 0; }

/* Real vita2d exposes the mapped texture memory, so an in-place edit (e.g.
 * sprite_desaturate_texture()) is visible right away. Here the caller only
 * gets the CPU copy, so flag it and push it back on the next draw. */
void *vita2d_texture_get_datap(const vita2d_texture *texture) {
    if (!texture || !texture->px) return NULL;
    ((vita2d_texture *)texture)->dirty = 1;
    return texture->px;
}
unsigned int vita2d_texture_get_stride(const vita2d_texture *texture) {
    return texture ? (unsigned int)texture->stride : 0u;
}

/* Upload px if get_datap() handed it out since the last draw. */
static void sync_pixels(const vita2d_texture *texture) {
    if (!texture || !texture->dirty) return;
    ((vita2d_texture *)texture)->dirty = 0;
    if (texture->tex && texture->px)
        SDL_UpdateTexture(texture->tex, NULL, texture->px, texture->stride);
}

/* v276：SDL2 的采样方式在 SDL_CreateTexture 时就固定了（受
 * SDL_HINT_RENDER_SCALE_QUALITY 影响），没有逐纹理的运行时开关，
 * 所以这里按需用同一份像素重建内部纹理。游戏侧只在换图时调一次
 * （scene_shop.c 用 static 缓存了上一次的纹理指针），代价可忽略。 */
vita2d_texture *vita2d_create_empty_texture_format(unsigned int w, unsigned int h,
            SceGxmTextureFormat format) {
    (void)format;   /* 内部统一 RGBA8888 */
    if ((int)w <= 0 || (int)h <= 0) return NULL;
    if (!g_ren) return NULL;
    size_t n = (size_t)w * (size_t)h * 4u;
    unsigned char *px = (unsigned char *)calloc(1, n);
    if (!px) return NULL;
    return make_tex(px, (int)w, (int)h);   /* 失败时 make_tex 自己 free */
}

SceGxmTextureFormat vita2d_texture_get_format(const vita2d_texture *texture) {
    (void)texture;
    return SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR;
}

void vita2d_texture_set_filters(vita2d_texture *texture,
            unsigned int min_filter, unsigned int mag_filter) {
    if (!texture) return;
    int want = (min_filter == SCE_GXM_TEXTURE_FILTER_LINEAR ||
                mag_filter == SCE_GXM_TEXTURE_FILTER_LINEAR);
    if (texture->linear == want) return;
    if (!g_ren || !texture->px) { texture->linear = want; return; }
    sync_pixels(texture);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, want ? "1" : "0");
    SDL_Texture *nt = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_RGBA32,
                                        SDL_TEXTUREACCESS_STATIC,
                                        texture->w, texture->h);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    if (!nt) return;   /* 重建失败就保持原纹理与原采样方式 */
    SDL_SetTextureBlendMode(nt, SDL_BLENDMODE_BLEND);
    SDL_UpdateTexture(nt, NULL, texture->px, texture->stride);
    if (texture->tex) SDL_DestroyTexture(texture->tex);
    texture->tex = nt;
    texture->linear = want;
    texture->dirty = 0;
}

void vita2d_free_texture(vita2d_texture *t) {
    if (!t) return;
    if (t->tex) SDL_DestroyTexture(t->tex);
    free(t->px);
    free(t); g_tex_count--;
}

/* ---------------- drawing ---------------- */
void vita2d_draw_texture(const vita2d_texture *texture, float x, float y) {
    if (!texture || !texture->tex) return;
    sync_pixels(texture);
    SDL_Rect dst = { (int)(x + 0.5f), (int)(y + 0.5f), texture->w, texture->h };
    SDL_RenderCopy(g_ren, texture->tex, NULL, &dst);
}

void vita2d_draw_texture_scale(const vita2d_texture *texture, float x, float y, float xs, float ys) {
    if (!texture || !texture->tex) return;
    sync_pixels(texture);
    SDL_Rect dst = { (int)(x + 0.5f), (int)(y + 0.5f),
                     (int)(texture->w * xs + 0.5f), (int)(texture->h * ys + 0.5f) };
    SDL_RenderCopy(g_ren, texture->tex, NULL, &dst);
}

/* 真机 libvita2d 的整图 scale+rotate+hotspot：以纹理内 (center_x, center_y) 像素为旋转
 * 锚点（缩放后坐标为 center_x*x_scale / center_y*y_scale），把该锚点放到屏幕 (x, y)，并以
 * 该锚点为旋转中心按 rad(弧度) 旋转整张纹理。
 * 对应 SDL_RenderCopyEx：dst 左上 = (x - 锚点, y - 锚点)，旋转中心相对 dst 左上 = (锚点x, 锚点y)。
 * 与 Vita 原生语义一致（non-tint 整图绘制，不套加法混合态，和 vita2d_draw_texture_scale 一致）。 */
void vita2d_draw_texture_scale_rotate_hotspot(const vita2d_texture *texture, float x, float y,
        float xs, float ys, float rad, float cx, float cy) {
    if (!texture || !texture->tex) return;
    sync_pixels(texture);
    float hx = cx * xs, hy = cy * ys;   /* 旋转锚点在缩放后纹理中的位置 */
    SDL_Rect dst = { (int)(x - hx + 0.5f), (int)(y - hy + 0.5f),
                     (int)(texture->w * xs + 0.5f), (int)(texture->h * ys + 0.5f) };
    SDL_Point center = { (int)(hx + 0.5f), (int)(hy + 0.5f) };
    SDL_RenderCopyEx(g_ren, texture->tex, NULL, &dst,
                     (double)rad * 180.0 / M_PI, &center, SDL_FLIP_NONE);
}

void vita2d_draw_texture_part(const vita2d_texture *texture, float x, float y,
        float tx, float ty, float tw, float th) {
    vita2d_draw_texture_part_scale(texture, x, y, tx, ty, tw, th, 1.0f, 1.0f);
}

void vita2d_draw_texture_part_scale(const vita2d_texture *texture, float x, float y,
        float tx, float ty, float tw, float th, float xs, float ys) {
    if (!texture || !texture->tex) return;
    sync_pixels(texture);
    SDL_Rect src = { (int)(tx + 0.5f), (int)(ty + 0.5f), (int)(tw + 0.5f), (int)(th + 0.5f) };
    SDL_Rect dst = { (int)(x + 0.5f), (int)(y + 0.5f),
                     (int)(tw * xs + 0.5f), (int)(th * ys + 0.5f) };
    SDL_RenderCopy(g_ren, texture->tex, &src, &dst);
}

/* v143：真机 libvita2d 的 vita2d_set_blend_mode_add() 在 PC 端的等价实现。
 * SDL_BLENDMODE_ADD = dst += src*srcA，配合 0.5 的 colorMod 正好等价于
 * 原作 ShaderEffectComponent.ApplyBrightness() 的 1.5x 精灵亮度乘子；
 * 且按 alpha 加权，半透明边缘不会多出一圈亮边。 */
void vita2d_set_blend_mode_add(int enable) { g_blend_add = enable ? 1 : 0; }

static void draw_tinted(vita2d_texture *texture, SDL_Rect *src, SDL_Rect *dst, unsigned int color) {
    Uint8 r, g, b, a; split_color(color, &r, &g, &b, &a);
    SDL_BlendMode prev = SDL_BLENDMODE_BLEND;
    SDL_GetTextureBlendMode(texture->tex, &prev);
    if (g_blend_add) SDL_SetTextureBlendMode(texture->tex, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(texture->tex, r, g, b);
    SDL_SetTextureAlphaMod(texture->tex, a);
    SDL_RenderCopy(g_ren, texture->tex, src, dst);
    SDL_SetTextureColorMod(texture->tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(texture->tex, 255);
    if (g_blend_add) SDL_SetTextureBlendMode(texture->tex, prev);
}

/* PC 端 blend 与真机对齐：加法混合态的进入 / 退出。
 * 真机 libvita2d 的 blend 是全局 GXM 状态，vita2d_set_blend_mode_add()
 * 对所有绘制路径生效；PC 端 SDL 的混合模式是挂在纹理上的属性，因此每条
 * 绘制路径都必须自己套一层。镜像精灵（draw_part_mirrored 用的
 * vita2d_draw_array_textured）与带旋转的绘制漏了这一层，结果是
 * 「镜像 + 加光」退化成普通 alpha 混合的暗色覆盖 —— 魅惑友军僵尸的
 * 产阳光辉光看起来是变黑而不是变亮。这里统一补上，与真机语义对齐。 */
static SDL_BlendMode blend_add_enter(vita2d_texture *texture) {
    SDL_BlendMode prev = SDL_BLENDMODE_BLEND;
    if (!texture || !texture->tex) return prev;
    SDL_GetTextureBlendMode(texture->tex, &prev);
    if (g_blend_add) SDL_SetTextureBlendMode(texture->tex, SDL_BLENDMODE_ADD);
    return prev;
}

static void blend_add_leave(vita2d_texture *texture, SDL_BlendMode prev) {
    if (!texture || !texture->tex) return;
    if (g_blend_add) SDL_SetTextureBlendMode(texture->tex, prev);
}

/* v229：整图 tint + scale。scene_menu.c 的冒险模式闪烁高亮用这个 API；
 * Vita 原生 vita2d 有，PC shim 之前只实现了 part 版本。 */
void vita2d_draw_texture_tint_scale(const vita2d_texture *texture, float x, float y,
        float xs, float ys, unsigned int color) {
    if (!texture || !texture->tex) return;
    sync_pixels(texture);
    SDL_Rect src = { 0, 0, texture->w, texture->h };
    SDL_Rect dst = { (int)(x + 0.5f), (int)(y + 0.5f),
                     (int)(texture->w * xs + 0.5f), (int)(texture->h * ys + 0.5f) };
    draw_tinted((vita2d_texture *)texture, &src, &dst, color);
}

void vita2d_draw_texture_tint_part_scale(const vita2d_texture *texture, float x, float y,
        float tx, float ty, float tw, float th, float xs, float ys, unsigned int color) {
    if (!texture || !texture->tex) return;
    sync_pixels(texture);
    SDL_Rect src = { (int)(tx + 0.5f), (int)(ty + 0.5f), (int)(tw + 0.5f), (int)(th + 0.5f) };
    SDL_Rect dst = { (int)(x + 0.5f), (int)(y + 0.5f),
                     (int)(tw * xs + 0.5f), (int)(th * ys + 0.5f) };
    draw_tinted((vita2d_texture *)texture, &src, &dst, color);
}

void vita2d_draw_texture_part_tint_scale_rotate(const vita2d_texture *texture, float x, float y,
        float tx, float ty, float tw, float th, float xs, float ys, float rad, unsigned int color) {
    if (!texture || !texture->tex) return;
    sync_pixels(texture);
    SDL_Rect src = { (int)(tx + 0.5f), (int)(ty + 0.5f), (int)(tw + 0.5f), (int)(th + 0.5f) };
    int dw = (int)(tw * xs + 0.5f), dh = (int)(th * ys + 0.5f);
    /* (x,y) is the CENTER of the drawn quad (vita2d *_rotate convention). */
    SDL_Rect dst = { (int)(x - dw * 0.5f + 0.5f), (int)(y - dh * 0.5f + 0.5f), dw, dh };
    Uint8 r, g, b, a; split_color(color, &r, &g, &b, &a);
    SDL_BlendMode prev = blend_add_enter((vita2d_texture *)texture);
    SDL_SetTextureColorMod(texture->tex, r, g, b);
    SDL_SetTextureAlphaMod(texture->tex, a);
    SDL_RenderCopyEx(g_ren, texture->tex, &src, &dst,
                     (double)rad * 180.0 / M_PI, NULL, SDL_FLIP_NONE);
    SDL_SetTextureColorMod(texture->tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(texture->tex, 255);
    blend_add_leave((vita2d_texture *)texture, prev);
}

void vita2d_draw_rectangle(float x, float y, float w, float h, unsigned int color) {
    Uint8 r, g, b, a; split_color(color, &r, &g, &b, &a);
    SDL_SetRenderDrawColor(g_ren, r, g, b, a);
    SDL_Rect rect = { (int)(x + 0.5f), (int)(y + 0.5f), (int)(w + 0.5f), (int)(h + 0.5f) };
    SDL_RenderFillRect(g_ren, &rect);
}
/* v245：真机 libvita2d 的直线绘制。PC 这边直接落 SDL_RenderDrawLine；
 * 混合模式已在 pc_window_init 里全局设成 SDL_BLENDMODE_BLEND，
 * 所以 RGBA8 里的 alpha 与真机表现一致（禅境水波圈用的是半透明青蓝）。 */
void vita2d_draw_line(float x0, float y0, float x1, float y1, unsigned int color) {
    Uint8 r, g, b, a; split_color(color, &r, &g, &b, &a);
    SDL_SetRenderDrawColor(g_ren, r, g, b, a);
    SDL_RenderDrawLine(g_ren, (int)(x0 + 0.5f), (int)(y0 + 0.5f),
                             (int)(x1 + 0.5f), (int)(y1 + 0.5f));
}
void vita2d_draw_fill_circle(float cx, float cy, float radius, unsigned int color) {
    Uint8 r, g, b, a; split_color(color, &r, &g, &b, &a);
    SDL_SetRenderDrawColor(g_ren, r, g, b, a);
    int ri = (int)(radius + 0.5f);
    for (int dy = -ri; dy <= ri; dy++) {
        int half = (int)sqrtf((float)(ri * ri - dy * dy));
        SDL_RenderDrawLine(g_ren,
            (int)(cx - half + 0.5f), (int)(cy + dy + 0.5f),
            (int)(cx + half + 0.5f), (int)(cy + dy + 0.5f));
    }
}


/* ---------------- text (stb_truetype + glyph cache) ---------------- */
#define GLYPH_SLOTS 2048
typedef struct { SDL_Texture *tex; vita2d_font *font; int gi; float size; int adv, xoff, yoff; } GlyphSlot;
static GlyphSlot g_glyph[GLYPH_SLOTS];

static SDL_Texture *glyph_texture(vita2d_font *fnt, int cp, float size,
                                  int *out_adv, int *out_xoff, int *out_yoff) {
    int gi = stbtt_FindGlyphIndex(&fnt->info, cp);
    if (gi == 0) gi = stbtt_FindGlyphIndex(&fnt->info, '?');
    unsigned h = ((unsigned)gi * 2654435761u + (unsigned)(int)(size * 2)) % GLYPH_SLOTS;
    GlyphSlot *g = &g_glyph[h];
    if (g->tex && g->font==fnt && g->gi == gi && (int)(g->size * 2) == (int)(size * 2)) {
        *out_adv = g->adv; *out_xoff = g->xoff; *out_yoff = g->yoff; return g->tex;
    }
    float scale = stbtt_ScaleForPixelHeight(&fnt->info, size);
    int w, hh, xoff, yoff;
    unsigned char *bmp = stbtt_GetGlyphBitmap(&fnt->info, scale, scale, gi, &w, &hh, &xoff, &yoff);
    if (!bmp || w <= 0 || hh <= 0) { *out_adv = 0; return NULL; }

    unsigned char *rgba = (unsigned char *)malloc((size_t)w * hh * 4);
    for (int i = 0; i < w * hh; i++) {
        rgba[i * 4] = 255; rgba[i * 4 + 1] = 255; rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = bmp[i];
    }
    SDL_Texture *tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_RGBA32,
                                         SDL_TEXTUREACCESS_STATIC, w, hh);
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    SDL_UpdateTexture(tex, NULL, rgba, w * 4);
    free(rgba); free(bmp);

    int adv, lsb; stbtt_GetGlyphHMetrics(&fnt->info, gi, &adv, &lsb);

    if (g->tex) SDL_DestroyTexture(g->tex);
    g->tex = tex; g->font=fnt; g->gi = gi; g->size = size;
    g->adv = (int)(adv * scale + 0.5f);
    g->xoff = xoff; g->yoff = yoff;
    *out_adv = g->adv; *out_xoff = xoff; *out_yoff = yoff;
    return tex;
}

static int utf8_next(const unsigned char **pp) {
    const unsigned char *p = *pp;
    int cp;
    if (*p < 0x80) { cp = *p++; }
    else if ((*p & 0xE0) == 0xC0) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
    else if ((*p & 0xF0) == 0xE0) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
    else { cp = *p++; }
    *pp = p;
    return cp;
}

int vita2d_font_draw_text(vita2d_font *font, int x, int y, unsigned int color, float scale, const char *text) {
    if (!font || !text) return x;
    Uint8 r, g, b, a; split_color(color, &r, &g, &b, &a);
    int pen_x = x;
    const unsigned char *p = (const unsigned char *)text;
    while (*p) {
        int cp = utf8_next(&p);
        int adv, xoff, yoff;
        SDL_Texture *t = glyph_texture(font, cp, scale, &adv, &xoff, &yoff);
        if (t) {
            int w, hh; SDL_QueryTexture(t, NULL, NULL, &w, &hh);
            SDL_SetTextureColorMod(t, r, g, b);
            SDL_SetTextureAlphaMod(t, a);
            SDL_Rect dst = { pen_x + xoff, y + yoff, w, hh };
            SDL_RenderCopy(g_ren, t, NULL, &dst);
            SDL_SetTextureColorMod(t, 255, 255, 255);
            SDL_SetTextureAlphaMod(t, 255);
        }
        pen_x += adv;
    }
    return pen_x;
}

int vita2d_font_text_width(vita2d_font *font, float scale, const char *text) {
    if (!font || !text) return 0;
    float sc = stbtt_ScaleForPixelHeight(&font->info, scale);
    int total = 0;
    const unsigned char *p = (const unsigned char *)text;
    while (*p) {
        int cp = utf8_next(&p);
        int gi = stbtt_FindGlyphIndex(&font->info, cp);
        if (!gi) gi = stbtt_FindGlyphIndex(&font->info, '?');
        int adv, lsb; stbtt_GetGlyphHMetrics(&font->info, gi, &adv, &lsb);
        total += (int)(adv * sc + 0.5f);
    }
    return total;
}

/* ---------------- per-frame vertex pool ---------------- */
/* Real vita2d carves this out of a GPU-mapped temp pool that resets every
 * frame. On PC the vertices are plain RAM (SDL doesn't DMA them), so a simple
 * malloc is a faithful, safe substitute. */
static unsigned char pc_frame_pool[8*1024*1024];
static size_t pc_frame_pool_at;
void *vita2d_pool_memalign(unsigned int size,unsigned int alignment){
 size_t a=alignment?alignment:1;size_t at=(pc_frame_pool_at+a-1)&~(a-1);
 if(at+size>sizeof(pc_frame_pool)){fprintf(stderr,"PC vertex pool exhausted\n");exit(2);}
 pc_frame_pool_at=at+size;return pc_frame_pool+at;
}

/* ---------------- textured vertex-array draw ---------------- */
/* The game only calls this for an axis-aligned textured quad built by
 * draw_part_mirrored() (zombie_sprite.c): 4 vertices in triangle-strip order
 * covering a rectangle, with the U coordinate swapped so the image is mirrored
 * horizontally. We recover the source/destination rectangles from the vertex
 * bounds and detect the horizontal flip, then draw with SDL_RenderCopyEx. */
void vita2d_draw_array_textured(vita2d_texture *texture,SceGxmPrimitiveType type,const vita2d_texture_vertex *vertices,size_t count,unsigned int tint){
 if(!texture||!texture->tex||!vertices||count<3)return;
 sync_pixels(texture);size_t n=type==SCE_GXM_PRIMITIVE_TRIANGLES?count:(count-2)*3;
 SDL_Vertex stack[96],*v=n<=96?stack:malloc(n*sizeof(*v));if(!v)exit(2);
 Uint8 r,g,b,a;split_color(tint,&r,&g,&b,&a);
 for(size_t i=0;i<n;i++){
  size_t k=type==SCE_GXM_PRIMITIVE_TRIANGLES?i:i/3+i%3;
  v[i].position=(SDL_FPoint){vertices[k].x,vertices[k].y};v[i].tex_coord=(SDL_FPoint){vertices[k].u,vertices[k].v};v[i].color=(SDL_Color){r,g,b,a};
 }
 SDL_BlendMode old=blend_add_enter(texture);SDL_SetTextureColorMod(texture->tex,255,255,255);SDL_SetTextureAlphaMod(texture->tex,255);
 SDL_RenderGeometry(g_ren,texture->tex,v,(int)n,NULL,0);blend_add_leave(texture,old);if(v!=stack)free(v);
}

int pc_perf_save_bmp(const char *path){
 SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1280,720,32,SDL_PIXELFORMAT_ARGB8888);
 if(!s)return 0;int ok=SDL_RenderReadPixels(g_ren,NULL,s->format->format,s->pixels,s->pitch)==0 && SDL_SaveBMP(s,path)==0;SDL_FreeSurface(s);return ok;
}

void vita2d_start_drawing(void){pc_frame_pool_at=0;}
