/* battle.h —— 战斗场景对外接口
 * 战斗内部的网格/植物/僵尸/子弹/阳光/波次全部封装在 battle.c，
 * 上层（app）只看到 start / update / draw 和事件码。
 */
#ifndef BATTLE_H
#define BATTLE_H

#include <stdint.h>
#include "orig/td_level.h"
#include "battle_map.h"   /* 地图模块：battle_map_supported / MapDef 等 */

enum {
	BATTLE_RUNNING = 0,
	BATTLE_WIN,
	BATTLE_LOSE,
	BATTLE_QUIT,     /* 玩家按 START 主动退出 */
    BATTLE_RESTARTED, /* 战斗已重置，上层可重新应用消耗品 */
    BATTLE_SELECT_LEVEL,
    BATTLE_MAIN_MENU,
    BATTLE_PICK_CARDS /* v274：暂停菜单「重新开始」-> 回选卡界面 */
};


/* seeds 为选卡结果（植物 type 数组，1..TD_PLANT_COUNT），可为 NULL 表示全给 */
void battle_start(const TowerDefenseLevelConfig *lv, const int *seeds, int seed_count);
void battle_set_seeds(const int *seeds, int seed_count);
/* v165：清空开局卡组（砸罐子关开局没有卡，卡片只从罐子里出）。 */
void battle_clear_seeds(void);
/* v194 断点续玩：只读返回本局卡组的 PICK_* 编码（长度写进 count）。
 * 返回的指针指向 battle.c 的静态数组，调用方不要 free / 长期持有。 */
const int *battle_seed_cards(int *count);
void battle_set_coin_balance(int64_t coins);
void battle_set_shop_features(uint32_t features);
int battle_current_sun(void);
int battle_place_rake(int sun);
/* v278：本局草耙是否被僵尸踩掉；取走即清零，app 据此扣库存（没踩不扣）。 */
int battle_take_rake_credit(void);
int64_t battle_take_coin_credit(void);
/* v201：本局捡到的巧克力数量，取走即清零（app 累加进存档并提示）。 */
int battle_take_chocolate_credit(void);
/* v201：取走一个待入池的禅境盆栽品种（TD_PLANTS 1-based type）；0 = 没有。
 * app 循环取到 0 为止，再调 zen_place()。战斗层不直接依赖 zen。 */
int battle_take_zen_pot_credit(void);
/* v202：礼盒掉落开关。app 每帧同步「禅境已激活 && 温室有空盆」，
 * 为 0 时掉落表抽到 LOOT_ZEN_PLANT 也不生成实体（原版 CanDropPottedPlantLoot）。 */
void battle_set_zen_loot_enabled(int on);
/* v118：本帧是否有「已点击、正在飞向钱袋、尚未入账」的钱币。 */
int battle_coin_flying(void);
/* v125：拾取事件计数（单调递增），供 app.c 取「本帧点了钱」脉冲。 */
int battle_coin_pick_events(void);

/* 返回 BATTLE_* 事件码；BATTLE_WIN/LOSE 在结算界面按键后返回 */
int battle_update(float dt);
void battle_draw(void);
/* Draw prepared map without advancing gameplay; offset is in world units. */
void battle_draw_entry(float camera_offset, int preview_zombies, float preview_time);

#endif
