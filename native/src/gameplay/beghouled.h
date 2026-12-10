/* beghouled.h —— 宝石迷阵（原版 Beghouled / Beghouled Twist）纯逻辑层
 *
 * 依据：PVZ-XPLAT-main/src/Lawn/Challenge.cpp（原版逆向重实现）
 *   Challenge.h:9-14          棋盘 8x5 / 胜利分 75
 *   :985-1017  BeghouledPickSeed            6 种宝石，逐格排除会造成三连的种类
 *   :643-664  BeghouledIsValidMove         试交换，必须真的能凑出三连
 *   :838-905  BeghouledScore               每处匹配 +1 分，阳光个数 = len-2+连锁，
 *                                          >=5 连再 +2，钳到 1..5，每个 25 阳光
 *   :908-970  RemoveMatches / *MatchLength / BoardHasMatch
 *   :768-801  FallIntoSquare / MakePlantsFall
 *   :1071-1121 PopulateBoard / CheckForPossibleMoves（无解重填 2 次）
 *   :1544-1623 UpdateBeghouled（1500cs 提示、500cs 无解自动洗牌）
 *   :2108-2140 CheckStuckState / ZombieAtePlant（弹坑）
 *   :3526-3661 PacketClicked / Shuffle / ClearCrater
 *   Plant.cpp:5050-5068       洗牌 100 / 清坑 200 / 三种升级 1000·500·250 阳光
 *
 * 这一层不依赖 vita2d / 平台头，可以在 PC 上直接 gcc 编译做单元测试
 * （tools/check_beghouled_logic.c）。渲染与输入在 scenes/scene_beghouled.c。
 *
 * 与杂交版无关：td_minigame_levels.h 的 [18]/[19]「宝石迷阵」是 42 波
 * 战斗关卡，不是这个玩法，本模块完全不读那张表。
 */
#ifndef BEGHOULED_H
#define BEGHOULED_H

#include <stdint.h>

#define BGH_COLS 8
#define BGH_ROWS 5
#define BGH_KINDS 6
#define BGH_WIN_SCORE 75

/* 工程接入：小游戏页 tab0 的 index 18/19（td_mode_levels.h 的
 * 「宝石迷阵 1 / 2」）。app_enter_minigame() 用这两个下标直接进本场景。 */
#define BGH_MINIGAME_INDEX_SWAP  18
#define BGH_MINIGAME_INDEX_TWIST 19

#define BGH_COST_REPEATER 1000
#define BGH_COST_FUME      500
#define BGH_COST_TALLNUT   250
#define BGH_COST_SHUFFLE   100
#define BGH_COST_CRATER    200

/* 原版以 100cs 为单位的计数器换算到秒（游戏主循环 100Hz）。 */
#define BGH_HINT_SEC      15.0f   /* 1500 -> BeghouledFlashAMatch */
#define BGH_STUCK_SEC      5.0f   /*  500 -> 无解自动洗牌 */

#define BGH_NONE   (-1)  /* 空洞，待下落/补充 */
#define BGH_CRATER (-2)  /* 弹坑：僵尸吃掉植物后留下的死格 */

#define BGH_EV_MATCH   0x01
#define BGH_EV_BAD     0x02
#define BGH_EV_SHUFFLE 0x04
#define BGH_EV_WIN     0x08
#define BGH_EV_ZOMBIE  0x10
#define BGH_EV_BUY     0x20

enum {
	BGH_MODE_SWAP = 0,   /* 宝石迷阵 1：拖动/点击相邻两格交换（Beghouled） */
	BGH_MODE_TWIST = 1   /* 宝石迷阵 2：点 2x2 顺时针旋转（Beghouled Twist） */
};

enum {
	BGH_PHASE_IDLE = 0,
	BGH_PHASE_SWAP,      /* 交换/旋转动画 */
	BGH_PHASE_CLEAR,     /* 消除闪 */
	BGH_PHASE_FALL,      /* 下落 + 补齐 */
	BGH_PHASE_NO_MOVES,  /* 无解，等自动洗牌 */
	BGH_PHASE_WIN
};

