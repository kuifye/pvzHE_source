/* battle_internal.h —— 战斗场景内部数据（战斗子系统共享）
 *
 * 坐标系统：全部按原作 TowerDefenseMapConfig 的真实数值
 *   FrontlawnMapFrontlawnEmpty.tres: gridBeginPos = (260, 75)
 *   TowerDefenseMapConfig 默认值   : mapSize=(1400,600) gridNum=(9,5)
 *                                   gridSize=(80,98) plantOffset=50
 *   GetMapCellPlantPos():  x = begin + col*80 + 40, y = begin + row*98 + 50
 *   小推车 CreateMower():  x = 230（260 - 80 + 40 + mowerSpawnOffsetX 10）
 */
#ifndef BATTLE_INTERNAL_H
#define BATTLE_INTERNAL_H

#include "battle_entity_id.h"
#include "battle_garlic.h"
#include "battle_ice.h"
#include "battle_lose_audio.h"   /* v124 失败演出音效时间轴（纯逻辑） */
#include "battle_melon_splat.h"   /* v103 西瓜碎裂粒子：常量 + 纯几何 */
#include "plant_visual_action.h"
#include "conveyor_rules.h"
#include "orig/td_plant.h"
#include "orig/td_plant_meta.h"
#include <string.h>
#include "orig/td_level.h"

/* ---- 小僵尸大麻烦（MiniGames_Level9_1..5）= 原版 Big Trouble Little Zombie ----
 * v166 按原版逆向代码重新对账，推翻初版「缩小 + 整帧 timeScale x2」的口径。
 * 依据：ports/PVZ-XPLAT-main/src/Lawn/Zombie.cpp
 *   :805-811  IsLittleTroubleLevel() -> mScaleZombie = 0.5f;
 *             mBodyHealth /= 4; mHelmHealth /= 4;
 *             mShieldHealth /= 4; mFlyingHealth /= 4;
 *   :4066     aSpeed = GetTrackVelocity("_ground") * mScaleZombie;  -> 位移 0.5x
 *   :6677     aAnimRate = mVelX * aOneOverSpeed * 47.0f / mScaleZombie; -> 步频 2x
 *   :2187-9   投出的小鬼继承 scale，血/最大血 *= scale^2
 *   :3349     OverrideParticleScale() 用 mScaleZombie 缩掉落粒子
 *   LawnApp.cpp:2233 IsLittleTroubleLevel() = GAMEMODE_CHALLENGE_LITTLE_TROUBLE
 *                    （或冒险 1-5，不在本工程关卡表内）
 * 净效果：僵尸只有半身高、**位移反而减半**，但走路动画快一倍 —— 是「小碎步」，
 * 不是「小跑冲刺」。攻击/状态计时完全不受影响。初版把整帧 dt 乘 2，
 * 连带啃食、自爆、状态一起加速，所以用户反馈「速度被加快得有点多」。
 * 这三个倍率全部由 LITTLE_ZOMBIE_SCALE 派生，改一个数即可整体调。 */
#define LITTLE_ZOMBIE_SCALE       0.5f
#define LITTLE_ZOMBIE_HP_SCALE    (LITTLE_ZOMBIE_SCALE * LITTLE_ZOMBIE_SCALE) /* 0.25 = /4 */
#define LITTLE_ZOMBIE_MOVE_SCALE  LITTLE_ZOMBIE_SCALE                        /* 0.5x 位移 */
#define LITTLE_ZOMBIE_ANIM_SCALE  (1.0f / LITTLE_ZOMBIE_SCALE)                /* 2x 步频 */
static inline int level_is_little_zombie(const TowerDefenseLevelConfig *lv) {
    if (!lv || !lv->name) return 0;
    return !strcmp(lv->name, "MiniGames_Level9_1") ||
           !strcmp(lv->name, "MiniGames_Level9_2") ||
           !strcmp(lv->name, "MiniGames_Level9_3") ||
           !strcmp(lv->name, "MiniGames_Level9_4") ||
           !strcmp(lv->name, "MiniGames_Level9_5");
}
/* 1.0 = 普通关，0.5 = 小僵尸大麻烦。渲染/位移/碎片统一取这里，避免各处
 * 自行判断关卡名导致漏改。 */
static inline float little_zombie_scale(const TowerDefenseLevelConfig *lv) {
    return level_is_little_zombie(lv) ? LITTLE_ZOMBIE_SCALE : 1.0f;
}

/* ---- 隐形食脑者（MiniGames_Level6_1..3）：僵尸本体不渲染，其他特效正常 ----
 * 机制：这 3 关的僵尸身体精灵不绘制，但冰壳 / 燃烧 / 黄油 / buff / 血条 /
 * 掉落碎片 / 啃食反馈等都照常显示（用户口径：看不见僵尸身体，其他特效不变）。
 * 渲染层（battle_render.c::draw_zombie_body）据此跳过 body 绘制；逻辑 /
 * 碰撞 / 索敌完全不受影响。g_level 由 battle.c 持有，这里 extern 暴露给渲染层。 */
extern const TowerDefenseLevelConfig *g_level;
static inline int level_is_invisible_zombie(const TowerDefenseLevelConfig *lv) {
    if (!lv || !lv->name) return 0;
    return !strcmp(lv->name, "MiniGames_Level6_1") ||
           !strcmp(lv->name, "MiniGames_Level6_2") ||
           !strcmp(lv->name, "MiniGames_Level6_3");
}

/* ---- 排山倒海（MiniGames_Level11_1..5）：种一株 -> 整列铺满同种植株 ----
 * 机制：玩家种下一株植物后，该植物在「同一列」（同 col、所有 row）的空格子
 * 也长出一株。克隆株免费、不消耗卡片/CD，且 plant_place_init 内部不回调
 * 玩家种植路径，故不会递归触发（否则会整场铺满）。克隆格合法性统一走
 * battle_actions_paishan_clonable()（水面 / 废墟 / 无花盆的屋顶格 / 已占格
 * / 弹坑一律跳过），渲染层的整列虚影调同一个函数。
 * 注入点在 battle_actions.c::battle_actions_plant 落位返回前。 */
static inline int level_is_paishan_daohai(const TowerDefenseLevelConfig *lv) {
    if (!lv || !lv->name) return 0;
    return !strcmp(lv->name, "MiniGames_Level11_1") ||
           !strcmp(lv->name, "MiniGames_Level11_2") ||
           !strcmp(lv->name, "MiniGames_Level11_3") ||
           !strcmp(lv->name, "MiniGames_Level11_4") ||
           !strcmp(lv->name, "MiniGames_Level11_5");
}

/* v86：舞王伴舞「从地里钻出」的时长。原作 RiseComponent.Rise 默认 1.5s，
 * 见 docs/battle-refactor-source-notes.md 与 orig/td_dancer.h。
 * v161 起也是「僵尸从墓碑里升起」(zombie_up_from_tombstone) 的复用时长，
 * 以及渲染层 draw_zombie_rise() 归一化 rise_t 的基准上限。
 * 逻辑层（battle_zombies.c 递减 rise_t）与渲染层（battle_render.c 求进度）
 * 必须共用同一个数，勿各自硬编码。 */
#define TD_DANCER_RISE_SEC 1.5f

/* v161：还原原作地图网格尺寸。原作 .tres 的 gridNum 有 9x5 / 9x6 / 11x7
 * （Big 系列）/ 27x15（SuperBig），移植版此前把列数硬编码成 9、行数上限 8，
 * 于是 11 列的右侧 2 列、27x15 的绝大部分格子都不存在。
 *
 * 这里把「数组定长上限」和「本关实际尺寸」拆开：
 *   GRID_MAX_ROWS / GRID_MAX_COLS —— 编译期数组维度，取原作最大 15 / 27；
 *   g.rows / g.cols               —— battle_start 按 .tres gridNum 写入；
 *   ROWS / COLS                   —— 运行时本关尺寸（COLS 是函数，见下）。
 * 这样 145 处 `for (c=0;c<COLS;++c)` / `if (c>=COLS) return` 全部自动跟着
 * 本关网格走，不必逐处改；只有数组维度需要换成 GRID_MAX_*。
 * battle_grid_cols() 在 battle.c 实现：未开局时回退按 g_level 查表 / 默认 9，
 * 保证选卡预览、early 访问都拿到合理列数。 */
#define GRID_MAX_ROWS 15
#define GRID_MAX_COLS 27
#define DEFAULT_COLS  9
#define MAX_ROWS GRID_MAX_ROWS  /* 兼容旧名：数组定长上限（现 15） */
#define ROWS g.rows             /* 运行时行数（按关卡地图），数组定长用 MAX_ROWS */
#define COLS battle_grid_cols() /* 运行时列数：普通 9 / Big 11 / SuperBig 27 */
int battle_grid_cols(void);

/* ---- v310 宝藏树桩（PlantRichwood）：被收纳子弹的快照 -----------------
 * 图鉴：「收集经过的直射子弹，每 6 枚子弹转换成一枚宝箱子弹向前发射；
 *        宝箱子弹伤害 100，附带 0.15 格击退，命中后爆出收集的子弹」。
 * 一株树桩、一枚宝箱弹各要存 6 份快照，而 Plant 是 [15][27][6]、
 * Bullet 是 [512]，所以刻意压成 4 字节：只留复活一颗直线弹真正需要的
 * 弹种 / 伤害 / 命中附带标记，其余字段按直线弹默认值重建即可。
 *    flags bit0 fire / bit1 frozen / bit2 frozen_weak / bit3 butter /
 *          bit4 air_hit
 * 带专用弹道或专用命中脚本的弹（lob / track / angle / pierce / tp /
 * pow_blast / sunfire / sunspike / jala_fire …）一律不进入收纳，见
 * battle_richwood.c 的 richwood_collectable()。 */
#define CHEST_MAX 6
typedef struct {
	unsigned char ptype;  /* TD_PROJECTILES 下标（表长远小于 256） */
	unsigned char flags;
	short         dmg;    /* 原弹伤害；加农炮 1800 也放得下 */
} ChestStored;
#define CHEST_FLAG_FIRE         0x01
#define CHEST_FLAG_FROZEN       0x02
#define CHEST_FLAG_FROZEN_WEAK  0x04
#define CHEST_FLAG_BUTTER       0x08
#define CHEST_FLAG_AIR_HIT      0x10

/* v313：宝箱弹命中后「分两批各爆 3 发」的第二批延迟队列。
 * 放在 Game 而不是模块 static：battle_start 的 memset 会自然清空，
 * 换关 / 读档不会残留上一场的待爆子弹。 */
#define RICHWOOD_PENDING_MAX 4
#define RICHWOOD_BURST_HALF  3      /* CHEST_MAX / 2 */
typedef struct {
	float t;                        /* >0 = 待爆倒计时（秒）；<=0 = 空槽 */
	int   row;
	float x, y;                     /* 宝箱弹的命中点 */
	int   n;
	ChestStored shot[RICHWOOD_BURST_HALF];
} RichwoodPending;

/* 僵尸池容量。穿透弹的 hitmask 按 zombies[] 下标逐位记账，
 * 位宽必须与池大小一致，见 Bullet.hitmask；两者不得各自硬编码。 */
/* v156：无尽模式单波出怪上限 50，但连续两波叠加 + 舞王/各类召唤怪
 * 会让同屏常见 200、极限 300。128 时 battle_zombies_spawn() 找不到
 * 空槽直接 return -1 静默丢怪，扩到 320 = 5*64（hitmask 自动 5 个
 * u64，slot_plus_one 是 unsigned 不溢出）。320 已覆盖极限并留余量，
 * 暂不继续上调。同步约束：ZOMBIE_SPRITE_STATE_SLOTS 与
 * battle_render.c 里的 _Static_assert。 */
#define ZOMBIE_COUNT 320
_Static_assert(ZOMBIE_COUNT % 64 == 0,
               "ZOMBIE_COUNT must be a multiple of 64 (hitmask packs slots into 64-bit words)");

/* v199：爆炸致死灰烬演出的第 ① 段时长（秒）。
 * 原作 DestroyComponent.destroyDelay 默认 1.0s —— freeze 当前帧、整只
 * 涂黑（EFFECT_ASH / ApplyAshVisual）。用户 2026-11-12 指出「剪黑只是一部分，
 * 后面才是有化灰、掉脑袋」：第 ② 段是 ashScene 一次性动画，见
 * native/src/animation/zombie_ash.h 与 tools/bake_ash_clips.py。
 * 完整时长 = ASH_BLACK_SEC + zombie_ash_anim_sec(scene, no_axe)，存在
 * die_dur 里；ash_t 是**已过去**的秒数（v193g 是剩余秒数倒数，已改）。 */
#define ASH_BLACK_SEC 1.0f

/* ---- v162 传送门（原作 TowerDefensePortal.cs + TowerDefenseBattleFeaturePortal.cs）
 * CreateProtal(shape, posRange, changeTime) 生成一对门：从 1-based 矩形里随机
 * 取两个**不同**格，且排除其它门已占的格；changeTime 秒后先 Dissapper、
 * 再 Appear + 循环 Pulse。期间僵尸/割草机/弹丸进门换到另一端，普通植物不传。
 * 一关最多 3 对（观星 6 / 生存·无尽），留 1 个空位。
 * shape 与 clip 下标对应 native/src/animation/portal_art_catalog.h。 */
#define PORTAL_MAX_PAIRS 4
#define PORTAL_PHASE_APPEAR     0
#define PORTAL_PHASE_PULSE      1
#define PORTAL_PHASE_DISSAPPER  2
typedef struct {
	int   active;
	int   shape;                    /* 0=Circle 1=Square 2=Rhombus */
	int   x0, y0, x1, y1;          /* 1-based posRange */
	float change_time;              /* 自动换位周期（秒），0=只由波次事件触发 */
	float change_timer;
	int   col1, row1, col2, row2;  /* 1-based 当前门格 */
	int   phase;                    /* PORTAL_PHASE_* */
	float anim_t;                   /* 当前 clip 已播放秒数 */
	int   pending_change;           /* Dissapper 播完后重新选格 */
	int   hittable;                 /* Dissapper 期间门框不生效 */
} PortalPair;

/* ---- v204 战场迷雾（照原版 PVZ-XPLAT Board::UpdateFog / DrawFog）----
 * 雾是**纯表现层**，不进任何战斗判定：它按格盖在草坪/僵尸之上，挡视线。
 * 三张表与原版同构（Board.h: mGridCelFog / mGridCelLook）：
 *   fog_cel[x][y]  逐格浓度 0..255（原版 mGridCelFog，x 是列、y 是行+1）
 *   fog_look[x][y] 逐格形状种子 0..19（原版 mGridCelLook = Rand(20)），决定 cel 选型与明暗
 *   fog_offset     整片雾的横向位移（原版 mFogOffset），入场滑入/三叶草吹散时用
 * 数组定长取上限（27 x 16），本关实际用到 cols x (rows+1)。
 * 首雾列 / 有无雾来自 pck 的 FogManager，见 orig/td_fog_levels.h。 */
#define FOG_GRID_X        GRID_MAX_COLS        /* 列上限（原版 MAX_GRID_SIZE_X = 9） */
#define FOG_GRID_Y        (GRID_MAX_ROWS + 1)  /* 行上限 +1（原版 MAX_GRID_SIZE_Y + 1 = 7） */
#define FOG_LOOK_COUNT    20                   /* 原版 Rand(20) */
#define FOG_CEL_COUNT     8                    /* fog.png 一行 8 个 cel（aCelLook % 8） */
#define FOG_CEL_W         210                  /* fog.jpg 单 cel 像素（1680 / 8） */
#define FOG_CEL_H         190
#define FOG_CEL_X_OFFSET  (-15.0f)
#define FOG_CEL_Y_OFFSET  20.0f
#define FOG_ART_PATH      "effects/fog/fog.png"

/* 世界（原作逻辑分辨率） */
#define WORLD_W 1400.0f
#define WORLD_H 600.0f
extern float GRID_X;          /* 网格起点 X：运行时按地图设定（默认 260；前院 248） */
extern float GRID_Y;          /* 网格起点 Y：运行时按地图设定（后院 60 / 其余 75 / 屋顶 70） */
extern float CELL_W;          /* 单格宽：运行时按地图设定（后院 78 / 其余 80） */
extern float CELL_H;          /* 单格高：运行时按地图设定（后院 85 / 其余 98 / 屋顶 82） */
#define PLANT_OFFSET 50.0f
extern float MOWER_WORLD_X;   /* 推车世界 x：运行时按 cell_w 计算（见 battle_start） */

/* 屏幕 */
#define SCREEN_W 960
#define SCREEN_H 544
#define WORLD_SCALE (544.0f / 600.0f)
extern float CAM_X;            /* 摄像机 x：运行时按 cell_w 计算（见 battle_start） */
/* V173：摄像机 y。只在渲染期被爆炸震屏临时改写，其余时刻恒 0，
 * 因此 W2SY 与旧式 ((wy) * WORLD_SCALE) 完全等价。逻辑层调用 W2SY
 * 时（battle_projectile_policy 的裁剪边界）本值必为 0。 */
extern float CAM_Y;

#define S(v) ((v) * WORLD_SCALE)
#define W2SX(wx) (((wx) - CAM_X) * WORLD_SCALE)
#define W2SY(wy) (((wy) - CAM_Y) * WORLD_SCALE)

/* v180 大波 / 终波横幅：显示时长与原作 TipsPlay 一致（4s），
 * 类型值同时作为渲染时的贴图选择依据（battle_render.c）。
 * v196：横幅必须**先于出怪**出现（维护者 2026-11-10），真正 spawn 被
 * WAVE_BANNER_LEAD_SEC 推后，玩家先看到字幕、再看僵尸从右边走进来。 */
#define WAVE_BANNER_SEC    4.0f
/* v196 字幕提前量：字幕置位后压 WAVE_BANNER_LEAD_SEC 再出怪/出波次号角。
 * 取 1.6s —— 正好盖住 BattleApproching.png 的滑入 + 一帧停顿，
 * 僵尸第一只出现在画面右缘时字幕已经完整停住了。 */
#define WAVE_BANNER_LEAD_SEC 1.6f
#define WAVE_BANNER_NONE   0
#define WAVE_BANNER_HUGE   1   /* 「一大群僵尸即将来袭！」BattleApproching.png */
#define WAVE_BANNER_FINAL  2   /* 「最后一波攻势」    BattleFinalWave.png */

/* v196 魅惑大蒜的临时魅惑时长（原作 AttackDeal:Eat -> Hypnoses）。
 * 维护者 2026-11-10：「魅惑大蒜魅惑的时间增加到 5 秒」。
 * 只作用于 PlantHypnoGarlic，其它魅惑植物仍为永久（hypno_t=0）。 */
#define HYPNO_GARLIC_SEC   4.7f

/* v314 魅惑菇射手（Cupid）的限时魅惑（维护者 2026-11-15）。
 * 原作是永久魅惑 + 三发射头 + penetrateNum=10000，等于一株把三行僵尸
 * 永久变成友军；这里只把时长压到 3 秒，其余口径不动。与 HYPNO_GARLIC_SEC
 * 共用 Zombie.hypno_t 到 0 翻回敌方的那段逻辑，不新增字段、不改存档布局。 */
#define HYPNO_CUPID_SEC    3.0f

/* ---- v303 全息系列 ---- */
/* 普通僵尸啃满这么多口就触发一次「嫌弃」演出，之后放过这株。 */
#define HOLO_BITE_LIMIT      3
/* 全息卡牌投影的存活时间：种下 60 秒后自毁。
 * v319（用户 2026-12-04）：60 -> 90 秒。 */
#define CARDLESS_LIFE_SEC    90.0f
/* v314c 魅惑菇射手（Cupid）本体寿命：原作 CharacterTimerComponent
 * timerDictionary {"Destroy": 15.0}，维护者 2026-11-15 定 15 -> 5 秒。 */
#define CUPID_LIFE_SEC       5.0f

/* ---- v341 海盗三线射手 / 杨桃三线射手 ----
 * 两株的位移/分裂/溅射口径都抄自 pck 里的弹丸配置：
 *   Asset/Config/Projectile/Pea/PeaBombDefault.tres
 *     baseDamage 40 / hitChestsScale 3.0 / useRange rangeSize(0.5,0.25)
 *   Asset/Config/Projectile/Cask/CaskPeaDefault.tres
 *     baseDamage 80 / useRange rangeSize(0.5,0.25) / hitPesontage 0.5
 *     hitTargetEventList = HitBack(length 0.125, time 0.1)
 *                        + 4 x CreateProjectile(dir 0/90/180/270)
 *   Asset/Config/Projectile/Star/BigStarDefault.tres
 *     hitTargetEventList = 5 x CreateProjectile(speed 500,
 *                          dir 330/270/180/90/30) —— 即杨桃五方向
 * (Vector2I)(0.5,0.25) = (0,0)：GetCharactersForGridWindowList 的参数
 * 是**半径**，所以「溅射」的实际范围是命中格本身。
 * 直伤沿用 v314 的平衡值（PeaBomb 25 / CaskPea 50 / BigStar 30），
 * 倍率与方向照抄原作。 */
#define PIRATE_PEA_DMG            17.0f  /* 同步 plant_behavior.c PB_SHOT_MIX；v344 25 -> 17 */
#define PIRATE_PEA_SPLASH_SCALE    0.25f
#define PIRATE_CASK_SPLASH_SCALE   0.50f
#define PIRATE_CASK_KNOCKBACK_CELLS 0.125f
#define PIRATE_CHEST_MULT          3.0f
#define PIRATE_CASK_SPLIT_PEAS       4
#define PIRATE_CASK_SPLIT_SPEED  300.0f  /* 与 pb_shot() 的默认弹速同单位 */
/* 原作 BigStar 50 / 小星 20（0.4 倍）；本移植 BigStar 按 v314 平衡
 * 降到 30，小星等比取 12 —— 否则「三行 x 5 颗 x 20」会把数值打崩。 */
#define STARPEATER_SHARD_COUNT       5
#define STARPEATER_SHARD_DMG       8.0f  /* v344 12 -> 8（随 BigStar 同步削 1/3） */
#define STARPEATER_SHARD_SPEED   500.0f
/* v343：分裂弹的生成点必须落在目标碰撞圆之外，否则 4/5 颗会在下一帧
 * 全部立刻回打同一只（单体放大 4~5 倍）。圆半径 = hit_radius + S(28)
 * ≈ 51px，而弹道线比僵尸圆心低 S(17.8) ≈ 16px，所以水平/垂直都要
 * 超过 51 + 16 = 67px 才出圈；取 80（0.9 格）留 ~6px 余量。 */
#define SPLIT_SPAWN_OFFSET       80.0f
/* v304 全息激光坚果躺倒后重新投影的等待时间。原作
 * TowerDefensePlantWallnutQX.cs:274 DownIdleEntered 里 `_reviveTimer = 30.0`。 */
#define HOLO_REVIVE_SEC      30.0f
/* v306：全息激光坚果最多复活几次。原作 Destroy() 被重写成「躺倒 -> 满血
 * 重新投影」，没有次数上限，200 阳光就能换到一个不可击杀的肉盾；
 * 用户 2026-11-15 要求限成 2 次（第 3 次倒下真死 = 三条命）。 */
#define HOLO_REVIVE_MAX      2
/* v306：全息激光坚果的射击距离（设计像素）= 2 格。
 * td_plant.h 里该行的 meleeWidth 必须同步（现在 160.0f），这两处是
 * 同一个「身前两格」口径；渲染侧的光柱长度直接用它。 */
#define WALLNUTQX_REACH_PX   160.0f
/* 科技阳光面额：一枚 = 下一张卡 -25。 */
#define TECH_SUN_VALUE       25
/* 科技阳光的飞行终点 = 卡槽第一张卡的中心（屏幕坐标，见 battle_render.h
 * 的 CARD_X0/CARD_Y/CARD_W/CARD_H：4 + 104/2 = 56，4 + 50/2 = 29）。 */
#define TECH_SUN_BAR_X       56.0f
#define TECH_SUN_BAR_Y       29.0f

/* ---- v305 灵感菇（手动供能型节奏引擎）----
 * 用户口径：灵感菇 CD 60s 且永不随时间递减，只能靠「发现灵感」减；
 * 每 10 秒产一枚灵感，点它飞到灵感菇卡槽，所有卡各减自身 cd_max/6；
 * 第 6 次把灵感菇 CD 减到 0 时爆发（自毁 + 全场刷新 + 换一株便宜蘑菇）。 */
#define INSP_INTERVAL_SEC    10.0f   /* 产灵感周期（写入 td_plant.h 的 produceInterval） */
#define INSP_LAMP_CD_SEC     60.0f   /* 灵感菇卡 CD（写入 td_plant.h 的 packetCooldown） */
#define INSP_MAX_COUNT       6       /* 6 次灵感正好把 60s 减到 0 */
#define INSP_CUT_SUN         15      /* 替换蘑菇本关降价 */
#define INSP_FLASH_SEC       0.45f   /* 爆发金光时长 */
#define INSP_SHAKE_SEC       0.35f   /* 卡槽轻振时长 */
#define INSP_SWAP_SEC        0.45f   /* 旧卡左飞出 / 新卡左飞入时长 */

/* v114 阳光卡槽（阳光指示板左侧的阳光图标）几何，屏幕坐标。
 * 原作阳光栏 BattleSunBar 174x46，非传送带时贴到 x=112、传送带贴到 x=4，
 * 图标中心横偏 23.985、中心 y ≈ 29。图标放大 70% 后仍以该中心为锚点，
 * 拾取阳光的飞行目标也用它，保证「飞向的就是屏幕上看到的那个图标」。 */
#define SUN_BAR_ICON_OFFSET_X 23.985f
#define SUN_BAR_ICON_CY       28.985f
static inline float sun_icon_cx(int conveyor_active) {
    return (conveyor_active ? 4.0f : 112.0f) + SUN_BAR_ICON_OFFSET_X;
}

/* 撑杆跳落点补偿（世界单位）。
 * 实测两种撑杆跳僵尸的精灵条：Jump 第 42 帧（落地站姿）与 Walk 第 0 帧
 * 是同一个姿势，只是整体左移了 150.3（Polevaulter）/ 152.2（Polestriker）
 * 美术像素 —— 取 151。播完把逻辑 x 减掉这段距离，最后一帧的视觉位置
 * 与走路第 0 帧就严丝合缝，不会在动画结束那一瞬弹回原地。
 * 原作 AnimeCompleted("Jump") 写的是 x -= 148，同一件事，差 3 个单位
 * ≈ 3 屏幕像素，肉眼不可见。
 * 151 世界单位 ≈ 1.9 格（CELL_W=80），正好「越过一株植物、落在下一格」。
 * 前提（v166）：起跳点必须在植物跟前（当前格检测区，约 +0.8 格）；
 * 若把起跳判定放宽到「前方一格」，起跳点会变成 +1.83 格，这点位移
 * 就不够跨过植物、落点仍留在植物格里。改起跳判定前先重算这一段落点。 */
#define POLE_JUMP_ADVANCE 148.0f

/* ==================================================================
 *                        战斗调参常量
 * ------------------------------------------------------------------
 * 这些数值原先以裸字面量散落在各 .c 里（同一个数在多处复制，改一处
 * 忘一处就漂移；卡片栏尤其明显——渲染和触摸命中断各写了一份）。
 * 统一收敛到这里：改平衡、改布局只动这一块。
 * ================================================================== */

/* 黄油定身时长（秒）。原作 BuffButter.time = 8.0。
 * 命中后僵尸完全停止移动与啃食，重复命中刷新计时。
 * 使用点：battle_damage.c（弹丸命中）、battle_plants.c（投手黄油）。
 *
 * v213（维护者 2026-11-11）：按用户口径把黄油定身从 8 秒缩到 2.5 秒。
 * 这是**全局**口径 —— 热狗射手 / 玉米投手 / 汉堡射手 / 地刺西瓜投手的
 * 普通黄油弹一起生效；黄油忧郁菇自己的 4 连爆仍走下面的 0.5 秒。 */
#define BUTTER_STUN_SEC 2.5f

/* v311 大蒜三线射手：GarlicP 弹命中挂毒（图鉴「使前方的僵尸中毒」）。
 * 毒期内逐帧掉血，与燃烧同一条 damage_zombie 通道；
 * 重复命中按「取较长一份」刷新，不叠加（Refresh 语义）。
 * v342：时长回到图鉴写的 3 秒（原来按 v311 自己取了 4 秒）。
 * v344：按用户 2026-11-26「伤害削弱三分之一」整体下调。
 * v345：用户「大蒜伤害也太高，降一点」再降一档（价格同步 400 -> 375），
 * 单次命中总量 = 3 秒 x 8 = 24 点，叠上那一发 12 直伤即 36。
 * 想改强弱只动这两个数。 */
#define GARLIC_POISON_SEC 3.0f
#define GARLIC_POISON_DPS 8.0f

/* v397（用户 2026-12-31）：黄油忧郁菇攻击方式与普通忧郁菇完全一致
 * （同一套 4 连爆 AOE），附加 100% 黄油冻结——每次攻击命中的僵尸
 * 都冻结 0.1 秒，不再 15% 抽签。原 BUTTER_GLOOM_CHANCE 宏随之移除。 */

/* v397：黄油忧郁菇的黄油定身 0.1 秒。
 * 只作用于它自己的 4 连爆（melee_apply_butter）；玉米投手 / 汉堡射手 /
 * 黄油弹仍按 BUTTER_STUN_SEC（v213 起 2.5s）走，两条时长互不干扰。 */
#define BUTTER_GLOOM_STUN_SEC 0.1f

