/*
 * plant_behavior.c —— 植物行为抽象层的实现
 *
 * 全部逻辑基于「能力标签 + 参数」驱动，没有任何逐株硬编码。
 * 新增植物只需重新跑 tools/gen_plant_meta.py，本文件零改动。
 *
 * 原作依据（逐条标注）：
 *   CanPacketPlant:989   植物 plantGridType 与格子 gridType 必须有交集
 *   GetPlantCover:798    plantCover 列出可覆盖植物；plantCoverSelf 覆盖自己
 *   FireComponent:3051   fireMethodFlags & 0x20 -> 追踪；& 0x02 -> 抛射
 *   ProcessTrackData:2956 追踪弹：朝目标归一化方向 + LerpAngle 转向
 */
#include <string.h>

#include "plant_behavior.h"
#include "plant_element.h"
#include "battle_map.h"   /* MAP_COND_* 种植条件 */
#include "plant_behavior_overrides.h"
#include "puff_cluster.h"    /* v246：小喷菇丛射程常量 */
#include "orig/td_plant_extend_grid.h"   /* extendGrid：两格植物正式数据表 */
#include "orig/td_plant_smash.h"         /* v90：smashHurt / spikeHurt 单次伤害上限 */
#include "orig/td_plant_height.h"        /* v101：CHARACTER_HEIGHT，撑杆跳/跳跳的高植物判据 */

/* ---- 元数据查表 ----
 *
 * 【重要】TD_PLANTS[] 与 TD_PLANT_META[] **不是同一个顺序**：
 *   TD_PLANTS[]     115 株（只有官方立绘的），按名称排序
 *   TD_PLANT_META[] 354 株（全部能解析的），也按名称排序但集合不同
 * 所以 type-1 不能直接当元数据下标用（v13 的 bug：植物全部不攻击）。
 *
 * 正确做法：TD_PLANTS[] 的每一行**已经内嵌了全部元数据字段**
 * （flags / coverMask / coverSelf / trajectory / gridMask /
 *   shotCount / offsetLineMask / checkAllLine），
 * 直接从植物行取即可，不需要跨表索引。
 * 只有「按名字找植物」才需要 TD_META_NAME_INDEX。
 */

/* 植物类型 -> 植物行（含全部元数据字段） */
static const TowerDefensePlantRow *row_of(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return NULL;
	return &TD_PLANTS[type - 1];
}

/* 元数据视图：从植物行里取出元数据字段。
 * 返回 0 表示类型非法。 */
static int meta_get(int type, int *flags, unsigned int *coverMask,
		int *coverSelf, int *trajectory, int *gridMask,
		int *shotCount, int *offsetLineMask, int *checkAllLine) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return 0;
	if (flags)          *flags = r->flags;
	if (coverMask)      *coverMask = r->coverMask;
	if (coverSelf)      *coverSelf = r->coverSelf;
	if (trajectory)     *trajectory = r->trajectory;
	if (gridMask)       *gridMask = r->gridMask;
	if (shotCount)      *shotCount = r->shotCount;
	if (offsetLineMask) *offsetLineMask = r->offsetLineMask;
	if (checkAllLine)   *checkAllLine = r->checkAllLine;
	return 1;
}

/* 名称 -> 植物类型（在 TD_PLANTS[] 里二分查找）。
 * 注意：TD_META_NAME_INDEX 存的是 **元数据表** 的下标，
 * 而元数据表与植物表顺序不同，所以不能直接当植物类型用。 */
static int type_by_name(const char *name) {
	int lo = 0, hi = TD_PLANT_COUNT - 1;
	if (!name || !*name) return 0;
	while (lo <= hi) {
		int mid = (lo + hi) / 2;
		int c = strcmp(TD_PLANTS[mid].saveName, name);
		if (c == 0) return mid + 1;
		if (c < 0) lo = mid + 1;
		else hi = mid - 1;
	}

	/* ---- 兜底：线性扫描 ----
	 * TD_PLANTS[] 是 tools/gen_assets_v11.py 生成的文件，**顺序不保证严格
	 * 按 saveName 升序**（之前手工补录过 PlantSplitPea，正好插在
	 * PlantGloomShroom 与 PlantGloomSquash 之间，破坏了二分前提）。
	 * 二分失败会静默返回 0，导致这些植物的「代码级行为」覆盖条目
	 * （窝瓜忧郁菇的 smash、裂荚射手的前后射、忧郁菇投手的格范围）
	 * 全部丢失，且编译期没有任何提示。
	 * 因此这里再做一次 O(n) 扫描，宁可慢一点也不能漏。 */
	for (int i = 0; i < TD_PLANT_COUNT; i++) {
		if (strcmp(TD_PLANTS[i].saveName, name) == 0) return i + 1;
	}
	return 0;
}

/* ---- 能力查询 ---- */

/* 植物行（含全部元数据字段）。类型非法返回 NULL。 */
const TowerDefensePlantRow *pb_row_of(int type) {
	return row_of(type);
}

int pb_is_floating(int type) {
	int flags = 0;
	if (!meta_get(type, &flags, NULL, NULL, NULL, NULL, NULL, NULL, NULL)) return 0;
	return (flags & TD_AF_FLOAT) != 0;
}

int pb_is_relife(int type) {
	const char *sn = pb_save_name(type);
	return sn && !strcmp(sn, "PlantRelife");
}

/* ---- 多格占位（extendGrid，v79）--------------------------------------
 *
 * 原作 TowerDefensePlantConfig.extendGrid 是一张「除自身格外还占哪些格」
 * 的列表。玉米加农炮家族 / 热狗射手都是 [[1,0]]：占自身格 + 右邻一格。
 * 之前移植完全没读这个字段，于是：
 *   · 炮身画在一格里、右邻格还能种别的植物（两株叠在一起）；
 *   · 僵尸能走进右半格而不啃炮；
 *   · 最右一列也能种，半个炮伸出草坪。
 *
 * 数据表由 tools/gen_plant_extend_grid.py 从 pck 的 .res 生成，按 saveName
 * 匹配（TD_PLANTS 与资源目录不同序，不能用枚举下标）。只接横向扩展：
 * dr != 0 的竖向扩展目前表里没有，先按 1 列处理并在注释里留口子。 */
int pb_plant_col_span(int type) {
	const TowerDefensePlantRow *d = row_of(type);
	if (!d || !d->saveName) return 1;
	for (int i = 0; i < TD_PLANT_EXTEND_GRID_COUNT; ++i) {
		const TowerDefenseExtendGridRow *e = &TD_PLANT_EXTEND_GRID[i];
		if (strcmp(e->name, d->saveName)) continue;
		if (e->dr == 0 && e->dc > 0) return e->dc + 1;
		return 1;   /* 竖向扩展：待补语义，暂不启用 */
	}
	return 1;
}

/* 这株植物的攻击打不打得到空中单位（气球 / 天使 / 小鬼云）。
 *
 * 原作判据 BulletField.CanCollisionStruct:3166：
 *     (zombie.maskFlags & bullet.collisionFlags) != 0
 * 而子弹的 collisionFlags 在 TrySpawnFromConfig:8781 里直接继承发射者
 * （fireCharacter.instance.collisionFlags = 植物 .res 的 collisionFlags）。
 * 气球飞行状态 maskFlags = 2（CHARACTER_COLLISION_FLAGS.OFF_GROUND），
 * 所以「植物 collisionFlags 带 2」= 它的子弹够得着空中单位。
 *
 * 实测（.res 原值）：
 *   仙人掌 / 寒冰仙人掌 / 骄阳仙人掌   11 (GROUND|OFF_GROUND|GRIDITEM)  -> 打得到
 *   玉米投手 / 西瓜投手 / 各种 pult    43 (…|OFF_GROUND|UNDER_WATER)     -> 打得到
 *   香蒲（CatFlower/CatTail…）         11                                -> 打得到
 *   忧郁菇 43 / 黄油忧郁菇 59 / 毁灭菇 11                                -> 范围攻击够得着
 *   普通豌豆射手 / 寒冰射手 / 坚果      1 或 9                            -> 打不到
 * 这就是「仙人掌子弹可以击落气球僵尸」在数据里的来源，
 * 不需要在玩法代码里写死植物名单。 */
int pb_can_hit_air(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return 0;
	return (r->collisionFlags & 2) != 0;   /* 2 = OFF_GROUND */
}

/* 弹丸层面的对空判定（v68）。
 *
 * 用户 2026-11-05 反馈：「气球僵尸只应该被仙人掌或者香蒲（猫尾草）一类的刺
 * 打下来，不然就不该被地面单位索敌到」。
 *
 * 为什么不能沿用 pb_can_hit_air：它读的是植物行的 collisionFlags，
 * 而杂交版给各种投手/加农炮也写了 43（GROUND|OFF_GROUND|GRIDITEM|UNDER_WATER）——
 * 那份掩码本意是「落地后什么都能砸」，可移植版是 2D 弹道，抛射弧追不上
 * 气球 54 单位的飞行高度，于是实机表现就是「投手锁着气球一直抛空」。
 *
 * 所以子弹的对空资格按**弹种/弹道**收敛：
 *   traj=3 追踪（香蒲 / 猫尾草 / 冰瓜香蒲…）        -> 能，Spike 弹种才追得着；纯追踪弹不再能打空
 *   traj=2 抛射（西瓜/卷心菜/玉米/黄油/加农炮）      -> 不能
 *   弹种名含 "Spike"（仙人掌/寒冰仙人掌/地刺的刺）   -> 能
 *   其余直射（豌豆/线弹西瓜/星星/蘑菇孢子）          -> 不能
 * AOE/爆炸仍用 pb_can_hit_air（樱桃、毁灭菇这类本来就不该被这条规则连坐）。 */
int pb_shot_can_hit_air(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return 0;
	int tj = pb_trajectory(type);
	if (tj == TD_TRAJ_LOB) return 0;
	if (r->projectile <= 0 || r->projectile >= TD_PROJECTILE_COUNT) return 0;
	return strstr(TD_PROJECTILES[r->projectile].name, "Spike") != NULL;
}

/* v138：猫蒲类「气球第一优先级」的识别。
 *
 * 用户口径（2026-11-08）：这类植物有两个特征 —— 追踪弹 + 仙人掌类型子弹，
 * 会优先把气球僵尸打落，直到场上一个飞着的气球都不剩。数据里同时满足
 * 「trajectory=3」且「projectile 名含 Spike」的是这 7 株：
 *   PlantCatTail 猫尾草 / PlantCatPot 猫砂盆 / PlantCatPumpkin 猫窝 /
 *   PlantGWC 狗尾草 / PlantHWC 狐尾草 / PlantSWC 鼠尾草 /
 *   PlantCattailMagic 魔法猫尾草（SpikeMagic）。
 * 豌豆香蒲 / 玉米卷香蒲 / 冰瓜香蒲那些是追踪弹，但弹种不是刺，按这条
 * 判据不归入本类；向日葵女王的 FirePea 环形弹同理。
 *
 * 为什么按植物判而不是按 Bullet.ptype 判：香蒲族有 projectileWeight
 * 加权树（pb_shot_mix 会把某一发换成 Butter / Cabbage），换弹不该改变
 * 这株植物的行为。所以发射时把结论存进 Bullet.balloon_first。
 *
 * 原版依据（比本实现弱一档，但方向一致）：
 *   TargetSystem.cs:834 GetProjectileInitialTrackTarget()
 *     hasOffGroundFlag = (collisionFlags & 2) != 0
 *   TargetSystem.cs:1154 ApplyProjectileSingleTargetDistanceBias()
 *     对 OFF_GROUND 目标 dist *= 0.5
 *   —— 能对空的追踪弹本来就会优先进攻空中目标。移植版
 *   find_tracking_target() 只按欧氏距离取最近、且锁定后不换目标，这一层
 *   完全缺失；按用户口径补成「有气球就只打气球」的绝对第一优先级。 */
int pb_track_balloon_first(int type) {
	if (pb_trajectory(type) != TD_TRAJ_TRACK) return 0;
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || r->projectile <= 0 || r->projectile >= TD_PROJECTILE_COUNT) return 0;
	return strstr(TD_PROJECTILES[r->projectile].name, "Spike") != NULL;
}

/* v158：仙人掌族对空优先 / 长高的名单。按 saveName 而不是硬编码 type 索引，
 * 表行顺序变了也不会错位。名单来自 work/plant_attrs.json：airFirst=true
 * 且 preExtendInstanceId="character.fire.cactus" 的只有这 4 株。 */
int pb_cactus_air_first(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0;
	static const char *const kCactusAirFirst[] = {
		"PlantCactus", "PlantIceCactus", "PlantSunCactus", "PlantCactusQX"
	};
	for (unsigned i = 0; i < sizeof(kCactusAirFirst)/sizeof(kCactusAirFirst[0]); ++i)
		if (!strcmp(r->saveName, kCactusAirFirst[i])) return 1;
	return 0;
}

/* 贴地范围攻击（AttackComponent）的对空资格。v69b。
 *
 * 用户 2026-11-05 反馈：「原版忧郁菇打不到飞行单位和地下单位」。
 * 上一版这里读的是 pb_can_hit_air（植物行 collisionFlags），
 * 而杂交版给忧郁菇/黄油忧郁菇/忧郁菇投手统一写了 43
 * (GROUND|OFF_GROUND|GRIDITEM|UNDER_WATER) —— 那份掩码本意是
 * 「落地后什么都能砸」，被我们误读成「够得着空中」，于是忧郁菇
 * 每 2 秒对着飞过头顶的气球连爆 4 下，全打空。
 *
 * 原作的真正闸门是 AttackComponent.cs:3331 之后的
 * TargetIntersectsEachCheckShape()：判定框是**贴地**的形状
 * （3x3 格窗 / 73x33 像素框），气球飞行时整个 WorldHitRect 被抬高，
 * 与框不相交 → 取不到目标 → 不开火。同源现象：PvZ1 里大喷菇、
 * 忧郁菇、窝瓜都打不到气球，只有仙人掌的刺、香蒲的追踪刺、
 * 三叶草的吹风能处理。
 *
 * 所以这里固定 0，不再看 collisionFlags。真正「够得着空中」的
 * 攻击都在别的路径上（子弹见 pb_shot_can_hit_air，爆炸见
 * pb_can_hit_air，三叶草走 Blover）。 */
int pb_melee_can_hit_air(int type) {
	(void)type;
	return 0;
}

unsigned int pb_cover_mask(int type) {
	unsigned int cm = 0;
	if (!meta_get(type, NULL, &cm, NULL, NULL, NULL, NULL, NULL, NULL)) return 0;
	return cm;
}

int pb_cover_self(int type) {
	int cs = 0;
	if (!meta_get(type, NULL, NULL, &cs, NULL, NULL, NULL, NULL, NULL)) return 0;
	return cs;
}

/* 覆盖表里的 trajectory（PB 覆盖机制定义在文件后半段，这里先声明） */
static int ov_trajectory_of(int type);

int pb_trajectory(int type) {
	int tj = TD_TRAJ_NONE;
	if (!meta_get(type, NULL, NULL, NULL, &tj, NULL, NULL, NULL, NULL)) return TD_TRAJ_NONE;
	/* 覆盖表优先：见 plant_behavior_overrides.h 的 trajectory 字段。
	 * 目前只用于「一株植物挂多套 Fire 配置、生成表取错那套」的情况，
	 * 典型是阳光南瓜掌（空中抛射 vs 地面直线）。 */
	int ov = ov_trajectory_of(type);
	if (ov > 0) tj = ov;
	return tj;
}

/* 漂浮植物（AIR 类：咖啡豆/咖啡伞/阳光豆等）的落点偏移。
 * 原作漂浮植物的 sprite 挂在格子中上部，绘制锚点比地面植物高。
 * 这里按格高的 45% 上移，与原作 Sprite 位置观感一致。 */
float pb_floating_offset(int type) {
	if (!pb_is_floating(type)) return 0.0f;
	return CELL_H * 0.45f;
}

/* ---- 底座槽位挂载抬高（v104）----
 *
 * 原作机制（参考 resources/pvz_src/SlotComponent.cs / SlotComponentDefinition.cs
 * 与 pck 内 SlotComponent/Definitions 目录下的各份 SlotComponentDefinition.res）：
 *   莲叶/花盆类底座各自带一份 SlotComponentDefinition，posMarkPath 指向场景树
 *   里的 Marker2D（如 LilyPad: SpriteGroup/TransformPoint/LilyPad/PotSlot/Marker2D）。
 *   SlotComponent 在绑定 occupant 时把
 *     groundHeight = (父植物逻辑Y - Marker2D逻辑Y) / transformPoint.GlobalScale.Y
 *   写进 occupant 的 groundHeight，并把 shadowComponent.followHeight 设为
 *   heightFollow；底座消失时用 GroundHeightBeforeBinding 恢复。
 *   即：抬高量是「底座的配置」，由角色高度字段承载，渲染层统一消费。
 *
 * 移植版没有 Godot 节点树/缩放链，无法逐帧算 Marker2D，故保留同样的分层：
 *   ① 这里按底座类型给出可配置的抬高量（数据表，改数值不动绘制代码）；
 *   ② battle_render.c 的 draw_plant_visual() 只在算底边锚点时读取一次。
 * 数值取 24 世界单位：与用户实测的「抬高约 24px」一致，也与原作莲叶场景里
 * ShadowSprite 的 (0,24) 量级吻合。若日后要按各底座 Marker2D 精确复现，
 * 只改本表对应行的 lift 即可。
 *
 * 表内 18 株 = work/plant_full.json 中 plantGridOverrideType 为 5(LILYPAD)/6(POT)
 * 的全部底座，与 pb_slot_of() 的判据完全对应。 */
#define TD_SLOT_MOUNT_LIFT_DEFAULT 24.0f
static const struct { const char *name; float lift; } TD_SLOT_MOUNT_LIFT[] = {
	{ "PlantCatPot",        TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantGatlingPot",    TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantHypnoPot",      TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantLilyPad",       TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantLilyPadMagic",  TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantLilyPot",       TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantMedicPot",      TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPeaLilyPad",    TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPeaPot",        TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPot",           TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPotGarlic",     TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPotQX",         TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPotSale",       TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPotSpike",      TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPotVampire",    TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantPuffPot",       TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantSunPad",        TD_SLOT_MOUNT_LIFT_DEFAULT },
	{ "PlantSunPot",        TD_SLOT_MOUNT_LIFT_DEFAULT },
/* v267：盛水陶盆比花盆深 —— 盆高 73 世界单位，水面在距盆底约 43 处。
 * 统一 24 会让水生植物站在盆腰上；这里按水面高度给 40，立绘与出膛点
 * 共用这一份值（battle_mount_lift.h）。 */
	{ "PlantWaterPot",      40.0f },
};

float pb_slot_mount_lift(int type) {
	if (type < 1 || type > TD_PLANT_COUNT) return 0.0f;
	const char *name = TD_PLANTS[type - 1].saveName;
	if (!name) return 0.0f;
	for (size_t i = 0; i < sizeof(TD_SLOT_MOUNT_LIFT) / sizeof(TD_SLOT_MOUNT_LIFT[0]); ++i)
		if (!strcmp(name, TD_SLOT_MOUNT_LIFT[i].name))
			return TD_SLOT_MOUNT_LIFT[i].lift;
	return 0.0f;   /* 不是底座 */
}

/* v315：本格花盆槽里是不是「盛水陶盆」。
 * 判定从 battle_actions.c 提上来（渲染层画莲叶、铲子取株都要用，见
 * plant_behavior.h 的同名声明）。 */
int pb_is_water_pot(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return 0;
	const char *name = TD_PLANTS[type - 1].saveName;
	return name && !strcmp(name, "PlantWaterPot");
}

/* 护盾能否保护目标植物
 * 依据 plantCover 列表（原作 GetPlantCover 返回被保护植物名数组）。
 * coverSelf = 1 的南瓜类只覆盖自己。 */
int pb_covers(int shield_type, int target_type) {
	int flags = 0, coverSelf = 0;
	unsigned int mask = 0;
	if (!meta_get(shield_type, &flags, &mask, &coverSelf,
			NULL, NULL, NULL, NULL, NULL)) return 0;
	if (!(flags & TD_AF_SHIELD)) return 0;
	if (shield_type == target_type) return coverSelf ? 1 : 0;
	if (!mask) return 0;

	/* 目标植物名 -> 在 TD_COVER_TARGETS 里的位 */
	const char *tname = NULL;
	if (target_type >= 1 && target_type <= TD_PLANT_COUNT) {
		tname = TD_PLANTS[target_type - 1].saveName;
	}
	if (!tname) return 0;
	for (int i = 0; i < TD_COVER_TARGET_COUNT; i++) {
		if (strcmp(TD_COVER_TARGETS[i].name, tname) == 0) {
			return (mask & (1u << TD_COVER_TARGETS[i].bit)) ? 1 : 0;
		}
	}
	return 0;
}

/* ---- 多路发射 ---- */
/* ---- 多路发射的行偏移（v22 重写）----
 *
 * 【原作语义】FireComponent.fireProjectileList 里每一项就是一个「弹丸」，
 * 各自带自己的 offsetLine（相对射手所在行的行偏移，-1 / 0 / +1）
 * 与 dir（发射方向）。所以「同时打几路」= 这一轮弹丸覆盖了几种 offsetLine，
 * 而**不是** shotCount 本身。
 *
 * 【为什么之前三线射手打错行】
 * 旧实现把 checkAllLine 当成了「行偏移表」，用 ALL_OFF{-2,-1,0,1,2} 取前三项，
 * 得到 {-2,-1,0} —— 整组相对种植行**向下偏了两行**。
 * 实际 checkAllLine 在 C# 里只表示「索敌时是否跨行搜索」
 * （FireComponent.cs:1951 item.IsTargetableFromLine 被 checkAllLine 短路），
 * 与弹丸落在哪一行完全无关。
 *
 * 【现在的规则】
 *   1. 从 offsetLineMask 收集偏移：bit0 = -1、bit1 = 0、bit2 = +1
 *      （生成器把 fireProjectileList 里出现过的 offsetLine 压成了位掩码）
 *   2. 位掩码为空时：
 *        checkAllLine = 0 -> 单路多发（双发/裂荚/香蒲这类，全打本行）
 *        checkAllLine = 1 -> 全行型（海星/狂热星/狂野机枪），补满 shotCount 路
 *   3. 收集到的路数不足 shotCount 时，按 0 -> -1 -> +1 -> -2 -> +2 的顺序补
 *      （三线射手：mask=0x5 给出 {-1,+1}，补上 0 正好是 {-1,0,+1}）
 *   4. 最后按升序排好，i 直接当索引，保证「以种植行为中心、上下对称」
 *
 * 不再做越界钳制：第 0 行再往上没有车道，调用方按 lr<0/>=ROWS 直接跳过，
 * 这与原作三线射手种在边行只打两路一致（钳制会和相邻路重复打同一行）。
 */
#define PB_LANE_MAX 5

static int lane_offsets(int type, int *offs, int maxn) {
	int shotCount = 0, offsetLineMask = 0, checkAllLine = 0;

	/* 默认单路（本行），保证任何提前返回时 offs[0] 都是有效值 */
	if (maxn > 0) offs[0] = 0;

	if (!meta_get(type, NULL, NULL, NULL, NULL, NULL,
			&shotCount, &offsetLineMask, &checkAllLine)) return 1;
	if (shotCount <= 1) return 1;

	int cnt = 0;
	for (int b = 0; b < 3 && cnt < maxn; b++) {
		if (offsetLineMask & (1 << b)) offs[cnt++] = b - 1;  /* bit0=-1 bit1=0 bit2=+1 */
	}
	if (cnt == 0) {
		/* 没有任何行偏移：要么是「单路多发」，要么是「全行型」 */
		if (!checkAllLine) return 1;
	}

	/* 补足到 shotCount 路：按离本行由近到远 */
	{
		static const int FILL[PB_LANE_MAX] = { 0, -1, 1, -2, 2 };
		for (int i = 0; i < PB_LANE_MAX && cnt < shotCount && cnt < maxn; i++) {
			int o = FILL[i], dup = 0;
			for (int j = 0; j < cnt; j++) if (offs[j] == o) { dup = 1; break; }
			if (!dup) offs[cnt++] = o;
		}
	}

	/* 升序（偏移小 = 行号小 = 画面上方） */
	for (int i = 1; i < cnt; i++) {
		int v = offs[i], j = i - 1;
		while (j >= 0 && offs[j] > v) { offs[j + 1] = offs[j]; j--; }
		offs[j + 1] = v;
	}
	return cnt;
}

