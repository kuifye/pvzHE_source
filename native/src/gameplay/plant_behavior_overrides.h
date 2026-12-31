/*
 * plant_behavior_overrides.h —— 「代码级行为」覆盖表
 *
 * 【为什么需要这张表】
 *   行为分布在**两个地方**，只抓 .res 是抓不全的：
 *     1) .res 组件配置（ExplodeComponent / AttackComponent / FireComponent…）
 *        -> 由 tools/plant_attrs.py 抽成 work/plant_attrs.json
 *     2) 植物脚本里的运行时逻辑（_Ready() / Attack() / IdleProcessing()）
 *        -> 不会进入 .res，只能在反编译源码里读出来
 *
 *   典型例子：
 *       // TowerDefensePlantGloomShroom.cs:77
 *       _attackComponent.SetCheckAreaGridRadius(Vector2I.One);
 *   这类调用不在资源里，自动生成的表抓不到，攻击范围就退化成
 *   checkShape 的 73x33 像素（只命中自己一格）。
 *
 *   本表手工记录第 2 类「代码级行为」，由 plant_behavior.c 优先采用。
 *
 * 【维护方式】
 *   在 resources/decompiled_src/pvz_src/ 里 grep 关键字，把结果抄进来：
 *     grep -rn 'SetCheckAreaGridRadius' .
 *     grep -n  'explodeMethod' ExplodeComponent.cs
 *     grep -n  'firePosMarkerPaths' （在 .res 里看是否含 HeadLeft）
 *   新增一行即可，不需要改玩法代码。
 *
 * 【来源基线】
 *   反编译源码 0.30.0.Csharp（2026-10-30 归拢）
 */
#ifndef PLANT_BEHAVIOR_OVERRIDES_H
#define PLANT_BEHAVIOR_OVERRIDES_H

/* 爆炸方式数值，与 plant_behavior.h 的 PB_EXP_* 一致。
 * （此处重复定义是为了让本表可以独立 include，避免循环依赖） */
#ifndef PB_EXP_RANGE
#define PB_EXP_RANGE 0
#define PB_EXP_LINE  1
#define PB_EXP_ROW   2
#define PB_EXP_CROSS 3
#define PB_EXP_SLASH 4
#define PB_EXP_COLD  6   /* v308 寒冰炸弹：引信到点 -> 全场冰冻（见 plant_behavior.h） */
#endif

/* 行/列偏移位编码：offset N -> bit(N + 2)，合法范围 -2..+2 */
#define PBOV_OFF(n) (1u << ((n) + 2))

/* 特殊机制标志 */
#define PBOV_SMASH         0x01  /* 跳砸型：只结算一次，砸完消失 */
#define PBOV_SHOOT_BACK    0x02  /* 可向后射（裂荚类） */
#define PBOV_DEATH_EXPLODE 0x04  /* 亡语爆炸：被吃掉才炸 */
#define PBOV_MAGNET        0x08  /* 磁力：吸铁器 / 吸金币 */
#define PBOV_GRAVE         0x10  /* 清墓碑（GravebusterComponent） */
#define PBOV_BLOWER        0x20  /* 三叶草：一次性吹飞/击退（BloverComponent） */
#define PBOV_CANNON        0x40  /* 加农炮：装填后抛射范围弹（CannonComponent） */
#define PBOV_CHOMP         0x80  /* 吞食：一口吞一只，然后咀嚼（ChomperComponent） */
/* 以下 4 位超出 8 位范围，缓存已改用 unsigned short */
#define PBOV_FREEZE       0x100  /* 一次性全场冰冻（冰菇王 / 寒光菇 / 雪花寒冰菇） */
#define PBOV_HYPNO        0x200  /* 被啃时魅惑啃食者（魅惑大蒜 / 红眼菇） */
#define PBOV_SNOWRAIN     0x400  /* 雪花寒冰菇：25 波雪弹 + 最后全场冰冻 */
#define PBOV_CARD_RESET   0x800  /* 冰菇王：冰冻的同时把其它卡片冷却清零 */
#define PBOV_GARG_SPAWN  0x1000  /* 红眼菇：被啃时把啃食者替换成红眼巨人 */
#define PBOV_HASTE       0x2000  /* 魔法石坚果：受伤时给全场魔法植物加速 */
/* 以下 3 位超出 16 位范围，缓存已改用 unsigned int */
#define PBOV_SPRING      0x4000  /* QQ弹弹大喷菇：把踩上的僵尸弹飞 2 格（v298 起无伤害） */
#define PBOV_FIREPATCH   0x8000  /* 火焰南瓜壳：周期性区域火焰（PeriodicAreaEvent） */
#define PBOV_PEA_CANNON 0x10000  /* 豌豆大炮：加农炮变体，装填 30s、单体 1800 不溅射 */
#define PBOV_FIREICE    0x20000  /* 冰焰南瓜壳：火焰区域额外附带减速（冰系） */
#define PBOV_SPLAT      0x40000  /* 忧郁菇家族：一次攻击 = 4 连爆（Groom 效果），每爆 20 */
/* 以下 2 位继续往上，缓存仍是 unsigned int（32 位），够用 */
#define PBOV_HAMBURGER  0x80000  /* 汉堡射手：一次开火连发 8 颗**随机弹丸** */
#define PBOV_BUTTER     0x100000 /* 黄油弹：命中后把僵尸定住（BuffButter time=8.0） */
#define PBOV_FUME       0x200000 /* 大喷菇雾气：前向线段 0→100px + damageFlags=2
                                    （铁门/梯子/报纸这类手持盾不吸收，直接伤本体；
                                    路障/铁桶等头戴盔照样先扣） */
#define PBOV_CHERRY     0x400000 /* 樱桃大喷菇：命中额外挂 BuffCherry，
                                    3 秒后僵尸自爆（100 伤，3x3 格波及周围） */
#define PBOV_EXPLODE_SUN 0x800000/* 阳光炸弹：爆炸**炸死**的僵尸每只掉 25 阳光（v203 移植值改为 15）
                                    （explodeEvent=[ExplodeHurt 1800,
                                      SunCreate 25 dieCreate]，dieCreate=只给死者掉） */
#define PBOV_RADIAL      0x1000000 /* 豌豆许愿池：**无条件**每 3s 36 向全圆弹幕
                                     （PeaWell.Timeout，FromAngle(i*10 度) 速度 200）
                                     注：以下为原作资料记录；移植版 2026-11-10 起已主动偏离为
                                     2.5s / 27 向 / 带索敌，实际数值见 td_plant.h 与 pb_volley 表。 */
#define PBOV_FAN         0x2000000 /* 狂野机枪射手：checkAllLine 全屏索敌 +
                                     5 连发扇形（dir=-15/-7.5/0/7.5/15 度） */
#define PBOV_PACKET_DROP 0x4000000 /* 备用物资：死亡自爆**无伤害**，
                                     掉一张随机免费种子卡（SpawnPacket aliveTime=15） */
#define PBOV_SHOOT      0x10000000 /* 这株会开火：.res 缺 TD_AF_SHOOT 位，但脚本里
                                    * 确实挂了 FireComponent（见 fire_interval 注释） */
#define PBOV_ALLY_SPAWN  0x8000000 /* v87：Z 系列植物每 25s 召唤被魅惑的僵尸。
                                     实际分派走 plant_behavior.c 的 ALLY_SPAWN_DEFS
                                     （每种植物召唤各自的僵尸，且只有 WallnutZ 死亡
                                     再出巨人）；此位只作为旧条目的兼容标记。 */
#define PBOV_REBOUND   0x20000000 /* 弹反（v74）：火炬/杨桃/坚果保护伞，BlockComponent
                                     反弹同阵营直线弹（CanReboundProjectile 非追踪非抛射）。
                                     bullet.fireDirX = -fireDirX，命中后点燃（火炬系）或
                                     变流星（杨桃系）是各自行为接入，实体层只负责反向。 */
#define PBOV_GARLIC    0x40000000 /* 大蒜系驱赶（v74）：被啃时 Garlic() 把僵尸赶到相邻行。
                                     TowerDefensePlantGarlic.cs:AttackDeal("Eat") -> character.Garlic()。
                                     换行方向：gridPos.Y<=1 向下 +1，>=最大行向上 -1，否则随机。 */
#define PBOV_MINE_SUN  0x80000000u /* 阳光土豆雷族（v113）：引爆瞬间在本格上抛阳光
                                     （TowerDefensePlantSunMine.cs:50 / IceSunMine 同：
                                     Explode() -> SunCreate(pos, 50, GRAVITY, ±50/-400)）。
                                     颗数与面值按植物区分（v192）：
                                       阳光土豆雷   3 × 25 = 75   （用户 2026-11-10 定）
                                       寒光土豆雷   2 × 50 = 100  （2026-11-07 定）
                                     见 battle_plants.c::mine_sun_drop_spec()。
                                     与 PBOV_EXPLODE_SUN（dieCreate，按死者逐只掉 25）
                                     是两套语义，勿混用。 */

/* 一条覆盖记录 */
typedef struct {
	const char *name;    /* 植物 saveName（与 TD_PLANTS[].saveName 一致） */

	/* AttackComponent.SetCheckAreaGridRadius(Vector2I r) 的半径。
	 *   gridCols>0 || gridRows>0 -> 走「按格判定」分支，
	 *   命中条件 |Δ列|<=gridCols && |Δ行|<=gridRows。
	 *   -1 表示无覆盖，沿用 .res 的像素形状。 */
	int gridCols;
	int gridRows;

	/* ---- 爆炸参数覆盖（.res 抓不到时用）----
	 * method = -1 表示不覆盖，沿用数据表 pb_explode()。
	 * 一旦 >=0，则改用这里的 method/jalaMask/hurt，
	 * 且 rangeX/rangeY 为「格」单位（<=0 时 Line/Row 类按整行/整列处理）。 */
	int   method;      /* PB_EXP_* 或 -1 */
	int   jalaMask;    /* 行/列偏移位掩码 */
	float rangeX;      /* 爆炸半径 X（格） */
	float rangeY;      /* 爆炸半径 Y（格） */
	float hurt;        /* 爆炸伤害（0 = 用默认 1800） */

	unsigned flags;    /* PBOV_* 位 */
	const char *src;   /* 逆向来源，方便以后核对 */

	/* 射击间隔覆盖（秒）。0 = 不覆盖，沿用 .res 的 fireInterval。
	 *
	 * 为什么需要：有些植物脚本里写了导出属性的默认值，但资源文件里
	 * 没有序列化这一项（Godot 导出的 PropertyInfo 只在值 ≠ 默认值时才存），
	 * 于是 .res 解析出来是 0，引擎判成「不会开火」。
	 * 典型：PlantIceSeaShroom，TowerDefenseIceSeaShroom.cs:43 写着
	 * `_fireInterval = 1.5`，资源里却只有 projectile/伤害。
	 * 追加在结构体末尾，是为了不动已有 82 条记录的顺序。 */
	float fire_interval;

	/* 弹道类型覆盖（TD_TRAJ_*）。0 = 不覆盖（NONE 本来也不开火，可安全当哨兵）。
	 *
	 * 为什么需要：一株植物可能挂**多套** Fire 配置，各套的
	 * fireMethodFlags 可以不同（不只是换弹种）。tools/plant_attrs.py
	 * 取的是「第一个带 fireMethodFlags 的组件」，对「平时平射 + 对空抛射」
	 * 这类双模式植物会取错。
	 * 典型：PlantPumpkinSun（阳光南瓜掌）两套都是 Spike：
	 *   Fire_Resource_0e40d  fireMethodFlags=2(抛射) collisionFlags=2(OFFGROUND)  <- 只打空中
	 *   Fire_Resource_26491  fireMethodFlags=5(直线) collisionFlags=9(GROUND|GRID) <- 打地面
	 * FireDefinition 里 airFirst=true，脚本 FireReady() 按 runningCheckId 切。
	 * 生成表取到的是空中那套 -> trajectory=LOB，结果地面僵尸也被抛物线打，
	 * 而且 pb_shot_can_hit_air() 对 LOB 返回 0，反倒打不到气球。
	 * 这里按地面那套改成 LINE；弹种名含 Spike，pb_shot_can_hit_air 仍判 1，
	 * 对空能力不丢（近似原作 airFirst 的抛射分支）。 */
	int trajectory;
} PlantBehaviorOverride;

