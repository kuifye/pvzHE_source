#ifndef BATTLE_ACTIONS_H
#define BATTLE_ACTIONS_H
#include "battle_internal.h"
#include "orig/td_level.h"

/* 玩家「动作」层：把输入意图（移动光标、种植、铲除、收阳光、收卡）翻译成
 * 对 Game 世界的修改。与 battle_input.c 的区别：input 负责「采样按键/触摸」，
 * actions 负责「执行语义」。两者通过 BattleActions 上下文解耦。 */

/* 作弊钩子（由 debug_cheat 提供，可整体移除而不影响正常玩法）。 */
/* v303：种下这张卡后结算「科技阳光」降价池（全息向日葵产出）。
 * 定义在 battle.c，调用点只有本文件的 plant_consume_card()。 */
void battle_tech_discount_spend(const Seed *sd);

typedef struct {
    int (*cheat_sun_free)(void);     /* 阳光无限 */
    int (*cheat_no_cd)(void);       /* 卡片无冷却 */
    int (*cheat_hp_multiplier)(void);/* 植物血量倍率（返回倍率，0 表示不生效） */
} BattleActionRules;

/* 一次动作操作的上下文：世界、关卡配置、作弊规则。 */
typedef struct {Game *world;const TowerDefenseLevelConfig *level;const BattleActionRules *rules;int preview, preview_seed;} BattleActions;

/* v129：魅惑僵尸卡落地的钩子。动作层不直接依赖 battle.c 的全局 Game，
 * 由 battle_set_seeds() 挂上；未挂时僵尸卡放置返回失败而不是崩。 */
typedef int (*BattleSpawnAllyFn)(Game*, int ztype, int row, int col);
extern BattleSpawnAllyFn battle_actions_spawn_ally;

/* ---- v91 加农炮手动开火 ------------------------------------------------
 * 动作层只管「选炮 / 选落点 / 取消」，真正发射由植物层完成。这里用钩子做
 * 依赖反转：battle.c 开局把 battle_plants_cannon_fire 挂上来；
 * 动作层不需要链接 battle_plants.c（host 差分探针也就不必拖进弹道依赖）。
 * 未注册（钩子为 NULL）时 cannon_tap 直接返回 0，行为与改动前完全一致。 */
typedef int (*BattleCannonFireFn)(Game*,int row,int col,int slot,int trow,int tcol);
extern BattleCannonFireFn battle_actions_cannon_fire;
/* v170：像素落点版开火钩子（落点与格子解耦，触屏 / 鼠标走这个）。 */
typedef int (*BattleCannonFirePxFn)(Game*,int row,int col,int slot,float tx,float ty);
extern BattleCannonFirePxFn battle_actions_cannon_fire_px;

/* 光标格确认：先收光标附近的掉落物，再试着种下手里那张卡。
 * 返回 1 = 这一下被消费（收到东西或种下）；0 = 什么都没发生。 */
int  battle_actions_cursor(BattleActions*);
int battle_actions_pick_for_cell(BattleActions*, int row, int col);
int battle_actions_can_plant(const Game*,const TowerDefenseLevelConfig*,int row,int col,int sun_free);
/* 在 (row,col) 试着种下手里的卡（原作 PacketPlant）。
 * 成功返回 1 并自动交出焦点（ClearCursor），失败返回 0 且不动焦点。 */
int  battle_actions_plant(BattleActions*,int row,int col);
/* 放下手里的卡（种下 / 种不下 / ○ / 换工具 / 拿铲子时调用）。 */
void battle_actions_clear_focus(Game*);
int  battle_actions_dig(BattleActions*,int row,int col);                     /* 铲除 (row,col) 处的植物，成功返回 1 */
/* v143：铲子悬停 / 拖选共用的「这一格会被铲掉的是哪一株」查询。
 * 与 battle_actions_dig() 同一套优先级（绘制层逆序 + 两格植物右半格）；
 * 渲染层据此只给这一株加高亮，输入层据此跳过空格不刷拒绝音。
 * 返回 NULL 表示该格铲不到东西；纯查询，不修改世界。 */
const Plant *battle_actions_shovel_plant_at(const Game*,int row,int col);
void battle_actions_collect_all(BattleActions*);                            /* 一键收取屏幕上全部阳光 */
int  battle_actions_collect_sun_point(BattleActions*,int x,int y);          /* 收取点 (x,y) 附近的一颗阳光 */
int  battle_actions_collect_packet_point(BattleActions*,int x,int y);       /* 收取点 (x,y) 处的种子卡 */
int  battle_actions_collect_coin_point(BattleActions*,int x,int y);         /* v74 收取点 (x,y) 处的金币/钻石 */
/* 点草坪某格：未瞄准时尝试选中已装填的加农炮；瞄准时该格作为落点发射。
 * 返回 1 = 这次点击已被 cannon 语义消费（调用方不要再种植）；0 = 照旧种植。
 * 只按格判定（键盘 / 拖放落点这类已经有格号的场合）。 */
int  battle_actions_cannon_tap(BattleActions*,int row,int col);
/* 触摸版：像素进、按格 + 炮身矩形取本体。炮身贴图比两格足迹宽、顶部也高出
 * 一格，点在边缘时按格算会落到邻格 —— 用这个入口才不会「点半边没反应」。 */
int  battle_actions_cannon_tap_at(BattleActions*,int sx,int sy);
/* v170：像素落点触摸入口 —— 抬手像素直接作为落点（与格子解耦，可落在两格
 * 之间 / 草坪边缘外）。row/col 只用于「再点炮本体 = 取消」的命中判定。 */
int  battle_actions_cannon_tap_px(BattleActions*,float sx,float sy);
/* 收掉瞄准态（选卡 / 拿铲子 / ○ / 再点自己）。 */
void battle_actions_cancel_cannon(BattleActions*);
/* v84：关卡预置植物（原作 PrePlantEntity / 预置障碍）。
 * 开局在这些格子直接长出植物或占格障碍，不需要玩家种植。 */
void battle_actions_preplant(Game*,int type,int row,int col);
/* v164：强制落位（无视「南瓜壳必须有宿主」这条限制），返回 1 = 种成功。
 * 只为「炮的落点自己长出植物」这类原作行为准备：
 *   PumpkinCannonExplode -> Plant("PlantPumpkin")   落点没打到僵尸时补一个南瓜壳
 *   PotatoCobCannonExplode -> Plant("PlantSunMine") 落点没打到僵尸时改种阳光雷
 * 这两处种出来的都是孤壳/孤立地雷，走 preplant 会被 SURROUND 槽的宿主检查
 * 丢弃，所以单独开这个入口；玩家主动种植仍然走 pb_can_place()。 */
int  battle_actions_plant_forced(Game*,int type,int row,int col);
/* v304：覆盖式落位 —— 目标槽上已有植物也直接换掉，不跑旧株的亡语 / 死亡音
 * （plant_place_init 是 memset 重建）。目前只有宝石炸弹的「原地长出宝藏
 * 树桩」用它：用户口径的「原地」就是宝石炸弹自己那一格。 */
int  battle_actions_plant_replace(Game*,int type,int row,int col);
void battle_actions_apply_preplants(Game*,const char *level_name);
int  battle_actions_preplant_blocker(const char *name, float *hp, int *kind);

/* 排山倒海（MiniGames_Level11_1..5）：判断 (r,c) 还能不能再长一株同种植物。
 * 克隆落位与渲染层的整列虚影共用这一条判据 —— 有虚影就等于真能种。 */
int  battle_actions_paishan_clonable(const Game*,const TowerDefenseLevelConfig*,
                                     int type,int row,int col);

#endif
