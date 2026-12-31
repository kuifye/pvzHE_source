#include <string.h>
#include "plant_visual_action.h"
#include "plant_anim_timing.h"
/* Original source frame events and component time scales. Each row is an
 * independently reviewed action, not a fallback rule for other plants. */
static const PlantActionProfile profiles[] = {
    /* v139 咖啡豆化灰。pck 原作 clips['Crumble'] = 帧 14..28（15 帧 @ 12fps，
     * 1.16667s），ExplodeComponent.explodeAnimeTimeScale = 2.0 → 0.583s。
     * 这里 fps 填 25 而不是源帧率 12：视觉时长 15/25 = 0.6s，略长于
     * battle_plants.c 的 PB_COFFEE_CRUMBLE_TIME(0.583s)，保证销毁那一帧
     * 仍停在末帧，不会先归零闪回待机。event=0：这一剪辑没有玩法事件。
     * 资源必须与 Idle 同画布（44x126），否则 canvas_h 归一化会在切换瞬间
     * 让整株缩小约 5% —— 详见 bake_coffeebean_crumble.py 的说明。 */
    {"PlantCoffeebean", "plants_anim/Coffeebean/Crumble.png", PLANT_VISUAL_CRUMBLE, 15, 0, 25.0f},
    /* v140 太阳神咖啡豆化灰。pck 原作 clips['Crumble'] = 帧 17..41（25 帧 @ 12fps，
     * 2.08333s），ExplodeComponent.explodeAnimeTimeScale = 2.0 → 1.0417s。
     * fps 直接填 24（= 源 12fps × 2 倍速），视觉时长 25/24 = 1.0417s 与
     * battle_plants.c 的 PB_SUNGOD_CRUMBLE_TIME 对齐：末帧（第 25 帧）在
     * 1.000~1.0417s 之间完整播出，销毁那一帧正好停在灰烬末帧。
     * 资源必须与 Idle 同画布（128x128），否则 canvas_h 归一化会在切换瞬间
     * 让整株缩放跳变 —— 详见 bake_coffeebean_crumble.py 的说明。 */
    {"PlantSunGodBean", "plants_anim/SunGodBean/Crumble.png", PLANT_VISUAL_CRUMBLE, 25, 0, 24.0f},
    /* v375 魅惑咖啡豆化灰。pck 原作 clips['Crumble'] = 帧 9..23（15 帧 @12fps，
     * 1.25s），ExplodeDefinition.res 实测 explodeAnimeClips="Crumble"、
     * explodeAnimeTimeScale=2.0 → 0.625s（battle_plants.c 的
     * PB_HYPNO_CRUMBLE_TIME）。fps 填 24（=12×2），视觉时长 15/24=0.625s
     * 精确对齐崩解时间；与 Idle 同画布 45x128，切换零缩放跳变。
     * Explode() 在化灰播完后触发（逆向 TowerDefensePlantHypnoBean.cs），
     * 移植版对应 PB_DEATH_HYPNO_CELL，在化灰结束销毁那一帧结算。 */
    {"PlantHypnoBean", "plants_anim/HypnoBean/Crumble.png", PLANT_VISUAL_CRUMBLE, 15, 0, 24.0f},
    /* v382 禁忌咖啡豆化灰。pck TabooBean.res clips['Crumble'] = 帧 14..28
     * （15 帧 @12fps，1.25s），explodeAnimeTimeScale = 2.0 → 0.625s
     * （battle_plants.c 的 PB_TABOO_CRUMBLE_TIME）。fps 填 24（=12×2），
     * 15/24 = 0.625s 精确对齐崩解时间；画布与 Idle 同为 74x131（截断口径），
     * 切换零缩放跳变。化灰播完那一帧由 PB_DEATH_TABOO_CELL 结算同格唤醒
     * + BuffTabooBean（见 battle_plants.c 的 battle_plants_death_wake_early）。 */
    {"PlantTabooBean", "plants_anim/TabooBean/Crumble.png", PLANT_VISUAL_CRUMBLE, 15, 0, 24.0f},
    {"PlantPeaShooterSingle", "plants_anim/PeaShooterSingle/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 36.0f},
    {"PlantGloompult", "plants_anim/Gloompult/Fire.png", PLANT_VISUAL_FIRE, 31, 13, 48.0f},
    {"PlantGloompult", "plants_anim/Gloompult/Attack.png", PLANT_VISUAL_ATTACK, 31, 10, 9.0f},
    /* v252 小喷菇丛：一格三株，素材全部别名复用 PlantPuffShroom，
     * 三张生成表里都没有本名的条目。不登记这一条，battle_plants.c 的
     * plant_visual_prepare() 会直接 return —— 开火动作根本不会开始，
     * 画面永远停在待机。这正是用户反馈「缺少攻击动画」的根因。
     * 时长 / event 与 PuffShroom 完全一致：13 帧 @12fps = 1.083s，
     * 第 9 帧是喷口张开那一拍。三株错峰由 plant_sprite.c 在绘制期切分，
     * 这里只负责让动作「存在」。 */
    {"PlantPuffShroomCluster", "plants_anim/PuffShroom/Fire.png", PLANT_VISUAL_FIRE, 13, 9, 12.000000f},
    /* v346（用户 2026-12-13「开火时没有射击动画」）：辣椒小喷菇与上面那条
     * 小喷菇丛是同一类问题 —— 三张生成表里都没有本名条目，
     * plant_visual_prepare() 查不到 profile 就直接 return，
     * visual_action.kind 永远是 0，画面永远停在 Idle，孢子凭空飞出去。
     * 时长 / event 与母本逐项一致：13 帧 @12fps = 1.083s，第 9 帧喷口张开。
     * 路径必须带 @hue50：不带就画母本的品红紫开火页，红色只在待机时成立。 */
    {"PlantJalaPuffShroom", "plants_anim/PuffShroom/Fire.png@hue50", PLANT_VISUAL_FIRE, 13, 9, 12.000000f},
    {"PlantSeaShroom", "plants_anim/seashroom/Fire.png", PLANT_VISUAL_FIRE, 14, 7, 12.0f},
#include "plant_action_catalog.h"
#include "plant_multinode_actions.h"
#include "plant_extra_actions.h"
#include "plant_block_catalog.h"
};
float plant_anim_idle_scale(const char *name) {
    if (!name) return 1.0f;
    for (int i=0;i<PLANT_ANIM_TIMING_COUNT;i++)
        if (!strcmp(PLANT_ANIM_TIMINGS[i].name,name)) return PLANT_ANIM_TIMINGS[i].idle_scale;
    return 1.0f;
}
float plant_anim_action_scale(const char *name) {
    if (!name) return 1.0f;
    for (int i=0;i<PLANT_ANIM_TIMING_COUNT;i++)
        if (!strcmp(PLANT_ANIM_TIMINGS[i].name,name)) return PLANT_ANIM_TIMINGS[i].action_scale;
    return 1.0f;
}
const PlantActionProfile *plant_visual_profile(const char *name, int kind) {
    if (!name) return 0;
    for (unsigned i=0;i<sizeof(profiles)/sizeof(profiles[0]);i++)
        if (profiles[i].kind==kind && !strcmp(profiles[i].name,name)) return &profiles[i];
    return 0;
}
void plant_visual_advance(PlantVisualAction *s, const char *name, float dt, float *idle_time) {
    if (!s || !s->kind || dt<=0) return;
    const PlantActionProfile *p=plant_visual_profile(name,s->kind);
    if (!p) { s->kind=0; s->elapsed=0; return; }
    /* elapsed 仍是「源动画时间」：玩法事件时刻 event/fps 不受倍率影响。
     * 只有视觉时长按倍率缩短，画面帧号在 plant_sprite.c 同步乘倍率。 */
    s->elapsed+=dt;
    /* v376 豌豆向日葵：Fire 是与 Idle 逐帧同相位的 25 帧循环（下半身每帧
     * 都等于 Idle 同帧，F0≈F24 闭环），只有射手头做「蓄力→发射→回正」。
     * 整段 25 帧 @24fps 播完后停在前摇姿态 F24，切回 Idle 首帧会有一瞬
     * 跳变；且 1.5s 攻速下两发之间只剩 0.458s 待机，待机若每次归零到首帧
     * 重播，循环永远对不上。改为在第 18 帧（索引 17）收尾：该帧与 Idle 第
     * 17 帧逐像素差 0.76（普通帧步进约 11），并把待机相位对到 Idle 第 17
     * 帧，待机从那里继续播到下一发 —— 攻击结束不再闪回首帧。
     * 时长仍按倍率换算：18 帧 @24fps = 0.75s，发射事件帧 12 不变。 */
    int sfp_fire = s->kind == PLANT_VISUAL_FIRE && !strcmp(name, "PlantSunflowerPea");
    float frames = sfp_fire ? 18.0f : (float)p->frames;
    if (s->elapsed >= frames/(p->fps*plant_anim_action_scale(name))) {
        /* 动作结束保留待机时钟原相位（不归零），只在有明确衔接帧的动作上
         * 显式指定回到哪一帧：FireSnowPea 末帧最接近 Idle 第 8 帧。 */
        if (sfp_fire && idle_time)
            *idle_time = 17.0f / (12.0f * plant_anim_idle_scale(name));
        else if (s->kind == PLANT_VISUAL_FIRE && !strcmp(name, "PlantFireSnowPea") && idle_time)
            *idle_time = 8.0f / (12.0f * plant_anim_idle_scale(name));
        s->kind=0; s->elapsed=0;
    }
}
void plant_visual_prepare(PlantVisualAction *s, const char *name, int kind, float remaining) {
    if (!s || s->kind || remaining<0) return;
    const PlantActionProfile *p=plant_visual_profile(name,kind);
    if (!p) return;
    float before=p->event/(p->fps*plant_anim_action_scale(name));
    if (remaining<=before) { s->kind=kind; s->elapsed=before-remaining; }
}
void plant_visual_cancel_pending(PlantVisualAction *s, const char *name, int kind) {
    if (!s || s->kind!=kind) return;
    const PlantActionProfile *p=plant_visual_profile(name,kind);
    if (!p) return;
    float fps = p->fps * plant_anim_action_scale(name);
    /* A shooter with a visible windup finishes its pose even if the target
     * disappears. Target selection still owns whether a shot is emitted. */
    int fire = kind == PLANT_VISUAL_FIRE || kind == PLANT_VISUAL_FIRE_UP;
    int cancellable_frames = fire && p->event > 1 ? 1 : p->event;
    if (s->elapsed < cancellable_frames / fps) {
        s->kind=0;
        s->elapsed=0;
    }
}