/* v215 玉米卷迫击炮（PlantCabbageCob）落点黄油：每只僵尸独立抽 10%，
 * 定身 4 秒。与普通黄油弹的 BUTTER_STUN_SEC(2.5s)、黄油忧郁菇的 0.5s
 * 是三条互不相干的口径，别合并。 */
#define CABBAGE_COB_BUTTER_CHANCE 0.10f
#define CABBAGE_COB_BUTTER_SEC    4.0f
/* v372（用户 2026-12-31）：玉米卷迫击炮没抽中黄油的「普通炮弹」，
 * 落点格除 AOE 伤害外再走黄油通道短暂定身 0.3 秒（纯定身、无减速尾巴）；
 * 黄油弹仍按 10% / 4 秒定身，两条控制取 max 互不覆盖。 */
#define CABBAGE_COB_STUN_SEC      0.3f
/* v215 川菜投手（PlantJalapult）落点火焰：10% 概率、500 伤害、只烧落点格。 */
#define JALAPULT_FIRE_CHANCE      0.10f
#define JALAPULT_FIRE_DMG         500.0f
/* v316（用户 2026-12-03）辣椒小喷菇（PlantJalaPuffShroom）落点火焰：
 * 用户原话「攻击方法和小喷菇一样，但是有 5% 概率造成 50 点辣椒伤害。
 * 【特效和攻击方式都复用那个川菜投手一样，会在被击中的地方产生火焰，
 *   但伤害只有 50 点】」。
 *
 * 与川菜投手共用同一条 Bullet.jala_fire 通道（落点格火焰 + ImpactVisual
 * kind=14 的火爆辣椒 Fire.tscn + ExplodeJalapeno 音效），只在**伤害**上分开：
 * 伤害由 Bullet.jala_fire_dmg 携带，0 表示按上面的 500 走。
 * 不复用 JALAPULT_FIRE_CHANCE —— 两者是各自独立的抽签，互不影响。 */
#define JALA_PUFF_FIRE_CHANCE     0.05f
#define JALA_PUFF_FIRE_DMG        50.0f
/* v215 生命重塑者：回收提前到死亡动画结束前 1 秒。 */
#define RELIFE_RECYCLE_LEAD_SEC   1.0f

/* 冰冻减速持续时间（秒）。冷冻弹命中后 z->slow 置为此值（它是**计时器**，
 * 每帧 -= dt，不是倍率），期间速度乘 FREEZE_SLOW_MULT。
 * 使用点：battle_damage.c（弹丸命中）、battle_plants.c（冰系植物直接命中）。
 *
 * v95 对齐原作：`TowerDefenseCharacterBuffIceSpeedDown.time = 15.0`，且
 * `Refresh()` 是 `time = max(time, 新值 ± 0.2)` + `currentTime = 0` ——
 * 也就是说每中一发都重新回到满 15 秒，不会叠加。之前这里写 3.0 是按原版
 * PvZ 的 3 秒抄的，跟杂交版差 5 倍（用户 2026-11-06 让复查冷冻特效时发现）。 */
#define FREEZE_SLOW_SEC 15.0f

/* 冰冻期间的速度倍率。原作 `Step()` 里 `character.timeScale *= 0.5`，
 * 而 timeScale 每帧都会先重置成 base（TowerDefenseCharacter.cs:4183/4213），
 * 所以等效「半速」。之前写 0.45 是凭观感收的一档，与数据不符。 */
#define FREEZE_SLOW_MULT 0.5f

/* v175：弱冰冻（新 debuff）—— 普通冰冻减速效果的一半。
 * 普通冰冻 = 速度 ×0.5（减速 50%）；弱冰冻 = 速度 ×0.75（减速 25%，即一半效果）。
 * 持续时长与普通冰冻一致（15s）。两个常量均可单独调。 */
#define WEAK_FREEZE_SLOW_SEC 15.0f
#define WEAK_FREEZE_SLOW_MULT 0.75f

/* v310 极寒冰瓜投手（PlantWinterMelonX / 弹种 "WinterMelonX"）。
 * 用户 2026-11-15：3 秒一发、主目标 100、溅射 40、
 * 每只僵尸 15% 概率被冻结 1 秒、被溅射到的都强减速。
 *
 *   主目标 100   td_plant.h 的 projectileDamage（fire_bullet_dir_dmg 取表值）
 *   溅射 40      battle_projectiles.c::update_lob 的 melon 分支
 *                （其余西瓜仍是弹伤 x0.25 = 25）
 *   强减速       pj_frozen() 认 "WinterMelon" 前缀 -> Bullet.frozen=1 ->
 *                battle_damage_projectile_hit 挂 z->slow=FREEZE_SLOW_SEC，
 *                主目标与每个溅射拷贝都吃到，无需另写
 *   15% 冻结 1s  battle.c::bullet_hit（主目标与溅射目标都会走这里）
 *
 * 冻结结束由 zombie_try_frozen() 补一段 FREEZE_SLOW_SEC 的强减速，
 * 与「溅射到的强减速」同源，观感上是「冻住 -> 化开后还冷一会儿」。 */
#define WMX_SPLASH_DMG        60.0f
#define WMX_FREEZE_CHANCE      0.50f   /* v386：冻结 1 秒的概率 50% */
#define WMX_FREEZE_SEC          1.0f
#define WMX_FREEZE_LONG_CHANCE 0.15f   /* v386：冻结 3 秒的概率 15% */
#define WMX_FREEZE_LONG_SEC     3.0f

/* v315 爆米花投手：Popcorn / IcePopcorn 的落点范围伤。
 * 原作两枚 .tres 都写 useRange=true / rangeSize=(1.5,1.5) /
 * hitPesontage=0.5；Butter.tres 没有 useRange，所以黄油弹不炸范围。
 *   · rangeSize 经 TowerDefenseExplode.cs:605 的 (Vector2I) 截断成 (1,1)，
 *     交给 GetCharactersForGridWindowList(gx,gy,1,1) —— w/h 是**半径**，
 *     即落点格为中心的 3×3 格窗口（与西瓜的 (0.5,1)->(0,1) 同列 ±1 行不同）。
 *   · 窗口内每只僵尸走 ProjectileHurt(isRange:true)，伤害乘 hitPesontage。
 * 结算点：battle_projectiles.c::update_lob 的 popcorn 分支（抛射弹落地）。
 * 与西瓜一样排除直击目标，避免同一发把主目标打两份。 */
#define POPCORN_SPLASH_SCALE   0.5f

/* v175：强冰冻事件环形缓冲容量（寒冰菇等全场 Frozen 触发时入队，
 * 供海洋星「连发」按 5 秒窗口读取、寒冰磁力菇「充能立刻就绪」按序号读取）。
 * 超出容量后最旧的事件被覆盖（5s 窗口足够，正常一局不会叠 8 次强冰冻）。 */
#define FREEZE_EVENT_RING 8

/* 弱冰冻被其它更强减速/冰冻覆盖时的判定：已有强冻/冰减速则不再叠弱冰冻。 */
#define ZOMBIE_HAS_STRONG_FREEZE(z) ((z)->freeze > 0.0f || (z)->slow > 0.0f)

/* 抛射弹重力加速度（世界单位 / 秒²）。
 * ⚠️ 单位是**世界**单位：屏幕空间必须写 S(PROJECTILE_GRAVITY)。
 * 投手与抛射植物用它反解飞行时间：T = sqrt(2h/g) + sqrt(2(h+dy)/g)。
 * 使用点：battle_plants.c（抛射计时 / 投手弹道）、battle_projectiles.c（每帧积分）。 */
#define PROJECTILE_GRAVITY 2000.0f

/* 投手（Cabbage / Kernel / Melon / WinterMelon 等）抛射弹的弹道常量。
 *
 * 直接照抄原作 `Plant::Fire`（反编译 Lawn/Plant.cpp:6205-6226）：
 *   aProjectile->mVelZ = aRangeY / 120.0f - 7.0f;
 *   aProjectile->mAccZ = 0.115f;
 * 原作是 100Hz 逻辑帧，逐帧积分，换算成每秒（原作 600 高画布坐标）：
 *   v0 = 7 px/帧 × 100 = 700 /s（向上）
 *   g  = 0.115 px/帧² × 10000 = 1150 /s²
 *   → 顶点 = 700² / (2×1150) ≈ 213（原作坐标）≈ 193 屏幕像素
 *     回到同高用时 ≈ 1.217 s
 *
 * ⚠️ 与 PROJECTILE_GRAVITY 同口径，是**世界**单位：使用点必须写 S()。
 * 历史上这里用的是「600 世界单位顶点」的猜测值（= 544 屏幕像素 ≈ 整屏高度），
 * 弹道会飞出屏幕，看起来「西瓜投手的曲线特别高」（用户 01:3x 反馈）。
 * 使用点：battle_plants.c（投手发射）、battle_projectiles.c（每帧积分）。 */
#define CATAPULT_LAUNCH_VY 700.0f
#define CATAPULT_GRAVITY   1150.0f

/* ---- v194 坚果投手专用平抛弹（与上面的 700/1150 高弧线是两套）----
 * 世界单位，使用点统一写 S()。1 豆 = 20 点伤害（见 td_plant.h）。
 *   水平初速 430（普通投手打 4 格落点约 263）、初速几乎水平 -30；
 *   重力 360 持续下拽，从出膛线上方 40 起抛、落差 75 后砸地，
 *   约 3.9~4 格落地；另有 4 格硬上限，不同地图 CELL_H 也不漂。
 *   暴击 = 10% / 速度 x1.5 / 破甲或无甲秒杀；穿透每次只剩 20% 速度，
 *   伤害序列 4/2/1/1 豆，连续减速三次后第 4 只命中即消失。 */
#define NUTPULT_VX_W         430.0f
#define NUTPULT_VY0_W        -30.0f
#define NUTPULT_GRAVITY_W    360.0f
#define NUTPULT_LAUNCH_DY_W  40.0f
#define NUTPULT_DROP_W       75.0f
#define NUTPULT_RANGE_CELLS   4.0f
#define NUTPULT_CRIT_RATE     0.10f
#define NUTPULT_CRIT_SPEED    1.50f
#define NUTPULT_BEAN         20.0f
#define NUTPULT_SLOW          0.20f
#define NUTPULT_MAX_HITS         4
#define NUTPULT_PUSH_SEC      0.15f
#define NUTPULT_SPIN          5.0f

/* ---- v196 磁力玉米投手专用弹（battle_projectiles.c::update_magnet_lob）----
 * 世界单位，使用点统一写 S()。三个阶段，语义见 Bullet.mag_phase
 * （v203 删掉了原来的第 4 个「平射」阶段：普通投掷改走标准投手弹道，
 *   见 battle_plants.c::setup_catapult_lob）：
 *   0 高空上升：陡直抛物，顶点比普通投手（≈193 屏幕像素）高一截，
 *     到顶点时正好在目标格上空；
 *   1 顶点蓄磁：MAG_HOLD_SEC 内原地悬停、自转收紧，重新锁定 3x3 内最近的
 *     带铁器僵尸（原作没有这一步，是为了让「被吸走」看得见先后）；
 *   2 磁吸冲刺：初速带一个**偏离目标方向**的侧向分量，再以 MAG_PULL_ACCEL_W
 *     持续加速、每秒 MAG_TURN_RATE 的转向率修正 —— 轨迹是先甩出去再被
 *     硬拽回来的钩形弧线。重力做不到这种加速与转向，观感上就是磁力；
 *   （没有阶段 3：3x3 内没有带铁器的僵尸时，直接走标准投手抛物线，
 *    v203 起与玉米投手 / 西瓜投手同一条曲线，20 点撞击伤害。）
 *
 * 伤害：磁吸 60（护甲先扣）；磁吸那一发在**发射时**抽 20% 剥甲，抽中则先把
 * 护甲整层扯走、之后只打 20 点本体（维护者 2026-11-10 定，不是 60）；
 * 普通投掷 20（标准投手弹道，与玉米投手 / 西瓜投手同一条曲线）。
 * 剥甲结果写进 Bullet.mag_strip（弹道模块不持 RNG，抽签统一在开火处做）。 */
#define MAG_APEX_W          300.0f   /* 顶点高度：700^2 / (2*816) ≈ 300 */
#define MAG_LAUNCH_VY_W     700.0f
#define MAG_GRAVITY_W       816.0f
#define MAG_HOLD_SEC        0.14f
#define MAG_DASH_SPEED0_W   240.0f   /* 侧向甩出的初速 */
#define MAG_PULL_ACCEL_W   5200.0f   /* 磁力加速度（重力只有 1150） */
#define MAG_DASH_MAX_W     2400.0f
#define MAG_TURN_RATE         8.0f   /* 每秒转向率，越大越「锁死」 */
#define MAG_TURN_NEAR_W     300.0f   /* 近距时把转向率额外抬高，见下 */
#define MAG_TURN_CLOSE_BOOST  2.0f
#define MAG_CURL_RATIO       2.20f   /* 侧向初速 = 朝向目标分量 × 该比例 */
#define MAG_DASH_TIMEOUT     1.60f
#define MAG_HIT_R_W          24.0f
#define MAG_STRIP_RATE       0.20f
#define MAG_DMG_STRIKE       60.0f   /* 80%：普通砸击（护甲先扣） */
#define MAG_DMG_STRIP        20.0f   /* 20%：剥甲之后只打本体 20 */
#define MAG_DMG_FLAT         35.0f   /* v386 普通投掷（标准投手弹道）：20 -> 35 */
#define MAG_DMG_HEAVY        40.0f   /* v386：血量 > MAG_HEAVY_HP 的无铁器目标也走磁吸特效 */
#define MAG_HEAVY_HP        500.0f   /* v386：触发磁力特效的高血量阈值 */
#define MAG_SPIN              9.0f

/* ---------------- 池容量（决定数组长度，改这里即可） ---------------- */

/* 阳光池。满了以后新阳光不再生成（避免刚落地就被顶掉）。 */
#define SUN_POOL_MAX 32

/* 草坪上的免费种子卡拾取物池（v38）。 */
#define PACKET_POOL_MAX 32

/* 一局最多可持有的种子卡数。
 * 普通选卡最多 16 格；传送带最多 10 格（卡道 406..869 宽 463px，44px 卡 ×10≈440 不叠排），草坪临时卡不占卡槽。
 * 注意 seeds[] 数组本身按 P_KIND_COUNT 开（够大），这个值只限制可用槽数。 */
#define MAX_SEED_CARDS 16

/* 命中特效池 / 忧郁菇爆发池。 */
#define IMPACT_POOL_MAX 64
#define GLOOM_BURST_POOL_MAX 64

/* 命中特效存活时长（秒）。battle.c 用它判定过期，battle_render.c 用它把
 * age 归一化成动画进度（t = age / IMPACT_LIFETIME_SEC），两处必须一致，
 * 否则特效会在动画播到一半就消失 / 播完了还留着。 */
#define IMPACT_LIFETIME_SEC 0.45f
/* 大喷菇雾气单轮「喷出」周期（秒）。原作是 GPUParticles2D 连续发射，
 * 这里用循环相位把 8 团雾错峰重复推出，整段 life 内不中断。 */
#define FUME_PUFF_CYCLE_SEC 0.45f

/* ---- v179：炮弹 / 地雷落点爆炸（kind 30..35）------------------------
 * 原版落点是「碎片粒子 + 贴地痕迹 + 拟声字」三层，不是一张图。
 * 生成点：battle.c::projectile_impact()（炮）与 battle_plants.c::
 * explosion_visual()（地雷）；绘制见 battle_render.c::draw_explode_art()。
 * kind 顺序必须与 battle_render.c 的 EXPLODE_ART[] 索引一致。 */
#define IMPACT_EXPLODE_COB         30   /* 玉米加农炮 */
#define IMPACT_EXPLODE_ICE_COB     31   /* 寒冰加农炮 */
#define IMPACT_EXPLODE_PUMPKIN_COB 32   /* 南瓜加农炮 */
#define IMPACT_EXPLODE_MINE        33   /* 土豆雷 / 土豆加农炮 */
#define IMPACT_EXPLODE_MINE_QX     34   /* 全息土豆雷 */
#define IMPACT_EXPLODE_CHERRY_MINE 35   /* 樱桃雷 */
/* 整段演出时长：0~0.45s 抛碎片、0~0.75s 字、最后 0.3 整体淡出 */
#define IMPACT_EXPLODE_LIFE_SEC    0.95f

/* v318：地雷系（33/34/35）自爆演出的整体下沉量，**屏幕像素**，正 = 向下。
 * 只作用于 battle_plants.c::explosion_visual() 那条「植物自爆 / 亡语爆炸」
 * 路径（碎片 + 土豆泥痕迹 + 唏噗!! 三层一起挪），植物本体不参与；
 * 炮弹落点（battle.c::projectile_impact）仍按弹道命中点，不加这一项。
 * 维护者 2026-12-04 实测：原锚点（格底 -30 世界单位）看着悬在半空，先按 90 下移，
 * 实机反馈「过于靠下」，回收到 70。 */
#define MINE_EXPLODE_VISUAL_DY     (70.0f / WORLD_SCALE)

/* ---- v192：泳池水效（水线 / 入水水花）-------------------------------
 * 素材由 tools/bake_pool_effects.py 从 pck 烘出：
 *   effects/pool/waterline.png   4 帧 62x18   原作 ZombieWaterLine.res
 *                                （offset(-28,10) / timeScale 0.5）
 *   effects/pool/splash.png      40 帧 107x76 原作 Anime/Effect/Splash.res
 *                                （frameRate 54 → 整段 0.74s，播一次）
 *
 * 「水下」不是画上去的：原作 Zombie::Draw 在池里把 mClipHeight 设成
 * -mAltitude-7（+10-10*mScaleZombie），换算下来**裁剪线就是该行的脚线**，
 * 也就是水面。所以腿是被裁掉的，不是被水色盖住的 —— 见手册 §30.2。
 * 水线泡沫只是画在那条裁剪线上、用来交代「这里是水面」。
 */
/* v193：磁力吸走护甲后，护甲黏在磁力植物身上的时长（秒）。
 * 原作 MagnetComponent.breakDownTime = 15f（AttachSelectedArmor 里
 * breakDownTimer = breakDownTime），ArmorBreakDown() 每帧
 *   magnet.Scale = breakDownTimer / breakDownTime
 * —— 从 1 线性缩到 0，整整 15 秒；缩到 0 才 BreakDownOver() 销毁。
 * 这 15 秒里 breakDownArmor 非空，PickTarget 直接 `return false`，
 * 所以**期间不能继续吸下一件** —— 与 Plant.magnet_hold 是同一段时间。
 * v190 曾把它当成「磁力植物自己的冷却」改成 0.35s，护甲一闪就没、
 * 植物却还要等 15 秒才能再吸（用户 2026-11-10 报「不是立刻消化」）。 */
#define MAGNET_ARMOR_HOLD_SEC    15.0f
/* 吸取飞行段时长（挂上之前）；剩下 MAGNET_ARMOR_HOLD_SEC - 这段 就是缩小时长 */
#define MAGNET_ARMOR_FLY_SEC     0.45f
/* v318：寒冰磁力菇把护甲吸走的那一下，给被吸的单位原地冻结 4 秒
 * （用户 2026-11-17：「寒冰磁力菇还会在使用磁力后，让被吸走护甲的单位
 * 原地冻结 4 秒」）。只有这一株生效，判定写在 battle_plants.c 的
 * comp_magnet_update() 里；其它磁力植物保持「只扯护甲」。 */
#define MAGNET_ICE_FREEZE_SEC     4.0f
/* v349（用户 2026-11-26）：吸铁成功时对目标为中心 3x3 范围全部敌方僵尸挂的强减速时长（秒）。 */
#define MAGNET_ICE_SLOW_SEC       15.0f

/* ---- v197：磁力土豆雷「吸整只僵尸」----------------------------------
 * 维护者 2026-11-10：「把附近一个受到磁力影响的僵尸吸到他自己身上引爆。
 * 注意是把整个人都吸过去，不是把护甲吸过去。」
 *
 * 与上面那套 MagnetComponent 的区别：磁力坚果 / 磁力菇 仍然只扯护甲，
 * 只有 PlantMagnetMine 换成「把目标整只拖进本格 -> 接触引爆」。
 * 拖拽只负责搬位置，伤害 / 音效 / 唏噗特效全部交给土豆雷原有的
 * plant_try_explosion() 接触判定，避免出现第二份爆炸口径。 */
#define MAGNET_MINE_PULL_SEC     0.40f   /* 单次拖拽最长时长（按实际距离线性插值） */
#define MAGNET_MINE_PULL_SPEED  420.0f   /* 拖拽下限速度（世界单位/秒） */
#define MAGNET_MINE_RETRY_SEC     0.35f  /* 目标丢失后的重新索敌间隔 */
/* v208（维护者 2026-11-10）：一次最多同时吸 4 只。
 * 4 只都落到本格中心附近（按索引做横向错位，避免完全重叠），
 * 引爆仍走土豆雷原有的单格窗口，所以「一吸多连爆」不需要第二套伤害口径。 */
#define MAGNET_MINE_MAX_TARGETS      4
/* v208（维护者 2026-11-10）：雪花寒冰菇的冰豌豆雨波数 = 原来的 1/3（25 -> 8），
 * 波间隔同步 ×3，整段雨的总时长保持不变。 */
#define SNOWSHROOM_WAVES             8
#define MAGNET_MINE_PULL_SPREAD_PX  14.0f

#define IMPACT_WARM_TILE 74
#define IMPACT_SPLASH            40     /* ImpactVisual.kind；20~26/30~35 已占用 */
#define WATER_SPLASH_FRAMES      40
#define WATER_SPLASH_SEC         (40.0f / 54.0f)
/* 水花画布左上角相对「入水点」，美术像素。推导：
 * 原作 CreateSplash() 把特效节点放在 shadowSprite 上 20 单位，
 * 精灵 offset=(-50,-40)，烘出的画布原点在 (3,1) → (-50-3, -20-40-1)
 * v193f：维护者实战对位，整体再下移 28px（-61 → -33）。 */
#define WATER_SPLASH_DX          (-53.0f)
#define WATER_SPLASH_DY          (-33.0f)
#define WATER_SPLASH_W           107.0f
#define WATER_SPLASH_H           76.0f

#define WATERLINE_FRAMES         4
/* 原作 timeScale=0.5：4 帧 @30fps ×0.5 → 每 0.267s 循环一次 */
#define WATERLINE_TIME_SCALE     0.5f
#define WATERLINE_W              62.0f
#define WATERLINE_H              18.0f
/* v193f：水面泡沫带横向再右移 12px（维护者按实战对位量出来的）。 */
#define WATERLINE_DX             12.0f

/* ---- 寒冰菇类植物的全屏冰蓝闪烁（v191）--------------------------------
 * 用户要求：把毁灭菇那套「全屏染色 + 震屏」同样给寒冰菇类用，色相改蓝。
 * 时长与毁灭菇一致（0.5s 线性衰减），浓度峰值也一致，只有颜色不同，
 * 这样两族植物在同一局的观感分量相同。
 * 只有**寒冰菇类植物本体**（pb_is_freezer 那一族：寒冰菇 / 冰菇王 /
 * 寒光菇 / 雪花寒冰菇）触发；寒冰炮落点、冰壳亡语、寒光土豆雷这些
 * 顺带调 CreateColdEffect 的也闪，但寒冰炮是弱化版（见 COLD_FLASH_WEAK）。 */
#define COLD_FLASH_SEC             0.5f
/* 寒冰炮落点的染色峰值系数：标准的一半（用户 2026-11-10）。
 * 炮是常规输出手段、一局里要打几十发，满强度闪屏会糊脸。 */
#define COLD_FLASH_WEAK            0.5f

/* ---- 深寒 / 植物冷冻体系（用户 2026-11-11）----------------------------
 * 强冷冻 cold_t：攻速 x0.5；弱冷冻 cold_weak_t：攻速 x0.75。
 * 两段按顺序走完，不并行计时（cold_t 归零后才轮到 cold_weak_t）。
 * freeze 是「完全静止」，优先级最高：冻结期间 plant_update_one 会早退，
 * 计时器不动，所以寒冰菇王的「冻结 1s -> 强冷冻 20s -> 弱冷冻 10s」
 * 天然就是依次发生，不需要额外状态机。
 * 「深寒!!」拟声字与核爆「轰隆!!」同参数（字号 159 / 抖动 0.05s /
 * 总时长 1.05s），见 battle_render.c 的 DOOM_TXT_SEC。 */
#define DEEP_COLD_TXT_SEC          1.05f
#define PLANT_COLD_SLOW_MULT       0.5f
#define PLANT_COLD_WEAK_SLOW_MULT  0.75f

/* ---------------- 阳光（原作 TowerDefenseSunBase） ----------------
 *
 * 原作阳光**不区分大小贴图**：自始至终同一个 Idle 动画，靠「价值」缩放。
 * TowerDefenseSunBase.InitCore()：
 *     float num = Mathf.Abs((float)_sunNum / 25f);
 *     if (num > 2f) num = 2f;              // 封顶 2 倍
 *     sprite.Scale = num * 0.25f;          // 出现瞬间只有 1/4
 *     Tween(scale -> num, 0.1s);           // 0.1 秒放大到位
 * 所以：25 阳光 = 1.0 倍，50 阳光 = 2.0 倍（最常见），15 阳光 = 0.6 倍。 */

/* 基准价值。外观缩放 = value / SUN_BASE_VALUE（再按 SUN_MAX_SCALE 封顶）。
 * 用点：sun_visual_scale()（battle_common.c），渲染与点击判定共用。 */
#define SUN_BASE_VALUE 25

/* 外观缩放上限（原作 `if (num > 2f) num = 2f`；项目要求 2026-11-07 放宽到 2.2）。
 * 用点：sun_visual_scale()。50 及以上面值的阳光一律封顶到此值。 */
#define SUN_MAX_SCALE 2.2f

/* 全局视觉放大系数（项目要求 2026-11-07）：所有阳光外观统一放大 80%。
 * 25 面值 = 1.8 倍（精确）、50 及以上被 SUN_MAX_SCALE 封顶到 2.2、
 * 15 面值 = 15/25 × 1.8 = 1.08 倍（≈1）。公式是线性的，无法让 15/25/50
 * 三点同时精确命中 1.0/1.8/2.2，这里优先保证 25 面值精确 = 1.8。
 * 只影响外观与点击命中范围（两者共用 sun_visual_scale），不改任何阳光的面值。 */
#define SUN_VISUAL_BOOST 1.8f

/* 天空阳光面值上限（项目要求 2026-11-07）：还原原版 PvZ 的 25。杂交版多数关
 * spawnNum=50，一律封顶到此值（见 battle_world_update_sky），与向日葵同值同大小。 */
#define SKY_SUN_VALUE 25

/* 出现动画：0.25 倍 -> 目标倍率，耗时 0.1 秒（原作 Tween 时长）。 */
#define SUN_POP_IN_START 0.25f
#define SUN_POP_IN_SEC   0.1f

/* 阳光落地后存在时长（秒），最后 SUN_FADE_SEC 秒线性淡出。
 * 用点：battle_world.c（spawn 时置初值）、battle_render.c（算年龄/淡出）。 */
#define SUN_LIFETIME_SEC 12.0f
#define SUN_FADE_SEC     1.5f

/* v215：商店「自动收集阳光」的**全局**节奏（秒）。旧行为是每枚阳光各自在
 * 生成 0.5 秒后就飞向卡槽，等于全图秒收；改成整场共用一个倒计时，每隔
 * SUN_AUTO_SEC 只拉走一枚，而且只从**已落地**的阳光里挑。
 * v275（维护者 2026-11-14）：「每十秒才会帮忙自动收集一次」，6 -> 10 秒。
 * 收走一枚才置这个冷却；场上没阳光时不空转，一旦有落地阳光立刻收第一枚。
 * 用点：battle_world.c::battle_world_update_pickups()。 */
#define SUN_AUTO_SEC     10.0f

/* 1 倍阳光的贴图边长（世界单位）。贴图内容占画布约 86%（见
 * tools/export_sun_sprite.py 的裁剪窗），所以 80 换算到屏幕约 62px，
 * 与一格草坪（CELL_W=80）基本齐宽，和原作手感一致。 */
#define SUN_VIS_SIZE 80.0f

/* 阳光脉动动画的播放帧率。贴图是 16 帧横条（render.h 的 SUN_FRAMES），
 * 原作 61 帧 / 60fps ≈ 1.017 秒一轮；16 帧配 16fps 刚好一轮一秒，
 * 抽帧后周期不变，只降低采样率。 */
#define SUN_ANIM_FPS 16.0f


/* 植物类型：下标 1..TD_PLANT_COUNT 对应 TD_PLANTS[] */
enum {
	P_NONE = 0,
	P_KIND_COUNT = TD_PLANT_COUNT + 1
};

/* ---- 格子槽位（照抄 TowerDefenseCellInstance 的 slot 字典）----
 *
 * 原作每个格子按 PLANTGRIDTYPE 分槽：
 *   Init() 对 cell.gridType 里每个类型建一个空槽；
 *   植物按自己的 plantGridType 占用对应类型的槽；
 *   同类型槽已被占用 -> CanPacketPlant 返回 false（异类槽则可共存）。
 *
 * 这就是「同类互斥、异类共存」的机制来源。
 * 移植版保留 6 种实际用到的槽位。
 */
#define TD_SLOT_GROUND   0   /* 地面植物（豌豆/坚果/射手…） */
#define TD_SLOT_AIR      1   /* 漂浮植物（咖啡豆/咖啡伞…） */
#define TD_SLOT_POT      2   /* 花盆类（PlantPot 等，gridOverrideType=6） */
#define TD_SLOT_LILYPAD  3   /* 莲叶类（PlantLilyPad 等，gridOverrideType=5） */
#define TD_SLOT_WATER    4   /* 水生植物（睡莲/海蘑菇/缠绕水草…） */
#define TD_SLOT_SURROUND 5   /* 保护类（南瓜系列，plantGridType=[7]） */
#define TD_SLOT_RELIFE   6   /* 生命重塑者（v378：独立浮层，无视地形/门禁/占位） */
#define TD_SLOT_COUNT    7