/* 覆盖表（顺序无关，查找用线性扫描；条目很少，开销可忽略） */
static const PlantBehaviorOverride TD_PLANT_BEHAVIOR[] = {

	/* ================= 一、范围攻击（按格） =================
	 * AttackComponent.cs:1102
	 *   worldRect = RectFromCenter(cellCenter, mapGridSize * (radius*2+1))
	 * radius=(1,1) -> 3 列 x 3 行，以自身格为中心的 AOE。
	 *
	 * 【AOE 语义】AttackComponent.cs:3331 用
	 *   GetCharactersForGridWindowList(...) 取出窗口内**全部**僵尸，
	 *   foreach 逐个 Hurt()，是货真价实的范围伤害（不是单点）。 */
	{ "PlantGloomShroom",        1, 1, -1, 0, 0, 0, 0, PBOV_SPLAT, "TowerDefensePlantGloomShroom.cs:77 + Groom 4x20", 0.0f  },
	{ "PlantButterGloomShroom",  -1, -1, -1, 0, 0, 0, 0, PBOV_SPLAT | PBOV_BUTTER, "TowerDefensePlantButterGloomShroom：v397 攻击方式与普通忧郁菇一致（4 连爆 AOE）；100% 黄油冻结——每次攻击命中的僵尸定 0.1s（BUTTER_GLOOM_STUN_SEC），不再 15% 抽签。td_plant.h 已去掉 TD_AF_MELEE_ALL（旧值让它变成只打本行整行）。范围走像素形状（overrides 不覆盖网格）：3x3 格等价尺寸 x1.15 = 276x225.4（用户 +15%），价格 100->50", 0.0f },
	{ "PlantGloomSquash",        1, 1, PB_EXP_RANGE, 0, 1.5, 1.5, 1800, PBOV_SPLAT | PBOV_DEATH_EXPLODE, "GloomSquash: 周期 4x20 + 被啃死 ToSquash 3x3/1800", 0.0f },
	{ "PlantGloompult",          1, 1, -1, 0, 0, 0, 0, PBOV_SPLAT, "Gloompult: FireComponent 抛射 + Attack 4x20", 0.0f },
	{ "PlantSquidGloomShroom",   1, 1, -1, 0, 0, 0, 0, PBOV_SPLAT, "TowerDefensePlantSquidGloomShroom.cs:83 + GloomSquid", 0.0f },

	/* ---- 其它同类 AOE/范围植物（同一 API，一道收进来）---- */
	/* 2026-11-07：女王 .res flags(0x0D00208) 缺 TD_AF_SHOOT 位（原版开火
	 * 判定在脚本 IdleProcessing 里，FireComponentDefinition 没走 .res 的
	 * SHOOT 通道），pb_shot() 会拒出弹——与海冰菇同一类缺陷，补
	 * PBOV_SHOOT。环形 6 发的发射实现见 battle_plants.c 的
	 * queen_ring_update / fire_queen_ring（TowerDefensePlant-
	 * QueenSunFlower.cs:245-258）。 */
	{ "PlantQueenSunFlower",     1, 1, -1, 0, 0, 0, 0, PBOV_SHOOT, "cs:179 SetCheckAreaGridRadius(1,1) + :245-258 60° 环形 6 发追踪 FirePea", 0.0f },
	{ "PlantJewelBomb",          1, 1, -1, 0, 0, 0, 0, 0, "TowerDefensePlantJewelBomb.cs:43", 0.0f      },
	{ "PlantPinata",             1, 1, PB_EXP_RANGE, 0, 1.5, 1.5, 0, 0, "TowerDefensePlantPinata.cs:41 Explode：3x3 **无伤害**，只对非魅惑僵尸 ArmorClear() + 摧毁墓碑/弹坑/梯子架（结算走 battle_plants.c 的 pinata_settle；hurt 填 0 会被 explode_resolve 兜成 1800，但 settle 不用它）。数据表旗标 0x1C00000 无 TD_AF_EXPLODE 且表内 explodeRange 为 0，没有这行覆盖 pb_explode 恒 0，糖果永远是摆设", 0.0f },
	{ "PlantMiniPinata",         1, 1, -1, 0, 0, 0, 0, 0, "TowerDefensePlantMiniPinata.cs:42", 0.0f     },
	/* PlanternTanglekelp 挂了两个 AttackComponent：
	 *   attackComponent  = (1,0)  横向 3 列、只本行
	 *   attackComponent2 = (1,1)  3x3
	 * 这里按主攻击组件 (1,0) 记录，第二个组件属特殊机制，暂未实现。 */
	{ "PlantPlanternTanglekelp", 1, 0, -1, 0, 0, 0, 0, 0, "TowerDefensePlantPlanternTanglekelp.cs:80", 0.0f },

	/* ================= 二、辣椒系：烧行 / 烧列 / 十字 / 斜线 =================
	 * ExplodeComponent.cs:484-522，explodeMethod 决定形态：
	 *   Line  -> CreateJalapenoFire(      行 )  烧整行
	 *   Row   -> CreateJalapenoFireColumn(列 )  烧整列
	 *   Cross -> 列 + 行
	 *   Slash -> CreateJalapenoFireSlash( 斜线 )
	 * 伤害取 explodeJalaNum（默认 1800），偏移取 explodeJalaOffset。
	 *
	 * 【这些植物在数据表里 explodeRange 全是 null】
	 *   所以旧引擎 pb_explode() 直接返回 0，种下去毫无反应。
	 *   注：Line/Row 用 rangeX=rangeY=0 表示「整行/整列」。 */
	{ "PlantJalapeno",            -1, -1, PB_EXP_LINE,  PBOV_OFF(0),                 0, 0, 1800, 0, "TowerDefensePlantJalapeno ExplodeDefinition", 0.0f        },
	{ "PlantGarlicJalapeno",      -1, -1, PB_EXP_LINE,  PBOV_OFF(0),                 0, 0,  500, PBOV_GARLIC, "explodeJalaNum=500, offset=[0] + Garlic 驱赶整行", 0.0f                     },
	{ "PlantGarlicTallnut",       -1, -1, PB_EXP_LINE,  PBOV_OFF(0),                 0, 0,  500, 0, "explodeJalaNum=500, offset=[0]", 0.0f                     },
	{ "PlantJalaCherryBomb",      -1, -1, PB_EXP_LINE,  PBOV_OFF(-1)|PBOV_OFF(0)|PBOV_OFF(1), 0, 0, 1800, 0, "offset=[-1,0,1] 烧三行", 0.0f              },
	{ "PlantThreePeaterU",        -1, -1, PB_EXP_LINE,  PBOV_OFF(-1)|PBOV_OFF(0)|PBOV_OFF(1), 0, 0,  500, 0, "offset=[-1,0,1], jalaNum=500", 0.0f        },
	{ "PlantJalaPurify",          -1, -1, PB_EXP_LINE,  PBOV_OFF(0),                 0, 0, 1800, 0, "offset=[0]", 0.0f                                         },
	{ "PlantHypnoShroomIce",      -1, -1, PB_EXP_LINE,  PBOV_OFF(0),                 0, 0, 1800, 0, "offset=[0]", 0.0f                                         },
	{ "PlantJalaTorch",           -1, -1, PB_EXP_ROW,   PBOV_OFF(0),                 0, 0, 1800, 0, "explodeMethod=Row 烧整列", 0.0f                           },
	{ "PlantJalapenopepe",        -1, -1, PB_EXP_ROW,   PBOV_OFF(0),                 0, 0, 1800, 0, "explodeMethod=Row 烧整列", 0.0f                           },
	{ "PlantJalaGhost",           -1, -1, PB_EXP_SLASH, PBOV_OFF(0),                 0, 0, 3000, 0, "explodeMethod=Slash, jalaNum=3000", 0.0f                  },
	{ "PlantJalaJoker",           -1, -1, PB_EXP_CROSS, PBOV_OFF(0),                 0, 0, 1800, 0, "explodeMethod=Cross", 0.0f                                },
	{ "PlantPotatoMineR",         -1, -1, PB_EXP_LINE,  PBOV_OFF(0),                 0, 0, 1800, 0, "explodeMethod=Line, 预览框 160x49", 0.0f                  },

	/* ================= 三、矩形爆炸但 explodeRange=null =================
	 * 这些植物的 .res 只有 ExplodePreviewRectangle.size（像素预览框），
	 * 真正的 explodeRange 字段是 null，数据表因此拿不到范围。
	 * 按预览框换算：240x294 像素 / 单格 (80x98) = 3x3 格。 */
	{ "PlantSunBomb",            -1, -1, PB_EXP_RANGE, 0, 1.5f, 1.5f, 1800, PBOV_EXPLODE_SUN, "SunBombExplodeDefinition: 预览框 240x294 -> 半径 1.5 格（3x3 格）；explodeEvent=[ExplodeHurt 1800(默认), SunCreate num=25 dieCreate=True]——**只给被炸死的僵尸**掉 25 阳光（v203 移植值 15），掉在尸体处", 0.0f },
	{ "PlantCherryPea",          -1, -1, PB_EXP_BURST, 0, 1.5f, 1.5f, 20, 0, "CherryPeaExplodeDefinition: 预览框 240x294 -> 半径 1.5 格（3x3 格）触发圈；**没有 explodeEvent**（爆炸本体 0 伤），伤害全部来自 TowerDefenseProjectileEffectCherryPea.AttackCreateAsync：num=10 波 x 36 向（FromAngle(i*10 度)），每颗速度 RandfRange(200,800)、波间仅隔 1 物理帧，弹种 = BuildTemplateConfig(\"Pea\",\"Default\") 普通豌豆（20 伤/发，命中消失）。v37 起走 PB_EXP_BURST 真弹幕（Bullet.angle 任意角弹道）；**hurt 字段 = 每发伤害 20，想调强弱改这一个数**", 0.0f },
	{ "PlantCherryBomb",         -1, -1, PB_EXP_RANGE, 0, 1.5f, 1.5f, 1800, 0, "ExplodePreviewRectangle=240x294 -> 半径 1.5 格（3x3 格 = 9 格）", 0.0f },
	{ "PlantCherryBean",         -1, -1, PB_EXP_RANGE, 0, 1.5f, 1.5f, 1800, 0, "ExplodePreviewRectangle=240x294 -> 半径 1.5 格（3x3 格 = 9 格）", 0.0f },
	{ "PlantCherryMine",         -1, -1, PB_EXP_RANGE, 0, 1.5f, 1.5f, 1800, 0, "ExplodePreviewRectangle=240x294 -> 半径 1.5 格（3x3 格 = 9 格）", 0.0f },
	/* v320 磁力樱桃炸弹：数据表 flags=0x0010000 只有 ONESHOT、没有 EXPLODE，
	 * 覆盖表原先也没有条目 -> pb_explode() 恒 0 -> 种下去是纯摆件。
	 * pck 依据：Scene/TowerDefensePlantMagnetBombExplodeDefinition.res 的
	 * ExplodePreviewRectangle.size = 240x294 -> 半径 1.5 格（3x3），
	 * explodeEvent = [TowerDefenseCharacterEventExplodeHurt]（默认 1800），
	 * explodeEffect = CherryBombExplosion.tscn。
	 * 另外那半个「吸引」不在爆炸组件里，见 battle_plant_magnet.c::battle_plant_magnet_bomb_pull
	 * （MagnetComponent 的 checkShape 400x490 = 5x5 吸引圈）。
	 * 加伤走 explode_settle() 读 p->magnet_pull_n，不在这里写死。 */
	{ "PlantMagnetBomb",         -1, -1, PB_EXP_RANGE, 0, 1.5f, 1.5f, 1800, 0, "MagnetBombExplodeDefinition: 预览框 240x294 -> 半径 1.5 格（3x3）；吸引 5x5 见 MagnetBombDefinition checkShape 400x490", 0.0f },
	{ "PlantBYWZ",               -1, -1, -1, 0, 0, 0, 0, PBOV_PACKET_DROP, "TowerDefensePlantBYWZ.cs:47 Explode()：死亡自爆**没有任何伤害**，AudioPlay Diamond 提示音 后 SpawnPacket(随机 <=100 阳光 WHITE/ORIGINAL 卡, pos, 15.0)——掉一张 15 秒内可拾取的免费种子卡；旧的 PB_EXP_RANGE/1800 是误配（BYWZ 无 TD_AF_EXPLODE 位，本来就不会走到）", 0.0f },
	{ "PlantImitaterW",          -1, -1, PB_EXP_RANGE, 0, 1.5f, 1.5f, 1800, 0, "ExplodePreviewRectangle=240x294 -> 半径 1.5 格（3x3 格 = 9 格）", 0.0f },
	{ "PlantRelife",             -1, -1, PB_EXP_RANGE, 0, 1.5f, 1.5f, 1800, 0, "ExplodePreviewRectangle=240x294 -> 半径 1.5 格（3x3 格 = 9 格）", 0.0f },
	/* ================= 二之一、6号路灯花（光环：范围减速 + 范围伤害）=================
	 * v141：旧注释「每 1.5s 放 1800 伤害事件」是**错的**，一株 50 阳光的
	 * 减速辅助被做成了每 1.5 秒秒杀 3x3 内所有僵尸。按 pck 场景导出值重做：
	 *
	 * 权威来源：Asset/Anime/Character/Plant/Chapter3/PlanternSix/Scene/
	 *           TowerDefensePlanternSix.scn 的 _bundled + 内部子资源
	 *   attackInterval = 1.5
	 *   eventList       = [TowerDefenseCharacterEventAddBuff]
	 *                     buffList = [TowerDefenseCharacterBuffIceSpeedDown(time=0.5)]
	 *                     -> Step() 里 character.timeScale *= 0.5，持续 0.5s
	 *   eventAttackList = [TowerDefenseCharacterEventHurt]
	 *                     num 未在 .scn 序列化 -> C# 字段默认 20.0
	 *                     damageFlags = 2  (PROJECTILE_DAMAGE_FLAG.HITBODY)
	 *                     collisionFlags 默认 9 / playSplatAudio 默认 true
	 *
	 * IdleProcessing(TowerDefensePlanternSix.cs:103-135)：
	 *   每 3 帧 coldCheckInterval 归零 -> CreateExplode(pos, Vector2(1.5,1.5),
	 *     eventList, ..., camp, -1)       // 减速事件，collisionFlags=-1 不滤
	 *   CanRunAbility() 且 attackTimer>=1.5 ->
	 *     CreateExplode(pos, Vector2(1.5,1.5), eventAttackList, ..., camp, 43)
	 *   TowerDefenseExplode.cs:684 foreach 命中目标 Execute() 一次，
	 *   所以是「范围内每只僵尸每 1.5s 吃 20 点」，不是 1800，也不是 DPS。
	 *
	 * 1800 的来历：tools/plant_attrs.py 把 FogAreaComponentDefinition 的
	 *   gridRadius=1.5 当成 explodeRange，于是 explodeHurt<=0 时套了
	 *   TowerDefenseCharacterEventExplodeHurt 的「灰烬伤害默认 1800」兜底，
	 *   写进 td_plant.h / td_plant_meta.h 的 meleeDamage。已改回 20。
	 *
	 * 移植映射：
	 *   伤害 = TD_AF_MELEE|MELEE_ALL 近战 AOE，gridCols/gridRows=1 (3x3 格)，
	 *          meleeDamage=20，PbMelee.hit_body 表达 damageFlags=2 穿盾；
	 *   减速 = comp_planternsix_update() 每帧把 z->slow 刷到 0.5s，
	 *          离开光环 0.5s 后恢复（与 IceSpeedDown.time=0.5 一致）；
	 *   拨开迷雾 = 夜间 PointLight2D，纯视觉，本引擎无迷雾系统，不可移植；
	 *   亡语 = DestroySet() 生成 TowerDefenseProjectileEffectPlanternSix
	 *          （10 波 x 6 向共 60 发、baseDamage 30、环绕 2s 后回收射出），
	 *          需弹丸环绕/接管支持，本版未复刻。
	 * ⚠️ method=-1，本行 rangeX/rangeY/hurt 不参与 pb_explode()；hurt 填 20
	 *    只为与真实伤害一致，防止以后有人打开 method 又退回 1800。 */
	{ "PlantPlanternSix",       1,  1, -1, 0, 1.5f, 1.5f, 10, 0, "v283 维护者：冰冻对僵尸的伤害减半 20 -> 10（真实伤害在 td_plant.h 的 meleeDamage，本行只为口径一致）；v141 逆向：PlanternSix.scn eventAttackList=TowerDefenseCharacterEventHurt(num默认20, damageFlags=2 HITBODY) 每1.5s/3x3格；eventList=AddBuff(IceSpeedDown time=0.5) 每3帧；旧1800是plant_attrs.py把FogArea.gridRadius误判成explodeRange的灰烬兜底", 0.0f },
	{ "PlantDiceBomb",           -1, -1, PB_EXP_RANGE, 0, 1.5f, 1.5f, 1800, 0, "ExplodePreviewRectangle=240x294 -> 半径 1.5 格（3x3 格 = 9 格）", 0.0f },

	/* ================= 四、跳砸型（窝瓜家族）=================
	 * 原作由 SquashComponent 驱动：
	 *   TowerDefensePlantWallnutSquash.cs:74
	 *     public override void AttackDeal(...) { TryStartSquashDeathrattle(); }
	 * 即「砸中一次 -> 进入死亡演出」，不是周期性持续伤害。
	 * 数据表的 meleeWidth=224（约 2.8 格）是它跳跃覆盖的横向范围。 */
	{ "PlantSquash",              -1, -1, -1, 0, 0, 0,    0, PBOV_SMASH, "SquashComponent", 0.0f                              },
	{ "PlantSquashKing",          -1, -1, -1, 0, 0, 0,    0, PBOV_SMASH, "TowerDefensePlantSquashKing.cs:IdleProcessing", 0.0f  },
	/* WallnutSquash 是「坚果墙 + 亡语窝瓜」：活着当坚果被啃（不主动砸），
	 * 被啃死/砸死时由 battle_plant_life.c 的死亡亡语分支触发一次 ToSquash 跳砸，
	 * 故不带 PBOV_SMASH（那是窝瓜家族活着周期砸）。 */
	{ "PlantWallnutSquash",       -1, -1, -1, 0, 0, 0,    0, 0, "TowerDefensePlantWallnutSquash.cs:74 ToSquash 亡语砸击（非活着周期砸）", 0.0f          },
	{ "PlantIceSquash",           -1, -1, -1, 0, 0, 0,    0, PBOV_SMASH, "TowerDefensePlantIceSquash.cs:IdleProcessing", 0.0f   },
	{ "PlantSquashCandy",         -1, -1, -1, 0, 0, 0,    0, PBOV_SMASH, "TowerDefensePlantSquashCandy.cs", 0.0f               },
	{ "PlantSquashVase",          -1, -1, -1, 0, 0, 0,    0, PBOV_SMASH, "TowerDefensePlantSquashVase.cs", 0.0f                },
	{ "PlantPotatoSquash",        -1, -1, -1, 0, 0, 0,    0, PBOV_SMASH, "同 SquashComponent 家族", 0.0f                       },
	{ "PlantBungiSquash",         -1, -1, -1, 0, 0, 0,    0, 0,          "无 SquashComponent 结算，落地召唤 ZombieBungi 后自毁（v308）", 0.0f },
	{ "PlantWallnutSquashBowling",-1, -1, -1, 0, 0, 0,    0, PBOV_SMASH, "同 SquashComponent 家族", 0.0f                       },

	/* ================= 五、亡语爆炸（被吃掉才炸）=================
	 * EXPLODE 标签但**没有** ONESHOT：说明不是种下即炸，
	 * 而是生命归零（被啃死）时触发。explodeHurt=1000，范围字段为 0
	 * （形状来自 ExplodePreviewShape，此处按 1 格处理）。 */
	/* v373（用户 2026-12-31）：高冰果 DestroySet() 只有一行
	 * TowerDefenseCharacter.CreateColdEffect(camp, gridPos) —— 死亡时全图冰冻，
	 * 不是 1x1/1000 范围爆炸（那记是早先从 .res 爆炸预览框抓出的兜底）。
	 * 改走 PB_EXP_COLD，与寒冰炸弹同口径；亡语路径补在 battle_plants_explode()。 */
	{ "PlantIceTallnut",         -1, -1, PB_EXP_COLD,  0, 0, 0, 0, PBOV_DEATH_EXPLODE, "IceTallnut.cs DestroySet -> CreateColdEffect(camp,gridPos)", 0.0f },
	{ "PlantSpikeShroom",        -1, -1, PB_EXP_RANGE, 0, 1.0f, 1.0f, 1000, PBOV_DEATH_EXPLODE, "EXPLODE 无 ONESHOT，hurt=1000", 0.0f },

	/* ---- v308：寒冰炸弹 = 「引信到点 -> 全场冰冻」，不是范围伤害 ----
	 * 反编译依据：TowerDefensePlantIceBomb.cs 的 Explode() 只有一行
	 *   TowerDefenseCharacter.CreateColdEffect(base.camp, base.gridPos);
	 * 它挂在 ExplodeComponent.OnExplode 上 —— 也就是**种下后引信走完**就触发
	 * （不是 DestroySet 亡语；DestroySet 那条由数据表原有的 PB_DEATH_COLD 管）。
	 * method 用 PB_EXP_COLD，rangeX/rangeY/hurt 都不参与结算，填 0 即可；
	 * 伤害只有 CreateColdEffect 自带的 EventHurt 20。 */
	{ "PlantIceBomb",            -1, -1, PB_EXP_COLD,  0, 0, 0, 0, 0, "IceBomb.cs Explode -> CreateColdEffect(camp,gridPos)", 0.0f },

	/* ---- v124：机器人双株的爆炸是「亡语」不是「灰烬」----
	 * 机械杨桃 / 机械防爆南瓜的 .res 带 ONESHOT|EXPLODE（还有 MINE），
	 * 数据表里 explodeRange=0.5x0.5 / hurt=1800，explode_resolve() 的
	 * 「EXPLODE 但非 ONESHOT」自动判据被 ONESHOT 挡住 -> 归成灰烬型，
	 * 种下 0.5s 自爆。原作两者都只在 DestroySet() 里调
	 * _explodeComponent.Explode()，而且外面套着 if (!isShovel)：
	 *   TowerDefensePlantStarRobot.cs:136-151
	 *   TowerDefensePlantPumpkinRobot.cs:55-70
	 * 也就是「被打死/被啃死才炸，铲掉不炸」——正是 PBOV_DEATH_EXPLODE
	 * 的语义（battle_plant_life.c 的 cause_runs_deathrattle 已排除铲除）。
	 * method=-1 不覆盖爆炸参数，沿用数据表的 0.5x0.5/1800。
	 * 副作用：PlantPumpkinRobot 原先因 MINE|EXPLODE|ONESHOT 命中
	 * pb_is_potato_mine()，被当地雷「上膛等踩」；改判亡语后该函数
	 * 会用 pb_death_explode 把它排除掉，恢复成普通防御南瓜。
	 * 未实现：原作 DestroySet 还分别调 SpeedUpOtherStarRobots() /
	 * StrengthenOtherPumpkinRobots() 给同族加攻/加血，属独立机制。 */
	{ "PlantStarRobot",          -1, -1, -1, 0, 0, 0, 0, PBOV_DEATH_EXPLODE, "StarRobot.cs:136 DestroySet -> Explode()（!isShovel）", 0.0f },
	{ "PlantPumpkinRobot",       -1, -1, -1, 0, 0, 0, 0, PBOV_DEATH_EXPLODE, "PumpkinRobot.cs:55 DestroySet -> Explode()（!isShovel）", 0.0f },

	/* ================= 五b、引爆产阳光（v113）=================
	 * 阳光土豆雷族：地雷本体照数据表引爆（0.5x0.5 格 /1800），
	 * method=-1 不覆盖爆炸参数，只带 PBOV_MINE_SUN 位；
	 * explode_settle 尾部据此在本格上抛 50 阳光。 */
	{ "PlantSunMine",            -1, -1, -1, 0, 0, 0, 0, PBOV_MINE_SUN, "SunMine.cs:50 Explode() -> SunCreate(pos,50)；v192 项目数值改为 3x25=75、费用 100->45", 0.0f },
	{ "PlantIceSunMine",         -1, -1, -1, 0, 0, 0, 0, PBOV_MINE_SUN, "IceSunMine.cs:125 Explode() -> CreateColdEffect(camp,gridPos,eventList) 全屏冻 3s + 20 伤害 + 每只被冻僵尸 15 阳光；随后 SunCreate(pos,50)（项目 2026-11-07 定为两颗各 50）", 0.0f },

	/* ================= 六、裂荚类：前后射 =================
	 * .res 的 FireDefinition.firePosMarkerPaths 有两个发射点：
	 *   .../HeadRight/Marker2D   向右
	 *   .../HeadLeft/Marker2D    向左
	 * 规则：身后（左侧）有僵尸时朝后打，否则朝前打。
	 * 原作用途就是对付矿工这类绕到背后的僵尸。 */
	{ "PlantSplitPea",           -1, -1, -1, 0, 0, 0, 0, PBOV_SHOOT_BACK, "firePosMarkerPaths: HeadRight + HeadLeft", 0.0f },
	{ "PlantFireSnowPea",        -1, -1, -1, 0, 0, 0, 0, PBOV_SHOOT_BACK, "firePosMarkerPaths: HeadRight + HeadLeft", 0.0f },
	{ "PlantFireSnowPeaG",       -1, -1, -1, 0, 0, 0, 0, PBOV_SHOOT_BACK, "firePosMarkerPaths: HeadRight + HeadLeft", 0.0f },

	/* ================= 七、特殊机制（组件整块实现）=================
	 *
	 * 这一组植物的共同特点：**数据表里一片空白**
	 *   （flags=0 / fireInterval=0 / projectile=0 / 无爆炸无近战），
	 * 因为全部行为都在 C# 组件里，.res 一个字段都不带。 */

	/* ---- 7.1 三叶草 BloverComponent ----
	 * 原作 TowerDefensePlantCactusBlover.cs:186 / TowerDefensePlantSnowBlover.cs
	 *   IdleEntered -> Run()（播 Blow，期间 invincible）
	 *   BloverComponent.Execute() 遍历 GetCharacterTarget(owner, checkLine, checkCollision)
	 *     空中单位(maskFlags&2) + blowAirCharacterOut -> Blow()      直接吹飞出屏
	 *     其它单位 -> BlowBack(blowLength=0.5 格, blowTime=2.0s)     往后推半格
	 *   OnBlowOver -> Destroy()                                     吹完自身消失
	 * 即「种下就吹，吹完就没」，是消耗品。 */
	{ "PlantCactusBlover",       -1, -1, -1, 0, 0, 0, 0, PBOV_BLOWER, "BloverComponent + Spike 刺雨", 0.0f },
	{ "PlantSnowBlover",         -1, -1, -1, 0, 0, 0, 0, PBOV_BLOWER, "BloverComponent（冰系）", 0.0f      },

	/* ---- 7.2 加农炮 CannonComponent ----
	 * 7 门炮都是「装填完成后玩家手动选点」（CannonComponentDefinition 默认
	 * mode="Marker" / autoAttack=false，v163 定案），逐株差异见
	 * plant_behavior.c 的 s_cannon_specs[]：
	 *
	 *   名称                  restTime  炮弹                落点           附加效果
	 *   PlantCobCannon        35        CobCannonCob        3x3 / 1800     —
	 *   PlantIceCobCannon     30        IceCobCannonCob     3x3 / 1800     全场冰冻
	 *   PlantDoomCobCannon    30        DoomCobCannonCob    5x5 / 1800     留弹坑
	 *   PlantPumpkinCannon    30        PumpkinCannonCob    单格 / 1800    空地种南瓜
	 *   PlantGarCobCannon     30        GarCobCannonCob     3x3 / 3000     魅惑橄榄球僵尸
	 *   PlantPotatoCobCannon  30        PotatoCobCannonCob  单格 / 1800    50 阳光
	 *   PlantPeaCannon        30        PeaCobCannonCob     3x3 / 1800     豌豆炸弹散射
	 *
	 * 本表这几行的 hurt 只是 pb_explode() 的兜底值（炮不走那条路），
	 * 真正的落点伤害由 PbCannonSpec.dmg 提供。 */
	{ "PlantDoomCobCannon",      -1, -1, -1, 0, 0, 0, 1800, PBOV_CANNON,
	  "DoomCobCannon.cs:34 restTime=30 + 毁灭菇炮：落点 5x5（CreateExplode 2.5,2.5）+ ExplodeDoomShroom 音效 + 落点留 CraterDayGround 弹坑", 0.0f },
	{ "PlantIceCobCannon",       -1, -1, -1, 0, 0, 0, 1800, PBOV_CANNON,
	  "IceCobCannon.cs:42 restTime=30 + 寒冰炮：落点 3x3 + CreateColdEffect(camp,gridPos) 全场 Frozen 3s / Hurt 20；炮弹 baseDamage=0", 0.0f },
	{ "PlantPumpkinCannon",      -1, -1, -1, 0, 0, 0, 1800, PBOV_CANNON,
	  "PumpkinCannon.cs:35 restTime=30 + 南瓜炮：落点单格（CreateExplode 1.0,0.2），没打到僵尸时改种 PlantPumpkin 孤壳", 0.0f },
	{ "PlantGarCobCannon",       -1, -1, -1, 0, 0, 0, 3000, PBOV_CANNON,
	  "GarCobCannon.cs:34 restTime=30 + 花瓶炮：CobCannonCob baseDamage=3000 的 Bomb(1.5,1.5)，无真实爆炸；原作落点种 VaseZombie（罐内 60/20/13/5/2 抽魅惑巨人），本移植按用户 2026-12-04 定案改为直接生成魅惑橄榄球僵尸 ZombieFootball", 0.0f },
	{ "PlantPotatoCobCannon",    -1, -1, -1, 0, 0, 0, 1800, PBOV_CANNON,
	  "PotatoCobCannon.cs:35 restTime=30 + 土豆炮：落点单格（CreateExplode 1.0,0.2）+ SunCreate(50)；没打到僵尸时改种 PlantSunMine", 0.0f },

	/* ---- 7.3 吞食 ChomperComponent ----
	 * 原作 ChomperComponent.cs:46  chewTime = 30.0
	 *      biteAttack = -1 -> 一口即吞（不走伤害结算）
	 *
	 * v222（维护者 2026-11-11）：大蒜大嘴花**不再整只吞**。
	 *   「把大蒜大嘴花可以吃别的僵尸的功能关掉，他的功能只有咬一口，
	 *    然后让僵尸换行。（别的僵尸咬他也会换行。）」
	 * 所以它从 PBOV_CHOMP 名单里摘掉，改走 comp_garlicchomper_try()
	 * 的专用分支：咬一口（吃数据表的 meleeDamage，0 按引擎默认 20）、
	 * 然后把**被咬的那只**赶到相邻行；PBOV_GARLIC 保留 —— 僵尸主动啃它
	 * 也照样换行（zombie_try_plant_reaction 的大蒜支）。 */
	{ "PlantGarlicChomper",      -1, -1, -1, 0, 0, 0, 0, PBOV_GARLIC, "v222：只咬一口 + 驱赶换行（不再吞食）", 0.0f },
	{ "PlantChomperBlow",       -1, -1, -1, 0, 0, 0, 0, PBOV_CHOMP, "ChomperBlow.cs chewTime=30 + ChomperComponent", 0.0f },
	{ "PlantChomperPot",        -1, -1, -1, 0, 0, 0, 0, PBOV_CHOMP, "ChomperPot.cs chewTime=30 + ChomperComponent", 0.0f },
	{ "PlantChomperZ",          -1, -1, -1, 0, 0, 0, 0, PBOV_CHOMP, "ChomperZ.cs chewTime=30 + ChomperComponent", 0.0f },
	{ "PlantSpikeChomper",      -1, -1, -1, 0, 0, 0, 0, PBOV_CHOMP, "SpikeChomper.cs chewTime=30 + ChomperComponent", 0.0f },

	/* ---- 7.4 清墓碑 GravebusterComponent ----
	 * 原作 GravebusterComponent.cs:22  consumeDuration = 5.0
	 *      requireGravestoneTarget = true -> 必须种在墓碑格上，
	 *      IdleProcessing 里找不到墓碑就不进入 Gravebuster 状态。
 * 墓碑格（TowerDefenseGravestone）已于 v74 落地：
 *   battle_world_spawn_grave / battle_world_clear_grave / battle_world_grave_at，
 *   且已在 battle_actions.c 里挡种植。v90 起 comp_grave_try 到点会真正清掉
 *   本格墓碑，不再是「种下→5 秒→消失」的占位实现。 */
	{ "PlantGraveMine",          -1, -1, -1, 0, 0, 0, 0, PBOV_GRAVE, "GravebusterComponent（墓碑系统未移植）", 0.0f },
	{ "PlantGravebusterG",       -1, -1, -1, 0, 0, 0, 0, PBOV_GRAVE, "GravebusterComponent（墓碑系统未移植）", 0.0f },

	/* ---- 7.5 磁力 MagnetComponent / MagnetCoinComponent ----
	 * 原作 MagnetComponent.cs:22  checkRange=(2.5,2.5) 格
	 *      breakDownTime = 15.0（吸下来的铁器 15 秒后消失）
	 *      -> 把僵尸身上的 Armor 扯下来，僵尸只剩本体血量
	 * MagnetCoinComponent 是吸金币的，本引擎没有金币掉落，
	 * 金盏吸金磁只保留它自带的 produceInterval=25 产阳光。
	 * ⚠ 磁力土豆雷/磁力坚果/寒冰磁力菇 同时还有自己的爆炸/近战逻辑，
	 *   磁力只是附加能力，不会替代原有行为。
	 * 磁力土豆雷保留 PBOV_MAGNET 标签，由爆炸流程统一吸引目标。 */
	{ "PlantMagnetMine",         -1, -1, -1, 0, 0, 0, 0, PBOV_MAGNET, "接触后延迟 1 秒，吸引周围带磁力装备的僵尸和车辆后引爆", 0.0f },
	{ "PlantMagnetnut",          -1, -1, -1, 0, 0, 0, 0, PBOV_MAGNET, "MagnetComponent checkRange=2.5", 0.0f },
	{ "PlantMagnetShroomIce",    -1, -1, -1, 0, 0, 0, 0, PBOV_MAGNET, "MagnetComponent + FireComponent", 0.0f },
	{ "PlantMariGoldMagnet",     -1, -1, -1, 0, 0, 0, 0, PBOV_MAGNET, "MagnetCoinComponent + produce 25s", 0.0f },

	/* ================= 八、一次性冰冻系（v19 第二批）=================
	 *
	 * 这一组全是「钻石/一次性」植物：种下去播一段动画，
	 * 播完调用 TowerDefenseCharacter.CreateColdEffect()：6388
	 *     foreach (GetCampTarget(camp)) 施加 CreateSnowEventList()
	 *     CreateSnowEventList():6402
	 *         TowerDefenseCharacterEventForzen { time = 3.0 }   冰冻 3 秒
	 *         TowerDefenseCharacterEventHurt   { num  = 20.0 }  20 点伤害
	 * 然后 Destroy() 自身消失。
	 *
	 * 注意：数据表里这三株 flags=0、没有任何攻击字段，
	 * 因为行为全在 _Ready/AnimeCompleted 里。 */
	{ "PlantIceKing",        -1, -1, -1, 0, 0, 0, 0, PBOV_FREEZE | PBOV_CARD_RESET, "IceKing.cs:118 全场冰冻 + 卡片冷却清零", 0.0f },
	{ "PlantIceSunShroom",   -1, -1, -1, 0, 0, 0, 0, PBOV_FREEZE, "IceSunShroom.cs:117 全场冰冻", 0.0f },

	/* 雪花寒冰菇 PlantSnowShroom.cs:150-180
	 *   25 轮 × 0.3s，每轮给**每个格子**各发一发落雪弹
	 *   baseDamage = 50, useFall=true, ySpeed=400, z=600+rand(0,200)
	 *   25 轮结束后再 CreateColdEffect() 全场冰冻 3s。
	 * 单发 50 × 25 轮 = 每只僵尸最多 1250（原作是按格撒弹，实际命中数随位置浮动）。 */
	{ "PlantSnowShroom",     -1, -1, -1, 0, 0, 0, 0, PBOV_FREEZE | PBOV_SNOWRAIN, "SnowShroom.cs:150 25 波雪弹 + 冰冻", 0.0f },

	/* ================= 九、被啃时反制（v19 第二批）=================
	 *
	 * 魅惑大蒜 TowerDefensePlantHypnoGarlic.cs:35 AttackDeal
	 *   _Ready() 里 instance.invincibleHurt = true（啃不掉血）
	 *   case "Eat": SkipInvincibleHurt(max(10,num)); character.Garlic();
	 *               character.Hypnoses();
	 *   -> 僵尸咬一口就被魅惑（转成己方），大蒜自身不死。
	 *
	 * 红眼菇 TowerDefensePlantGargantuarShroom.cs:32 AttackDeal
	 *   case "Eat": 把啃它的僵尸 Destroy()，原地创建一个
	 *               "ZombieGargantuarRedEyes"（红眼巨人），并 Hypnoses()。
	 *   -> 吃红眼菇的僵尸会被替换成「己方红眼巨人」。
	 *
	 * 移植版没有阵营系统，用 hypno 标记表示：
	 *   被魅惑的僵尸掉头向右走，走出右边界后移除。 */
	{ "PlantHypnoGarlic",        -1, -1, -1, 0, 0, 0, 0, PBOV_HYPNO | PBOV_GARLIC, "HypnoGarlic AttackDeal:Eat -> Hypnoses + Garlic 驱赶", 0.0f },
	/* v222（维护者 2026-11-11）：「魅惑菇丛不能正确魅惑单位。」
	 * 原作 TowerDefensePlantHypnoPatch.cs:150 AttackDeal("Eat")：
	 *   instance.sleep / 非 Eat 直接返回；否则 character.Hypnoses()，
	 *   eatTime++、记下血最厚的 spawnPacket，eatTime >= 3 -> Destroy()。
	 * 移植版此前根本没登记这一株（plant_behavior.c 的旧注释写着「未移植」），
	 * 于是它只是块 300 血的摆设。现在挂 PBOV_HYPNO 走通用「被啃即魅惑」，
	 * 计数 / 召唤由 battle_plants.c::comp_hypnopatch_try() 接管。
	 * ⚠ 不能进 pb_hypno_oneshot()：那名单是「魅惑一只就消失」。 */
	{ "PlantHypnoPatch",         -1, -1, -1, 0, 0, 0, 0, PBOV_HYPNO, "HypnoPatch AttackDeal:Eat -> Hypnoses + 记录 3 只后自毁 + 每 30s 召唤", 0.0f },
	{ "PlantPotGarlic",          -1, -1, -1, 0, 0, 0, 0, PBOV_GARLIC, "大蒜花盆：为本格植物染蒜味（驱赶啃食者）", 0.0f },
	{ "PlantThreePeaterG",       -1, -1, -1, 0, 0, 0, 0, PBOV_GARLIC, "大蒜三线射手：驱赶两侧僵尸", 0.0f },
	{ "PlantGargantuarShroom", -1, -1, -1, 0, 0, 0, 0, PBOV_HYPNO | PBOV_GARG_SPAWN, "GargShroom AttackDeal:Eat -> 红眼巨人+魅惑", 0.0f },

	/* ================= 十、亡语烧行（v19 第二批）=================
	 * 火爆坚果 TowerDefensePlantJalaNut.cs:84 DestroySet()
	 *   if (!over) { over = true; Explode(); }
	 *   Explode(): TowerDefenseCharacter.CreateJalapenoFire(camp, gridPos, 1800.0)
	 * 即「坚果被吃掉时烧掉整行 1800」——是亡语型 LINE，不是种下即炸。 */
	{ "PlantJalaNut",        -1, -1, PB_EXP_LINE, PBOV_OFF(0), 0, 0, 1800, PBOV_DEATH_EXPLODE, "JalaNut DestroySet -> 烧整行 1800", 0.0f },

	/* ================= 十一、受伤触发增益 =================
	 * 魔法石坚果 TowerDefensePlantMagicStoneNut.cs:70 / 99
	 *   DamagePoint 变化且未死亡 -> CastHaste()
	 *   CastHaste():
	 *     foreach (GetCampFriendly(camp))  if (IsMagicPhysique)
	 *         buff.AddBuff(new TowerDefenseCharacterBuffCoffee {
	 *             timeScaleValue = 3.0,   // 攻速 x3
	 *             time = 5.0 });          // 持续 5 秒
	 * 即「挨打就给全场魔法系植物上 5 秒咖啡 buff」。
	 * 移植版没有 physique 分类，暂对全场植物生效。 */
	{ "PlantMagicStoneNut",  -1, -1, -1, 0, 0, 0, 0, PBOV_HASTE, "MagicStoneNut CastHaste: x3 / 5s", 0.0f },

	/* ================= 十二、豌豆大炮（v20 / v163 校正）=================
	 * 与其它加农炮共用 CannonComponent + Marker 手动选点，参数差异：
	 *   TowerDefensePlantPeaCannon.cs:43   _restTime = 30.0（其它炮是 35）
	 *   PeaCannonDefinition.res            projectileName = "PeaCobCannonCob"
	 *   Registry/Projectile/Config/CannonCob/PeaCobCannonCob.tres
	 *                                      rangeType = "Bomb"
	 *                                      rangeSize = (1.5, 1.5) -> 3x3 格
	 *                                      hitEffect = PeaCobCannonExplode
	 *   PeaCobCannonExplode.tscn 的 Eventlist = [ExplodeHurt num=1800]，
	 *   场景脚本 _Ready 里 CreateExplode 之后再 AttackCreateAsync()：
	 *   10 波 x 36 向普通豌豆（每发 20 伤，打不到气球）—— 即「豌豆炸弹」。
	 *
	 * v163 之前这里只看了 projectileData.baseDamage，把落点当成单体命中；
	 * 真正的爆炸框与散射都写在落点 effect 场景里。现在 7 门炮统一 3x3，
	 * 豌豆大炮额外喷豌豆炸弹。
	 *
	 * PBOV_PEA_CANNON 仍然有用：区分 30s 装填、专属弹种 PeaCobCannonCob、
	 * 以及落点的豌豆炸弹标记（Bullet.pea_bomb）。 */
	{ "PlantPeaCannon",      -1, -1, -1, 0, 0, 0, 1800, PBOV_CANNON | PBOV_PEA_CANNON, "PeaCannon restTime=30 baseDamage=1800", 0.0f },

	/* ================= 十三、弹射（QQ弹弹大喷菇，v20）=================
	 * TowerDefensePlantSpringFumeShroom.cs:133 Hit()
	 *   身前半格（0.5 格判定框）内有僵尸进入 -> Hit：
	 *     Hurt(50.0)；physique >= HUGE 时 Hurt(100.0)
	 *     character.ySpeed = -200                        // 抛物线起跳
	 *     Tween 2.0s 把 x 推到 x + 2 格（hypnoses 时 -2 格）
	 *     置 jumpOver = true -> 飞行期间越过其它植物，不啃食
	 *   冷却：springList 里同一只僵尸 0.5s 内只弹一次
	 * 即「把踩上来的僵尸往后弹 2 格」——是击退型控制，不是杀伤。
	 * v298（维护者 2026-11-15）：移植版把这份 Hurt 关掉，并给植物加
	 * 消耗次数上限（普通僵尸累计 4 次 / 巨人砸击 2 次），见
	 * battle_plants.c / battle_zombies.c 的 v298 段。上面两行 Hurt
	 * 只作为原作考证保留，不再是移植版行为。 */
	{ "PlantSpringFumeShroom", -1, -1, -1, 0, 0, 0, 0, PBOV_SPRING, "SpringFumeShroom.cs:133 弹飞 2 格；v298 无伤害 / 普通 4 次 / 巨人 2 次", 0.0f },

	/* ================= 大喷菇雾气（v32）=================
	 * TowerDefensePlantFumeShroom(C)ComponentSet 的 AttackComponent：
	 *   checkShape = SegmentShape2D a=(0,0) b=(100,0)  -> 前向线段 0..100px
	 *   checkLine = True（限本行）、checkHeight = True
	 *   事件 = [Hurt num=40(FumeShroomC)/20(FumeShroom), damageFlags=2]
	 * damageFlags=2 的语义（TowerDefenseCharacterInstance.FlagHurt）：
	 *   bit1(盾) 不在 -> HasShieldArmor 层被**跳过**，铁门/梯子/报纸不吸收；
	 *   bit2(盔) 在   -> 路障/铁桶先吸收，剩余进本体。
	 * FumeShroomC 的 eventList 还有第二个事件 AddBuff(BuffCherry)：
	 *   TowerDefenseCharacterBuffCherry：time=3.0，到期在僵尸位置
	 *   CreateExplode(1.5 格) + ExplodeHurt 100（camp 取对方阵营，
	 *   即僵尸自爆伤周围僵尸），重复命中 time=max(3.0, 现值)。 */
	{ "PlantFumeShroom",         -1, -1, -1, 0, 0, 0, 0, PBOV_FUME, "FumeShroom AttackComponent: 线段 0→100px, Hurt 20 damageFlags=2 穿盾; cs:42 fireInterval=2.0", 2.0f },
	{ "PlantFumeShroomC",        -1, -1, -1, 0, 0, 0, 0, PBOV_FUME | PBOV_CHERRY, "FumeShroomC AttackComponent: 线段 0→100px, Hurt 40 damageFlags=2 穿盾 + AddBuff(BuffCherry time=3.0) 3 秒后自爆 100; cs:42 fireInterval=1.5", 1.5f },
	/* v325（维护者 2026-11-22）：大海菇此前**只借了雾、没有攻击模式**。
	 * 它早在 k_fume_family_names 里，所以喷气特效一直有；但 PBOV_FUME 只给了
	 * 大喷菇与樱桃大喷菇，于是这株卡在两处死胡同里：
	 *   ① plant_melee_prepare_visual 的 `!splat && ml->fume` 不成立
	 *      -> 攻击时不播 Fire 动作（plant_action_catalog.h 里其实已经有
	 *         plants_anim/FumeSeaShroom/Fire.png，30 帧 @12fps）；
	 *   ② pb_melee 把 forward 留成 0 -> melee_in_range 落到「居中矩形」那档，
	 *      半宽 = meleeWidth/2 = 50 世界单位，只够打自己左右各半格，
	 *      水里来怪基本摸不到，实战表现就是「不攻击」。
	 * 逆向 TowerDefensePlantFumeSeaShroom.cs 与 FumeShroom 同构：
	 *   _Ready : SetCheckAreaSegmentLengthX(0, GetMapGridSize().X * 6.5f)
	 *   Attack : _fireParticles.Restart(); AudioPlay("Fume"); AttackEventExecute()
	 *   _fireInterval = 2.0（:42）
	 * AttackComponent 的 damageFlags 也是 2（穿盾），与大喷菇一致。
	 * 所以玩法位直接复用 PBOV_FUME；只有射程那条 6.5 格另开 forward 档位 4
	 * （见 battle_plants.c::FUME_REACH_SEA_W），不动大喷菇的 4.5 格。
	 * 那 0.5f 的差额是原作设定：4.5f*80=360 正好等于 FUME_REACH_RIGHT_W。 */
	{ "PlantFumeSeaShroom",      -1, -1, -1, 0, 0, 0, 0, PBOV_FUME, "FumeSeaShroom AttackComponent: 与 FumeShroom 同构, Hurt 20 damageFlags=2 穿盾; cs:67 SetCheckAreaSegmentLengthX 6.5 格; cs:42 fireInterval=2.0", 2.0f },

	/* ================= 十四、火焰区域（火焰南瓜壳，v20）=================
	 * TowerDefensePlantPumpkinFire.scn 挂的是 PeriodicAreaEventComponent：
	 *   attackMethod = "StaticTime"   staticTime = 1.5（秒）
	 *   eventList    = [ { num = 40.0, damageFlags = 6 } ]
	 *   区域 = 自身格子判定框（checkShape 为 null -> 用本体命中框）
	 * 即「每 1.5 秒烧一次自己格里的僵尸，每次 40 伤害」。
	 * ⚠ 不是一次性爆炸，是持续站场伤害。 */
	{ "PlantPumpkinFire",    -1, -1, -1, 0, 0, 0, 40, PBOV_FIREPATCH, "PumpkinFire PeriodicAreaEvent 1.5s/40", 0.0f },

	/* 同一组件的其它两株（顺手收进来）：
	 *   冰焰南瓜壳 PumpkinFireIce.scn
	 *       eventList = [ {num=40, damageFlags=2}, {冰系 buff} ]
	 *       staticTime = 1.5
	 *       -> 火焰区域 + 冰系减速
	 *   火炬保护伞 UmbrellaTorch.scn
	 *       eventList = [ {num=40, damageFlags=6} ]  staticTime = 1.5
	 *       -> 纯火焰区域（它的「挡投掷物」靠 BlockComponent.reboundProjectile，
	 *          本引擎还没有投手僵尸，暂不实现） */
	{ "PlantPumpkinFireIce", -1, -1, -1, 0, 0, 0, 40, PBOV_FIREPATCH | PBOV_FIREICE, "PumpkinFireIce 1.5s/40 + 冰", 0.0f },
	{ "PlantUmbrellaTorch",  -1, -1, -1, 0, 0, 0, 40, PBOV_FIREPATCH | PBOV_REBOUND, "UmbrellaTorch PeriodicAreaEvent 1.5s/40 + BlockComponent 反弹直线弹", 0.0f },
	{ "PlantNutleaf",        -1, -1, -1, 0, 0, 0, 0,  PBOV_REBOUND, "TowerDefensePlantNutleaf.cs BlockComponent 弹掉梯子/反弹直线弹", 0.0f },
	{ "PlantStarleaf",       -1, -1, -1, 0, 0, 0, 0,  PBOV_REBOUND, "TowerDefensePlantStarleaf.cs BlockComponent 弹飞物变流星", 0.0f },
	{ "PlantSealeaf",        -1, -1, -1, 0, 0, 0, 0,  PBOV_REBOUND, "TowerDefensePlantSealeaf.cs BlockComponent SetCheckRectangleSize=3.5 格，拦截直线弹", 0.0f },

	/* ================= 十五、汉堡射手（随机弹丸 8 连发，v24）=================
	 * 【原作机制】TowerDefensePlantHamburger.cs + FireComponent
	 *
	 * 1) 一次开火 = 8 连发，不是 1 发
	 *    动画 Hamburger.res：clips["Fire"] = [25, 63]，frameRate = 12，
	 *    fireAnimeTimeScale = 2.0（实播 24fps）。
	 *    events[31..38] 连续 8 帧都挂着 {"Command":"fire"}，
	 *    每个 fire 帧调一次 FireComponent.Fire() -> 一颗弹丸。
	 *    所以一轮攻击是**连打 8 颗**，跨度 (38-31+1)/24 ≈ 0.33 秒。
	 *    （脚本里 fireNum=1 只控制动画重播次数，不控制弹丸数；
	 *      场景 _bundled 里 fireNum=1、fireInterval=2.0、produceInterval=25、sunNum=50）
	 *
	 * 2) 每颗弹丸**随机**（FireComponentProjectileWeight）
	 *    TDHamburgerFireComponentDefinition.res 的嵌套权重组：
	 *      外层（加权，averageWeight=false）：
	 *        0.97 -> 内层
	 *        0.03 -> Butter（黄油，baseDamage 40，damageFlags 2）
	 *      内层（averageWeight=true -> PickUniformProjectile 等概率抽一个）：
	 *        Kernal / Pea / SnowPea / FirePea(40) / Star / Puff / Spike
	 *        / Cabbage(40) / Melon(80) / WinterMelon
	 *    PickUniformProjectile 用 randi()%n 直接等概率，
	 *    加权分支用 randf()*sum 累减。两者每次 Fire 现抽，
	 *    所以同一轮 8 发的弹种可以完全不同。
	 *
	 * 3) 它同时挂 ProduceComponent：每 25 秒产 50 阳光（数据表已带，无需覆盖） */
	{ "PlantHamburger", -1, -1, -1, 0, 0, 0, 0, PBOV_HAMBURGER, "TowerDefensePlantHamburger.cs:77 + FireComponentProjectileWeight", 0.0f },

	/* ================= 十二、v38 组件型植物（Timer/Spawn/Packet）=================
	 * 这一批的共性：行为不在 FireComponent 里，而是各自的组件脚本，
	 * 引擎侧按 PBOV 标志分派（见 battle.c 对应分支）。 */
	{ "PlantPeaWell",   -1, -1, -1, 0, 0, 0, 0, PBOV_RADIAL, "TowerDefensePlantPeaWell.cs:135 Timeout(\"Fire\")：每 fireInterval=3s **不管有没有僵尸**都从地面+10 处 36 向全圆喷弹（FromAngle(i*10 度) x 速度 200、checkAllOverride=true），弹种=projectileName（默认 Pea、20 伤、collisionFlags=1 打不到气球）", 0.0f },
	{ "PlantWildPea",   -1, -1, -1, 0, 0, 0, 0, PBOV_FAN, "WildPeaFireComponentDefinition.res：checkAllLine=true（5 条 checkRay 全场索敌）+ fireProjectileList 5 条 dir 覆写（-15/-7.5/0/7.5/15 度扇形、抛射 catapultHeight=400）、fireInterval=2.0、弹种=Pea 20 伤", 0.0f },
	/* v87：召唤目标不再统一写死 ZombieNormalWallnut，改由
	 * ALLY_SPAWN_DEFS 按植物类型查表（PlantGatlingPeaZ 等同步生效）。 */
	{ "PlantWallnutZ",  -1, -1, -1, 0, 0, 0, 0, PBOV_ALLY_SPAWN, "TowerDefensePlantWallnutZ.cs:111 每 25s SpawnZombie()=ZombieNormalWallnut+Hypnoses()+Rise(2.5)；:161 DestroySet() 死亡时再生成友方 ZombieGargantuar（0.5s 缩放登场后 Walk）", 0.0f },

	/* ---- 海冰菇：v40 补射击（原先完全不发射）----
	 * .res 里 fireInterval=0、flags 只有 WATER(0x20)，没有 SHOOT。
	 * 但 TowerDefenseIceSeaShroom.cs 是标准射击植物：
	 *   :43  private double _fireInterval = 1.5;
	 *   :47  private string _projectileName = "IcePuff";
	 *   :64  FireComponent.fireInterval = value;
	 * 资源侧 projectile=41(IcePuff)、projectileDamage=20 都在，
	 * 只差「间隔」和「会开火」这两条声明。
	 * 判据与 pb_shot() 对齐：AF 位 **或** PBOV_SHOOT。 */
	{ "PlantIceSeaShroom",       -1, -1, -1, 0, 0, 0, 0, PBOV_SHOOT,
	  "TowerDefenseIceSeaShroom.cs:43 _fireInterval=1.5 / :47 projectileName=IcePuff", 1.5f },

	/* ================= 十六、v90 原作（PvZ1）植物行为补全 =================
	 *
	 * v89 把 59 株原作植物并进主表，但「代码级行为」没跟着进覆盖表。
	 * 判据来自 resources/pvz_src/TowerDefensePlant<Name>.cs 与对应组件
	 * （ChomperComponent / BloverComponent / GravebusterComponent /
	 *  MagnetComponent / MagnetCoinComponent / CannonComponent）。
	 *
	 * 【为什么只补这 9 株，不给 54 株每行都加空行】
	 *   本表是「.res 抓不到、只能从 C# 读出来」的兜底；空行（全 -1/0/0）
	 *   不改变任何 pb_* 判定，加了等于没加。59 株里：
	 *     - 5 株 v89 前已有条目（CherryBomb / FireSnowPeaG /
	 *       HypnoShroomIce / Jalapeno / Squash）
	 *     - 多数由 TD_AF_* 标签驱动的通用机制覆盖：pb_is_potato_mine /
	 *       pb_is_spike / pb_spike / pb_explode / pb_shot 都直接读
	 *       TD_PLANT_META，无需覆盖条目（土豆雷、地刺、毁灭菇、投手、产阳光等）
	 *     - 真正要补的是下面这批「meta flags=0 或标签不全、行为整个写在
	 *       C# 组件里」的株 —— 它们的 pb_is_* 判据只认本表的 PBOV 位
	 *
	 * 【刻意不挂的 6 株 flags=0】避免制造「挂了却不生效」的假完成：
	 *   PlantTallnut / PlantWallnut  纯肉盾，flags=0 本就正确，靠 hitpoints
	 *   PlantLmitater   模仿者要复制其它植物，引擎无对应机制
	 *   PlantPlantern   照明/驱雾，表现层，无运行时分支
	 *   PlantPumpkin    套在别的植物外的保护壳，引擎不支持同格叠种
	 *   PlantUmbrellaleaf  BlockComponent 挡投掷物，引擎暂无投手僵尸
	 *   PlantTorchwood  属 ChangeProjectileComponent，接在
	 *                   battle_projectile_change.c 的 PC_PLANTS[]，不在本表
	 */
	{ "PlantChomper",        -1, -1, -1, 0, 0, 0,    0, PBOV_CHOMP,
	  "TowerDefensePlantChomper.cs + ChomperComponent.cs:40-46 chewTime=30 / biteAttack=-1 一口即吞；meta 只有 TD_AF_MELEE 且 meleeDamage=0，不挂会退化成每 1.5s 造成 0 伤害", 0.0f },
	{ "PlantBlover",         -1, -1, -1, 0, 0, 0,    0, PBOV_BLOWER,
	  "TowerDefensePlantBlover.cs + BloverComponent；pb_blover() 的 s_blovers[] 已登记本株（length=0 / airOut=1 / time=2.0）——地面僵尸推不动、空中单位直接吹出屏，与原版三叶草一致", 0.0f },
	{ "PlantGravebuster",    -1, -1, -1, 0, 0, 0,    0, PBOV_GRAVE,
	  "GravebusterComponent.cs:22 consumeDuration=5.0 / requireGravestoneTarget；v90 起 comp_grave_try 已接 battle_world_clear_grave 真清墓碑", 0.0f },
	{ "PlantGravebomber",    -1, -1, -1, 0, 0, 0,    0, PBOV_GRAVE,
	  "v394（用户）：墓碑爆破者此前整株漏登记 —— battle_actions 的墓碑格放行（v90）/必须碑上（v194）两道门与 pb_can_place 的 blocked 豁免都查 PBOV_GRAVE，没旗标=裸地碑上种不了、平地反而能种成摆件。原作 TowerDefensePlantGravebomber.cs 挂 GravebusterComponent + ExplodeComponent（GravebusterOver：Explode 后清 3x3 邻域墓碑），爆炸行为在 battle_plant_grave.c 内联实现；此处 method=-1 不登记爆炸参数，防止 explode_resolve 把它当成种下即炸的 oneshot 引信", 0.0f },
	{ "PlantHypnoShroom",    -1, -1, -1, 0, 0, 0,    0, PBOV_HYPNO,
	  "TowerDefensePlantHypnoShroom.cs:46 AttackDeal(Eat) -> over=true, Hypnoses(), Destroy()；v100 起 pb_hypno_oneshot() 在魅惑后清掉植物（一次性），不再无限魅惑", 0.0f },
	{ "PlantIceShroom",      -1, -1, -1, 0, 0, 0,    0, PBOV_FREEZE,
	  "TowerDefensePlantIceShroom.cs:82 AnimeCompleted -> CreateColdEffect() 全场冰冻 3s + 20 伤害后消失；meta flags=0，完全依赖本标志", 0.0f },
	{ "PlantMagnetsShroom",  -1, -1, -1, 0, 0, 0,    0, PBOV_MAGNET,
	  "TowerDefensePlantMagnetsShroom.cs:24 MagnetComponent，checkRange=(2.5,2.5) 格 / breakDownTime=15s，扯掉铁桶铁门梯子护甲", 0.0f },
	{ "PlantGoldMagnet",     -1, -1, -1, 0, 0, 0,    0, PBOV_MAGNET,
	  "TowerDefensePlantGoldMagnet.cs:48 MagnetCoinComponent（吸金币）；本引擎无金币掉落，按已有 PlantMariGoldMagnet 先例近似为吸护甲，属语义近似而非等价还原", 0.0f },
	{ "PlantGarlic",         -1, -1, -1, 0, 0, 0,    0, PBOV_GARLIC,
	  "TowerDefensePlantGarlic.cs:35 AttackDeal(Eat) -> character.Garlic() + SkipInvincibleHurt(max(10,num))；被啃驱赶换行，v82 三段演出", 0.0f },
	{ "PlantCobCannon",      -1, -1, -1, 0, 0, 0, 1800, PBOV_CANNON,
	  "TowerDefensePlantCobCannon.cs:34 CannonComponent restTime=35s（全库唯一 35，其余 6 门 30），抛射落点 3x3 / 1800（CreateExplode 1.5,1.5）；meta 只有 TD_AF_EXTEND，不挂不会开炮", 0.0f },

	/* ================= 十、弹道口径修正（trajectory 覆盖） =================
	 * 用户 2026-11-06 反馈：275 价的「仙人掌南瓜盾」（实为阳光南瓜掌）
	 * 发射的尖刺被当成抛射飞出去，原作是平发。 */
	{ "PlantPumpkinSun",     -1, -1, -1, 0, 0, 0,    0, 0,
	  "TowerDefensePlantPumpkinSun.cs:201 FireReady()：runningCheckId==0 -> Fire2/空中抛射，否则 Fire/地面直线；"
	  "FireDefinition.airFirst=true；两套 Spike 资源 flags 不同（抛射2/空中2 vs 直线5/地面9）。"
	  "生成表取到第一套（空中抛射）-> trajectory=LOB，地面僵尸也被抛物线打，且 pb_shot_can_hit_air 对 LOB 返 0 反而打不到气球。"
	  "改回地面直线，弹种 Spike 仍保留对空资格", 0.0f, 1 },

};

