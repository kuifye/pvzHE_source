/*
 * plant_behavior.h —— 植物行为抽象层
 *
 * 设计目标（用户要求）：
 *   行为由「能力标签 + 参数」驱动，不在玩法代码里逐株硬编码。
 *   新增植物只需重新跑生成器（tools/gen_plant_meta.py），本模块零改动。
 *
 * 分工：
 *   battle.c    —— 场景流程（阳光/种植/波次/胜负）
 *   plant_behavior.c —— 植物能力判定、落点合法性、弹道行为、护盾关系
 *
 * 能力标签见 orig/td_plant_meta.h 的 TD_AF_*：
 *   TD_AF_FLOAT  漂浮（plantGridType 含 AIR）：落点与绘制特殊处理
 *   TD_AF_SHIELD 护盾：可为其他植物提供保护
 *   TD_AF_TRACK  追踪弹道（fireMethodFlags & 0x20）
 *   TD_AF_LOB    抛物弹道（fireMethodFlags & 0x02）
 *   ...
 *
 * 原作依据：
 *   漂浮判定   TowerDefenseCellInstance.CanPacketPlant:989
 *              （植物 plantGridType 与格子 gridType 必须有交集）
 *   护盾判定   TowerDefensePacketConfig.GetPlantCover():798
 *              plantCover 列出可覆盖植物；plantCoverSelf 覆盖自己
 *   弹道判定   FireComponent.cs:3051-3055
 *              fireMethodFlags & 0x20 -> 追踪；& 0x02 -> 抛射
 *   追踪算法   BulletField.ProcessTrackData():2956
 */
#ifndef PLANT_BEHAVIOR_H
#define PLANT_BEHAVIOR_H

#include "battle_internal.h"

/* ---- 格子网格类型（照抄 TowerDefenseEnum.PLANTGRIDTYPE）---- */
#define TD_GRID_NOONE     0
#define TD_GRID_SOIL      1
#define TD_GRID_GROUND    2
#define TD_GRID_WATER     3
#define TD_GRID_AIR       4
#define TD_GRID_LILYPAD   5
#define TD_GRID_POT       6
#define TD_GRID_SURROUND  7
#define TD_GRID_GRAVESTONE 8
#define TD_GRID_CRATER    9
#define TD_GRID_BRICK    10
#define TD_GRID_ICECAP   11
#define TD_GRID_PLANT    12

/* ---- 能力查询（全部基于 TD_PLANT_META 的 flags，无需逐株判断）---- */

/* 取植物的数据行（含全部元数据字段：flags / trajectory / gridMask /
 * shotCount / offsetLineMask / checkAllLine）。
 * 返回 NULL 表示类型非法。
 *
 * 注意：TD_PLANTS[] 与 TD_PLANT_META[] 是**不同的表**（115 株 vs 354 株，
 * 顺序也不同），不要用 type-1 去索引元数据表。 */
const TowerDefensePlantRow *pb_row_of(int type);

/* 该植物是否漂浮（AIR 类：咖啡豆/咖啡伞等） */
int pb_is_floating(int type);

/* v378：生命重塑者（无视地形/门禁，叠种在任何植物上、无敌） */
int pb_is_relife(int type);

/* 该植物横向占几格地（原作 TowerDefensePlantConfig.extendGrid）。
 * 1 = 普通单格；2 = 玉米加农炮 / 热狗射手这类还占右邻一格。
 * 数据表：orig/td_plant_extend_grid.h（tools/gen_plant_extend_grid.py 生成）。
 * 使用点：种植/铲除校验、僵尸啃食、渲染锚点、出膛点（battle_geometry.h）。 */
int pb_plant_col_span(int type);

/* 该植物能接受的地形条件掩码（battle_map.h 的 MAP_COND_*）：
 * 由原作 plantGridType 位集合换算——SOIL/GROUND 都算「草地」，WATER 算「水」，
 * BRICK 算「屋顶」，SURROUND(南瓜壳) 与空集合走默认「草地|花盆|莲叶」。
 * 漂浮植物返回 0：它只要求该格有空中层，由落点逻辑单独判定。 */
unsigned pb_plant_condition(int type);

/* ---- 落点判定快照（v79）----
 * 「这株植物能不能种在这格」的全部规则收在 pb_can_place()，调用方只负责
 * 组装一格状态快照，不参与任何规则判断。 */
typedef struct {
	unsigned cond;      /* battle_map_cell_condition()：该格地形条件掩码 */
	unsigned layers;    /* battle_map_cell_layers()：该格地层位（判空中层） */
	unsigned occupied;  /* bit N = 第 N 个槽已有植物（N 见 TD_SLOT_*） */
	int blocked;        /* 该格被墓碑/符文石/宝箱占住（只有清墓碑家族能种） */
	/* v267：本格花盆槽（TD_SLOT_POT）里放的是不是「盛水陶盆」。
	 * v279 起它的语义是**只有水**：花盆把格子条件改写成 MAP_COND_POT，
	 * 盛水陶盆则改写成 MAP_COND_WATER（不再并上 POT）—— 盆里盛水没有土，
	 * 只认水生植物；普通植物请用普通花盆。
	 * 由 battle_actions.c 在组装快照时按花盆槽里那株的 saveName 填；0 表示
	 * 普通花盆 / 该槽为空，行为与 v266 逐字节一致。 */
	int pot_water;
} PBCellState;

/* 返回 1 = 可以种；0 = 不行。type 非法也返回 0。 */
int pb_can_place(int type, const PBCellState *cell);

/* 这株植物的攻击能否命中**空中单位**（气球僵尸这类）。
 * 依据植物 .res 的 collisionFlags 是否带 OFF_GROUND(2) 位：
 *   仙人掌 11 / 各种投手 43 / 香蒲 11 / 忧郁菇 43 -> 1
 *   普通射手 1 或 9                              -> 0
 * 见 plant_behavior.c 里 pb_can_hit_air() 的推导。 */
int pb_can_hit_air(int type);

/* 该植物**射出的弹丸**能否命中空中单位（气球僵尸这类）。v68。
 *
 * 与 pb_can_hit_air 的区别：那一个是爆/AOE 用的「这株的攻击范围够不够高」，
 * 这一个只管子弹——而且判据换成**弹种**而不是植物的 collisionFlags：
 *   追踪弹（香蒲/猫尾草 traj=3）        -> 1
 *   刺类弹种（弹种名含 "Spike"）        -> 1
 *   抛射（traj=2，投手/加农炮）         -> 0
 *   其余直射（豌豆/西瓜线弹/星星…）      -> 0
 * 依据见 plant_behavior.c 里 pb_shot_can_hit_air() 的注释。 */
int pb_shot_can_hit_air(int type);

/* v138：猫蒲类「先把气球僵尸全部打下来」的识别。
 * 两个特征同时满足才算：追踪弹(traj=3) + 仙人掌类型子弹（弹种名含 Spike）。
 * 按**植物**判（不按每颗子弹）：香蒲族有 projectileWeight 加权树，单发会被
 * 换成黄油/卷心菜，换了弹种它依然是这类植物。结果发射时写进
 * Bullet.balloon_first，由 find_tracking_target() 执行优先级。 */
int pb_track_balloon_first(int type);

/* v158：仙人掌族「对空优先 + 长高开火」的识别。
 * 原作 FireComponentDefinition.airFirst=true 且挂了 FireComponentExtendCactus
 * 状态机的 4 株（work/plant_attrs.json 的 preExtendInstanceId =
 * "character.fire.cactus"）：普通仙人掌 / 寒冰仙人掌 / 骄阳仙人掌 / 全息仙人掌。
 * 有气球时 FireComponent.cs:3616 的两轮 priority pass 只跑空中那轮 check
 * （IsIdleFireCheckInPriorityPass:773），并且 ExtendCactus 切 ToUp 用
 * UpFire（全息仙人掌是 ShootingHigh）动画；气球清空才回到地面那轮。
 * 另两株 airFirst=true 但没有长高状态机（猫砂盆 / 阳光南瓜掌）不在此列：
 * 猫砂盆的追踪弹已由 pb_track_balloon_first() 处理，南瓜掌是抛射+split 贴图。 */
int pb_cactus_air_first(int type);

/* 该植物**贴地范围攻击**（AttackComponent 的 3x3 格窗 / 像素检测框）
 * 能否命中空中单位。v69b。
 *
 * 和前两个的区别：那两个判的是「打出去的弹丸」，这个判的是**近战/范围**。
 * 原作 AttackComponent.cs:3331 取窗口内角色后还有一步
 * TargetIntersectsEachCheckShape(item2)：气球飞行时整个 hitRect 被抬高，
 * 与贴地的检测框不相交 —— 忧郁菇 / 大喷菇 / 窝瓜这类地面范围攻击
 * 一律够不着气球（PvZ1 同样如此：气球只吃仙人掌的刺、香蒲的追踪刺、
 * 三叶草的吹）。
 *
 * 固定返回 0，且**不再**读 collisionFlags：杂交版给忧郁菇也写了 43，
 * 那份掩码本意是「落地后什么都能砸」，被旧实现误读成「够得着空中」。
 * 将来真出现对空近战植物，再在这里给它开例外。 */
int pb_melee_can_hit_air(int type);

/* 该植物的护盾可保护对象位图 */
unsigned int pb_cover_mask(int type);

/* 该植物是否覆盖自己（南瓜套娃） */
int pb_cover_self(int type);

/* 弹道类型：TD_TRAJ_NONE / LINE / LOB / TRACK */
int pb_trajectory(int type);

/* 漂浮植物的落点偏移（世界单位，原作漂浮植物绘制在格子上方）
 * 非漂浮植物返回 0。 */
float pb_floating_offset(int type);