/* ---- 植物绘制层次（底 -> 顶）----
 *
 * 注意：槽位号是「占位 / 互斥」用的，**不是图层号**。
 * 槽位编号顺序是 GROUND(0) AIR(1) POT(2) LILYPAD(3) WATER(4) SURROUND(5)，
 * 照它画会把花盆 / 猫砂盆盖在种在盆里的植物身上，悬浮豆也会被花盆压住。
 *
 * 真正的层次（定义在 battle_render_order.c，唯一一份）：
 *   莲叶 -> 花盆/猫砂盆 -> 水生 -> 普通植物 -> 南瓜壳 -> 悬浮类
 *
 * 渲染按正向遍历，铲子判定（同格挖哪一株）按逆序取第一个，
 * 二者共用这张表，保证「看到的」和「挖掉的」永远是同一株。
 */
extern const int BAT_PLANT_DRAW_LAYER[TD_SLOT_COUNT];

typedef struct {
	int type;
	float hp, max_hp;
	float fire_timer;
	float sun_timer;
	/* 产阳光的「首产延迟」是否已经初始化（v73）。
	 *
	 * 杂交版口径：大部份阳光植物种下后第 5 秒产出第一颗阳光，
	 * 之后才按整 interval 循环。实现方式是种下后第一帧把 sun_timer
	 * **预置**成 interval-5 作为「已过时间」，所以第一颗落在第 5 秒。 */
	int   sun_seeded;
	/* v167 产阳光前导辉光相位（用户 2026-11-09）：阳光植物在真正吐阳光前
	 * 的 SUN_GLOW_LEAD 秒内，sun_glow_t 从 0 线性爬到 1（出阳光那一帧恰好=1），
	 * 出完归零、下一轮再爬。渲染层拿它做「比铲子高光更黄更亮、左上打光、
	 * 外边缘辉光」的预产提示（battle_render.c::sun_glow_level）。 */
	float sun_glow_t;
	float burst_timer;
	int   burst_left;
	float melee_timer;  /* 近战/范围攻击计时（AttackComponent） */
	/* ---- 特殊机制计时（v19）----
	 * 这些机制在原作里各自是独立组件（BloverComponent / CannonComponent /
	 * MagnetComponent / ChomperComponent），组件内部都有自己的计时器，
	 * 所以不能共用 fire_timer（会和射击分支互相清零）。 */
	float act_timer;    /* 一次性/长冷却机制：三叶草起手、加农炮装填、清墓碑 */
	int   act_done;     /* 一次性机制是否已触发（三叶草只吹一次） */
	/* 加农炮点地后锁定目标，等 Fire 动画的原版 fire 事件再生成炮弹。 */
	int   cannon_pending;
	int   cannon_target_row, cannon_target_col;
	/* v170：像素落点（与格子解耦）。cannon_target_px=1 时用这组屏幕坐标建弹，
	 * 否则回退到 (cannon_target_row, cannon_target_col) 的格心。 */
	float cannon_target_x, cannon_target_y;
	int   cannon_target_px;
	/* v162 手动开炮「待发射」呼吸高光相位：装填满且未被冻结时按 dt 累加，
	 * 其余情况清零。渲染层拿它算 1-cos 亮度曲线（battle_render.c::
	 * cannon_glow_tint），刚打好那一帧从 0 起，所以是渐亮而不是突然一亮。 */
	float cannon_glow_t;
	float magnet_timer; /* 磁力吸铁器的索敌间隔计时 */
	/* v171：吸到铁器后的「挂在身上」剩余秒数。原作 MagnetComponent
	 * breakDownTime=15s：这段时间内 breakDownArmor 非空，CanArmorDrawImmediate
	 * 直接返回 false，不能再吸第二件；计时归零才碎掉并恢复索敌。 */
	float magnet_hold;
	/* v197 磁力土豆雷：正在被拖向自己的僵尸 + 剩余拖拽秒数。
	 * magnet_pull_t > 0 期间每帧把目标 x 往本格中心插值（跨行的直接
	 * 对齐到本行），归零那一刻目标已经落在格心，随后同一帧的
	 * plant_try_explosion() 接触判定就会引爆，不需要另开一条伤害通道。
	 * 其它磁力植物恒为 0，仍走 magnet_timer / magnet_hold 那套扯护甲逻辑。 */
	/* ---- v208 海草系（缠绕海草 / 魅惑海草）拽住一只僵尸往下拖的计时与目标 ----
	 * kelp_t > 0 = 正在拖拽（到 0 时秒杀目标；魅惑海草另外在原地生成一只
	 * 被魅惑的骷髅；两株都在结算后自毁）；kelp_target 0 表示还没抓到东西。 */
	float kelp_t;
	ZombieHandle kelp_target;
	float magnet_pull_t;
	/* v208：最多同时拖 4 只（维护者 2026-11-10「一个范围内有多个磁力单位，
	 * 会把最多四个单位同时吸过来自爆」）。0 号位是首个目标，其余按需要填。 */
	ZombieHandle magnet_pull_target[MAGNET_MINE_MAX_TARGETS];
	/* ---- v222 魅惑菇丛（PlantHypnoPatch）的「记录 + 召唤」-----------------
	 * 原作 TowerDefensePlantHypnoPatch.AttackDeal("Eat")：
	 *   每只**新**被魅惑的啃食者让 eatTime++，并记下其中血最厚的那个的
	 *   spawnPacket；eatTime >= 3 -> Destroy()。
	 * IdleProcessing 里 eatTime > 0 时每 30 秒按 spawnPacket 在原位召唤一只
	 * （Hypnoses() 后 walkAfterSpawn）。
	 *   patch_eat     已记录（魅惑）的僵尸数
	 *   patch_packet  记下的僵尸类型下标（TD_ZOMBIES 下标，0 = 还没记录）
	 *   patch_hp      记录时用于比较的 max_hp
	 *   patch_spawn_t 召唤计时（秒） */
	int   patch_eat;
	int   patch_packet;
	float patch_hp;
	float patch_spawn_t;
	int   magnet_pull_count;
	/* v122 吸金磁的吸币冷却（原作 MagnetCoinComponent.timer）：
	 * 满 COIN_MAGNET_TIME 才能吸一次，吸完清零重新计时；与 magnet_timer
	 * （吸铁镐/护甲磁力）是两套独立组件，不能共用。 */
	float coin_magnet_timer;
	float chew_timer;   /* 大嘴花咀嚼剩余时间（>0 时不能再咬） */
	int bite_pending;   /* Bite 动画进行中，目标由代际句柄锁定 */
	ZombieHandle bite_target;
	/* v193c：三叶大嘴花的第二段动作。咀嚼 30 秒结束后播 Swallow，
	 * 它的第 15 帧才是原作 AnimeEvent("blow") —— 也就是吹风真正的触发点。
	 * 置 1 后由 plant_update_blow_pending() 按动作时钟跨帧触发一次。 */
	int blow_pending;
	int roll_pending;   /* WallnutSquash Roll 动画播放完后再移除本体 */
	float patch_timer;  /* 火焰南瓜壳：周期区域火焰的间隔计时（staticTime=1.5） */
	float haste;        /* >0 = 加速增益剩余秒数（魔法石坚果的咖啡 buff，攻速 x3） */
	float attack_slow_t; /* v172 僵王博士脉冲：>0 = 攻速减半剩余秒数（原作
	                      *   AttackSpeedDown.timeScaleValue=0.5 / time=15.0）。
	                      *   battle_plants.c 的火力计时按 0.5 倍推进，见
	                      *   plant_fire_rate_mult()。spawn/memset 归零。 */

	/* ---- 三叶草刺雨（v35）----
	 * 原作 BloverComponent.SpawnProjectileWaves：
	 *   waveCount = projectileRowNum = 20 波，波间 projectileBatchInterval=0.1s，
	 *   每波对每一行各发一枚 Spike。rain_left = 剩余波数（0 = 无刺雨）。 */
	float rain_timer;   /* 距下一波的剩余秒数 */
	int   rain_left;    /* 剩余 tick 数（= 当前行总波数，逐帧递减） */
	/* ---- v188 纺锤形刺雨 ------------------------------------------------
	 * 原作为「每波对每一行各发一枚、共 20 波」的齐射；现改为按行错峰：
	 *   home 行 12±2 波，最远行 4±2 波，中间按距离线性插值；
	 *   行 rr 的发射窗口 = [d, d + waves(rr))，d = |rr - home|；
	 *   当前行先起风 -> 逐行扩散 -> 远行先停 -> 当前行最后停。
	 * rain_seed 在起风时抽一次，保证每行 ±1~2 波抖动跨帧稳定。 */
	int   rain_tick;    /* 已发 tick（0-based） */
	int   rain_total;   /* 总 tick = 当前行波数（不随 rain_left 递减） */
	unsigned rain_seed; /* 每行波数抖动的确定性种子 */
	/* ---- Z 系列植物（v87 起不再只有僵尸坚果）----
	 * 原作 TowerDefensePlant*Z.cs 的 CharacterTimerComponent：
	 * timerDictionary={"Spawn":25.0} —— 每 25 秒在脚下生成一只对应
	 * 僵尸 + Hypnoses()（阵营翻成友军）+ Rise(2.5 出土)。
	 * 具体映射见 plant_behavior.c 的 ALLY_SPAWN_DEFS。 */
	float spawn_timer;  /* 距下次生成友方僵尸的剩余秒数 */
	/* ---- 忧郁菇家族的多段攻击（v22）----
	 * 原作 Attack() 实例化 TowerDefenseProjectileEffectGroom：
	 *   num=4（爆 4 下）、Timer=0.2s、每次 CreateExplode(1.5 格, Hurt 20)
	 * 所以一次「攻击」其实是一串 4 段伤害，需要跨帧推进。 */
	int   splat_left;   /* 本轮还剩几下没结算 */
	float splat_timer;  /* 距下一下的剩余秒数 */
	/* v215 起黄油忧郁菇改成「每只僵尸独立判定」（见
	 * battle_plants.c::melee_apply_butter），不再由一次攻击的抽签结果
	 * 决定整片。字段保留只为兼容既有存档布局，运行时恒 0、无消费者。 */
	int   butter_roll;

	/* ---- 地刺的踩踏伤害计时（v23）----
	 * 原作每株地刺自带 AttackComponent：每 attackInterval 对脚下
	 * 73x33 判定框内的全部僵尸 AttackAllFlag(20, 2)。
	 *   PlantCorntrop  玉米地刺  1.5s
	 *   PlantPotSpike  地刺花盆  1.0s
	 *   PlantSpikeRock 地刺王    0.75s
	 * 独立计时，避免和 melee_timer（忧郁菇 4 连爆）互相清零。 */
	float spike_timer;

	/* ---- 土豆雷的上膛状态（v25）----
	 * 原作 PotatoComponent：readyTime（15 秒）走完后 isCharge = true，
	 * 此后 ProtectsFromBites = true —— 僵尸**不能把它当啃食目标**，
	 * 只能继续往前走，踩进接触框才被炸。
	 * 未上膛期间它只是一株 300 血的普通植物，被啃 3 秒就没了。
	 *
	 *   arm_timer > 0 : 还在上膛倒计时
	 *   armed     = 1 : 已上膛（可引爆 / 不可被啃 / 不可被碾压）
	 * 非土豆雷 armed 恒为 1，arm_timer 恒为 0。 */
	float arm_timer;
	int   armed;
	/* v303 全息系列新增两枚（其余植物恒 0，槽位复用 memset 一并归零）：
	 *   holo_life   全息卡牌投影已存活秒数，满 CARDLESS_LIFE_SEC 自毁；
	 *               v314c 起借给 Cupid 计 CUPID_LIFE_SEC 秒（两株不会同体）；
	 *   holo_beam_t 全息激光坚果的光束视觉剩余秒数（近战结算那一帧置 0.32）。 */
	float holo_life;
	float holo_beam_t;
	/* v304 全息激光坚果的躺倒自复活（原作 WallnutQX 的 isDowned 状态机）：
	 *   holo_down   0=正常 1=Down 塌缩中 2=DownIdle 只剩底座 3=Up 重新投影
	 *   holo_down_t DownIdle 剩余秒数（进 DownIdle 时置 HOLO_REVIVE_SEC） */
	int   holo_down;
	float holo_down_t;
	/* v306：已经重新投影过几次（0 起）。到 HOLO_REVIVE_MAX 之后血量归零
	 * 就走正常 plant_destroy，不再拦截。
	 * 新增字段会让旧战斗内存档作废 —— battle_checkpoint.c 有
	 * sizeof(Game) 校验，属安全降级，不会错位读取。 */
	int   holo_revive;

	/* ---- 灰烬型自爆引信（v66）----
	 * 樱桃炸弹/辣椒这类「种下就不再管」的植物没有索敌：落地后播一段
	 * 爆炸动画，播完无条件结算伤害，炸的是以自身格为中心的 3x3。
	 * explode_timer 在种植时置为 pb_explode_fuse()：有动画时立即启动
     * 动画并在结束时结算；无动画时以该时长作为倒计时。
	 *   0 = 不是自爆型（地雷走 arm_timer/armed，亡语型被啃才炸）。 */
	float explode_timer;

	int row, col;
	int used;
	int floating;   /* 1 = 漂浮植物（TD_AF_FLOAT），绘制锚点上移 */
	int slot;       /* 占用哪个槽位（TD_SLOT_*），用于同格多植物共存 */
	int shield;     /* 护盾植物类型（TD_AF_SHIELD）；0 = 不是护盾
	                 * 该格可同时容纳「护盾 + 被保护植物」 */
	float shield_hp;  /* 保留按帧 DPS 的小数伤害 */

	/* ---- 成长（GrowUpComponent）----
	 * 原作 8 株挂了这个组件，growUpTime 一律 60s，到点 OnGrow(reach=0)
	 * 一次性切数值（不是逐级累加）：
	 *   产量 15/25 -> 25/50（阳光菇 / 双子 / 辣椒菇 / VIP 坚果）
	 *   飞弹伤害 20 -> 40（阳光胆小菇；**v256 起维护者要求降回 20**，
	 *     即成长只换产量/体型，弹伤与幼体一致）
	 *   生命 +4000（VIP 坚果）
	 *   grow_timer : 已累计的成长秒数
	 *   grown      : 1 = 已成长；切换只做一次
	 *   grow_anim  : 成长动画已播放秒数（原作 growTweenDuration=1.0s 补间）
	 * 不成长的植物 grown 恒为 0，各消费点先看这一位，不成长就没有额外开销。 */
	float grow_timer;
	int   grown;
	float grow_anim;
	/* ---- 植物冻结（v65）----
	 * 寒冰菇冰车僵尸计时自爆后全场冻结植物 3 秒（EventForzen.time=3.0）。
	 * freeze > 0 时植物暂停攻击/射击（只递减计时，不动作）。 */
	float freeze;
	/* v175：本株植物已「认领」的最近一次强冰冻事件序号。
	 * 海洋星/海冰菇用它在 5 秒窗口内把每个冻结事件只算一次连发；
	 * 寒冰磁力菇用它把「全场冰冻→充能就绪」也只触发一次。 */
	int   freeze_claimed_seq;
	/* ---- 深寒 / 冷冻体系（用户 2026-11-11）----
	 * cold_t      = 强冷冻剩余秒数，攻速 x0.5；
	 * cold_weak_t = 弱冷冻剩余秒数，攻速 x0.75。
	 * 施加时两段可同时写入，plant_update_timers 只在 cold_t 归零后
	 * 才递减 cold_weak_t，天然实现「强 -> 弱」按顺序转化。
	 * 免疫名单由 pb_deep_cold_immune() 按中文名判定；带「冰」的植物
	 * 两条状态都不挂，且连友军伤害一起免。
	 * battle_start 的 memset / 槽位复用会一并清零，无需额外初始化。 */
	float cold_t;
	float cold_weak_t;
	/* v340 烈焰毁灭菇的「冷冻免疫」窗口（秒）。
	 * 爆炸时给全场己方植物挂 PLANT_COLD_GUARD_SEC（5s）；窗口内任何来源的
	 * 减速 / 冰冻都不落在植物身上 —— 施加侧逐入口过
	 * plant_cold_guard_active()，plant_update_pre 里还有一层兜底清零。
	 * 与 pb_freeze_immune() 的永久名单分开：那个按种类免疫，
	 * 这个按时间免疫，且不豁免任何伤害。0 = 无免疫。 */
	float cold_guard_t;
    float night_frost_t; /* Positive countdown, negative state, zero inactive. */
    float night_frost_damage_t;
    float local_frost_t; /* Cold aura exposure, independent of weather and sleep. */
#define NIGHT_FROST_SEC 3.0f
#define NIGHT_FROST_FROZEN (-1.0f)
#define NIGHT_FROST_WARMED (-2.0f)
	float visual_time; /* 植物动画时间；冻结时暂停，槽位复用时清零。 */
	PlantVisualAction visual_action; /* 表现时间线，玩法仍由原有攻击逻辑驱动。 */
    /* v308 蹦极窝瓜（PlantBungiSquash）的空中时序。
     * 玩法侧在 battle_plants.c::bungi_squash_update()，视觉侧在
     * battle_render.c::plant_visual_pose()。两处必须同源，常量放这里：
     *   FALL 空投下落，位置按 (1-k^2) 从 600 世界单位高处收敛到地面；
     *   RISE 砸完被绳子拉回，位置按 k^2 从地面加速升回 600 高度后自毁。
     * 两个时长都没有原作依据（原作是物理自由落体 + 召唤演出），按手感取。 */
#define BUNGI_SQUASH_FALL_SEC 0.6f
#define BUNGI_SQUASH_RISE_SEC 0.8f

    /* Squash sequence: acquire -> look -> leap -> land -> cleanup. */
    int squash_phase;
    union {
        float squash_elapsed;
        float umbrella_reflect_t; /* Positive windup, negative active window. */
    };
    float squash_target_x;
    ZombieHandle squash_target;

	/* ---- 爆炸演出（v90）----
	 * 灰烬型自爆（樱桃/辣椒/毁灭菇）引信走完后，原作先播 Explode 动画、
	 * 播完才结算伤害并消失。exploding=1 表示正处于这段演出，期间跳过
	 * 普通攻击/产阳光，只推进 visual_action；播完由 update 结算。 */
	int exploding;
	/* ---- v92 模仿者变身 ----
	 * 模仿卡种下时先是一株模仿者（type=PlantLmitater）：
	 *   imitater_target > 0  正在等待变身，目标是这个 type
	 *   imitater_timer       已等待秒数，到点后换成目标并置 gray
	 *   imitater_gray = 1    变身后按灰色绘制（v135 起走运行时降饱和滤镜，
	 *                        S=0 / L、H、A 不变；不再依赖每株一份的灰页 PNG）
	 * 变身完成后 target 归零，之后完全走目标植物的普通逻辑。 */
	int imitater_target;
	float imitater_timer;
	int imitater_gray;
	/* ---- v125 亡语接替阶段（装甲高坚果）----
	 * 原作 TowerDefensePlantTallnutArmed 用 dieNum 记录「碎到第几段」：
	 * 0 = 完好 8000 血，1 = 6000，2 = 4000，3 = 2000 且不再接替。
	 * 亡语里生成的新株由 DeathRespawn.stage 带过来；其余植物恒 0。 */
	int die_stage;
	/* ---- v126 雪雨波间隔 ----
	 * 雪花寒冰菇原来是固定 0.3s 一波，满屏整齐网格。原作每波是独立随机的，
	 * 这里存「下一波的间隔秒数」（0.18~0.42）。其它植物恒 0。 */
	float burst_next;
	/* ---- v127 睡眠（原作 SleepComponent 的 "Sleep" Buff）------------------
	 * TowerDefenseCharacter.WakeUp() = buff.DeleteBuff("Sleep") + instance.wakeUp。
	 * 移植版把它压成一位：白天关卡里名单内蘑菇落位即 asleep=1，完全静止，
	 * 不会自行递减。v130 收口后，场上唯一清 0 的入口是 plant_wake_one()；
	 * v131 把唤醒者扩到反编译里全部 16 个带 WakeUp() 的植物（3 个 v127
	 * 既有挂点 + 13 个 WAKE_SOURCES[] 表驱动），表外没有任何东西能唤醒。
	 * 金卡是「新株落位不入睡」，不作用于已有角色。
	 * 名单来自 pck 中带 sleep 动画的 24 个植物资源（pb_sleeps_at_day）。 */
	int asleep;
	/* ---- v152 催眠沉睡（催眠蹦极僵尸抓取）--------------------------------
	 * 和上面的 asleep 分开记：asleep 是「白天蘑菇」那套，咖啡豆等 16 个
	 * 唤醒源能清掉；催眠是**永久**沉睡（原作描述「无论是不是蘑菇」），
	 * 咖啡豆也唤不醒，只有被偷走（Destroy）才结束。
	 * plant_update_one 里与 asleep 一起早退，plant_wake_one 直接无视。 */
	int hypno_sleep;
	/* ---- v128 唤醒演出（SleepComponent.PlayWakeTween）------------------
	 * SleepComponentDefinition 默认 wakeSquashAmount=0.25 /
	 * wakeStretchAmount=0.10 / wakeStepDuration=0.25（三段共 0.75s）。
	 * 0 = 无演出；由 plant_wake_one() 在「睡 -> 醒」那一刻置位，
	 * plant_update_one() 每帧递减，渲染层读系数做纵向压扁/拉伸。 */
	float wake_t;

	/* ---- v214 骄阳豌豆射手（PlantSunPeashooter）的吸收式唤醒 -----------
	 * 种下即睡；只有「天上掉的阳光」落地后 / 同格骄阳睡莲 / 附近小猫向日葵的
	 * 环绕小向日葵，才在 1 秒延迟后吸收并清醒（详见 battle_plants.c::
	 * sunpea_wake_tick）。咖啡豆等既有唤醒源仍直接 plant_wake_one()，无延迟。
	 *   sunwake_t    >0 = 已锁定唤醒源、倒计时中（秒）
	 *   sunwake_sun  锁定中的阳光池下标 + 1；0 = 无
	 *   sunwake_mote 锁定中的萤火虫 / 阳光孢子（Bullet.mote）池下标 + 1；0 = 无
	 * v297：锁定期内被认领的 mote 由 sunpea_wake_tick 拉向本植物胸口，
	 * mote_behavior / mote_pool 见 battle_plant_mote_claimed() 会让开位置，
	 * 于是有完整一段「飞到植物身上再唤醒」的演出，而不是到点凭空消失。 */
	float sunwake_t;
	int   sunwake_sun;
	int   sunwake_mote;
    uint64_t mote_identity;
    uint64_t sunwake_mote_generation;

	/* ---- v163 朝向 ----
	 * 0 = 朝右（默认，现有全部行为不变），1 = 朝左（水平镜像）。
	 * 烘焙页只有朝右一套，镜像由 plant_sprite 的顶点绘制完成。
	 * 战斗里目前没有任何逻辑置 1 —— 被魅惑/反向进场这类玩法以后只改这一位，
	 * 渲染层不用再动。 */
	int facing_left;
	/* 受击闪亮剩余秒数（battle_hit_flash.h）。plant_apply_damage() 置位，
	 * plant_update_one() 每帧递减，渲染层与铲子高光共用加法混合。
	 * battle_start 的 memset / 槽位复用都会清零。 */
	float hit_flash_t;
	/* ---- v215 生命重塑者（PlantRelife）-------------------------------
	 * 同格植物回收 + 返还阳光从「爆炸结算那一刻」提前到死亡动画结束前
	 * 1 秒（动画中段）触发；这一位保证整次演出只回收一次，避免亡语
	 * 新生成的植物被二次回收。其余植物恒 0。 */
	int relife_recycled;
	/* v198 搭梯（原作 TowerDefenseItemLadder）：扶梯僵尸把这株防御植物架上梯子，
	 * 之后的僵尸经过这一格不再啃它、直接越过（`zombie_find_plant` 跳过）。
	 * 0 = 没梯子。植物被铲/被吃/被替换时随 memset 一起清 0。 */
	int ladder;

	/* ---- v256 胆小（原作 ScaredComponent，只作用于胆小菇 / 阳光胆小菇）----
	 * 状态机（scared_state）：
	 *   0 = 正常：能开火、能成长
	 *   1 = 胆小中：趴下不动，开火与成长组件整体停用（原作
	 *       CaptureAndDisableControlledComponents 把 character.fire /
	 *       character.grow_up 的 alive 置 false）
	 *   2 = 起身中：Grow 一次性动画还在播，播完才回 0 并恢复开火
	 * 判定范围来自 pck 的 ScaredyShroomDefinition.res：scareShape 是
	 * RectangleShape2D 134x144、无 LocalTransform 偏移，即「以植株为心、
	 * 水平 ±67 世界单位（CELL_W=80，约 ±0.84 格）、同行的矩形」。
	 * scared_t 是进入当前状态后的累计秒数：胆小中用它驱动躲藏循环页的相位，
	 * 起身中用它判断 Grow 动画是否播完。
	 * 非胆小菇恒 0（plant_update_scaredy 一开始就按类型早退）。 */
	int   scared_state;
	float scared_t;

	/* ---- v301 魔法系（第 10 章）专属状态 -------------------------------
	 * 这一组字段只被对应那一两株消费，其余植物恒 0（memset 后天然成立）。
	 *
	 * 为什么可以往 Plant 末尾加字段：battle_checkpoint.c 的存档头写了
	 * `game_size = sizeof(Game)`，读档时逐字节比对，布局一变旧断点档直接
	 * 作废（返回失败、不读入），**不会错位读**。v246 那条「严禁加字段」的
	 * 注释是为了保旧档可用，本轮维护者要求补齐机制，接受一次旧档失效。
	 *
	 *   elf_life  精灵小喷菇 / 精灵胆小菇：剩余寿命秒数（原作 50s）
	 *   guard_hp  坚果护卫：整数部分是可用层数，小数部分是下一层充能。
	 *   wizard_t  巫师南瓜：下一轮「三连变形魔法」倒计时（原作 20s）
	 *   root_t    魔法树根的加速增益剩余秒数（×2 攻速 30s） */
	float elf_life;
	float guard_hp;
	float wizard_t;
	float root_t;

	/* ---- v307 魔法海蘑菇 / 荧光魅惑菇 -----------------------------------
	 * 两株的玩法都不在数据表字段里，是组件层代码：
	 *
	 *   sea_t    魔法海蘑菇（PlantSeaShroomMagic）下一发「封印泡泡」
	 *            MagicBubbleSeal 的倒计时。原作 TimerComponent.Run("Seal",10.0)
	 *            每 10 秒一轮，Timeout 里若 _sealReady 还是 false 且
	 *            CanFireCheckOnceByName("MagicBubbleSeal") 通过就立即 Fire()
	 *            一次（PrepareProjectile 据此把这一发换成 seal 弹、
	 *            scale 1.0 而不是 0.5），然后 _sealReady 归 false。
	 *            <=0 表示还没初始化，第一次更新时补成 10。
	 *
	 *   flash_n   荧光魅惑菇（PlantHypnoShroomLight）已经发过几枚共鸣闪光。
	 *            原作 MaxFlashNum = 3：每株一辈子最多 3 发
	 *            MagicFlashBall，`CanFireFlash()` 就是 flashNum < 3。
	 *            每「新种下一株荧光魅惑菇」触发一次全场广播，场上每一株
	 *            （含刚种下的这株）各发一枚 —— 也就是说这株植物的火力
	 *            完全来自「同伴数量 × 剩余次数」。 */
	float sea_t;   /* v347 停用：魔法海蘑菇改成开火时概率替换，字段保留不改存档布局 */
	int   flash_n;

	/* ---- v302：光环系（缠绕灯草 / 电磁路灯花）--------------------------
	 * 这两株的玩法都写在 C# 组件的 BatchUpdate 里，数据表 flags 只给了
	 * 近战位，自动生成器抓不到，所以在组件层单独实现（见 battle_plants.c
	 * 的 comp_planternkelp_update / comp_emplantern_update）。
	 *
	 *   aura_timer  光环伤害节拍：缠绕灯草的 3x3 真伤、电磁路灯花的 3x3
	 *               电磁伤害共用这一个倒计时（两株互斥，不会同时消费）。
	 *               两株都在种下当帧就结算第一下（memset 后为 0），与原作
	 *               「电磁 _auraTimer 初值 3.0、种下先等 3 秒」略有出入，
	 *               取一致口径：落位即有意义，避免空站 3 秒像摆件。
	 *   em_next[]   电磁路灯花：两条成对关系各自距下一发放电的剩余秒数
	 *               （0 = 右方同伴，1 = 下方同伴）。原作每对独立 PairState，
	 *               所以这里也是两套，不能合成一个。
	 *   em_active[] 对应那条电流还剩几秒（原作 CurrentDuration = 1.6667s）。
	 *   em_token[]  对应那道电流的命中令牌（配合 Zombie.em_pulse 去重），
	 *               0 = 还没放过电。 */
	float aura_timer;
	float em_next[2];
	float em_active[2];
	unsigned em_token[2];

	/* ---- v310 宝藏树桩（PlantRichwood）--------------------------------
	 * chest_n  本株已吞下的直射弹数（0..CHEST_MAX）；攒满 6 枚立即
	 *          清空并改发一枚宝箱弹（battle_richwood.c）。
	 * chest[]  被吞下那 6 发弹的快照，随宝箱弹一起带走。
	 * 存档影响同 v301/v307：CkptHeader.game_size 逐字节比对，旧断点档
	 * 直接作废但不会错位读；整块 memcpy 序列化，无需改存档代码。 */
	int chest_n;
	ChestStored chest[CHEST_MAX];

	/* 坚果护卫当前挡咬窗口的剩余秒数。 */
	float guard_lethal_cd;

	/* ---- v320 磁力樱桃炸弹（PlantMagnetBomb）--------------------------
	 * 种下当帧把 5x5 内所有携带铁器的僵尸连甲吸到身边 3x3，记下吸到几只；
	 * 引信到点爆炸时每只 +100 伤害（explode_settle 里读，原作无上限）。
	 * 只在这一株上有意义，非磁力樱桃恒 0。
	 * 存档影响同 v301/v307/v310/v332/v349：CkptHeader.game_size 逐字节比对，
	 * 旧断点档直接作废但不会错位读；整块 memcpy 序列化，无需改存档代码。 */
	int magnet_pull_n;

	/* ---- v349 治愈花盆（PlantMedicPot）回血节拍 ----------------------
	 * 原作 TowerDefensePlantMedicPot.cs 用 CharacterTimerComponent"Spawn"
	 * 每 1.0s 结算一轮，组件自带计时器；移植版没有通用计时器对象，
	 * 用一个独立字段记「距下一轮还差多久走过的秒数」，其余机制字段
	 * （act_timer / fire_timer / sun_timer）各有归属，不能借用 ——
	 * 花盆本身只是底座，但同格会存在会开火、会装填的植物。
	 * 非治愈花盆恒 0（comp_medicpot_update 一开始就按类型早退）。
	 * 存档影响同 v301/v307/v310/v332：CkptHeader.game_size 逐字节比对，
	 * 旧断点档直接作废但不会错位读；整块 memcpy 序列化，无需改存档代码。 */
	float medic_t;

	/* ---- v382 禁忌咖啡豆 BuffTabooBean（原作 TowerDefenseCharacterBuffTabooBean）
	 * 禁忌咖啡豆崩解爆炸时给同格每株植物套上：
	 *   time = 35.0，攻速 ×5（character.timeScale *= 5.0），
	 *   产阳光时间流速 ×3（produceTimeScaleValue），
	 *   整帧染深灰 FrameMeshColorMultiplier=(0.359,0.359,0.359)，
	 *   最后 5 秒闪烁（blink），到期 character.Destroy() + CraterCreate()。
	 * taboo_t = 剩余秒数；0 = 无 buff。常数见下方 PLANT_TABOO_*。 */
	float taboo_t;
} Plant;