#define TD_PLANT_BEHAVIOR_COUNT \
	((int)(sizeof(TD_PLANT_BEHAVIOR) / sizeof(TD_PLANT_BEHAVIOR[0])))

/* ================= 十三、成长（GrowUpComponent）=================
 *
 * 【为什么单独一张表】
 *   GrowUpComponent 在 .res 的 ComponentSet 里只是一条**脚本引用**
 *   （res://Script/Component/TowerDefense/Character/GrowUpComponent/
 *   GrowUpComponentDefinition.cs），真正的数值是植物脚本里的导出属性：
 *     growUpTime（统一 60s）、growUpSunNum、GowUp() 里写死的目标值。
 *   所以既抓不到 .res 的字段，也塞不进上面那张按位/按爆炸参数设计的表。
 *
 * 【引擎语义】（plant_behavior.c pb_grow + battle_plants.c plant_update_grow）
 *   种下后累计 growTime 秒 -> grown = 1 -> 产物/飞弹伤害/生命按表切换一次。
 *   注意「切换」不是「叠加」：原作 GowUp 是直接赋值 num = growUpSunNum。
 *
 * 【实测数据来源】
 *   .res 侧：work/plant_attrs.json 的 sunNum（15/25/50）与 C# 默认值一致；
 *   C# 侧：下面每行的 src 标了文件与行号。 */
