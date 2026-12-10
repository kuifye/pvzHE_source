/* battle_izm.h —— v193 解谜页「我是僵尸」(IZM，扮演僵尸方)
 *
 * 【原作依据】resources/pvz_src/TowerDefenseBattleProcessIZM.cs
 *   GameInit()          PreSpawn.Packet[] 铺好关卡预置植物阵；Brain feature
 *                       按 lineUse 每行在最左端生成一个脑子
 *   _Input / PacketPick 玩家用「脑子」（内部仍是 sunNum 账户）买僵尸卡，
 *                       PacketPickControl 限制僵尸卡只能放在分界列 stripeRow
 *                       右侧（cell.gridPos.X > stripeRow）
 *   ZombieEnterHouse()  僵尸走到最左端**不是判负**，而是吃掉该行脑子
 *                       （brain.Destroy() + "Chomp"），随后淡出移除
 *   IZombieEatBrain()   v276 补：脑子是**可啃目标**，僵尸要停在它前面啃
 *                       2.8s（70 次 x 4 tick）才消失，不是到边就没
 *   CheckFinal()        还有存活脑子 -> false；吃光 -> true（胜利）
 *   CheckFail()         买不起任何一张卡 + 场上僵尸全灭 + 无待收掉落物 -> 判负
 *
 * 关卡数据（v274：原版 9 关 + 无尽，含初始脑子 150 / 分界列 / 预设僵尸卡 /
 * 预置植物阵）见 orig/td_izm_levels.h；费用表与原版随机布阵规则见 .c。
 *
 * 【植物侧两条硬规则（v197，逆向逐行核对，别搞错）】
 *  1) PuzzleShaderComponent.cs：IZM 关卡里**每一株植物**都挂解谜 shader。
 *     RefreshConfiguration() 仅在 IsIzmMode() 为真时给 sprite group 置
 *     shaderParameter="puzzle"；ShaderEffectComponent.cs 映射到
 *     EFFECT_PUZZLE=1<<6，ShaderTowerDefenseCharacter.gdshader 的 fragment 里
 *         const vec4 puzzleColor = vec4(0.81, 0.74, 0.5, 1.0);
 *         COLOR *= puzzleColor;
 *     即整株乘一层米黄/做旧色，不是普通植物那样原色渲染。
 *     同时 freezeInIzmIdle=true：IdleEntered() 把 timeScale 置 0，待机动画定格；
 *     能力计时靠 GetTimerTimeScale(advanceDuringPuzzleIdle:true) 单独补回。
 *     → 移植见 battle_render.c 的 IZM_PUZZLE_TINT 与 battle_plants.c 的
 *       idle visual_time 冻结（攻击动作仍照常播，不能连开火动画一起冻）。
 *  2) ProduceComponent.cs:333-341：IZM 下 PhysicsProcessValidated **直接 return**，
 *     根本不走 ProcessTimedProduction —— 向日葵/阳光菇之类不会自己定时产阳光。
 *     改走 ProcessHealthProduction：满血按 healthProductionSegments=6 分段，
 *     **每被僵尸啃掉一段血**就产一次 sunNum 的掉落物；植物被啃死时
 *     FlushAuthoritativePreDestroyProduction() 把剩余段一次性补齐。
 *     ProduceAtConfiguredPositions() 里 isBaseIZM → SunDropKind.BrainSun，
 *     掉落物需玩家点击收集才进脑子账户（BrainSunDropItemHandler.cs）。
 *     → 移植见 battle_izm.c::izm_tick()，battle_plants.c 只加一道 IZM 早退。
 *
 * 【移植口径与有意的简化】
 *  · 玩家放的僵尸就是**普通僵尸**（向左吃预置植物），不是 v129 的魅惑友军卡；
 *    battle.c 在 IZM 关把 battle_actions_spawn_ally 换挂成不翻阵营的版本。
 *  · 脑子货币直接复用 world->sun（与 HUD / 卡槽扣费同一账户），避免两套经济。
 *  · BrainSun 掉落物复用 Sun 池，只在渲染上换成原作 SunBrain.png；
 *    收集入账走现成的 world->sun += value，不另起一套经济。
 *  · 原作 CheckFail 还检查传送带 / 弹坑复活僵尸，本移植版 IZM 关都没有。
 *  · 开局阵改为原版口径：固定格先钉死，其余按 count 随机铺（列数按关卡、
 *    坚果/火炬只进最右 3 列），每次进关阵形都不同，见 izm_place_random()。
 */
#ifndef BATTLE_IZM_H
#define BATTLE_IZM_H

#include "battle_internal.h"
#include "orig/td_izm_levels.h"

/* 原作 ProduceComponentDefinition.healthProductionSegments 默认 6：
 * 满血切成 6 段，hp 每跨过一段线就掉一次 BrainSun。 */
#define IZM_HEALTH_SEGMENTS 6
/* 解谜 shader 的 puzzleColor = vec4(0.81,0.74,0.5,1)（见文件头）。
 * vita2d 没有 fragment shader，改用等价的逐通道乘法 tint：
 * 0.81*255≈207 / 0.74*255≈189 / 0.5*255≈128。 */