/* v382 禁忌咖啡豆 BuffTabooBean 常数（逐字段取自 TowerDefenseCharacterBuffTabooBean.cs）。 */
#define PLANT_TABOO_SEC          35.0f
#define PLANT_TABOO_ATTACK_MULT   5.0f
#define PLANT_TABOO_PRODUCE_MULT  3.0f
#define PLANT_TABOO_BLINK_SEC     5.0f
#define PLANT_TABOO_TINT_R        0.359f

/* v340：烈焰毁灭菇爆炸后的 5 秒冷冻免疫窗口。
 * 只判时间，不判植物种类；豁免范围 = freeze / cold_t / cold_weak_t
 * （完全冻结 + 强减速 + 弱减速），不豁免任何伤害。 */
#define PLANT_COLD_GUARD_SEC 5.0f
static inline int plant_cold_guard_active(const Plant *p) {
	return p && p->cold_guard_t > 0.0f;
}

/* 僵尸类型：`type` 是 orig/td_zombie.h 里 TD_ZOMBIE_DEFS[] 的下标。
 * v28 起不再只有「普通/路障/铁桶/巨人/冰车」五种，而是按关卡数据里出现的
 * 全部名字建表（气球、橄榄球、跳跳、矿工、雪橇…），速度/血量/啃食 dps/
 * 是否空中单位全部来自各自的 .res 配置。 */