/* 底座槽位（莲叶/花盆类）的挂载抬高量，世界单位；非底座返回 0。
 *
 * 原作依据：这类底座各有一份 SlotComponentDefinition.res，posMarkPath 指向
 * 场景树里的 Marker2D；SlotComponent.cs:258 把
 *   (父植物逻辑Y - Marker2D逻辑Y) / transformPoint.GlobalScale.Y
 * 写进 occupant 的 groundHeight，渲染层统一按该高度抬高，卸载底座时恢复。
 * 也就是「配置驱动的角色高度」，不是绘制层写死的偏移。
 * 移植版没有 Godot 节点树，故把抬高量下沉为按底座类型可配置的数据表，
 * 由 draw_plant_visual() 在算底边锚点时统一读取一次。 */
float pb_slot_mount_lift(int type);

/* v315：本格花盆槽里是不是「盛水陶盆」。
 * v267 起这段判定是 battle_actions.c 的一个 file-static（种植条件与两格
 * 扩展格用）；v315 莲叶要画在盆**上面**、铲子也要先挖莲叶，渲染层与铲子
 * 都得读同一份，故提到这里做唯一入口 —— 两处各写一遍字符串比较，迟早
 * 会漂成「画的是莲叶、挖掉的是盆」。 */
int pb_is_water_pot(int type);

/* v315：本格是不是「盛水陶盆里坐着莲叶」。
 * 只有这一种组合需要把绘制/铲除顺序反过来（先盆后莲叶）：盛水陶盆高 73
 * 世界单位、水面约在 43，而全局层次表把莲叶钉在最底层（水面里的莲叶确实
 * 该压在所有植物下面），盆后画就会整块盖住浮到水面的莲叶。
 * 传 type（0 = 该槽为空），不传 Plant*，免得多一条对 battle_internal.h 的依赖。 */
static inline int pb_pot_under_pad(int pot_type, int pad_type) {
	return pad_type > 0 && pb_is_water_pot(pot_type);
}

/* 护盾查询：shield_type 的护盾能否保护 target_type
 * 依据 plantCover 列表（原作 GetPlantCover 返回被保护植物名）。 */
int pb_covers(int shield_type, int target_type);

/* 弹道参数：按 trajectory 取出发射参数
 *   LINE  : 直射，speed = speed
 *   LOB   : 抛物线，按原作初速/重力解算（见 battle_internal.h 的 CATAPULT_*）
 *   TRACK : 追踪，speed = speed * TRACK_SPEED_FACTOR
 * 返回 0 表示该植物不发射。 */
typedef struct {
	float speed;         /* 水平速度（世界单位/秒） */
	float height;        /* 预留：旧版投手顶点高度。投手弹道已改为按原作
	                      * 700px/s 初速 + 1150px/s² 重力解算，不再读这个字段。 */
	int   track;         /* 1 = 追踪弹 */
	int   lob;           /* 1 = 抛物线 */
	int   hitRadius;     /* 命中判定半径（世界单位） */
} PbShot;

int pb_shot(int type, PbShot *out);

/* 射击间隔（秒）：覆盖表 plant_behavior_overrides.h 给了就用它，
 * 否则用 dflt（调用方传 .res 的 fireInterval）。
 * 用于「脚本里有默认值、资源没序列化」的植物，典型是海冰菇。 */
float pb_fire_interval(int type, float dflt);

/* 射击最大飞行距离（单位：格）；-1 = 不限。
 * 原作 FireComponent.fireLength，BulletField 用
 *   checkDistance = 地图格宽 * fireLength
 * 判超距销毁（ProcessShooterData:2684 / ProcessTrackData:3053）。
 * 全库仅 7 株短手植物非 -1（见 .c 里的表与来源）。 */
float pb_shot_range(int type);

/* ---- 多路发射 ----
 * 原作 FireComponent 的三个字段决定「同时打几路」：
 *   fireProjectileList 数量 = 同时发射路数（shotCount）
 *   offsetLine             = 相对自身行的偏移（-1 / 0 / +1）
 *   checkAllLine           = 是否搜索所有行（追踪/全向）
 *
 * 例：
 *   三线射手  shotCount=3, offsetLine=[-1,+1]  -> 打本行 + 上下各一行
 *   星光果    shotCount=5, checkAllLine=1      -> 四面八方
 */
int pb_shot_row_offset(int type, int i, int row);
int pb_multi_shot(int type);
int pb_check_all_line(int type);

/* ---- 格子槽位（v15）----
 *
 * 原作每个格子按 PLANTGRIDTYPE 分槽（TowerDefenseCellInstance.slot）：
 *   植物按自己的 plantGridType 占用对应类型的槽；
 *   同类型槽已占用 -> 不能再种（同类互斥）；
 *   不同类型槽 -> 可以共存（异类共存）。
 *
 * 判定优先级（照抄原作 CharacterAdd 的覆盖逻辑）：
 *   1. plantGridOverrideType != NOONE 时，用它作为槽位
 *      （花盆=6 POT、莲叶=5 LILYPAD、南瓜=7 SURROUND）
 *   2. 否则取 plantGridType 里「最具体」的那个类型：
 *      AIR > WATER > LILYPAD > POT > SURROUND > GROUND
 *
 * 返回 TD_SLOT_* 之一。
 */
int pb_slot_of(int type);

/* v206：升级植物「只能种在特定底座上、种下后替换该底座」（原版紫卡语义）。
 * 返回该植物要求的底座植物 saveName 列表与数量；非此类植物返回 NULL。
 * 当前只登记猫尾草（猫蒲）：必须种在莲叶或豌豆莲叶上，种下后替换掉莲叶。
 * 其余紫卡（忧郁菇/机枪豌豆/吸金磁…）若也要收口，在此加一行即可。 */
const char *const *pb_upgrade_bases(int type, int *out_n);
int pb_is_upgrade_plant(int type);

/* v311：这张卡的 saveName 是否属于「需要替换种植」的升级卡
 * （= 在 s_upgrade_base[] 或 s_dual_base[] 里登记过，含热狗射手/豌豆大炮
 * 这类双底座植物）。选卡界面「升级」分类与它的紫色卡框共用这一个判据，
 * 以后加升级卡只要在 plant_behavior.c 的表里加一行，界面自动跟上。 */
int pb_is_base_replace_name(const char *name);

/* v208：跨两格的升级植物（热狗射手）要求**两个占格**都有合格底座。
 * 返回底座 saveName 列表与数量；非此类植物返回 NULL。
 * 与 pb_upgrade_bases 的区别见 plant_behavior.c 的 s_dual_base 注释。 */
const char *const *pb_dual_bases(int type, int *out_n);

/* v211：升级/双底座表里的通配符底座——表示「任意豌豆类植物」（saveName 含 "Pea"）。
 * pb_base_match() 据此把精确匹配升级成「家族匹配」，改表即改所有消费端。 */
#define PB_BASE_ANY_PEA "*PEA*"

/* 底座匹配：rule 为表里的底座项，cand 为候选底座植物的 saveName。
 * 普通项精确 strcmp；PB_BASE_ANY_PEA 按「豌豆类」家族匹配（saveName 含 "Pea"）。 */
int pb_base_match(const char *rule, const char *cand);

/* v221：这株「护盾」落位后接替莲叶的水面支撑（当前是猫窝 PlantCatPumpkin）。
 * 判据从 s_upgrade_base[] 推：占 SURROUND 槽 + 底座全是莲叶类。
 * 用途：猫窝把莲叶替换掉之后，那一格仍要能种别的植物（水面 -> 莲叶条件）。 */
int pb_shell_gives_lily_base(int type);

/* 植物 saveName -> TD_PLANTS 下标 + 1；查不到返回 0。
 * 关卡预置植物表（orig/td_preplant.h）只存原作名字，落位前要用它翻译。 */
int pb_type_of_name(const char *name);

/* 南瓜壳该罩在哪个槽的植物上。occ 是「本格除 SURROUND 外各槽是否有人」的
 * 位图（bit k = 槽 k 有植物）。按 漂浮 > 普通 > 水生 > 花盆 > 莲叶 的优先级
 * 挑一个宿主槽；没得罩返回 -1。 */
int pb_shield_host_slot(unsigned occupied);

/* 该植物是否为近战/范围攻击型（AttackComponent，如忧郁菇） */
int pb_is_melee(int type);

/* 近战/范围攻击参数；返回 0 表示该植物没有近战攻击
 *
 * 【格范围 vs 像素范围】
 * 原作 AttackComponent 有两种检测方式（AttackComponent.cs）：
 *   UsesGridArea = false -> 用 checkShapeResources（Aabb/Rectangle 形状，像素）
 *   UsesGridArea = true  -> 用 SetCheckAreaGridRadius(radius)
 *                           worldRect = 格子中心 ± gridSize*(radius*2+1)
 *
 * 忧郁菇家族（GloomShroom / ButterGloomShroom / GloomSquash / Gloompult /
 * SquidGloomShroom）在各自 _Ready() 里都调用了
 *     attackComponent.SetCheckAreaGridRadius(Vector2I.One)
 * 即 gridCols=1、gridRows=1 -> 以自身格为中心的 3x3 格。
 *
 * 这个 radius 只写在 C# 代码里，**不在 .res 配置里**，所以数据表抓不到，
 * 需要由 orig/td_behavior.h 的覆盖表补上。
 */
