/* battle_hammer.h —— v167「锤僵尸」小游戏（打地鼠式）
 *
 * 【原作依据】resources/pvz_src/TowerDefenseHammerMode.cs
 *   _Input()           : 每帧把锤子挪到鼠标位置（hammer.GlobalPosition =
 *                        GetGlobalMousePosition()）；按下 Press 时
 *                        AudioPlay("Swing") + SetAnimation("WhackZombie",
 *                        loop:false, 0.1)，然后 Attack()
 *   Attack()           : 先试修弹坑（TryRepairCraterAtMouse）；以锤子为中心
 *                        取 40x80 的矩形（AabbShapeUtil.RectFromCenter），
 *                        逐个检查相交角色：
 *                          · 已在 checkCharacterList 里   -> return（一套动画只打一批）
 *                          · isRise / TowerDefenseGravestone -> continue
 *                          · IsIZM2Mode() != (camp==PLANT) -> continue（本关只打僵尸）
 *                          · PlayHammerHitEffect() -> AudioPlay("Bonk")
 *                          · num = 400，若 HasAnyArmor 则 min(400, armorList[0].hitPoints)
 *                          · Hurt(num)；若 Hurt 返回 0 且本体血量 > hitpointsNearDeath
 *                            -> return（只削了护甲，不秒杀）
 *                          · 10% 概率掉 3 个 25 阳光（GRAVITY，
 *                            初速度 (-50..50, -400)）
 *                          · Destroy()，return（**一次只打中一只**）
 *   AnimeCompleted()   : 播完回 Idle
 *   关卡侧：MODE_GROUPS_TAB0 第 11 组「锤僵尸」48..50，共 3 关，对应
 *           MiniGames_Level14_1/2/3；这三关的 Wave.Event[] 全是
 *           GravestoneCreateRandom + GravestoneSpawnZombie（僵尸从墓碑里钻出来）。
 *
 * 【移植口径】
 *  · 锤子位置用屏幕坐标（与僵尸 z->x、cell_bottom(row) 同一坐标系）。
 *  · 命中盒沿用原作 40x80（经 S() 换算成屏幕像素），僵尸盒同尺寸、脚底对齐
 *    cell_bottom(row)，两盒相交即命中。
 *  · 判定时刻放在 HAMMER_HIT_AT（≈0.12s，锤子下落到中段）而不是原作那样
 *    「按下后等一个 physics frame 立刻判」—— 否则动画还没砸下去僵尸就没了。
 *    命中结算读的是挥到中段那一刻的**实时指针位置**（锤子始终跟随手指），
 *    所以视觉与判定永远一致。
 *  · 原作 Destroy() 是瞬时消失，这里改走移植版统一的死亡演出
 *    （battle_damage_start_death），顺带复用掉币 / 死亡音。
 *  · v277 伤害口径：一锤最多削「一层甲的当前剩余值」（num = min(400, armor)），
 *    只有真打到本体才 Destroy。所以普通僵尸（无甲、本体 200）一锤死；
 *    路障（甲 370）第一锤打掉路障、第二锤打死；铁桶（甲 1100）三锤削完甲、
 *    第四锤才打死 —— 与原版一致，不再「打什么都秒杀」。
 */
#ifndef BATTLE_HAMMER_H
#define BATTLE_HAMMER_H

#include "battle_internal.h"

/* v181：原版挥锤极快——几乎 0.2s 一挥；旧版 0.68s 几乎一秒一挥，手感发黏。
 * 把整段挥锤（含动画）压到 0.20s，挥完即归零、可立刻接下一锤。
 * v277：用户要求「再快 100%」——整段挥锤再砍一半到 0.10s（10 锤/秒）。
 * 渲染按 hammer_t / HAMMER_STRIKE_SEC 取帧（见 draw_hammer_cursor），
 * 所以动画帧条会自动跟着 2 倍速播完，不用另外调帧率。 */
