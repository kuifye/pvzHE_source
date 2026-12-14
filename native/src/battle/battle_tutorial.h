/* v224：第一章 1-5 的戴夫铲子教程。
 *
 * 抄的是原版（PVZ-XPLAT-main）的状态机，不是另设计一套：
 *   · Lawn/Board.cpp:5833 SetTutorialState()：PICKUP 显示 [ADVICE_CLICK_SHOVEL]
 *     + 箭头指向铲子按钮；DIG 显示 [ADVICE_CLICK_PLANT]；KEEP_DIGGING 显示
 *     [ADVICE_KEEP_DIGGING]；COMPLETED 清提示并让戴夫接着说 2410。
 *   · Lawn/Board.cpp:4469 PickUpTool()：PICKUP 状态下拿起铲子 -> DIG。
 *   · Lawn/Board.cpp:4755：DIG 状态取消拿铲（右键 / ○）-> 退回 PICKUP。
 *   · Lawn/Board.cpp:4218：挖完一株就数一次 Peashooter，还有 -> KEEP_DIGGING，
 *     一株不剩 -> COMPLETED。
 *   · Lawn/CutScene.cpp:1600：戴夫说完 2406（"开始挖吧！"）才进 PICKUP。
 *   · 挖完 -> 2410「现在给你个惊喜……」-> 2412「{SHOW_WALLNUT} 嘿，拿好这个坚果！」
 *     原作 2412 会把坚果塞到戴夫手上；v247 起这里照做（坚果画在他双手上）。
 *
 * 杂交版的差异：1-5 的预置植物不是豌豆射手，而是三株「豌豆向日葵」
 * （orig/td_preplant.h 的 Level1_5 / PlantSunflowerPea），所以完成条件按
 * 豌豆向日葵计数。所有台词与提示语取自杂交版 2.6.1 的 LawnStrings.txt 原文
 * （CRAZY_DAVE_2403~2406 / 2410、ADVICE_CLICK_SHOVEL / CLICK_PLANT /
 * KEEP_DIGGING），没有自己编文案。
 *
 * 只在 Level1_5 且该关还没通关时启用：通关后再打不再弹，等同原作的一次性教学。
 * 整段教程期间不推进战斗世界；铲子阶段仍接收操作。
 * 对话、气泡和展示道具使用独立演出时钟，最后一句结束后才出怪、出卡。
 */
#ifndef BATTLE_TUTORIAL_H
#define BATTLE_TUTORIAL_H

#include "battle_internal.h"

enum {
	BTUT_OFF = 0,
	BTUT_DIALOG_INTRO,   /* 戴夫 2403~2406，四句，点一下一句 */
	BTUT_PICKUP,         /* 「点击拾取铲子！」+ 铲子按钮闪烁 */
	BTUT_DIG,            /* 「点击移除一颗植物！」 */
	BTUT_KEEP,           /* 「一直挖吧，直到你的草坪上没有植物！」 */
	BTUT_DIALOG_DONE     /* 戴夫 2410 + 2412（举起坚果给你看），最后一句点掉才开打 */
};

/* 关卡开场调用（battle_start 里、预置植物落位之后）。
 * level_completed = 该关已通关；shovel_owned = 玩家已持有铲子（v226：1-4 通关才有）。
 * 没铲子时不播 —— 否则 PICKUP 阶段让玩家「点铲子」会一直点不到东西。 */
void battle_tutorial_release_art(void);
void battle_tutorial_begin(const char *level_name, int level_completed, int shovel_owned);

int  battle_tutorial_state(void);
/* Presentation time advances independently while the gameplay world is paused. */
void battle_tutorial_advance_clock(float dt);
int battle_tutorial_blocks_world(void);

/* 对话态：这一帧的输入要被教程吃掉，世界不推进。 */
int  battle_tutorial_dialog_active(void);

/* 点一下（对话推进一句）。 */
void battle_tutorial_tap(void);

/* 铲子拿起 / 放下（输入层 shovel_pickup / shovel_drop 里调用）。 */
void battle_tutorial_shovel_taken(void);
void battle_tutorial_shovel_dropped(void);

/* 铲掉一株之后（battle_actions_dig 里调用）。 */
void battle_tutorial_dig_done(Game *w);

/* 每帧一次：兜住「植物被僵尸啃光」这种非铲除的完成路径。 */
void battle_tutorial_tick(Game *w);
void battle_guide_planted(Game *w);
void battle_guide_picked_sun(void);
int battle_guide_waiting_first_plant(void);

/* 叠加层绘制（在 HUD 之上、全屏演出之下）。 */
void battle_tutorial_draw(const Game *w);
/* 通用戴夫对话绘制；age 是本句话的时间，show_cactus 在手上展示仙人掌。 */
enum { DAVE_DIALOG_EMPTY, DAVE_DIALOG_CACTUS, DAVE_DIALOG_FIRE_MUSHROOM };
void battle_dave_dialog_draw(const char *text, float age, int gift);

#endif
