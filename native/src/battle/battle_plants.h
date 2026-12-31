#ifndef BATTLE_PLANTS_H
#define BATTLE_PLANTS_H
#include "orig/td_level.h"
/* Environmental sleep in maps with an extra darkness mask. */
int battle_plants_dark_sleep(const TowerDefenseLevelConfig *level,int type);
/* battle_plants.h —— 植物系统对外接口（种植、更新、爆炸、死亡衍生、加速）。 */
#include "battle_internal.h"
#include "battle_common.h"   /* v97 GROW_TWEEN_SEC（成长补间时长） */
#include "plant_behavior.h"

typedef struct {
    unsigned int (*rnd)(void);
    float (*rndf)(float,float);
    void (*damage_zombie)(Zombie*,float);
    void (*damage_zombie_body)(Zombie*,float);
    int (*spawn_zombie)(int,int,float);
    /* v81 灰烬伤害：能炸死地下的矿工；普通伤害仍被地下免疫拦住。 */
    void (*damage_zombie_ash)(Zombie*,float);
    /* v371 大海菇：穿盾本体伤害，额外放行水下潜水僵尸（仍拦地下矿工/蹦极/吹飞）。 */
    void (*damage_zombie_body_aquatic)(Zombie*,float);
    void (*damage_zombie_aquatic)(Zombie*,float);
} BattlePlantEffects;
/* Synchronous callbacks share the scene RNG and entity pool. */
void battle_plants_update(Game*, float dt, const BattlePlantEffects*);
int battle_cactus_is_raised(const Game*, const Plant*);
int battle_plants_magnet_mine_explode(Game*, const BattlePlantEffects*, Plant*, int row, int col);
void battle_plants_explode(Game*,const BattlePlantEffects*,const PbExplode*,int r,int c,int air_ok);
/* 爆炸视觉特效入口：亡语爆炸路径用，见 battle_plants.c 的实现注释。 */
void battle_plants_explode_visual(Game*,const PbExplode*,int r,int c,const char *name);
/* 僵尸侧复用整行火焰特效（kind 14 = Fire / 15 = IceFire），铺法同火爆辣椒。 */
void battle_plants_fire_line_visual(Game*,int row,int col,int kind);
void battle_plants_death_spawn(Game*,const BattlePlantEffects*,Plant*,int r,int c);
/* WallnutSquash 亡语砸击：plant_destroy 在它被啃死/砸死时调用，对所在格僵尸
 * 结算一次跳砸（1800）并保留 roll_pending 播完 Roll 动画再移除本体。 */
void battle_plants_wallnutsquash_death_smash(Game*,const BattlePlantEffects*,Plant*,int r,int c);
/* v208 坑洞坚果（PlantWallnutHole）：塌成一个大坑。
 * 复用毁灭菇那套弹坑池（battle_world_add_crater，同格禁种 180 秒 +
 * draw_craters 的同一张贴图），并把本格其它植物一起埋掉。
 * self 传「正在死亡/正在被铲的那一株」，函数会跳过它 —— 它自己的 used
 * 还没归零，重复 plant_destroy 会二次跑亡语。铲子那条路铲完再传 NULL。
 * 两个调用点：亡语 PB_DEATH_CRATER_CELL（battle_plants.c 内）与
 * battle_actions_dig()（铲除）。 */
void battle_plants_wallnuthole_pit(Game *w, int r, int c, Plant *self);
void battle_plants_cast_haste(Game*);
/* v131：销毁前的表驱动唤醒。挂 plant_destroy() 而不是死亡亡语入口 ——
 * 一次性豆子走 PLANT_DIE_EXPLODE / TIMEOUT，那两条不跑亡语，挂亡语会漏。
 * cause 用来排除铲除 / 覆盖 / 回收（原作 freeInstance=false 不跑 Explode）。 */