typedef struct {
	float interval;  /* 攻击间隔（秒） */
	float width;     /* 攻击范围宽（世界像素，仅 gridCols==0 时有效） */
	float height;    /* 攻击范围高（世界像素，仅 gridRows==0 时有效） */
	int   allRow;    /* 1 = 攻击覆盖所有行（AOE） */
	int   checkLine;  /* 1 = 只打本行；0 = 跨所有行（AOE） */
	int   damage;    /* 单次伤害 */
	int   gridCols;  /* >0 = 按格判定：横向半径（列），1 表示左右各一格 */
	int   gridRows;  /* >0 = 按格判定：纵向半径（行），1 表示上下各一行 */
	/* 1 = 跳砸型（窝瓜家族）：只结算一次，砸完自身消失。
	 * 原作由 SquashComponent 驱动，AttackDeal -> TryStartSquashDeathrattle，
	 * 不是周期性持续伤害。见 TowerDefensePlantWallnutSquash.cs:74 */
	int   smash;
	/* ---- v32 大喷菇雾气（PBOV_FUME）----
	 * fume   = 1：damageFlags=2 —— 铁门/梯子/报纸这类「手持盾」不吸收，
	 *              伤害直接进本体；路障/铁桶等头戴盔照样先扣。
	 * forward= 1：checkShape 是 SegmentShape2D a=(0,0) b=(100,0)，
	 *              只覆盖身前 0..100px（不再是 ±width 的居中矩形）。
	 * cherry = 1：命中额外挂 BuffCherry，3 秒后僵尸自爆（100 伤 3x3）。 */
	int   fume;
	int   forward;
	int   cherry;
	int   stress_cross; /* six long horizontal/vertical attack segments */
	/* v141：damageFlags=2 (PROJECTILE_DAMAGE_FLAG.HITBODY) —— 手持盾
	 * （铁门/梯子/报纸）不吸收，伤害直接进本体。与 fume 共用穿盾路径，
	 * 但**不带** fume 的 forward 线段范围、Fire 动画准备等副作用。
	 * 6号路灯花 eventAttackList 的 TowerDefenseCharacterEventHurt 用这个值。 */
	int   hit_body;
	int   can_hit_aquatic; /* v371 大海菇：雾气可命中潜水/水下僵尸 */
	int   squid_dot;       /* v371 章鱼忧郁菇：每发挂 2dps DOT 并累积减速 1% */
} PbMelee;

int pb_melee(int type, PbMelee *out);

/* 该植物是否为跳砸型（窝瓜/窝瓜王/冰菇窝瓜/窝瓜坚果/窝瓜忧郁菇…）
 * 判据：ONESHOT + MELEE 且带 SquashComponent（dash）行为 */
int pb_is_smash(int type);

/* 该植物是否真的会发射弹丸。
 *
 * 【为什么需要这个】
 * 数据表的 SHOOT 标签由 fireInterval>0 推断而来，但忧郁菇这类
 * 纯 AOE 植物同样有 fireInterval（= AttackComponent.attackInterval，
 * 只用于控制攻击节奏），projectile 却是 0。
 * 若只按 fireInterval 判断，它们会被送进射击分支发出「空弹」。
 * 正确判据：projectile > 0（有真实弹种）。 */
int pb_is_shooter(int type);

/* ---- 啃食与碰撞判定（v16）----
 *
 * 原作 TargetSystem.cs:398 的真实机制：
 *     (collisionFlags & item.instance.maskFlags) != 0
 *   攻击方（僵尸）的 collisionFlags 与目标（植物）的 maskFlags
 *   位与非零，两者才会发生交互（啃食/碾压）。
 *
 * 实测数值：
 *   普通僵尸     collisionFlags = 1
 *   巨人/冰车   collisionFlags = 41
 *
 *   豌豆射手 mask=9  坚果 mask=9   -> 1&9=1   普通僵尸啃
 *   地刺   mask=8                    -> 1&8=0   普通僵尸直接穿过
 *                                        41&8=8  巨人/冰车碾压（同归于尽）
 *   阳光豆 mask=2                    -> 1&2=0   僵尸从下面走过
 *   土豆雷 mask=25                   -> 1&25=1  （但它是接触爆炸类）
 *
 * 另外 CHARACTER_PHYSIQUE_TYPE 里的 SPIKE(0x10) 用来识别「这是地刺」，
 * 供碾压型僵尸查找（原作 cell.GetSpike() = GetCharacterryPhysiqueType(16)）。
 */

/* 僵尸的碰撞标志（用于位与判定） */
#define TD_ZCOLL_NORMAL   1   /* 普通僵尸 collisionFlags */
#define TD_ZCOLL_CRUSH    41  /* 巨人/冰车 collisionFlags */

/* 该植物是否会被「普通僵尸」（collisionFlags=1）啃食 */
int pb_can_be_eaten(int type);

/* v90：按**攻击者自己的** collisionFlags 判定能否锁定植物。
 * TowerDefenseCharacter.cs:4771 CanCollision(maskFlags) =
 *   (target.maskFlags & attacker.collisionFlags) != 0。
 * 普通僵尸 coll=1 只看得到 mask=9 的地面植物；巨人/冰车 coll=41 含
 * GRIDITEM(8)，所以地刺/地刺王（mask=8）是巨人的合法砸击目标。
 * 旧代码把 coll 写死成 1，导致巨人走过地刺王也不停下、更砸不到它。 */
int pb_can_be_targeted(int type, int attacker_coll);

/* v90：单次砸击伤害上限（TowerDefenseCharacterConfig.smashHurt）。
 *   < 0 : 默认，一锤必杀（SmashHurtApply 的 100000 不封顶）
 *   = 0 : 免砸（AttackComponent.cs:3218 IsSmashImmuneTarget）
 *   > 0 : 每次砸击只扣这么多 HP，扛多次才死（地刺王 50/450 = 9 下） */
float pb_smash_hurt(int type);

/* v90：冰车碾地刺的单次伤害上限（spikeHurt），<0 = 一次碾碎。 */
float pb_spike_hurt(int type);

/* ---- v302 原始钢刺果：受击反冲 / 单次伤害封顶 --------------------------
 * pb_is_impact_thorn    : 被啃、被砸时会反弹伤害给僵尸（雷果子 + 原始钢刺果）
 * pb_impact_hurt_cap    : biteHurt / explosionHurt 一路的单次伤害上限，
 *                         0 = 不封顶；砸击/碾压走上面那两个函数
 * pb_impact_bite_reflect   : 传入这一口的伤害，返回反弹给僵尸的量 */
int   pb_is_impact_thorn(int type);
float pb_impact_hurt_cap(int type);
float pb_impact_bite_reflect(int type, float hurt);
/* v312 水晶蜗牛：被啃一口要冻住啃食者多少秒；0 = 该株没有这条特性。 */
float pb_bite_freeze_sec(int type);

/* 该植物是否是地刺（physiqueTypeFlags & SPIKE(0x10)） */
int pb_is_spike(int type);

/* 该植物是否是「高个阻挡物」（CHARACTER_HEIGHT.TALL）——
 * 撑杆跳/跳跳这类「越植物」僵尸遇到它会撞墙停下（原作 IsTallJumpBlocker）。
 * 判据：植物配置的 height 字段 == TALL（坚果/高坚果/汉堡/海坚果类）。 */
int pb_is_tall(int type);

/* v144：植物高度带（TowerDefenseEnum.CHARACTER_HEIGHT：
 * GROUND=0 / LOW=1 / NORMAL=2 / TALL=3；表外/未知返回 NORMAL=2）。
 * 僵尸直线弹按原作 TowerDefenseProjectile.CanHitCharacter
 *   checkHeight && projectileHeight > target.instance.height -> 打不到
 * 判命中：普通射手 projectileHeight=NORMAL(2)，所以豌豆打不到
 * LOW/GROUND 的矮植物（花盆 / 小喷菇 / 地刺 / 睡莲 / 土豆雷…）。 */
int pb_plant_height(int type);

/* v144：普通射击者（僵尸豌豆射手 / 普通植物射手）的子弹发射高度带。
 * 原作 ProjectileLaunchBand = min(2, 射手高度)，普通射手 = NORMAL(2)。
 * 与 pb_plant_height() 的返回值是同一套 CHARACTER_HEIGHT 数值。 */
#define PB_BULLET_BAND_NORMAL 2

/* ---- 地刺的踩踏伤害（v23）----
 *
 * 【原作机制】
 *   地刺类植物（physiqueTypeFlags & SPIKE）自带一个 AttackComponent，
 *   组件不停检测「自己脚下 73x33 的判定框」，只要框里有僵尸，
 *   每到 attackInterval 就对框内**全部**僵尸结算一次伤害：
 *
 *     TowerDefensePlantSpikeRock.cs:85
 *         attackComponent.AttackAllFlag(attack, 2);
 *     TowerDefensePlantCorntrop.cs:106   AttackAllFlag(attack, 2);
 *     TowerDefensePlantPotSpike.cs:92    AttackAllFlag(attack, 2);
 *
 *   attack = 20，damageFlags = 2（普通弹道伤害：先削头盔/护体甲再打本体，
 *   见 TowerDefenseCharacterInstance.cs:1119）。
 *   attackInterval 取各脚本的 fireInterval：
 *     玉米地刺 PlantCorntrop  1.5s
 *     地刺花盆 PlantPotSpike  1.0s
 *     地刺王   PlantSpikeRock 0.75s
 *   判定框来自 ComponentSet 的 RectangleShape2D size=[73,33]。
 *
 * 【为什么单独一条接口】
 *   这些植物的数据表 flags 是 MELEE_AREA|MELEE_ALL，**没有 TD_AF_MELEE**，
 *   所以 pb_melee() 直接返回 0，旧引擎整株跳过攻击分支 ——
 *   这正是「僵尸直接穿过地刺、一点血都不掉」的根因。
 *   也不宜直接并进 pb_melee()：地刺要求「只打本行 + 只打脚下这一格」，
 *   而 pb_melee() 的 checkLine=0 表示跨行 AOE，语义正好相反。
 *
 * 【与普通僵尸的关系】
 *   地刺 maskFlags=8，普通僵尸 collisionFlags=1 -> 1&8=0，
 *   所以普通僵尸**不会啃**地刺（pb_can_be_eaten 返回 0），
 *   直接从上面走过去，一路被扎。
 */
