#ifndef BATTLE_INPUT_H
#define BATTLE_INPUT_H
/* battle_input.h —— 战斗输入采样：把按键/触摸帧转成「种植/收阳光/重开」意图。 */
#include "battle_actions.h"
#include "battle.h"

/* 一帧输入。tap/rel 是「按下 / 抬起」这一帧的边沿事件，holding/hold_*
 * 是手指当前仍在屏上时的实时位置——拖放（把卡拖到草坪、把炮拖到落点）
 * 要靠这三者区分「点一下」和「按住拖过去松开」。 */
typedef struct {
    unsigned int pressed, held;
    int tap, tap_x, tap_y;          /* 本帧新按下触摸 */
    int holding, hold_x, hold_y;    /* 手指仍按在屏上（含本帧） */
    int released, rel_x, rel_y;     /* 本帧抬起 */
    int pointer_x, pointer_y;       /* v134 指针实时位置（PC 未按下也有效） */
    int pointer_valid;
    int collect_sun;              /* one-shot gesture/button action; never a card-cycle key */
} BattleInputFrame;
typedef struct {
    unsigned int start,square,up,down,left,right,ltrigger,rtrigger,cross,circle;
} BattleInputButtons;
typedef struct {
    const BattleInputButtons *buttons;
    int (*repeat)(unsigned int);
    BattleActionRules rules;
} BattleInputServices;
enum {BATTLE_INPUT_TICK=-1,BATTLE_INPUT_RESTART=-2};
/* Mutates interaction state; scene lifetime and simulation stay with caller. */
int battle_input_update(Game*,const TowerDefenseLevelConfig*,float dt,
                        const BattleInputFrame*,int *hp_mult,const BattleInputServices*);
#endif