void battle_plants_wake_on_destroy(Game*,int type,int r,int c,int cause);
/* v138：唤醒类亡语（普通咖啡豆 / 促销豆 / 太阳神豆）在销毁入口前置执行。
 * plant_destroy() 在 used 归零之前调用，早于任何消失表现。 */
void battle_plants_death_wake_early(Game*,const BattlePlantEffects *fx,Plant*,int r,int c,int cause);
/* v127：种植落位后的统一入口（白天睡眠 / 金卡产阳光+唤醒 / 咖啡豆唤醒 /
 * 促销豆 PreSpawn）。由 battle_actions.c 在两处成功路径调用。
 * slot < 0 表示没有 Plant 实体（保龄球），只结算与卡有关的效果。
 * sd 可为 NULL（关卡预置植物，没有卡）。 */
void battle_plants_on_placed(Game *w, int r, int c, int slot, const Seed *sd);

/* ---- v91 加农炮手动开火 ------------------------------------------------
 * 原作 CannonComponent.mode="Marker"：点炮 -> 鼠标变瞄准准星 -> 点落点才发射。
 * 移植版此前因为「PSV 没有鼠标」退化成自动瞄准僵尸最密集格，用户 23:1x 指出
 * 这不对；现改回手动：装填照旧在 comp_cannon_update 里推进，发射只在玩家
 * 点下目标格时发生。准星按钮/贴图暂不做（维护者明确可以先不做）。
 *
 * battle_cannon_ready() 是三处共用的「已装填且未被冻结」判定，写成 inline
 * 让动作层 / 渲染层不必链接植物更新模块（host 差分探针也因此不受影响）。 */
static inline int battle_cannon_ready(const Game *w, int row, int col, int slot) {
    if (!w || row < 0 || row >= w->rows || col < 0 || col >= COLS ||
        slot < 0 || slot >= TD_SLOT_COUNT) return 0;
    const Plant *p = &w->plants[row][col][slot];
    if (!p->used || !pb_is_cannon(p->type) || p->freeze > 0.0f) return 0;
    return p->act_timer >= pb_cannon_reload(p->type);
}

/* 把 (row,col,slot) 那门已装填的炮打向 (trow,tcol) 格中心；成功返回 1。
 * 由动作层在玩家点下目标格时经钩子调用，弹体参数与旧自动开火完全一致。 */
int battle_plants_cannon_fire(Game *world, int row, int col, int slot,
                              int trow, int tcol);

/* v170：像素落点版 —— 落点就是屏幕坐标 (tx,ty)，与格子解耦（原版点哪落哪，
 * 可落在两格之间 / 草坪边缘外）。内部只把坐标夹进草坪矩形，AOE 行由 ty 反算。
 * 触屏 / 鼠标走这个入口；键盘 / 探针仍走上面的格版本。 */
int battle_plants_cannon_fire_px(Game *world, int row, int col, int slot,
                                 float tx, float ty);

/* v163 豌豆大炮落点散射（豌豆炸弹）：在 (x,y) 处喷 10 波 x 36 向普通豌豆，
 * 每发 20 伤、打不到空中。row 只用于弹丸的初始行标记（任意角弹道按物理
 * 坐标判定命中，不依赖行）。由弹道层的 impact 回调在落点调用。 */
void battle_plants_pea_bomb(Game *world, float x, float y, int row);

/* v164 寒冰炮落点：原作 TowerDefenseProjectileEffectIceCobCannonExplode
 * 在 3x3 的 1800 之后调 TowerDefenseCharacter.CreateColdEffect(camp, gridPos)，
 * 对**全场**敌方目标依次执行 [Frozen 3s, Hurt 20]（gridPos 只决定特效位置）。
 * 与冰菇王/寒光菇共用同一份结算，所以直接复用 cold_effect_all()。
 * effects 必须传真实的战斗回调表（内部要调 damage_zombie）。 */
void battle_plants_cold_all(Game *world, const BattlePlantEffects *effects);