typedef struct {
	float interval;  /* 攻击间隔（秒） */
	float width;     /* 判定框宽（世界像素，73） */
	float height;    /* 判定框高（世界像素，33） */
	int   damage;    /* 单次伤害（20） */
} PbSpike;

/* 该植物是否为「会扎人的地刺」；返回 0 表示不是（或只是带 SPIKE 位
 * 但自身没有踩踏攻击的植物，例如地刺西瓜投手——它是投手）。
 * 判据：physiqueTypeFlags & SPIKE 且 flags & TD_AF_MELEE_AREA。 */
int pb_spike(int type, PbSpike *out);

/* 地刺每次踩踏攻击该播哪个音。原版不放在 AttackComponentDefinition 里，
 * 而是逐株写在 .cs 的 OnAttack 回调中（详见 plant_behavior.c 的表）。
 * 返回逻辑音名；*variants>1 时调用方用 audio_sfx_play_pick(name, *variants)
 * 播随机变体（ProjectileThrow0/1）。未登记植物返回 "Spike"、variants=1。 */
const char *pb_spike_attack_sfx(int type, int *variants);

/* ---- 地刺踩踏攻击附带的贴地散粒（玉米地刺专属，v114）----------------
 *
 * 原版 TowerDefensePlantCorntrop.cs:87-144 的 Attack() 是「两段式」：
 *   ① attackComponent.AttackAllFlag(20, 2) —— 框内所有僵尸各掉 20 血；
 *   ② AudioPlay("ProjectileThrow") 之后，一次抽签（Randf() < 0.15），
 *      决定本轮 4 颗是 "Butter"(40 伤) 还是 "Kernal"(20 伤)，
 *      再循环 4 次 CreateProjectilePositionByData 生成散粒。
 *
 * 【关键：这不是「发射子弹」】逐条核对过弹丸语义：
 *   TowerDefenseProjectile.cs:801
 *     isShooter = (fireMethodFlags & 1) != 0 && !useGravity && !useFall
 *     → useGravity=true 时为 false，根本不进 ProcessShooter 水平飞行；
 *   BulletField.cs:8798   if (useFall || useGravity) catapultOpen = false；
 *   TowerDefenseProjectile.cs:943  useGravity → PhysiceUpdate() 只走 z 轴，
 *     :959   仅当 ySpeed>=0 且离地 <60 才 SetMonitoring(true)；
 *     :1049  上升期 / 离地 >60 时 CanHitCharacter() 直接 return false。
 *   原版给的速度是 (RandfRange(-20,20), 0)、ySpeedOverride=-200、
 *   gridYOverride=本行，即「在脚下原地小跳、落回本行地面才糊到踩在
 *   地刺上的僵尸」。玩家看到的是爆出玉米粒/黄油块糊住脚边的僵尸，
 *   不是地刺朝前抛射子弹。
 *
 * 移植版没有 z 高度轴与 BulletField 的落地碰撞，按同一语义等价实现：
 * 不进 Bullet 池、不做任何弹道飞行，直接在本次踩踏判定框内按落点结算
 * 4 颗散粒（见 battle_plants.c::spike_scatter_resolve）。
 *
 * 其余地刺（PotSpike / SpikeRock / Caltrop）的 Attack() 只有 ①+音效。 */
typedef struct {
	int   count;          /* 每次攻击的散粒数（原版 4） */
	float butter_chance;  /* 黄油概率（原版 0.15，一次抽签管 4 颗） */
	float normal_dmg;     /* Kernal 伤害 20 */
	float butter_dmg;     /* Butter 伤害 40 */
	float spread_x;       /* 落点 x 相对本格中心的随机范围，±世界单位（原版 30） */
	float hit_radius;     /* 落点命中半径，世界单位（hitBox 15 + 僵尸半身 18） */
} PbSpikeScatter;

/* 该地刺踩踏后是否附带散粒。返回 1 时 out 填参数。 */
int pb_spike_scatter(int type, PbSpikeScatter *out);

/* 一次攻击抽一次签（4 颗同种）。成功时填 proj/dmg/butter，返回 1。
 * proj 只用于校验弹种表里有 Kernal / Butter，不再用于生成飞行弹。 */
int pb_spike_scatter_pick(unsigned *rng_state, const PbSpikeScatter *cfg,
                          int *proj, float *dmg, int *butter);

/* ---- 一次性爆炸（ExplodeComponent）----
 *
 * 原作 ExplodeComponentDefinition：
 *   explodeRange = Vector2(2.5, 2.5)   单位「格」（毁灭菇）
 *                  Vector2(0.5, 0.5)   单位「格」（土豆雷）
 *   伤害来自 TowerDefenseCharacterEventExplodeHurt.num = 1800.0
 *   （翻译表写「1800（灰烬伤害）」即此值）
 *
 * 【explodeMethod 五种形态】ExplodeComponent.cs:484
 *   Range (默认) -> CreateExplode()：以自身为中心的矩形/形状范围
 *   Line         -> 沿 explodeJalaOffset 每行 CreateJalapenoFire()：烧整行
 *   Row          -> 沿 explodeJalaOffset 每行 CreateJalapenoFireColumn()：烧整列
 *   Cross        -> 同时烧整列 + 整行
 *   Slash        -> CreateJalapenoFireSlash()：斜线
 *
 * 【为什么数据表抓不到】
 *   .res 里只有 ExplodePreviewRectangle.size（像素预览框）与 explodeMethod，
 *   真正的范围字段 explodeRange 在大多数辣椒类上是 null。
 *   故按 explodeMethod 在渲染/逻辑层直接生成，参数记在覆盖表。
 */
#define PB_EXP_RANGE 0
#define PB_EXP_LINE  1
#define PB_EXP_ROW   2
#define PB_EXP_CROSS 3
#define PB_EXP_SLASH 4

/* v97：爆炸音的「火焰型」口径。行/列/十字/斜线在原作里都由
 * CreateJalapenoFire* 走 PlayFireExplodeEffects() -> AudioPlay("ExplodeJalapeno")
 * （TowerDefenseCharacter.cs:6395/6454/6516/6600），
 * 矩形/接触型才用植物自己的 explodeAudio。 */
static inline int pb_explode_is_fire(int method) {
	return method == PB_EXP_LINE || method == PB_EXP_ROW ||
	       method == PB_EXP_CROSS || method == PB_EXP_SLASH;
}

/* v97：拿 saveName 而不必自己判空（非法 type 返回空串）。 */
static inline const char *pb_save_name(int type) {
	const TowerDefensePlantRow *r = pb_row_of(type);
	return r ? r->saveName : "";
}
/* v37：爆发弹幕（豌豆炸弹）。
 * 触发判定与 RANGE 相同（rangeX/rangeY 圈里有僵尸），
 * 但触发后**不结算范围伤害**，而是从爆心喷出
 * 10 波 x 36 方向（10 度间隔全向）的真豌豆弹幕：
 * 每发伤害 = hurt 字段（Pea 默认 20），速度 200~800 随机，
 * 走 Bullet.angle 任意角弹道逐发结算。 */
#define PB_EXP_BURST 5

/* v308：爆炸冰冻（寒冰炸弹 PlantIceBomb）。
 * 原作 TowerDefensePlantIceBomb.cs 的 ExplodeComponent.OnExplode 只调
 *   TowerDefenseCharacter.CreateColdEffect(camp, gridPos)
 * —— 没有任何范围伤害；CreateColdEffect()（TowerDefenseCharacter.cs:6629）
 * 做的是 EmitColdEffectEmit + CreateColdVisualEffect + CreateSnowEventList
 * （EventForzen 3.0s / EventHurt 20.0）逐个套到该 camp 的**全部**目标上，
 * gridPos 只喂给视觉特效。结算见 battle_plants.c::cold_effect_all()。
 *
 * 数据表这株 flags=0x0010000 只有 ONESHOT、没有 EXPLODE，覆盖表原先也没有
 * 条目 -> pb_explode() 恒返回 0 -> 种下不进入引信 -> 只是一株 300 血摆件，
 * 只有被啃死时靠 PB_DEATH_COLD 亡语冻一次。这条 method 把它接回
 * 「引信到点 -> 全场冰冻」；rangeX/rangeY/hurt 一律不参与结算。 */
#define PB_EXP_COLD 6

/* 行/列偏移最多记录 5 条（原版最多 -2..+2），bit 编码：
 *   bit(i) -> 偏移 (i - PB_JALA_BIAS)，PB_JALA_BIAS = 2
 * 例：offset=[-1,0,1] -> mask = bit1|bit2|bit3 = 0x0E */
#define PB_JALA_BIAS 2
#define PB_JALA_MAX  5

typedef struct {
	float rangeX;   /* 爆炸半径 X（格） */
	float rangeY;   /* 爆炸半径 Y（格） */
	float hurt;     /* 爆炸伤害 */
	int   method;   /* PB_EXP_* */
	int   jalaMask; /* 行/列偏移位掩码（见 PB_JALA_BIAS） */
} PbExplode;

/* 取爆炸参数；返回 0 表示该植物不是爆炸类 */
int pb_explode(int type, PbExplode *out);

/* 该植物是否是「被吃掉才炸」的亡语爆炸型（EXPLODE 但非 ONESHOT）。
 * 例：高冰果 PlantIceTallnut、雷果子 PlantSpikeShroom。 */