typedef struct {
	int used;
    uint64_t generation; /* new identity on every reuse of this slot */
	int type;
	int row;
	float x;
	float hp, max_hp;
	float speed;
	/* v-next：原版 PickRandomSpeed() 的**个体**步速系数（≈0.84~1.16）。
	 * 出生时抽一次、生命周期内恒定；独立乘数，不写进 speed 本身，
	 * 这样暴走×3 / 气球落地 / 撑杆跳降速 / 变形等所有重设 speed
	 * 的分支都会自动继承个体差异。0 = 未抽签（兜底按 1.0）。
	 * 见 zombie_walk_policy.h。 */
	float walk_var;
	float anim;
	float slow;
	float weak_freeze; /* v175：弱冰冻剩余秒数（减速 ×WEAK_FREEZE_SLOW_MULT，比 slow 的 ×0.5 弱一半） */
	/* ---- v221 传送猫尾草 10%：被传送的僵尸「渐隐 -> 后退 1.5 格 -> 渐现」----
	 * tp_phase 0 = 不在传送中（memset 后的默认值），1 = 渐隐，2 = 渐现。
	 * 计时/位移在 battle_zombies.c::zombie_try_tp_fade()（渐隐期间独占整帧，
	 * 不走路不啃食），透明度只用于 battle_render.c 压 tint 的 alpha。
	 * 见上方 ZTP_* 常量。 */
	int   tp_phase;
	float tp_t;
	float tp_alpha;
	float pogo_t; /* replaces unused eat_timer: jump movement / landing state */
	int eating;
	float chomp_phase;   /* 啃咬音效锁相：z->anim 在当前「咬合拍」内的相位 */
	/* 砸击攻击计时（有 smash 伤害的僵尸：巨人/车类/袋鼠等）。
	 * 原作 AttackComponent 走「周期砸击」而非持续啃食：
	 *   attackIntervalBase = 1.5s，到点瞬间结算一次 smash 伤害。
	 * v57 起：有独立攻击动画（Smash/Fire clip）的僵尸改由**动画事件帧**
	 * 驱动伤害（见 atk_*），smash_timer 只作为没有攻击动画时的兜底。 */
	float smash_timer;
	/* ---- 攻击动画（v57，巨人砸击）----
	 * 原作 TowerDefenseZombieGargantuarBase.AttackEntered:
	 *   sprite.SetAnimation(attackAnimeClip = "Smash", loop=true)
	 * AnimeEvent("smash") @ 第 21 帧 -> GargantuarSmashComponent.SmashAttack()
	 * 所以节奏是「播一遍 33 帧 @12fps = 2.75s 砸一下」，不是固定 1.5s 轮询。
	 * 之前移植成 smsh_timer>=1.5 直接扣血，导致巨人不播砸击动画、
	 * 而且砸得比原作快一倍。 */
	double atk_t;      /* 攻击动画相位（秒，始终留在 [0, 一遍时长)，播完自动回卷） */
	int   atk_started; /* 1 = 已消费动作入场事件；离开攻击时重置 */
	int   attacking;  /* 1 = 正在播攻击动画（绘制走 ZS_ATTACK） */
	/* v324c：植物头僵尸（僵尸三线豌豆射手等）的开火姿态剩余秒数。
	 * FireComponent 只射弹、不停步，所以不能借 attacking（那会把僵尸钉住）；
	 * 这里只做表现计时：发射帧置满，每帧递减，>0 时绘制走 ZS_PEA_ATTACK。 */
	float pea_atk_t;
	int armor;      /* 1 = 身上有可被磁力吸走的铁器（铁桶/铁门/梯子/头盔）
	                 * 原作 MagnetComponent 会把 armor 从角色身上扯下来，
	                 * 之后角色只剩本体血量 */
	int air;        /* 1 = 空中单位（气球/天使/小鬼云），三叶草直接吹飞出屏，
	                 * 落地植物打不到；collisionFlags 只有 OFF_GROUND 位 */
	/* v181：护甲被打爆的那一帧置 1，由 battle_tick 消费并生成掉落演出。
	 * damage_common() 是纯函数（拿不到 Game），所以这里只留标记。 */
	int   armor_drop_pending;
	float armor_hp; /* 护甲剩余血量：伤害**先扣护甲**，扣光才扣本体。
	                 * 气球僵尸的气球就是一层 40 血的护甲（Balloon.tres），
	                 * 打爆后（armor_hp 归零）从空中落回地面继续走。 */
	int   popped;   /* 1 = 气球已破（ArmorHitpointsEmpty("Balloon") 之后
	                 * collisionFlags=1、maskFlags=9，变回普通地面前进） */
	/* v150：气球破裂演出的剩余时间（秒）。原作 ArmorHitpointsEmpty ->
	 * SetAnimation("Pop") 播一遍再把身体落到地面；旧移植是瞬时切换，
	 * 场上看不出「气球炸了、人掉下来」，只有音效。Pop 条（28 帧 @24fps）
	 * 已经把这段落体做进图里，渲染层只要在这个窗口内播它。
	 * v155：它同时是「破裂演出窗口」—— >0 期间冻结水平位移、不索敌、
	 * 不放割草机，让整套「爆炸 -> 落体 -> 起身」原地放完再继续走。
	 * 归零后所有门禁自动解除，不需要额外的收尾标志。 */
	float balloon_pop_t;
	int   landed_past_lawn; /* v140：气球「飞到行底」才破裂落地的标记。
	                 * 落地时 x 已在 LAWN_LEFT_S 之外、越过全部植物，但
	                 * zombie_col() 把 -0.x 向零截断成 0，会把它算回第 0 列、
	                 * 刚落地就回头啃最左一株。置位后本实体全程不再索敌，
	                 * 只沿原方向走到房子。被对空火力打落的气球不走这条路径，
	                 * 落地后照常啃食。spawn 时 memset 归零；v128 魔术豆整块
	                 * memcpy 存档/复原会连它一起带上。 */
	float freeze;   /* >0 = 被冰冻，剩余秒数（冰菇王/寒光菇/雪花寒冰菇） */
    float night_cold_age;
    float night_cold_limit;
    float night_cold_damage_t;
    float night_arrival_stop_x;
    unsigned char night_frozen;
    unsigned char night_frozen_arrival;
    unsigned char night_fire_dancer;
    unsigned char plant_summoned_ally;
	int   butter;   /* 1 = 已被黄油糊住（锁定标记，配合 butter_time 计时） */
	float butter_time; /* >0 = 黄油定身剩余秒数（原作 BuffButter.time=8.0） */
	float cherry;   /* >0 = 樱桃 buff 剩余秒数（樱桃大喷菇 BuffCherry time=3.0，
	                 * 到期在原地自爆：ExplodeHurt 100，3x3 格波及周围僵尸） */
	int hypno;      /* 1 = 被魅惑：阵营翻到植物方，向右走并打敌方僵尸；
	                 *     不再是植物弹 / 割草机的攻击目标 */
	/* 临时魅惑剩余秒数。魅惑大蒜咬一口翻 HYPNO_GARLIC_SEC 秒，到期自动
	 * 翻回敌方；0 = 永久魅惑（其它魅惑植物）。
	 * v196：0.8s -> 5s（维护者 2026-11-10：「魅惑大蒜魅惑的时间增加到 5 秒」）。 */
	float hypno_t;

	/* ---- 弹射（QQ弹弹大喷菇）----
	 * 原作 TowerDefensePlantSpringFumeShroom.Hit():
	 *   ySpeed = -200 起跳，Tween 2.0s 把 x 推到 x + 2 格，飞行期间 jumpOver。
	 * 移植版用一段线性位移表示，期间不移动、不啃食。 */
	float launch_t;   /* >0 = 弹射中，剩余秒数 */
	float launch_x0;  /* 弹射起点 x */
	float launch_dx;  /* 总位移（+ = 往右，即远离房子） */
	float spring_cd;  /* 弹射免疫剩余时间（同一只 0.5s 内不重复触发） */

	/* ---- 击退（三叶草 BlowBackComponent）----
	 * 原作 BlowBackComponent.BlowBack(num, time)：
	 *   num3 = gridSize.X * num（格宽 × 格数）
	 *   blowBackNum = num3 / time   每秒位移（叠加到僵尸移动上）
	 *   持续 time 秒后自动归零。
	 * 所以不是「瞬移一段距离」，而是「用 time 秒匀速把僵尸推 num3」——
	 * 推 1 格用 0.5 秒是 160 世界单位/秒，明显快于僵尸走路；
	 * 推 0.5 格用 2 秒只有 20 世界单位/秒，几乎推不动。 */
	float push_v;     /* 击退速度（屏幕 px/s，+x = 远离房子） */
	float push_t;     /* >0 = 击退剩余秒数 */

	/* ---- 三叶草 Blow()：吹出屏幕再销毁（v187）---------------------------
	 * 原作 TowerDefenseZombieBalloon.cs:313 Blow():
	 *   HitBoxDestroy();              碰撞盒销毁 -> 不再被索敌 / 伤害 / 啃食
	 *   StartLogicalBlowTween();      1.0s 线性 Tween 把逻辑坐标 +X 推
	 *     (gridSize.Y * gridNum.Y * 2)，TweenCallback 到点才 Destroy()
	 * 旧移植是 z->hp = 0; z->used = 0 当场蒸发，等于全屏秒杀。这里保留实体
	 * 匀速飞出画面，tween 到终点（屏幕右缘之外）才 used = 0。
	 * 飞行期由 zombie_blown_hidden() 在伤害 / 索敌 / 子弹各通道全屏蔽。 */
	int   blowing;    /* 1 = HitBoxDestroy 后正被风推出画面 */
	float blow_t;     /* tween 已进行秒数 [0, ZOMBIE_BLOW_SEC) */
	float blow_x0;    /* tween 起点 x */
	float blow_x1;    /* tween 终点 x（>= battle_offscreen_right_limit()） */

	/* ---- 专属行为（v43，按 TD_ZBF_* 标签分派）----
	 * 撑杆跳 / 跳跳 / 矿工 各自的移动状态，见 battle.c 的僵尸更新分支。 */
	int   zbh;        /* 行为标签缓存（zdef()->behave），0 = 普通僵尸 */
	int   pole_done;  /* 撑杆跳：1 = 已经跳过（jumpOver），之后不再跳、正常啃 */
	int   pole_state; /* 撑杆跳三态（v60）：0=Walk 1=Run 助跑 2=Jump 撑杆跳。
	                   * 原作 TowerDefenseZombiePolevaulter 是显式状态机：
	                   *   Walk() -> jumpOver ? ToWalk : ToRun（出生即进 Run）
	                   *   RunProcessing -> 前方有可攻击植物 -> ToJump
	                   *   Jump 播完 -> x -= 148 -> Walk
	                   * 早先只有 pole_done/pole_jump 两个布尔，走路和撑杆全程
	                   * 共用走路动画，观感就是「不助跑、不撑杆、平移一格」。 */
	float pole_jt;    /* 撑杆跳：跳跃已进行时间（用于落点推进） */
	int   pogo;       /* 跳跳：1 = 还在弹跳杆上（Pogo 护甲未破） */
	float dizziness_t; /* 眩晕剩余秒数；复用原未使用的 pogo_phase 槽，保持存档布局 */
	int   dig;        /* 矿工：0=初始，1=地下，2=钻出/落地/眩晕及其后 */
	float dig_t;      /* 出土后经过时间：Drill 0.75s、Land 1.25s、Dizzy 1.75s */
	int   dig_reversed; /* 自然到达左端后翻身，朝右行走及索敌 */
	int   paper_angry; /* 读报：1 = 报纸护甲已打掉、已进入暴走（速度×3）
	                    * 原作 TowerDefenseZombiePaper：ArmorHitpointsEmpty("Paper")
	                    *   -> ToGasp(喘息) -> AnimeCompleted("Gasp") -> angry=true
	                    *   -> timeScaleInit=3.0（AngryTimeScale）。
	                    * v61：喘息这一段现在真的播了（见 gasp_play），
	                    * paper_angry 表示「喘息放完、已经暴走」。 */
	int   gasp_play;   /* 读报 v61：1 = 正在播 Gasp（报纸刚被撕掉，原地喘气）。
	                    * 这段期间不移动、不啃食，对应原作 Gasp 状态
	                    * （GaspEntered 还把 headSlot.followSlotId 改成 18，
	                    *  让头仰起来；这里没有头骨骼，靠整身 Gasp clip 表现）。 */
	float gasp_t;      /* 读报 v61：Gasp 已播时间（秒），到 frames/fps 收尾 */
	int   imp_thrown;  /* 抛小鬼：1 = 已抛过小鬼（HasThrownImp，只抛一次）。
	                    * 原作 TowerDefenseZombieGargantuarBase：DamagePointReach("ThrowImp")
	                    *   （ThrowImp 伤害点 damagePersontage 默认 0.5 = 半血）
	                    *   且 x > 地图边缘+5 格时 impThrowFlag=true -> SpawnImp()。 */
	/* ---- v225：抛小鬼改成真演出 ----------------------------------------
	 * 维护者 2026-11-12：「巨人僵尸投掷小鬼，小鬼不会真的被投出去」。
	 * 旧实现半血那一下直接 spawn 一只站在原地的小鬼（离巨人一格），既没有
	 * 投掷动作也没有飞行轨迹，看起来就是「凭空冒出一只」。
	 * 现在按原作拆成三段：
	 *   ① 半血 -> throw_pending（对应原作 impThrowFlag = true）
	 *   ② 下一帧进入 throwing，播巨人的 Fire（= 原版 anim_throw）剪辑，
	 *      整段期间不走不啃（对应原作 Idle/WalkProcessing 里的 Fire()）
	 *   ③ 播到 fire 事件帧（第 25 帧）才把肩上那只抛出去（对应 SpawnImp） */
	int   throw_pending;
	int   throwing;
	float throw_t;      /* Fire 剪辑已播秒数 */
	/* 被抛出的小鬼：从巨人肩上起飞、按抛物线落到前方 3~5 格。
	 * imp_fly_z 是离地高度（世界单位），渲染层并进 lift。 */
	int   imp_fly;
	float imp_fly_t;
	float imp_fly_x0, imp_fly_x1;
	float imp_fly_z;
	float imp_fly_hi;
	float imp_fly_dur;
	int   zvar;       /* 独立外观变体序号（v46）：出生时刻随机选一个 walk 变体，
	                    * 让同一种僵尸的走路姿态略有差异（Walk1/Walk2…）。 */

	/* ---- 死亡动画（v49）----
	 * 原作僵尸血量归零后不会立刻消失，而是播一段死亡动画（Death/Death1…），
	 * 播完才从场景移除。本移植版同样给僵尸一段「dying」窗口：
	 *   dying    = 1 时不再移动/啃食/攻击，只推进死亡动画；
	 *   die_t    = 死亡动画已播时间（秒）；
	 *   die_dur  = 本次死亡动画实际播放时长（秒），到点即 used=0；
	 *              默认 = 该僵尸 Death 剪辑原始时长 frames/fps（v159 起不再压上限）；
	 *   die_scale= 专属状态播放倍率：普通僵尸家族按 2x 还原原版 24~30fps，
	 *              其余一律 1.0 = 按原始动画完整播放（不再有全局快放）。
	 * 没有死亡动画的僵尸用 0.25s 快速消失（不回退走路动画）。 */
	int   dying;
	float die_t;
	float die_dur;
	float die_scale;
	/* v199：灰烬死亡（爆炸伤害致死）= 两段演出。
	 * ① ash_t < ASH_BLACK_SEC：原作 ApplyAshVisual —— sprite.pause 冻住
	 *    当前帧 + EFFECT_ASH (COLOR *= (0,0,0,1)) 整只纯黑剪影。
	 *    ashScene == null 的角色（本移植表里没有）到此就 queue_free。
	 * ② ash_t >= ASH_BLACK_SEC：本体（含护甲 / 挂件 / 血条）全部隐藏，
	 *    改画 ashScene 的一次性动画：焦黑身体 -> 化灰成堆 -> 只剩脑袋
	 *    -> 脑袋掉下来 -> 一地灰。素材 6 套按体型复用，见 zombie_ash.h。
	 *    in_pool 按原作 CreateCharacterAshEffect() 的 inWater 早退，不播 ②。
	 * 头/胳膊都不抛（整只都成灰了）。ash_t 到 die_dur 才移除。
	 * ash_scene / ash_no_axe 由 start_death_impl 按 type 查 ZASH_MAP 填好；
	 * memset 出来是 0，但只有 ash_die=1 时会读，不会误用。 */
	int   ash_die;
	float ash_t;
	int   ash_scene;
	int   ash_no_axe;

	/* ---- 断肢演出（v62）----
	 * 原作 TowerDefenseZombie 的伤害点（DamagePoint）两级：
	 *   Arm  : 按 damagePersontage（默认 0.5）在血量过半时触发 ——
	 *          animeFliterClose 关小臂/手，上臂的媒体换成断口贴图
	 *          （Zombie_outerarm_upper2.png：袖子 + 白骨截面）。
	 *   Head : damagePersontage = 0.0，**血量归零时**才触发，关头部图层。
	 * 所以顺序天然是「先掉胳膊（半血），死了才掉头」，和原作一致。
	 * 本作的 Death 动画本身就是无头的（逐层核实：head 层在死亡帧里的
	 * 输出恒为空），因此死亡只需要把「被摘掉的部件」作为碎片抛出去。
	 *   arm_off    = 1 时绘制切 ZS_WALK_NOARM / ZS_EAT_NOARM / ZS_DEATH_NOARM
	 *   prt_*[0]   = 头碎片， prt_*[1] = 胳膊碎片
	 *   prt_live   = 0 无 / 1 飞行 / 2 落地（落地后滚一下淡出）
	 */
	int   arm_off;
	float prt_x[2], prt_y[2];     /* 当前位置（屏幕 px，左上角） */
	float prt_vx[2], prt_vy[2];   /* 速度（屏幕 px/s） */
	float prt_rot[2], prt_rv[2];  /* 旋转角 / 角速度（弧度） */
	float prt_scl[2];             /* 绘制缩放（= h / ref_h） */
	float prt_w[2], prt_h[2];     /* 未缩放像素尺寸 */
	float prt_t[2];               /* 存活计时（秒） */
	int   prt_live[2];
	/* v137：抛出瞬间的分层外观状态位快照（ZVIS_*）。
	 * 头碎片的版本必须跟「掉头那一刻的头」一致，不能读当前僵尸状态 ——
	 * 死亡后 garlic 段会结束、胡子彩蛋开关也可能被切掉。 */
	unsigned char prt_visual[2];

	/* ---- 舞王召唤伴舞（v50，TD_ZBF_DANCER）----
	 * 原作 DancingComponent 状态机：Walk -> Point(指人召唤) -> Dance -> Walk 循环。
	 *   dance_state = 0 走路（累计 walk 时长，走满 walk_sec 转指人）
	 *               = 1 指人（原地，到 spawn_sec 召唤伴舞，走满 point_sec 转跳舞）
	 *               = 2 跳舞（与伴舞一起跳 ArmRise，走满 dance_sec 转回走路）
	 *   dance_t    = 当前阶段已计时长（秒）
	 *   spawn_done = 1 已召唤过伴舞（每次指人只召一次）
	 *   rise_t     = 出土动画剩余秒数（>0 时还在从地里冒出来，不参与啃食/
	 *                射击）。v161 起不只伴舞用：友军召唤僵尸、
	 *                「从墓碑里冒僵尸」事件也复用这一套 rise_t +
	 *                rise_dirt.png 破口尘土帧，见 battle_render.c
	 *                draw_zombie_rise()。槽位复用时由 spawn 的 memset 清零。
	 * 伴舞由 spawn_zombie 单独生成（backup 类型），本体的 dance_state 与伴舞的
	 * rise_t 通过 update 里就近扫描关联（不额外存指针，避免悬垂）。 */
	int   dance_state;
	float dance_t;
	float dance_intro_x;
	int   dance_intro_inside;
	int   spawn_done;
	float rise_t;
	/* ---- v190 死灵法师能力（TowerDefenseZombieNecromancer / ~B / ~G）-----
	 * 三只法师共用同一套框架（三个 .cs 的 BatchUpdate/ShootingEntered 完全
	 * 同构）：spawnTimer += delta*timeScale，累到 spawnTime(10s) 就
	 * SendStateEvent("ToSpawn"/"ToShooting") 并把 Timer 归零；CanRunAbility()
	 * 要求活着、非濒死、无「播放阻断型硬控」（冻结/黄油/冰封）、timeScale>0，
	 * 所以被控期间计时暂停。施法剪辑 25 帧 @12fps、以 1.5 倍速播完
	 * （≈1.389s）才回 Walk。三者只有 Entered 里的效果不同：
	 *   N：左侧 1.25 格与再左 20 世界单位各召一只 ZombieSkeleton（Rise 2.5）
	 *   B：给身后一只友军强化（上限血 x1.5、体型 x1.2，最多两次）
	 *   G：给 3x3 内所有友军回 20% 上限血
	 *   necro_spawn_t 距上次施法的累计秒数（硬控暂停）
	 *   necro_cast_t  >0 = 正在施法，剩余秒数；期间站住、不啃食、不移动 */
	float necro_spawn_t;
	float necro_cast_t;
	/* 1 = 本只是「从亡语坑洞里复活的」（原作 DestroySet 里把 over 置 true），
	 * 再次死亡时不再留新的坑 —— 否则法师/骷髅会无限循环复活。 */
	int   crater_over;
	/* v190 被 B 法师「强化」的剩余次数（原作 TowerDefenseZombie.sizeUpNum，
	 * 默认 2）：每被强化的法师点一次 -1，归零后不再成为候选目标。
	 * 强化效果 = 上限血 x1.5 + 体型 x1.2（见 necro_size_up()）。 */
	int   size_up;
	/* Per-owner generation handles avoid respawning occupied dancer slots or
	 * treating a later occupant of a recycled pool slot as the same dancer. */
	ZombieHandle dancer_slots[4];
	ZombieHandle dancer_owner; /* nonzero only while this dancer follows an owner */
	int dancer_dancing;
	int dancer_hold; /* owner paused because an active dancer is attacking */

	/* ---- 自爆（v63，TD_ZBF_SELFDESTRUCT；v126 修正）----
	 * Robot 死亡瞬间对周围矩形范围伤害植物；
	 * Jackbox / JackGene 则是出场计时 self_t 秒后原地自爆并 Destroy()。
	 *   self_t    = 引信倒计时秒数（出生 RandRange(9,20)），每帧递减，
	 *               到点钳到 0 后结算；冻结/黄油/冰封期间停表。
	 *               死亡爆炸型（Robot）恒为 0，只在被打死瞬间炸。
	 *   self_done = 1 表示本实体已结算过自爆（防重入）。v126 之前把
	 *               self_t 的负号兼作「已炸」标记，而倒计时减到负数后
	 *               zombie_try_death 里的 `self_t >= 0` 判定为假，导致
	 *               玩偶匣僵尸到点后只是静默死亡、爆炸整段被跳过。
	 *   jack_warn = 1 表示引信最后 0.75s 的 JackSurprise 预警音已播。
	 * 具体参数（范围/伤害）见 battle_zombies.c 的 ZOMBIE_SELFDESTRUCT_TABLE。 */
	float self_t;
	int   self_done;
	int   jack_warn;
	/* ---- 土豆雷矿工（v64，TD_ZBF_MINE）----
	 * 出土动画结束后 5 秒上膛（readyTime），上膛完成接触植物即单格 1800 自爆。
	 *   mine_t = -1  尚未出土（出生/钻地/出土动画中），不参与上膛/自爆判定；
	 *   mine_t >  0  出土后上膛倒计时，每帧递减，期间接触植物也不炸；
	 *   mine_t <= 0  已上膛，接触植物即炸（炸后 used=0）。 */
	/* ---- 寒冰菇冰车（v65，TD_ZBF_COLDFIELD）----
	 * 出场计时 cold_t 秒后（RandRange(25,30)）对全场植物冻结 + 20 伤害，自己消失。 */
	float cold_t;
	/* ---- 基因炸弹（v65，TD_ZBF_GENE）----
	 * 出场计时 gene_t 秒后（RandRange(9,20)）对 3x3 敌方基因突变（僵尸->普通）。 */
	float gene_t;
	float mine_t;

	/* ---- 通用 debuff（v74）----
	 * 原作 TowerDefenseCharacterBuff 是一张 key→BuffConfig 字典，任意植物都能
	 * 往僵尸身上挂任意 buff；移植版此前只有 slow/butter/cherry 三个专用计时器，
	 * 每加一种减益都要新开字段。这里补三个通用槽（占位优先，接行为时再填语义）：
	 *   poison_t  > 0 : 中毒剩余秒数，期间每 tick 跳一段持续伤害（DoT）
	 *   weaken_t  > 0 : 削弱剩余秒数（章鱼忧郁菇 BuffSquid：timeScale *= 0.5
	 *                   + SetAttackNum(num*2)，即攻速减半、受伤翻倍）
	 *   seal_t    > 0 : 概率冰封剩余秒数（极寒冰瓜 BuffSealMagic 单发冰封）
	 * 三个计时器只负责「还剩多久」，实际结算（中毒跳伤 / 削弱攻速 / 冰封停走）
	 * 由各自行为接入点读取。 */
	float poison_t;
	float weaken_t;
	float seal_t;

	/* ---- 燃烧 / 红热（v94，火豌豆 BuffBurn + BuffRedHeat）----
	 * 原作 TowerDefenseCharacterBuffBurn：time=3.0、dpsAttack=40（FirePeaS.tres
	 * 只覆盖 dpsAttack）、splatInterval=1.0 —— Enter 把 splatTime 设成
	 * splatInterval，所以**命中当帧**就冒第一团火，之后每 1 秒再补一团
	 * FireSplats（0.767s 播完），期间 FlagHurt(dps*delta) 连续掉血。
	 *   burn_t       剩余燃烧秒数（Refresh 取 max，不叠加）
	 *   burn_splat_t 距下一团挂身火焰的秒数，在 (0,1] 内循环
	 * BuffRedHeat 无伤害，只把整帧乘色设成 (0.78,0,0) 持续 15 秒；
	 * 火豌豆的**同格溅射目标**也会挂（FirePeaS hitCharacterEventList）。
	 * 计时/曲线全在 battle_burn.h，渲染按 burn_splat_t 播挂身火焰。 */
	float burn_t;
	float burn_splat_t;
	/* v171：本只僵尸当前燃烧的每秒伤害。点燃豌豆 FirePeaS=40，
	 * 女王火豌豆 FirePea=10（3 秒合计 30，v216 平衡性调整）；0 走 BURN_DPS 兜底。 */
	float burn_dps;
	/* v382（用户「向日葵女王的范围 AOE 灼烧可以叠加」）：当前燃烧的层数。
	 * 女王火豌豆每次命中（直击 + 同格溅射）叠一层；每层贡献 burn_dps，
	 * 总伤害 = burn_dps * burn_layers（线性累加、不设硬上限）。
	 * 其它火源走 zombie_apply_burn_vals()：Refresh 语义，把层数重置为 1。 */
	int   burn_layers;
	/* v242：离散跳伤（仅火炬版 FirePeaS 用）。burn_tick_dmg>0 走离散：
	 * 每 burn_tick_int 秒结算一次 burn_tick_dmg，共 burn_ticks_total 次；
	 * 0（默认）走旧连续 dps*dt（女王/向日葵仍用连续）。 */
	float burn_tick_dmg;
	float burn_tick_int;
	int   burn_ticks_total;
	int   burn_ticks_fired;
	float burn_tick_acc;
	float red_heat_t;
	/* v303：冻伤（冰焰豌豆）。剩余秒数与每秒伤害，计时/曲线见 battle_frost.h。
	 * 与燃烧是两条独立通道，可以同时存在，互不覆盖。 */
	float frost_t;
	float frost_dps;

	/* ---- 横向换行 + 被熏演出（v82，v13x 补「啃一口」）----
	 * 原作是「啃一口（有伤害 + Chomp 音）→ 0.5s 反应 → 0.5s 绿脸
	 * （ZombieHeadGrossout，播 Yuck）→ 1.0s Tween 走过去」，总共 2 秒；
	 * v75 只做了「等 1 秒直接改 row」，v82 误以为被啃不结算伤害。
	 * 三段时序、冷却与插值曲线全在 battle_garlic.h 的 GarlicState 里，
	 * 反应段开头 0.2s 是「啃一口」子段（garlic_biting），不新增 phase。
	 * 渲染层按 phase/move_t 画垂直位移、绿脸和臭气；注意绿脸目前仍是
	 * 在烘焙好的整条僵尸 PNG 上叠画第二个脑袋，不是原作的头部图层替换，
	 * 需要改造渲染管线才能修（已知问题，待办）。
	 * 逻辑行在 CHANGE 段起点就切到 move_row（对齐原作 gridPos.Y += dir），
	 * 视觉位置仍从 from_row 插值过去，两者分离是 v82 的渲染管线改动。 */
	GarlicState garlic;

	/* ---- v303 全息系列：啃三口 -> 嫌弃 -> 放过这一格 ----
	 * 复用上面那套大蒜三段状态机（绿脸 + Yuck），差别只有两点：
	 *   · move_row 直接等于当前行，所以**不换行**；
	 *   · 演出结束后 holo_skip 记住这一格，索敌跳过它，僵尸继续往前走。
	 * holo_bite_row/col 是计数归属格：换一株/换一格就重新数，
	 * 所以「每只僵尸对每一株最多啃三口」是天然成立的。
	 * 砸 / 碾 / 偷 不经过啃食分支，这些字段不会被它们改写。 */
	int   holo_bite;
	int   holo_bite_row;
	int   holo_bite_col;
	int   holo_skip;
	int   holo_skip_row;
	int   holo_skip_col;

	/* ---- 蹦极（v75，TD_ZBF_BUNGEE）-------------------------------
	 * 对齐 TowerDefenseZombieBungi.cs 的 Idle→Drop→Grab→Rise 状态机。
	 * 原作把被偷植物 Reparent 到 spriteGroup 一起升走；本移植没有节点
	 * 重父化，改成记住植物 type，绘制时把它的精灵画在僵尸脚下，随
	 * bungi_z 一起抬升（见 battle_render.c 的 zombie_render_foot）。
	 *   bungi_state  0=Drop(下降) 1=Wait(落地等待，唯一可被打窗口)
	 *                2=Grab(抓取) 3=Rise(升回)
	 *   bungi_z      当前高度（世界单位，600=屏外上方，0=落地），绘制用 lift
	 *   bungi_t      当前阶段已计秒数
	 *   bungi_col    目标格列（Spawn 时定，整段不再横移）
	 *   bungi_plant  被偷植物 type（0=空手），供绘制挂在绳下的植物
	 *   bungi_all    1 = BungiSP/BungiBin 一次偷整格（原作 StealAllPlants /
	 *                AnimeEvent("grab") 遍历 cell.characterList），
	 *                0 = 基础 Bungi 只偷一株（cell.GetTarget 取单个目标）
	 *   bungi_grabbed 抓取事件帧只结算一次的 latch
	 * 全程不走路、不啃食、不进房子：由 zombie_try_bungee() 独占帧更新。
	 * ---------------------------------------------------------------- */
	int   bungi_state;
	int   bungi_col;
	/* v190：出生时定下的目标行。蹦极整段演出都以 (bungi_row, bungi_col)
	 * 为准 —— 立绘位置和「偷哪一格」必须同源，否则会出现
	 *「贴图在这格、植物在那格被偷」（用户 2026-11-10 反馈）。 */
	int   bungi_row;
	/* ---- v191 泳池 ---------------------------------------------------
	 * in_pool  : 当前是否在水格（原版 mInPool）。进入后保持到完全升回水面，
	 *            动画选择靠它（有 SwimWalk 条的换条，没有的继续用 walk）。
	 * pool_sink: 已下沉的世界单位，0=岸上，40=全浸（原版
	 *            HEIGHT_IN_TO_POOL 的终点 -40 * mScaleZombie）。
	 * 判定用身体两点（+75 / +45 像素）都在水格，半只脚跨岸不会来回闪。 */
	int   in_pool;
	float pool_sink;
	/* ---- v193f 海豚僵尸 / 潜水海豚僵尸 -------------------------------
	 * dolphin    : 1 = 还骑着海豚（在泳池里贴着水面滑行，不沉、不啃）。
	 * dolphin_jt : 跃起剩余秒数（>0 = 正在跃过面前那株植物）。
	 * dolphin_hi : 跃起高度（世界单位），只用于绘制时的抬升。
	 * 原作 TowerDefenseZombieDolphiSN：Run(DolphinRun) → 前方有目标 ToJump
	 * → DolphinJump 播完前移 104 单位、丢弃海豚 → 之后按潜水条行走；
	 * 遇到「高大植物」跳不过去，丢弃海豚并贴在植物右侧改为啃食。 */
	int   dolphin;
	float dolphin_jt;
	float dolphin_hi;
	/* v193h/T38：入水 JumpInWater 的剩余秒数。
	 * dolphin_eat_t 复用同一已有字段，但两家互斥：
	 *   ZombieSnorkle*: 负值是 Dive 时钟；正值是 Rise 时钟。
	 *   ZombieDolphiSN: 正值是首次 UpToEat 倒数，-1 表示已经完成
	 *     一次上浮，持续啃咬不会重新上浮；离开接触后重置为 0。
	 * 资源时长仍取各自实际 clip，禁止从该字段反推实体类型。 */
	float dolphin_in_t;
	float dolphin_eat_t;
	/* v197 冰道：雪橇小队（requiresIce）与雪人雪橇（在已有冰道上加速）。
	 *   ice_state = 0 还没初始化（第一次更新时抓一次本行冰面前缘）
	 *               1 还能吃到「已有冰道」的加速（原作的 _iceBoostConsumed=false）
	 *               2 加速已用完（之后永远按慢速走）
	 *   ice_front = 抓到的那条冰的前缘（世界 x）；没有冰时是 +inf。
	 * 原作 BobsledVehicleBase.ResolveCurrentSpeed()：
	 *   requiresIce            -> 永远 iceSpeed
	 *   有冰 && x > front + 1  -> iceSpeed（只用一次，跑过 front 就作废）
	 *   否则                    -> slowSpeed
	 * 另外 requiresIce 的车跑过 front 那一刻会 BeginBreak(IceEnded) 散架。 */
	int   ice_state;
	float ice_front;
	int   bungi_plant;
	int   bungi_all;
	int   bungi_grabbed;
	float bungi_z;
	float bungi_t;

	/* ---- v337 蹦极空投（原作 BungiSpawnZombie）----------------------
	 * 原作 TowerDefenseZombieBungiSpawn 是一只「抱着 payload 的蹦极」：
	 * 下降到目标格 -> 把僵尸放下 -> 自己升回去。本移植拆成两只实体，
	 * 用同一根下落时间轴同步，所以画面上仍是蹦极抱着僵尸一起下来。
	 *   bungi_carry        1 = 这只是空投载体（Drop 完直接 Rise，不偷植物）
	 *   bungi_payload_type 载体抱着的僵尸类型（绘制挂载高度用）
	 *   airdrop            1 = payload 还在下落：不移动/不啃食/不可被索敌
	 *   drop_z             离地高度（世界单位，与 bungi_z 同一口径）
	 *   drop_t             本段下落已计秒数（与载体的 bungi_t 同起点）
	 * ---------------------------------------------------------------- */
	int   bungi_carry;
	int   bungi_payload_type;
	int   airdrop;
	float drop_z;
	float drop_t;

	/* ---- v198 第三批专属机制（一批共用的小字段，全部 memset 归零）--------
	 *   invuln_t   无敌剩余秒（胆小鬼换行后 1 秒；天使复活不再给无敌）
	 *   holo       1 = 全息投影（死亡不触发亡语，防无限复制）
	 *   morph_done 白天鹅已升空 / 魔化怪人已狂暴（一次性开关）
	 *   sleep_t    安眠术士睡着剩余秒（>0 站住不动、不计周期）
	 *   steal_done 园丁已偷到植物、正在掉头离场
	 *   hop_t      跳棋僵尸空中剩余秒（跳跃期间不啃食、不可被索敌）
	 *   shell_hp   蜗牛壳耐久（只吃投掷伤害，壳破后本体正常承伤）
	 *   ladder_used 扶梯僵尸已经搭过梯子
	 * -------------------------------------------------------------------- */
	float invuln_t;
	/* 2026-11-14：天使僵尸被三叶草吹退的冷却，防止刺雨多根刺连续把
	 * 它推出屏幕。只在未进入 blowing 的天使上使用。 */
	float angel_blow_cd;
	/* v320：吹退滑行（4 格 / ANGEL_BLOW_SEC）。slide_t = 剩余秒数，
	 * x0/x1 = 起点与落点。t 归零即停在 x1。 */
	float angel_slide_t;
	float angel_slide_x0;
	float angel_slide_x1;
	int   holo;
	int   morph_done;
	float sleep_t;
	int   steal_done;
	float hop_t;
	float shell_hp;
	int   ladder_used;

	/* ---- 远程开火（v85，植物僵尸的 FireComponent）------------------
	 * 原作每个植物僵尸都挂 FireComponent，与啃食的 AttackComponent 并行：
	 * 只要本行前方有敌对植物，就按 fireInterval 朝左射弹（camp=zombie）。
	 *   fire_id     1-based 索引 -> zombie_fire_policy.h 的 ZOMBIE_FIRE_DEFS；
	 *               0 = 这种僵尸没有远程攻击。spawn 时算一次并缓存。
	 *   fire_cd     下一轮齐射还剩多少秒；没目标时保持 0（一有目标立刻射）。
	 *   fire_burst  本轮还剩几发；>0 时按 fire_burst_t 间隔逐发吐出。
	 *   fire_burst_t 距下一发的秒数。
	 * 全部字段在 battle_start() 的 memset(&g) 与槽位复用时归零，安全。
	 * ---------------------------------------------------------------- */
	int   fire_id;
	/* v334：植物侧召唤的友军豌豆射手（PlantPeashooterZ ->
	 * ZombieNormalPeaShooterSingle）发射时把弹种从 Pea 换成 ZombiePea，
	 * 好让僵尸火炬树桩能点燃它。只在 battle_plant_summon_ally_at() 里置 1；
	 * 关卡里出场的同名敌方僵尸保持 0，不改其 20 伤绿豌豆。 */
	unsigned char fire_zombie_pea;
	float fire_cd;
	int   fire_burst;
	float fire_burst_t;

	/* ---- v125：植物僵尸的产阳光（ProduceComponent）-------------------
	 * TowerDefenseZombieNormalSunflower._Ready():
	 *     produceComponent.produceInterval = 25.0
	 *     produceComponent.num = 25
	 * 即「顶着向日葵头的僵尸每 25 秒掉一颗 25 阳光」——它在原作里既是
	 * 肉盾也是一台会走路的阳光机，而移植版此前完全没接，向日葵僵尸
	 * 只是一个换了头的普通僵尸（用户 2026-11-07 反馈植物僵尸「不像
	 * 植物，只会啃」）。向日葵僵尸是关卡引用第二多的植物僵尸（314 处），
	 * 所以这一条的影响面比表里的射击僵尸大得多。
	 *   produce_id  1-based 下标 -> battle_zombies.c 的 ZOMBIE_PRODUCE_DEFS；
	 *               0 = 这种僵尸不产出。spawn 时按名字查一次并缓存。
	 *   produce_t   距下一次产出的秒数；<=0 当帧产出后复位为 interval。
	 * 首产延迟：与植物侧口径一致——种下后第 5 秒掉第一颗（杂交版），
	 * 之后按整周期走（produce_t 复位为 interval）。
	 * v190（用户 2026-11-10）：单颗价值从原作默认的 25 改成 15；并补上
	 * 原作 ProduceComponent.glowLeadTime 的「产阳光前导辉光」相位，
	 * 与植物侧 Plant::sun_glow_t 同口径（见 battle_zombies.c /
	 * battle_render.c），解决「产了阳光但看不出来」的表现问题。 */
	float produce_t;
	int   produce_id;
	float sun_glow_t;   /* v190：0..1，出阳光前 Z_SUN_GLOW_LEAD 秒线性爬升 */

	/* ---- v196：投掷车弹药 + 召唤/护盾系 ---------------------------------
	 * 这三组是「杂交版里每 N 秒干一件事」的僵尸共用字段，具体行为见
	 * battle_zombies.c 的 zombie_try_ability()：
	 *   fire_ammo   >0 = 还剩几轮弹药（投石车 20 枚 / 小鬼投石 4 只 /
	 *               气球车 10 个），归零后播完最后一次收招，
	 *               车辆退回「纯碾压」。0 = 无限（普通射手僵尸）。
	 *   ability_t   距下一次施法的秒数（船长 15 / 农夫 10 / 守护术士 10）
	 *   ability_done 一次性能力已用过（时间术士的回溯、唤魔使的清场都用它）
	 *   shield_hp   守护术士给的护盾值：伤害先扣它，扣光才扣本体
	 *               （原作 TowerDefenseCharacter 的 shieldValue，BOSS 之外
	 *                只有守护术士会发）。 */
	int   fire_ammo;
    int vehicle_firing,vehicle_wait;
    float vehicle_t,vehicle_target;
	float ability_t;
	int   ability_done;
	float shield_hp;

	/* ---- v146 魅惑附魔（TowerDefenseCharacterBuffHypnoses）-------------
	 * 冰炬 / 阳光魅惑菇魅惑僵尸时会顺带给它挂一个 buff。移植版没有组件层，
	 * 用一位标志 + 一个计时器表达（其余两株的 buff 是纯表现，不复刻）：
	 *   HYPNO_BUFF_SUN       阳光魅惑菇（HypnoShroomSun.cs:44-48）
	 *                        enableSunProduce / interval 5.0 / num 25
	 *                        -> 被魅惑的僵尸每 5 秒掉一颗 25 阳光
	 *   HYPNO_BUFF_ICE_DEATH 冰炬魅惑菇（HypnoShroomIce.cs:88-96）
	 *                        deathFreezeTime 3 / deathSlowTime 15 /
	 *                        deathDamage 1800，爆炸方式 Line
	 *                        -> 它自己死的时候整行冰火爆开（只伤敌方僵尸）
	 * battle_zombie_begin_lifetime() 会 memset 整个槽位，出生即清零。 */
	int   hypno_buff;
	float hypno_sun_t;

	/* ---- v125：窝瓜僵尸的跳砸（TowerDefenseZombieNormalSquash）---------
	 * 原作 WalkProcessing：前方一旦有可攻击目标就 StartSquashJump()：
	 *   maskFlags = 4（跳起来的这段时间不吃子弹）
	 *   head 播 JumpUp（0.2 倍时长 4 倍速），0.5s 内把头部 tween 到目标格
	 *   -> AnimeCompleted("JumpUp") -> 0.25s 后 JumpDown
	 *   -> AnimeCompleted("JumpDown") -> CreateExplode(0.5 x 0.2 格) +
	 *      "GargantuarThump" + 震屏，0.5s 后 Die（头部立刻隐藏）
	 * 也就是说它不是「走到植物面前啃」，而是**跳过去一屁股坐死**。
	 * 移植版此前把它当普通僵尸：走到植物面前照啃 100 dps，完全没有
	 * 窝瓜的样子（关卡里 42 处引用）。
	 *   sq_state  0 走路 / 1 跳起 / 2 砸下 / 3 砸完等消失
	 *   sq_t      当前阶段已用时间
	 *   sq_x0/x1  起跳位置 / 落点（屏幕 x）
	 *   sq_lift   当前离地高度（屏幕像素，渲染时从脚线减去）
	 * ---------------------------------------------------------------- */
	int   sq_state;
	float sq_t;
	float sq_x0, sq_x1;
	float sq_lift;

	/* ---- v125：辣椒僵尸的整行自爆（TowerDefenseZombieNormalJalapeno）----
	 * 原作 BatchUpdate：出场后 timer 走满 time（RandRange(25,30)）就播
	 * head 的 "Explode" clip，AnimeCompleted("Explode") 调
	 *   TowerDefenseCharacter.CreateJalapenoFire(camp, gridPos, 1800)
	 * —— 把**整行**烧成灰（1800 伤害，火还能烧空中），自己随即死亡。
	 *   jala_t     距自爆的剩余秒数（出生时 random(25,30)）
	 *   jala_done  1 = 已经爆过（防重入；爆完 used 归零）
	 * ---------------------------------------------------------------- */
	float jala_t;
	int   jala_done;

	/* ---- v125：大嘴花僵尸的一口吞（TowerDefenseZombieNormalChomper）----
	 * 原作 _Ready(): chomperComponent.chewTime = chewTime(10.0)，
	 *   _attackComponent2.SetCheckAreaSegmentLengthX(0, grid.X)
	 * 命中即 ChomperComponent 直接吞掉目标（不走伤害），然后**原地咀嚼
	 * 10 秒**：这 10 秒里它不再移动、也不能再咬，是玩家唯一的反击窗口。
	 * 移植版此前把它当普通僵尸，走到植物面前 100 dps 一直啃 —— 完全
	 * 没有「一口闷 + 长硬直」的特征（关卡里 3 处，但辨识度极高）。
	 *   chomp_t  >0 = 咀嚼剩余秒数（此期间站桩、不啃、可被打） */
	float chomp_t;

	/* ---- v125：缠绕海草僵尸的拖拽（TowerDefenseZombieSnorkleTanglekelp）
	 * 原作 TanglekelpComponent: grabNum=1 / dragDelay=0.5 /
	 *   destroyUse=true（拉完自己也消失）/ "Floop" 音效。
	 * 行为是「碰到第一株植物就抓住，0.5 秒后把它拖进水里秒杀，自己
	 * 跟着一起消失」——一对一的同归于尽，而不是站桩啃食。
	 * 这是关卡引用第二多的植物僵尸（td_levels_data.h 里 70 处），
	 * 此前在移植版里就是一只普通僵尸，看见植物照啃 100 dps。
	 *   grab_t    >0 = 抓取已开始，剩余 0.5 秒后结算
	 *   grab_col  被抓住的格列（结算时定位用；-1 = 没在抓） */
	float grab_t;
	int   grab_col;

	/* ---- v125：毁灭菇僵尸的反向爆炸（TowerDefenseZombieNormalDoomShroom）
	 * 原作 BatchUpdate: time = RandRange(25,30)；timer 走满后
	 *   AudioPlay("ReverseExplosion") + head 播 "Explode" ->
	 *   explodeComponent.Explode()（3x3、1800 伤害）
	 * 与辣椒僵尸同一套「出场计时」，只是范围从「整行」变成「3x3」，
	 * 音效与特效也不同（毁灭菇爆炸是紫黑色上升蘑菇云）。
	 *   doom_t     距自爆的剩余秒数（出生时 random(25,30)）
	 *   doom_done  1 = 已经爆过 */
	float doom_t;
	int   doom_done;

	/* ---- v88：被巨人砸扁 ------------------------------------------------
	 * 原版 Zombie::SquishAllInSquare() / Plant::Squish()：砸死的角色压成
	 * 一张饼贴地、不播普通死亡动画。僵尸死亡期间仍留在池里（死亡计时
	 * 照常推进），只是渲染改走「压扁」分支；植物 used 立刻归零，另由
	 * SquashVisual 池画残影。0/1 由 battle_start memset 与槽位复用清零。 */
	int   squashed;

	/* ---- v129：特殊地图角色规则（Asset/Config/Map/Rules 下的 .tres）----
	 * time_scale   Chess：跳跃系僵尸 timeScaleInit x2，等价整帧 delta 乘 2。
	 * visual_scale Vampire：ZombieVampire 体型 x1.2，只改绘制高度。
	 * 两者在 spawn_zombie() 按「地图 + 僵尸名」落地；0 视为 1.0（兜底）。 */
	float time_scale;
	float visual_scale;
	/* v162：传送门 exclude —— 进门后记下门对下标+1，离开所有门框才清零，
	 * 否则僵尸/弹丸停在另一端门框里会每帧来回传送（原作 PortalZone.exclude）。 */
	int   portal_guard;
	/* 受击闪亮剩余秒数（battle_hit_flash.h）。damage_common() /
	 * battle_damage_body() 置位，battle_zombies_update() 每帧递减；
	 * 渲染层在 draw_zombie_body() 之后再画一遍同帧精灵做加法混合，
	 * 对应原版 Zombie.cpp:6032 的 mJustGotShotCounter 段。 */
	float hit_flash_t;

	/* ---- v172：僵王博士（ZombieBoss / ZombieBossDave / ZombieBossEdgarII）----
	 * 原作 TowerDefenseZombieBossEdgarII 是一个 10 秒节奏的 Boss 状态机
	 * （EdgarAction: Idle / FlyToSmash / Smash / FlyHome / Fire / Pulse /
	 * Summon / Entering），attackComponent.alive=false，**从不啃植物**，
	 * 只在右后方站桩、每 10 秒 roll 一次技能。移植版此前把它当普通僵尸，
	 * 结果就是「站着不动、什么都不做」（素材层也只有 Idle + Death 两图，
	 * 缺 Walk/Smash/Fire/Summon/Electronic 整套 clip，这里复用 Idle 顶替）。
	 * 状态机由 battle_zombies.c 的 zombie_try_boss() 独占，死亡判定之后、
	 * 其余所有分支之前短路接管，Boss 不进入啃食/索敌/跳跳等通用路径。
	 *   boss_action  0=Entering(入场) 1=Idle 2=FlyToSmash 3=Smash
	 *                4=FlyHome 5=Fire 6=Pulse 7=Summon
	 *   boss_t       当前动作已计秒数（Fire/Pulse/Summon 走一次性剪辑时长）
	 *   boss_idle_t  本轮 Idle 已计秒数（满 10s 触发下一技能）
	 *   boss_wait_t  换行飘移等待计时（Idle 内每 3~6s 随机换一行）
	 *   boss_fx/fy   飞行/换行的插值起点（屏幕坐标）
	 *   boss_tx/ty   飞行/换行的插值终点（屏幕坐标）
	 *   boss_smash_row/col  砸车目标格（FlyToSmash 落在该格上方）
	 *   boss_home_col 入场后站桩的列（对齐原作 ResolveHomeGridPosition，
	 *                 clamp(9,1,mapCols)，即最右列）
	 *   boss_last_skill 上一次技能编号（防连续重复）
	 *   boss_repeat    当前技能已连发次数（>=2 时强制换技能）
	 *   boss_arm_off  砸车/火球等一次性动作播完的标记（复用 0/1 语义）
	 * spawn 时 memset 清零，boss_home_col 在首次进入状态机时按 COLS 定。
	 * ---------------------------------------------------------------- */
	int   boss_action;
	float boss_t;
	float boss_idle_t;
	float boss_wait_t;
	float boss_fx, boss_fy;
	float boss_tx, boss_ty;
	int   boss_smash_row, boss_smash_col;
	int   boss_home_col;
	int   boss_last_skill;
	int   boss_repeat;
	int   boss_effect_done; /* Edgar II 动画事件每次动作只触发一次 */
	int   boss_classic;     /* 普通僵王与戴夫博士使用另一套状态机 */
	int   boss_classic_spawn_left, boss_classic_spawn_batches;
	int   boss_classic_spawn_round, boss_classic_head_attacked;
	int   boss_classic_next, boss_classic_stage, boss_classic_stomp;
	int   boss_classic_ball_fire;
	int   boss_classic_showcases;
	float boss_classic_doom_t;

	/* ---- v302：电磁路灯花「成对放电」的命中去重令牌 -------------------
	 * 原作 PairState.HitTargets 是每对电流各自一份 HashSet，电流持续
	 * 1.6667 秒、期间同一只僵尸只吃一次伤害。移植版没有 per-pair 哈希表，
	 * 改成「每触发一发电流就领一个全局递增令牌，命中过的僵尸记下令牌」：
	 * 令牌不同就是新的一发，令牌相同说明这道电流已经结算过它。
	 * 0 = 从没被电流打到（memset 后的默认值，也是合法初始态）。 */
	unsigned em_pulse;
} Zombie;

/* 弹丸转换（点燃）分组：Fire=0 / IceFire=1，见 Bullet.pc_cd 与
 * battle_projectile_change.c。放在 Bullet 定义前，数组长度要用它。 */
#define BULLET_PC_GROUP_COUNT 2