#define HAMMER_STRIKE_SEC 0.10f
/* 命中结算放在挥锤中段（≈60% 处，约 0.06s），与「锤子下砸到僵尸」的观感同步。
 * 必须 < HAMMER_STRIKE_SEC。 */
#define HAMMER_HIT_AT     0.06f
/* 原作 Attack() 里的 double num = 400.0。 */
#define HAMMER_DAMAGE     400.0f
/* 原作 RectFromCenter(pos, (40,80))：全尺寸 40x80 世界单位。 */
#define HAMMER_BOX_W      S(40.0f)
#define HAMMER_BOX_H      S(80.0f)
/* 掉阳光：原作 GD.Randf() < 0.1 -> 3 个 25。 */
#define HAMMER_SUN_CHANCE 10u
#define HAMMER_SUN_NUM    3
#define HAMMER_SUN_VALUE  25
/* 本体血量低于满血的这个比例就视为「濒死」，一锤带走
 * （近似原作 config.hitpointsNearDeath）。 */
#define HAMMER_NEAR_DEATH 0.25f

/* 需要 battle.c 提供的能力（避免 battle_hammer.c 反向依赖 battle.c 的
 * static 函数，与 battle_vase.h 的 VaseEffects 同一手法）。 */
typedef struct {
	/* 生成僵尸；返回槽位下标，失败 -1。 */
	int (*spawn_zombie)(int type, int row, float x);
	/* 对僵尸造成伤害。返回值沿用原作 `Hurt(num) > 0.0` 的语义：
	 * 1 = 这一锤真的吃到了**本体血**（或本体已到濒死线）→ 调用方 Destroy；
	 * 0 = 只削掉一层护甲，本体一点没掉 → 不 Destroy，还得再砸。
	 * v277：原来用「护甲有没有被打光」反推穿透，导致路障（护甲 370、
	 * 一锤 370 刚好打光）被一锤带走；现在改看本体血量前后差。 */
	int (*hurt)(Zombie *z, float dmg);
	/* 原作 Destroy()：立即消灭（移植版改走死亡演出）。 */
	void (*kill)(Zombie *z);
	/* 随机数，用于掉阳光的 10% 判定与横向抖动。 */
	unsigned int (*random)(void);
} HammerEffects;

/* 这个关卡名是不是锤僵尸关（MiniGames_Level14_1/2/3）。 */
int hammer_is_mode(const char *name);

/* 开局铺碑：原作把开场那批墓碑挂在 EventInit / EventReady / EventStart
 * 三个不同阶段（三关各不相同），数据见 orig/td_hammer_levels.h。
 * 这三关 Wave.Spawn 全空、僵尸全靠 GravestoneSpawnZombie 从碑里冒出，
 * 所以必须在第一波之前把碑铺好。random 为 0 时按行列顺序铺。 */
void hammer_prepare(Game *world, const char *level, unsigned int (*random)(void));

/* 锤子跟随指针：只更新位置，不挥。 */
void hammer_aim(Game *world, float x, float y);

/* 按下起锤：播 Swing + WhackZombie。返回 1 = 真的挥了（不在挥锤中、
 * 关卡是锤僵尸关、战斗进行中）。 */
int hammer_strike(Game *world, float x, float y, const HammerEffects *fx);

/* 每帧推进：到 HAMMER_HIT_AT 结算一次命中，走完 HAMMER_STRIKE_SEC 收锤。 */
void hammer_tick(Game *world, float dt, const HammerEffects *fx);

/* 正在挥锤（渲染据此播 WhackZombie 帧条）。 */
int hammer_swinging(const Game *world);

/* 渲染用：锤子当前屏幕坐标。无锤时回退到光标格中心。 */
void hammer_pos(const Game *world, float *x, float *y);

/* 本关累计命中数（调试 / 结算显示用）。 */
int hammer_hit_count(const Game *world);

#endif /* BATTLE_HAMMER_H */