int pb_shot_lane_count(int type) {
	int offs[PB_LANE_MAX];
	return lane_offsets(type, offs, PB_LANE_MAX);
}

/* 每路同时发几颗弹丸（v22）。
 *
 * fireProjectileList 里可以有多个弹丸共用同一个 offsetLine，
 * 最常见的两种：
 *   双发/香蒲  -> 2 颗都打本行（shotCount=2、掩码=0 -> 1 路 2 颗）
 *   裂荚射手   -> 2 颗分别是朝前/朝后（朝后那颗由 pb_can_shoot_back 单独处理，
 *                 所以这里只算 1 颗，否则会朝前多打一发）
 */
int pb_shot_per_lane(int type) {
	int shotCount = 0;
	if (!meta_get(type, NULL, NULL, NULL, NULL, NULL,
			&shotCount, NULL, NULL)) return 1;
	if (shotCount <= 1) return 1;
	if (pb_can_shoot_back(type)) return 1;
	int lanes = pb_shot_lane_count(type);
	if (lanes < 1) lanes = 1;
	int n = shotCount / lanes;
	return n < 1 ? 1 : n;
}

int pb_shot_row_offset(int type, int i, int row) {
	(void)row;
	int offs[PB_LANE_MAX];
	int cnt = lane_offsets(type, offs, PB_LANE_MAX);
	if (cnt <= 0) return 0;
	if (i < 0) i = 0;
	if (i >= cnt) i = cnt - 1;
	return offs[i];
}

int pb_multi_shot(int type) {
	int shotCount = 0;
	if (!meta_get(type, NULL, NULL, NULL, NULL, NULL, &shotCount, NULL, NULL)) return 0;
	return shotCount > 1;
}

int pb_check_all_line(int type) {
	int cal = 0;
	if (!meta_get(type, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &cal)) return 0;
	return cal;
}

/* ---- 格子槽位 ---- */

/* 取植物的 plantGridType 集合（已在 meta 里以位掩码给出） */
static unsigned int grid_mask_of(int type) {
	int gm = 0;
	if (!meta_get(type, NULL, NULL, NULL, NULL, &gm, NULL, NULL, NULL)) return 0;
	return (unsigned int)gm;
}

/* 取 plantGridOverrideType */
static int grid_override_of(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	return r ? r->gridOverride : 0;
}

int pb_slot_of(int type) {
	if (pb_is_relife(type)) return TD_SLOT_RELIFE;
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return TD_SLOT_GROUND;
	unsigned int gm = grid_mask_of(type);
	int ov = r->gridOverride;

	/* 1. 有 overrideType 就用它（原作 plantGridOverrideType 语义：
	 *    该植物占用「被覆盖类型」的槽位） */
	if (ov == TD_GRID_POT)      return TD_SLOT_POT;
	if (ov == TD_GRID_LILYPAD)  return TD_SLOT_LILYPAD;
	if (ov == TD_GRID_SURROUND) return TD_SLOT_SURROUND;
	if (ov == TD_GRID_AIR)      return TD_SLOT_AIR;
	if (ov == TD_GRID_WATER)    return TD_SLOT_WATER;
	if (ov == TD_GRID_GROUND)   return TD_SLOT_GROUND;

	/* 2. 没有 override 时只有两类要特殊处理，其余一律是「主位(Norm)」。
	 *
	 * 这里曾经按「plantGridType 里最具体的位优先」分流，把任何带 WATER 位的
	 * 植物都塞进 TD_SLOT_WATER——香蒲类 gridMask=0x6C（草地|水|莲叶|花盆）
	 * 于是和陆生植物分居两槽，同一格能同时站着汉堡射手和机枪香蒲。
	 * 原作不是这个语义：水只是地形，站在水里的植物照样占主体位置
	 * （参考工程里香蒲/缠绕海草都是 PlacePlantInCell.Norm，与普通植物同槽互斥）。
	 * 所以 WATER/LILYPAD/POT 这些位只用来算「能站哪」，不用来分槽。 */
	if (gm & (1u << TD_GRID_AIR)) return TD_SLOT_AIR;   /* 漂浮：咖啡豆/咖啡伞 */
	/* 南瓜壳：plantGridType 只声明 SURROUND（杂交版 0x80）又没 override */
	if ((gm & (1u << TD_GRID_SURROUND)) &&
	    !(gm & ((1u << TD_GRID_GROUND) | (1u << TD_GRID_SOIL) |
	            (1u << TD_GRID_WATER))))
		return TD_SLOT_SURROUND;
	return TD_SLOT_GROUND;   /* 主位：普通植物 / 水生植物 / 香蒲类 */
}

/* ---- 落点判定（v79）----
 * 只读 PBCellState，不碰任何全局状态，所以宿主探针可以直接拿它跑断言。
 * 规则见 plant_behavior.h 的说明。 */
int pb_shield_host_slot(unsigned occupied) {
	/* 壳底下能套的对象：主位优先，其次水里直接长出来的、莲叶、花盆。
	 * 漂浮类(AIR)不算宿主——咖啡豆挂在空气里，不是被保护的植物。 */
	static const int order[] = {
		TD_SLOT_GROUND, TD_SLOT_WATER, TD_SLOT_LILYPAD, TD_SLOT_POT
	};
	for (unsigned i = 0; i < sizeof(order) / sizeof(order[0]); i++)
		if (occupied & (1u << order[i])) return order[i];
	return -1;
}

int pb_can_place(int type, const PBCellState *cell) {
	if (!cell) return 0;
	if (type < 1 || type > TD_PLANT_COUNT) return 0;
	/* v378：生命重塑者无视地形、墓碑/罐子门禁、槽位占用，任意格任意植物上可种。 */
	if (pb_is_relife(type)) return 1;
	/* v83：占格障碍挡住所有植物，唯独清墓碑家族要能种上去啃掉它。
	 * 原来这条写在 battle_actions.c 里一刀切 return，导致墓碑吞噬者
	 * 连墓碑格都点不进去，GravebusterComponent 永远没有目标。 */
	if (cell->blocked && !pb_is_gravebuster(type)) return 0;
	int slot = pb_slot_of(type);
	if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;

	/* 同槽互斥：一格里同一个位置只能有一株，这是总闸门。 */
	if (cell->occupied & (1u << slot)) return 0;
	/* v398（用户）：屋顶/花盆地形上，裸地墓碑格仍种不上墓碑吞噬者 ——
 * v83 的 blocked 豁免只放行了「占格障碍」这一关，随后的地形 cond 交集
 * 判定照旧执行：清墓碑家族只声明墓碑特殊位（0x100），pb_plant_condition()
 * 兜底给默认地面条件（草地|花盆|莲叶），屋顶瓦片格（ROOF，无土无盆）
 * 交集为空照样拒绝。墓碑本身提供支撑：blocked + 清墓碑家族 → 跳过
 * 地形判定直接放行。「格上必须真有墓碑（罐子格不算）」由 battle_actions
 * 的 v194 门把关，这里不会误放。 */
	if (cell->blocked && pb_is_gravebuster(type)) return 1;

	/* 漂浮类：该格有空中层就能挂。咖啡豆还要求底下的植物在睡觉，
	 * 那是它自己的行为条件，不属于地形层。 */
	if (slot == TD_SLOT_AIR)
		return (cell->layers & MAP_LAYER_AIR) != 0;

	/* 保护壳（南瓜系列）：
	 *   · 同格有宿主（主位 / 水生 / 莲叶 / 花盆）-> 直接套上去，不看地形。
	 *     杂交版南瓜 plantGridType 只有 SURROUND 位、没有地形位，照「条件与
	 *     格子有交集」判就永远种不下去；原作也允许直接套在水生植物身上
	 *     （水面那格没有莲叶也一样能套）。
	 *   · v137：同格没有宿主时，玩家可以直接把它种在空地上。此时它就是
	 *     一株普通植物：占 SURROUND 槽、有血量、能被僵尸啃，不产生任何
	 *     shield 绑定（plant_shield_bind_cell() 对孤壳直接返回）；以后在同格
	 *     补种宿主，bind_cell() 会自动把这层壳接管成那株植物的护盾。
	 *     地形仍按普通植物判（草地 / 花盆 / 莲叶可以，水面 / 屋顶瓦片不行），
	 *     所以不能把壳凭空丢进水里。
	 *
	 * 注意：关卡预置 / 亡语接替 / 魔术豆复原不走 pb_can_place()，它们统一
	 * 经 battle_actions_preplant()，那里按需求保留「必须有宿主」的特例门禁，
	 * 不会在空地上造出孤壳。 */
	if (slot == TD_SLOT_SURROUND) {
		/* 有宿主：原作「套在植物上」的正路，不看地形。 */
		if (pb_shield_host_slot(cell->occupied) >= 0) return 1;
		/* v137 无宿主：玩家把壳直接种在空地上。用默认地面条件判地形
		 * （草地 / 花盆 / 莲叶可以，水面 / 屋顶瓦片不行）。此时四个宿主
		 * 槽全空，格子上不会有花盆 / 莲叶改写条件，cell->cond 即原始地形。
		 * 这里不借 pb_plant_condition()：它对带 FLOAT 位的壳返回 0，而
		 * 「壳没声明地形位」按原作就该落到默认地面条件。 */
		return (cell->cond &
		        (MAP_COND_GRASS | MAP_COND_POT | MAP_COND_LILYPAD)) != 0;
	}

	unsigned cond = cell->cond;

	/* 底座（莲叶/花盆）：要求本格主体位置还空着。
	 * 原作 ResourcePlantConditionLilyPad：睡莲要求 Norm 位未被种植——
	 * 水里已经长了水生植物就不能再往下垫莲叶，这条同时挡住了
	 * 「水生植物 + 莲叶」这种原作假不了的组合。 */
	if (slot == TD_SLOT_LILYPAD || slot == TD_SLOT_POT) {
		if (cell->occupied & (1u << TD_SLOT_GROUND)) return 0;
		/* v288（维护者 2026-11-14）：盛水陶盆提供的水面也得让「莲叶类底座」
		 * 能种上来。原来的 pot_water 改写只写在后面的主位植物分支里，本分支
		 * 在改写之前就 return 了，只拿到原始地形 cell->cond（草地/屋顶，无
		 * WATER 位），导致莲叶 / 骄阳莲叶 / 豌豆莲叶 / 魔法睡莲这些
		 * TD_SLOT_LILYPAD 植物在盆上被拒。与主位植物同口径：花盆槽是盛水
		 * 陶盆 -> MAP_COND_WATER，普通花盆 -> MAP_COND_POT（普通花盆上不
		 * 该种莲叶，故仍是拒绝）。 */
		unsigned lcond = cond;
		if (cell->occupied & (1u << TD_SLOT_POT))
			lcond = cell->pot_water ? MAP_COND_WATER : MAP_COND_POT;
		return (pb_plant_condition(type) & lcond) != 0;
	}

	/* 主位植物：底座会改写格子条件。
	 * 花盆优先（有花盆时这格已经不是水面/瓦片），否则莲叶把「水」换成「莲叶」。
	 * v267：花盆槽里若是盛水陶盆，改写结果额外并上 MAP_COND_WATER ——
	 * 盆里盛着水，只认水面的水生植物因此能种在陆地/屋顶的这一格里。
	 * v279（维护者 2026-11-14）：「盛水陶盆上面只能种水生植物，
	 * 现在却可以种陆生植物」。v267 当时把 POT 与 WATER 两位**并**在一起，
	 * 结果盆里既能种水生、也能种一切普通陆生植物（POT 就是花盆条件）。
	 * 现在改成**只给 WATER**：盆里只有水，没有土 —— 陆生植物的
	 * plantGridType 不含 WATER，自然被拒；水生植物（含水莲叶等底座）
	 * 照旧能种。想种普通植物请用普通花盆。 */
	if (cell->occupied & (1u << TD_SLOT_POT))
		cond = cell->pot_water ? MAP_COND_WATER : MAP_COND_POT;
	else if ((cond & MAP_COND_WATER) && (cell->occupied & (1u << TD_SLOT_LILYPAD)))
		cond = (cond & ~MAP_COND_WATER) | MAP_COND_LILYPAD;

	return (pb_plant_condition(type) & cond) != 0;
}

/* v206 / v207：升级植物「只能种在特定底座上、种下后替换该底座」（原版紫卡语义）。
 * 映射到植物 saveName：up = 升级植物，base[] = 允许的底座（至少一个）。
 * 名单在此登记一处，由 battle_actions_plant 统一消费（入口校验 + 落位替换）。
 *
 * v206 只收口了猫尾草（猫蒲）；v207 按用户 2026-11-10 规格补齐其余紫卡：
 *   忧郁菇    -> 大喷菇(+v211 增压大喷菇)
 *   机枪射手  -> 双发射手
 *   玉米加农炮-> 玉米投手
 *   冰西瓜    -> 西瓜投手
 * v211（维护者 2026-11-11）：用户确认纯磁力菇（PlantMagnetsShroom = MagnetsShroom）、
 * 纯地刺（PlantCaltrop = Caltrop）在本工程确实存在（只是未汉化），故：
 *   钢地刺(地刺王 PlantSpikeRock) -> 磁力菇 PlantMagnetsShroom
 *   吸金磁(PlantGoldMagnet)       -> 磁力菇 PlantMagnetsShroom
 *   汉堡射手(PlantHamburger)      -> 任意豌豆类（PB_BASE_ANY_PEA）
 * 豌豆类通配底座用 PB_BASE_ANY_PEA（"任意豌豆"）表达，匹配逻辑见 pb_base_match()。 */