typedef struct {
	int used;
	int row;
	float x, y;
	float dmg;
	int ptype;        /* TD_PROJECTILES 下标 */
    int vehicle_projectile; /* 1=basketball, 3=ice bomb */
	int boss_edgar_fireball; /* 埃德加二世火球：耐久阻挡式穿透 */
	uint32_t boss_fireball_hit_cells;
	int boss_classic_ball; /* 1=火球，2=冰球 */
	float boss_classic_ball_t;
	int boss_dave_missile;
	float boss_missile_t, boss_missile_gravity;
	int frozen;
	int frozen_weak;   /* v175：1 = 命中给僵尸挂弱冰冻（而非普通冰减速） */
	int fire;
	int butter;       /* 1 = 黄油弹：命中后给僵尸挂 BuffButter（定身 8 秒） */
	int snow_butter;  /* v375 寒冰投射手专用黄油：1s 纯定身 + 结束后 3s 强减速 */
	/* 1 = 这一发打得中空中单位。
	 * 原作 BulletField.TrySpawnFromConfig：
	 *   bullet.collisionFlags = fireCharacter.instance.collisionFlags
	 *   CanCollisionStruct: (zombie.maskFlags & bullet.collisionFlags) != 0
	 * 气球飞行时 maskFlags = 2（OFF_GROUND），所以只有 collisionFlags 带
	 * OFF_GROUND 位的植物打得中它（仙人掌 11 / 投手 43 / 香蒲 11 …；
	 * 普通射手 1 / 9 打不中，子弹会直接穿过去）。 */
	int air_hit;

	/* v138：1 = 猫蒲类（追踪弹 + 仙人掌刺）发射的弹。
	 * 场上只要还有未落地的气球僵尸，追踪索敌就只打气球，全部打下来
	 * 之后才回到普通的最近目标。由 pb_track_balloon_first() 在发射时
	 * 按植物类型写入；其它弹经 memset 一律为 0，行为不变。 */
	int balloon_first;

	/* v158：仙人掌族（airFirst + FireComponentExtendCactus）发射的刺。
	 * 与 balloon_first 的区别：那条只作用于追踪弹的**锁定**，这条作用于
	 * 直线弹的**命中**——只要本行前方还有飞着的气球，这颗刺就穿过地面
	 * 僵尸只打气球（等价于原作对空时 catapultHeight=400 的越顶抛射）；
	 * 气球全部落地/打爆后，飞行中的刺立刻恢复能打地面，不会白白飞出屏。
	 * 由 fire_bullet_proj() 按发射者类型静态写入，其余弹 memset 为 0。 */
	int air_first;    /* 0: ordinary, 1: air first, 2: terrain-aware cactus needle */

	/* v283：仙人掌族打高台僵尸时的「高弹道」标记。
	 * 维护者口径（2026-11-14）：「仙人掌攻击高处的单位时，弹道会抬升
	 * 63 像素（骄阳仙人掌 77），并且不会再因为地形变化导致子弹位置改变」。
	 * 出膛那一刻已经按这个高度抬好（fire_bullet_proj 里处理），所以飞行中
	 * 高台刺用此位越过台沿，普通/寒冰刺再独立按目标行展开。屋顶仍验高度。
	 * 这样就不会出现「刺先贴地飞、一过高台台阶忽然跳高 39px」的突兀感。 */
	int terrain_lock;

	/* 仅坚果球贴坡需要的上次地形偏移（屏幕像素），不是平面弹的飞行高度。
	 * 贴坡按差值平移 y 和 target_y，不走平面弹的撞墙判定。 */
	union {
		float terrain_y;
		float ice_arc_seconds; /* exclusive with nutpult; keep the checkpoint layout */
	};

	/* v283：1 = 这一发不带灼烧（火炬坚果 PlantFirenut 点出来的火豌豆）。
	 * 维护者 2026-11-14：「把火炬坚果的灼伤伤害去掉」——直伤 40 与
	 * 1.25 格 10 点溅射保留，只砍挂身的持续烧灼（v242 的 2 次 × 20）。
	 * 由 battle_projectile_change.c::pc_apply() 按点火植物写入；
	 * 火炬树桩等其它火源仍照常灼烧。 */
	int no_burn;

	/* 弹道（照抄 BulletField.cs 抛射分支） */
	int   lob;        /* 1 = 抛射（投手） */
    int   catapult_physics; /* 原作投手运动；加农炮保留独立轨迹 */
	int   track;      /* 1 = 追踪弹（fireMethodFlags & 0x20） */
	int   dir;        /* 射向：+1 向右（默认），-1 向左（裂荚类向后射） */
	float vx, vy;     /* 速度 px/s */
    float visual_rotation; /* 原作追踪转角或累计自转，弧度 */
	float fly_z;      /* 平面弹世界高度，向上为正，与行向移动独立 */
	float target_y;   /* 落点高度，用于判定落地 */
	float target_x;   /* 追踪目标 x */
	int   target_row; /* 追踪目标所在行（全屏追踪会跨行） */
	int   has_target; /* 1 = target_id identifies the locked live entity */
    ZombieHandle target_id;
	float speed;      /* 水平速度（直线/追踪） */
	float hit_radius; /* 命中判定半径 */
	float life;       /* seconds remaining only when lifetime_limited is set */
    int lifetime_limited; /* explicit port compatibility policy, not a universal TTL */

	/* ---- 射击最大飞行距离（屏幕像素；0 = 不限）----
	 * 原作 FireComponent.fireLength，TrySpawnFromConfig:8792 换算成
	 *   checkDistance = 地图格宽 * fireLength，
	 * 再由 ProcessShooterData:2684 / ProcessTrackData:3053 判
	 *   savePos.DistanceSquaredTo(pos) > checkDistance^2 -> Despawn。
	 * 注意 ProcessTrackData 里这条判据在 if/else **之外**：追踪弹即使
	 * 还锁着目标，也会按累计位移销毁（这是它唯一的自动销毁机制）。
	 * 全库只有小喷菇 / 海蘑菇 / 海藻等 7 株短手植物非 -1。
	 * ox/oy = 出膛位置，用于累计位移。 */
	float travel_limit;
	float ox, oy;

	/* 落点范围伤害（加农炮弹）：
	 * 原作 CannonComponent 发射的是「命中框 + 爆炸」的炮弹，
	 * 不是单体命中。aoe 为**格半径**，0 表示普通单体弹。 */
	int   aoe;

	/* ---- v163 豌豆大炮的炮弹 ----------------------------------------
	 * 它和别的加农炮弹一样是 3x3 的 1800（aoe=1），额外再加一段「豌豆
	 * 炸弹」：原作 TowerDefenseProjectileEffectPeaCobCannonExplode._Ready
	 *   CreateExplode(pos, (1.5,1.5), Eventlist=[ExplodeHurt 1800]);
	 *   AttackCreateAsync();      <- 继承 CherryPea，10 波 x 36 向 Pea
	 * 由 fire_cannon_shell() 按植物是否 PBOV_PEA_CANNON 写入，
	 * 落地后由 battle.c::projectile_pea_bomb() 喷散射。0 = 普通炮弹。 */
	int   pea_bomb;

	/* ---- v164 手动炮的落点附加效果 ------------------------------------
	 * 原作的 hitEffect 场景脚本（<X>CobCannonExplode._Ready）逐株不同，
	 * 详见 gameplay/plant_behavior.h 的 PB_LAND_* 与 s_cannon_specs[]：
	 *   0 无 / 2 全场冰冻 / 3 留弹坑 / 4 掉 50 阳光 / 5 空地种南瓜 /
	 *   6 种花瓶僵尸
	 * 豌豆炮的散射不走这个字段（仍走 pea_bomb），所以它恒为 0。
	 * 由 fire_cannon_shell() 按 spec.land 写入，落点伤害结算完后由
	 * battle.c::projectile_cannon_land() 分派。 */
	int   cannon_land;

	/* v166：落点吸附到 target_x/target_y。
	 * 只有手动炮的炮弹会置 1 —— 它的 target_* 就是玩家点的那一格，落点
	 * 本来就该是那个点；逐帧积分会让实际落点比目标近 4~15px，虽然不会
	 * 跨格，但 3x3 / 5x5 窗口的中心跟着漂，边界上仍可能少算一格。
	 * 投手弹的目标是"某只僵尸"，命中点由弹道决定，不能吸附（保持 0）。 */
	int   snap_x;

	/* v169/v170：手动炮专属弹道开关（垂直上升出屏 -> 屏外停 0.2s ->
	 * 瞬移到落点正上方（仍屏外）-> 按重力加速坠下）。仅 fire_cannon_shell
	 * 写入 1；update_lob 据此跳过抛物线重力改走专属分支。
	 * cannon_arc_phase: 0=上升 1=悬停等待 2=下坠。
	 * cannon_arc_wait : 悬停剩余秒数（仅 phase==1 使用）。 */
	int   cannon_arc;
	int   cannon_arc_phase;
	float cannon_arc_wait;

	/* 穿透弹（v35 刺雨）：penetrateNum=-1 / overridePenetrateNum=true。
	 * 命中不消失，一路戳穿整行所有僵尸；
	 * hitmask 记录已结算的 zombies[] 下标，防止同一只被反复扣血。 */
	int   pierce;
	/* v171：有限穿透剩余命中数。>0 = 还能穿几只，0 = 不限（刺雨），
	 * 命中一只后递减，减到 0 立即销毁。仙人掌/双发仙人掌 = 3。 */
	int   pierce_left;
	/* v223：仙人掌族的刺「打到空中单位（气球）即被消耗」。
	 * 维护者 2026-11-12：「如果打到气球的话，子弹会被消耗掉，不再能穿透」。
	 * 只由 battle_plants.c 的仙人掌穿刺块写入 —— 骄阳火球的 30% 穿透
	 * （v214）也复用 pierce_left，但语义不同，不能受这条影响。
	 * 判据在 battle_projectiles.c::update_straight()，用命中**前**的
	 * z->air 快照（气球被打爆后 battle_damage_land 会立刻把 air 清 0）。 */
	int   balloon_stop;
	/* v321：骄阳尖刺的「打气球不消耗」例外位。
	 * balloon_stop 是**所有**空中单位通用的消耗口径（气球 / 天使 / 小鬼云 /
	 * 飞行器 命中一次就终止穿透），而用户 2026-11-17 只要「打气球的那一发
	 * 不被消耗」。置 1 时：命中仍在飞的气球只扣一次穿透、刺继续往后飞；
	 * 打到别的空中单位仍按 balloon_stop 消耗。目前只有 PlantSunCactus 会置。 */
	int   balloon_pass;
	unsigned long long hitmask[ZOMBIE_COUNT / 64];

	/* 任意角弹道（v37）：1 = 按 vx/vy 二维速度飞行。
	 * 命中判定不再是「本行最近僵尸」，而是对**所有行**僵尸做
	 * 「本帧移动线段 vs 身体圆」的 2D 相交（原作 BulletField 的
	 * 碰撞本来就是物理坐标，不分行）。
	 * 豌豆炸弹的 36 向爆发弹是第一个用户；之后散射类机制都可复用。 */
	int   angle;

	/* ---- 落雪弹（v93 雪花寒冰菇）：从屏幕上方匀速下落、命中本列僵尸 ----
	 * 对齐原作 PlantSnowShroom.cs 的 useFall 投射物：每波给每个格子撒一发
	 * 从天而降的 SnowPea，匀速下落（vy，不做抛物线），靠「本帧竖直线段 vs
	 * 僵尸身体圆」做命中判定（见 battle_projectiles.c::update_fall）。 */
	int   fall;

	/* ---- 多路扩散（v86）：对齐原版 MOTION_THREEPEATER ------------------
	 * 原版三线射手的 3 颗豌豆**全部**从射手所在行同一高度出膛：
	 *   Plant.cpp:4793 Fire() 用 mY+25 生成三颗子弹，只有「目标行 != mRow」
	 *   的两颗被挂上 MOTION_THREEPEATER 和 mVelY = -3.0 / +3.0；
	 *   Projectile.cpp:695 每帧 mPosY += mVelY; mVelY *= 0.97。
	 * 也就是刚出膛时三颗挤在本行，随后迅速、渐近地散到上下相邻行，
	 * 总位移 3/(1-0.97) = 100 世界单位 ≈ 一行高。
	 * 旧移植版直接把 lane 行当出膛行，于是「一发射就在 2/3/4 行」。
	 * 这里用固定时长的 ease-out 近似那条指数曲线（观感同样是
	 * 「本行吐出 → 立刻扩散」），但保证掉帧时也一定收敛到目标行。
	 * spread 归零后按 b->row 正常结算；扩散途中按当前物理 y 判行。 */
	int   spread;         /* 1 = 正在做 y 扩散 */
	float spread_y0;      /* 出膛 y（射手所在行） */
	float spread_y1;      /* 目标行 y */
	float spread_t;       /* 扩散进度 0..1 */

	/* ---- 弹丸阵营（v74）----
	 * 原作 BulletField.camp：plant 射出的弹 camp=plant，僵尸吐的弹 camp=zombie。
	 * 火炬保护伞的 BlockComponent 只反弹**同阵营**的直线弹：
	 *   CanReboundProjectile(config, fireMethodFlags)：非追踪、非抛射的直线弹。
	 *   parent.camp == bullet.camp && 命中反弹框 -> bullet.fireDirX = -fireDirX。
	 * 移植版：camp 区分敌我，反弹 = dir 取反（弹丸整体掉头）。 */
	int   camp;        /* BULLET_CAMP_PLANT / BULLET_CAMP_ZOMBIE */
	int   rebound_cd;  /* 弹反冷却（帧计数），防同一格重复反弹来回抖动 */

	/* ---- 弹丸转换（点燃）分组冷却，v79 -------------------------------
	 * 原作 ChangeProjectileComponent.exclusionPhysicsFrames：同一颗弹丸被
	 * 某个组件转换后，短时间内不再被**同组**组件重复转换。
	 * 这不是可有可无的优化：Fire 组同时有 Pea->FirePea 与 SnowPea->Pea，
	 * 映射表**不是**有向无环图 —— 寒冰豌豆退化成普通豌豆后，只要还在
	 * 触发框里就会被下一帧的 Pea->FirePea 再点成火豌豆，玩家永远看不到
	 * 「冰被烤化、退回普通豌豆」。
	 * 按组分别计时，才能既挡住同组二次点燃，又允许 Fire -> IceFire 串联。 */
	int   pc_cd[BULLET_PC_GROUP_COUNT];

	/* ---- v188 三叶草刺「带着气球飞」演出 --------------------------------
	 * 只有仙人三叶草的 Spike 置 spike_blow=1：第一根命中飞行僵尸的刺
	 * 启动 Blow()，并把这根刺钉在气球上一起飞出屏（HitBoxDestroy 之后
	 * 不再吃伤害、不再命中别的单位）。blow_carry = 僵尸下标 + 1，0 = 无，
	 * 与 memset 归零天然兼容；槽位被复用时 !blowing 会让刺自行销毁。 */
	int   spike_blow;   /* 1 = 命中飞行单位时触发 Blow() */
	int   blow_carry;   /* 0 = 无；否则 = 被携带僵尸下标 + 1 */

	/* ---- v194 坚果投手专用弹 ------------------------------------------
	 * nutpult=1 走 battle_projectiles.c::update_nutpult()，不复用 lob /
	 * straight / pierce 任何一条通用弹道。hitmask[] 复用穿透弹那张表，
	 * 保证同一只僵尸一发只吃一次伤害。 */
	int   nutpult;       /* 1 = 专用平抛弹 */
	int   nutpult_crit;  /* 1 = 暴击弹（+50% 速度 / 闪烁 / 破甲或秒杀） */
	int   nutpult_hits;  /* 已命中的僵尸数，达到 NUTPULT_MAX_HITS 销毁 */
	float nutpult_t;     /* 飞行秒数，供暴击闪烁相位使用 */

	/* ---- v196 磁力玉米投手专用弹 ---------------------------------------
	 * mag_lob=1 走 battle_projectiles.c::update_magnet_lob()，不复用
	 * lob / straight / pierce 任何一条通用弹道（与 nutpult 同一结构）。
	 * 锁定目标仍用 target_id / target_row / target_x / target_y：
	 * 顶点蓄磁后会重新锁一次（3x3 内最近的带铁器僵尸），所以 target_id
	 * 表示「当前正被吸的那一只」，不是发射瞬间那只。 */
	int   mag_lob;     /* 1 = 本发是磁力抛掷弹 */
	int   mag_phase;   /* 0 上升 / 1 顶点蓄磁 / 2 磁吸冲刺 */
	float mag_t;       /* 当前阶段已过秒数 */
	int   mag_strip;   /* 1 = 这一发命中时剥掉目标护甲（发射时抽 20%） */

	/* v386：普通仙人掌（PlantCactus）尖刺对空中单位 +10 伤害。
 * 由 battle_plants.c 按发射者置 Bullet.air_bonus，命中侧 battle.c::bullet_hit
 * 在扣血前加上并立刻还原（穿透弹不会把加成带到下一个地面目标）。
 * v399（用户）：仙人掌系对空改为 2 倍伤害（air_double 通道，见下），
 * 不再置 air_bonus；本固定加伤通道保留备用（当前无置位者）。 */
#define CACTUS_AIR_BONUS 10.0f

/* ---- v208 两条按发射者标记的命中修正 ----
	 * air_double = 1：命中**飞行中的气球**时伤害翻倍（阳光南瓜掌
	 *   「破坏气球时伤害翻倍，更容易破坏气球」）。其它目标照旧。
	 *   v399（用户）：普通仙人掌 / 寒冰仙人掌对飞行单位 ×2 也走本位。
	 * sunfire = 1：骄阳火球。命中时按目标有没有手持盾（梯子 / 铁门 / 报纸）
	 *   分档：无盾 40 伤 + 20 点持续烧灼，有盾只 20 伤、不挂燃烧
	 *   （维护者 2026-11-10 口径）；同时点亮落点附近的迷雾。 */
	int   air_double;
	int   sunfire;
	/* v318：双发仙人掌（PlantReCactus）本发对气球僵尸 +5 伤害。
	 * fire_bullet_proj() 按发射者置 1，命中侧 battle.c::bullet_hit 里
	 * 按「目标还挂着气球」加 RECACTUS_BALLOON_BONUS；其余弹经 memset
	 * 恒 0，普通仙人掌 / 骄阳仙人掌不受影响。 */
	int   balloon_bonus;
	/* v386：仙人掌尖刺对空中单位的固定加伤（CACTUS_AIR_BONUS=10），
	 * 命中侧临时加到 b->dmg，结算后立即还原，不污染后续穿透目标。
	 * v399：仙人掌系改走 air_double（对空 ×2），本字段暂无置位者。 */
	float air_bonus;
	/* v285：骄阳仙人掌的骄阳尖刺（saveName = PlantSunCactus）。
	 * 只用来做三件事：
	 *   · 绘制侧换成独立贴图（S_PROJECTILE_SUNCACTUS）；
	 *   · 命中侧给被命中的单位挂 5 秒 ×5dps 灼烧（v321 由 10 降到 5）；
	 *   · 命中侧判「仍在空中的 ZombieBalloon*」时伤害 ×1.5（v321），
	 *     且这一发不被气球消耗（Bullet.balloon_pass）。
	 * 伤害（40）来自 td_plant.h 的 projectileDamage，穿透 4 只由
	 * pierce_left 负责，两者都不经过这个位。与 sunfire 互不相干。 */
	int   sunspike;

	/* ---- v208 小猫向日葵的「萤火虫阳光」-------------------------------
	 * mote=1 的弹不是飞出去的子弹，而是一颗停在草地上闪烁的小阳光：
	 *   · 由 battle_plant_mote_behavior.c 独占推进（弹道模块跳过）；
	 *   · mote_ax/ay 是停留锚点（优先挑附近有雾的格子，否则就近停在花身边）；
	 *   · 没有僵尸时在锚点周围小范围随机游走 + 呼吸式闪烁；
	 *   · 一旦本行有僵尸，全部扑上去（battle_plants.c 里改 vx/vy 直线追），
	 *     命中结算 20 伤并掉 15 阳光。
	 * mote_t 是相位计时，mote_wait 是下一次换游走点的倒计时。 */
	int   mote;
	float mote_t;
	float mote_wait;
	float mote_ax, mote_ay;
	float mote_ox, mote_oy;   /* v297：被骄阳植物认领时的「起飞点」世界坐标，
	                           * sunpea_wake_tick 按倒计时进度从这里插值出
	                           * 飞向植物的弧线（此前一直是闲置字段） */
	int   mote_row, mote_col; /* 归属格（每株上限 / 归属统计用） */
	int   mote_owner_slot;    /* owner cell/slot, coupled with owner identity */
    uint64_t mote_identity;       /* current Bullet life, zero = invalid */
    uint64_t mote_owner_identity; /* original producing Plant life */
    uint64_t mote_claim_identity; /* receiving Plant life, zero = unclaimed */
    int mote_claim_row, mote_claim_col, mote_claim_slot;

	/* ---- v213 西瓜坚果的「半尺寸西瓜弹」-------------------------------
	 * 西瓜坚果（PlantMelonnut）与西瓜投手共用弹种 Melon(20)，图元不能动，
	 * 只能按**单发**缩：fire_bullet_proj() 按发射者置 1，battle_render.c
	 * 画弹时把绘制高度乘 MELONNUT_ART_SCALE(0.5)。只影响观感，不改碰撞。 */
	int   half_art;

	/* ---- v215 两条按「落点格」结算的投手效果 -------------------------
	 * 都由 fire_bullet_proj() 按发射者置位，在 battle.c::projectile_impact()
	 * 落地时读取；普通投手弹恒 0。
	 *   jala_fire     川菜投手本发抽中 10%：落点放一团火爆辣椒火焰 + 500 伤，
	 *                 并把这一发弹丸贴图换成 Jala（辣椒）。v279 起普通弹
	 *                 恒定是 JalaCabbage（球），辣椒只出现在这一发。
	 *   land_cell_all 玉米卷迫击炮：落点**当前格全体**吃伤害 + 每只独立抽黄油。
	 *                 置位时 battle_projectiles.c 跳过通用单体命中，避免重复伤害。 */
	int   jala_fire;
	/* v316：这一发 jala_fire 的火焰伤害。0 = 用 JALAPULT_FIRE_DMG(500)，
	 * 只有辣椒小喷菇会填 JALA_PUFF_FIRE_DMG(50)。
	 * 单独开一个字段而不是加一个 bool 分支，是因为「概率」和「伤害」是两个
	 * 独立的可变项 —— 以后要调成 5% / 80 点只需改一个宏，不必再动结构体。 */
	float jala_fire_dmg;
	int   land_cell_all;
	/* ---- v296 辣椒大炮菇（PlantPowShroom，维护者 2026-11-15）-------------
	 * pow_blast = 1：这一发是辣椒大炮菇的炮弹（fire_bullet_proj() 按发射者
	 * 置位）。命中时由 battle.c::powshroom_after_hit() 结算：
	 *   · 逐只挂火焰烧灼（10dps × 3s）+ 红热；
	 *   · 以命中格为中心 3x3 内每只再吃 50% 弹伤；
	 *   · 每发只抽一次 10%：抽中则该 3x3 全体再吃 100 点，走灰烬通道
	 *     （damage_zombie_ash），被这一下打死的化成灰。
	 * 只影响命中附加效果，弹道 / 伤害主体仍是通用通道。 */
	int   pow_blast;

	/* ---- v217 传送猫尾草：弹丸「渐隐 -> 瞬移 -> 渐现」----------------
	 * tp=1 的弹由 battle_projectiles.c::tp_exclusive() 独占「出手到命中前」
	 * 这一段（v221 起共 0.30 秒）：
	 *   phase 0  0.18s 全屏追踪飞行，期间不结算命中
	 *   phase 1  0.12s alpha 1 -> 0        （出手 0.3 秒内整颗消失）
	 *   瞬移到当前锁定目标附近 2 格内
	 *   phase 2  0.10s alpha 0 -> 1        （忽然渐现）
	 *   phase 3  tp 清零，交回普通 update_track() 正常命中
	 * tp_t 是当前阶段秒数，tp_alpha 是渲染透明度 0..1。其它弹 memset
	 * 后 tp=0，完全不进入这条路径。
	 * tp_zap（v221）：同一发弹的「命中时是否抽 10% 把僵尸送回 1.5 格」。
	 * 它**要活到命中那一刻**，所以不能在 phase 3 随 tp 一起清掉。 */
	int   tp;
	int   tp_phase;
	float tp_t;
	float tp_alpha;
	int   tp_zap;

	/* ---- v310 宝藏树桩：宝箱弹 ------------------------------------------
	 * chest_bullet  1 = 本发是宝箱弹（Chest），任何树桩不得再吞它。
	 * chest_cd      > 0 = 出膛后的「免收集帧数」（v310 防同株立刻二次吞，
	 *               形成永远打不出去的死循环）；每帧递减到 0。
	 *               < 0 = v313 永久不可收集：宝箱弹命中后爆出来的 6 发，
	 *               不再进入任何树桩的收纳槽，否则一行多株能链式叠加
	 *               「每 6 发白拿一发宝箱伤」而子弹数永不衰减。
	 *               负值不参与递减，见 battle_richwood_update()。
	 * chest_n / chest[]  打包的 6 枚原弹；命中时由
	 *               battle_richwood_on_hit() 重新生成继续飞行。 */
	int chest_bullet;
	int chest_cd;
	int chest_n;
	ChestStored chest[CHEST_MAX];
} Bullet;
enum { AIR_FIRST_TERRAIN_ARC = 2, AIR_FIRST_ICE_ARC = AIR_FIRST_TERRAIN_ARC };
#define BULLET_CAMP_PLANT  0
#define BULLET_CAMP_ZOMBIE 1

/* ---- v221 传送猫尾草命中的附带效果：把僵尸「渐隐 -> 后退 1.5 格 -> 渐现」----
 * 概率抽在 battle.c::bullet_hit()，状态机在 battle_zombies.c::zombie_try_tp_fade()，
 * 渐隐只压渲染 tint 的 alpha 通道（battle_render.c）。
 * Zombie::tp_phase 0 = 不在传送中；1 = 渐隐；2 = 渐现；
 * v318 追加 3 = 魔法版渐隐、4 = 魔法版渐现。tp_alpha 0..1。 */
#define ZTP_CHANCE      0.10f
#define ZTP_FADE_SEC    0.22f   /* 渐隐 / 渐现各自的时长 */
#define ZTP_BACK_CELLS  1.5f    /* 向后（远离植物一侧）传送的格数 */

/* ---- v318 魔法猫尾草：SpikeMagic 命中的「淡紫渐隐 -> 后退 1 格 -> 渐现」
 * 完全复用上面那组 Zombie 字段（tp_phase / tp_t / tp_alpha），只用
 * tp_phase 的 3 / 4 两个新取值区分流派 —— **不新增任何结构体字段**，
 * CkptHeader.game_size 不变，旧中途存档继续可读；v221 的 0/1/2 路径
 * 与 ZTP_* 三个常量一个字都没改。
 *
 * 边界另算：v221 用的是 battle_offscreen_right_limit()（「完全出屏才回收」
 * 的线），1.5 格够不到；魔法版钳到 LAWN_RIGHT_S（草坪右缘 = 屏内最右侧可见
 * 处），且位移只允许 +x：本来就站在边界外的入场僵尸不会被 clamp「往前拉」。
 * LAWN_RIGHT_S 在 battle_geometry.h，只在使用点展开。
 * v331：后退格数 3 -> 1（「稍微改少一点」），钳制线与 +x 守卫都不动。 */
#define MZTP_CHANCE      0.30f
#define MZTP_FADE_SEC    0.22f   /* 与 v221 同一节奏 */
#define MZTP_BACK_CELLS  1.0f
/* 淡紫乘法染色的目标 RGB 与最大混合强度。tint 是逐通道乘色，255 = 不染；
 * 蓝保持满值、红绿各压一档 -> 泛紫。
 * 数值是拿 `work/cattail-magic-v318/purple_candidates.png` 对真实
 * ZombieNormal 精灵逐档目视定的：最初 (215,185,255)x0.80 的有效色只有
 * (223,199,255)，在乘色通道下与原色几乎看不出差别；改到 (195,145,255)x1.00
 * 才是明显的「淡紫」而没压成深紫剪影（(175,115,255) 就太暗了）。
 * 注意本引擎的 tint **只能乘、不能加**，所以做不到加法提亮的浅紫光晕，
 * 落地效果是「明显泛紫的冷色调 + 渐隐」，这是该通道的上限。
 * 渐隐阶段满紫，渐现阶段随 alpha 回升线性褪回原色（见 battle_render.c）。 */
#define MZTP_PURPLE_R    195
#define MZTP_PURPLE_G    145
#define MZTP_PURPLE_B    255
#define MZTP_PURPLE_MIX  1.00f
/* ---- v330 魔法猫尾草的第二条命中效果：20% 变形成普通僵尸 ----
 * 与上面的 30% 传送是**两次独立抽签**，同一发可以两样都中。变身走
 * battle_zombie_transform_type()；血量按「命中前 hp/max_hp」等比缩到新
 * 僵尸的最大血，不是回满。云雾直接复用模仿者变身的 IMPACT_IMITATER_MORPH。
 * 免疫名单见 battle_zombie_magic_morph_immune()，不新增 Zombie 字段。 */
#define MZTP_MORPH_CHANCE  0.20f
#define MZTP_MORPH_LIFE    0.6f   /* 与模仿者变身云雾同一时长 */

typedef struct {
	int used;
	float x, y;
	float vy;
	float life;
	/* v215：这个字段不再是「倒计时」，退化成一个**可收集资格标记**：
	 *   >= 0  可被商店自动收集挑中（哪一枚、什么时候，由 Game.sun_auto_cd 定）
	 *   <  0  不参与自动收集（商店没买 / 正被骄阳豌豆射手锁定）
	 * 名字保留是为了少改渲染与存档；语义变了，别按旧意思读。 */
	float auto_collect_timer;
	int value;
	/* v197 我是僵尸：1 = BrainSun（原作 SunBrain.png），0 = 普通阳光。
	 * 两者共用同一个池 / 同一套收集入账，只差渲染贴图与判负时的可见性。 */
	int brain;
	/* v214 骄阳豌豆射手只认「天上掉下来的阳光」——由
	 * battle_world_spawn_sky_sun() 置 1；植物产出的阳光一律 0。
	 * 吸收式唤醒见 battle_plants.c::sunpea_wake_tick。 */
	int from_sky;
	/* v114 拾取飞行动画：flying=1 时 x/y 是飞行中的当前位置，
	 * fly_x0/fly_y0 是起点，fly_t 是 0→1 的进度，到达阳光卡槽即入账消失。 */
	int flying;
	float fly_x0, fly_y0;
	float fly_t;
	/* v222 骄阳豌豆射手吸收中被「拎住」：1 = 正在被拉向植物，
	 * battle_world_update_pickups 的落地重力这一段要让位，否则它会一边被
	 * 吸一边被 70/s 的重力往下拽（植物在 3 行以上时基本拉扯不动）。 */
	int sucked;
	/* v303 全息向日葵的「科技阳光」：收集后不进阳光栏，而是飞进卡槽变成
	 * -25 的降价池（Game.tech_discount）。与 BrainSun 互斥。 */
	int special_kind; /* SunSpecialKind; retains the checkpoint field layout. */
	/* v305 灵感菇的「灵感」：与阳光 / 科技阳光共用同一个池、同一条点击与
	 * 飞行链路，但收集后不加阳光、不进降价池 —— 飞到灵感菇卡槽、给所有卡
	 * 各减自身 cd_max/6。渲染换成 assets/game/Inspiration.png。
	 * 注意：所有 spawn 入口都必须显式写这个字段，池位复用时不能留旧值。 */
	int insp;
} Sun;

enum SunSpecialKind { SUN_SPECIAL_NONE, SUN_SPECIAL_TECH, SUN_SPECIAL_MAGIC };