typedef struct {
	const char *name;
	float grow_time;   /* 秒；<=0 = 不成长 */
	int   sun_after;   /* 成长后每颗阳光数；-1 = 不变 */
	float dmg_after;   /* 成长后弹丸伤害；<=0 = 不变 */
	float hp_add;      /* 成长后加的最大生命；0 = 不加 */
	float grow_scale;  /* 成长后体型缩放；1.0 = 不改。
	                    * 原作 GrowUpComponent.ApplyGrowthScale()：
	                    *   transformPoint.Scale = Vector2.One * growUpSize[i]
	                    *   带 growTweenDuration=1.0s 补间。
	                    * 三个 Definition 变体的实测值见下：
	                    *   GrowUpComponentDefinition.res      growUpSize=[1.25]
	                    *   GrowUpComponentImpDefinition.res   growUpSize=[1.25]
	                    *   GrowUpComponentLargeDefinition.res growUpSize=[1.5]  */
	const char *src;
} PlantGrowOverride;

static const PlantGrowOverride TD_PLANT_GROW[] = {
	/* v223（维护者 2026-11-12）：幼体 15 / 长成 35，且 35 必须拆成
	 * 「15 + 20」两颗（不是一颗 35）—— 拆分在 battle_plants.c::plant_update_sun
	 * 的 PlantSunShroom 分支做，这里只管总量。
	 * 原作基准：TowerDefensePlantSunShroom.cs:60 sunNum=25、:64 growUpSunNum=50、
	 * :62 growUpTime=60；.res sunNum=25；ComponentSet -> GrowUpComponentDefinition(1.25)。 */
	{ "PlantSunShroom",        60.0f, 35,    0.0f,    0, 1.25f,
	  "v223 维护者定：15 -> 35（35 拆 15+20 两颗）；原作 C# 为 25 -> 50" },
	{ "PlantTwinSunShroom",    60.0f, 50,    0.0f,    0, 1.25f,
	  "TowerDefensePlantTwinSunShroom.cs:160 GowUp(reach=0): sunNum=50；官方「产量再翻倍」即指这条，不是两个 Marker2D；ComponentSet -> Default(1.25)" },
	{ "PlantJalaSunShroom",    60.0f, 25,    0.0f,    0, 1.25f,
	  "TowerDefensePlantJalaSunShroom.cs:50 sunNum=15、GowUp: sunNum=25；.res sunNum=15；ComponentSet -> Default(1.25)" },
	{ "PlantSunBean",          60.0f, 25,    0.0f,    0, 1.25f,
	  "v375 用户改：幼体 15 / 长成 25，每 25 秒产一次（td_plant.h produceInterval=25、sunNum=15）；原作 TowerDefensePlantSunBean.cs:52 幼体 5 / 长成 10，GowUp 仍赋 25；ComponentSet -> Default(1.25)" },
	/* v256（维护者 2026-11-13）：「把长大的阳光胆小菇攻击降回20点」。
	 * 原作 GowUp 会把 projectileData.baseDamage 从 20 抬到 40；这里把
	 * dmg_after 填回 20 —— 与幼体同值，等于**长成只换产量/体型、不加伤害**。
	 * 注意 dmg_after 是「<=0 = 不变」的覆盖值，填 20 是显式覆盖成 20，
	 * 不是「不改」；写成 0.0f 会让 plant_grown_damage() 返回 0 而回落到
	 * 植物行的 projectileDamage（也是 20，数值一样，但语义会漂）。
	 *
	 * v257（维护者 2026-11-13）：**长大时间 60s -> 70s**（多加 10 秒）。
	 * 只是本行 grow_time，产阳光量 / 长大伤害 / 体型缩放全部不动。
	 * 注意植物行的 fireInterval（v257 同步 1.5s -> 2.2s）与这里无关：
	 * 长大后不会改开火间隔，节奏仍由 td_plant.h 那一列决定。 */
	{ "PlantScaredySunShroom", 70.0f, 25,   20.0f,    0, 1.25f,
	  "TowerDefensePlantScaredySunShroom.cs:74 sunNum=15、GowUp: sunNum=25 + projectileData.baseDamage=40（原 20）；v256 维护者要求长大伤害降回 20；**弹丸** projectileData.scale=1.5（不是植物本体）；本体仍走 ComponentSet -> Default(1.25)" },
	{ "PlantVIPNut",           60.0f, 15,    0.0f, 4000, 1.25f,
	  "TowerDefensePlantVIPNut.cs:78 sunNum=25、growUpSunNum=50（v287 用户改长成 sunAfter=15）、GowUp: Health(4000)/hitpointsSave+=4000、dieCreateSunNum=400；ComponentSet -> Default(1.25)" },
	{ "PlantSunpult",          60.0f, 25,   40.0f,    0, 1.25f,
	  "第三章平衡：成长后弹丸伤害 80 -> 40，幼体伤害和产阳光保持不变；原作 GowUp 为 80。" },
	/* v208（维护者 2026-11-10）：坚果向日葵的「向日葵幼体」复用成长组件。
	 * 种下先是幼体（TD_PLANTS.hitpoints=400），40 秒后长成成体 800 血；
	 * 产卡周期 40s 写在 td_plant.h 的 produceInterval。 */
	{ "PlantNutFlower",        40.0f, -1,    0.0f,  1600, 1.25f,
	  "v212 维护者定：幼体 400 血 -> 40s -> 坚果向日葵 800 血（hp_add=400）；v363 用户要求成体 2000 血 -> hp_add=1600（400+1600）；幼体不产卡，长成后产卡 40s" },
	{ "PlantSunShroomO",       60.0f, 25,    0.0f,    0, 1.50f,
	  "TowerDefensePlantSunShroomO.cs:60 _sunNum=15、:64 _growUpSunNum=25、GowUp(reach=0): _produceComponent.num=growUpSunNum；.res sunNum=15；ComponentSet -> **GrowUpComponentLargeDefinition(1.5)** —— 全库唯一用 Large 变体的植物" },
};