int pb_death_explode(int type, PbExplode *out);

/* 灰烬型自爆引信（秒）；返回 0 表示这株不是「种下后自行倒计时引爆」的类型。
 *
 * 原作 ExplodeComponent 没有「圈里有僵尸才炸」这种条件：
 *   IdleProcessing() 一旦可运行就 SendStateEvent(explode)，
 *   ExplodeEntered() 播 explodeAnimeClips(loop=false)，
 *   动画播完 CompleteExplode() 才结算伤害。
 * 因此引信 = Explode 剪辑时长，逐株不同，数据见
 * plant_behavior_overrides.h 的 TD_EXPLODE_FUSE[]。
 *
 * 返回 0 的两种情况：
 *   1) 根本不是爆炸植物；
 *   2) 土豆雷家族——它们是「上膛后接触引爆」，由 pb_is_potato_mine() 管。 */
float pb_explode_fuse(int type);

/* ---- 土豆雷型（武装式地雷 / PotatoComponent，v25）----
 *
 * 【原作机制】PotatoComponent.cs
 *   种下后进入 Ready 状态，倒计时 readyTime 秒（.scn 里三株全是 15.0）；
 *   计时结束 -> ReadyRise() -> Rise 动画 -> ToCharge -> isCharge = true。
 *
 *   关键在 ProtectsFromBites（PotatoComponent.cs:97）：
 *       if (Alive && Active && componentStateUse && rise) return isCharge;
 *       return false;
 *   而 AttackComponent.IsBiteImmune()（AttackComponent.cs:3180）在挑啃食目标时
 *   会跳过所有 ProtectsFromBites 的植物。也就是说：
 *
 *     t <  readyTime : 没上膛 —— 普通植物，僵尸会停下来啃（300 血 / 100 dps，3 秒啃光）
 *     t >= readyTime : 已上膛 —— **僵尸啃不动**，只能继续往前走，
 *                      一进接触框就 ChargeProcessing -> CanAttackOnContact -> Explode
 *
 * 【为什么移植版会「被啃到死也不炸」】
 *   旧实现没有上膛状态，土豆雷从种下第一帧起就既「可被啃」又「等待爆炸」；
 *   而僵尸的啃食触发距离（格中心 +50px）比爆炸判定框（±40px）大，
 *   于是僵尸永远停在 50px 处啃，一辈子走不进 40px 的爆炸框 ——
 *   这就是用户反馈的「僵尸在走近爆炸范围前就开始啃」。
 *
 * 【判据】数据标签 MINE + EXPLODE + ONESHOT 且爆炸方式为 Range。
 *   PlantSunMine     阳光土豆雷  flags=0x0C38090  ✔
 *   PlantIceSunMine  寒光土豆雷  flags=0x0C38092  ✔
 *   PlantMagnetMine  磁力土豆雷  flags=0x0C38090  ✔
 * 排除：
 *   忧郁菇家族（黄油/窝瓜/投手/章鱼忧郁菇）虽带 MINE 位，但没有 EXPLODE，
 *   它们靠 AttackComponent 打 3x3 近战，不是地雷；
 *   墓碑埋雷者 PlantGraveMine 只有 ONESHOT 没有 MINE（它是清墓碑的）。 */
int pb_is_potato_mine(int type);
/* v303：全息系列六株（PlantCardless + 五株 *QX）。
 * 普通僵尸啃满 HOLO_BITE_LIMIT 口就触发一次「嫌弃」演出（复用大蒜那套
 * 绿脸三段状态机，但不换行），之后这一格对它失效、继续往前走。
 * 被砸 / 被碾 / 被偷不触发 —— 那三条路径根本不经过啃食分支。 */
int pb_is_hologram(int type);

/* 上膛时间（秒）。原作 PotatoComponent.readyTime，三株变体均为 15.0。
 * 非土豆雷返回 0。 */
float pb_mine_arm_time(int type);

/* 该植物能否向后射（裂荚类）。
 *
 * 原作依据：FireDefinition.firePosMarkerPaths 含两个发射点，
 * 第二个位于 HeadLeft（僵尸在身后时朝后打）。
 * 实测 3 株：PlantSplitPea / PlantFireSnowPea / PlantFireSnowPeaG。 */
int pb_can_shoot_back(int type);

/* 该植物是否是磁力系（原作 MagnetComponent，吸铁器/吸金币） */
int pb_is_magnet(int type);

/* 该植物是否是清墓碑型（原作 GravebusterComponent） */
int pb_is_gravebuster(int type);

/* 该植物是否是三叶草（BloverComponent）：
 * 种下即吹，吹完自身消失。空中单位直接吹飞出屏，地面单位按格数后退。 */
int pb_is_blower(int type);

/* 三叶草的击退参数（原作 BloverComponent 字段）。
 *
 * 【单位】length 是**格**，time 是**秒**。
 *   原作 BlowBackComponent.BlowBack(num, time)：
 *     num3 = gridSize.X * num（格宽 × 格数）
 *     blowBackNum = num3 / time      每秒位移，叠加到僵尸移动上
 *   所以 length=1.0 / time=0.5 是「0.5 秒内匀速推完 1 格」，
 *   而 length=0.5 / time=2.0 是「2 秒才推半格」——两者观感完全不同。
 *
 * 【来源】各株 .res 的 BloverComponentDefinition：
 *   PlantBlover           blowLength=0    (2.0s) 只吹空中，不推地面
 *   PlantCactusBlover     默认 0.5        (2.0s) 不推巨人
 *   PlantSnowBlover       1.0 / 0.5s  checkPhysiqueHuge=true 可推巨人
 *   PlantCoffeeBlover     1.0 / 0.5s  checkPhysiqueHuge=true
 *   PlantHypnoBlover      0             不推
 *   PlantFeverBlover      0 / 15s       不推
 *   PlantThreeCactusBlover 0.2 / 0.5s  checkLine=true 只吹本行，空中 0.3 不吹出
 *
 * 【刺雨（v35）】BloverComponent 除了吹风还带一套弹幕参数：
 *   projectileRowNum（波数）/ projectileBatchInterval（波间隔）/
 *   projectileHeightOffsetRange / projectileSpeedRange / projectileLeftSpawnX。
 *   projectileDataList 非空时 Execute 会并行 SpawnProjectileWaves：
 *   每波对**每一行**从屏幕左缘（flip 时右缘）外发一枚直线弹。
 *   实测 8 个组件定义里只有 CactusBloverComponentDefinition 覆盖了
 *   projectileDataList = [Spike（penetrateNum=-1, override=true）]，
 *   其余变体是空表（waveCount=0 只吹风）——刺雨是仙人三叶草专属。
 */
typedef struct {
	float length;       /* 普通地面单位的击退距离（格） */
	float hugeLength;   /* 巨人类（巨人/冰车）的距离（格） */
	float airLength;    /* 空中单位不吹出时的距离（格） */
	float time;         /* 推开耗时（秒）；<=0 表示瞬间位移 */
	int   hugeAllowed;  /* 1 = checkPhysiqueHuge，能推巨人 */
	int   airOut;       /* 1 = blowAirCharacterOut，空中单位直接吹出画面 */
	int   checkLine;    /* 1 = 只对同一行的僵尸生效 */
	int   rain;         /* 1 = projectileDataList 非空，吹风同时放刺雨 */
} PbBlover;

int pb_blover(int type, PbBlover *out);

/* 该植物是否是加农炮（CannonComponent）：
 * 装填完成后由玩家手动选点发射（原作 mode="Marker"），不再自动索敌。 */
int pb_is_cannon(int type);

/* ---- v164：手动炮按株区分的落点参数 ----------------------------------
 *
 * 原作 7 门炮各有一个 Registry/Projectile/Config/CannonCob/<名字>.tres，
 * 弹种、伤害、落点范围、落点附加效果逐株不同；此前移植版把它们压成
 * 「同一颗 CabbageCob + 一律 3x3 的 1800」，用户 2026-11-09 报「玉米大炮
 * 就有问题」。数据来源逐条写在 plant_behavior.c 的 CannonSpecs[] 上。
 *
 * land 是落点伤害结算完之后要做的额外动作（原作的 hitEffect 场景脚本）：
 *   0 无              经典玉米炮，只有 3x3 的 1800
 *   1 豌豆炸弹        PeaCobCannonExplode：10 波 x 36 向 Pea
 *   2 全场冰冻        CreateColdEffect(camp, gridPos)
 *   3 留弹坑          DoomCobCannonExplode：ExplodeDoomShroom + CraterDayGround
 *   4 掉 50 阳光      PotatoCobCannonExplode：SunCreate(50)
 *   5 空地种南瓜      PumpkinCannonExplode：落点无僵尸时 PlantPumpkin
 *   6 种魅惑僵尸      GarCobCannonExplode：原作种 VaseZombie（罐内随机巨人）；
 *                     本移植按用户 2026-12-04 定案改为落点直接生成魅惑
 *                     橄榄球僵尸，不做罐子
 */
enum {
	PB_LAND_NONE = 0,
	PB_LAND_PEA_BOMB,
	PB_LAND_FREEZE_ALL,
	PB_LAND_CRATER,
	PB_LAND_SUN50,
	PB_LAND_PUMPKIN,
	PB_LAND_HYPNO_ZOMBIE
};

typedef struct {
	const char *shell;   /* 专属炮弹名（TD_PROJECTILES 里按名查下标） */
	float reload;        /* restTime 秒（TowerDefensePlant<X>.cs 的 _restTime） */
	float dmg;           /* 落点伤害（ExplodeHurt.num 默认 1800；花瓶炮 3000） */
	int   aoe;           /* 落点格半径：1 => 3x3，2 => 5x5，0 => 单格 */
	int   land;          /* PB_LAND_* */
} PbCannonSpec;