typedef struct {
	int plant_type;
	int cost;       /* 当前有效费用 = base_cost - 全息卡牌投影降费（下限 0） */
	int base_cost;  /* 未经任何修正的原始费用；传送带免费卡为 0。
	                 * v76：每帧重算 cost 时必须以它为基准，否则
	                 * 「铲掉投影后费用回升」和「传送带免费卡」都会算错。 */
	float cd, cd_max;
	/* v38 备用物资掉的免费卡：一次性，种掉后从卡槽移除（原作
	 * SpawnPacket 生成 TowerDefenseInGamePacketShow，拾取后免费用一次） */
	int once;
    float belt_x; /* 传送带卡片实时位置，普通卡不使用 */
	/* v92 模仿卡（原版 PvZ1 机制）：imitater=1 时 plant_type 存的是
	 * 「被模仿的目标」，卡面/费用/CD 全按目标算，但种下去先长成模仿者，
	 * 过一会再变身成灰色的目标植物。这样一张卡同时具备「目标的外观与数值」
	 * 和「模仿者自己的种植过程」，且与目标本体各自独立冷却。 */
	int imitater;
	/* v127 金卡层数（太阳神咖啡豆 Cover(... PACKET_TYPE.GOLD)）。
	 * 用这张卡种下时按层数产 50 阳光并唤醒新株；重复触发 count++ 叠加。
	 * 原作叠加的是 CardActionBehaviorChangePacket.count，这里是等价的层数。 */
	int gold;
	/* v129：>0 表示这是一张魅惑僵尸卡，值为 TD_ZOMBIE_DEFS 下标 + 1。
	 * plant_type 此时只是占位（卡框/槽位），真正的单位由本字段决定。 */
	int zombie_type;
	/* v305：由灵感菇爆发替换来的蘑菇，本关 base_cost 已 -15；渲染层据此把
	 * 价格画成绿色黑描边并追加小「(-15)」。只改本局 seeds[]，仅本关有效。 */
	int insp_cut;
} Seed;

/* 草坪上的临时种子卡（原作 TowerDefenseInGamePacketShow）。
 * 选中后直接放置；未放置前实体仍在池中。 */
typedef struct {
	int used;
	int plant_type;
	float x, y;
	float life;         /* 剩余存活秒数，<=0 消失 */
	float blink;        /* <3s 时按此闪烁 */
    float fall_target_y, fall_speed; /* 雨卡下落到目标高度后停止 */
	int magic_tag;   /* v127 魔术咖啡豆封印卡标记；0 = 普通卡 */
	int zombie_type; /* v129：草坪上的临时魅惑僵尸卡，0 = 普通植物卡 */
} Packet;

#include "victory_sequence.h"
enum { ST_PLAY = 0, ST_WIN, ST_LOSE };

/* 弹池容量（v37 从 128 扩到 512）：
 * 豌豆炸弹一次喷 10 波 x 36 向 = 360 颗真弹，几乎同时在飞；
 * 128 的旧池装不下，弹幕会被静默截断。 */
#define BULLET_COUNT 512

/* ---- 地面掉落物实体（v74 起，v201 泛化）----
 * 原作 TowerDefenseGroundItemBase 家族：金币 / 银币 / 钻石，v201 起也承载
 * 巧克力与禅境花园盆栽。名字仍叫 Coin（改名会波及四十余处调用与存档字段），
 * 但语义已经是「场上可拾取的地面掉落物」，具体是什么由 kind 决定。
 *
 * 之所以复用这一个池，而不是为每种掉落物新建结构：
 *   · 上抛 + 落地 + 寿命 + 点击飞行 + 钱袋到账 + 自动收集 + 吸金磁这一整套
 *     行为，所有地面掉落物都是一样的；
 *   · 渲染、拾取半径、胜利 auto-collect、存档快照都已经按这个池写好了。
 * 新增一种掉落物只需要加一个 kind + 一个绘制分支 + 一条入账规则。
 * 「掉什么、概率多少」不在这里 —— 见 gameplay/loot_table.h。 */
typedef struct {
	int used;
	int kind;        /* COIN_KIND_*（v121 加银币；v201 加巧克力 / 禅境盆栽） */
	int value;       /* 收集时加的数值（原作 num）；非币类为 0 */
	int payload;     /* v201：LOOT_ZEN_PLANT 的品种（TD_PLANTS 1-based），其余为 0 */
	float x, y;      /* 屏幕坐标 */
	float vy;        /* 下落速度（出土上抛后落回） */
	float life;      /* 剩余存活秒数，<=0 消失 */
	float auto_collect_timer;
	/* v118/v119 拾取飞行动画（数值来自杂交版反编译 TowerDefenseCoinBase）：
	 * flying=0 场上待拾取；=1 正飞向钱袋 (554,524)，1 秒 cubic ease-out，
	 * 到达才写 coin_balance/coin_credit；=2 已入账，原地淡出 0.25 秒。
	 * v122：=3 被吸金磁拉住，正在飞向那株吸金磁（不是钱袋），到达即入账
	 * 并转 =2 原地淡出 —— 原作 MagnetCoinComponent 拉到位后调
	 * CoinGet -> coin.Collection()，玩家视角就是「币进了她身上」。 */
	int flying;
	float fly_x0, fly_y0;
	float fly_t;
	/* v122：flying==3 时的来源植物格（吸金磁死了就放币落回地面）。 */
	int mag_row, mag_col, mag_slot;
} Coin;
#define COIN_KIND_GOLD    0
#define COIN_KIND_DIAMOND 1
/* v121：原作有银币（CoinSilver.tscn / COIN_SILVER），移植此前只有 GOLD /
 * DIAMOND 两种。kind 只决定外观，金额仍由 value 决定；本轮只补绘制支持，
 * 不新增掉银币的关卡逻辑。 */
#define COIN_KIND_SILVER  2
/* v201：掉落池泛化成「地面掉落物」，新增两类非货币掉落。
 * 它们不进 coin_balance —— 入账规则见 battle_world.c 的 battle_world_grant_coin()：
 *   巧克力     -> app.chocolate（禅境花园加速道具库存）
 *   禅境盆栽   -> zen_place()，园子满了退化成等值金币
 * 吸金磁只吸币（is_coin_kind()），不会把巧克力/盆栽拉走。 */
#define COIN_KIND_CHOCOLATE 3
#define COIN_KIND_ZEN_PLANT 4
/* v313：黄金碎片掉落物的 kind(5) 已随亡语整套删除，编号不复用。 */
#define COIN_POOL_MAX 32

/* 只有这三种是「钱」。吸金磁、钱袋跳动、金币音效都以它为准。 */
static inline int coin_kind_is_money(int kind) {
	return kind == COIN_KIND_GOLD || kind == COIN_KIND_SILVER || kind == COIN_KIND_DIAMOND;
}

/* 拾取音：钻石有独立音效，钱币是 CoinPick，巧克力/盆栽用禅境拿到道具那声
 * Prize（与原版 FOLEY_PRIZE 同源，见 scene_zen.c）。三处拾取分支共用，
 * 避免以后再加掉落物时又漏改其中一处。 */
static inline const char *coin_pick_audio(int kind) {
	if (kind == COIN_KIND_DIAMOND) return "Diamond";
	if (coin_kind_is_money(kind)) return "CoinPick";
	return "Prize";
}

/* ---- v122 币面值与吸金磁参数 ----
 * 面值：金币 10 沿用杂交版 TowerDefenseCoinBase.num 默认值（v74 起就是这个数）；
 * 银:金:钻 = 1:5:100 取自原版 PvZ1 Coin::GetCoinValue
 * （PVZ-XPLAT-main/src/Lawn/Coin.cpp:1309）；钻石 100 与本工程禅境口径一致
 * （zen_garden.h 的 ZEN_COIN_DIAMOND）。 */
#define COIN_VALUE_SILVER  1
#define COIN_VALUE_GOLD    5
#define COIN_VALUE_DIAMOND 100

/* 吸金磁（原作 MagnetCoinComponent 字段默认值 / MagnetCoinComponent.cs:41-57）：
 *   magnetTime=5s 两次吸取的冷却；pullSpeed=5 每秒向植物插值 5 倍 dt；
 *   collectDistance=10 世界单位内算到手（拾取半径同源）；
 *   magnetNum=-1 不限数量（一次把场上所有可吸的币都拉过来）。 */
#define COIN_MAGNET_TIME          5.0f
#define COIN_MAGNET_PULL_SPEED    5.0f
#define COIN_MAGNET_COLLECT_DIST 10.0f

/* ---- v122 僵尸死亡掉币权重（v201 起仅作历史/回归基准）----
 * 直接抄杂交版 pck 里的 Asset/Config/FallingObject/ZombieDeathFallingObject.tres：
 *   weightItem = [ empty(weight=539), CoinSilver(50), CoinGold(10), Diamond(1) ]
 * 也就是每次僵尸死亡 89.83% 空、8.33% 银、1.67% 金、0.167% 钻。
 * （该表由 ZombieDeathComponent.cs:448 在死亡时 Pick 一次；移植版没有
 *  "Coins" 这个商店特性开关，按恒开启处理，见 §31 说明。）
 *
 * ⚠️ v201 起**实际掉落不再读这几个宏**：僵尸死亡的掷表改由
 *   gameplay/loot_table.c 的 LOOT_TABLE_ZOMBIE_DEATH 描述
 * （在那张原表基础上加了巧克力与禅境盆栽两项）。
 * 宏与 battle_world_coin_drop_kind() 保留，只是为了让 v122 的回归脚本能继续
 * 校验「原始四项比例没被改坏」。要调概率请改 loot_table.c，别改这里。 */
#define COIN_DROP_EMPTY_W    539
#define COIN_DROP_SILVER_W    50
#define COIN_DROP_GOLD_W      10
#define COIN_DROP_DIAMOND_W    1
#define COIN_DROP_TOTAL_W    (COIN_DROP_EMPTY_W + COIN_DROP_SILVER_W + \
                              COIN_DROP_GOLD_W + COIN_DROP_DIAMOND_W)

/* ---- 墓碑格（v74，原作 TowerDefenseGravestone）----
 * 占用一个格子、挡住种植与子弹的障碍物。hp 归零后消失。
 * 墓碑埋雷者 / 清墓碑家族（GravebusterComponent）要清除它。
 *
 * v80/v81：这一类不只墓碑。杂交版把宝箱（ChestCoin / ChestCoinGold）和符文石
 * （RuneStones 四兄弟）也放在 Asset/Anime/Character/GraveStone/ 下、配置类型同为
 * TowerDefenseGravestoneConfig，带 isChests / blocksPlanting —— 它们同样占格挡种植。
 *
 * 名字 → hp/外观 的总表在 orig/td_gravestone.h（16 条，gen_grave_tables.py 生成）。
 * 为了不让这个内部头依赖数据头，kind 在这里只声明成 int，取值语义见那张表。 */
typedef struct {
	int used;
	int row, col;
	int kind;         /* TD_GRAVE_LOOK_*（orig/td_gravestone.h），只影响外观 */
	float hp;         /* 原作 TowerDefenseCharacter.hitpoints */
	float rise;       /* v84：从地里钻出的进度 0..1，battle_world_tick_graves 推进 */
	int   variant;    /* v85：图集格号，0..19 石碑 20 种 / 20..35 各障碍专属帧 */
    float anchor_x;   /* dropped tube's exact screen position; other graves use col */
} Grave;
#define GRAVE_KIND_DUCK_TUBE 100
/* v175：32 -> 64。墓碑会一直留到被清掉，夜晚关多波累积很容易把 32 个池位占满，
 * 之后新事件里的碑会被 battle_world_spawn_grave_kind() 静默拒绝（返回 0），
 * 表现为「波次该长碑却没长」。Grave 只有 20 字节，多 32 个不值一提。 */
#define GRAVE_POOL_MAX 64

/* ---- v163：毁灭菇弹坑（原版 GridItem::GRIDITEM_CRATER）------------------
 * 原版 Plant.cpp:4395 的 SEED_DOOMSHROOM 分支在爆炸时
 *     mBoard->AddACrater(mPlantCol, mRow)->mGridItemCounter = 18000;
 * 游戏逻辑 100Hz（SexyAppBase.cpp:291 mSyncRefreshRate=100），故
 *   18000 / 100 = 180 秒总寿命；GridItem.cpp:238 counter<9000（过半，即
 *   90 秒后）改画淡化贴图；:231 counter<25（最后 0.25 秒）alpha 线性 255→0。
 * 这里只存格子与已存活秒数：水面 / 夜间 / 屋顶由渲染层按当前关卡判，
 * 与 DrawCrater() 的 IsPoolSquare / StageIsNight / StageHasRoof 一一对应。 */
typedef struct {
	int used;
	int row, col;
	float age;      /* 已存活秒数，battle_world_tick_craters() 推进 */
	/* v382：软弹坑（禁忌咖啡豆 buff 到期留下的坑）。
	 * 照样绘制、照样有寿命，但不拦种植（battle_world_crater_at 跳过）。 */
	int no_block;
} Crater;
#define CRATER_POOL_MAX  64
#define CRATER_LIFE_SEC  180.0f  /* 18000 @100Hz */
#define CRATER_FADE_SEC   90.0f  /*  9000 @100Hz：换淡化贴图的时刻 */
#define CRATER_ALPHA_SEC   0.25f /*    25 @100Hz：末尾线性透明 */

/* ---- v197：冰道（原作 TowerDefenseIceCap）--------------------------------
 * 冰车系一路碾过去会把地面压成一条冰面，从草坪右缘一直铺到「冰车走过的
 * 最左端」。原作是一个按行挂的 TowerDefenseGroundItemBase 节点：
 *     SetIceCapPos(line, pos)  ->  iceCap.length = max(length, mapSize.X - pos.X)
 *     TowerDefenseIceCap._PhysicsProcess: length 每被写一次就把 clearTimer
 *                                         重置回 clearTime(90 秒)，到点 QueueFree
 * 所以这里只需要每行存两样东西：冰面最左端（世界 x）与剩余寿命。
 *
 * 三个消费者（原作的判定位置）：
 *   1) 种植：TowerDefenseCellInstance.cs:1020 —— 冰面覆盖的格子不能种东西，
 *      除非这株的 plantGridType 含 GRAVESTONE / AIR（墓碑吞噬者、飞行植物）。
 *   2) 雪橇小队：TowerDefenseZombieBobsledVehicleBase —— requiresIce 的车
 *      只在有冰的行上跑，跑到冰面前缘就散架；createsIce 的车每帧刷新冰面。
 *   3) 火爆辣椒：TowerDefenseCharacter.cs:6443 —— 烧整行时把该行的冰清掉。 */
typedef struct {
	int   active;
	float front;   /* 冰面最左端（世界 x）。越小 = 铺得越远 */
	float timer;   /* 剩余秒数；被冰车每帧刷新回 ICE_TRAIL_LIFE_SEC */
} IceTrail;
/* 原作 TowerDefenseIceCap.clearTime = 90.0（.tscn 导出值），单位秒。 */
#define ICE_TRAIL_LIFE_SEC   90.0f
/* 冰面贴图原尺寸（Asset/Texture/.../TowerDefenseMap/Ice.png 152x72、
 * IceCap.png 28x72，从 pck 的 .ctex 解出来的原图）。横向按 152 平铺，
 * 前端用 28 宽的 IceCap 收边。 */
#define ICE_TRAIL_TILE_W     152.0f
#define ICE_TRAIL_ART_H       72.0f
#define ICE_TRAIL_CAP_W       28.0f
/* 铺冰的车辆在冰面上/非冰面上的速度倍率。
 * 原作 BobsledVehicleBase 的 iceSpeed / slowSpeed 是一对导出值（沙盒里
 * 拿不到具体数），图鉴只写了「沿冰道高速移动」「在冰道上快」。这里按
 * 「表内步速 13 ≈ 慢速档」取 2.0 倍作为冰上速度，约等于普通僵尸 17 的
 * 1.5 倍，读起来就是「滑得比走的快」。 */
#define ICE_TRAIL_SPEED_MULT 2.0f

/* ---- v198：地刺西瓜投掷物残留物（落点自由坐标，不占格） ----------------
 * 用户规格（2026-11-10）：西瓜落地按概率在**落点**（不吸附格心）留一个
 * 残留物，20% 破损瓜皮 / 5% 完整带刺球。两者都不是植物，不写进
 * world->plants[][]，所以不占格、不能被僵尸索敌/啃食、不挡种植。
 * 只存落点自由 x + 所在行/列（列只用于「同格多个残留只算一次伤害」、
 * 水面判定、爆炸/砸击范围），渲染与命中都按自由 x 走。
 *   full=0 破损：8 秒，对**正在移动**的普通僵尸造成普通地刺一半伤害
 *                （pb_spike() 默认 20 / 2 = 10）；车辆 500 后自毁。
 *   full=1 完整：15 秒，不伤普通僵尸；巨人砸击把它打碎成破损状态；
 *                车辆直接扎爆（等同地刺）后自毁。
 * 对车的伤害一次性，结算完立刻 used=0；静止（啃食/砸击/黄油/冰冻/
 * 弹射/击退/死亡/吹飞）僵尸完全不吃伤害。
 * 小丑自爆会清掉爆炸矩形内的残留物（见 battle_zombies.c）。
 */
typedef struct {
	int used;
	int full;       /* 1 = 完整带刺投掷物；0 = 破损瓜皮地刺 */
	float x;        /* 落点屏幕 x（自由坐标） */
	int row, col;   /* 落点所在格，仅用于去重 / 水面 / 爆炸 / 砸击 */
	float age;      /* 已存活秒数 */
} SpikeRind;
#define SR_POOL_MAX          48
#define SR_BROKEN_LIFE_SEC    8.0f
#define SR_FULL_LIFE_SEC     15.0f
#define SR_FADE_SEC           0.30f  /* 末尾线性淡出 */
#define SR_BROKEN_CHANCE      0.20f
#define SR_FULL_CHANCE        0.05f
#define SR_HALF_SPIKE_DMG    10.0f  /* 普通地刺 20 的一半 */
#define SR_VEHICLE_DMG      500.0f
#define SR_VEHICLE_KILL   10000.0f  /* 完整残留扎爆车辆，同 rake 口径 */
#define SR_HIT_RANGE_W       45.0f  /* 命中半宽（世界像素） */
#define SR_HIT_INTERVAL_SEC   1.5f  /* 同格结算间隔，多个残留不叠加 */
#define SR_BROKEN_W_W        88.0f  /* 破损贴图显示宽（世界像素） */
#define SR_FULL_W_W          72.0f  /* 完整贴图显示宽（世界像素） */

/* ---- v190：僵尸亡语坑洞（原作 TowerDefenseCraterN/K/NG/Imp）-------------
 *
 * 死灵法师 / 骷髅 / 重生法师 / 骷髅小鬼 的亡语：
 *   在地面上首次死亡时原地留一个专属坑洞，30 秒后借助坑洞复活。
 * 与原作一一对应的字段（TowerDefenseCrater.cs / WeatheringComponent.cs）：
 *   dieDownTime = 30.0s，dieDownFliters = [CraterWhole, CraterHalf]（2 阶）
 *   每 dieDownTime/stageMax*(stage+1) 秒进一阶 -> 第 2 阶到点 DieDown()
 *   -> SpawnWeatheredZombie(<同名僵尸>) 后坑洞自身 Destroy
 * 所以阶段切分点是 15s：0~15 完整、15~30 半塌、30s 复活。
 *
 * kind 决定「复活成谁」与图集行号，见 zombie_crater_art.h：
 *   0 Necromancer / 1 Skeleton / 2 NecromancerG / 3 ImpSkeleton
 * hypno：友军法师的坑洞复活的也是友军（原作 SpawnWeatheredZombie 会把
 * spawnHypnoses 带过去）。 */
typedef struct {
	int used;
	int row, col;
	int kind;       /* ZCR_ART_KIND_*（zombie_crater_art.h） */
	int stage;      /* 0 = whole，1 = half */
	float age;      /* 已存活秒数，zombie_crater_tick() 推进 */
	int hypno;      /* 复活阵营 */
} ZombieCrater;
#define ZCR_POOL_MAX  24
#define ZCR_LIFE_SEC  30.0f  /* TowerDefenseCraterN.res 的 dieDownTime */
#define ZCR_STAGES     2     /* dieDownFliters.Count */

/* ---- v165：砸罐子 / 破罐者（原作 TowerDefenseVase + TowerDefenseBattleProcessVase）
 *
 * 罐子占住一个格子、挡住种植；点一下起锤，OpenPot 播完砸开：
 *   packet > 0 → 植物，弹出一张免费一次性种子卡（Packet 池）
 *   packet < 0 → 僵尸，原地生成（索引 = -packet-1 指向 TD_ZOMBIE_DEFS）
 *   packet = 0 → 空罐（原作包名在本移植版没有对应角色）
 * shell 只影响外观：0=Normal(画问号) 1=Plant(画叶片) 2=Zombie(画僵尸脸)。
 * 数据表 orig/td_vase_levels.h，美术 vase_art_catalog.h。 */
typedef struct {
	int used;
	int row, col;
	int shell;        /* VASE_SHELL_* */
	int packet;       /* 内容编码，见上 */
	float hammer_t;   /* >0 = 锤子正在挥（0.4s 后砸开），见 battle_vase.h */
	/* v166：0..1，罐子被光照亮后前壳淡出、露出内容的比例。
	 * 原作 TowerDefenseVase.BatchUpdate() 每帧算：
	 *   showPacket = packetConfig && LightDetectionComponent.CheckShow()
	 * 命中后 SetFrontShellRevealed(true) 把前壳 alpha 压到 0、卡片淡入。
	 * CheckShow() 扫 detectionRadius(=1，含中心) 的方形范围，
	 * 任一格 HasLight()（= 有 physiqueTypeFlags & 64 的角色，路灯花那类）即为真。 */
	float reveal;
	/* v287：阳光罐（packet == VASE_PACKET_SUN）里装几枚阳光币。
	 * 原版 mSunCount = Rand(3)+1，铺罐时用场景 RNG 现算存这里，
	 * 开罐时按这个数量逐枚落地。非阳光罐恒为 0。 */
	int sun_count;
} Vase;
/* 单关最多 63 个罐（VaseLevel9/10/19/20/25「大局观」等），留一倍余量。
 * tools/check_vase.py 会核「实际最大罐数 <= VASE_POOL_MAX」。 */
#define VASE_POOL_MAX 96

/* life = 自定义存活秒数；0 表示沿用 IMPACT_LIFETIME_SEC。
 * 大喷菇雾气等持续特效按攻击周期设 life，让喷射在整个周期内不中断。
 * 追加在末尾：现有 4 元素初始化器会自动把 life 置 0，行为不变。
 * dir（v195）= 雾团喷射朝向，只对 kind 11（大喷菇雾）有意义：
 *   0 右 / 1 下 / 2 左 / 3 上（屏幕坐标顺时针）。
 * 增压大喷菇是十字索敌，四向各自独立成团，所以同一株可以同时存在
 * 2~4 个不同 dir 的 kind 11。同样追加在末尾，老初始化器自动置 0 = 右。
 *
 * v302：x2 / y2 = 线段的另一端（只对 kind 42 电磁电流有意义）。
 * 老初始化器（只给前 4~6 个字段）会把它们置 0，等于「零长度线段」，
 * 因此除 kind 42 之外没有任何绘制分支会读这两个字段。 */
#define IMPACT_EMP_CURRENT 42   /* 电磁路灯花：成对放电的电流线段 */
/* v325 电磁路灯花的光环放电（用户 2026-11-26 报「看不出光环是怎么攻击的」）。
 * 与 kind 42 共用 x2 / y2 语义，靠 dir 分流两种表现：
 *   dir = 0  以 (x,y) 为心的椭圆电场环（不读 x2 / y2）
 *   dir = 1  从 (x,y) 打到 (x2,y2) 的一道电弧（任意方向，点阵阶梯）
 * 老初始化器只给前 6 个字段，dir 自动为 0 = 「环」，不会误画成电弧。 */
#define IMPACT_EMP_AURA    44
#define IMPACT_IMITATER_MORPH 43
#define IMITATER_TRANSFORM_SEC 1.2f
#define IMITATER_MORPH_SEC 0.4f
typedef struct { float x, y, age; int kind; float life; int dir; float x2, y2; } ImpactVisual;
typedef struct {
    int remaining, row, air_hit;
    float x, y, timer;
    ZombieHandle target;
} GloomBurst;

/* ---- v88：巨人砸扁残影 -------------------------------------------------
 * 原版 Plant::Squish() / Zombie::SquishAllInSquare()：被巨人（或车类）
 * 砸死的角色不是正常播死亡动画，而是「压成一张饼」贴在地上停一会儿
 * （mSquished=true, mDisappearCountdown=500）。移植版实体死亡即出池，
 * 所以单独留一个纯视觉池；不占格子、不参与索敌/伤害。 */
#define SQUASH_POOL_MAX 16

/* ---- v313：压扁残影的画面快照 ------------------------------------------
 * 维护者 2026-11-15：「不能是立绘，应该改成当前帧动画。直接被压扁就行，
 * 也不要加颜色遮罩」。
 *
 * 这几项就是 battle_render.c::draw_plant_layer() 需要的一整份输入，取自
 * 被碾 / 被砸**那一刻**的 Plant。捕获必须在 plant_destroy() 之前
 * （used 归零之后槽位里什么都读不到），之后这株植物不复存在，只能靠这份
 * 快照把「当时正在播的那一帧」重新画出来再纵向压扁。
 *
 * 字段逐项对应绘制参数：
 *   time         Plant.visual_time —— 待机时钟（决定 Idle 页第几帧）
 *   state_time   PLANT_STATE_* 分支自己的时钟（受伤页 / 上膛 / 趴下…）
 *   action_time  一次性动作（开火 / 攻击 / Block）已播秒数
 *   state        PLANT_STATE_IDLE / DAMAGE1 / DAMAGE2 / …（0 = 待机基底）
 *   action       PLANT_VISUAL_*（0 = 没有动作页覆盖）
 *   gray / facing  模仿者灰态 / 朝左
 *   x / fy / h  绘制锚点：格心 / 脚底（已含屋顶坡度与底座抬高）/ 站立高度
 * 全部为 0（h <= 0）表示这份快照无效，提交时直接丢弃。 */
typedef struct {
    float x, fy, h;
    float time, state_time, action_time;
    int   state, action, gray, facing;
} PlantSquashSnap;

typedef struct {
    float x;           /* 屏幕 x（渲染时按 row 重算脚底 y，屋顶斜坡才对得上） */
    float h;           /* 原站立高度（绘制时压扁）；0 = 池位空闲 */
    float age;
    int row;
    int is_plant;      /* 1 = 植物（v313 起用冻结帧 + 压扁），0 = 僵尸 */
    int type;          /* TD_PLANTS / TD_ZOMBIE_DEFS 的下标 */
    int charmed;       /* 旧版紫红染色位：v313 起植物不再染色，保留字段不用 */
    PlantSquashSnap snap;  /* v313：那一帧的完整画面参数（唯一绘制依据） */
} SquashVisual;

/* v112：砸击残影暂存。
 * 一锤会同时砸扁宿主和罩着它的护盾壳，但「谁被砸扁」只有 plant_destroy()
 * 知道（壳是它内部连带摘掉的），而「怎么画」只有渲染侧知道。两边靠这张
 * 小表对接：销毁入口记账，砸击结算末尾统一推成 SquashVisual 再清空。
 * 容量按「一格最多几株」留余量，满了就丢（宁可少一张饼，不能越界）。 */
#define SMASH_HUSK_MAX 8
typedef struct { int type, row, col; PlantSquashSnap snap; } SmashHusk;

/* ---- v124 坚果保龄球：游离球池 ----
 *
 * 为什么保龄球不能留在 plants[] 槽位里（v122/v123 的老实现）：
 *   1) 僵尸索敌走 zombie_find_plant_in_col() 遍历 plants 槽位，滚到僵尸脚边的
 *      球会被当成「挡路的植物」啃起来 —— 球应该是一颗无生命实体，啃不动。
 *   2) 球滚出去了但槽位仍 used=1，同一格再也种不下第二颗，做不出原作
 *      「种下立刻滚走、格子立刻空出来、可以对着同一格连点连发」的手感。
 *
 * 所以保龄球是独立实体：种下即在 balls[] 里生成一颗，格子立刻恢复空。
 * 更新 / 渲染 / 销毁三条链路都只认这张表，完全不碰 plants。
 *
 * 坐标语义与植物绘制锚点一致：x = 格心横向位置，y = 底边锚点（屏幕像素）。
 * 速度归零的初值交给首帧（started=0）取随机，避免种植入口依赖 effects 的 rng。
 * 原作参数：rollXVelocity 200~250、rollYVelocity 250、offscreenDestroyMargin 300。 */
#define BOWLING_POOL_MAX 24
typedef struct {
	int   used;
	int   type;       /* TD_PLANTS 下标 */
	float x, y;       /* 自由坐标（x = 中心，y = 底边） */
	float vx, vy;
	int   started;    /* 0 = 首帧取初速并用（播滚动音） */
	int   hits;       /* 累计命中数（金币递增表 hitCoinRewards） */
	int   last_row;   /* 行去重（原作 hitLineSave），-1 = 无 */
	float spin;       /* 自转累积弧度（sprite.Rotate(vx/1000) 的等价积分） */
} BowlingBall;

/* ---- v125 亡语原地接替（装甲高坚果 / 坚果 ABC / 抽奖盒子）----
 * 语义：本株死亡、槽位释放之后，在同一格长出另一株。
 *   type  : 要长出来的植物类型（已解析成 TD_PLANTS 下标）
 *   stage : 装甲高坚果的 dieNum；其余 0
 *   hp    : >0 时覆盖落位血量（装甲高坚果各阶段 6000/4000/2000）
 *   delay : 剩余延迟秒；0 = 下一帧落位
 * 队列满就丢弃 —— 接替是锦上添花，不该为了它去扩池子。 */
#define DEATH_RESPAWN_MAX 16
typedef struct {
	int   type;
	int   row, col;
	int   stage;
	float hp;
	float delay;
} DeathRespawn;