#define TD_PLANT_GROW_COUNT \
	((int)(sizeof(TD_PLANT_GROW) / sizeof(TD_PLANT_GROW[0])))

/* ================= 灰烬型自爆引信（2026-11-05 v66）=================
 *
 * 【原作时序】ExplodeComponent.cs
 *   IdleEntered()      -> plant.Idle()，播待机
 *   IdleProcessing()   -> SendStateEvent(explodeStateEvent)，立刻进爆炸状态
 *   ExplodeEntered()   -> sprite.SetAnimation(explodeAnimeClips, loop=false)
 *   动画播完           -> CompleteExplode() 才真正 CreateExplode() 结算伤害
 *
 * 所以「种下 -> 受伤」的间隔 = **Explode 剪辑的时长**，不是写死的常数，
 * 也不能靠「圈里有僵尸」来触发：原作樱桃炸弹种在空地上照样到点就炸。
 *
 * 时长直接从 pck 的 <Name>.res 里读：clips.Explode 的帧区间 ÷ frameRate。
 * 例：
 *   CherryBomb   Explode 0-13  14 帧 / 12fps = 1.167s
 *   Jalapeno     Explode 7-19  13 帧 / 12fps = 1.083s
 *   SunBomb      Explode 25-41 17 帧 / 12fps = 1.417s
 *   ImitaterW    Explode 50-80 31 帧 / 48fps = 0.646s（这条是 48fps）
 *
 * 表里没有的（pck 里没有独立 Explode 剪辑的）走
 * PB_EXPLODE_FUSE_DEFAULT，取樱桃炸弹同一档。 */
