#ifndef PVZ_UI_SHELL_CACHE_H
#define PVZ_UI_SHELL_CACHE_H
#include <vita2d.h>

/* v367：UI 壳常驻 RAM，不常驻显存。
 *
 * 现状（v366 之前）是三条独立的同步解码，全都落在玩家正在操作的帧上：
 *   · 主菜单 menu_enter() 一次性解 34 张；
 *   · 图鉴 almanac_load_next()、商店 shop_prepare_art() 每帧解一张；
 *   · 主循环的跨场景预热再往帧缝里插一张（这就是上下切高光时的顿挫）。
 * 共同点：PNG inflate 是不可中断的整张工作，塞进任何一帧都会掉一帧。
 *
 * v367 把它们全部前移到启动加载条阶段：解出来的**像素**存进
 * decoded_page_cache（RAM 副本），进场景时 asset_load_png() 命中就只做
 * create_texture + memcpy 上传 —— 不读 ux0、不 inflate。显存峰值不变
 * （仍是「当前界面那一套」，离开照旧 free），多出来的只有 RAM。
 *
 * 清单见 ui_shell_manifest.h（生成物），按「玩家最可能先打开」的顺序装载；
 * 预算或空闲 RAM 不够时逐条跳过并记账，跳过的条目自动退回原来的按需装载，
 * 所以装不完也不会坏。
 *
 * 时序硬约束：png_sprite_cache_init() 会调 decoded_page_cache_reset() 把整个
 * CPU 层清空，所以 ui_shell_preload_step() 必须排在它之后（当前挂在启动阶段机
 * BOOT_PRE_UI_SHELL，位于 BOOT_PRE_ZSPRITE 之后）。提前装等于白装。 */
void ui_shell_preload_begin(void);
/* 1 = 做了一步（解码一张或跳过一张），0 = 清单已跑完。 */
int  ui_shell_preload_step(void);
int  ui_shell_preload_done(void);
int  ui_shell_preload_count(void);
int  ui_shell_preload_stored(void);
unsigned long long ui_shell_preload_bytes(void);
unsigned long long ui_shell_preload_elapsed_ms(void);
unsigned ui_shell_preload_failed(void);
unsigned ui_shell_preload_skipped(void);
void ui_shell_log_summary(void);

/* 路径是否在清单内（二进制 search，O(log n)）。 */
int  ui_shell_has_path(const char *path);
/* 有 RAM 副本就返回新建的纹理（调用方接管所有权）；否则 NULL。 */
vita2d_texture *ui_shell_restore(const char *path);

#endif