/* ---- v127/v128 魔术咖啡豆：卡片封印 + 30s 复原 --------------------------
 * 原作 MagicBean.Explode() 把同格一个角色（PickTarget 优先僵尸、否则植物）
 * 连同 SaveCharacter() 存档封进一张存活 30s 的卡：玩家在 30s 内把卡用掉
 * = 角色永久消失；没用掉则 RestoreCardTarget() 原地重建并 ApplySavedState()。
 * 移植版没有僵尸卡，用一张随机植物卡当载体；magic_tag 用来认卡：packet
 * 槽被复用时会 memset 清零，复原计划据此判定「卡已被用掉 / 被覆盖」。
 * 卡的 life 比 timer 多 1 秒，避免 battle_world.c 的到期清理抢在前面。
 *
 * v128：**改为全量存档**。此前只存 hp/max_hp/freeze/hypno，护甲阶段、
 * buff（黄油/樱桃/弹射/减速）、各类组件计时、成长、动画进度、die_stage、
 * asleep 全丢。现在封印瞬间把整个 Plant / Zombie 结构体原样 memcpy 进
 * snap（等价原作 TowerDefenseCharacterSaveConfigCSharp），复原时整块写回；
 * 结构体以后再加字段也自动进存档，不会漏。
 * 唯一不能跨 30 秒复活的是「代际句柄 / 新身份」：僵尸 generation 取新槽
 * 的值，植物的 ZombieHandle 目标与进行中的一次性动作在复原时清零。 */
#define MAGIC_RESTORE_MAX  8
#define MAGIC_RESTORE_TIME 30.0f
typedef struct {
	int   used;
	int   packet_slot;   /* 1..PACKET_POOL_MAX */
	int   tag;           /* 对应 Packet.magic_tag */
	int   is_plant;      /* 0 = 僵尸，1 = 植物 */
	int   type;          /* ztype 或 plant type（重建入口用） */
	int   row, col, slot;/* 封印时的格位；slot 仅用于对账（同型槽位恒定） */
	float x;             /* 僵尸复活位置（屏幕坐标） */
	float timer;
	union {
		Plant  plant;
		Zombie zombie;
	} snap;
} MagicRestore;

/* ---- v181：护甲精灵（磁力吸附 / 打爆掉落演出）-------------------------
 * 关键前提：护甲在烘焙里是**独立图层**
 *   <Folder>/<Folder>_<Clip>__armor_<kind>[_stageN].png
 * 与 body 同 cell、同帧序，**只含护甲像素**。所以「把护甲从僵尸身上摘下来」
 * 不需要抠图 —— 僵尸 armor=0 后原图层自然不画，这里把同一张图层画到别处：
 *   ① 磁力吸附（mode 0）：从僵尸原位起飞，落到磁力植物身上后缩小消失
 *      （原作 MagnetComponent.ArmorBreakDown 的 magnet.Scale 1→0）；
 *   ② 打爆掉落（mode 1）：从头顶抛出、按重力落地，落地后停留再淡出
 *      （原作 Prefab/TowerDefense/DamagePart/DamagePartDrop.tscn，
 *        DropGravity=1960、height=60、落地 ScheduleLandingFade）。
 *
 * 只对有独立图层的护甲有效：铁桶/路障/铁门/杂交橄榄球盔有；普通橄榄球
 * 僵尸（ZombieFootball）的头盔是烘进 body 的，没有图层，接不了。 */
#define ARMOR_FLY_MAX 12
typedef struct {
    int row;          /* 来源僵尸所在行，用于场景遮挡。 */
    int   used;
    int   mode;        /* 0 = 飞向磁力植物；1 = 打爆掉落 */
    float age;
    float dur;         /* mode 0：吸附飞行时间；mode 1：落地淡出时间 */
    float hold;        /* 落地/到达后的停留时长 */
    float x0, y0;      /* mode 0：起点；mode 1：当前左上角 */
    float x1, y1;      /* mode 0：终点。mode 1 不用（走物理积分） */
    float arc;         /* mode 0 保留；mode 1 已改走重力积分 */
    float w, h;        /* 绘制尺寸（屏幕像素） */
    /* v189：mode 1 改成和头颅掉落同一套物理（见 battle_zombies.c
     * battle_zombies_update_parts）：初速 + 重力 + 自转，落地擦地再淡出。 */
    float vx, vy;      /* 速度（屏幕像素/秒） */
    float fall_top, rot; /* 下落起点（画布顶，屏幕像素）与当前角度（弧度） */
    float ground;      /* 该行的地面线 y（cell_foot） */
    float frac;        /* 护甲像素底边在画布里的比例，落地按它对齐 */
    /* v190：护甲 bbox 中心在画布里的归一化坐标 —— 自转的支点。
     * 护甲条是整帧画布（护甲只占中间一小块），绕画布中心转会绕着一个
     * 看不见的轴甩大圈；绕本体中心转才是真翻滚。0.5/0.5 = 画布中心。 */
    float piv_x, piv_y;
    float land_t;      /* 落地后的计时（秒） */
    int   landed;      /* 1 = 已落地，进入擦地/淡出阶段 */
    char  page[160];   /* 护甲图层路径 */
    int   frames;
    int   frame;       /* 取第几帧 */
    int   fw, fh;      /* 单帧纹理尺寸 */
} ArmorFly;

typedef struct {
    ImpactVisual impacts[IMPACT_POOL_MAX];
    GloomBurst gloom_bursts[GLOOM_BURST_POOL_MAX];
    SquashVisual squashes[SQUASH_POOL_MAX];
    SmashHusk smash_husks[SMASH_HUSK_MAX];  /* v112：本帧被砸扁的植物暂存 */
    int smash_husk_n;
    ArmorFly armor_fly[ARMOR_FLY_MAX];      /* v181：护甲吸附 / 掉落演出 */
	float sun;
	/* v303 科技阳光降价池（单位：阳光）。每收集一枚 +25；种卡时按这张卡
	 * 实际吃掉的降额扣减，超额部分留到下一张 —— 用户口径「25 的卡用掉
	 * 25，池里还剩 50，下一张仍然 -50」。 */
	int tech_discount;
    int64_t coin_balance, coin_credit;
    /* v201：本局捡到的巧克力，等 app 取走后写进存档（与 coin_credit 同款
     * 「战斗只管记数、app 负责落盘」的分工，避免 battle 层直接依赖 app）。
     * 战场上限 99，超出部分丢弃 —— 它只是道具，不至于爆掉 int。 */
    int loot_chocolate_credit;
    /* v201：捡到的禅境盆栽，排队等 app 入池。
     * 为什么不在战斗里直接 zen_place()：zen 模块的独立性约定是
     * 「zen_model.c 不依赖 battle」（见 zen_garden.h 头注释），反向依赖会
     * 把 host 侧只编译 battle_world.c 的回归测试拖进 zen 的链接依赖。
     * 队列长度 4 够用：掉落本身是 0.3% 级的小概率，一帧最多收几颗。
     * 队列满 / 园子满时由 grant 折成钻石价，不会凭空消失。 */
    int loot_zen_credit[4];      /* TD_PLANTS 1-based type；0 = 空位 */
    int loot_zen_credit_count;
    /* v202：礼盒能不能掉 —— 由 app 每帧同步「禅境已激活 && 温室还有空盆」
     * （原作 ZenGarden::CanDropPottedPlantLoot()，未激活时盆栽概率直接置 0）。
     * 战斗层不认识 zen 模块，只认这个开关，分层不被打破。 */
    int zen_loot_enabled;
    /* v125：每次「点击拾取成功」+1 的单调计数。app.c 用它取拾取事件脉冲，
     * 不再靠 flying 状态的上升沿（禅境漏判、连续拾取也拿不到边沿）。 */
    int coin_pick_events;
    uint32_t shop_features;
	/* 每格 TD_SLOT_COUNT 个槽位（原作 slot 字典的移植版）。
	 * v161：维度用编译期上限 GRID_MAX_*，本关有效范围由 g.rows/g.cols 限定。 */
	Plant plants[GRID_MAX_ROWS][GRID_MAX_COLS][TD_SLOT_COUNT];
	/* v124：游离保龄球（不占槽位，见 BowlingBall 注释） */
	BowlingBall balls[BOWLING_POOL_MAX];
	Zombie zombies[ZOMBIE_COUNT];
	Bullet bullets[BULLET_COUNT];
	Sun suns[SUN_POOL_MAX];
    float sky_timer; /* Per-battle sky-sun clock; reset and save with the world. */
    /* v215：商店「自动收集阳光」的全局冷却。收走一枚置 SUN_AUTO_SEC。
     * battle.c 开局 memset(&g,0) 即 0，所以第一枚落地的阳光立刻可收，
     * 之后每 6 秒一枚。 */
    float sun_auto_cd;
    float packet_rain_timer;
    ConveyorState conveyor;
    int conveyor_active;
	Packet packets[PACKET_POOL_MAX];    /* 草坪上的临时种子卡 */
    int selected_packet; /* 0=无，1..PACKET_POOL_MAX 对应实体索引+1 */
	Coin   coins[COIN_POOL_MAX];        /* v74 金币/钻石掉落物 */
	/* v278：spent = 本局草耙已被僵尸踩掉（才会扣库存）；memset 清零。 */
	struct { int active, row, col, sun, phase, target, spent; uint64_t target_generation; float elapsed; } rake;
	Grave  graves[GRAVE_POOL_MAX];      /* v74 墓碑格障碍 */
	Crater craters[CRATER_POOL_MAX];    /* v163 毁灭菇弹坑（限时淡化） */
	/* v197 冰道：每行一条（原作 iceCapList 就是一维、按行索引）。
	 * 冰车每帧把 front 往左推并刷新 timer；timer 归零整行冰消失。 */
	IceTrail ice[GRID_MAX_ROWS];
	ZombieCrater zcraters[ZCR_POOL_MAX];/* v190 僵尸亡语坑洞（30s 后复活） */
	SpikeRind spikerinds[SR_POOL_MAX];  /* v198 地刺西瓜落点残留物 */
	float sr_cell_cd[GRID_MAX_ROWS][GRID_MAX_COLS]; /* v198 同格伤害节流（不叠加） */
	Vase   vases[VASE_POOL_MAX];        /* v165 砸罐子的罐子 */
	int    vase_count;                  /* 还没砸开的罐子数（胜利判定用） */
	int    vase_level_inited;           /* 本关是否已经铺过罐（battle_start 复位） */
	/* v287：原版破罐者·无尽（GAMEMODE_SCARY_POTTER_ENDLESS）。
	 * vase_stage 就是原版 mSurvivalStage（0 起），每清完一轮 +1，
	 * extra = ClampInt(stage/10,0,8) 决定普通僵尸罐换几个巨人罐。
	 * battle_start() 会 memset(&g,0,...)，所以进关时天然从 0 开始。 */
	int    vase_endless;
	int    vase_stage;

	/* ---- v167 锤僵尸（原作 TowerDefenseHammerMode.cs）----
	 * 锤子跟着指针走，按下就砸；一次挥击只结算一次命中。
	 *   hammer_mode    = 1 本关是锤僵尸（battle_start 按关卡名设，见 battle_hammer.h）
	 *   hammer_has     = 1 已经有指针位置（PSV 松手后保持最后位置）
	 *   hammer_t       = 挥锤进度秒数，>0 表示正在挥，走完 HAMMER_STRIKE_SEC 归零
	 *   hammer_struck  = 本次挥击是否已结算（防止一次挥击连打）
	 *   hammer_hits    = 本关累计命中数（调试 / 结算显示） */
	float  hammer_x, hammer_y;          /* 屏幕坐标，与 z->x / cell_bottom 同一口径 */
	int    hammer_has;
	float  hammer_t;
	int    hammer_struck;
	int    hammer_hits;
	int    hammer_mode;

	/* ---- v193 我是僵尸（原作 TowerDefenseBattleProcessIZM.cs）----------
	 * 玩家扮演僵尸方：脑子货币走 world->sun，预设僵尸卡放在分界列右侧，
	 * 向左吃掉关卡预置植物阵，走到最左端吃掉该行脑子，吃光即胜。
	 *   izm_brain_mask  bit r = 第 r 行脑子仍存活
	 *   izm_stripe      原作 CurrentMapUseStripe.Row（1-based 分界列）
 *   izm_plant_alive 当前存活植物数（v197 起**仅统计**，不再参与经济）
 *   izm_fail_grace  开局判负宽限，避免空场瞬判
 * v197：脑子只能靠点击收集 BrainSun 掉落物入账（ProduceComponent 在 IZM
 * 下按满血 6 段、每被啃掉一段产一次）；没有任何「植物死亡即时入账」。 */
	int    izm_mode;
	int    izm_stripe;
	unsigned izm_brain_mask;
	int    izm_brain_total;
	int    izm_brain_eaten;
	/* v276：脑子是**可被啃的目标**，不再「走到边就消失」。
	 * 原作 Lawn/Challenge.cpp:4570 给 GRIDITEM_IZOMBIE_BRAIN 的
	 * mGridItemCounter = 70，Zombie::CheckIfPreyCaught() 每
	 * TICKS_BETWEEN_EATS(4) tick 调一次 IZombieEatBrain() 减 1（100Hz）：
	 *   70 × 4 = 280 tick = 2.8 秒啃完 -> SOUND_GULP + GridItemDie。
	 * 移植版按「秒」累计进度，多个僵尸同啃各推各的（与原作每只独立记账同口径）。
	 *   izm_brain_eat   每行被啃进度 0..1
	 *   izm_brain_flash 受击叠加白剩余秒数（原作 AnimateChewEffect 每次咬合
	 *                   把 mTransparentCounter 顶到 25，逐 tick 衰减） */
	float  izm_brain_eat[MAX_ROWS];
	float  izm_brain_flash[MAX_ROWS];
	int    izm_plant_alive;
	float  izm_fail_grace;
	/* v274：无尽关（IZM_LevelEndless）。endless=1 时吃光一轮脑子不判胜，
	 * 而是按原版 I,Zombie Endless 的做法整盘重来（新阵型 + 脑子回 150），
	 * izm_stage 就是原版 mSurvivalStage（0 起，决定阵型强度）。 */
	int    izm_endless;
	int    izm_stage;

	Seed seeds[P_KIND_COUNT];
	int  seed_count;      /* 本局实际卡片数（<= APP_MAX_SEEDS） */
	int  selected;
	/* ---- 23:6x 卡片焦点（对齐原作 ClearCursor）----
	 * 1 = 手里拿着卡（有焦点）。原作选中卡片后点草坪种下即失焦，不能连点
	 * 同一张卡种第二株；无焦点时草坪点击归阳光 / 加农炮。
	 * selected 保留「上次停在哪张卡」，供 L/R 继续翻卡与渲染高亮定位。 */
	int  card_focus;
	/* ---- 23:6x 触摸拖放 ----
	 * 0 = 无；1 = 从卡槽拖出来；2 = 按住已装填的炮拖向落点。
	 * 抬起时若落在草坪且不在起手格，就按拖放语义执行（种植 / 开炮）；
	 * 落回起手格则按「点击」处理（选中卡 / 保持瞄准）。 */
	int  drag_mode;
	int  drag_row, drag_col; int drag_just_picked; /* v-next: 本次按下刚拿起/切换掉落卡（短点击=准备种植，不立即落种） */   /* 起手格（mode 2 炮 / mode 3 手里有卡） */
	/* v134：渲染层画半透明种植影子用的指针位置，battle_input_update 每帧写入。
	 * battle_start() 的 memset 会清零，下一帧输入采样会立刻补上。 */
	int  pointer_x, pointer_y, pointer_valid;
	int rows;                 /* 本关实际行数（5=前院/屋顶，6=后院，Big 7，SuperBig 15） */
	int cols;                 /* v161：本关实际列数（普通 9 / Big 11 / SuperBig 27） */
	float roof_dy[GRID_MAX_COLS]; /* 屋顶斜坡逐列向下偏移（world 单位）；非屋顶全 0 */
	int   is_roof;            /* 1 = 屋顶关（斜坡 + 直线弹被屋顶拦截） */

	int cursor_row, cursor_col;
	/* v170：瞄准像素（屏幕坐标）。手动炮的准星与落点都用它 —— 原版发射
	 * 位置和格子解耦，点哪落哪（可落在两格之间 / 草坪边缘外）。cannon_armed
	 * 期间有效；battle_start() 的 memset 清零后由第一次按下写入。 */
	float aim_x, aim_y;
	int shovel;     /* 1 = 铲子模式：X/点格子挖掉植物（△ 切换；v148 一整手只在抬手时收） */
	/* v226：铲子改成 1-4 通关奖励。0 = 还没拿到，按钮不画、热区不响应；
	 * 由 battle_start 从 app_shovel_unlocked() 灌进来（战斗层不直接 include app.h）。*/
	int shovel_owned;
	/* ---- v148 铲子拖选手势 --------------------------------------------
	 * 触屏上按住铲子划过草坪只是「选目标」：高亮跟着手指走，一次都不
	 * 落铲；抬手那一格才结算（用户口径 2026-11-09：不要拖到哪铲到哪）。
	 * 铲到手才自动收铲子，抬在空地则铲子继续留在手里。
	 * battle_start() 的 memset 把两者清零即可。 */
	int shovel_drag;
	int shovel_drag_dug;
	int shovel_drag_row;
	int shovel_drag_col;
    float shovel_hold_t;
    int shovel_inner,shovel_air;
	/* ---- v91 加农炮手动开火（原作 CannonComponent.mode="Marker"）----
	 * 0 = 未瞄准；否则是「本体格 + 1」的编码：cannon_armed = row*COLS + col + 1。
	 * 用 1-based 是为了让 battle_start() 的 memset 直接把 0 当成「无状态」，
	 * 不必再补一段初始化。cannon_armed_slot 同理存 slot+1。
	 * 只记本体格：两格炮的右半格没有实体，落点由 grid_plant_at() 反查。 */
	int cannon_armed;
	int cannon_armed_slot;
	/* ---- v166/v168 瞄准态的触屏手势 ------------------------------------
	 * 触屏没有「悬停」，按下那一刻如果立刻开炮，玩家永远看不到准星落在
	 * 哪一格。改成和铲子（v148）同一套：按下只是把准星挪到手指所在格，
	 * 按住拖动继续跟手，抬手那一格才真的开炮。
	 * v171（用户口径 2026-11-09）：点炮 -> 点落点 两步即放，等同原版鼠标
	 * （点炮选中、点落点发射）；armed 后**抬手即开炮**，不要第三次确认。
	 * 误触炮脚由「再点这门炮自身 = 取消」兜底，不会原地炸；草坪外松手
	 * 以准星（最后边缘格）照样发射。battle_start() 的 memset 清零即 0=无状态。
	 * battle_start() 的 memset 把全部字段清零即可，0 = 无状态。 */
	int cannon_drag;
	int cannon_drag_row, cannon_drag_col;   /* 起手格：区分点按 / 拖动 */
	int cannon_drag_moved;                  /* holding 期间准星离开过起手格 */
	int cannon_pending;                     /* v171：输入层已改为 armed 抬手即开炮，「快速点按待确认」二次确认移除；此字段仅 cancel_cannon 时清零，保留以防脏状态 */
	int mower_alive[MAX_ROWS];
	float mower_x[MAX_ROWS];
	int mower_running[MAX_ROWS];
	int mower_type[MAX_ROWS];   /* 每行推车类型：MOWER_LAND / MOWER_POOL / MOWER_NONE */

	float t;
    uint32_t rng_state; /* Main battle RNG; part of the resumable world state. */
    unsigned plant_rng_state; /* Separate sequence for mixed projectile choices. */
    uint64_t zombie_sequence; /* monotonic within this battle; never wraps */
    uint64_t mote_sequence; /* saved with Game, overflow fails rather than wrap */
	int wave_idx;
	float wave_timer;
	int zombie_alive_count;
	int state;
	int frames;

	/* ---- 波间节奏（Game 由 battle_start 的 memset 清零）----
	 * 旧实现把 wm->flagWaveInterval（「每几波一面旗」，多数关卡 = 7 波）
	 * 当成「波间秒数」，再把 hp_frac 的分母算成「当前存活僵尸的 max_hp
	 * 之和」，于是只要残留僵尸被打残、且距上波过了 7 秒就立刻发下一波，
	 * 表现就是用户反馈的「两波无缝接着出」。
	 * 现按两套源码对齐：
	 *   原版 Board.cpp:6372-6441 / GameConstants.h:48-52
	 *     ZOMBIE_COUNTDOWN=2500 帧(25s)+Rand(600)(0~6s)；发波后设
	 *     mZombieHealthToNextWave=50%~65% 本波起始血量；血量掉到该阈值
	 *     或本波清空、且已过 400 帧(4s) 时，把剩余倒计时压到 200 帧(2s)。
	 *   杂交版 TowerDefenseBattleFeatureWave.cs:499/504-519/608-621
	 *     nextWaveTime = config.spawnColEnd(20s)，第 1/2 波后 x2/x1.5，
	 *     旗帜波 +5s；场上僵尸为 0 且 timer > spawnColStart(10s) 可提前。
	 * 三个字段合起来实现「倒计时 + 血量提前压缩 + 清场宽限」双门限：
	 * 即使前一波瞬间清空，也要等约 6s(4s 保护 + 2s 压缩) 才出下一波。 */
	float wave_countdown;  /* 距下一波的剩余秒数；<=0 表示常规倒计时已到 */
	float wave_hp_start;   /* 本波生成结束时敌方总血量（血量门槛的固定分母） */
	float wave_clear_t;    /* 场上敌方清空后累计秒数；有敌时归零 */

	/* ---- v125 亡语原地接替队列 ----
	 * plant_destroy() 在 used 归零**之前**跑亡语，此刻同格槽位还占着，
	 * 直接再种一株会被 plant_place_init 的占位检查挡掉。所以「变身 / 原地生成」
	 * 类亡语只登记一条计划，由 battle_plants_update() 开头消费（那时槽位已空）。
	 * 队列很小：同一帧死掉两株以上需要接替的植物极少见，溢出就丢弃。 */
	DeathRespawn death_respawn[DEATH_RESPAWN_MAX];
	int death_respawn_n;
	/* v127：四条留口需要的运行时状态。Game 由 battle_start 的 memset 清零。 */
	int wave_force;      /* 旗帜阳光豆：下一帧无条件发波（battle_wave.c 消费） */
	int is_day;          /* 白天关卡：名单内蘑菇种下即睡 */
	float map_lifesteal; /* v129 Vampire：attackDpsLifestealRatio，啃食按伤害回血 */
	/* ---- v132 波次事件运行时状态（battle_start 的 memset 清零）---- */
	char  wave_tip[96];       /* TipsPlay 文本 */
	float wave_tip_t;         /* 提示剩余秒数 */
	/* v180 大波 / 终波横幅（原作 BattleWord 贴图）。
	 * 原作 TowerDefenseBattleFeatureWave.cs:584 在 `(currentWave+1) % flagWaveInterval == 0`
	 * 时播 WaveHuge + TipsPlay(TOWERDEFENSE_TIPS_HUGEWAVE, 4.0)；终波另有 FINALWAVE 提示。
	 * 显示时长固定 WAVE_BANNER_SEC，battle_render.c 按剩余秒数反推动画进度。 */
	int   wave_banner;        /* WAVE_BANNER_NONE / _HUGE / _FINAL */
	float wave_banner_t;      /* 横幅剩余显示秒数（秒） */
	/* v196：大波/终波字幕提前量。横幅先在 do_spawn 判定里置位，真正出怪被
	 * 压后 WAVE_BANNER_LEAD_SEC —— 维护者 2026-11-10 报「字幕出现时僵尸
	 * 已经从右边出来了」。>0 期间本帧不发波，计时归零后再走原来的出怪流程。 */
	float wave_spawn_hold;    /* >0：字幕已亮、出怪还在等 */
	int   rune_color;         /* RuneStorm 颜色，0=无 */
	float rune_t, rune_tick;  /* 风暴剩余秒数 / 距下次每秒结算 */
	int   wave_row_mask;      /* LineUseSet：非 0 时与 level->lineMask 相与 */
	int   stripe_row;         /* CurrentMapUseStripe，1-based，0=无 */
	/* v162：多对门 + 分段动画；下方 7 个旧字段是 v132 单对门遗留，
	 * 仅为兼容保留，不再驱动任何逻辑。battle_start 的 memset 一并清零。 */
	PortalPair portals[PORTAL_MAX_PAIRS];
	int   portal_count;
	int   portal_level_inited;
	uint32_t portal_rng;
	int   portal_active;
	int   portal_x0, portal_y0, portal_x1, portal_y1;  /* 1-based 矩形 */
	int   portal_col1, portal_row1, portal_col2, portal_row2;
	float portal_change_t, portal_t;
	int   coral_pending;      /* CoralTrioSpawn 延迟出怪 */
	float coral_delay;
	MagicRestore magic_restore[MAGIC_RESTORE_MAX];
	/* v191 寒冰菇类植物的全屏冰蓝闪烁（用户要求与毁灭菇紫闪同款、色相改蓝）。
	 * 剩余秒数，0 = 没有在演。battle_plants.c 的冷效果入口负责置位，
	 * battle.c 每帧递减，battle_render.c 按剩余秒数反推浓度与震屏相位。
	 * 与毁灭菇的紫闪走两条独立时间线 —— 同帧既放毁灭菇又放寒冰菇时
	 * 两种染色会叠加，互不吞掉（原版就是两个 FullScreenColorRect 节点）。 */
	/* v175：强冰冻事件环形缓冲（寒冰菇等全场 Frozen 触发时入队）。
	 * freeze_event_seq 单调递增；ring/time 记录最近 FREEZE_EVENT_RING 次
	 * 的触发序号与时刻（g.t），供海洋星 5 秒窗口读取。
	 * battle_start 的 memset 一并清零。 */
	int   freeze_event_seq;
	int   freeze_event_ring[FREEZE_EVENT_RING];
	float freeze_event_time[FREEZE_EVENT_RING];
	int   freeze_event_head;
	float cold_flash_t;
	/* 峰值浓度系数：1.0 = 标准（寒冰菇类植物本体 / 冰壳亡语 / 寒光土豆雷），
	 * 0.5 = 寒冰炮落点的弱化版（用户 2026-11-10：炮击太频繁，闪一半即可）。
	 * 只作用于染色 alpha，震屏幅度不变。battle_start 的 memset 会清零，
	 * 绘制侧按「<= 0 视作 1.0」兜底，避免忘了置位时完全不闪。 */
	float cold_flash_scale;
	/* 「深寒!!」屏幕拟声字剩余秒数（雪花寒冰菇 / 寒冰菇王触发）。
	 * 与 cold_flash_t 一样只由逻辑层递减、渲染层只读，无副作用。 */
	float deep_cold_txt_t;
	/* ---- v305 灵感菇运行时（battle_start 的 memset 一并清零）----------
	 * insp_count     本株已发现的灵感数 0..6；被吃/被铲与爆发后都归零。
	 * insp_bursting  爆发自毁进行中：plant_destroy 的「死亡归零 CD」钩子跳过。
	 * insp_swap_*    换卡演出：旧卡（灵感菇）向左飞出、新卡从左飞入。
	 * 三个 *_t 由 battle_world_update_pickups() 每帧递减，渲染层只读。 */
	int   insp_count;
	int   insp_bursting;
	int   insp_swap_slot;      /* 1-based seeds 下标，0 = 没在演出 */
	int   insp_swap_type;      /* 旧卡 plant_type（画飞出的那张卡面） */
	float insp_flash_t;
	float insp_shake_t;
	float insp_swap_t;
	/* v204 迷雾运行时（battle_start 的 memset 清零，再由 battle_fog_reset 置位）。
	 * 见文件上方 FOG_* 常量段的说明。 */
	int   fog_on;                                  /* 1 = 本关有战场迷雾 */
    int night_football_count;
    int night_fog_wave_count;
    int fog_retreat_left;
    float fog_retreat_t;
    int fog_retreat_step;       /* v317：本次撤退推进的列数（渲染的右滑量） */
	int   fog_left;                                /* 首雾列（0-based），原版 LeftFogColumn() */
	float fog_cel[FOG_GRID_X][FOG_GRID_Y];          /* 逐格浓度（原版 mGridCelFog） */
	unsigned char fog_look[FOG_GRID_X][FOG_GRID_Y];/* 逐格形状种子（原版 mGridCelLook） */
	float fog_offset;                              /* 整片雾位移（原版 mFogOffset） */
	float fog_blow_t;                              /* 吹散/入场倒计时秒（原版 mFogBlownCountDown） */
	float fog_phase;                               /* 主计时秒（原版 mMainCounter，100Hz） */
	/* Slot machine: final symbols are rolled when the player pays, and the
	 * three reels reveal them in order during the 1.2 second spin. */
	int slot_mode, slot_reel[3], slot_spinning;
	float slot_timer, slot_message_timer;
	int slot_message;
	float end_timer;      /* 结算演出时间 */
	BattleLoseAudio lose_audio;  /* v124：ST_LOSE 音效只发一次的状态机 */
    VictorySequence victory;
    float last_zombie_x,last_zombie_y;
	/* v313：宝箱弹第二批爆弹的延迟队列（battle_start memset 自动清零）。 */
	RichwoodPending richwood_pending[RICHWOOD_PENDING_MAX];
} Game;

/* v181：生成一个护甲精灵。stage = 当前破损阶段（-1 = 完好层），
 * mode 0 = 飞向磁力植物（tx,ty = 目标屏幕点），1 = 打爆掉落。
 * 返回 1 = 已生成；0 = 该僵尸没有独立护甲图层（调用方直接跳过演出）。 */
int battle_world_spawn_armor_fly(Game *w, const Zombie *z, int stage, int mode,
                                 float tx, float ty);

/* v200：火焰攻击命中即解除冰冻与减速（原作 Zombie::ApplyBurn ->
 * RemoveIceTrap() 会把 mChilledCounter 一起清零并刷新动画速度）。
 * 只清 freeze / slow 两个计时器，不动黄油与其它 buff。 */
void battle_zombies_fire_thaw(Zombie *z);

extern Game g;

#endif
