#ifndef ASSET_PATH_H
#define ASSET_PATH_H
#include <vita2d.h>
#include <stdio.h>
/* All game PNG/font files may live under ux0:data/PVZH/assets. */
/* Main-thread diagnostic only: count synchronous PNG loads in draw submission.
 * Call set_draw_phase around the entire drawing pass; never perform I/O here. */
void asset_png_set_draw_phase(int active);
int asset_png_is_drawing(void);
/* Wall time of ordinary PNG loads, reset before app_update each frame. */
void asset_png_begin_frame(void);
unsigned long long asset_png_frame_load_us(void);
unsigned asset_png_draw_attempts_reset(void);
vita2d_texture *asset_load_png(const char *path);
/* Low-frequency menu art may use GPU-visible user RAM, leaving CDRAM for battle. */
vita2d_texture *asset_load_png_menu(const char *path);
void asset_menu_memory_stats(unsigned long long *bytes,unsigned *textures,unsigned *fallbacks);
/* Menu-owned textures: released after the caller waits for GPU completion.
 * Accounting uses real mapped memblock sizes, not source PNG byte counts. */
typedef struct AssetMenuTextureStats {
 unsigned long long cdram_bytes,other_gpu_bytes,total_bytes;
 unsigned textures,estimated;
} AssetMenuTextureStats;
/* Reusable collector for a scene's OWN texture pointers. Never count a shared
 * pointer twice or attribute Vita2D/GXM framebuffer memory to a scene. */
void asset_texture_stats_add(AssetMenuTextureStats *out,const vita2d_texture *texture);
void asset_menu_texture_stats(AssetMenuTextureStats *out);
void asset_menu_texture_report(FILE *out,unsigned top);
void asset_free_png_menu(vita2d_texture **slot);
vita2d_font *asset_load_font(const char *path);
#endif
