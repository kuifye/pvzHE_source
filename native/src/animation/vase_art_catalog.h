/* vase_art_catalog.h —— 自动生成，勿手改（tools/bake_vase_art.py）
 *
 * 像素来自原作 pck 的 AdobeAnimateVisualTextureArray（各层 DXT5），
 * 帧结构来自 Asset/Anime/Character/Vase/.../Vase*.res 与
 * Asset/Anime/Effect/Hammer/Hammer.res。每页 4 帧，走
 * png_sprite_cache.c 的 png_sprite_page()。
 *
 * 罐壳下标：0=Normal 1=Plant 2=Zombie（与 orig/td_vase_levels.h 的
 * VASE_SHELL_* 一一对应）。罐子 2 帧：0=Idle 完整罐（Normal 画问号、
 * Plant 画叶片、Zombie 画僵尸脸），1=Show 砸开后露出的空内胆。
 * 站着的罐子一律画第 0 帧。
 */
#ifndef VASE_ART_CATALOG_H
#define VASE_ART_CATALOG_H

#define VASE_ART_W 80
#define VASE_ART_H 101
#define VASE_ART_FRAMES 2
#define VASE_ART_SHELLS 3

typedef struct { const char *path; int frames; } VaseArtClip;

static const VaseArtClip VASE_ART[VASE_ART_SHELLS] = {
    {"vase/Normal.png", 2},   /* Normal */
    {"vase/Plant.png", 2},   /* Plant */
    {"vase/Zombie.png", 2},   /* Zombie */
};

/* 砸罐子锤：原作 TowerDefenseVase.HandleVasePressed() 播 OpenPot。
 * 画布 1,-32 + 93x97（按 OpenPot 全帧变换包围盒自动求出）。 */
#define VASE_HAMMER_PATH   "vase/Hammer_OpenPot.png"
#define VASE_HAMMER_W      93
#define VASE_HAMMER_H      97
#define VASE_HAMMER_OX     1.0f
#define VASE_HAMMER_OY     -32.0f
#define VASE_HAMMER_FRAMES 36
/* v270：动画播放速度 ×1.5（60 → 90fps），配合 battle_vase.h 的
 * VASE_HAMMER_SEC 0.40s —— 36 帧正好在 0.40s 内播完。 */
#define VASE_HAMMER_FPS    90.0f

/* 锤僵尸锤：原作 TowerDefenseHammerMode._Input() 播 WhackZombie。
 * 画布 23,-32 + 77x84（按 WhackZombie 全帧变换包围盒自动求出）。 */
#define VASE_WHACK_PATH    "vase/Hammer_WhackZombie.png"
#define VASE_WHACK_W       77
#define VASE_WHACK_H       84
#define VASE_WHACK_OX      23.0f
#define VASE_WHACK_OY      -32.0f
#define VASE_WHACK_FRAMES  41
/* 注意：draw_hammer_cursor() 自 v181 起按「挥锤进度比例」取帧
 * （frame = hammer_t / HAMMER_STRIKE_SEC * (FRAMES-1)），不再用这个 FPS。
 * v277 把 HAMMER_STRIKE_SEC 压到 0.10s 时，41 帧即在 0.10s 内播完，
 * 等于 410fps 的观感——所以这里只是历史参考值，改它不会影响手感。 */
#define VASE_WHACK_FPS     60.0f

#endif /* VASE_ART_CATALOG_H */