static const struct { const char *up; const char *base[5]; int n; } s_upgrade_base[] = {
	/* v217（用户 2026-11-11）：**所有**猫尾草统一只能种在
	 * 莲叶 PlantLilyPad / 骄阳莲叶 PlantSunPad（数据表中文名「骄阳睡莲」） /
	 * 豌豆莲叶 PlantPeaLilyPad（数据表中文名「豌豆睡莲」）上。
	 * 四株：猫尾草 / 传送猫尾草 / 僵尸猫尾草 / 魔法猫尾草；
	 * 语义同其余紫卡 —— 没有合格底座直接拒绝，落位后替换该底座。 */
	{ "PlantCatTail",      { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
	{ "PlantCatTailTP",    { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
	{ "PlantCatTailZ",     { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
	{ "PlantCattailMagic", { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    { "PlantSplitPeaCat", { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
	{ "PlantSpikeShroom", { "PlantFumeShroom" }, 1 }, /* 雷果子升级需普通大喷菇 */
	{ "PlantGloomShroom", { "PlantFumeShroom", "PlantStressShroom", "PlantSpringFumeShroom" }, 3 }, /* 忧郁菇：大喷菇 / 增压大喷菇 */
	{ "PlantGatlingPea",  { "PlantPeaShooter" },                  1 }, /* 机枪射手：双发射手 */
	{ "PlantCobCannon",   { "PlantCornpult" },                    1 }, /* 玉米加农炮：玉米投手 */
	{ "PlantWinterMelon", { "PlantMelonpult" },                   1 }, /* 冰西瓜：西瓜投手 */
	{ "PlantTwinSunflower",    { "PlantSunFlower" },              1 }, /* 双子向日葵：向日葵 */
	{ "PlantButterGloomShroom", { "PlantGloomShroom" },           1 }, /* 黄油忧郁菇：忧郁菇 */
	/* v223（用户 2026-11-12）：豌豆大炮改成「两格各一株任意豌豆类」，
	 * 已移到下面 s_dual_base[]。原先这里只认一株 PlantPeaShooter(双发射手)，
	 * 右邻格必须空着 —— 摆两株豌豆反而被 span_cell_ok() 判成扩展格占用。
	 * 两表同时登记会让 has_base / dual_here 规则叠加，故从本表撤掉。 */
	/* v208（维护者 2026-11-10）：忧郁菇投手只能种在大喷菇 / 增压大喷菇 / 忧郁菇上。 */
	/* v249（用户 2026-11-13）：忧郁菇投手追加「冰瓜大喷菇」为第四个底座。
	 * 用途：第二章最后一关 Level2_15 的传送带只发冰瓜大喷菇，投手原本没有合格
	 * 底座，抽到也种不下去。用户口称的「冰喷菇」即数据表中文名的「冰瓜大喷菇」
	 * （saveName = PlantWinterMelonShroom）。 */
	{ "PlantGloompult",   { "PlantFumeShroom", "PlantStressShroom", "PlantGloomShroom", "PlantWinterMelonShroom", "PlantSpringFumeShroom" }, 5 },
	/* v211：纯磁力菇 / 纯地刺确实存在，钢地刺与吸金磁收口到磁力菇。 */
	{ "PlantSpikeRock",   { "PlantMagnetsShroom" },              1 }, /* 钢地刺(地刺王)：磁力菇 */
	{ "PlantGoldMagnet",  { "PlantMagnetsShroom" },              1 }, /* 吸金磁：磁力菇 */
	/* v211：汉堡射手种在任意豌豆类植物上（PB_BASE_ANY_PEA = saveName 含 "Pea"）。 */
	{ "PlantHamburger",   { PB_BASE_ANY_PEA },                   1 }, /* 汉堡射手：任意豌豆 */
	/* v216（用户 2026-11-11 平衡性调整）：向日葵女王必须种在
	 * 普通向日葵 / 阳光向日葵 / 小猫向日葵 上，种下后替换该底座
	 * （与其余紫卡同一语义，消费端见 battle_actions.c:474-513 / 744-758）。 */
	{ "PlantQueenSunFlower", { "PlantSunFlower", "PlantSunShroom", "PlantCatFlower" }, 3 },
	/* v221（用户 2026-11-11）：猫窝是护盾形植物 —— 套在别的植物外面、里面照样
	 * 能种；但它只能**替换莲叶类**底座（睡莲 / 骄阳睡莲 / 豌豆莲叶）。
	 * 登记在这张表里就等于同时拿到三件事：
	 *   ① 没有合格底座一律拒绝（battle_actions.c 的 has_base）；
	 *   ② 落位后把那只莲叶撤掉（同表其它紫卡的替换语义）；
	 *   ③ 这一格的水面支撑转由猫窝自己提供（pb_shell_gives_lily_base()，
	 *      否则莲叶一撤，水面关反而种不进任何植物）。 */
	{ "PlantCatPumpkin",  { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
	/* v287（用户 2026-11-14）：冰火裂荚机枪射手必须种在冰火裂荚豌豆上，
	 * 落位后替换该底座（与猫尾草等紫卡同一语义）。 */
	{ "PlantFireSnowPeaG", { "PlantFireSnowPea" }, 1 },
	/* v287（用户 2026-11-14）：双重玉米卷香蒲必须种在玉米卷香蒲上，同理替换。 */
	{ "PlantTwinKabbage",  { "PlantKabbageTail" }, 1 },
	/* v295（用户 2026-11-15）：「豌豆香蒲改成必须种在荷叶类植物上」——
	 * 底座口径与 v217 那批香蒲/猫尾草完全一致：睡莲 PlantLilyPad /
	 * 骄阳睡莲 PlantSunPad / 豌豆睡莲 PlantPeaLilyPad 三选一，
	 * 没有合格底座一律拒绝（battle_actions.c 的 has_base），落位后替换
	 * 该底座。它自己的 gridMask 保持 0x0000006C 不变（草地|水|莲叶|花盆），
	 * 底座要求是规则层的独立前置校验，不要去改 gridMask。 */
	{ "PlantPeaCat",       { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
	/* v312（用户 2026-11-16）：「招财猫这个卡必须种在莲叶类植物上，
	 * 复用猫尾草的机制」。底座口径与香蒲/猫窝/豌豆香蒲完全一致，
	 * 没有合格底座一律拒绝、落位后替换该底座；追踪弹道本来就在
	 * TD_PLANTS 行的 trajectory=3 上，不必另接。
	 * 注意同步 challenge_balance.h::CHB_DEPS 镜像表。 */
	{ "PlantGoldCat",     { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
	/* v324（用户 2026-11-22）：「让玉米卷香蒲也只能种在莲叶类植物上（和其他
	 * 猫尾草一样）」。底座口径与猫尾草 / 豌豆香蒲 / 招财猫完全一致：睡莲
	 * PlantLilyPad / 骄阳睡莲 PlantSunPad / 豌豆睡莲 PlantPeaLilyPad 三选一，
	 * 没有合格底座一律拒绝（battle_actions.c 的 has_base），落位后替换该底座。
	 * 它自己的 gridMask 保持 0x0000006C（草地|水|莲叶|花盆）不变 —— 底座要求
	 * 是规则层的独立前置校验，不要去改 gridMask。
	 * 注意同步 challenge_balance.h::CHB_DEPS 镜像表，否则挑战卡池 / 挑战传送带
	 * 拿到这张卡时不会补发底座，卡永远种不下去。
	 * 双重玉米卷香蒲 PlantTwinKabbage 的底座仍是本株，链变成
	 * Twin -> KabbageTail -> 莲叶；chb_augment_cards() 的补卡是递归的，
	 * 所以镜像表不需要再为 Twin 加一行。 */
	{ "PlantKabbageTail", { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
	/* v302（用户 2026-11-15）：原始钢刺果是「升级紫卡」，不是空地坚果。
	 * pck 的 plantCover = [PlantPrimalNut, PlantMagicRoot]，商店对话
	 * shop_dialogue.h:89 也明写「把这张紫卡种在你的原始坚果上，把它升级成
	 * 原始钢刺果」。此前这张表没有它，玩家可以直接把 8000 血的钢刺果
	 * 种在空地，与设定不符；现在没有合格底座一律拒绝、落位后替换底座，
	 * 与其余紫卡（猫尾草 / 忧郁菇 / 玉米加农炮）同一语义。
	 * 注意同步维护 challenge_balance.h 的 CHB_DEPS 镜像表，否则挑战关卡池
	 * 不会补发底座（tools/check_v245_challenge_balance.py 会对账）。 */
	{ "PlantTallnutPS",   { "PlantPrimalNut", "PlantMagicRoot" }, 2 },
	/* v306（用户 2026-11-15）：樱桃大喷菇 / 辣椒大炮菇改成大喷菇升级卡。
	 * pck 的 .res 里这两株都没有 plantCover（冰瓜 / 忧郁菇 / 原始钢刺果
	 * 都有），所以「又强又便宜又能空地种」是它们超模的根源，维护者裁定
	 * 补上升级链这一层：与忧郁菇同链，底座只认 PlantFumeShroom，
	 * 没有底座一律拒绝、落位后替换底座。奖励文案「大喷换大炮！」与此一致。
	 * 注意同步 challenge_balance.h::CHB_DEPS 镜像表（v302 踩过的坑）。 */
	{ "PlantFumeShroomC", { "PlantFumeShroom" }, 1 },
	{ "PlantPowShroom",   { "PlantFumeShroom", "PlantSpringFumeShroom" }, 2 }, /* v380（用户）：底座可以是 QQ弹弹大喷菇 */
	/* v312（用户 2026-11-15）：「戴夫商店 Packet 货架这批植物很多都忘记做
	 * 替换机制了」。逐条按 pck 的 plantCover 补齐 14 株（第 9~12 页买断的
	 * 植物卡），语义与上面各行完全一致：没有合格底座一律拒绝、落位后替换
	 * 该底座。
	 *
	 * MagicRoot（魔法树根，25 阳光）是 pck 给这批卡的通用兜底底座，一律排
	 * 最后一档。保留它有两个硬依据：
	 *   ① PlantTallnutPS 那行早就是这么写的；
	 *   ② 关卡预设卡组 LEVEL_SEED_16 里就发了 PlantMagicRoot，同格还发了
	 *      红眼毁灭菇 / 冰炬高坚果 两株升级卡 —— 删掉它这两张卡会当场种不下去。
	 *      （同卡组里的冰炬魅惑菇 v316 起已退出本表，见下。）
	 *
	 * 另有三株**故意不进本表**：
	 *   · 冰焰南瓜壳 PlantPumpkinFireIce、南瓜堡垒 PlantPumpkinFort ——
	 *     gridMask=0x80 是 SURROUND 壳，plantCover 也是壳（火焰南瓜壳 /
	 *     南瓜壳），走的是同一槽位顶替而不是「撤掉主位底座」，语义不同，
	 *     要单独验证 shell→shell 交接后再定；
	 *   · 冰炬魅惑菇 PlantHypnoShroomIce —— v316（用户 2026-11-15）裁定：
	 *     它已经由冒险 2-11 发放（orig/td_plant_unlocks.h），玩家手里就那一张，
	 *     不该再要求魅惑菇 / 冰炬树桩当底座，直接种下即可。原先那行
	 *     { PlantHypnoShroom, PlantSnowwood, PlantMagicRoot } 三档底座已删。
	 *
	 * 注意同步 challenge_balance.h 的 CHB_DEPS 镜像表 ——
	 * tools/check_v245_challenge_balance.py 会对账两表，只改一边会红灯。 */
	{ "PlantFireTallnut", { "PlantFirenut", "PlantSnowwood", "PlantMagicRoot" }, 3 },
	{ "PlantIceSunMine", { "PlantSunMine", "PlantMagicRoot" }, 2 },
	{ "PlantIceSpearPea", { "PlantSnowPea", "PlantMagicRoot" }, 2 },
	{ "PlantTwinSunShroom", { "PlantSunShroom", "PlantMagicRoot" }, 2 },
	{ "PlantGatlingCat", { "PlantPeaCat", "PlantMagicRoot" }, 2 },
	{ "PlantThreeCactus", { "PlantReCactus", "PlantMagicRoot" }, 2 },
	{ "PlantHypnoPatch", { "PlantHypnoShroom", "PlantMagicRoot" }, 2 },
	{ "PlantSpringFumeShroomIceCold", { "PlantSpringFumeShroom", "PlantMagicRoot" }, 2 },
	{ "PlantPopcornpult", { "PlantCornpult", "PlantThreeCornpult", "PlantMagicRoot" }, 3 },
	{ "PlantCabbageCobX", { "PlantCabbageCob", "PlantCabbagepult", "PlantCabbagepultInside", "PlantMagicRoot" }, 4 },
	{ "PlantGatlingPeaZ", { "PlantPeashooterZ", "PlantMagicRoot" }, 2 },
	{ "PlantCornRotater", { "PlantThreeCornpult", "PlantCornpult", "PlantMagicRoot" }, 3 },
	{ "PlantDoomShroomGar", { "PlantGargantuarShroom", "PlantMagicRoot" }, 2 },
};

/* v208：必须「同时坐在两个底座上」的跨格升级植物。
 * 与 s_upgrade_base 的区别：那张表只校验落点那一格；这张表要求**每一个
 * 被占格**都有合格底座 —— 两格植物（落点格 + 右扩展格）每一格都要站一只
 * 合格底座，与原版「玉米加农炮坐在两个玉米投手之间」同一语义。
 * 落位时两格的底座都会被替换掉（见 battle_actions.c）。
 *
 * v223（用户 2026-11-12）：豌豆大炮 PlantPeaCannon 也收进这张表，口径与
 * 热狗射手一致 —— 左右两格各一株任意豌豆类（PB_BASE_ANY_PEA）。 */
static const struct { const char *up; const char *base[2]; int n; } s_dual_base[] = {
	/* 用 PB_BASE_ANY_PEA 表达「任意豌豆」，n=1 即可（两格各比一次）。 */
	{ "PlantHotDog",    { PB_BASE_ANY_PEA }, 1 }, /* v211 热狗射手 */
	{ "PlantPeaCannon", { PB_BASE_ANY_PEA }, 1 }, /* v223 豌豆大炮 */
};

const char *const *pb_upgrade_bases(int type, int *out_n) {
	if (out_n) *out_n = 0;
	const char *name = pb_save_name(type);
	for (size_t i = 0; i < sizeof(s_upgrade_base) / sizeof(s_upgrade_base[0]); ++i) {
		if (!strcmp(name, s_upgrade_base[i].up)) {
			if (out_n) *out_n = s_upgrade_base[i].n;
			return s_upgrade_base[i].base;
		}
	}
	return NULL;
}

int pb_is_upgrade_plant(int type) {
	int n = 0;
	return pb_upgrade_bases(type, &n) != NULL;
}

/* v311：按 saveName 判定「需要替换种植」的升级卡。
 * 与上面的 pb_is_upgrade_plant() 的区别：那个只看单底座表，这里连
 * s_dual_base[]（热狗射手 / 豌豆大炮）一起算 —— 玩家视角里它们同样是
 * 「种在别的植物身上、落位后把底座换掉」的那一类，选卡界面的「升级」
 * 分类和紫色卡框必须把 25 株全收进来。
 * 两张表都定义在本文件上方，所以这里直接线性扫，不引第二份名单。
 *
 * v312/v315：本函数就是「升级卡」的**唯一**判据 —— v315（用户 2026-11-15）
 * 撤掉了选卡界面额外收戴夫商店 Packet 货架的第二来源，口径收敛成一条：
 * 有底座、替换升级。商店卖什么跟这个分类无关。
 * **别把商店卡名随手抄进这两张表** ——
 * 那等于顺手改了种植规则，一批原本能空地种的商店卡会突然要求底座。
 * 要补就必须像 s_upgrade_base[] 末尾那段一样，按 pck 的 plantCover 逐条搬，
 * 并同步 challenge_balance.h 的 CHB_DEPS 镜像表。 */
int pb_is_base_replace_name(const char *name) {
	if (!name || !*name) return 0;
	for (size_t i = 0; i < sizeof(s_upgrade_base) / sizeof(s_upgrade_base[0]); ++i)
		if (!strcmp(name, s_upgrade_base[i].up)) return 1;
	for (size_t i = 0; i < sizeof(s_dual_base) / sizeof(s_dual_base[0]); ++i)
		if (!strcmp(name, s_dual_base[i].up)) return 1;
	return 0;
}

const char *const *pb_dual_bases(int type, int *out_n) {
	if (out_n) *out_n = 0;
	const char *name = pb_save_name(type);
	for (unsigned i = 0; i < sizeof(s_dual_base) / sizeof(s_dual_base[0]); ++i) {
		if (!strcmp(name, s_dual_base[i].up)) {
			if (out_n) *out_n = s_dual_base[i].n;
			return s_dual_base[i].base;
		}
	}
	return NULL;
}

/* v211：底座匹配。rule 来自 s_upgrade_base[] / s_dual_base[] 的底座项；
 * 普通项做精确 strcmp；PB_BASE_ANY_PEA 表示「任意豌豆类植物」，按 saveName
 * 含 "Pea" 判定（本工程所有豌豆系 saveName 都以 Pea 子串命名）。 */
int pb_base_match(const char *rule, const char *cand) {
	if (!rule || !cand) return 0;
	if (strcmp(rule, PB_BASE_ANY_PEA) == 0)
		return strstr(cand, "Pea") != NULL;
	return strcmp(rule, cand) == 0;
}

/* v221：这株「护盾」落位后会接替莲叶的水面支撑。
 *
 * 猫窝（PlantCatPumpkin）的语义是「替换莲叶」，莲叶在落位时就被撤掉了；
 * 如果这一格的水面条件不跟着交还给猫窝，水面关里种完猫窝反而种不进任何
 * 植物 ——「里面可以种植别的植物」这条需求直接落空。
 *
 * 判据不另开一张表，直接从 s_upgrade_base[] 推：
 *   占 SURROUND 槽 + 登记过底座 + 底座**全是**莲叶类（睡莲 / 骄阳睡莲 /
 *   豌豆莲叶）。这样「要莲叶」与「代替莲叶」两个语义天然一致，以后再加同类
 *   植物只要在 s_upgrade_base[] 里登记一次即可。
 * 消费端：battle_actions.c::cell_cond_for_plant()（种植条件快照）。 */
int pb_shell_gives_lily_base(int type) {
	if (type < 1 || type > TD_PLANT_COUNT) return 0;
	if (pb_slot_of(type) != TD_SLOT_SURROUND) return 0;
	int n = 0;
	const char *const *bases = pb_upgrade_bases(type, &n);
	if (!bases || n <= 0) return 0;
	static const char *const LILIES[] = {
		"PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad"
	};
	for (int i = 0; i < n; ++i) {
		int ok = 0;
		for (unsigned k = 0; k < sizeof(LILIES) / sizeof(LILIES[0]); ++k)
			if (!strcmp(bases[i], LILIES[k])) { ok = 1; break; }
		if (!ok) return 0;
	}
	return 1;
}

unsigned pb_plant_condition(int type) {
	if (pb_is_floating(type)) return 0;      /* 漂浮：只看该格有没有空中层 */
	unsigned int gm = grid_mask_of(type);    /* 原作 plantGridType 位集合 */
	if (gm == 0) {
		/* 空集合 = 该植物没声明限制。原作普通植物即属此类，默认
		 * 「草地/花盆/莲叶」都能种（与参考工程 ResourcePlantCondition 默认 22 一致）。
		 * 水面(8) 与屋顶瓦片(32) 必须另有支撑物，所以不在这张默认表里。 */
		return MAP_COND_GRASS | MAP_COND_POT | MAP_COND_LILYPAD;
	}
	unsigned cond = 0;
	if (gm & (1u << TD_GRID_SOIL))   cond |= MAP_COND_GRASS;  /* 裸土按草地算 */
	if (gm & (1u << TD_GRID_GROUND)) cond |= MAP_COND_GRASS;
	if (gm & (1u << TD_GRID_WATER))  cond |= MAP_COND_WATER;
	if (gm & (1u << TD_GRID_BRICK))  cond |= MAP_COND_ROOF;
	/* 香蒲这一类把 LILYPAD/POT 也写进了 plantGridType（0x6C = 草地|水|莲叶|花盆），
	 * 语义是「莲叶上、花盆里也能站」，不是「只认这两种底座」，所以照位换算即可。 */
	if (gm & (1u << TD_GRID_LILYPAD)) cond |= MAP_COND_LILYPAD;
	if (gm & (1u << TD_GRID_POT))     cond |= MAP_COND_POT;
	/* 南瓜壳（SURROUND）没有地形位，走下面「只声明特殊位」的兜底，得到
	 * 默认 22（草地 | 花盆 | 莲叶）。v137 起 pb_can_place() 在空地种孤壳时
	 * 用的是同一张默认集合（那里显式写，不调本函数）；水面 / 屋顶瓦片
	 * 不给种，草地 / 有底座可以。有宿主时那条分支提前 return，不看地形。 */
	/* 只声明了空中(4)/墓碑(8)/弹坑(9) 这类特殊位的植物，落点交给专门机制；
	 * 这里给默认地面条件兜底，避免变成「哪都种不了」。 */
	if (!(cond & (MAP_COND_GRASS | MAP_COND_WATER | MAP_COND_ROOF)))
		cond |= MAP_COND_GRASS | MAP_COND_POT | MAP_COND_LILYPAD;
	return cond;
}

int pb_type_of_name(const char *name) {
	/* 复用上面的二分+线性兜底查找，避免两套名称解析各自漂移。 */
	return type_by_name(name);
}

/* ---- 近战/范围攻击 ---- */

int pb_is_melee(int type) {
	int flags = 0;
	if (!meta_get(type, &flags, NULL, NULL, NULL, NULL, NULL, NULL, NULL)) return 0;
	return (flags & TD_AF_MELEE) != 0;
}

/* 覆盖表 -> 按植物类型索引的缓存。
 * TD_PLANT_BEHAVIOR 里存的是名字，这里只在首帧解析一次，
 * 之后各查询直接按下标取，避免每帧做字符串比较。 */
static signed char s_ov_cols[TD_PLANT_COUNT + 1];
static signed char s_ov_rows[TD_PLANT_COUNT + 1];
static signed char s_ov_method[TD_PLANT_COUNT + 1];   /* -1 = 不覆盖 */
static unsigned short s_ov_jala[TD_PLANT_COUNT + 1];
static float s_ov_rx[TD_PLANT_COUNT + 1];
static float s_ov_ry[TD_PLANT_COUNT + 1];
static float s_ov_hurt[TD_PLANT_COUNT + 1];
static float s_ov_fire[TD_PLANT_COUNT + 1];   /* 0 = 不覆盖 fireInterval */
/* 弹道覆盖：0 = 不覆盖（TD_TRAJ_NONE 本来就不开火，可安全当哨兵） */
static signed char s_ov_traj[TD_PLANT_COUNT + 1];
/* 标志位用到 0x1000，8 位放不下，改 16 位 */
static unsigned int s_ov_flags[TD_PLANT_COUNT + 1];
static int s_ov_ready = 0;

static void ensure_override_cache(void) {
	if (s_ov_ready) return;
	for (int i = 0; i <= TD_PLANT_COUNT; i++) {
		s_ov_cols[i]   = -1;
		s_ov_rows[i]   = -1;
		s_ov_method[i] = -1;
		s_ov_jala[i]   = 0;
		s_ov_rx[i]     = 0.0f;
		s_ov_ry[i]     = 0.0f;
		s_ov_hurt[i]   = 0.0f;
		s_ov_fire[i]   = 0.0f;
		s_ov_traj[i]   = 0;
		s_ov_flags[i]  = 0;
	}
	for (int i = 0; i < TD_PLANT_BEHAVIOR_COUNT; i++) {
		const PlantBehaviorOverride *o = &TD_PLANT_BEHAVIOR[i];
		int t = type_by_name(o->name);
		if (t <= 0) continue;   /* 该植物不在 TD_PLANTS 里，跳过 */
		s_ov_cols[t]   = (signed char)o->gridCols;
		s_ov_rows[t]   = (signed char)o->gridRows;
		s_ov_method[t] = (signed char)o->method;
		s_ov_jala[t]   = (unsigned short)o->jalaMask;
		s_ov_rx[t]     = o->rangeX;
		s_ov_ry[t]     = o->rangeY;
		s_ov_hurt[t]   = o->hurt;
		s_ov_fire[t]   = o->fire_interval;
		s_ov_traj[t]   = (signed char)o->trajectory;
		s_ov_flags[t]  = o->flags;
	}
	s_ov_ready = 1;
}

/* 取某个植物的覆盖标志位（PBOV_*）；无覆盖返回 0 */
static unsigned int ov_flags_of(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return 0;
	ensure_override_cache();
	return s_ov_flags[type];
}

/* 取某个植物的弹道覆盖（TD_TRAJ_*）；0 = 不覆盖 */
static int ov_trajectory_of(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return 0;
	ensure_override_cache();
	return (int)s_ov_traj[type];
}

int pb_melee(int type, PbMelee *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out) return 0;
	out->can_hit_aquatic = 0;
	out->squid_dot = 0;
	int flags = 0;
	if (!meta_get(type, &flags, NULL, NULL, NULL, NULL, NULL, NULL, NULL)) return 0;
    if (!strcmp(r->saveName, "PlantFumeShroomMagic")) {
        *out = (PbMelee){.interval = 1.5f, .damage = 40, .checkLine = 1,
                         .fume = 1, .forward = 5};
        return 1;
    }
	if (!(flags & TD_AF_MELEE)) return 0;

	out->interval = r->meleeInterval > 0.0f ? r->meleeInterval : 2.0f;
	out->width    = r->meleeWidth > 0.0f ? r->meleeWidth : 73.0f;
	out->height   = r->meleeHeight > 0.0f ? r->meleeHeight : 33.0f;
	out->allRow   = (flags & TD_AF_MELEE_ALL) ? 1 : 0;
	/* checkLine：原作 AttackComponent 的「是否限本行」。
	 *   false（默认）-> 搜索所有行 -> AOE（范围内所有僵尸都受伤）
	 *   true          -> 只打本行（只有土豆雷这类「接触触发」型） */
	out->checkLine = r->meleeCheckLine ? 1 : 0;
	out->damage   = r->meleeDamage > 0.0f ? (int)r->meleeDamage : 20;
	if(!strcmp(r->saveName,"PlantSpikeRock"))out->damage/=2; /* Ground-spike family, legacy melee path. */
	out->smash    = (ov_flags_of(type) & PBOV_SMASH) ? 1 : 0;
	/* v32 大喷菇雾气：前向线段 + 穿盾（damageFlags=2）+ 樱桃 buff */
	out->fume     = (ov_flags_of(type) & PBOV_FUME) ? 1 : 0;
	out->forward  = out->fume;
	/* v371 大海菇：攻击方式对齐大喷菇（同一条 4.5 格前向线段 + 穿盾），
	 * 额外允许雾气命中潜水僵尸等水下目标（can_hit_aquatic）。 */
	if (!strcmp(r->saveName, "PlantFumeSeaShroom")) out->can_hit_aquatic = 1;
	/* v371 章鱼忧郁菇：每发子弹（4 连爆的每一记）挂 2dps DOT + 累积减速 1%。 */
	if (!strcmp(r->saveName, "PlantSquidGloomShroom")) out->squid_dot = 1;
	/* SpikeShroom uses a 2000-unit forward segment, not a centred rectangle. */
	if (!strcmp(r->saveName, "PlantSpikeShroom")) out->forward = 2;
	/* v306：全息激光坚果 = 身前 width 像素的一条横线（用户 2026-11-15
	 * 「攻击范围改成身前两格」）。表里 meleeWidth=160（2 格 × 80 设计像素），
	 * 与 forward==2 一样按 S() 折算成屏幕距离；居中矩形那一套会让它连
	 * 身后十几格一起打，与「激光朝前射」的表现完全对不上。 */
	if (!strcmp(r->saveName, "PlantWallnutQX")) out->forward = 3;
	out->cherry   = (ov_flags_of(type) & PBOV_CHERRY) ? 1 : 0;
	/* v141：6号路灯花的伤害事件是 TowerDefenseCharacterEventHurt，
	 * damageFlags=2 (HITBODY)。范围走下面的 gridCols/gridRows 覆盖表
	 * （3x3 格），与大喷菇雾气的前向线段无关，故用独立位表达。 */
	out->hit_body = !strcmp(r->saveName, "PlantPlanternSix");
    /* StressShroom replaces the component's default 100px shapes at runtime:
     * six cardinal segments of 6.5 grid units, base damage 20 and 2s cadence.
     * The event carries damageFlags=2, as for the fume family. */
    out->stress_cross = !strcmp(r->saveName, "PlantStressShroom");
    if (out->stress_cross) {
        out->interval=2.0f; out->damage=20; out->fume=1;
        out->forward=0; out->checkLine=0;
    }

	/* 大喷菇家族的攻击间隔写在 C# 导出属性里：Godot 只在值 ≠ 默认值时
	 * 才序列化，.res 里抓不到，数据表退回 AttackComponent 默认 1.5s。
	 *   TowerDefensePlantFumeShroom.cs:42   _fireInterval = 2.0
	 *   TowerDefensePlantFumeShroomC.cs:42  _fireInterval = 1.5
	 * fireInterval 的 setter 直接写 attackComponent.attackInterval，
	 * 所以这就是喷射周期（不是射击间隔）。用覆盖表补回来。
	 * 大喷菇 projectile=0 / pb_is_shooter()==0，复用 s_ov_fire 不会
	 * 影响任何 FireComponent 分支。 */
	if (out->fume && type > 0 && type <= TD_PLANT_COUNT) {
		ensure_override_cache();
		if (s_ov_fire[type] > 0.0f) out->interval = s_ov_fire[type];
	}

	/* 格范围：优先取「代码级行为」覆盖表。
	 * 忧郁菇家族等 AOE 植物的真实范围是
	 * AttackComponent.SetCheckAreaGridRadius() 设定的格半径，
	 * 不在 .res 里，数据表拿不到（见 plant_behavior_overrides.h）。 */
	out->gridCols = 0;
	out->gridRows = 0;
	if (type > 0 && type <= TD_PLANT_COUNT) {
		ensure_override_cache();
		if (s_ov_cols[type] >= 0 || s_ov_rows[type] >= 0) {
			out->gridCols = s_ov_cols[type] > 0 ? s_ov_cols[type] : 0;
			out->gridRows = s_ov_rows[type] > 0 ? s_ov_rows[type] : 0;
		}
	}
	return 1;
}

int pb_is_smash(int type) {
	return (ov_flags_of(type) & PBOV_SMASH) ? 1 : 0;
}


/* 是否真的会发射弹丸（判据是「有真实弹种」，不是 fireInterval）。
 * 忧郁菇这类植物 fireInterval 非 0（它借这个字段表示攻击节奏），
 * 但 projectile=0，不能送进射击分支。 */
int pb_is_shooter(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return 0;
	return r->projectile > 0;
}

/* ---- 啃食与碰撞判定（v16）---- */

/* CHARACTER_PHYSIQUE_TYPE 位定义（照抄 TowerDefenseEnum.cs:99） */
#define TD_PHY_NUT      0x001   /* 坚果类：有身体，僵尸会啃 */
#define TD_PHY_POT      0x002
#define TD_PHY_LILYPAD  0x004
#define TD_PHY_COFFEE   0x008   /* 漂浮：僵尸从下面走过 */
#define TD_PHY_SPIKE    0x010   /* 地刺：普通僵尸直接走过 */
#define TD_PHY_VASE     0x020
#define TD_PHY_LIGHT    0x040
#define TD_PHY_JALAPENO 0x080
#define TD_PHY_CAT      0x100

int pb_can_be_eaten(int type) {
	return pb_can_be_targeted(type, TD_ZCOLL_NORMAL);
}

/* v90：TowerDefenseCharacter.cs:4771 CanCollision() 的真实语义。
 * 以前 pb_can_be_eaten() 把攻击者 coll 写死成 1，于是巨人（coll=41）
 * 也看不见 mask=8 的地刺/地刺王；反编译里巨人是通过
 * TowerDefenseZombieGargantuarBase.cs:417 CanCollision(...) 选中地刺的。 */
int pb_can_be_targeted(int type, int attacker_coll) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return 0;
	/* 漂浮类（咖啡伞/阳光豆/咖啡豆）：不论碰撞位如何都不进地面目标表 */
	if (r->physiqueTypeFlags & TD_PHY_COFFEE) return 0;
	/* 显式「不可被吃」标签（TD_AF_NOEAT）对所有攻击方都生效 */
	int flags = 0;
	if (meta_get(type, &flags, NULL, NULL, NULL, NULL, NULL, NULL, NULL) &&
	    (flags & TD_AF_NOEAT)) return 0;
	if (r->maskFlags == 0) return 1;
	return (attacker_coll & r->maskFlags) != 0;
}

/* v90：单次砸击 / 碾压伤害上限。数据表见 orig/td_plant_smash.h，
 * 表外植物返回 -1（不封顶 = 一锤必杀 / 一次碾碎）。 */
float pb_smash_hurt(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	return r ? td_plant_smash_hurt(r->saveName) : -1.0f;
}

float pb_spike_hurt(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	return r ? td_plant_spike_hurt(r->saveName) : -1.0f;
}

/* ---- v302 原始钢刺果（PlantTallnutPS）：受击反冲 + 单次伤害封顶 ------
 * pck 的 .res 给它配了 5 个伤害上限，全部 = 1000：
 *   smashHurt / spikeHurt / biteHurt / dragHurt / explosionHurt
 * 即「任何一次冲击最多打掉 1000 血」，8000 血至少挨 8 下；文案
 * 「钢铁般坚硬的远古高坚果，抵抗冲击时会予以反冲」说的就是这件事。
 * 砸击 / 碾压那两路封顶早就由 pb_smash_hurt() / pb_spike_hurt() 在僵尸侧
 * 落地（td_plant_smash.h 里这两株都是 1000/1000）；这里补齐另外一路
 * （啃食 / 敌方子弹爆炸），并给两处反伤分支提供统一判据。
 * PlantSpikeShroom（雷果子）本来就有反伤，一并纳入名单，别再两套硬编码。 */
int pb_is_impact_thorn(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0;
	return !strcmp(r->saveName, "PlantSpikeShroom") ||
	       !strcmp(r->saveName, "PlantTallnutPS");
}

/* 单次伤害上限（biteHurt / dragHurt / explosionHurt）；0 = 不封顶。
 * 只对啃食与子弹/爆炸生效 —— 砸击、碾压各有自己的 smashHurt / spikeHurt
 * 口径（一次挥锤可能有多段 hits，不能在这里再钳一次）。 */
float pb_impact_hurt_cap(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0.0f;
	return !strcmp(r->saveName, "PlantTallnutPS") ? 1000.0f : 0.0f;
}

/* v302：啃一口反回去多少伤害。数值集中在这一处，战斗侧不再分档。
 *  · 原始钢刺果：全额反冲、单口封顶 200（225 阳光 / 8000 血的紫卡，
 *    文案「抵抗冲击时会予以反冲」，反伤要看得见）；
 *  · 雷果子：沿用原有口径 1/3 反弹、封顶 80，不改动既有平衡。 */
float pb_impact_bite_reflect(int type, float hurt) {
	const TowerDefensePlantRow *r = row_of(type);
	if (hurt <= 0.0f) return 0.0f;
	if (r && r->saveName && !strcmp(r->saveName, "PlantTallnutPS"))
		return hurt > 200.0f ? 200.0f : hurt;
	float v = hurt / 3.0f;
	return v > 80.0f ? 80.0f : v;
}

/* ---- v312 水晶蜗牛（PlantIceStinky）：被啃一口就冻住啃食者 -------
 * 原作 TowerDefensePlantIceStinky.AttackDeal("Eat") 里调 AddBuffForzen()：
 *   BuffFrozen.time = forzenTime；Exit 再补一发 IceSpeedDown。
 * 施加点是 battle_zombies.c 啃食分支的「咬合拍」（chomp_now，等价于原作
 * AttackDeal("Eat") 事件帧），所以是「吃一口冻一次」，不是接触即冻。
 * 秒数按用户口径 2 秒（原作 .res 的 forzenTime 是 5，这里不跟）。
 * 战斗侧只读本函数，不再硬编码株名。 */
float pb_bite_freeze_sec(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0.0f;
	if (!strcmp(r->saveName, "PlantIceStinky")) return 2.0f;
	return 0.0f;
}

int pb_is_spike(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return 0;
	return (r->physiqueTypeFlags & TD_PHY_SPIKE) != 0;
}

/* 高个阻挡物：撑杆跳僵尸跳不过、跳跳僵尸要掉杆。
 *
 * 原作 TowerDefenseZombiePolevaulter.IsTallJumpBlocker：
 *   candidate.instance.height >= CHARACTER_HEIGHT.TALL
 * PvZ1 反编译里是硬编码两个 seed（00525dc0_Zombie_UpdateZombiePolevaulter.diff）：
 *   aPlant->mSeedType == SeedType_SEED_TALLNUT ||
 *   aPlant->mSeedType == SeedType_SEED_GIANT_WALLNUT
 * 杂交版植物扩到 179 株，改按数值化的 height 判定，语义同上。
 *
 * 【v101】这里原来是 4 个名字的白名单，注释还写着「只收录能进 115 株卡池
 * 的 4 种，其余 9 种无立绘上不了场」—— 那条前提早就不成立了：
 *   · 卡池已经扩到 179 株，7 种 TALL 植物全都在册；
 *   · 白名单恰好漏掉了 **PlantTallnut（高坚果本体）** 和 PlantTallnutPS
 *     （原始钢刺果）、PlantPumpkinFort（南瓜堡垒）。
 * 后果就是用户看到的：撑杆跳僵尸直接跳过普通高坚果，机制和原作不符。
 *
 * 现在改成查数据表（orig/td_plant_height.h，由 tools/gen_plant_height.py
 * 从 work/plant_full.json 生成），height >= TALL(3) 即算高植物。
 * 以后新增高坚果族只要重跑生成器，不会再漏。 */
int pb_is_tall(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0;
	return td_plant_is_tall(r->saveName);
}

/* v144：植物高度带（TowerDefenseEnum.CHARACTER_HEIGHT）。
 * 表外 / 未知类型返回 NORMAL(2)，与原作 TowerDefenseCharacterConfig.height
 * 的默认值一致（未声明 height 的 282 株都是 NORMAL）。
 *
 * 用途：僵尸直线弹命中植物时按原作 TowerDefenseProjectile.CanHitCharacter
 * 判高度——NORMAL 高度的豌豆打不到 LOW/GROUND 的矮植物。 */
int pb_plant_height(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return TD_HEIGHT_NORMAL;
	return td_plant_height(r->saveName);
}

int pb_spike(int type, PbSpike *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out) return 0;

	/* 1) 必须是地刺（physiqueTypeFlags & SPIKE）
	 * 2) 必须自带范围攻击组件（MELEE_AREA）
	 *
	 * 第 2 条把「地刺西瓜投手 PlantMelonpultSpike」排除掉：
	 * 它虽然带 SPIKE 位（会被巨人/冰车优先盯上），但自身是 3 秒一发的
	 * 投手（TowerDefensePlantMelonpultSpike.cs 只有 FireComponent），
	 * 没有 AttackComponent 的踩踏伤害，数据表 flags=0x2000404 也没有
	 * MELEE_AREA。若不加这条，投手会被误判成地刺而凭空扎人。 */
	if (!(r->physiqueTypeFlags & TD_PHY_SPIKE)) return 0;
	int flags = 0;
	if (!meta_get(type, &flags, NULL, NULL, NULL, NULL, NULL, NULL, NULL)) return 0;
	if (!(flags & TD_AF_MELEE_AREA)) return 0;

	/* 3) 判定框必须真的「只覆盖脚下」。
	 * 有些植物（雷果子 PlantSpikeShroom，flags=0x2C20004）也带 SPIKE 位和
	 * MELEE_AREA，但它的大范围参数是 .res 里的**爆炸预览框**（2000x2000），
	 * 真实行为是「被啃死时亡语爆炸 1000」（已由 PBOV_DEATH_EXPLODE 处理）。
	 * 若按踩踏结算，它会变成每 2 秒对全场僵尸掉 80 血的怪物。
	 * 地刺的判定框只有 73 宽（< 1 格），据此区分。 */
	if (r->meleeWidth > CELL_W * 1.5f || r->meleeHeight > CELL_H * 4.0f) return 0;

	/* 4) 同理排除「爆炸型」地刺。 */
	if (flags & TD_AF_EXPLODE) return 0;

	/* 判定框与伤害直接取数据表（已由 .res 的 ComponentSet 抓出：
	 * checkShape RectangleShape2D size=[73,33]，脚本 attack=20）。 */
	out->width    = r->meleeWidth  > 0.0f ? r->meleeWidth  : 73.0f;
	out->height   = r->meleeHeight > 0.0f ? r->meleeHeight : 33.0f;
	out->damage   = (r->meleeDamage > 0.0f ? (int)r->meleeDamage : 20) / 2; /* 2026-11-17: all ground-spike damage halved. */

	/* 攻击间隔取各植物脚本的 fireInterval。
	 * 数据表的 meleeInterval 由生成器统一填了兜底值（多为 1.5），
	 * 对地刺花盆（真实 1.0）不准，所以这里优先按脚本值校正。
	 * 这三条是「脚本里写死的初始值」，不是玩法补丁：
	 *   TowerDefensePlantCorntrop.cs:44   _fireInterval = 1.5
	 *   TowerDefensePlantPotSpike.cs:46   _fireInterval = 1.0
	 *   TowerDefensePlantSpikeRock.cs:36  _fireInterval = 0.75 */
	{
		const char *n = r->saveName;
		float iv = r->meleeInterval > 0.0f ? r->meleeInterval : 1.5f;
		if (n && strcmp(n, "PlantPotSpike") == 0)              iv = 1.0f;
		else if (n && strcmp(n, "PlantSpikeRock") == 0)        iv = 0.75f;
		else if (n && strcmp(n, "PlantCorntrop") == 0)         iv = 1.4f;
		/* v308：寒冰地刺脚本 _fireInterval = 1.0
		 * （TowerDefensePlantCaltropSnow.cs:47 `private double _fireInterval = 1.0;`），
		 * 数据表 meleeInterval 被生成器填成兜底 1.5 -> 实际比原作慢 50%。
		 * 用户 2026-11-15 要求地刺数值对齐原作。 */
		else if (n && strcmp(n, "PlantCaltropSnow") == 0)      iv = 1.0f;
		out->interval = iv;
	}
	return 1;
}

/* ---- 地刺攻击音（按植物配置） ----
 *
 * 原版 AttackComponentDefinition 里只有 eatAudio / plantDefeatAudio（那是
 * 「啃植物」的音），地刺自己扎人的攻击音是逐株在 OnAttack 回调里直接播的：
 *   TowerDefensePlantCorntrop.cs:107  Attack()          -> "ProjectileThrow"
 *   TowerDefensePlantPotSpike.cs:91  Attack()          -> "ProjectileThrow"
 *   TowerDefensePlantSpikeRock.cs:89 ComponentAttack() -> "ProjectileThrow"
 *   TowerDefensePlantCaltrop.cs:88                    -> "ProjectileThrow"
 *   TowerDefensePlantSpikeShroom.cs:147 Attack()      -> "Spike"
 *
 * 另外 FireComponent.cs:358 的默认 fireAudioName 也是 "ProjectileThrow"，
 * 说明这是「发射/投掷」类攻击的通用短音（0.31s），而 "Spike" 是 1.48s 的
 * 长刺音，只有雷果子（亡语爆炸株，pb_spike 已排除）等少数植物用。
 * 移植版此前对 pb_spike() 覆盖的所有地刺一律播 "Spike"，于是玉米地刺
 * （15% 概率投 Butter，玩家俗称「黄油地刺」）等株攻击时听感拖沓、和踩踏
 * 拍点对不上。
 *
 * "ProjectileThrow" 在 Godot 的 AudioManager 里是随机变体音，本工程拆成
 * 常驻的 ProjectileThrow0 / ProjectileThrow1 两条 PCM，故 variants=2。
 * 以后新增地刺只要在这里加一行，战斗层不用改。 */
typedef struct {
	const char *plant;
	const char *sfx;
	int variants;
} SpikeAttackSfx;

static const SpikeAttackSfx SPIKE_ATTACK_SFX[] = {
	{ "PlantCorntrop",    "ProjectileThrow", 2 },
	{ "PlantPotSpike",    "ProjectileThrow", 2 },
	{ "PlantSpikeRock",   "ProjectileThrow", 2 },
	{ "PlantCaltrop",     "ProjectileThrow", 2 },
	{ "PlantSpikeShroom", "Spike",           1 },
};

const char *pb_spike_attack_sfx(int type, int *variants) {
	const TowerDefensePlantRow *r = row_of(type);
	const char *n = r ? r->saveName : NULL;
	if (variants) *variants = 1;
	if (n) {
		for (int i = 0; i < (int)(sizeof(SPIKE_ATTACK_SFX) /
		                         sizeof(SPIKE_ATTACK_SFX[0])); i++)
			if (strcmp(n, SPIKE_ATTACK_SFX[i].plant) == 0) {
				if (variants) *variants = SPIKE_ATTACK_SFX[i].variants;
				return SPIKE_ATTACK_SFX[i].sfx;
			}
	}
	return "Spike";   /* 未登记的地刺保持原长刺音，避免行为回归 */
}

/* ---- 一次性爆炸 ---- */

/* 解析爆炸参数。
 *   want_death = 0 -> 只要「种下即炸」型（ONESHOT / 有 explodeRange）
 *   want_death = 1 -> 只要「亡语爆炸」型（EXPLODE 但非 ONESHOT）
 * 覆盖表（plant_behavior_overrides.h）优先：辣椒系的 explodeMethod
 * 和 explodeRange 在 .res 里抓不到，只能从这里补。 */
static int explode_resolve(int type, PbExplode *out, int want_death) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out) return 0;
	int flags = 0;
	if (!meta_get(type, &flags, NULL, NULL, NULL, NULL, NULL, NULL, NULL)) return 0;

	/* 【v40】「这株到底会不会炸」的判据从「只看 AF 位」放宽成
	 * 「AF 位 或 覆盖表 method>=0」。
	 *
	 * 根因：辣椒系 6 株的 ExplodeComponentDefinition 是**独立资源**
	 *   Scene/TowerDefensePlantXxxExplodeDefinition.res
	 * 由 ComponentSet.Components[] 二次引用；plant_attrs.py 只扫主定义，
	 * 于是 flags 解析出来是空的（一个 AF 位都没有），这道门把它们全挡在
	 * 门外 —— 覆盖表里写好的 explodeMethod / explodeJalaNum 一次都没被
	 * 读到，种下去就是纯摆件。实测这 6 株的 ExplodeDefinition.res 里
	 * ExplodeComponentDefinition、explodeMethod=Line/Slash/Cross、
	 * explodeJalaNum 都是齐的。
	 *
	 * 覆盖表本来就是「反编译源码读到、.res 又抓不到」的兜底
	 * （见 plant_behavior_overrides.h 头注释），method>=0 即代表原作有
	 * ExplodeComponent，可以据此认定能炸。详见植物图鉴附录 A.1。 */
	unsigned int of = ov_flags_of(type);
	int has_ov = 0;
	if (type > 0 && type <= TD_PLANT_COUNT) {
		ensure_override_cache();
		has_ov = s_ov_method[type] >= 0;
	}
	int af = (flags & TD_AF_EXPLODE) ? 1 : 0;
	if (!af && !has_ov) return 0;

	int oneshot = (flags & TD_AF_ONESHOT) ? 1 : 0;
	int is_death = (of & PBOV_DEATH_EXPLODE) ? 1 : 0;
	/* 亡语型 = 显式标记，或「EXPLODE 但无 ONESHOT 且数据表范围=0」 */
	if (!is_death && af && !oneshot &&
	    r->explodeRangeX <= 0.0f && r->explodeRangeY <= 0.0f)
		is_death = 1;
	if (want_death != is_death) return 0;

	/* 覆盖表优先 */
	if (has_ov) {
		out->method   = s_ov_method[type];
		out->jalaMask = s_ov_jala[type];
		out->rangeX   = s_ov_rx[type];
		out->rangeY   = s_ov_ry[type];
		out->hurt     = s_ov_hurt[type] > 0.0f ? s_ov_hurt[type] : 1800.0f;
		return 1;
	}

	/* 数据表路径 */
	if (r->explodeRangeX <= 0.0f && r->explodeRangeY <= 0.0f) return 0;
	out->method   = PB_EXP_RANGE;
	out->jalaMask = 0;
	out->rangeX = r->explodeRangeX;
	out->rangeY = r->explodeRangeY;
	out->hurt   = r->explodeHurt > 0.0f ? r->explodeHurt : 1800.0f;
	return 1;
}

int pb_explode(int type, PbExplode *out) {
	return explode_resolve(type, out, 0);
}

int pb_death_explode(int type, PbExplode *out) {
	return explode_resolve(type, out, 1);
}

/* 灰烬型自爆引信，见头文件注释。 */
float pb_explode_fuse(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0.0f;

	/* 不是一次性爆炸（含亡语型：亡语是「被啃死才炸」，没有引信） */
	PbExplode ex;
	if (!pb_explode(type, &ex)) return 0.0f;

	/* 土豆雷：上膛 15s 后靠接触引爆，不是到点自爆 */
	if (pb_is_potato_mine(type)) return 0.0f;

	for (int i = 0; i < TD_EXPLODE_FUSE_COUNT; i++) {
		if (strcmp(TD_EXPLODE_FUSE[i].name, r->saveName) == 0)
			return TD_EXPLODE_FUSE[i].fuse;
	}
	return PB_EXPLODE_FUSE_DEFAULT;
}

/* ---- 成长（GrowUpComponent）----
 * 全库 8 株植物挂了这个组件（pck 475 个 ComponentSet 全扫确认），
 * growUpTime 一律 60s；另有 2 只小鬼僵尸用 Imp 变体（25s），僵尸侧未移植。
 * 原作 OnGrow(int reach) 在 reach==0 时一次性把产量/伤害/生命改成成长后数值
 * （不是每级累加），同时 GrowUpComponent 自己把 transformPoint 缩放到
 * growUpSize[0]（1.25 / Large 1.5），带 1s 补间 —— 这是「长大」唯一可见的表现。 */
int pb_grow(int type, PbGrow *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName || !out) return 0;
	for (int i = 0; i < TD_PLANT_GROW_COUNT; i++) {
		if (strcmp(TD_PLANT_GROW[i].name, r->saveName)) continue;
		out->grow_time   = TD_PLANT_GROW[i].grow_time;
		out->sun_after   = TD_PLANT_GROW[i].sun_after;
		out->dmg_after   = TD_PLANT_GROW[i].dmg_after;
		out->hp_add      = TD_PLANT_GROW[i].hp_add;
		out->scale_after = TD_PLANT_GROW[i].grow_scale;
		return out->grow_time > 0.0f;
	}
	return 0;
}

/* ---- 土豆雷型（PotatoComponent，v25）----
 * 判定见 plant_behavior.h 的注释。这里只做三件事：
 *   1) 必须是 MINE + EXPLODE + ONESHOT（排除忧郁菇家族 / 墓碑埋雷者）
 *   2) 必须真的是「接触爆炸」，即 pb_explode() 解得出来且是 Range 型
 *   3) 不能是亡语爆炸（那样是「被啃死才炸」，没有上膛概念） */
int pb_is_potato_mine(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return 0;
	int flags = 0;
	if (!meta_get(type, &flags, NULL, NULL, NULL, NULL, NULL, NULL, NULL)) return 0;
	/* v316：火爆地雷 PlantPotatoMineR 是「上膛后整行接触引爆」的土豆雷
	 * 变体，但它的 ExplodeComponentDefinition 是独立资源，数据表只抓到
	 * MINE|ONESHOT、没有 EXPLODE 位；而且覆盖表给的 explodeMethod 是
	 * Line，不是 Range。旧判据（三标志齐全 + 必须 Range）把它判成非地雷，
	 * 于是：
	 *   pb_mine_arm_time() 返回 0  -> 种下那一帧 armed 就是真；
	 *   pb_explode_fuse()  落到默认 1.167s -> 引信到点无条件自爆。
	 * 表现出来就是「一放下就炸、根本不等人踩」。
	 * 现在放宽成「MINE|ONESHOT 且能解出一次性爆炸」：
	 *   · Range 型仍要求 EXPLODE 位 —— 排除 PlantGloomSquash /
	 *     PlantCherryMine 这类只是拿 MINE 位做接触判定的窝瓜 / 樱桃系；
	 *   · Line 型（当前只有火爆地雷）允许缺 EXPLODE 位。辣椒系没有 MINE
	 *     位，照旧走各自的引信，不会被误判成地雷。 */
	if ((flags & (TD_AF_MINE | TD_AF_ONESHOT)) != (TD_AF_MINE | TD_AF_ONESHOT))
		return 0;
	/* 亡语爆炸（EXPLODE 但非 ONESHOT）不会走到这里，这里再兜一层：
	 * pb_death_explode 解得出来就说明它其实是亡语型，不是地雷。 */
	PbExplode dx;
	if (pb_death_explode(type, &dx)) return 0;

	PbExplode ex;
	if (!pb_explode(type, &ex)) return 0;
	/* 有上膛→踩炸时序的两种形态：
	 *   Range —— 以自身为中心的矩形（土豆雷家族）；
	 *   Line  —— 落点接触引爆、伤害铺满整行（火爆地雷）。
	 * 其余形态仍是「种下即爆 / 被啃死才炸」，不适用上膛。 */
	if (ex.method == PB_EXP_LINE) return 1;
	if (ex.method != PB_EXP_RANGE) return 0;
	/* Range 型必须真的有 EXPLODE 位（见上面的说明）。 */
	if (!(flags & TD_AF_EXPLODE)) return 0;
	return 1;
}

/* 上膛时间。三株土豆雷的 .scn 里 readyTime 都是 15.0：
 *   TowerDefensePlantPotatoMine.scn      readyTime = 15.0
 *   TowerDefensePlantSunMine.scn         readyTime = 15.0
 *   TowerDefensePlantIceSunMine.scn      readyTime = 15.0
 * 原作 ReadyEntered() 里 StartReadyTimer(max(0, readyTime))，
 * 计时器走完才 ReadyRise -> Rise 动画 -> ToCharge（isCharge = true）。
 * Rise 动画约 0.5 秒，这里并进上膛时间，取 15.0 整。 */
float pb_mine_arm_time(int type) {
	if (!pb_is_potato_mine(type)) return 0.0f;
	/* v171：土豆雷（仅 PlantPotatoMine）上膛/生长加快 2 秒：15 -> 13。
	 * 其它变体（阳光/寒光/全息/火爆）仍按原作 15 秒，不动。 */
	const TowerDefensePlantRow *r = row_of(type);
	if (r && r->saveName && !strcmp(r->saveName, "PlantPotatoMine")) return 13.0f;
	/* v303：全息土豆雷改成可重复出土，维护者定 35 秒一轮（炸完钻回地下，
	 * 重新走一遍 Ready -> Rise -> 上膛）。其余变体仍是原作 15 秒。 */
	if (r && r->saveName && !strcmp(r->saveName, "PlantPotatoMineQX")) return 35.0f;
	return 15.0f;
}

int pb_can_shoot_back(int type) {
	if (ov_flags_of(type) & PBOV_SHOOT_BACK) return 1;
	/* v79 热狗射手：TowerDefensePlantHotDogFireComponentDefinition.res 里
	 * 同时有 AabbRay2DResource_forward / _backward（backward 的
	 * TargetPosition = -2000，即整行向左索敌），图鉴也说「两面发射子弹」。
	 * 它和裂荚类不同：左右两个头各占一格，属于 extendGrid 的两格植物，
	 * 前后独立开火由 battle_plants.c 的 both 分支处理。 */
	const TowerDefensePlantRow *d = row_of(type);
	return d && d->saveName && !strcmp(d->saveName, "PlantHotDog");
}

int pb_is_magnet(int type) {
	return (ov_flags_of(type) & PBOV_MAGNET) ? 1 : 0;
}

int pb_is_gravebuster(int type) {
	return (ov_flags_of(type) & PBOV_GRAVE) ? 1 : 0;
}

/* ---- 组件级特殊机制（v19 新增）----
 *
 * 这三类植物的共同点是：数据表里**一个字段都没有**，
 * 全部行为都写在 C# 组件的 Execute/Processing 里，自动生成的数据表抓不到。
 * 判据只能来自覆盖表的位标记。 */

/* 三叶草：BloverComponent.Execute() -> 吹飞/击退 -> OnBlowOver -> Destroy() */
int pb_is_blower(int type) {
	return (ov_flags_of(type) & PBOV_BLOWER) ? 1 : 0;
}

/* 三叶草击退参数（v27）。
 *
 * 以前统一按「0.5 格」处理，这个值是 C# 里 BloverComponent.blowLength 的
 * **字段默认值**，但每株的实际 .res 都覆盖了它，而且差得很远：
 *
 *   PlantBlover            blowLength = 0.0        -> 地面僵尸根本不动
 *   PlantCactusBlover      未覆盖 -> 默认 0.5 / 2.0s，且 checkPhysiqueHuge=false
 *   PlantSnowBlover        1.0 / 0.5s  checkPhysiqueHuge=true
 *   PlantCoffeeBlover      1.0 / 0.5s  checkPhysiqueHuge=true
 *   PlantHypnoBlover       0.0
 *   PlantFeverBlover       0.0 / blowTime=15.0
 *   PlantThreeCactusBlover 0.2 / 0.5s, checkLine=true, 空中 0.3 且不吹出
 *
 * 另外巨大单位（巨人/冰车）只有在 checkPhysiqueHuge=true 时才推得动，
 * 原作 CanProcessTarget 里直接把它们从目标表里剔掉。
 *
 * 【v35 刺雨考证】BloverComponent.cs 字段默认值：
 *   projectileRowNum=20 / projectileBatchInterval=0.1s /
 *   projectileHeightOffsetRange=(10,60) / projectileSpeedRange=(400,800) /
 *   projectileLeftSpawnX=-50。
 *   逐个解析 8 个 BloverComponentDefinition.res 后确认：只有
 *   CactusBloverComponentDefinition 的 projectileDataList=[Spike
 *   (penetrateNum=-1, overridePenetrateNum=true)] 非空，
 *   SpawnProjectileWaves 里 waveCount=projectileRowNum（其余变体弹表为空，
 *   只走 WaitAsync(blowTime)）。刺雨每波对每一行发一枚：
 *   SpawnProjectile(owner, manager, i=1..lineCount, ...) 与种植行无关。 */
typedef struct {
	const char *name;
	PbBlover    v;
} BloverRow;

static const BloverRow s_blovers[] = {
	/* name                     length huge  air   time  hugeOK airOut checkLine rain */
	{ "PlantBlover",            { 0.0f, 0.0f, 0.5f,  2.0f, 0, 1, 0, 0 } },
	{ "PlantCactusBlover",      { 0.5f, 0.5f, 0.5f,  2.0f, 0, 1, 0, 1 } },
	/* v386：寒冰三叶草吹飞距离 +1 格（1.0->2.0 / 巨人 0.5->1.5）；
	 * rain=2 = 冰豌豆雨（rain=1 是仙人三叶草刺雨）。 */
	{ "PlantSnowBlover",        { 2.0f, 1.5f, 0.5f,  0.5f, 1, 1, 0, 2 } },
	{ "PlantCoffeeBlover",      { 1.0f, 0.5f, 0.5f,  0.5f, 1, 1, 0, 0 } },
	{ "PlantHypnoBlover",       { 0.0f, 0.0f, 0.5f,  2.0f, 1, 1, 0, 0 } },
	{ "PlantFeverBlover",       { 0.0f, 0.0f, 0.0f, 15.0f, 1, 1, 0, 0 } },
	{ "PlantLuckyBlover",       { 0.5f, 0.5f, 0.5f,  2.0f, 0, 1, 0, 0 } },
	{ "PlantThreeCactusBlover", { 0.2f, 0.0f, 0.3f,  0.5f, 0, 0, 1, 0 } },
};

int pb_blover(int type, PbBlover *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out) return 0;
	for (unsigned i = 0; i < sizeof(s_blovers) / sizeof(s_blovers[0]); i++) {
		if (strcmp(r->saveName, s_blovers[i].name) == 0) {
			*out = s_blovers[i].v;
			return 1;
		}
	}
	/* 没登记的变体：按 C# 字段默认值（不推巨人，无刺雨） */
	out->length = 0.5f;
	out->hugeLength = 0.5f;
	out->airLength = 0.5f;
	out->time = 2.0f;
	out->hugeAllowed = 0;
	out->airOut = 1;
	out->checkLine = 0;
	out->rain = 0;
	return 1;
}

/* 加农炮：CannonComponent（装填完成后玩家手动选点，抛射后落点范围伤害） */
int pb_is_cannon(int type) {
	return (ov_flags_of(type) & PBOV_CANNON) ? 1 : 0;
}

/* v164：7 门手动炮的逐株参数。数据来源（每一条都核过 pck + 反编译）：
 *
 * 炮弹（Registry/Projectile/Config/CannonCob/<名字>.tres 的 projectileScene
 * -> Asset/Config/Projectile/.../<名字>.tscn 的 sprite scale）：
 *   CobCannonCob 162x78 / IceCobCannonCob 179x85 / GarCobCannonCob 99x78 /
 *   DoomCobCannonCob 84x78 均 scale 1.0；PotatoCobCannonCob 80x59、
 *   PumpkinCannonCob 93x59 是 scale 0.6；PeaCobCannonCob 162x78 scale 1.5。
 *
 * restTime（各植物类里 private double _restTime 的字段初值；7 株的
 * Definition .res 都没序列化这个值，所以一律取类默认）：
 *   CobCannon 35.0，其余 6 株 30.0（Ice/Doom/Pumpkin/Gar/Potato/Pea）。
 *
 * 落点伤害与范围（hitEffect 场景的 Eventlist + CreateExplode 的 rangeSize）：
 *   Cob/Ice/Pea/Doom/Potato/Pumpkin 的 Eventlist 都是 ExplodeHurt，
 *   TowerDefenseCharacterEventExplodeHurt.num 默认 1800.0（只有
 *   PeaCobCannonExplode.tscn 显式写了 num=1800），所以伤害一致；
 *   rangeSize 逐株不同：Cob/Ice/Pea (1.5,1.5) => 3x3、
 *   Doom (2.5,2.5) => 5x5、Potato/Pumpkin (1.0,0.2) => 单格。
 *   Gar 没有 CreateExplode，伤害来自 projectileData.baseDamage=3000 的
 *   Bomb(1.5,1.5) 范围判定，落点再种一个花瓶僵尸。
 *
 * 附加效果（各自 Explode 脚本的 _Ready）：
 *   Ice   -> TowerDefenseCharacter.CreateColdEffect(camp, gridPos)：全场冰冻
 *   Doom  -> AudioPlay("ExplodeDoomShroom") + Plant("CraterDayGround")：留弹坑
 *   Potato-> SunCreate(50)；落点没打到东西时改种 PlantSunMine
 *   Pumpkin-> 落点没打到东西时改种 PlantPumpkin
 *   Gar   -> Plant("VaseZombie") 是原版；本移植落点直接生成魅惑橄榄球僵尸
 *   Pea   -> PeaCobCannonExplode：10 波 x 36 向 Pea（另见 pea_bomb 通道）
 */
static const struct { const char *name; PbCannonSpec v; } s_cannon_specs[] = {
	{ "PlantCobCannon",       { "CobCannonCob",       35.0f, 1800.0f, 1, PB_LAND_NONE       } },
	{ "PlantIceCobCannon",    { "IceCobCannonCob",    30.0f, 1800.0f, 1, PB_LAND_FREEZE_ALL } },
	{ "PlantDoomCobCannon",   { "DoomCobCannonCob",   30.0f, 1800.0f, 2, PB_LAND_CRATER     } },
	{ "PlantPumpkinCannon",   { "PumpkinCannonCob",   30.0f, 1800.0f, 0, PB_LAND_PUMPKIN    } },
	{ "PlantGarCobCannon",    { "GarCobCannonCob",    30.0f, 3000.0f, 1, PB_LAND_HYPNO_ZOMBIE } },
	{ "PlantPotatoCobCannon", { "PotatoCobCannonCob", 30.0f, 1800.0f, 0, PB_LAND_SUN50      } },
	{ "PlantPeaCannon",       { "PeaCobCannonCob",    30.0f, 1800.0f, 1, PB_LAND_PEA_BOMB   } },
};

int pb_cannon_spec(int type, PbCannonSpec *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out || !pb_is_cannon(type)) return 0;
	for (unsigned i = 0; i < sizeof(s_cannon_specs) / sizeof(s_cannon_specs[0]); i++) {
		if (strcmp(r->saveName, s_cannon_specs[i].name) == 0) {
			*out = s_cannon_specs[i].v;
			return 1;
		}
	}
	/* 有 PBOV_CANNON 但没登记（新加的炮）：退化成经典玉米炮的落点，
	 * 弹种仍用 CabbageCob，至少不会不出弹。 */
	out->shell  = "CabbageCob";
	out->reload = 35.0f;
	out->dmg    = 1800.0f;
	out->aoe    = 1;
	out->land   = PB_LAND_NONE;
	return 1;
}

/* v91：装填时长单一口径。以前散落在 comp_cannon_update 里一个三元
 * 表达式，手动开火后「就绪判定 / 进度显示 / 发射清零」都要用，
 * 收口到这里避免三处漂移。v164：改由 s_cannon_specs 提供（Cob 35s）。 */
float pb_cannon_reload(int type) {
	PbCannonSpec sp;
	if (pb_cannon_spec(type, &sp)) return sp.reload;
	return 35.0f;
}

/* v163：firstRestTime = 3.0s（CannonComponent.cs:42 的字段默认值，
 * 只有僵尸方的 NormalZombieCobCannonDefinition.res 覆写成 15）。
 * 7 株植物炮的 Definition .res 都没写这个字段，所以一律 3 秒。 */
float pb_cannon_initial_charge(int type) {
	if (!pb_is_cannon(type)) return 0.0f;
	float rest = pb_cannon_reload(type);
	float first = 3.0f;
	return rest > first ? rest - first : 0.0f;
}

/* 吞食：ChomperComponent（chewTime 30s，biteAttack=-1 表示一口即吞） */
int pb_is_chomper(int type) {
	return (ov_flags_of(type) & PBOV_CHOMP) ? 1 : 0;
}

/* ---- 第二批组件机制（v19）---- */

/* 一次性冰冻系：冰菇王 / 寒光菇 / 雪花寒冰菇。
 * CreateColdEffect -> 全场 冰冻 3s + 20 伤害 -> Destroy。 */
int pb_is_freezer(int type) {
	return (ov_flags_of(type) & PBOV_FREEZE) ? 1 : 0;
}

/* v175：能引起「弱冰冻」的植物（用户指定）。这些植物的冰弹/光环/吹散命中后
 * 给僵尸挂弱冰冻（z->weak_freeze，减速 ×0.75，普通冰冻的一半），而不是普通
 * 冰减速（×0.5）。名单：海冰菇 / 寒冰三叶草 / 海洋星 / 寒冰仙人掌 / 冰冻坚果 /
 * 寒冰磁力菇（被啃时）/ 6号路灯花（光环）。普通寒冰射手（PlantSnowPea 等）
 * 不在名单里 —— 它们仍走普通冰减速，本函数只精确放行这 7 种。
 * 同时被寒冰磁力菇的「附近有弱冰冻植物→磁力充能加速」与海洋星/海冰菇的
 * 「连发」机制复用同一份名单。 */
int pb_causes_weak_freeze(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0;
	return (!strcmp(r->saveName, "PlantIceSeaShroom") ||
	        !strcmp(r->saveName, "PlantSnowBlover")    ||
	        !strcmp(r->saveName, "PlantSeaStar")       ||
	        !strcmp(r->saveName, "PlantIceCactus")     ||
	        !strcmp(r->saveName, "PlantIcenut")        ||
	        !strcmp(r->saveName, "PlantMagnetShroomIce") ||
	        !strcmp(r->saveName, "PlantPlanternSix")) ? 1 : 0;
}

/* 雪花寒冰菇：冰冻之前先播 25 波雪弹 */
int pb_is_snowrain(int type) {
	return (ov_flags_of(type) & PBOV_SNOWRAIN) ? 1 : 0;
}

/* 寒光菇 / 寒光土豆雷：冰冻时每只**确实被冻住**的僵尸各掉 15 阳光。
 *
 * 这条不是 flags 位（32 位已用满，见 PBOV_MINE_SUN=0x80000000），而是
 * 写在场景资源里的 eventList。pck 里的实际数据：
 *   Asset/Anime/Character/Plant/Chapter2/IceSunShroom/Scene/
 *     TowerDefensePlantIceSunShroom.scn -> local://Resource_vlst4
 *     TowerDefenseCharacterEventSunCreate { num=15, mustForzen=true, byCamp=true }
 * CreateColdEffect(TowerDefenseCharacter.cs:6629) 对每个目标依次执行
 *   [EventForzen 3s, EventHurt 20, ...eventList]
 * （CreateSnowEventList:6402 是把这两条 Insert(0) 到队首），所以
 * mustForzen 检查的是刚刚挂上的 Frozen —— 气球飞行时 unUseBuffFlags 含
 * FROZEN 免疫，冻不上也就**不给阳光**；byCamp 只决定阳光外观
 * （目标是植物阵营时改用 BrainSun），我方冻僵尸时是普通阳光。
 * 寒光土豆雷（IceSunMine）场景里挂着**完全相同**的一份 eventList
 * （同样是 num=15 / mustForzen / byCamp），它的 Explode() 也是先
 * CreateColdEffect 再扔自己那颗 50，所以两者共用这个出口。
 * 冰菇王 / 雪花寒冰菇 / 寒冰菇的 eventList 为空，仍是纯冰冻 0 阳光。
 * 用 row_of() 直接比名字，和 pb_blover() 同一种写法。 */
int pb_freeze_sun(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return 0;
	if (!strcmp(r->saveName, "PlantIceSunShroom")) return 15;
	if (!strcmp(r->saveName, "PlantIceSunMine")) return 15;
	return 0;
}

/* 冰菇王：冰冻的同时把其它卡片冷却清零 */
int pb_is_card_reset(int type) {
	return (ov_flags_of(type) & PBOV_CARD_RESET) ? 1 : 0;
}

/* 见 plant_behavior.h 的口径说明。UTF-8 中文子串可直接用 strstr 比较
 * （每个汉字是固定 3 字节，不会跨字符误命中）。 */
/* v285：冰冻免疫名单（维护者 2026-11-14：「让骄阳仙人掌免疫冰冻」）。
 * 完全冻结（Plant.freeze）/ 强冷冻（cold_t）/ 弱冷冻（cold_weak_t）三种状态
 * 都不挂，但**不豁免伤害** —— 寒冰菇僵尸那一发照样打 20 点。
 * 判据只认 saveName：落位、模仿者变身、存档恢复之后都成立。
 * 所有给植物挂冷冻状态的入口都要过这一关：
 *   · battle_plants.c::plants_deep_cold()      —— 友军深寒（下面复用本函数）
 *   · battle_plants.c 的 3x3 弱冷冻光环        —— 同走 PB_DEEPCOLD_IMMUNE_STATE
 *   · battle_zombies.c::zombie_try_coldfield() —— 寒冰菇僵尸全场冻结 3s
 *   · wave_events.c 的冰冻符文（RUNE_BLUE / RUNE_PURPLE）
 * 高台地图的「寒冷」只挂弱冷冻且附带伤害，属于地图环境，不在此列。
 *
 * v340：另有一层按时间的免疫 —— 烈焰毁灭菇爆炸给全场己方植物挂 5 秒
 * Plant.cold_guard_t（PLANT_COLD_GUARD_SEC）。上面各施加点除了问本函数，
 * 还要问 plant_cold_guard_active()；plant_update_pre 里另有兜底清零。
 * 两者互不替代：本函数按株永久免疫，那个按窗口临时免疫。 */
int pb_freeze_immune(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0;
	return plant_is_solar_sleeper(r->saveName);
}

int pb_deep_cold_immune(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->cnName) return 0;
	/* v285：冰冻免疫的植物连友军深寒的状态也不吃（伤害仍按 cnName 判）。 */
	if (pb_freeze_immune(type)) return PB_DEEPCOLD_IMMUNE_STATE;
	/* v296（维护者 2026-11-15）：「辣椒大炮菇和川菜投手一样免疫弱冰冻」。
	 * 下面那条中文名口径本来就能覆盖这两株（川菜 / 辣椒），这里显式钉一遍
	 * 保存名：以后若有人改中文名、或这两株被复制成同族新株，免疫不会
	 * 悄悄失效；也把「喷火炮台不吃冷冻状态」这件事写成可查的名单，
	 * 不靠读中文子串去猜。伤害免疫维持原口径 —— 这两株只免状态。 */
	if (r->saveName && (!strcmp(r->saveName, "PlantJalapult") ||
	                    !strcmp(r->saveName, "PlantPowShroom")))
		return PB_DEEPCOLD_IMMUNE_STATE;
	const char *n = r->cnName;
	int state = (strstr(n, "火") || strstr(n, "辣椒") ||
	             strstr(n, "川菜") || strstr(n, "冰") ||
	             strstr(n, "路灯") || strstr(n, "狂热星") ||
	             strstr(n, "向日葵女王")) ? PB_DEEPCOLD_IMMUNE_STATE : 0;
	/* 只有「带冰」的免友军伤害；火 / 辣椒 / 川菜 一律照吃。 */
	int damage = strstr(n, "冰") ? PB_DEEPCOLD_IMMUNE_DAMAGE : 0;
	return state | damage;
}

/* 被啃时反制型（魅惑大蒜 / 红眼菇）：
 * AttackDeal("Eat") 里不受伤，而是把啃食者魅惑掉。 */
/* plant_is() 定义在文件后半段（v145 之后），这里只用到名字比较，先声明。 */
static int plant_is(int type, const char *save_name);

int pb_is_hypno(int type) {
	/* v146：冰炬 / 阳光 / 荧光魅惑菇。原作的"被啃即魅惑"写在各株自己的
	 * AttackDeal 里（HypnoShroomIce.cs:81 / HypnoShroomSun.cs:37 /
	 * HypnoShroomLight.cs:321），与覆盖表的 PBOV_HYPNO 无关；移植版只把它们
	 * 写进了 pb_hypno_oneshot() 的名单，却没进 pb_is_hypno()，于是被啃时
	 * 根本进不了魅惑分支 —— 三株全是纯摆件（用户 2026-11-09 报）。
	 * 这里按名字补齐，覆盖表不动（它们各自还带着爆炸/照明等其它条目）。 */
	if (plant_is(type, "PlantHypnoShroomIce") ||
	    plant_is(type, "PlantHypnoShroomSun") ||
	    plant_is(type, "PlantHypnoShroomLight"))
		return 1;
	return (ov_flags_of(type) & PBOV_HYPNO) ? 1 : 0;
}

/* 红眼菇：魅惑后还要把啃食者替换成红眼巨人 */
int pb_is_garg_spawn(int type) {
	return (ov_flags_of(type) & PBOV_GARG_SPAWN) ? 1 : 0;
}

/* 魔法石坚果：受伤时触发 CastHaste（全场攻速 x3，5 秒） */
int pb_is_haste(int type) {
	return (ov_flags_of(type) & PBOV_HASTE) ? 1 : 0;
}

/* QQ弹弹大喷菇：踩上来的僵尸被弹飞 2 格 */
int pb_is_spring(int type) {
	return (ov_flags_of(type) & PBOV_SPRING) ? 1 : 0;
}

/* 火焰南瓜壳：周期性区域火焰 */
int pb_is_firepatch(int type) {
	return (ov_flags_of(type) & PBOV_FIREPATCH) ? 1 : 0;
}

/* 冰焰南瓜壳：火焰区域额外带冰系减速 */
int pb_is_fireice(int type) {
	return (ov_flags_of(type) & PBOV_FIREICE) ? 1 : 0;
}

/* ---- v38 组件型植物 ----
 * 豌豆许愿池：无条件 36 向全圆弹幕（不需要索敌目标） */
/* 射击间隔随机偏移（FireComponentDefinition.fireIntervalOffset）。
 * 原作 FireComponent.Refresh()：
 *   num = Abs(fireIntervalOffset)
 *   timer = Max(0, fireInterval + RandRange(-num*2, -num))
 * 即每轮射击间隔在 [fireInterval-2*offset, fireInterval-offset] 区间随机
 * （默认 offset=0.1 -> 1.5 变 1.3~1.4 秒），产生自然抖动、防齐射。
 * 149 个含该字段的 .res 里仅 3 个植物覆盖（均尚未移植）：
 *   PlantBowlingMelonnut=0.0 / PlantBowlingVIPNut=0.0 / PlantSnowManPea=0.025。
 * 已移植植物全部用默认 0.1，故这里返回常量；特例待移植时再表化覆写。 */
float pb_fire_interval_offset(int type) {
	/* 用户指定热狗射手每轮严格间隔 3 秒，不采用默认 0.1–0.2 秒预充。 */
	if (pb_is_hotdog(type)) return 0.0f;
	return 0.1f;
}

/* ---- 并列弹幕（projectileDataList 多弹并列统一抽象）----
 *
 * 原作 FireComponent 一次开火 = fireProjectileList 里多条
 * FireComponentFireProjectileConfig 并列发射，每条带 dir/speed/offsetLine。
 * 移植版把「一次生成多颗任意角弹丸」统一成 fire_volley()（battle.c），
 * 各植物的弹幕参数由本表按 saveName 给出，不再每个植物写一份弹丸循环。
 *
 * 目前收敛三处（v37 豌豆炸弹爆发 / v38 狂野机枪扇形 / v38 豌豆许愿池径向）：
 *   PlantCherryPea  全圆 36 向 x 10 波，速度 200~800 随机，伤害 20
 *   PlantWildPea    5 向扇形 -15/-7.5/0/7.5/15，速度取 pb_shot
 *   PlantPeaWell    全圆 27 向，速度 200（v-next：间隔 2.5s，且有索敌）
 *
 * 注：dirs==NULL 表示「全圆均分 count 向」（角度 = 360*i/count 度），
 *     count=36 时即每 10 度一颗；speed<0 表示每颗 200~800 随机。
 * 弹种/dmg/air_hit 在 battle.c 侧按植物行 d->projectile /
 * d->projectileDamage / pb_can_hit_air 补全（本表只给方向/速度/出膛/寿命）。 */
typedef struct {
	const char *name;
	PbVolley    v;
} VolleyRow;

static const float k_wildpea_dirs[5] = { -15.0f, -7.5f, 0.0f, 7.5f, 15.0f };

static const VolleyRow s_volleys[] = {
	/*                     proj dmg  air pierce spawn_dy radius life count dirs             speed */
	{ "PlantCherryPea",  { 0, 20.0f, 0, 0, 10.0f, 20.0f, 4.0f, 36, NULL,          -1.0f } },
	{ "PlantWildPea",    { 0, 20.0f, 0, 0, 0.0f,  20.0f, 4.0f, 5,  k_wildpea_dirs, 0.0f } },
	{ "PlantPeaWell",    { 0, 20.0f, 0, 0, 0.0f,  20.0f, 4.0f, 27, NULL,          200.0f } }, /* v-next: 27 向 @2.5s */
};

int pb_volley(int type, PbVolley *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out) return 0;
	for (unsigned i = 0; i < sizeof(s_volleys) / sizeof(s_volleys[0]); i++) {
		if (strcmp(r->saveName, s_volleys[i].name) == 0) {
			*out = s_volleys[i].v;
			return 1;
		}
	}
	return 0;
}

int pb_is_radial(int type) {
	return (ov_flags_of(type) & PBOV_RADIAL) ? 1 : 0;
}
/* 向日葵女王：60° 环形追踪弹幕（原版 IdleProcessing:245-258，
 * fireNum=6 是 C# 类默认值、.res 未覆盖）。发射实现见
 * battle/battle_plants.c 的 queen_ring_update / fire_queen_ring。
 * PBOV 32 个标志位已用满（最高位 PBOV_MINE_SUN=0x80000000），
 * 与 s_volleys 同套路按 saveName 判定。 */
int pb_is_queen_ring(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	return (r && strcmp(r->saveName, "PlantQueenSunFlower") == 0) ? 1 : 0;
}



/* 狂野机枪射手：checkAllLine 全屏索敌 + 5 连发扇形 */
int pb_is_fan(int type) {
	return (ov_flags_of(type) & PBOV_FAN) ? 1 : 0;
}

/* 备用物资：死亡掉一张免费种子卡（SpawnPacket aliveTime=15，无伤害） */
int pb_is_packet_drop(int type) {
	return (ov_flags_of(type) & PBOV_PACKET_DROP) ? 1 : 0;
}

/* ---- v87：Z 系列植物「生产被魅惑僵尸」的召唤表 ------------------------
 * 原作依据：PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefensePlant*Z.cs
 * 每株都在 BatchUpdate 里 Run("Spawn", 25.0)，Timeout 后 SpawnZombie()：
 *   CreateCharacter(对应僵尸, 脚下) + Rise(2.5) + Hypnoses()。
 *
 * Hypnoses 的真实语义见 TowerDefenseCharacterBuffHypnoses.cs:207 Enter()：
 *   character.camp 由 ZOMBIE 翻成 PLANT、ApplyCharacterFacingSign(-1)、
 *   RefreshGroundMoveDirectionCache() —— 是变成友军去打敌方僵尸，
 *   不是「掉头往右走离场」。移植版 v38 起把它简化成了后者。
 *
 * 只有 PlantWallnutZ 额外 override 了 DestroySet()：死亡再生成一只友方
 * ZombieGargantuar（0.5s 缩放登场后 Walk）。其余 Z 植物没有死亡钩子，
 * 所以不能沿用「挂上 PBOV_ALLY_SPAWN 就顺带送巨人」的旧写法。
 *
 * 当前 TD_PLANTS 只收录 PlantWallnutZ / PlantGatlingPeaZ，其余 7 株还没进
 * 数据表（关卡卡池里也拿不到）；表项先留着，数据表补齐即自动生效。
 *
 * 不收录 PlantBowlingWallnutZ：它是保龄球碰撞时 Create("ZombieGargantuar")
 * 再 Hypnoses()，没有 25s 计时器，属于另一套机制。
 * ------------------------------------------------------------------- */
typedef struct {
	const char *plant;
	const char *zombie;
	int   death_gargantuar;
	float rise;
} AllySpawnDef;

static const AllySpawnDef ALLY_SPAWN_DEFS[] = {
	{ "PlantWallnutZ",     "ZombieNormalWallnut",          1, 2.5f }, /* WallnutZ.cs:116 */
	{ "PlantPeashooterZ",  "ZombieNormalPeaShooterSingle", 0, 2.5f }, /* PeashooterZ.cs:181 */
	{ "PlantGatlingPeaZ",  "ZombieNormalGatlingPea",       0, 2.5f }, /* GatlingPeaZ.cs:188 */
	{ "PlantThreePeaterZ", "ZombieNormalThreePeater",      0, 2.5f }, /* ThreePeaterZ.cs:151 */
	{ "PlantSunFlowerZ",   "ZombieNormalSunflower",        0, 2.5f }, /* SunFlowerZ.cs:174 */
	{ "PlantTorchwoodZ",   "ZombieDancerFire",             0, 2.5f }, /* TorchwoodZ.cs:95 */
	{ "PlantChomperZ",     "ZombieNormalChomper",          0, 2.5f }, /* ChomperZ.cs:93 */
	/* v311（用户 2026-11-15）：召唤物从 ZombieCat 换成 ZombieSkeleton
	 * （骷髅僵尸，血量 500 / 慢速），间隔也从 25s 单独调成 20s，
	 * 见 pb_ally_spawn_interval()。原作 CatTailZ.cs:172 生成的是 ZombieCat，
	 * 这一条是用户口径，不是考证结果。 */
	{ "PlantCatTailZ",     "ZombieSkeleton",               0, 2.5f }, /* v311 ZombieCat -> ZombieSkeleton */
	{ "PlantCaltropZ",     "ZombieImpDiggerSpike",         0, 2.5f }, /* CaltropZ.cs:159 */
};

static const AllySpawnDef *ally_spawn_of(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return NULL;
	for (size_t i = 0; i < sizeof(ALLY_SPAWN_DEFS) / sizeof(ALLY_SPAWN_DEFS[0]); ++i)
		if (!strcmp(r->saveName, ALLY_SPAWN_DEFS[i].plant)) return &ALLY_SPAWN_DEFS[i];
	return NULL;
}

int pb_is_ally_spawn(int type) {
	return (ally_spawn_of(type) != NULL) ||
	       ((ov_flags_of(type) & PBOV_ALLY_SPAWN) != 0);
}

const char *pb_ally_zombie_name(int type) {
	const AllySpawnDef *d = ally_spawn_of(type);
	return d ? d->zombie : "ZombieNormalWallnut";
}

float pb_ally_rise_time(int type) {
	const AllySpawnDef *d = ally_spawn_of(type);
	return d ? d->rise : 2.5f;
}

int pb_ally_death_gargantuar(int type) {
	const AllySpawnDef *d = ally_spawn_of(type);
	return d ? d->death_gargantuar : 0;
}

/* 召唤间隔（秒）。原作每个 Z 系列植物都是
 * CharacterTimerComponent timerDictionary={"Spawn":25.0}，
 * v311 按用户口径只把僵尸猫尾草单独调成 20 秒。 */
float pb_ally_spawn_interval(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (r && r->saveName && !strcmp(r->saveName, "PlantCatTailZ")) return 20.0f;
	return 25.0f;
}

/* v74 弹反：火炬/杨桃/坚果保护伞。BlockComponent 反弹同阵营直线弹。 */
int pb_is_rebounder(int type) {
	return (ov_flags_of(type) & PBOV_REBOUND) ? 1 : 0;
}

/* v74 大蒜系驱赶：被啃时把僵尸赶到相邻行（GarlicComponent.Garlic）。 */
int pb_is_garlic_repeller(int type) {
	return (ov_flags_of(type) & PBOV_GARLIC) ? 1 : 0;
}

/* v303：全息系列白名单。五株共用「啃三口就嫌弃」这一条通用下场，
 * 各自的玩法差异（科技阳光 / 重复引爆 / 穿透分裂 / 投影降费）不在这里
 * 判定，分别留在 battle_plants.c 与 battle.c 里，避免一个函数管四件事。
 *
 * v306（用户 2026-11-15）：全息激光坚果**不参与**这条机制 —— 它是坚果，
 * 僵尸咬三口就掉头走开不合常理。它靠「打碎 -> 躺倒 -> 重新投影」扛压力，
 * 不需要再加一层驱赶。本函数只服务于
 * battle_zombies.c::zombie_try_holo_grossout()，摘掉这株不影响
 * 科技阳光 / 重复引爆 / 穿透分裂 / 投影降费。 */
int pb_is_hologram(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0;
	const char *n = r->saveName;
	return !strcmp(n, "PlantCardless")    || !strcmp(n, "PlantCactusQX") ||
	       !strcmp(n, "PlantPotQX")       || !strcmp(n, "PlantPotatoMineQX") ||
	       !strcmp(n, "PlantSunFlowerQX");
}

/* 豌豆大炮：加农炮变体（装填 30s / 单体不溅射） */
int pb_is_pea_cannon(int type) {
	return (ov_flags_of(type) & PBOV_PEA_CANNON) ? 1 : 0;
}

/* ================= v72：三处单株附带效果 =================
 *
 * 这三条都只影响「一株植物的一个附加动作」，不值得再占一个 PBOV 位
 * （位已经用到 bit28），也不用建表 —— 直接按 saveName 判一次。
 * 代价是每次调用做一次 strcmp，调用频率是「爆炸/砸中/开炮」级别，
 * 不在逐帧热路径上。 */
static int plant_is(int type, const char *save_name) {
	const TowerDefensePlantRow *r = row_of(type);
	return r && strcmp(r->saveName, save_name) == 0;
}

int pb_explode_hypno(int type) {
	return plant_is(type, "PlantHypnoDoomShroom");
}

/* 魅惑菇系「用完即毁」：原作在被啃那一下先 Hypnoses()、随后立刻
 * Destroy() 自己，所以每株只能魅惑一只僵尸。移植版早期只有
 * PBOV_HYPNO 一条通用分支，植物不消失，等于无限魅惑。
 *
 * 依据（PVZ_Hybrid/pvz_src_decompiled/pvz_src）：
 *   TowerDefensePlantHypnoShroom.cs:46-53      over = true; Hypnoses(); Destroy();
 *   TowerDefensePlantHypnoShroomIce.cs         同上（附带 IceFire 火炬）
 *   TowerDefensePlantHypnoShroomSun.cs         同上（附带每 5s 产 25 阳光）
 *   TowerDefensePlantHypnoShroomLight.cs       _eaten = true; Hypnoses(); Destroy();
 *
 * 不在此列的两种魅惑系：
 *   - 魅惑大蒜 PlantHypnoGarlic：啃食只 Garlic()+Hypnoses()，植物留着继续魅惑，
 *     只有被 Smash / Chomp 才 Destroy（TowerDefensePlantHypnoGarlic.cs:35）。
 *   - 红眼菇 PlantGargantuarShroom：换红眼巨人 + 自毁，走 pb_is_garg_spawn() 分支。
 *   - 魅惑菇丛 PlantHypnoPatch：吃满 3 只才 Destroy（原作 AttackDeal 里的
 *     eatTime >= 3 -> Destroy()），属计数机制。v222 起已移植：覆盖表挂
 *     PBOV_HYPNO 走同一条被啃魅惑分支，计数 / 30 秒召唤 / 自毁由
 *     battle_plants.c::comp_hypnopatch_try() 接管，所以**不**进本名单。 */
int pb_hypno_oneshot(int type) {
	return plant_is(type, "PlantHypnoShroom") ||
	       plant_is(type, "PlantHypnoShroomIce") ||
	       plant_is(type, "PlantHypnoShroomSun") ||
	       plant_is(type, "PlantHypnoShroomLight");
}

int pb_is_ice_squash(int type) {
	return plant_is(type, "PlantIceSquash");
}

/* v164：pb_cannon_shell_frozen() 已删除 —— 寒冰炮的落点不再给单只僵尸
 * 挂 freeze-slow，而是整套冷效果（全场 Frozen 3s + Hurt 20），
 * 由 PbCannonSpec.land == PB_LAND_FREEZE_ALL 驱动。 */



/* 弹道参数：按 trajectory 给出发射参数 */
/* 实际使用的射击间隔：覆盖表 > .res。
 * 只给「脚本有默认值、资源没序列化」的植物用（目前只有海冰菇）。 */
float pb_fire_interval(int type, float dflt) {
	if (type <= 0 || type > TD_PLANT_COUNT) return dflt;
	ensure_override_cache();
	if (s_ov_fire[type] > 0.0f) return s_ov_fire[type];
	return dflt;
}

int pb_shot(int type, PbShot *out) {
	int flags = 0, trajectory = TD_TRAJ_NONE;
	if (!meta_get(type, &flags, NULL, NULL, &trajectory,
			NULL, NULL, NULL, NULL)) return 0;
	/* 必须带 TD_AF_SHOOT 才发射。
	 * v40：覆盖表 PBOV_SHOOT 可以补这个位 —— 有些植物脚本确实挂了
	 * FireComponent，但导出的资源里没有 SHOOOT 位（海冰菇，见
	 * plant_behavior_overrides.h 的 fire_interval 注释）。 */
	if (!(flags & TD_AF_SHOOT) && !(ov_flags_of(type) & PBOV_SHOOT)) return 0;
	if (!out) return 0;

	out->speed = 300.0f;          /* FireComponentFireProjectileConfig.speed 默认 300 */
	out->height = 0.0f;
	out->track = 0;
	out->lob = 0;
	out->hitRadius = 20.0f;

	switch (trajectory) {
	case TD_TRAJ_TRACK:
		out->track = 1;
		out->speed = 300.0f;
		out->hitRadius = 30.0f;    /* ProcessTrackData 的 TryGetSegmentCircleEntryPosition 半径 30 */
		break;
	case TD_TRAJ_LOB:
		out->lob = 1;
		/* 弹道不再用固定顶点高度：原作投手是定初速 + 定重力
		 * （Plant.cpp:6225-6226，mVelZ=-7px/帧、mAccZ=0.115px/帧²），
		 * 由 battle_plants.c / battle_projectiles.c 按 CATAPULT_* 解算。 */
		out->hitRadius = 34.0f;    /* 落点判定 34px */
		break;
	case TD_TRAJ_LINE:
		out->hitRadius = 20.0f;
		break;
	case TD_TRAJ_NONE:
	default:
		/* 有 TD_AF_SHOOT 但弹种为 0（大喷菇/忧郁菇/地刺类）：
		 * 原作是喷气体或造成范围伤害，不是常规弹丸。
		 * 移植版先用直线弹近似，让它们至少能造成伤害。 */
		out->hitRadius = 20.0f;
		break;
	}
	return 1;
}

/* 射击最大飞行距离（格），-1 = 不限。
 *
 * 数据来源：pck 解包后的 <Plant>/Scene/<Name>ComponentSet.res 里
 * FireComponent.fireLength（用 tools/godot_res4.py 全库扫描，
 * 3991 个 .res 中只有下面 7 株非 -1，其余全是缺省 -1）。
 *   PlantPuffShroom      3.0   Chapter0/PuffShroom
 *   PlantSeaShroom       3.0   Chapter0/SeaShroom
 *   PlantPuffPot         3.0   Chapter1/PuffPot
 *   PlantPuffShroomElf   3.0   Chapter10/PuffShroomElf
 *   PlantSeaShroomMagic  4.0   Chapter10/SeaShroomMagic
 *   PlantIceSeaShroom    3.0   Chapter4/IceSeaShroom
 *   PlantSealeaf         4.0   Other/Sealeaf
 *
 * 为什么是手写表而不是元数据字段：TD_PLANT_META 由
 * tools/plant_attrs.py + gen_plant_meta.py 生成，但当前重跑会让
 * 大量植物丢掉 SHOOT(0x4) 标志位（脚本与仓库表已脱节），整表重生成
 * 风险过高。后续把解析器修好后，应把 fireLength 并进元数据、删掉本表。 */
float pb_shot_range(int type) {
	static const struct { const char *name; float cells; } k_ranges[] = {
		/* v246：小喷菇丛攻击距离 1.5 格（用户指定），比母本小喷菇的 3.0
		 * 更短；索敌射线与子弹 travel_limit 都由本表统一截断。 */
		{ PUFF_CLUSTER_PLANT,    PUFF_CLUSTER_RANGE },
		/* v371：小喷菇发射子弹逻辑与伤害对齐胆小菇（不限射程），移出本表。 */
		/* v316：辣椒小喷菇 = 小喷菇的辣椒变体，射程与母本一致（3.0 格）。
		 * 它不在 .res 扫描结果里（原作没有这株），这里手工补一行。 */
		{ "PlantJalaPuffShroom", 3.0f },
		{ "PlantSeaShroom",      3.0f },
		/* v380（用户）：「小盆菇攻击方式和胆小菇改成一样」—— 同 v371 小喷菇的
		 * 处理：移出本表 = 索敌与子弹不限射程；射速 3.0 -> 1.5 秒已在 td_plant.h 同步。 */
		{ "PlantPuffShroomElf",  3.0f },
		{ "PlantSeaShroomMagic", 4.0f },
		{ "PlantIceSeaShroom",   3.0f },
		{ "PlantSealeaf",        4.0f },
	};
	const TowerDefensePlantRow *r = row_of(type);
	if (!r) return -1.0f;
	for (unsigned i = 0; i < sizeof(k_ranges) / sizeof(k_ranges[0]); i++)
		if (strcmp(r->saveName, k_ranges[i].name) == 0) return k_ranges[i].cells;
	return -1.0f;
}

/* 追踪类（弹道 = TRACK，即原作 fireMethodFlags & 0x20）：
 * 索敌**不受行限制**，可以在全屏范围内锁定任意行的僵尸。 */
int pb_is_track(int type) {
	return pb_trajectory(type) == TD_TRAJ_TRACK ? 1 : 0;
}

/* 忧郁菇家族的「孢子爆裂」攻击形态（v22）。
 *
 * 原作 TowerDefensePlantGloomShroom.Attack()（被 AttackComponent.OnAttack 回调）
 * 并不直接结算伤害，而是实例化 TOWER_DEFENSE_PROJECTILE_EFFECT_GROOM：
 *   Prefab/ProjectileEffect/Groom/TowerDefenseProjectileEffectGroom.cs
 *     num = 4                 一共爆 4 下
 *     Timer.wait_time = 0.2   每 0.2 秒一下（合计 0.8 秒）
 *     AttackCreate() -> TowerDefenseExplode.CreateExplode(
 *         pos, new Vector2(1.5f, 1.5f), Eventlist, ...)   // 1.5 格半径
 *   Eventlist = [ TowerDefenseCharacterEventHurt { num = 20.0 } ]
 *   所以一次攻击 = 4 下 x 20 伤害，覆盖 3x3 格。
 *
 * 旧实现只在 OnAttack 那一刻结算 1 下 20 伤害，DPS 只有原作的 1/4，
 * 表现出来就是「忧郁菇几乎打不动僵尸」。 */
int pb_is_splat(int type) {
	return (ov_flags_of(type) & PBOV_SPLAT) ? 1 : 0;
}

/* ================= 汉堡射手（v24）=================
 *
 * 原作结构（TowerDefensePlantHamburgerFireComponentDefinition.res 的
 * 嵌套 FireComponentProjectileWeight 树，逐层还原）：
 *
 *   外层（averageWeight 未设 = false -> PickWeightedProjectile 加权抽）
 *     weight 0.97 -> [内层]
 *     weight 0.03 -> Butter  (baseDamage 40, damageFlags 2)
 *
 *   内层（averageWeight = true -> PickUniformProjectile 用 randi()%n 等概率）
 *     Kernal / Pea / SnowPea / FirePea(40) / Star / Puff / Spike
 *     / Cabbage(40) / Melon(80) / WinterMelon
 *
 * 伤害取值：
 *   FirePea=40、Cabbage=40、Melon=80、Butter=40 是 .res 里显式写的；
 *   其余弹丸没写 baseDamage（= -1），落到
 *   TowerDefenseProjectileConfig.baseDamage 的默认 20。
 *   WinterMelon 同理按 80 处理（同弹道族，西瓜系），与 Melon 对齐。
 *
 * 注意：这些弹丸在原作里都没有 fireMethodFlags（Spike 的 5 不是
 * 抛射 0x02 也不是追踪 0x20），所以汉堡打出来的**全部是直线弹**，
 * 不需要按弹种切换抛射/追踪弹道。 */
static unsigned pb_rand(unsigned *state) {
	*state = *state * 1664525u + 1013904223u;
	return *state >> 16;
}

static int pb_proj_index(const char *name) {
	for (int i = 1; i < TD_PROJECTILE_COUNT; i++) {
		if (strcmp(TD_PROJECTILES[i].name, name) == 0) return i;
	}
	return 0;
}

static const struct { const char *name; int dmg; } PB_HB_POOL[] = {
	{ "Kernal",      20 },
	{ "Pea",         20 },
	{ "SnowPea",     20 },
	{ "FirePea",     40 },
	{ "Star",        20 },
	{ "Puff",        20 },
	{ "Spike",       20 },
	{ "Cabbage",     40 },
	{ "Melon",       80 },
	{ "WinterMelon", 80 },
};

int pb_is_hamburger(int type) {
	return (ov_flags_of(type) & PBOV_HAMBURGER) ? 1 : 0;
}

/* 原作：动画 events[31..38] 连续 8 帧 "fire" */
int pb_hamburger_burst(int type) {
	return pb_is_hamburger(type) ? 8 : 1;
}

int pb_hamburger_pick(unsigned *rng_state, int *dmg, int *butter) {
	int n = (int)(sizeof(PB_HB_POOL) / sizeof(PB_HB_POOL[0]));
	if (dmg) *dmg = 20;
	if (butter) *butter = 0;

	/* 外层加权：0.03 黄油 */
	if ((pb_rand(rng_state) % 1000u) < 30u) {
		int bi = pb_proj_index("Butter");
		if (bi) {
			if (dmg) *dmg = 40;
			if (butter) *butter = 1;
			return bi;
		}
	}
	/* 内层等概率 */
	int k = (int)(pb_rand(rng_state) % (unsigned)n);
	int idx = pb_proj_index(PB_HB_POOL[k].name);
	if (!idx) idx = pb_proj_index("Pea");
	if (dmg) *dmg = PB_HB_POOL[k].dmg;
	return idx;
}

/* ================= v152 热狗射手：双向 8 连发加权随机弹 =================
 * 依据见 plant_behavior.h 的 v152 段。原版加权树（.res 实测）：
 *   FireComponentProjectileWeight(外层)
 *     ├ 0.97 -> FireComponentProjectileWeight(averageWeight=true)
 *     │          ├ Pea       1/3   baseDamage 缺省 -> 20
 *     │          ├ FirePea   1/3   baseDamage 40 (damageFlags=7 火)
 *     │          └ Cabbage   1/3   baseDamage 40
 *     └ 0.03 -> Butter            baseDamage 40 (damageFlags=2 定身)
 * 与 pb_hamburger_pick 同口径：外层黄油 30‰，其余在池内等概率。
 * 前向头与后向头各自调一次本函数（原版两个头独立抽签，不共用同一颗弹）。
 * 弹丸都带 catapultHeight=400，但 pb_shot 按**发射者**的 trajectory 走，
 * 与汉堡射手一样保持植物表既有的直线弹道，不按弹种切抛射。 */
static const struct { const char *name; int dmg; } PB_HD_POOL[] = {
	{ "Pea",      20 },
	{ "FirePea",  40 },
	{ "Cabbage",  40 },
};

int pb_is_hotdog(int type) {
	const TowerDefensePlantRow *d = row_of(type);
	return d && d->saveName && !strcmp(d->saveName, "PlantHotDog");
}

/* v213（维护者 2026-11-11）：一轮改成 4 发豌豆 + 2 发黄油，前后各一份。
 * v208 时是原版口径的 8 个 fire 事件（6 豌豆 + 2 黄油）；用户要求豌豆
 * 减到 4 发，故事件数收到 6 —— battle_plants.c::plant_fire_lane 按
 * burst_left 为 6、3 时发黄油，其余发豌豆：黄油、豌豆、豌豆循环两次。 */
int pb_hotdog_burst(int type) {
	return pb_is_hotdog(type) ? 6 : 1;
}

/* 抽一颗随机弹丸，返回 TD_PROJECTILES 下标（>0），失败返回 0。 */
int pb_hotdog_pick(unsigned *rng_state, int *dmg, int *butter) {
	int n = (int)(sizeof(PB_HD_POOL) / sizeof(PB_HD_POOL[0]));
	if (dmg) *dmg = 20;
	if (butter) *butter = 0;
	/* 外层 0.03 黄油 */
	if ((pb_rand(rng_state) % 1000u) < 30u) {
		int bi = pb_proj_index("Butter");
		if (bi) {
			if (dmg) *dmg = 40;
			if (butter) *butter = 1;
			return bi;
		}
	}
	/* 内层 averageWeight=true -> 三等分 */
	int k = (int)(pb_rand(rng_state) % (unsigned)n);
	int idx = pb_proj_index(PB_HD_POOL[k].name);
	if (!idx) idx = pb_proj_index("Pea");
	if (dmg) *dmg = PB_HD_POOL[k].dmg;
	return idx;
}

int pb_is_butter_gloom(int type) {
	return (ov_flags_of(type) & PBOV_BUTTER) ? 1 : 0;
}

/* 阳光炸弹标记：爆炸炸死的僵尸每只掉 25 阳光（PBOV_EXPLODE_SUN） */
int pb_explode_sun(int type) {
	return (ov_flags_of(type) & PBOV_EXPLODE_SUN) ? 1 : 0;
}

/* 阳光土豆雷族标记：引爆瞬间在本格上抛阳光（PBOV_MINE_SUN）。
 * 具体颗数 / 面值按植物区分（v192，见 battle_plants.c::mine_sun_drop_spec）：
 *   阳光土豆雷 3×25=75，寒光土豆雷 2×50=100。
 * 与 pb_explode_sun 的 dieCreate 语义不同：不看有没有炸死僵尸。 */
int pb_explode_mine_sun(int type) {
	return (ov_flags_of(type) & PBOV_MINE_SUN) ? 1 : 0;
}

/* ================= 投手族每发弹丸混合（v31）=================
 *
 * 数据来源：各植物 ComponentSet / FireComponentDefinition.res 里
 * FireDefinition.fireCheckList -> projectile 树（FireComponentProjectileWeight
 * 加权子节点，weight 为 0~1 浮点；这里换算成千分比整数）。
 *
 *   PlantCornpult      1 头: Kernal 750 / Butter 250        （黄油 25%，同原版）
 *   PlantSnowCornpult  2 头: SnowPea 750 / Butter 250       （两头同配置）
 *   PlantThreeCornpult 3 头: Kernal 750 / Butter 250        （每头独立抽取）
 *   PlantPopcornpult   1 头: Popcorn 750 / Butter 250       （v315，两种弹都是 40 伤）
 *   PlantKabbageTail   1 头: Kernal 600 / Cabbage 300 / Butter 100，fireNum=2
 *   PlantTwinKabbage   2 头: A 恒定 Cabbage(40)；B Kernal 900 / Butter 100，
 *                            fireNum=2 -> 一轮 2×卷心菜 + 2×玉米/黄油
 *   PlantCornpultM     1 头: （v196 起不走本表，改专用磁力弹道，见下）
 *   PlantJalapult      1 头: 恒定 JalaCabbage（v279 起；辣椒改由烧灼那一发
 *                            在发射时现换，见 battle_plants.c 的 jala_fire）
 *   PlantThreePeaterG  上下行: Garlic 700 / GarlicP 300（v117 拆开）；
 *                            中行 offsetLine=0 固定 GarlicP，见
 *                            pb_shot_mix_skip_lane()
 *
 * v117 三行依据（FireComponentDefinition / ComponentSet 里的
 * FireComponentProjectileWeight 树，weight 换算千分比）：
 *   TowerDefensePlantJalapultFireComponentDefinition.res
 *     [JalaCabbage 40伤] 单弹 weight 0.9 / [Jala 0伤] 单弹 weight 0.1
 *   TowerDefensePlantCornpultMComponentSet.res
 *     [MagnetDisable 60伤] weight 0.75 / [Magnet 60伤] weight 0.25
 *   TowerDefensePlantThreePeaterGFireComponentDefinition.res
 *     checkProjectileId=1 的加权树 Garlic 0.7 / GarlicP 0.3，
 *     fireProjectileList 三条发射头 offsetLine=-1/0/+1，
 *     其中 offsetLine=0 用 checkProjectileId=0 的恒定 GarlicP。
 * v117 当时只还原「两种弹丸各自独立」，每发伤害统一沿用植物表
 * d->projectileDamage(20)，刻意不引入原版 40/0/60 的玩法数值差异。
 * 后续版本已按各弹种 .res 的显式 baseDamage 陆续补齐（黄油 40、
 * 卷心菜 40、v313 海盗三线 25/50、v314 财神金币 100/500 …），
 * v315 把最后两处漏网的也对齐：爆米花投手的 Popcorn / Butter 均为 40，
 * 冰锥射手的 IceSpear 为 60（后者不走本表，直接改 td_plant.h）。
 * 因此本表的 dmg 现在一律是「该弹种自己的伤害」，不再等同植物表默认值。
 *
 * 黄油伤害统一 40（各 .res 显式 baseDamage=40）。定身时长按移植版
 * v213 的全局口径 BUTTER_STUN_SEC=2.5s（battle_internal.h），由
 * battle_damage.c 在命中时刷新；原作 Butter.tres 写 time=4.0、
 * BuffButter 基类默认 8.0，维护者 2026-11-11 明确要求全局缩到 2.5s，
 * 这次对齐数值不动它。
 * 汉堡射手的 3% 黄油在 pb_hamburger_pick()，来自它自己的 .res。
 *
 * 抽中非默认弹时弹道不变（pb_shot 按**发射者**的 trajectory 走），
 * 所以香蒲系的追踪弹换成黄油/卷心菜后照样追踪。 */
typedef struct { const char *proj; int dmg; int w; } PbMixPick;
typedef struct { const char *plant; PbMixPick slots[2][3]; } PbMixRow;
static const PbMixRow PB_SHOT_MIX[] = {
	{ "PlantCornpult",
	  /* v171：玉米概率 -10 个百分点（75% -> 65%），黄油 25% -> 35%。 */
	  { { { "Kernal", 20, 650 }, { "Butter", 40, 350 }, { 0, 0, 0 } },
	    { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } } },
	{ "PlantSnowCornpult",   /* v375 用户改：每发恒定黄油 40 伤，1s 定身 + 结束后 3s 强减速 */
	  { { { "Butter", 40, 1000 }, { 0, 0, 0 }, { 0, 0, 0 } },
	    { { "Butter", 40, 1000 }, { 0, 0, 0 }, { 0, 0, 0 } } } },
	{ "PlantThreeCornpult",
	  { { { "Kernal", 20, 750 }, { "Butter", 40, 250 }, { 0, 0, 0 } },
	    { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } } },
	{ "PlantKabbageTail",
	  { { { "Kernal", 20, 600 }, { "Cabbage", 40, 300 }, { "Butter", 40, 100 } },
	    { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } } },
	{ "PlantTwinKabbage",
	  { { { "Cabbage", 40, 1000 }, { 0, 0, 0 }, { 0, 0, 0 } },
	    { { "Kernal", 20, 900 }, { "Butter", 40, 100 }, { 0, 0, 0 } } } },
	/* v196：磁力玉米投手已改由 battle_plants.c 的专用弹道接管
	 * （battle_projectiles.c::update_magnet_lob），不再走这里的加权抽签，
	 * 所以本表不再登记 PlantCornpultM。原先的 75% MagnetDisable /
	 * 25% Magnet + 恒定 20 伤已被「高空磁吸 60 / 剥甲 20 / 普通投掷 20」
	 * 取代；v203 起普通投掷不再自造平抛曲线，直接走标准投手弹道
	 * （battle_plants.c::setup_catapult_lob）。
	 * 两个弹种图元（索引 53/54）仍保留，只在磁吸/平射两条分支里各自使用。 */
	/* v279（维护者 2026-11-14）：「川菜投手普通攻击都投球，只有触发烧灼的
	 * 那一下才出辣椒」。原来按原版 .res 的 900/100 加权，普通弹有 10%
	 * 直接变成 Jala（辣椒）弹，再叠加 battle_plants.c 里独立的 10% 烧灼抽签
	 * —— 玩家会看到「球」和「辣椒」两种飞行物乱跳，且辣椒不带火、带火的
	 * 反而是球。现在这里恒定 JalaCabbage，辣椒只在烧灼那一发由
	 * fire_bullet_proj() 现换（见那里的 jala_fire 分支）。 */
	{ "PlantJalapult",
	  { { { "JalaCabbage", 20, 1000 }, { 0, 0, 0 }, { 0, 0, 0 } },
	    { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } } },
	/* v344：直伤 20 -> 13（与海盗/杨桃三线统一削 1/3）。
	 * v345：用户「大蒜伤害也太高」再降到 12。中路不走本表，用的是
	 * td_plant.h 的默认弹 GarlicP，那边的 projectileDamage 同步改 12。 */
	{ "PlantThreePeaterG",
	  { { { "Garlic", 12, 700 }, { "GarlicP", 12, 300 }, { 0, 0, 0 } },
	    { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } } },
	/* v313：海盗三线射手。原作 FireComponentProjectileWeight 两个分支
	 * PeaBomb 0.70（原作 baseDamage 40，v314 -> 25，v344 -> 17）/
	 * CaskPea 0.30（原作 80，v314 -> 50，v344 -> 33），
	 * 三个发射头（offsetLine -1/0/+1）各自独立抽签 —— 正好是
	 * per_lane 循环每行调一次本函数，所以只要这一行 slot 0。
	 * v388：不改数据包 —— PeaBomb/CaskPea 复用 Pea/Chest 既有图元，
	 * 命中/分裂/击退结算原本就在 battle.c::bullet_hit。 */
	{ "PlantPiratePeater",
	  { { { "PeaBomb", 17, 700 }, { "CaskPea", 33, 300 }, { 0, 0, 0 } },
	    { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } } },
	/* v315（维护者 2026-11-15）：爆米花投手按原作全量对齐。
	 * TowerDefensePlantPopcornpultComponentSet.res 的加权树（work/plant_attrs.json
	 * 的 Fire_Resource_u2awc / p8qhq，weight 0.75 / 0.25）：
	 *   Popcorn  Fire_Resource_s7kx0  baseDamage 40 / fireMethodFlags 2（抛射）
	 *   Butter   Fire_Resource_qpt1r  baseDamage 40 / fireMethodFlags 2（抛射）
	 * 两发都是 LOB 弹道（弹道按发射者 trajectory=2 走，换弹不变），
	 * Butter 由 pb_shot_mix() 按名字自动挂 b->butter -> 命中定身。
	 * 原作 Popcorn.tres 还带 useRange(1.5,1.5) / hitPesontage=0.5 的
	 * 3x3 落点范围伤，Butter.tres 没有 —— 那份在 battle_projectiles.c
	 * 的 update_lob 里按弹种名单独结算，不在这里。
	 * 本格有冰焰南瓜壳时 Popcorn 会换 IcePopcorn，见
	 * battle_plants.c::fire_bullet_proj 的换弹分支；Butter 不受影响
	 * （Popcornpult.cs::PrepareProjectileData 只判 projectileName=="Popcorn"）。 */
	{ "PlantPopcornpult",
	  { { { "Popcorn", 40, 750 }, { "Butter", 40, 250 }, { 0, 0, 0 } },
	    { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } } },
};

/* 每发弹丸混合抽取。slot = 本轮第几发（0 起，对应 fireProjectileList
 * 的发射头顺序；battle.c 的 per_lane 循环里 q 就是它）。
 * 返回 1 = proj/dmg/butter 已填好（改发混合弹）；
 * 返回 0 = 该植物不在表里，按植物表默认弹打。 */
int pb_shot_mix(unsigned *rng_state, int type, int slot, int *proj, float *dmg, int *butter) {
	if (proj) *proj = 0;
	if (dmg) *dmg = 0.0f;
	if (butter) *butter = 0;
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || slot < 0 || slot > 1) return 0;
	const PbMixRow *mr = NULL;
	for (int i = 0; i < (int)(sizeof(PB_SHOT_MIX) / sizeof(PB_SHOT_MIX[0])); i++) {
		if (strcmp(PB_SHOT_MIX[i].plant, r->saveName) == 0) { mr = &PB_SHOT_MIX[i]; break; }
	}
	if (!mr) return 0;
	const PbMixPick *picks = mr->slots[slot];
	int total = 0;
	for (int i = 0; i < 3 && picks[i].proj; i++) total += picks[i].w;
	if (total <= 0) return 0;
	int roll = (int)(pb_rand(rng_state) % (unsigned)total);
	for (int i = 0; i < 3 && picks[i].proj; i++) {
		if (roll < picks[i].w) {
			int pj = pb_proj_index(picks[i].proj);
			if (!pj) return 0;
			if (proj) *proj = pj;
			if (dmg) *dmg = (float)picks[i].dmg;
			if (butter) *butter = strstr(picks[i].proj, "Butter") ? 1 : 0;
			return 1;
		}
		roll -= picks[i].w;
	}
	return 0;
}

/* ================= v313 财神金盏花：环形金币弹幕的弹种抽签 =========
 * 原作 TowerDefensePlantMarigoldG：
 *   IdleProcessing -> CanFireByData -> FireBurstAsync
 *   for i in 0..fireNum-1（fireNum=8 / fireInterval=6.0）：
 *     dir = Vector2.FromAngle(360/8 * i)
 *     CreateProjectileByData(0, (600,0), projectileData, -1, camp,
 *                            Vector2.Zero, spawnTweenOffset = dir*50)
 *     每发之间 WaitForAbilityTimeAsync(0.1)
 * 弹丸是三档加权金币（.res 实测 weight -> 千分比）：
 *   CoinSilver  0.60  baseDamage 100 -> v386 降 1/3 后 66.7
 *   CoinGold    0.35  baseDamage 500 -> v386 降 1/3 后 333.3
 *   CoinDiamond 0.05  baseDamage 1000（v314 平衡后 500 -> v386 降 1/3 后 333.3）
 * 三者都带 overrideHitTargetEvent + hitTargetEventList(collect=true)，
 * 原 v313 移植侧曾掉可拾取货币，v314（维护者要求）整个关掉，不再产币。
 * 返回 1 = 已填好 proj/dmg；0 = 弹种表没登记（静默不出弹）。 */
int pb_marigold_pick(unsigned *rng_state, int *proj, float *dmg) {
	static const struct { const char *name; float dmg; int w; } POOL[] = {
		/* v386（用户 2026-12-31）：888 财神金盏花伤害整体降 1/3（×2/3）。
		 * 权重不动，三档伤害同步缩：100->66.7 / 500->333.3 / 500->333.3。 */
		{ "CoinSilver",   66.7f,  600 },
		{ "CoinGold",    333.3f,  350 },
		{ "CoinDiamond", 333.3f,  50 },
	};
	if (proj) *proj = 0;
	if (dmg) *dmg = 0.0f;
	int roll = (int)(pb_rand(rng_state) % 1000u);
	int k = 0;
	for (; k < 2; k++) {
		if (roll < POOL[k].w) break;
		roll -= POOL[k].w;
	}
	int idx = pb_proj_index(POOL[k].name);
	if (!idx) return 0;
	if (proj) *proj = idx;
	if (dmg) *dmg = POOL[k].dmg;
	return 1;
}

/* v341 海盗三线射手「对宝箱特攻」的索敌标记。
 * 原作宝箱（ChestCoin / ChestCoinGold）是 TowerDefenseCharacterInstance，
 * 本来就进 checkRay；移植里它只是占格障碍（Grave），射线打不到，
 * 于是海盗永远不会朝宝箱开火 —— 「对宝箱 3 倍伤害」等于没有入口。
 * 只有这一株（PeaBomb / CaskPea 的唯一发射者）返回 1，其它植物照旧。 */
int pb_is_chest_buster(int type) {
	const TowerDefensePlantRow *d = row_of(type);
	return (d && d->saveName && !strcmp(d->saveName, "PlantPiratePeater")) ? 1 : 0;
}

int pb_is_marigold_ring(int type) {
	const TowerDefensePlantRow *d = row_of(type);
	return (d && d->saveName && !strcmp(d->saveName, "PlantMarigoldG")) ? 1 : 0;
}

/* 原版 fireProjectileList 允许某些发射头不参与加权抽签：
 * TowerDefensePlantThreePeaterGFireComponentDefinition.res 里三条发射头
 * 的 checkProjectileId 分别是 1 / 0 / 1（offsetLine=-1 / 0 / +1），
 * 只有上下两行用 check 1 的 Garlic 0.7 / GarlicP 0.3 加权树；
 * 中行用 check 0 的恒定 GarlicP。
 * 战斗层传 lane_off = 目标行 - 射手行；返回 1 = 本行跳过抽签，
 * 直接按植物表默认弹（正好是 GarlicP）打。 */
int pb_shot_mix_skip_lane(int type, int lane_off) {
	if (lane_off != 0) return 0;
	const TowerDefensePlantRow *r = row_of(type);
	return (r && strcmp(r->saveName, "PlantThreePeaterG") == 0) ? 1 : 0;
}

/* ================= 地刺踩踏的贴地散粒（v114）=================
 *
 * 原版依据：TowerDefensePlantCorntrop.cs:87-144 Attack(ulong randomSeed)
 *
 *   attackComponent.AttackAllFlag(attack=20, 2);
 *   AudioManager.Instance.AudioPlay("ProjectileThrow");
 *   string text = "Kernal"; double baseDamage = 20.0; int damageFlags = 3;
 *   if (val.Randf() < 0.15f) {
 *       text = "Butter"; baseDamage = 40.0; damageFlags = 2;
 *   }
 *   var data = new TowerDefenseProjectileCreateData(text) { ... };
 *   for (int i = 0; i < 4; i++) {
 *       overrides.useGravity = true;
 *       overrides.gridYOverride = base.gridPos.Y;
 *       overrides.ySpeedOverride = -200.0;
 *       FireComponent.CreateProjectilePositionByData(
 *           this, null, 0.0,
 *           logicalGlobalPosition + (RandfRange(-30,30), 30),
 *           (RandfRange(-20,20), 0), data, -1, camp, Vector2.Zero, overrides);
 *   }
 *
 * 两个容易做错的点：
 *   ① 抽签在循环**外**：一次攻击的 4 颗要么全是 Kernal，要么全是 Butter，
 *      不是每颗各自 15%。
 *   ② 这 4 颗是 useGravity 的贴地散粒，不是投手弹。逐条反编译依据见
 *      plant_behavior.h（isShooter=false / catapultOpen=false /
 *      下落接近地面才 SetMonitoring / 上升期 CanHitCharacter 直接 false）。
 *      v112 曾把它们塞进 update_lob() 做成抛射弹，玩家看到「地刺在发射
 *      子弹」，方向和观感都不对，v114 按原版重做：只保留「一次抽签 +
 *      4 次落点命中」，不生成任何飞行实体。
 *
 * 命中后的黄油定身沿用既有字段（与 battle_damage_projectile_hit 一致）：
 *   z->butter=1 / z->butter_time=BUTTER_STUN_SEC(2.5，v213 全局口径)
 *   -> battle_zombies.c zombie_try_butter() 让 timeScale 归零
 *   -> battle_render.c 画 S_BUTTER_SPLAT 黄油块。
 *
 * 下表以外的地刺（PotSpike / SpikeRock / Caltrop）在反编译里
 * Attack() 只有 AttackAllFlag + AudioPlay，不生成散粒，故查表返回 0。 */
typedef struct {
	const char *plant;
	PbSpikeScatter cfg;
} PbSpikeScatterRow;

static const PbSpikeScatterRow PB_SPIKE_SCATTER[] = {
	/*                count  chance  kernal butter  dx   hitR */
	{ "PlantCorntrop", { 4, 0.15f, 10.0f, 20.0f, 30.0f, 33.0f } },
};

int pb_spike_scatter(int type, PbSpikeScatter *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out || !r->saveName) return 0;
	for (int i = 0; i < (int)(sizeof(PB_SPIKE_SCATTER) /
	                         sizeof(PB_SPIKE_SCATTER[0])); i++) {
		if (strcmp(PB_SPIKE_SCATTER[i].plant, r->saveName) == 0) {
			*out = PB_SPIKE_SCATTER[i].cfg;
			return 1;
		}
	}
	return 0;
}

int pb_spike_scatter_pick(unsigned *rng_state, const PbSpikeScatter *cfg,
                          int *proj, float *dmg, int *butter) {
	if (proj) *proj = 0;
	if (dmg) *dmg = 0.0f;
	if (butter) *butter = 0;
	if (!rng_state || !cfg) return 0;
	int is_butter = ((float)(pb_rand(rng_state) % 10000u) <
	                 cfg->butter_chance * 10000.0f);
	int pj = pb_proj_index(is_butter ? "Butter" : "Kernal");
	if (!pj) return 0;
	if (proj) *proj = pj;
	if (dmg) *dmg = is_butter ? cfg->butter_dmg : cfg->normal_dmg;
	if (butter) *butter = is_butter;
	return 1;
}

/* ---- 保龄球滚动（BowlingComponent）----
 * 15 株保龄球植物，命中钩子（OnBowling）各异，逐株依据见
 * PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefensePlantBowling*.cs。
 *
 * 命中钩子语义：
 *   PB_BOWL_HURT     标准撞击：BowlingHurt num=1800；v285 起有甲时按原作
 *                    ×2/9 衰减到 400（battle_plants.c::bowling_impact_damage），
 *                    铁桶 / 橄榄球不再一撞就死
 *   PB_BOWL_JALA     辣椒坚果：CreateJalapenoFire(1800) 整行火 + 自毁
 *   PB_BOWL_CRATER   弹坑坚果：CraterCreate 砸坑 + 自毁
 *   PB_BOWL_SQUASH   窝瓜坚果：转 SquashComponent.Execute + 停滚
 *   PB_BOWL_GARG     Z 坚果：生成友方 ZombieGargantuar + 自毁
 *   PB_BOWL_EXPLODE  爆炸坚果（Boom）：ExplodeComponent.Explode + 自毁
 *   PB_BOWL_IMITATE  复活节彩蛋：停下播 Open → 变随机植物
 *   PB_BOWL_CRUSH    碾压：沿同一行连续秒杀（巨型坚果）。
 *                    不套 PB_BOWL_HURT 的护甲衰减 —— 原版巨型坚果就是碾死一路
 *
 * 特殊伤害：
 *   磁坚果（MagnetnutBowling）BitchUpdate 里把 hitEvent.num 改成
 *   1800 + breakDownArmor.hitPoints * 4.5，即吸到护甲后伤害更高。
 *   这里 magnet_scale=4.5，命中时按「当前已吸护甲血量」叠加。
 *
 * 速度：原作默认 rollXVelocity 200~250 / rollYVelocity 250，全部保龄球
 * 株共用默认值，故表里省略（battle_plants.c 里用常量）。
 * PB_BOWL_* 宏已上移到 plant_behavior.h，供 battle_plants.c 命中钩子分派。 */

typedef struct {
	const char *plant;
	PbBowling  cfg;
} PbBowlingRow;

static const PbBowlingRow PB_BOWLING[] = {
	/* 标准撞击 */
	{ "PlantWallnutBowling",           { PB_BOWL_HURT,   1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantFirenutBowling",           { PB_BOWL_HURT,   1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantIcenutBowling",            { PB_BOWL_HURT,   1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantVIPNutBowling",            { PB_BOWL_HURT,   1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantMelonnutBowling",          { PB_BOWL_HURT,   1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantBowlingWallnutShooterNormal", { PB_BOWL_HURT, 1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	/* 特殊撞击 */
	{ "PlantMagnetnutBowling",         { PB_BOWL_HURT,   1800.0f, -1, 200.0f, 250.0f, 250.0f, 4.5f } },
	/* 命中即触发 */
	{ "PlantJalaNutBowling",           { PB_BOWL_JALA,   1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantWallnutHoleBowling",       { PB_BOWL_CRATER, 1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	/* v278：巨型坚果（渲染 ×2 的那颗）从「命中即停滚自毁」改成碾压型。
	 * damage 保持 1800（与 BowlingHurt 同源），只是不再 return 1 销毁。 */
	{ "PlantWallnutSquashBowling",     { PB_BOWL_CRUSH,  1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantWallnutZBowling",          { PB_BOWL_GARG,   1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantBowlingWallnutShooterBoom",{ PB_BOWL_EXPLODE,1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
	{ "PlantBowlingEasterEgg",         { PB_BOWL_IMITATE,1800.0f, -1, 200.0f, 250.0f, 250.0f, 0.0f } },
};

int pb_is_bowling(int type) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !r->saveName) return 0;
	for (unsigned i = 0; i < sizeof(PB_BOWLING) / sizeof(PB_BOWLING[0]); i++)
		if (strcmp(PB_BOWLING[i].plant, r->saveName) == 0) return 1;
	return 0;
}

int pb_bowling(int type, PbBowling *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out || !r->saveName) return 0;
	for (unsigned i = 0; i < sizeof(PB_BOWLING) / sizeof(PB_BOWLING[0]); i++)
		if (strcmp(PB_BOWLING[i].plant, r->saveName) == 0) {
			*out = PB_BOWLING[i].cfg;
			return 1;
		}
	return 0;
}

/* ================= v125 亡语事件表 =================
 *
 * 20 株 + VIP 坚果（cross_check_deathrattle.py 的缺口清单，2026-11-07 复核）。
 * 每条都对着反编译源码的函数体抄，未做的近似在注释里写明「近似」，
 * 不按名字猜行为。消费点唯一：battle/battle_plants.c 的 plant_death_spawn()。
 *
 * arg 里的卡池写法：
 *   "Total/Colour"          -> 卡池 Total 的 Colour 稀有度
 *   "PlantPresentBox/*"     -> 抽奖盒子专用池，稀有度不限
 *   "@PlantJala"            -> 名字前缀（罐子豌豆/泡椒罐子这类「同家族随机」）
 */
static const struct { const char *plant; PbDeathEvent ev; } DEATH_EVENTS[] = {
	/* ---- 亡语冰冻：DestroySet 里 CreateColdEffect（3s 冻结 + 20 伤害）---- */
	{ "PlantCaltropSnow",      { PB_DEATH_COLD,        0,    NULL } },
	{ "PlantIceBomb",          { PB_DEATH_COLD,        0,    NULL } },

	/* ---- 亡语魅惑 ---- */
	{ "PlantHypnoBean",        { PB_DEATH_HYPNO_CELL,  0,    NULL } },
	/* 鬼影魅惑菇：每行最左列各生成一只被魅惑的黑色足球巨人 */
	{ "PlantHypnoShroomGhost", { PB_DEATH_HYPNO_ROWS,  0,    "ZombieFootballGargantuarBlack" } },

	/* ---- 亡语掉卡 ---- */
	{ "PlantPeaVase",          { PB_DEATH_PACKET,      0,    "PlantPeaShooterSingle" } },
	{ "PlantGardenSet",        { PB_DEATH_PACKET_RAND, 1,    "Total/Colour" } },
	/* v305：灵感菇改成「手动供能」引擎，旧亡语（死亡掉 2 张随机白卡）
	 * 已停用 —— 会和新的自毁演出 / 全场刷新 / 换卡抢同一帧。
	 * 保留条目并置 PB_DEATH_NONE，不删行，避免破坏表长对账脚本。 */
	{ "PlantLampShroom",       { PB_DEATH_NONE,        0,    NULL } },
	/* 泡椒罐子：原作把已装填的 jalaList 全部吐出来。移植版没有装填交互，
	 * 近似为「掉 1 张 jala 家族随机卡」，注释即口径。 */
	{ "PlantJalaVase",         { PB_DEATH_PACKET_RAND, 1,    "@PlantJala" } },

	/* ---- 亡语给阳光 ---- */
	{ "PlantSunTransfer",      { PB_DEATH_SUN,         300,  NULL } },
	/* v127 旗帜阳光豆：arg 让 SUN 分支额外置 wave_force（原作 NextWave）。 */
	{ "PlantSunFlagbean",      { PB_DEATH_SUN,         200,  "NextWave" } },
	/* VIP 坚果：dieCreateSunNum 200，成长后 400（VIPNut.cs:221） */
	{ "PlantVIPNut",           { PB_DEATH_SUN,        -200,  NULL } },

	/* ---- 亡语金币 / 卡价 / 僵尸 ---- */
	{ "PlantPanGoldBean",      { PB_DEATH_COINS,       0,    NULL } },
	{ "PlantCoffeebeanSale",   { PB_DEATH_COST_DOWN,   0,    NULL } },
	{ "PlantUpgradebean",      { PB_DEATH_UPGRADE,     0,    NULL } },
	{ "PlantMagicBean",        { PB_DEATH_ZOMBIE_CARD, 0,    NULL } },
	/* 普通咖啡豆：TowerDefensePlantCoffeebean.Explode() 唤醒同格所有同阵营角色。
	 * 这是白天睡眠闭环的解锁手段，必须与睡眠名单同时存在。 */
	{ "PlantCoffeebean",       { PB_DEATH_WAKE_CELL,   0,    NULL } },
	/* v380（用户）：成长咖啡豆 = 唤醒同格 + 成长表植物立即长成。 */
	{ "PlantGrowCoffeebean",   { PB_DEATH_GROW_CELL,   0,    NULL } },
	/* v382（用户）：禁忌咖啡豆 = 崩解爆炸后唤醒同格并给每株套 BuffTabooBean
	 * （TowerDefensePlantTabooBean.Explode()：WakeUp + BuffAdd(BuffTabooBean)）。 */
	{ "PlantTabooBean",        { PB_DEATH_TABOO_CELL,  0,    NULL } },

	/* ---- 亡语原地生成 / 接替 ---- */
	{ "PlantPresentBox",       { PB_DEATH_PLANT_RAND,  0,    "PlantPresentBox/*" } },
	{ "PlantPresentBoxGreen",  { PB_DEATH_PLANT_RAND,  1,    "PlantPresentBox/*" } },
	/* 装甲高坚果：dieNum 0..3，每次碎掉后原地接替下一阶段（血量 6000/4000/2000），
	 * 第 3 阶段只留裂痕特效、不再生成（TallnutArmed.cs:112 DestroySet）。 */
	{ "PlantTallnutArmed",     { PB_DEATH_RESPAWN,     3,    "PlantTallnutArmed" } },
	{ "PlantWallnutABC_A",     { PB_DEATH_RESPAWN,     0,    "PlantWallnutABC_B" } },
	{ "PlantWallnutABC_B",     { PB_DEATH_RESPAWN,     0,    "PlantWallnutABC_C" } },

	/* ---- 杂项 ---- */
	{ "PlantSunGodBean",       { PB_DEATH_SUN_ALL,     0,    NULL } },
	/* v208（维护者 2026-11-10）坑洞坚果：被啃死 / 被铲掉都会塌成一个大坑，
	 * 并摧毁本格其它植物。铲子那条路不走亡语（cause=SHOVEL），
	 * 由 battle_actions.c::battle_actions_dig 显式调同一个函数。 */
	{ "PlantWallnutHole",      { PB_DEATH_CRATER_CELL, 0,    NULL } },
	/* v313（维护者 2026-11-15）：宝藏树桩的「亡语掉 1 张黄金碎片」已整套
	 * 关闭。移植端本就没有碎片库存，掉落物只是折成 10 金币，留着既没有
	 * 玩法意义又白占一条亡语分派；相关 LOOT / COIN_KIND / 图元一并删除。
	 * 原作图鉴那条描述保留在 docs-开发日志/V310_RICHWOOD_20261115.md。 */
};

/* ---- v127 白天睡眠名单 ----------------------------------------------------
 * 来源：pck 里 adobe_animate/Asset/Anime/Character/Plant 下的 .res 中含 "sleep"
 * 动画剪辑的 24 个目录，名字与 TD_PLANTS 的 saveName 一一对应（Plant + 目录名）。
 * 原作由 SleepComponent 依据 daySleepValue / nightSleepValue 施加 "Sleep" Buff；
 * 移植版没有 component/buff 层，只保留「哪些植物会睡」这份数据事实，
 * 由 battle_plants_on_placed() 结合 Game.is_day 落地，WakeUp 清位。
 * 这份表是数据对账的结果，不是按名字猜的（tools/check_v127.py 逐条核对）。
 *
 * v222：另加寒冰菇王（PlantIceKing，第 25 条）—— 维护者指定「白天要睡觉」。
 * 它**没有** sleep 动画剪辑，是靠 Config 里的 sleepTime / costNight 判定为
 * 菇类作息，所以 check_v127 把它记成显式例外，而不是并进「有 sleep 动画」那 24 条。 */
static const char *const SLEEP_PLANTS[] = {
	"PlantDoomShroom",         "PlantFumeShroom",
	"PlantFumeShroomMagic",    "PlantGargantuarShroom",
	"PlantGloompult",          "PlantHypnoShroom",
	"PlantHypnoShroomLight",   "PlantIceSeaShroom",
	"PlantIceShroom",          "PlantIceSunShroom",
	"PlantJalaSunShroom",
	/* v171：磁力坚果按维护者要求取消白天睡眠，从名单移除。 */
	"PlantMagnetsShroom",      "PlantPuffPot",
	"PlantPuffShroom",         "PlantPuffShroomElf",
	/* v279（维护者 2026-11-14）：「小喷菇丛在白天不会正确睡觉」。
	 * 它是 v246 才加的一格三株变体（PlantPuffShroomCluster），复用
	 * PlantPuffShroom 的全部动画页，但 saveName 不同 —— 原名单只登记了
	 * 单株那两条，于是丛在白天永远醒着、照常喷孢子。 */
	"PlantPuffShroomCluster",
	"PlantScaredyShroom",      "PlantScaredyShroomElf",
	"PlantScaredySunShroom",   "PlantSeaShroom",
	"PlantSeaShroomMagic",     "PlantSnowShroom",
	"PlantSunShroomO",         "PlantWinterMelonShroom",
	/* v222（维护者 2026-11-11）：「寒冰菇王白天不会睡觉，改成白天会睡觉。」
	 * 它是钻石卡里的菇类，原作 TowerDefensePlantIceKing.res 同时带
	 * sleepTime 与 costNight（夜间折扣），与其余蘑菇同一套 SleepComponent 口径。
	 * 注意它的 AdobeAnimate 资源里没有 sleep 剪辑 —— 睡着时画面只能保持
	 * Idle，但逻辑上照样静止（不释放全场冰冻），这是数据缺口，不是行为分叉。 */
	"PlantIceKing",
	/* v275（维护者 2026-11-14）：「冰炬魅惑菇和几个毁灭菇都改成白天会睡觉」。
	 * 普通毁灭菇本来就在名单里，这里补齐 4 株名字同样以「毁灭菇」结尾的
	 * 变体（烈焰 / 红眼 / 魅惑 / 禁忌）+ 冰炬魅惑菇；毁灭海草、毁灭加农炮
	 * 不是菇，不动。它们与寒冰菇王一样没有 pck 的 sleep 动画剪辑，睡着时
	 * 画面保持 Idle，逻辑静止由 battle_plants_on_placed() 落地；
	 * check_v127.py 把它们记作显式例外，不混进「pck 有 sleep 动画」那侧。
	 * 注意：本段注释不要写带引号的表名，check_v127.py 是按正则抓整段的。 */
	"PlantHypnoShroomIce",
	"PlantDoomShroomF",
	"PlantDoomShroomGar",
	"PlantHypnoDoomShroom",
	"PlantTabooDoomShroom",
	/* v294（维护者 2026-11-15）：「冰菇窝瓜、QQ弹弹大喷菇、樱桃大喷菇、
	 * 阳光魅惑菇不会睡觉」—— 4 株补进白天睡眠名单。
	 * · PlantFumeShroomC / PlantSpringFumeShroom / PlantHypnoShroomSun 三株
	 *   在 pck 的 .res 里明确带 sleepTime=Day（原作 SleepComponent 口径），
	 *   属于名单漏登记；SpringFumeShroom 还覆写了 CanSleep 并注册 Sleep 动画，
	 *   HypnoShroomSun 在 instance.sleep 时早退不发魅惑。
	 * · PlantIceSquash 的 .res 没有 sleepTime 字段，与 v222 寒冰菇王、
	 *   v275 毁灭菇组一样按维护者裁定进名单，不是复刻 pck 配置。
	 * 四株都没有 pck 的 sleep 动画剪辑，睡着时画面保持 Idle，逻辑静止由
	 * plant_apply_day_sleep() 落地；check_v127.py 把它们记作显式例外，
	 * 不混进「pck 有 sleep 动画」那侧。注释里别写带引号的表名，
	 * check_v127.py 是按正则抓整段的。 */
	/* v371：冰菇窝瓜白天不睡，已移出睡眠名单。 */
	"PlantFumeShroomC",
	"PlantSpringFumeShroom",
	"PlantHypnoShroomSun",
	/* v295（维护者 2026-11-15）：「寒冰磁力菇、章鱼忧郁菇也不会正确睡觉」——
	 * 两株补进白天睡眠名单。二者在原作 .res 配置里都明确带 sleepTime=Day
	 * （与已在名单里的磁力菇 / 忧郁菇同一套 SleepComponent 口径），属于
	 * v127 名单按「pck 有 sleep 动画目录」建立时的漏登记：这两株都没有
	 * 自己的 sleep 剪辑，睡着时画面保持 Idle，逻辑静止由
	 * plant_apply_day_sleep() 落地。check_v127.py 记作显式例外，
	 * 不混进「pck 有 sleep 动画」那侧。注释里别写带引号的表名，
	 * check_v127.py 是按正则抓整段的。 */
	"PlantMagnetShroomIce",
	"PlantSquidGloomShroom",
	/* v302（用户 2026-11-15）：辣椒大炮菇白天不会睡觉。
	 * 它的 .res 明确带 sleepTime = Day（与已在名单里的大喷菇同族），
	 * 属于 v127 名单按「pck 有 sleep 动画目录」建立时的漏登记：
	 * 它没有自己的 sleep 剪辑，睡着时画面保持 Idle，逻辑静止由
	 * plant_apply_day_sleep() 落地。v294 补同族四株时漏了它。
	 * check_v127.py 记作显式例外，不混进「pck 有 sleep 动画」那侧。
	 * 注意本段注释别写带引号的植物名，那个脚本是按正则抓整段的。 */
	"PlantPowShroom",
	/* v316（用户 2026-12-03）：辣椒小喷菇是原创植物，pck 里没有它、也没有
	 * sleep 剪辑。它整体复用 PlantPuffShroom 的作息（母本在本名单里），
	 * 不加这一行就会重复 v279「小喷菇丛在白天不会正确睡觉」那个 bug：
	 * 白天照样站岗喷孢子。睡着时画面保持 Idle，逻辑静止由
	 * plant_apply_day_sleep() 落地。check_v127.py 记作显式例外，
	 * 不混进「pck 有 sleep 动画」那侧。本段注释刻意不写带引号的植物名，
	 * 那个脚本是按正则抓整段的。 */
	"PlantJalaPuffShroom",
};

int pb_sleeps_at_day(int type) {
	/* 首次调用时把名字解析成 TD_PLANTS 下标并缓存；表是静态的，下标稳定。
	 * v275 扩到 29 条、v279 补 1 条、v294 补 4 条、v295 补 2 条、
	 * v302 再补 1 条 -> 现 37 条；cached[48] 留足余量，
	 * 别让后续再加条目时静默截断。 */
	static int cached[48];
	static int n = -1;
	if (n < 0) {
		n = 0;
		for (unsigned i = 0; i < sizeof(SLEEP_PLANTS) / sizeof(SLEEP_PLANTS[0]); i++) {
			int t = pb_type_of_name(SLEEP_PLANTS[i]);
			if (t > 0 && n < (int)(sizeof(cached) / sizeof(cached[0]))) cached[n++] = t;
		}
	}
	for (int i = 0; i < n; i++) if (cached[i] == type) return 1;
	return 0;
}

/* ---- v131 唤醒者总表（13 个待接实体）----------------------------------
 * 来源：resources/pvz_src/TowerDefensePlant*.cs 里带 WakeUp() 的植物。
 * 反编译共 16 个，其中 3 个（Coffeebean / CoffeebeanSale / SunGodBean）
 * v127 已接，见 DEATH_EVENTS[] 的 WAKE_CELL / COST_DOWN / SUN_ALL 与
 * battle_plants_on_placed()；这里不重复登记，否则促销豆会降价两次。
 *
 * 范围只有两种：cell = cell.characterList / GetCharacterList，
 * all = TowerDefenseManager.GetCampFriendly()。移植版植物全是同阵营、
 * Zombie 没有 asleep，所以几处降级口径写在这里，不藏在调用侧：
 *   · Apple.RunApple() 还唤醒全部僵尸 → 无对象，跳过；
 *   · CoffeeSheild.Explode() 的 GetShieldCells() 无对应系统 → 近似同格；
 *   · MagicBean.Explode() 的 PickTarget 僵尸 / HypnoSeed.DestroySet()
 *     新生成的催眠菇 → 目标不存在，近似同格；
 *   · Apple.RunApple() / CoffeeBlover.Run() 是能力触发，移植版没有
 *     吹 / 冲撞那套能力系统，近似到「落位时」；
 *   · EnergyBean._Process() 每 1.0s 同格唤醒，用全局时间跨整点实现。
 * 其余都是 Explode() / DestroySet()，对应移植版销毁前 plant_death_spawn()。
 */
typedef struct {
	const char   *name;
	unsigned char all, on_place, on_death, periodic;
} PbWakeSrc;

static const PbWakeSrc WAKE_SOURCES[] = {
	/* 名字                     全场 落位 销毁 每秒   原版方法 */
	{ "PlantApple",              1,   1,   0,   0 },  /* RunApple */
	{ "PlantCoffeeBlover",       1,   1,   0,   0 },  /* Run */
	{ "PlantCoffeeSheild",       0,   0,   1,   0 },  /* Explode */
	{ "PlantEnergyBean",         0,   0,   0,   1 },  /* _Process */
	{ "PlantHypnoBean",          0,   0,   1,   0 },  /* Explode */
	{ "PlantHypnoSeed",          0,   0,   1,   0 },  /* DestroySet */
	{ "PlantLightBean",          0,   0,   1,   0 },  /* Explode */
	{ "PlantMagicBean",          0,   0,   1,   0 },  /* Explode */
	{ "PlantMoonGodBean",        1,   0,   1,   0 },  /* Explode */
	{ "PlantPanGoldBean",        0,   0,   1,   0 },  /* Explode */
	{ "PlantSunFlagbean",        0,   0,   1,   0 },  /* Explode */
	{ "PlantTabooBean",          0,   0,   1,   0 },  /* Explode */
	{ "PlantUpgradebean",        0,   0,   1,   0 },  /* Explode */
};

int pb_wake_rule(int type, PbWakeRule *out) {
	/* 与 SLEEP_PLANTS 同款：首帧把名字解析成 TD_PLANTS 下标并缓存。 */
	static int types[sizeof(WAKE_SOURCES) / sizeof(WAKE_SOURCES[0])];
	static int ready = 0;
	if (!ready) {
		for (unsigned i = 0; i < sizeof(WAKE_SOURCES) / sizeof(WAKE_SOURCES[0]); i++)
			types[i] = pb_type_of_name(WAKE_SOURCES[i].name);
		ready = 1;
	}
	if (type <= 0) return 0;
	for (unsigned i = 0; i < sizeof(WAKE_SOURCES) / sizeof(WAKE_SOURCES[0]); i++) {
		if (types[i] != type) continue;
		if (out) {
			out->all      = WAKE_SOURCES[i].all;
			out->on_place = WAKE_SOURCES[i].on_place;
			out->on_death = WAKE_SOURCES[i].on_death;
			out->periodic = WAKE_SOURCES[i].periodic;
		}
		return 1;
	}
	return 0;
}

int pb_death_event(int type, PbDeathEvent *out) {
	const TowerDefensePlantRow *r = row_of(type);
	if (!r || !out || !r->saveName) return 0;
	for (unsigned i = 0; i < sizeof(DEATH_EVENTS) / sizeof(DEATH_EVENTS[0]); i++)
		if (!strcmp(DEATH_EVENTS[i].plant, r->saveName)) {
			*out = DEATH_EVENTS[i].ev;
			return 1;
		}
	return 0;
}

/* ================= v301 第 10 章「魔法系」识别 =================
 *
 * 这一批植物的玩法全都写在各自的 C# 里（不在 .res 数据表能表达的范围内），
 * 所以移植侧按 saveName 精确识别，再在 battle_plants.c 的组件层实现。
 * 依据：resources/pvz_src/TowerDefensePlant*.cs 与 pck 里的 .res 配置。
 */
int pb_is_elf(int type) {
	/* 精灵小喷菇 / 精灵胆小菇：临时召唤物，50 秒后消隐、且不吸引僵尸索敌
	 * （TowerDefensePlantPuffShroomElf.cs:64/164/194）。 */
	return plant_is(type, "PlantPuffShroomElf") ||
	       plant_is(type, "PlantScaredyShroomElf");
}

int pb_is_elf_scaredy(int type) {
	/* 只有胆小精灵会「受惊即散」：ScaredyShroomElf.cs:140/149。 */
	return plant_is(type, "PlantScaredyShroomElf");
}

int pb_is_guard_nut(int type) {
	/* 坚果护卫：自带 GuardNutShield 护甲 + 长枪近战（GuardNut.cs:41/79）。 */
	return plant_is(type, "PlantGuardNut");
}

int pb_is_wizard(int type) {
	/* 巫师南瓜：每 20 秒投掷 3 发变形魔法（PumpkinWizard.cs:165/277）。 */
	return plant_is(type, "PlantPumpkinWizard");
}

int pb_is_magic_root(int type) {
	/* 魔法树根：本身就是「底座」——被升级植物（原始钢刺果）覆盖替换时，
	 * 替换它的那一株吃 MagicRootHaste（×2 攻速 30 秒）。
	 * 原作靠 config.coverEvents = CoverAddBuff 触发，图鉴文案
	 * 「能够承载部分升级植物的神奇树根」，pck 的 plantCover 列表印证同一个
	 * 方向：PlantTallnutPS 的底座含 PlantMagicRoot。 */
	return plant_is(type, "PlantMagicRoot");
}

int pb_is_lily_magic(int type) {
	/* 魔法睡莲：同格有魔法体质植物才启动，5 秒一发 MagicShock。 */
	return plant_is(type, "PlantLilyPadMagic");
}

int pb_is_magic_physique(int type) {
	/* 原作判据 LilyPadMagic.cs:88 / MagicStoneNut.cs:120 用的是
	 * `physiqueTypeFlags & 0x1000`（CHARACTER_PHYSIQUE_TYPE 的魔法位）。
	 * 所以这里不看名字，直接读数据行的 physiqueTypeFlags —— 以后新增的
	 * 魔法系植物自动进名单，不需要再补表。 */
	const TowerDefensePlantRow *r = row_of(type);
	return r && (r->physiqueTypeFlags & 0x1000) != 0;
}

int pb_is_sea_magic(int type) {
	/* 魔法海蘑菇：普通攻击射 MagicBubbleShot（v347 起 25 伤 / 1.5s），
	 * 每次开火有 15% 概率把这一发换成封印泡泡 MagicBubbleSeal
	 * （50 伤 + 同格扩散 + 目标 3 秒定身），见 battle_plants.c 的
	 * sea_magic_roll_seal()；v307 那套 10 秒计时器已停用。 */
	return plant_is(type, "PlantSeaShroomMagic");
}

int pb_is_richwood(int type) {
	/* v310 宝藏树桩：图鉴「收集经过的直射子弹，每 6 枚转换成一枚宝箱
	 * 子弹向前发射」。原作数据表 fireInterval=0、projectile=0，能力全在
	 * TowerDefensePlantRichwood.cs 的组件里，移植端按组件层实现。 */
	return plant_is(type, "PlantRichwood");
}

int pb_is_hypno_light(int type) {
	/* 荧光魅惑菇：数据表 fireInterval=0、projectile=0 —— 它根本不做常规
	 * 射击。火力全部来自「每新种一株，全场同类各发一枚 MagicFlashBall」，
	 * 每株最多 3 发（TowerDefensePlantHypnoShroomLight.cs 的
	 * AnnouncePlanted / TryFireFlash / MaxFlashNum）。 */
	return plant_is(type, "PlantHypnoShroomLight");
}