/* ---- v222 魅惑菇丛（PlantHypnoPatch）被啃记账 -----------------------------
 * 原作 TowerDefensePlantHypnoPatch.AttackDeal("Eat") 由**僵尸啃食事件**驱动，
 * 移植版那条链在 battle_zombies.c::zombie_try_hypno_reaction() 里，故记账
 * 入口必须由僵尸侧回调，不能放在植物每帧更新里（那样分不清「新咬的一只」
 * 还是「同一只在连续啃」）。
 * ztype / zmax_hp 传被魅惑那只僵尸的**原始类型与满血**：原作按
 * character.packet 记录，并且只保留 GetTotalHitPoint() 最大的那只。
 * 计时 / 30 秒召唤 / 吃满 3 只自毁由 battle_plant_hypnopatch.c
 * 推进，本函数只记账。 */
void battle_plants_hypnopatch_capture(Game *w, Plant *p, int ztype, float zmax_hp);

/* ---- v97 成长体型（GrowUpComponent.ApplyGrowthScale）----
 * 原作成长到点时组件自己把 transformPoint.Scale 补间到 growUpSize[0]：
 *   GrowUpComponentDefinition(Default)      1.25
 *   GrowUpComponentLargeDefinition          1.5   （只有 PlantSunShroomO 用）
 * 补间时长 growTweenDuration=1.0s，线性。
 *
 * v137：烘焙帧是按「长大后」尺寸画的（缩小烘焙会让长大后像素被放大、发虚），
 * 所以运行时把成长后的目标归一化到 1.0：
 *   小时候 = 1 / growUpSize（Default 0.8、Large 0.667）
 *   长大后 = 1.0（就是烘焙帧的原尺寸）
 * 视觉上是从 z 长到 x；旧实现 1.0 -> 1.25 会让小时候已经是「长大后」、
 * 再放大 25%，整体偏大且长大后发糊。
 *
 * 写成 inline 与 battle_cannon_ready 同理：渲染层只要读一个缩放系数，
 * 不必链接植物更新模块。该株不成长时返回 1.0。
 * 返回的是**精灵整体缩放**，调用方应对画布高度和可视高度同时乘它，
 * 底边 y 保持不动（植物是「从地里往上长」，不是原地等比放大）。 */
static inline float battle_plant_grow_scale(const Plant *p) {
    if (!p) return 1.0f;
    PbGrow gw;
    if (!pb_grow(p->type, &gw) || gw.scale_after <= 0.0f) return 1.0f;
    /* 烘焙帧 = 长大后尺寸，故未成长阶段先缩到 1/growUpSize。 */
    float base = 1.0f / gw.scale_after;
    if (!p->grown) return base;
    float t = p->grow_anim / GROW_TWEEN_SEC;
    if (t <= 0.0f) return base;
    if (t > 1.0f) t = 1.0f;
    return base + (1.0f - base) * t;
}

/* ---- v128 唤醒补间（SleepComponent.PlayWakeTween）------------------------
 * 原作用 Tween 把 transformPoint.scale.y 连做三段：
 *   1.00 -> 1 - wakeSquashAmount(0.25) -> 1 + wakeStretchAmount(0.10) -> 1.00
 * 每段 wakeStepDuration = 0.25s，共 0.75s（wakeEase=1 / wakeTransition=3，
 * 这里按线性近似，不引入缓动曲线）。渲染层把系数乘到精灵高度、底边不动，
 * 和 battle_plant_grow_scale 同一口径。
 * SleepZ 指示器则由 Plant.asleep 直接驱动（SleepComponent.EnsureSleepIndicator
 * / HideSleepIndicator），见 battle_render.c。 */
#define PLANT_WAKE_STEP   0.25f
#define PLANT_WAKE_TOTAL  (PLANT_WAKE_STEP * 3.0f)

/* v302：修断行。上一笔改动把宏定义和函数签名挤在同一行，
 * 所有 include 本头文件的 .c 都会在 C2059「语法错误:if」上倒下。
 * 逻辑一个字没动，只补两个换行。 */
