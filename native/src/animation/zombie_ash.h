/* zombie_ash.h —— 爆炸致死「化灰 / 掉脑袋」动画的运行时查表（header-only）。
 *
 * 原作 DestroyComponent.cs 只在 ashScene == null 时才走 EFFECT_ASH 纯黑剪影；
 * 绝大多数僵尸都有 ashScene，被炸死时由
 * TowerDefenseManager.CreateCharacterAshEffect() 在僵尸位置实例化一个
 * TowerDefenseEffectSpriteOnce，播 "Idle"：
 *   焦黑身体 -> 身体塌成灰堆 -> 只剩脑袋 -> 脑袋掉下来 -> 一地灰。
 *
 * 移植版把它拆成两段（见 battle_internal.h 的 ASH_BLACK_SEC）：
 *   ① 纯黑剪影（原作 DestroyComponent.destroyDelay，1 秒）
 *   ② 隐藏本体、改画 ZASH 里的一次性灰烬帧条
 * 水中僵尸按原作 CreateCharacterAshEffect() 的 `character.inWater` 早退，
 * 不进第 ② 段。
 *
 * 两张表由 tools/bake_ash_clips.py 从 pck 生成，勿手改：
 *   zombie_ash_clips.h  6 套 × clip 的帧条 / fps / 锚点
 *   zombie_ash_map.h    TD_ZOMBIE_DEFS[type] -> 套编号
 */
#ifndef ZOMBIE_ASH_H
#define ZOMBIE_ASH_H

#include "zombie_ash_clips.h"
#include "zombie_ash_map.h"

/* type -> 灰烬套编号。表外 / -1 一律回退普通体型，保证不会出现「没动画」。 */
static inline int zombie_ash_scene_for(int type) {
    if (type < 0 || type >= ZASH_MAP_COUNT) return ZASH_GENERAL;
    int v = (int)ZASH_MAP[type];
    if (v < 0 || v >= ZASH_COUNT) return ZASH_GENERAL;
    return v;
}

/* no_axe：矿工镐已被打掉/被磁力吸走 -> 用 IdleNoAxe（原作
 * TowerDefenseZombieDigger.ConfigureAshSprite 按 ArmorHas("Pick") 选 clip）。
 * 其余套没有第二条 clip，自动回退 Idle。 */
static inline const ZAshClip *zombie_ash_clip_for(int scene, int no_axe) {
    if (scene < 0 || scene >= ZASH_COUNT) scene = ZASH_GENERAL;
    const ZAshClip *c = &ZASH[scene].idle;
    if (no_axe && scene == ZASH_DIGGER && ZASH[scene].idle_no_axe.frames > 0)
        c = &ZASH[scene].idle_no_axe;
    if (!c->file || c->frames <= 0 || c->fps <= 0.0f) return NULL;
    return c;
}

/* 第 ② 段的播放时长（秒）。素材按 frameScale 抽过帧，frames/fps 已经
 * 等于原作 60fps 时间线的完整长度。 */
static inline float zombie_ash_anim_sec(int scene, int no_axe) {
    const ZAshClip *c = zombie_ash_clip_for(scene, no_axe);
    if (!c) return 0.0f;
    return (float)c->frames / c->fps;
}

/* 时间 -> 帧号，播完钳在末帧（灰堆 + 掉落的脑袋），不循环。 */
static inline int zombie_ash_anim_frame(const ZAshClip *c, float sec) {
    if (!c || c->frames <= 0) return 0;
    int f = (int)(sec * c->fps + 1e-4f);
    if (f < 0) f = 0;
    if (f >= c->frames) f = c->frames - 1;
    return f;
}

#endif /* ZOMBIE_ASH_H */