/* 取该炮的落点参数。不是炮、或表里没登记 -> 返回 0。 */
int pb_cannon_spec(int type, PbCannonSpec *out);

/* 加农炮装填时长（秒）：经典玉米炮 35s，其余 6 门 30s。
 * 手动开火的「就绪」判定、装填进度条、发射后的清零都用这一个口径。 */
float pb_cannon_reload(int type);
/* v163：种下那一刻的装填进度初值。
 * 原作 CannonComponent.InitializeRuntime() -> StartRestTimer(firstRestTime)，
 * firstRestTime 默认 3.0s（NormalZombieCobCannon 覆写成 15s，植物炮都是默认值），
 * 也就是「种下 3 秒就能打第一发」，之后才按 restTime 走。
 * 移植版的 act_timer 是从 0 往上加到 restTime，所以初值 = restTime - 3s。 */
float pb_cannon_initial_charge(int type);

/* 该植物是否是吞食型（ChomperComponent）：
 * 一口吞掉前方一只僵尸，然后咀嚼 chewTime 秒。 */
int pb_is_chomper(int type);

/* 一次性全场冰冻（冰菇王 / 寒光菇 / 雪花寒冰菇）
 * 原作 CreateColdEffect:6629 -> CreateSnowEventList:6402
 *   全场僵尸 冰冻 3.0 秒 + 20 点伤害，然后植物 Destroy。 */
int pb_is_freezer(int type);

/* v175：该植物是否会引起「弱冰冻」（海冰菇 / 寒冰三叶草 / 海洋星 /
 * 寒冰仙人掌 / 冰冻坚果 / 寒冰磁力菇 / 6号路灯花）。详见 plant_behavior.c。 */
int pb_causes_weak_freeze(int type);

/* 雪花寒冰菇：冰冻之前先播 25 波落雪弹（每波 50 伤害） */
int pb_is_snowrain(int type);

/* 寒光菇：全场冰冻时每只被冻住的僵尸各掉 15 阳光；其它冰冻系返回 0。
 * 数据来自场景 eventList（SunCreate num=15 / mustForzen / byCamp），
 * 见 plant_behavior.c 里 pb_freeze_sun() 的注释。 */
int pb_freeze_sun(int type);

/* 冰菇王：冰冻的同时把其它卡片冷却清零（原作 coldDownTimer = 0） */
int pb_is_card_reset(int type);

/* ---- 深寒 / 冷冻体系免疫（用户 2026-11-11）--------------------------
 * 位掩码：STATE = 免冻结/强冷冻/弱冷冻状态；DAMAGE = 免友军伤害。
 * 口径按植物中文名匹配（td_plant.h 的 cnName）：
 *   · 状态免疫：「火」「辣椒」「川菜」「冰」「路灯」「狂热星」「向日葵女王」
 *     —— 火炬树桩 / 火炬坚果 / 火爆辣椒 / 火焰南瓜壳 / 冰炬高坚果 /
 *        冰火裂荚射手 / 川菜投手 / 6号路灯花 / 带冰字的植物 等。
 *   · 伤害免疫：只认「冰」字。「带火、辣椒、川菜的，不免疫伤害；
 *     带冰的免疫伤害」（用户原话）—— 所以火炬树桩免减速但照吃 40/60 点，
 *     寒冰射手之类带冰的连状态带伤害全免。
 * 用 cnName 而不是 saveName：用户给的是中文名前缀/后缀通配
 * （「辣椒xxx」「xxx辣椒」「火焰xx」「冰炬xx」「寒冰xx」「火爆xx」），
 * 中文子串恰好能把全族一网打尽，也避免逐个枚举 350+ 株。 */
#define PB_DEEPCOLD_IMMUNE_STATE   0x1
#define PB_DEEPCOLD_IMMUNE_DAMAGE  0x2
int pb_deep_cold_immune(int type);
/* 注（v296）：川菜投手 `PlantJalapult` 与辣椒大炮菇 `PlantPowShroom` 另外
 * 按**保存名**显式列进状态免疫名单（「喷火炮台不吃弱冰冻」），中文名口径
 * 之外再加一层，改中文名不会把免疫弄丢。伤害免疫仍只认「冰」字。 */

/* v285：冰冻免疫（目前只有骄阳仙人掌）。只免状态（freeze / cold_t /
 * cold_weak_t），不免伤害。所有给植物挂冷冻状态的入口都要先问它。 */
int pb_freeze_immune(int type);

/* 被啃时反制（魅惑大蒜 / 红眼菇）：
 * AttackDeal("Eat") 里不扣血，改为把啃食者魅惑（掉头）。 */
int pb_is_hypno(int type);

/* 红眼菇：魅惑后把啃食者替换成红眼巨人 */
int pb_is_garg_spawn(int type);

/* 魅惑菇系「用完即毁」：被啃时魅惑一只、然后自己消失（一次性）。
 * 魅惑大蒜不在此列 —— 它留着继续魅惑，只有被砸/被吞才死。
 * 供 battle_zombies.c 的 AttackDeal("Eat") 分支决定是否清掉该格植物。 */
int pb_hypno_oneshot(int type);

/* ---- v72：三处「官方图鉴写了、引擎里没有」的附带效果 ----
 * 共同点：都在已有执行路径上补一个附加动作，不需要新实体，
 * 所以用一次性判定（strcmp 字面量）而不是再占 PBOV 位。 */

/* 魅惑毁灭菇：爆炸结算完后，范围内**存活**的僵尸全部倒戈。
 * 官方 describe：「魅惑毁灭菇可以魅惑范围内的所有僵尸」。
 * 注意顺序：先伤害后魅惑 —— 1800 伤本来就打死绝大多数，
 * 会倒戈的只有扛住那一发的（巨人 / 车 / 高血量精英），
 * 与原作「同一发爆炸里既掉血又被魅惑」的观感一致。 */
int pb_explode_hypno(int type);

/* 冰菇窝瓜：跳砸结算后冻结全场。
 * 官方 describe：「压扁第一个接近它的僵尸，并**冻结全场**」；
 * 原脚本出处 TowerDefensePlantIceSquash.cs:IdleProcessing。 */
int pb_is_ice_squash(int type);

/* 寒冰加农炮：v164 起不再用独立判定 —— 它的落点是「3x3 的 1800 +
 * 全场冰冻」，由 s_cannon_specs 的 PB_LAND_FREEZE_ALL 表达，
 * 结算是 battle_plants_cold_all()。原 describe「发射冰冻玉米棒」。 */

/* 魔法石坚果：受伤时给全场植物上「攻速 x3 / 5 秒」的增益 */
int pb_is_haste(int type);

/* ---- v301 第 10 章「魔法系」识别（实现见 plant_behavior.c 末尾）----
 * 这批植物的机制全在各株 C# 里，数据表只能给出血量/弹种，所以按
 * saveName 精确识别，玩法在 battle_plants.c 的组件层实现。 */
int pb_is_elf(int type);            /* 精灵小喷菇 / 精灵胆小菇（临时召唤物） */
int pb_is_elf_scaredy(int type);    /* 其中只有精灵胆小菇「受惊即散」 */
int pb_is_guard_nut(int type);      /* 坚果护卫（盾牌 + 长枪近战） */
int pb_is_wizard(int type);         /* 巫师南瓜（20s 三连变形魔法） */
int pb_is_magic_root(int type);     /* 魔法树根（被升级植物覆盖时给它 ×2 攻速） */
int pb_is_lily_magic(int type);     /* 魔法睡莲（同格魔法植物才启动） */
/* 魔法体质：数据行 physiqueTypeFlags & 0x1000（原作 IsMagicPhysique） */
int pb_is_magic_physique(int type);

/* ---- v307 魔法海蘑菇 / 荧光魅惑菇 ---- */
int pb_is_sea_magic(int type);      /* 魔法海蘑菇（10s 封印泡泡 MagicBubbleSeal） */
int pb_is_hypno_light(int type);    /* 荧光魅惑菇（种植共鸣闪光，每株 3 发上限） */

/* v310 宝藏树桩（PlantRichwood）：吞下经过的直射弹，每 6 枚发一枚宝箱弹。
 * 数据表 fireInterval=0 / projectile=0，机制全在组件层，见 battle_richwood.c。 */
int pb_is_richwood(int type);

/* QQ弹弹大喷菇：把踩上来的僵尸弹飞 2 格（SpringFumeShroom.Hit） */
int pb_is_spring(int type);

/* 火焰南瓜壳：每 1.5 秒烧自己格内僵尸 40（PeriodicAreaEventComponent） */
int pb_is_firepatch(int type);

/* 冰焰南瓜壳：同一套区域火焰，额外附带冰系减速 */
int pb_is_fireice(int type);

/* 豌豆大炮：加农炮变体，装填 30s、单体 1800 不溅射 */
int pb_is_pea_cannon(int type);

/* ---- v38 组件型植物 ----
 * 豌豆许愿池：无条件 36 向全圆弹幕（不需要索敌目标） */
int pb_is_radial(int type);

/* 狂野机枪射手：checkAllLine 全屏索敌 + 5 连发扇形 */
int pb_is_fan(int type);

/* 备用物资：死亡掉一张免费种子卡（无伤害，SpawnPacket aliveTime=15） */
int pb_is_packet_drop(int type);

/* v87：Z 系列植物每 25s 召唤一只被魅惑的对应僵尸。
 * 映射见 plant_behavior.c 的 ALLY_SPAWN_DEFS（逐条对照反编译 C#）。
 * 只有 PlantWallnutZ 死亡时额外出友方巨人（DestroySet）。 */