static inline float battle_plant_wake_scale(const Plant *p) {
    if (!p || p->wake_t <= 0.0f) return 1.0f;
    float e = PLANT_WAKE_TOTAL - p->wake_t;
    if (e < 0.0f) e = 0.0f;
    if (e >= PLANT_WAKE_TOTAL) return 1.0f;
    if (e < PLANT_WAKE_STEP)
        return 1.0f - 0.25f * (e / PLANT_WAKE_STEP);
    if (e < PLANT_WAKE_STEP * 2.0f)
        return 0.75f + 0.35f * ((e - PLANT_WAKE_STEP) / PLANT_WAKE_STEP);
    return 1.10f - 0.10f * ((e - PLANT_WAKE_STEP * 2.0f) / PLANT_WAKE_STEP);
}

#define VAMPIRE_POT_HEAL_RATIO 0.15f
#define GUARD_NUT_MAX_LAYERS 10.0f
#define GUARD_NUT_RECHARGE_SEC 5.0f
#define GUARD_NUT_BLOCK_SEC 0.5f
#define GUARD_NUT_ATTACK_SEC 3.0f
#define GUARD_NUT_ATTACK_DMG 20.0f
#define GUARD_NUT_BOX_W         150.0f
#define GUARD_NUT_BOX_H         49.5f
#define GUARD_NUT_BOX_OFF_X     37.5f

/* 渲染层选「受伤页」用的血量比例：坚果护卫优先看盾牌剩余（盾碎才看本体），
 * 其余植物就是 hp/max_hp。写成 inline 的理由同上面两个缩放函数 ——
 * 渲染层不该为了一个比值去链接植物生命周期模块。 */
static inline float battle_plant_visual_hp_ratio(const Plant *p) {
    if (!p || p->max_hp <= 0.0f) return 0.0f;
    if (pb_is_guard_nut(p->type) && p->guard_hp > 0.0f)
        return (float)(int)p->guard_hp / GUARD_NUT_MAX_LAYERS;
    return p->hp / p->max_hp;
}

/* ---- v301 魔法树根的加速增益（MagicRootHaste） -------------------------
 * 原作 TowerDefenseCharacterBuffMagicRootHaste.cs：
 *   CoverHasteTime      = 30.0 秒
 *   CoverHasteTimeScale = 2.0  （攻速 ×2，走 GetTimeScaleMultiplier）
 * 施加点是魔法树根**被升级植物覆盖替换**的那一刻（CoverAddBuff 收在
 * MagicRoot 配置的 coverEvents 里），不是「罩住的每一株」。
 * 详见 docs-开发日志/V301_MAGIC_PLANTS_20261115.md。 */
#define MAGIC_ROOT_HASTE_SEC   30.0f
#define MAGIC_ROOT_HASTE_MULT   2.0f

/* 落位替换掉一只底座之后调用。base_type = 被替换掉的那株的类型；
 * 不是魔法树根就什么都不做。 */
void battle_plants_apply_magic_root_haste(Game *w, Plant *up, int base_type);

/* ---- v307 荧光魅惑菇的「落地共鸣」-------------------------------------
 * 每新种下一株荧光魅惑菇，场上每一株同类（含刚种下的这株，且必须是醒着
 * 的）各发一枚 MagicFlashBall（0 伤、3x3 光环眩晕 5 秒），每株一辈子最多
 * 3 发。由 battle_plants_on_placed() 直接调用，不需要逐帧驱动。
 * 逐株依据见 docs-开发日志/V307_MAGIC_SHROOM_20261115.md。 */
void battle_plants_hypno_light_announce(Game *w, int r, int c);

/* The active heat-source plant warms all 9 cells of its 3x3 neighborhood (v360). */
int battle_night_plant_is_heat_source(const Plant *p);
void battle_night_warm_cells(const Game *world, unsigned char cells[GRID_MAX_ROWS][GRID_MAX_COLS]);
void battle_plants_heat_cell(Game *world, int row, int col);

#endif
