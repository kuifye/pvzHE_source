/*
 * debug_cheat.h —— 作弊/调试面板（独立模块，可整体移除）
 *
 * ============================================================================
 *  【移除指引】正式移植版删除本功能时，只需：
 *    1) 删除 native/src/debug_cheat.c 与 native/src/debug_cheat.h
 *    2) 在 native/CMakeLists.txt 里删掉 debug_cheat.c 那一行
 *    3) 在 native/src/battle.c 里删掉标记为 [CHEAT] 的调用（搜 "CHEAT" 即可定位）
 *    4) 在 native/src/app.c / scene_select.c 里删掉标记为 [CHEAT] 的调用
 *    5) 把 DEBUG_CHEAT_ENABLED 改成 0（保留空实现也行）
 *  核心玩法逻辑（种植/射击/弹道/护盾/漂浮）不依赖本模块，可独立保留。
 * ============================================================================
 *
 * 功能（仅管理员可开启，默认全部关闭）：
 *   - 无限阳光：种植不扣阳光
 *   - 植物血量 x10：种植时血量 ×10，切换时对场上已有植物也立即生效
 *   - 关卡全开：选关界面不再有「未解锁」（不用先打通前面的关）
 *   - 植物全开：绕过植物解锁进度，仍需满足当前关卡卡池
 *   - 植物无 CD：种完立刻恢复可种，卡片不刷冷却遮罩
 *   - 显示僵尸名字：僵尸血条上直接写关卡里的真实类型名（如
 *     ZombieBalloonCone），方便确认刷怪类型对不对
 *   - 调试渲染（v135，默认全部关闭；原作没有这些 UI，只在调试时按需打开）：
 *       · 显示选中格子框：草坪光标的黄色格子框
 *       · 打开植物、僵尸血量：植物 / 僵尸头顶血条（v136 合并为同一项，
 *         默认「已关闭」，管理员也不会常驻显示植物血条）
 *       · 大炮装填 UI：CD 进度条 / 就绪绿点 / 瞄准青框 / READY 文字条
 *
 * 按键：
 *   SELECT        打开 / 关闭面板（选卡界面按住 L 再按 SELECT；面板打开时暂停）
 *   上 / 下        选择条目
 *   X 或 △        开 / 关当前条目
 *
 * 【注意】以前 SELECT 在战斗里是「重开本关」，和面板开关撞键：按一下既开面板
 * 又把关卡重开，看起来就像"面板开不了"。现在重开本关改成 □ 键。
 */
#ifndef DEBUG_CHEAT_H
#define DEBUG_CHEAT_H

/* 总开关：改成 0 即为完全关闭（其余代码仍编译但全部不生效） */
#define DEBUG_CHEAT_ENABLED 1

/* 作弊面板里的开关项 */
typedef struct {
	int infiniteSun;      /* 无限阳光 */
	int godMode;          /* 植物生命值翻十倍 */
	int unlockAll;        /* 关卡全开 */
	int unlockPlants;     /* 绕过植物解锁条件；仍遵守关卡卡池 */
    int fullSlots;        /* 临时满卡槽，不写入购买进度 */
	int noCd;             /* 植物无冷却 */
	int showZombieName;   /* 僵尸血条显示真实类型名 */
	/* v135 调试渲染开关：默认全关，关闭时这些 UI 一帧都不画 */
	int showGridCursor;   /* 草坪光标的黄色选中格子框 */
	int showZombieHp;     /* v136/v-：植物 + 僵尸血条共用开关，ON=显示，默认 0=都不画 */
	int showCannonUi;     /* 大炮装填 CD / 就绪 / 瞄准提示 */
	int visible;          /* 面板是否显示 */
} DebugCheatState;

/* 全局状态（单例，模块内维护） */
extern DebugCheatState g_cheat;

/* 初始化（app.c 调一次） */
void debug_cheat_init(void);
int debug_access_allowed(void);

/* 每帧更新：处理作弊面板的输入。
 * 返回值 1 = 本帧输入已被面板吃掉，调用方应**跳过场景 update**
 * （面板开着时等于把游戏暂停，调试时不会误种植、误点卡）。 */
int debug_cheat_update(void);

/* 绘制作弊面板（在 UI 最上层） */
void debug_cheat_draw(void);

/* ---- 供核心逻辑调用的查询（全部内联判定，DEBUG_CHEAT_ENABLED=0 时恒为 0/1）---- */

/* 无限阳光：返回 1 表示不扣阳光 */
int cheat_sun_free(void);

/* 植物血量倍率：10 = 翻十倍，1 = 正常 */
int cheat_hp_multiplier(void);

/* 植物无冷却：返回 1 表示种完立刻可再种 */
int cheat_no_cd(void);

/* 显示僵尸类型名（血条上写名字，且满血也画血条） */
int cheat_show_zombie_name(void);

/* ---- v135 调试渲染开关（默认关；原作没有这些 UI）----
 * 三项彼此独立，可在作弊面板里单独开关。
 * v136/v-：第 2 项同时管植物血条和僵尸血条，面板里叫「打开植物、僵尸血量」
 *   （勾选=显示，默认 OFF）。
 *   cheat_show_hp_bars()  = 纯共用开关，植物血条用它（不受「显示僵尸名字」影响）
 *   cheat_show_zombie_hp() = 共用开关 || 显示僵尸名字（保留旧调试习惯） */
int cheat_show_grid_cursor(void);
int cheat_show_hp_bars(void);
int cheat_show_zombie_hp(void);
int cheat_show_cannon_ui(void);

/* 关卡全开：返回 1 表示所有关卡都当作已解锁 */
int cheat_all_levels(void);
int cheat_all_plants(void);
int cheat_full_slots(void);

#endif /* DEBUG_CHEAT_H */
