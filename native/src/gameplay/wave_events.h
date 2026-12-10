/* wave_events.h —— 波次事件运行时（v162）
 *
 * 数据来自 orig/td_wave_events.h（tools/gen_wave_events.py 从 pck 全库生成）。
 * 覆盖原作 8 类非出怪事件：MapChange / TipsPlay / RuneStorm / CoralTrioSpawn /
 * CreateProtal / ChangeProtalPos / CurrentMapFunctionExecute / CurrentMapUseStripe。
 * 触发点在 battle_wave.c（发波时），持续效果在 battle.c 的帧循环里推进。
 *
 * v162：传送门单独走 orig/td_portal_levels.h（tools/gen_portal_levels.py），
 * 因为 gen_wave_events.py 只扫 Wave[i].Event，漏掉 EventStart/EventReady 的
 * CreateProtal，而「保护传送门」三关的门全在开局事件里。现在支持多对门、
 * 开局/波次开门、changeTime 自动换位、Event ChangeProtalPos、僵尸与 Bullet
 * 传送、原作 AdobeAnimate 三段动画与 Portal.mp3 音效。
 */
#ifndef WAVE_EVENTS_H
#define WAVE_EVENTS_H

#include "battle_wave.h"     /* BattleWaveEffects */
#include "battle_plants.h"   /* BattlePlantEffects */
#include "orig/td_wave_events.h"

/* 每局开始调用：清掉模块内的地图覆盖与弹丸传送 guard。
 * Game 里的事件字段、portals[] / portal_count / portal_level_inited 由
 * battle_start 的 memset(&g) 负责清零。 */
void wave_events_reset(void);

/* 第 wave 波发出时执行一次性事件（只设置状态，结算放 tick）。 */
void wave_events_fire(Game *g, const TowerDefenseLevelConfig *lv, int wave,
                      const BattleWaveEffects *fx);

/* 每帧推进：提示倒计时、符文风暴每秒结算、三人组 2 秒延迟出怪、传送门换位与弹丸换行。 */
void wave_events_tick(Game *g, const TowerDefenseLevelConfig *lv, float dt,
                      const BattleWaveEffects *fx,
                      const BattlePlantEffects *pfx);

#endif /* WAVE_EVENTS_H */