#define IZM_PUZZLE_R 207
#define IZM_PUZZLE_G 189
#define IZM_PUZZLE_B 128
/* v276 脑子（原作 GRIDITEM_IZOMBIE_BRAIN）作为可啃目标的时间口径：
 *   mGridItemCounter=70，Zombie::CheckIfPreyCaught() 每 TICKS_BETWEEN_EATS(4)
 *   tick 调一次 IZombieEatBrain() 减 1（100Hz）-> 70 x 0.04s = 2.8 秒吃完；
 *   AnimateChewEffect() 每次咬合把 mTransparentCounter 顶到 25，UpdateBrain
 *   每 tick 减 1 -> 0.25 秒线性淡出的叠加白（渲染层要用）。 */
#define IZM_BRAIN_EAT_SEC   2.8f
#define IZM_BRAIN_FLASH_SEC 0.25f

/* 开局判负宽限：给玩家时间看清局面、放下第一只僵尸，避免空场瞬判。 */
#define IZM_FAIL_GRACE_SEC  1.5f
/* ColdDownUse=true 的关卡，放完一张卡后的冷却（原作按卡配置，这里统一值）。 */
#define IZM_CARD_CD_SEC     5.0f

/* 与 battle_vase.h / battle_hammer.h 的 VaseEffects / HammerEffects 同一手法：
 * 模块不反向依赖 battle.c 的 static 函数，由 battle.c 注入能力。 */
typedef struct {
	/* 落一株预置植物：type 是 TD_PLANTS 的 1-based 下标（battle_actions_preplant）。 */
	void (*spawn_plant)(Game *world, int type, int row, int col);
} IzmEffects;

/* 关卡名 -> 数据表行；izm_is_mode 同时置 world->izm_mode 的判定依据。 */
const IzmLevel *izm_level(const char *name);
int  izm_level_index(const char *name);
int  izm_is_mode(const char *name);

/* 配置名 -> 表下标。植物返回 1-based（0 = 找不到），僵尸返回 0-based。 */
int  izm_plant_type(const char *name);
int  izm_zombie_type(const char *name);

/* battle_start 里调用：铺预置植物、装预设僵尸卡槽、初始化脑子与脑子货币。 */
void izm_init_level(Game *world, const char *level, const IzmEffects *fx);

/* 僵尸卡落点校验：必须在分界列右侧（原作 cell.gridPos.X > stripeRow）。 */
int  izm_can_place(const Game *world, int row, int col);

/* 僵尸走到最左端：吃掉该行脑子并移除僵尸（不判负）。
 * v276 起这条路只剩「不啃东西的类型」兜底（巨人/车类/飞行/被魅惑），
 * 会啃的僵尸在到这儿之前就被 izm_brain_reach() 拦下来啃完了。 */
void izm_on_zombie_house(Game *world, Zombie *z);
int  izm_brain_alive(const Game *world, int row);

/* ---- v276：脑子作为可啃目标 ------------------------------------------
 * 原作 Lawn/Challenge.cpp:4918 IZombieGetBrainTarget() + :4965 IZombieEatBrain()：
 * 僵尸的攻击矩形够到最左端的脑子（aZombieRect.mX <= 20）就开始啃，
 * 每 4 tick 扣 1 点（总量 70 → 2.8s），扣完播 SOUND_GULP 并 Destroy，
 * 该行脑子才算「被吃掉」。不是走到房子那条线就凭空消失。 */
float izm_brain_cx(void);                              /* 脑子屏幕中心 x（渲染同源） */
int   izm_brain_reach(const Game *world, const Zombie *z);  /* 本帧够不够得着脑子 */
int   izm_eat_brain(Game *world, Zombie *z, float dt);      /* 啃一口，返回 1 = 正在啃 */
void  izm_brain_flash_hit(Game *world, int row);            /* 咬合拍：脑子闪白 */

/* 每帧：递减判负宽限；按血量分段产 BrainSun 掉落物（不直接入账），
 * 植物被啃死时补齐剩余段。绝不在这里给 world->sun 加钱。 */
void izm_tick(Game *world, float dt);

/* 胜负：吃光每行脑子 = 胜；买不起任何卡 + 场上无僵尸 + 无待收掉落物 = 负。 */
int  izm_win(const Game *world);
int  izm_check_fail(const Game *world);

/* v274 无尽（IZM_LevelEndless）：
 *   izm_endless()    本关是不是无尽；是的话 izm_win() 只代表「这一轮清了」，
 *                    结算层不能直接判胜。
 *   izm_next_stage() 整盘重来：清植物/僵尸/掉落物、脑子铺满、钱回 150、
 *                    卡冷却清零，再按 izm_stage 生成下一轮阵型。
 *                    （原作每轮重跑一次 Board::InitLevel + IZombieInitLevel） */
int  izm_endless(const Game *world);
void izm_next_stage(Game *world);
/* 无尽关清掉第一轮的一次性标记（取走即清零），供 app 层记通关徽章。 */
int  battle_izm_take_first_clear(void);

#endif /* BATTLE_IZM_H */