typedef struct { const char *name; float fuse; } TdExplodeFuse;
static const TdExplodeFuse TD_EXPLODE_FUSE[] = {
	{ "PlantCherryBomb",     1.167f },
	{ "PlantCherryPea",      1.167f },
	{ "PlantJalaCherryBomb", 1.167f },
	{ "PlantJalapeno",       1.083f },
	{ "PlantJalapenopepe",   1.083f },
	{ "PlantJalaJoker",      1.083f },
	{ "PlantJalaPurify",     1.083f },
	{ "PlantGarlicJalapeno", 1.083f },
	{ "PlantJalaTorch",      1.000f },
	{ "PlantJalaGhost",      1.250f },
	{ "PlantSunBomb",        1.417f },
	{ "PlantRelife",         4.083f },
	{ "PlantImitaterW",      0.646f },
};
#define TD_EXPLODE_FUSE_COUNT \
	((int)(sizeof(TD_EXPLODE_FUSE) / sizeof(TD_EXPLODE_FUSE[0])))

/* 表外的灰烬植物（pck 里没独立 Explode 剪辑，如樱桃豆/炸弹樱桃）用这档 */
#define PB_EXPLODE_FUSE_DEFAULT 1.167f

#endif /* PLANT_BEHAVIOR_OVERRIDES_H */