int pb_is_ally_spawn(int type);
const char *pb_ally_zombie_name(int type);
float pb_ally_rise_time(int type);
/* v311：召唤间隔（秒）。默认 25，僵尸猫尾草 20。 */
float pb_ally_spawn_interval(int type);
int pb_ally_death_gargantuar(int type);

/* v74 弹反：火炬/杨桃/坚果保护伞。BlockComponent 反弹同阵营直线弹。 */
int pb_is_rebounder(int type);

/* v74 大蒜系驱赶：被啃时把僵尸赶到相邻行（GarlicComponent.Garlic）。 */
int pb_is_garlic_repeller(int type);

/* 追踪类（弹道 TRACK）：索敌范围是全屏，不受行限制 */
int pb_is_track(int type);

/* 忧郁菇家族：一次攻击 = 4 连爆，每爆 20 伤害、1.5 格半径
 * （TowerDefenseProjectileEffectGroom：num=4 / Timer 0.2s / CreateExplode 1.5） */
int pb_is_splat(int type);

/* 同时发射几路（= fireProjectileList 里覆盖了几种 offsetLine，不是 shotCount）
 * 三线射手 = 3；海星/狂热星 = 5；双发/裂荚/香蒲 = 1（同行多发）。 */
int pb_shot_lane_count(int type);

/* 每路同时发几颗（同一 offsetLine 上的弹丸数）
 * 双发/香蒲 = 2；三线 = 1；裂荚 = 1（另一颗是朝后的） */
int pb_shot_per_lane(int type);

/* ---- 汉堡射手（v24）----
 *
 * 原作 TowerDefensePlantHamburger.cs + FireComponentProjectileWeight：
 *   动画 Hamburger.res 的 Fire clip（帧 25..63）里，events[31..38]
 *   连续 8 帧都挂 {"Command":"fire"}，每个 fire 帧发一颗弹丸。
 *   所以一次开火 = **8 连发**，跨度约 0.33 秒（24fps 实播）。
 *   每颗弹丸现抽：97% 从 10 种里等概率挑一种，3% 黄油。
 */
int pb_is_hamburger(int type);

/* 汉堡射手的连发数（原作 = 动画里连续的 fire 事件个数 = 8） */
int pb_hamburger_burst(int type);

/* 抽一颗随机弹丸。
 *   *dmg    -> 该弹丸的伤害（未显式配置的取 TowerDefenseProjectileConfig.baseDamage=20）
 *   *butter -> 1 表示这颗是黄油弹（命中定身）
 * 返回 TD_PROJECTILES 的下标（>0），失败返回 0。 */
int pb_hamburger_pick(unsigned *rng_state, int *dmg, int *butter);

/* ================= v152 热狗射手（Gold/HotDog）=================
 * 汉堡射手的双向金卡版。权威资源（0.30.0.Csharp.pck 内）：
 *   .godot/exported/gameplay/Asset/Anime/Character/Plant/Gold/HotDog/Scene/
 *     TowerDefensePlantHotDogFireComponentDefinition.res
 *   .godot/exported/adobe_animate/Asset/Anime/Character/Plant/Gold/HotDog/HotDog.res
 *   .godot/exported/gameplay/Asset/Anime/Character/Plant/Gold/HotDog/
 *     Config/TowerDefensePlantHotDog.res   (extendGrid=[[1,0]])
 *
 * 以下为 v152 原资源记录，不代表现行玩法；用户已指定现行为每 3 秒
 * 两侧各发 6 枚，顺序为黄油、豌豆、豌豆、黄油、豌豆、豌豆。
 * 原始数据与汉堡射手共用「一次开火 8 连发 + 3% 黄油」的骨架，差异有四处：
 *   1) checkRayResources 有 forward(->+2000) 与 backward(->-2000) 两条，
 *      前后**各自独立**索敌（不是「前方没怪才回头」）；
 *   2) fireProjectileList 有 2 个发射头：头0 前向（speed +300）、
 *      头1 后向（firePosId=1, speed=-300, projectileFlip=true）；
 *   3) 加权树小得多：外层 FireComponentProjectileWeight 0.97 / 0.03，
 *      内层 averageWeight=true 把 0.97 三等分给 Pea/FirePea/Cabbage，
 *      0.03 是 Butter（baseDamage=40, damageFlags=2, 命中定身 8s）；
 *   4) 伤害：Pea 未写 baseDamage -> 默认 20，其余三种显式 40。
 *      fireInterval=2.0；HotDog.res 动画里同样是 8 个 "fire" 事件 -> 8 连发。
 *
 * TowerDefensePlantHotDog.cs 的 _Ready()/OnCustomSwitched() 只把弹丸的
 * skinName 改成 Pow / Cask（Custom0 装扮）或 Default（普通），是纯贴图
 * 换肤，不动 projectileName / 伤害 / 权重；移植版无 Custom 系统，忽略皮肤。
 */
int pb_is_hotdog(int type);
int pb_hotdog_burst(int type);
int pb_hotdog_pick(unsigned *rng_state, int *dmg, int *butter);

/* 投手族每发弹丸混合抽取（v31，权重来自各植物 ComponentSet 的
 * projectileWeight 树：玉米投手族 25% 黄油、香蒲族 10% 黄油）。
 * slot = 本轮第几发（0 起，对应 fireProjectileList 发射头）。
 * 返回 1 = proj/dmg/butter 已填好；返回 0 = 按植物表默认弹打。 */
int pb_shot_mix(unsigned *rng_state, int type, int slot, int *proj, float *dmg, int *butter);

/* v117：某些发射头不参与加权抽签（大蒜三线射手的中行恒定 GarlicP）。
 * lane_off = 目标行 - 射手本行；返回 1 = 跳回植物表默认弹。 */
int pb_shot_mix_skip_lane(int type, int lane_off);

/* v313 财神金盏花：环形金币弹幕的弹种抽签（CoinSilver/Gold/Diamond）。 */
int pb_marigold_pick(unsigned *rng_state, int *proj, float *dmg);
int pb_is_marigold_ring(int type);

/* v341 海盗三线射手：本行前方有宝箱也算索敌目标（对宝箱特攻的入口）。 */
int pb_is_chest_buster(int type);

/* 黄油忧郁菇：Groom 爆炸附带黄油定身（TowerDefenseProjectileEffectGroomButter） */
int pb_is_butter_gloom(int type);

/* 阳光炸弹：爆炸**炸死**的僵尸每只掉 25 阳光（SunCreate dieCreate 语义） */
int pb_explode_sun(int type);

/* 阳光土豆雷族：引爆瞬间在本格上抛阳光（SunMine.cs:50 语义）。
 * 颗数 / 面值按植物区分（v192）：阳光土豆雷 3x25=75，寒光土豆雷 2x50=100。 */
int pb_explode_mine_sun(int type);

/* 射击间隔随机偏移（FireComponentDefinition.fireIntervalOffset，默认 0.1）。
 * 开火后把 fire_timer 预置为 rndf(offset, 2*offset)，使下一轮间隔
 * = fireInterval - [offset, 2*offset]，对齐原作「提前开火」抖动。 */
float pb_fire_interval_offset(int type);

/* ---- 并列弹幕（projectileDataList / fireProjectileList 多弹并列）----
 *
 * 原作 FireComponent 一次开火 = fireProjectileList 里 N 条
 * FireComponentFireProjectileConfig 并列发射，每条带自己的
 * dir（方向角）/ speed / offsetLine，共享 projectileData（弹种/伤害/碰撞）。
 * 移植版把「一次生成多颗任意角弹丸」统一成一个通用发射器，
 * 三处弹幕（刺雨 / 豌豆炸弹 / 狂野机枪扇形）都收敛到这里，
 * 由数据描述，不再每个植物写一份弹丸生成循环。
 *
 * dirs == NULL -> 全圆均分 count 向（360*i/count 度，count=36 即 i*10 度）；
 *                 否则按 dirs[0..count) 指定角度。
 * speed < 0 -> 每颗在 [200,800] 世界单位随机（原作 RandfRange）。
 */
typedef struct {
	int   proj;        /* TD_PROJECTILES 下标 */
	float dmg;         /* 每发伤害 */
	int   air_hit;     /* 能否命中空中单位 */
	int   pierce;      /* 1 = 穿透（刺雨） */
	float spawn_dy;    /* 出膛 y 偏移（世界单位，正=向上） */
	float hit_radius;  /* 命中半径（世界单位） */
	float life;        /* 弹丸存活秒数 */
	int   count;       /* 方向数（dirs==NULL 时=全圆均分方向数，<=0 兜底 36） */
	const float *dirs; /* 方向角数组（度），NULL = 全圆均分 count 向 */
	float speed;       /* 速度（世界单位/s），<0 = 每颗 200~800 随机 */
	int   weak;        /* v175：1 = 这些弹命中后给僵尸挂「弱冰冻」而非普通冰减速 */
} PbVolley;

/* 取植物的并列弹幕参数；返回 0 = 该植物非并列弹幕型。 */
int pb_volley(int type, PbVolley *out);

/* 向日葵女王环形弹幕判定（实现见 plant_behavior.c，发射见 battle_plants.c
 * queen_ring_update）。原版 IdleProcessing 每 3s 沿 60 度等分发
 * fireNum=6 颗追踪 FirePea（cs:245-258）。PBOV 位已用满，按 saveName 判定。 */
int pb_is_queen_ring(int type);

/* ---- 成长（GrowUpComponent）----
 * 数据见 plant_behavior_overrides.h 的 TD_PLANT_GROW。
 * 返回 0 = 这株不成长（绝大多数植物）。 */
