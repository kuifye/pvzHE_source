/* 由 tools/pvztool/animation/gen_plant_anim_timing.py 从 pck 原作资源生成，勿手改。
 *
 * 这里只描述「动画组件播放倍率」，不是植物参数：
 *   plant_*_catalog.h 里的 fps / frames / event 一律保持原样，
 *   玩法事件时刻 event/fps 也保持原样，不参与倍率换算。
 * 运行时只用倍率换算画面帧号与动作视觉时长。
 *
 * 只列入「参数表仍为源帧率、且未被手工校准」的植物；手工校准过的条目
 * （ThreePeater / SplitPea / FireSnowPea / 爆炸系等）一律不出现在这里。
 * 新增植物请先确认没有手工调整，再跑生成器，不要手填。
 */
#ifndef PLANT_ANIM_TIMING_H
#define PLANT_ANIM_TIMING_H

typedef struct {
    const char *name;
    float idle_scale;
    float action_scale;
} PlantAnimTiming;

static const PlantAnimTiming PLANT_ANIM_TIMINGS[] = {
    {"PlantSunflowerPea", 1.250000f, 2.000000f},
    {"PlantSnowCornpult", 1.000000f, 3.000000f},
    {"PlantWildPea", 1.000000f, 3.000000f},
};
#define PLANT_ANIM_TIMING_COUNT ((int)(sizeof(PLANT_ANIM_TIMINGS) / sizeof(PLANT_ANIM_TIMINGS[0])))

#endif