enum {
	BGH_BUY_REPEATER = 0,
	BGH_BUY_FUME,
	BGH_BUY_TALLNUT,
	BGH_BUY_SHUFFLE,
	BGH_BUY_CRATER,
	BGH_BUY_COUNT
};

typedef struct {
	int8_t gem;         /* 0..BGH_KINDS-1 / BGH_NONE / BGH_CRATER */
	int8_t fall_rows;   /* 本轮从上方几格落下（渲染插值用） */
	int8_t swap_dx;     /* 本轮从 (x-dx,y-dy) 滑过来（渲染插值用） */
	int8_t swap_dy;
	float hp, attack_t, fire_t;
	uint8_t flash;      /* 提示 / 消除闪标记 */
} BghCell;

#define BGH_ENEMIES 32
#define BGH_SHOTS 160
typedef struct { int used,row,kind,eating; unsigned generation; float x,hp,armor,slow,anim,dead; } BghEnemy;
typedef struct { int used,kind; float x,y,vx,vy,life; } BghShot;
typedef struct {
    BghEnemy enemy[BGH_ENEMIES];
    BghShot shots[BGH_SHOTS];
    float combat_t,spawn_t,mower_x[BGH_ROWS];
    int mower[BGH_ROWS],lost,spawn_count;
    unsigned generation;
	int mode;
	BghCell cell[BGH_COLS][BGH_ROWS];

	int score;              /* 已完成的匹配数，达到 BGH_WIN_SCORE 通关 */
	int sun;                /* 阳光（原版是落地阳光币，这里直接入账） */
	int matches_this_move;  /* 同一步内的连锁序号，决定额外阳光 */
	int upgrades[3];        /* 双发 / 忧郁菇 / 高坚果 三种宝石升级 */
	int craters;
	int total_moves;
	int win;

	int phase;
	float phase_t;          /* 当前相位剩余秒 */
	float phase_len;        /* 当前相位总长，供渲染算 0..1 进度 */
	float idle_t;           /* 距上次有效操作的时间 */
	float hint_t;           /* 提示剩余显示时间 */
	float bad_t;            /* 非法操作反馈剩余时间 */

	int hint_on;
	int hint_x1, hint_y1, hint_x2, hint_y2;  /* twist 时只用 x1/y1（2x2 左上角） */
	int sel_set, sel_x, sel_y;
	int bad_x, bad_y;

	uint32_t rng;
	int ev;                 /* 本帧事件位，见 BGH_EV_* */
	int ev_gems;            /* 本帧消除格数 */
	int ev_suns;            /* 本帧产生阳光数 */
} BghState;

void bgh_init(BghState *s, int mode, uint32_t seed);
void bgh_update(BghState *s, float dt);

/* 玩家操作：返回 1 = 有效（会触发消除），0 = 非法（有反馈）。 */
int bgh_try_swap(BghState *s, int x1, int y1, int x2, int y2);
int bgh_try_twist(BghState *s, int x, int y);
int bgh_buy(BghState *s, int item);
void bgh_hint_now(BghState *s);

/* 查询（渲染 / 单测用） */
int bgh_cell_gem(const BghState *s, int x, int y);
int bgh_has_possible_move(BghState *s);
int bgh_board_has_match(BghState *s);
int bgh_cost(int item);
/* bgh_gem_plant 返回 saveName（"PlantPuffShroom" 等），供 plant_sprite_draw()
 * 直接命中已有的 plants_anim idle 帧；bgh_gem_card 供已有的卡面图集。
 * 已删除 v159 初版的程序色值函数：不再用程序色块伪造宝石素材。 */
const char *bgh_gem_plant(int gem, const int upgrades[3]);
const char *bgh_gem_card(int gem, const int upgrades[3]);
const char *bgh_gem_label(int gem, const int upgrades[3]);  /* 仅缺素材诊断 */

#endif