typedef struct {
	float grow_time;   /* 秒 */
	int   sun_after;   /* -1 = 不变 */
	float dmg_after;   /* <=0 = 不变 */
	float hp_add;      /* 0 = 不加 */
	float scale_after; /* 成长后transformPoint缩放；1.0 = 不变
	                    * 原作 GrowUpComponentDefinition.growUpSize：
	                    * default=1.25 / large=1.5 / imp=1.25。
	                    * 这是「长大」唯一看得见的表现 —— 阳光豆的产量
	                    * 成长前后都是 25，玩家只能靠体型判断它长大了。 */
} PbGrow;

int pb_grow(int type, PbGrow *out);

/* ---- 保龄球滚动（BowlingComponent）----
 * 原作依据：PVZ_Hybrid/pvz_src_decompiled/pvz_src/BowlingComponent.cs
 *   rollXVelocityMin/Max = 200/250（向右滚）
 *   rollYVelocity = 250（命中后上下弹跳）
 *   topBoundaryOffset=50 / bottomBoundaryOffset=20（上下反弹边界）
 *   offscreenDestroyMargin=300（撞出屏幕销毁）
 *   maxHitNum：命中 N 次后自毁（-1 = 不限）
 *   hitEvent = TowerDefenseCharacterEventBowlingHurt（num=1800，护盾/头盔 ×2/9）
 *
 * 15 株保龄球植物的差异化「命中钩子」（OnBowling）见下表 on_hit 字段：
 *   PB_BOWL_HURT      标准撞击（1800）
 *   PB_BOWL_JALA      命中即辣椒爆炸（CreateJalapenoFire 1800）+ 自毁
 *   PB_BOWL_CRATER    命中即砸坑（CraterCreate）+ 自毁
 *   PB_BOWL_SQUASH    命中即转砸击（SquashComponent.Execute）+ 停滚
 *   PB_BOWL_GARG      命中即生成友方巨人（ZombieGargantuar）+ 自毁
 *   PB_BOWL_EXPLODE   命中即爆炸（ExplodeComponent）+ 自毁
 *   PB_BOWL_IMITATE   命中即停下 → 播 Open → 变随机植物（模仿者）
 *   PB_BOWL_CRUSH     碾压：沿同一行连续秒杀（巨型坚果）
 * 特殊伤害：磁坚果 = 1800 + breakDownArmor.hitPoints × 4.5。 */

/* 命中钩子类型（on_hit 字段取值，供 battle_plants.c 分派）。 */
#define PB_BOWL_HURT     0
#define PB_BOWL_JALA     1
#define PB_BOWL_CRATER   2
#define PB_BOWL_SQUASH   3
#define PB_BOWL_GARG     4
#define PB_BOWL_EXPLODE  5
#define PB_BOWL_IMITATE  6
/* v278（维护者 2026-11-14）：「坚果保龄球里那个超大型的保龄球，撞到僵尸之后
 * 会消失，但实际应该一直碾过去、不消失。」
 * 那颗球的真身是 PlantWallnutSquashBowling —— v212 起它按原版巨型坚果渲染
 * （battle_render.c 里 "PlantWallnut" × 2.0），所以外观是坚果不是窝瓜。
 * 原作杂交版 TowerDefensePlantBowlingWallnutSquash.Bowling() 确实是
 * 「MoveClear + SetAlive(false) + SquashComponent.Execute」即命中即毁，
 * 但那和「巨型坚果碾过去」的手感冲突，按维护者裁定改为碾压型：
 * 照常结算 damage，球继续滚，一行只结算一次（hitLineSave 去重不变）。
 * PB_BOWL_SQUASH 分支保留不删，留给以后真要做「命中即停」的球。 */
#define PB_BOWL_CRUSH    7

typedef struct {
	int   on_hit;       /* 命中钩子类型（PB_BOWL_*） */
	float damage;       /* 命中伤害（默认 1800） */
	int   max_hits;     /* 命中上限后自毁；-1 = 不限 */
	float vx_min;       /* 横向初速下限 */
	float vx_max;       /* 横向初速上限 */
	float vy;           /* 纵向弹跳速度 */
	float magnet_scale; /* 磁坚果：额外伤害 = 护甲血量 × 此系数（0 = 无） */
} PbBowling;

/* 该植物是否为保龄球型（滚动碰撞，非固定网格）。 */
int pb_is_bowling(int type);

/* 取保龄球参数；返回 0 = 非保龄球。 */
int pb_bowling(int type, PbBowling *out);

/* ================= v125 亡语事件（DestroySet 一族）=================
 *
 * 原作里「植物死的时候要做什么」分三类存放：
 *   · .res 组件（ExplodeComponent / GrowUpComponent…）—— 已由生成的表覆盖；
 *   · C# 组件的 DestroySet() 重写 —— 只在反编译源码里，**不进 .res**；
 *   · ExplodeComponent 的 OnExplode 回调（CommitDeathExplosion 在死亡时调）。
 *
 * 第二、三类共 21 株，全部登记在 plant_behavior.c 的 DEATH_EVENTS[]，
 * 由 battle/battle_plants.c 的 plant_death_spawn() 唯一消费。加新植物只加一行表。
 *
 * 注意「跑不跑」由死法决定，不由本表决定：
 *   被啃 / 被砸 / 被碾 / 被子弹打死 -> 跑（cause_runs_deathrattle）
 *   铲除 / 覆盖 / 变形 / 自爆引信走完 / 作用期结束 -> 不跑
 * 这正是原作 DestroyAsync(freeInstance) 的语义。
 * ---------------------------------------------------------------- */
#define PB_DEATH_NONE          0
#define PB_DEATH_SUN           1  /* amount = 阳光数；负数 = 基础值，成长后翻倍 */
#define PB_DEATH_COLD          2  /* CreateColdEffect：全场冰冻 3s + 20 伤害 */
#define PB_DEATH_HYPNO_CELL    3  /* 同格僵尸倒戈（Hypnoses） */
#define PB_DEATH_HYPNO_ROWS    4  /* 每行最左列生成一只被魅惑僵尸，arg = 僵尸名 */
#define PB_DEATH_PACKET        5  /* 掉一张指定卡，arg = 植物名 */
#define PB_DEATH_PACKET_RAND   6  /* 掉随机卡，amount = 张数，arg = 卡池 |
                                   * 卡池写法见 battle_plants.c 的 death_pick_type() */
#define PB_DEATH_PLANT_RAND    7  /* 同格直接种一株随机卡；amount=1 表示按卡价扣阳光 */
#define PB_DEATH_COINS         8  /* 同格每株按其 cost 产金银币（每 50 一金） */
#define PB_DEATH_RESPAWN       9  /* 原地接替（变身）；amount>0 = 阶段上限 */
#define PB_DEATH_SUN_ALL      10  /* 全场产阳光植物立即各产一次 */
#define PB_DEATH_COST_DOWN    11  /* 同格植物的卡降价 25（促销豆） */
#define PB_DEATH_ZOMBIE_CARD  12  /* 移除同格僵尸 + 掉一张卡（魔术咖啡豆） */
#define PB_DEATH_UPGRADE      13  /* 同格植物销毁，掉一张更贵的卡（升值豆） */
#define PB_DEATH_WAKE_CELL    14  /* 同格所有角色 WakeUp（普通咖啡豆） */
#define PB_DEATH_CRATER_CELL  15  /* v208 坑洞坚果：原地留弹坑 + 本格其它植物全毁 */
#define PB_DEATH_GROW_CELL    17  /* v380 成长咖啡豆：同格唤醒 + 成长表植物立即长成 */
#define PB_DEATH_TABOO_CELL   18  /* v382 禁忌咖啡豆：同格唤醒 + 每株套 BuffTabooBean（攻速×5/产速×3/35秒） */
/* 16 曾用于 v310「黄金碎片」亡语，v313 整套关闭。编号留空不复用，
 * 免得旧存档里残留的事件号被解释成另一种语义。 */

/* kind 取 PB_DEATH_*；amount / arg 的含义随 kind 变化，见上表。
 * 没有单独的 plant_type 字段：植物名统一用 arg 存字符串，运行时经
 * pb_type_of_name() 解析 —— 表里写名字比写下标可读，也不怕数据表顺序变动。 */
typedef struct {
	int         kind;
	int         amount;
	const char *arg;
} PbDeathEvent;

/* 查这株植物的亡语；返回 1 = 有（写入 *out），0 = 没有（不写）。
 * 只查表，不判断死法 —— 调用方负责先确认这次死亡该不该跑亡语。 */
int pb_death_event(int type, PbDeathEvent *out);
/* v127 白天睡眠名单（pck 中带 sleep 动画的 24 个植物资源）。
 * 返回 1 = 该植物在白天关卡种下时进入 asleep。 */
int pb_sleeps_at_day(int type);

/* ---- v131 唤醒者总表 ----------------------------------------------------
 * 反编译源码植物侧共 16 个实体会调 WakeUp()。其中 3 个（普通咖啡豆 /
 * 促销豆 / 太阳神豆）v127 已接在各自的亡语 / PreSpawn 挂点上，附带降价、
 * 产阳光、GOLD 卡等副作用，不能重复触发；这张表只登记剩下的 13 个，
 * 由 battle_plants.c 统一执行「纯唤醒」。范围只有同格 / 全场两种。 */
typedef struct {
	int all;        /* 1 = 全场同阵营，0 = 同格 */
	int on_place;   /* 落位 / 能力触发时唤醒 */
	int on_death;   /* 销毁 / Explode 时唤醒 */
	int periodic;   /* 每 1 秒唤醒（EnergyBean._Process） */
} PbWakeRule;

/* 查这株植物是不是表内唤醒者；返回 1 = 命中（写入 *out），0 = 不是。 */
int pb_wake_rule(int type, PbWakeRule *out);

#endif /* PLANT_BEHAVIOR_H */

