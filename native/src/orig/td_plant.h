/* 初版由 tools/gen_assets_v11.py 生成；此后已大量手工修正，现为正式源码（禁止重跑生成器覆盖）。
 * 植物数值：pck 内 .res 覆盖值 + C# 字段初始值
 * 弹种贴图：pck 内 Projectile*.png
 * 中文名  ：Asset/Translate/Translate.zh.translation
 * 未覆盖项取基类默认：hitpoints=300 cost=100 packetCooldown=5 baseDamage=20
 * v116：弹种图元由 tools/bake_projectile_art.py 从 pck 补齐，proj_atlas.png
 *       已扩到 512x384；表尾追加了 FriedKernel / Popcorn / PumpkinKernal，
 *       TD_PLANTS 里两株植物的 projectile 索引也手工改过。
 *       整体重生成会抹掉这些修正 —— 不要跑 gen_assets_v11.py。
 * 热狗射手（PlantHotDog）按用户指定在 battle_plants.c 固定交替发射
 * 黄油和豌豆；本行 projectile=1(Pea) 不是完整的连发序列。
 */
#ifndef TD_PLANT_H
#define TD_PLANT_H

/* 弹种（对应原作 projectileName），索引 0 = 无弹道 */
typedef struct { const char *name; int ax, ay, aw, ah; int ow, oh; } TowerDefenseProjectileRow;
static const TowerDefenseProjectileRow TD_PROJECTILES[] = {
	{ "", 0, 0, 0, 0, 0, 0 },
	{ "Pea", 20, 20, 24, 24, 24, 24 },
	{ "SnowPea", 83, 19, 26, 26, 26, 26 },
	{ "Spike", 145, 24, 29, 16, 29, 16 },
	{ "Puff", 212, 20, 24, 24, 24, 24 },
	{ "Sun", 274, 19, 27, 26, 27, 26 },
	{ "BigStar", 328, 9, 48, 46, 48, 46 },
	{ "Cabbage", 401, 18, 30, 27, 30, 27 },
	{ "CabbageCob", 454, 7, 52, 49, 52, 49 },
	{ "CabbageCobX", 6, 72, 52, 48, 52, 48 },
	{ "CoinDiamond", 73, 73, 45, 45, 45, 45 },
	{ "CoinGold", 137, 73, 45, 45, 45, 45 },
	{ "Cupid", 194, 85, 60, 22, 60, 22 },
	/* v196：狂热星（PlantFeverStar）此前借用普通杨桃的 Star 图元 ——
	 * gen_assets_v11.py 的 PROJ_ALIAS 把 "FeverStar" 兜底成 "Star"，
	 * 因为它没有同名静态 PNG（维护者 2026-11-10 报「子弹贴图不是自己
	 * 的」）。原作它是 Adobe Animate 动画：
	 *   Asset/Config/Projectile/Star/FeverStar/FeverStar.res
	 *   媒体 = FirePea_flame1..3 + FirePea_spark + Projectile_FeverStar.png
	 * 即「星形弹体 + 火豌豆火焰拖尾」。tools/bake_star_projectiles.py
	 * 逐帧栅格化后取火焰最完整的一帧（71x39）贴进 proj_atlas 空闲位。 */
	{ "FeverStar", 380, 268, 71, 39, 71, 39 },
	{ "FirePeaS", 340, 84, 24, 24, 24, 24 },
	{ "GoldMelon", 389, 73, 54, 46, 54, 46 },
	{ "GoldPea", 468, 84, 24, 24, 24, 24 },
	{ "IceSpear", 2, 145, 60, 30, 60, 30 },
	{ "IceSpike", 81, 152, 29, 16, 29, 16 },
	{ "MagicPea", 148, 148, 24, 24, 24, 24 },
	{ "Melon", 197, 137, 54, 46, 54, 46 },
	{ "Nut", 261, 134, 54, 52, 54, 52 },
	{ "PearBomb", 340, 148, 24, 24, 24, 24 },
	{ "PuffShroomElfPuff", 402, 147, 27, 25, 27, 25 },
	{ "SnowStar", 465, 145, 30, 29, 30, 29 },
	{ "SpikeMelon", 2, 196, 60, 55, 60, 55 },
	{ "SpikeQX", 69, 216, 53, 16, 53, 16 },
	{ "SpikeZ", 145, 216, 29, 16, 29, 16 },
	{ "Star", 209, 209, 30, 30, 30, 30 },
	{ "StarCaltrop", 272, 208, 32, 32, 32, 32 },
	{ "StarRobot", 337, 209, 30, 30, 30, 30 },
	{ "Sunshroom", 398, 205, 35, 38, 35, 38 },
	{ "WhiteFirePea", 468, 212, 24, 24, 24, 24 },
	{ "WhiteFireSpike", 17, 280, 29, 16, 29, 16 },
	{ "WinterMelon", 69, 265, 54, 46, 54, 46 },
	{ "WinterMelonX", 132, 264, 55, 48, 55, 48 },
	{ "ZombiePea", 212, 276, 24, 24, 24, 24 },
	/* v116：原作 ProjectileMagnetDisable.png（49x50 磁铁图标），
	 * 之前借用了 Nut 的 (261,134,54,52)。由 bake_projectile_art.py 烘焙。 */
	{ "MagnetDisable", 135, 327, 49, 50, 49, 50 },
	{ "FirePea", 340, 84, 24, 24, 24, 24 },
	{ "Gloom", 212, 20, 24, 24, 24, 24 },
	/* v115：玉米粒用的是原作**独立**贴图，不是卷心菜。
	 * 原作 Registry/Projectile/Config/Kernal/Kernal.tres ->
	 *   Asset/Config/Projectile/Kernal/Sprite/Kernal/ProjectileKernal.tscn
	 * 而 Cabbage.tres -> ProjectileCabbage.tscn，两者弹种、贴图都不同。
	 * pck 内 .godot/imported/ProjectileKernal.png-*.ctex 是 21x22 的黄色
	 * 玉米粒（内容 17x17）；401,18,30,27 那格其实是 ProjectileCabbage.png。
	 *
	 * 旧实现把 Kernal 抄成 Cabbage 的坐标，因为批量生成脚本只按
	 * plant_full.json 的 projectileName 收弹种，玉米投手写的是 "Corn"，
	 * "Kernal" 没进 used 列表，v24 手工补行时便借了卷心菜图元 ——
	 * 表现就是玉米射手射出绿卷心菜、看不到玉米粒。
	 * 现在由 tools/bake_kernal_projectile.py 从 pck 解码后填进图集
	 * 空闲格 (5,4)，居中 1:1，坐标 341,277。 */
	{ "Kernal", 341, 277, 21, 22, 21, 22 },
	{ "IcePuff", 212, 20, 24, 24, 24, 24 },
	/* v116：原作 ProjectileJalaCabbage.png（红色辣椒卷心菜 30x27），
	 * 之前借用了普通 Cabbage 的 (401,18,30,27)，川菜投手射的是绿卷心菜。
	 * Registry/Projectile/Config/Cabbage/JalaCabbage.tres 是独立弹种。 */
	{ "JalaCabbage", 17, 338, 30, 27, 30, 27 },
	{ "PowShroom", 212, 20, 24, 24, 24, 24 },
	/* v116：原作 ProjectileGarlicP.png（26x26），之前借用了 Pea 的 (20,20)。 */
	{ "GarlicP", 83, 339, 26, 26, 26, 26 },
	/* v24 手动补充：黄油弹。
	 * 原作弹丸名 "Butter"（汉堡射手 3% 权重 + 玉米投手 + 黄油忧郁菇），
	 * 但本图集里没有给它留独立图元，这里借用 Cabbage 的
	 * (401,18,30,27) 占位；实际绘制由 battle_render.c 的
	 * S_PROJECTILE_BUTTER（app0:assets/game/ProjectileButter.png，
	 * 从 pck 的 ProjectileButter.png 解出）接管；命中定身 8 秒由
	 * Bullet.butter 标记驱动，与这张占位图无关。 */
	{ "Butter", 401, 18, 30, 27, 30, 27 },
	/* v77 手动补充：冰焰豌豆。
	 * 原作 Asset/Config/Projectile/Pea/IceFirePea.tres（baseDamage=40，命中挂
	 * BuffIceSpeedDown = 冰冻减速）。冰炬高坚果 / 冰焰南瓜壳的
	 * ChangeProjectile 组件会把穿过的豌豆换成它（见 battle_projectile_change.c）。
	 * 图元同样是 Adobe Animate 动画、pck 内没有静态 PNG，坐标 (276,276) 指向
	 * proj_atlas.png 的空闲格 (4,4)，由 tools/gen_fire_projectiles.py 染色填充。 */
	{ "IceFirePea", 276, 276, 24, 24, 24, 24 },
	/* v116：被生成脚本 COMP_ALIAS 合并进 Kernal 的「玉米系」弹种，
	 * 原作各有独立 .tres / .tscn 与静态 PNG（见 tools/bake_projectile_art.py）：
	 *   FriedKernel   Registry/Projectile/Config/Kernal/FriedKernel.tres
	 *   Popcorn       Registry/Projectile/Config/Popcorn/Popcorn.tres
	 *   PumpkinKernal Registry/Projectile/Config/Pumpkin/PumpkinKernal.tres
	 * PopcornX 在 pck 里没有独立贴图，继续借 Kernal，不在此列。
	 * 只往表尾追加，已有索引一律不变，TD_PROJECTILE_COUNT 自动 +3。
	 * TD_PLANTS 里 PlantCornRotater -> 47、PlantPopcornpult -> 48，
	 * 让这两株显示各自的弹；PlantPumpkinPult 05 日补成 49（见下条注释）。
	 *
	 * 2026-11-07：南瓜投手 projectile 0 -> 49。原作
	 * TowerDefensePlantPumpkinPult 的 Fire 配置里 projectileName 就是
	 * "PumpkinKernal"（work/plant_attrs.json 的 Resource_02gku / Resource_s7kx0，
	 * fireMethodFlags=2 抛射、collisionFlags=43），有开火动画却没填弹种，
	 * 表现是只抬手不出弹。projectile 存的是 TD_PROJECTILES 的数组下标，
	 * 表头 index 0 是一条空名占位（name 为空串、坐标全 0，表示「无弹」），
	 * PumpkinKernal 的下标是 49（不要按「第几个有名字的弹种」数成 48）。
	 * 原作还有一套 5% 权重的 PumpkinCannonCob（确认弹道时切 _pumpkin 贴图）
	 * 和一套 PumpkinPie，本表暂无这两个弹种图元，仍只发玉米粒。
	 */
	{ "FriedKernel", 212, 339, 24, 25, 24, 25 },
	{ "Popcorn", 270, 333, 35, 38, 35, 38 },
	{ "PumpkinKernal", 341, 341, 21, 22, 21, 22 },
	/* 2026-11-07 §40.4：魔法猫尾草 / 土杨桃 / 魔法海蘑菇补弹种。
	 * 三者在 pck 里都有独立静态 PNG（ProjectileSpikeMagic / PotatoStar /
	 * MagicBubbleShot）。v196 起 PotatoStar 已烘成**自己的**图元（见下方
	 * 该行注释），另两种仍是借用占位：
	 *   SpikeMagic   -> 借 SnowStar (465,145,30,29) 雪花状，追踪弹
	 *   MagicBubble  -> 借 Sun      (274,19,27,26)  圆泡，直线弹
	 * 待 tools/bake_projectile_art.py 扩充这两张图后，把坐标换成各自
	 * 烘焙出来的真实位置即可，名字与 TD_PLANTS 引用无需再动。 */
	{ "SpikeMagic", 465, 145, 30, 29, 30, 29 },
	/* v196：土杨桃（PlantPotatoStar）此前抄了 Star 的 (209,209)，射出来
	 * 是普通杨桃的亮黄星（维护者 2026-11-10 报「地雷星用的是普通杨桃的
	 * 子弹」）。原作 ProjectilePotatoStar.png 是 38x38 的**暗金**五角星，
	 * 由 tools/bake_star_projectiles.py 从 pck 的 ctex 解码、按 alpha
	 * 包围盒裁到 30x30 后贴进 proj_atlas 的空闲位。 */
	{ "PotatoStar", 465, 273, 30, 30, 30, 30 },
	{ "MagicBubble", 274, 19, 27, 26, 27, 26 },
	/* v117：三种「同一株植物另一套 FireComponent 的候选弹」。
	 * 原版 fireCheckList 用 FireComponentProjectileWeight 按权重抽签，
	 * 移植版生成脚本的 COMP_ALIAS 却把它们并进了主弹种，于是画面上
	 * 永远只出现主弹。逐条依据（.res 内 weight 为 0~1 浮点）：
	 *   PlantJalapult      JalaCabbage 0.9 / Jala 0.1
	 *   PlantCornpultM     MagnetDisable 0.75 / Magnet 0.25
	 *   PlantThreePeaterG  上下行 Garlic 0.7 / GarlicP 0.3，中行恒定 GarlicP
	 * 各自 registry + 独立 .tscn / PNG：
	 *   Jala    Registry/Projectile/Config/Jala/Jala.tres
	 *   Garlic  Registry/Projectile/Config/Garlic/Garlic.tres
	 *   Magnet  Registry/Projectile/Config/Magnet/Magnet.tres
	 * 运行时抽签在 gameplay/plant_behavior.c 的 PB_SHOT_MIX，
	 * 这里只登记图元（索引 53/54/55），不改动任何已有索引。 */
	{ "Jala", 17, 391, 29, 50, 29, 50 },
	{ "Garlic", 83, 403, 26, 26, 26, 26 },
	{ "Magnet", 135, 392, 49, 48, 49, 48 },
	/* v163：豌豆大炮的专属炮弹。
	 * 原作 Registry/Projectile/Config/CannonCob/PeaCobCannonCob.tres
	 *   projectileScene = Asset/Config/Projectile/PeaCobCannon/
	 *                     PeaCobCannonCob/PeaCobCannonCob.tscn
	 *   rangeType = "Bomb"  rangeSize = (1.5, 1.5)   落点 3x3 格
	 *   hitEffect = PeaCobCannonExplode（ExplodeHurt 1800 + 豌豆炸弹散射）
	 * 贴图 Projectile 族里的 PeaCobCannonCob.png 画布是 162x78（和玉米炮
	 * 的 CobCannonCob 共用），真正的大豌豆只占中间 50x50，由
	 * tools/bake_pea_cannon_cob.py 按 alpha 包围盒裁切后贴进 (3,6) 空格。
	 * 之前 fire_cannon_shell() 写死 ptype=8(CabbageCob)，豌豆大炮射出来
	 * 的是卷心菜炮弹。只往表尾追加，已有索引一律不变。 */
	{ "PeaCobCannonCob", 199, 391, 50, 50, 50, 50 },
	/* v164：其余 6 门手动炮的专属炮弹。
	 *
	 * 原作每门炮都有自己的 Registry/Projectile/Config/CannonCob/<名字>.tres
	 * 与 Asset/Config/Projectile/.../<名字>.tscn，贴图就是同名 PNG
	 * （pck 内 .godot/imported/<名字>.png-*.ctex）。此前 fire_cannon_shell()
	 * 对豌豆炮以外的 6 株一律发 ptype=8(CabbageCob)，画面上全是同一颗卷心菜
	 * 炮弹 —— 用户 2026-11-09 报「玉米大炮就有问题」。
	 *
	 * 尺寸取自 tscn 的 sprite scale（Cob/Ice/Gar/Doom 均 1.0，Potato/Pumpkin
	 * 是 0.6，已在烘焙时缩放），由 tools/bake_cob_cannon_cobs.py 烘进
	 * proj_atlas.png 第 8/9 行。图元比 64px 格大是有意的：ax/ay/aw/ah 只是
	 * 图集源矩形，不要求对齐格，draw_projectiles() 按 aw/ah 1:1 绘制
	 * （原作世界坐标即图像素）。只往表尾追加，已有索引一律不变。
	 *
	 *   CobCannonCob        162x78  经典玉米炮
	 *   IceCobCannonCob     179x85  寒冰炮（落点 3x3 + 全场冰冻）
	 *   GarCobCannonCob      99x78  花瓶炮（落点种花瓶僵尸，不爆炸）
	 *   DoomCobCannonCob     84x78  末日炮（落点 5x5 + 弹坑）
	 *   PotatoCobCannonCob   48x35  土豆炮（落点单格 + 50 阳光）
	 *   PumpkinCannonCob     56x35  南瓜炮（落点单格，空地种南瓜） */
	{ "CobCannonCob", 0, 448, 162, 78, 162, 78 },
	{ "IceCobCannonCob", 162, 448, 179, 85, 179, 85 },
	{ "GarCobCannonCob", 341, 448, 99, 78, 99, 78 },
	{ "DoomCobCannonCob", 0, 534, 84, 78, 84, 78 },
	{ "PotatoCobCannonCob", 84, 534, 48, 35, 48, 35 },
	{ "PumpkinCannonCob", 132, 534, 56, 35, 56, 35 },
	/* v296 阳光魅惑菇的「阳光孢子」。源图是维护者提供的「阳光孢子.png」
	 * （337x176 透明底，中间一团金色光晕），由 tools/bake_sun_spore.py
	 * 按 alpha 包围盒裁成 45x43，贴进 proj_atlas.png 的空白区 (208,576)。
	 * 独立素材：native/assets/game/ProjectileSunSpore.png。
	 * 只往表尾追加，已有索引一律不变。 */
	{ "SunSpore", 208, 576, 45, 43, 45, 43 },

	/* v301：第 10 章魔法系的两枚新弹，图元由 tools/bake_magic_projectiles.py
	 * 从 pck 原始资源烘焙后追加（只写空白像素，已有弹种坐标一律不变）。
	 *   MagicShock    魔法睡莲（PlantLilyPadMagic）5 秒一发的冲击法阵，
	 *                 Adobe Animate 动画第 6 帧（25 帧 clip 里不透明像素最多
	 *                 的一帧）；弹数据 baseDamage 50 / hitBody / isMagic。
	 *   PumpkinWizard 巫师南瓜（PlantPumpkinWizard）20 秒三连投的变形南瓜，
	 *                 pck 内静态 PNG 61x61（弹数据 baseDamage 0，变形事件在
	 *                 hitTargetEventList 里）。 */
	{ "MagicShock", 382, 313, 67, 77, 67, 77 },
	{ "PumpkinWizard", 257, 385, 61, 61, 61, 61 },

	/* v307：第 10 章「魔法海蘑菇 / 荧光魅惑菇」的三枚弹。
	 * 同样只往表尾追加，前面所有索引不变（数据行的 projectile 字段是
	 * 「下标 + 1」，所以这三枚的编号是 66 / 67 / 68）。
	 *   MagicBubbleShot 魔法海蘑菇的普通泡泡：baseDamage 40 / hitBody /
	 *                   isMagic，hitTargetEvent = MagicCellImpact（默认
	 *                   参数，blowBack=0、seal=false），即命中时**同格
	 *                   其它僵尸各吃一发**，不击退也不封印。
	 *                   图：SeaShroomMG_bullet1.png，29x29。
	 *   MagicBubbleSeal 同一个 ComponentSet 的封印泡泡：baseDamage 80，
	 *                   MagicCellImpact{ seal = true } —— 除同格扩散外，
	 *                   还给**命中目标本体**挂 BuffMagicAnchor（3 秒把
	 *                   timeScale 乘成 0 = 完全定住，非 BOSS 才生效）。
	 *                   图：SeaShroomMG_bullet2.png，48x48。
	 *   MagicFlashBall  荧光魅惑菇的共鸣闪光：baseDamage 0，rangeType Bomb /
	 *                   useRange / rangeSize(1.5,1.5)，命中给 3x3 内所有
	 *                   敌方僵尸 BuffDizziness{time=5.0} —— 纯控制、零伤害。
	 *                   图：Adobe Animate 动画第 23 帧（25 帧 clip），63x39。
	 * 三枚图元由 tools/bake_magic_projectiles.py 从 pck 原始资源烘焙，
	 * 只写图集里的空白像素。 */
	{ "MagicBubbleShot", 465, 337, 29, 29, 29, 29 },
	{ "MagicBubbleSeal", 328, 392, 48, 48, 48, 48 },
	{ "MagicFlashBall", 384, 396, 63, 39, 63, 39 },
	/* v310 宝藏树桩（PlantRichwood）的「宝箱弹」。
	 * 原作 Asset/Config/Projectile/Chest/ChestDefault.tres：
	 *   name = "Chest"、baseDamage = 100.0、
	 *   hitTargetEventList = [HitBack{length=0.15, time=0.1},
	 *                         ExplodeProjectileFromMetaData]、
	 *   splatScene = ChestBroke.tscn、splatAudio = "Bonk"。
	 * v313 平衡裁定：这 100 是原作值，运行时宝箱弹伤害改由
	 * battle_richwood.c 的 CHEST_DMG 给 60（表里的数字只是图集坐标）。
	 * 图元 ProjectileChest.png 50x45，由 tools/bake_richwood.py 从 pck 烘焙
	 * 到图集 (256,576)。固定占索引 68，前面 68 个索引一律不变；
	 * 并行新增的弹种只能追加在它后面。 */
	{ "Chest", 256, 576, 50, 45, 50, 45 },
	/* v313：海盗三线射手的两种豌豆爆弹与财神金盏花的银币。
	 * v388（用户口径）：不改数据包 —— proj_atlas.png 维持发布版原样，
	 * 缺图弹种用形状最接近的既有图元替换：PeaBomb 兜底 Pea、
	 * CaskPea 借用 Chest 木箱（宝藏树桩那颗）。独立贴图真要上时用
	 * tools/bake_pirate_projectiles.py 重烘 atlas 后改回坐标即可。
	 * CoinSilver 也没有独立图块（与 CoinGold 共用 Coin 图集 137,73）。
	 * 只追加表尾，前面 69 个索引不动。 */
	{ "PeaBomb", 20, 20, 24, 24, 24, 24 },
	{ "CaskPea", 256, 576, 50, 45, 50, 45 },
	{ "CoinSilver", 137, 73, 45, 45, 45, 45 },
	/* v315（维护者 2026-11-15）：爆米花投手的冰焰南瓜壳升级弹。
	 * TowerDefensePlantPopcornpult.cs::PrepareProjectileData(:139) 在本格
	 * 有 PlantPumpkinFireIce 时把 Popcorn 换成 IcePopcorn；
	 * Registry/Projectile/Config/Popcorn/IcePopcorn.tres：
	 *   baseDamage 40 / rotateScale 5 / useRange=true /
	 *   rangeSize(1.5,1.5) / hitPesontage 0.5 /
	 *   hitCharacterEventList = AddBuff(IceSpeedDown)
	 * 图元 ProjectileIcePopcorn.png 35x38，由 tools/bake_icepopcorn.py
	 * 从 pck 烘焙到图集 (312,576)（Chest 右侧的空白格）。
	 * 只追加表尾：前面 73 项（含索引 0 的空弹种）下标一律不变，
	 * IcePopcorn 是 C 数组里的索引 73。 */
	{ "IcePopcorn", 312, 576, 35, 38, 35, 38 },
};
#define TD_PROJECTILE_COUNT ((int)(sizeof(TD_PROJECTILES)/sizeof(TD_PROJECTILES[0])))

typedef struct {
	const char *saveName;
	const char *cnName;
	int   cost;
	float packetCooldown;
	float hitpoints;
	float fireInterval;   /* 0 = 不射击 */
	int   fireNum;
	int   projectile;     /* TD_PROJECTILES 下标，0 = 无 */
	float projectileDamage;
	float produceInterval;/* 0 = 不产阳光 */
	int   sunNum;
	int   ax, ay, aw, ah; /* plants_atlas.png 上的内容区域 */
	int   flags;        /* TD_AF_* 能力标签（见 td_plant_meta.h） */
	unsigned int coverMask; /* 护盾可保护对象位图 */
	int   coverSelf;    /* 1 = 覆盖自己 */
	int   trajectory;   /* TD_TRAJ_* 弹道类型 */
	int   gridMask;     /* plantGridType 位掩码 */
	int   shotCount;    /* 同时发射路数（fireProjectileList 数量） */
	int   offsetLineMask; /* 行偏移位掩码（bit N+1 = 偏移 N） */
	int   checkAllLine; /* 1 = 搜索所有行 */
	float meleeInterval; /* 近战/范围攻击间隔（秒） */
	float meleeWidth;   /* 攻击范围宽（世界像素） */
	float meleeHeight;  /* 攻击范围高（世界像素） */
	float meleeDamage;  /* 近战/范围攻击伤害（0 = 用默认 20） */
	int   meleeCheckLine;/* 1 = 范围攻击限本行；0 = 跨所有行（AOE） */
	int   physiqueTypeFlags; /* CHARACTER_PHYSIQUE_TYPE 位掩码 */
	int   maskFlags;     /* 碰撞掩码 */
	int   collisionFlags;/* 碰撞掩码 */
	int   gridOverride; /* plantGridOverrideType（槽位覆盖类型） */
	float explodeRangeX;/* 爆炸范围 X（格） */
	float explodeRangeY;/* 爆炸范围 Y（格） */
	float explodeHurt;  /* 爆炸伤害（默认 1800） */
} TowerDefensePlantRow;

static const TowerDefensePlantRow TD_PLANTS[] = {
	{ "PlantBYWZ", "备用物资", 75, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 4, 18, 136, 122, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantButterGloomShroom", "黄油忧郁菇", 50, 30.0f, 1000.0f, 2.0f, 0, 0, 20.0f, 0.0f, 0, 148, 11, 136, 129, 0x0C08004, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 2.0f, 276.0f, 225.4f, 0.0f, 0, 0, 9, 59, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCactusBlover", "仙人三叶草", 175, 50.0f, 300.0f, 0.0f, 0, 3, 20.0f, 0.0f, 0, 293, 4, 134, 136, 0x0000000, 0x00000000, 0, 1, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 7, 0.0f, 0.0f, 0.0f }, /* v188 阳光 125 -> 150 */
	{ "PlantCardless", "全息卡牌投影", 175, 30.0f, /* v303 225 阳光 / CD 30s */ 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 436, 11, 136, 129, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCatFlower", "小猫向日葵", 50, 10.0f, 300.0f, 0.0f, 0, 5, 20.0f, 25.0f, 15, 580, 8, 136, 132, 0x000020C, 0x00000000, 0, 3, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCatPot", "猫砂盆", 225, 30.0f, 300.0f, 1.5f, 2, 3, 20.0f, 0.0f, 0, 724, 18, 136, 122, 0x0000214, 0x00000000, 0, 3, 0x00000406, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 258, 9, 11, 6, 0.0f, 0.0f, 0.0f },
	/* v221（用户 2026-11-11）：猫窝是**护盾形植物**（套在别的植物外面，
	 * 里面照样能种），只能替换莲叶类底座。gridMask 从 0x88（水|SURROUND）
	 * 收成 0x80（只 SURROUND），它才落到 TD_SLOT_SURROUND 那一槽 ——
	 * 原来带 WATER 位会被 pb_slot_of() 判成「主位」，占了 GROUND 槽之后
	 * 里面什么都种不进去。莲叶底座要求见 plant_behavior.c 的
	 * s_upgrade_base[]（PlantLilyPad / PlantSunPad / PlantPeaLilyPad）。 */
	{ "PlantCatPumpkin", "猫窝", 245, 30.0f, 4000.0f, 1.5f, 2, 3, 20.0f, 0.0f, 0, 868, 23, 136, 117, 0x0100224, 0x00000000, 0, 3, 0x00000080, 1, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCherryPea", "豌豆炸弹", 100, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1012, 25, 136, 115, 0x0030000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCoffeeleaf", "咖啡伞", 150, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1156, 27, 136, 113, 0x4000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 8, 2, 2, 0, 0.0f, 0.0f, 0.0f },
	/* v196：磁力玉米投手费用 150 -> 100（维护者 2026-11-10 定）。
	 * fireInterval 3.0s 保持不变 —— 维护者的「3 秒攻击一次」与表现状一致。 */
	{ "PlantCornpultM", "磁力玉米投手", 75, 7.5f, 300.0f, 3.0f, 1, 37, 20.0f, 0.0f, 0, 1300, 13, 136, 127, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCorntrop", "玉米地刺", 125, 7.5f, 300.0f, 1.4f, 0, 0, 20.0f, 0.0f, 0, 4, 167, 136, 117, 0x2C00014, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 1.4f, 73.0f, 33.0f, 0.0f, 0, 16, 8, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDoomCobCannon", "毁灭加农炮", 900, 50.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 148, 155, 136, 129, 0x0000100, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDoomShroomF", "烈焰毁灭菇", 150, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 293, 148, 134, 136, 0x0030000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 2.5f, 2.5f, 1800.0f },
	{ "PlantDoomTanglekelp", "毁灭海草", 225, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 436, 174, 136, 110, 0x0C30020, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 1.5f, 84.0f, 36.0f, 0.0f, 0, 0, 1, 33, 0, 2.5f, 2.5f, 1800.0f },
	{ "PlantFeverStar", "狂热星", 175, 7.5f, 300.0f, 2.0f, 1, 13, 20.0f, 0.0f, 0, 580, 154, 136, 130, 0x0180004, 0x00000000, 0, 1, 0x00000000, 5, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantFireSnowPea", "冰火裂荚射手", 175, 7.5f, 300.0f, 1.5f, 2, 38, 20.0f, 0.0f, 0, 724, 155, 136, 129, 0x0080004, 0x00000000, 0, 1, 0x00000000, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantFireTallnut", "冰炬高坚果", 500, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 868, 154, 136, 130, 0x0C00002, 0x00004080, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 73.0f, 47.0f, 0.0f, 0, 1, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	/* v194（维护者 2026-11-12）：火炬坚果阳光 150 -> 225。
	 * v235（2026-11-12）：按需求回调 225 -> 200（用户口述「火焰坚果」即此 PlantFirenut）。
	 * v388（用户）：价格 175 -> 125。 */
	{ "PlantFirenut", "火炬坚果", 125, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1017, 148, 125, 136, 0x0C00000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 67.0f, 82.0f, 0.0f, 1, 1, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantFumeShroom", "大喷菇", 50, 7.5f, 300.0f, 1.5f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C00004, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 0.0f, 1, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	/* 手工补录（2026-10-31 v32）：普通大喷菇。生成器只收有 Custom0 选卡立绘的植物，
 * 它没有独立立绘被漏掉（与忧郁菇同因）。数值取 AttackComponent：线段 0→100px、
 * Hurt 20 damageFlags=2（穿盾），fireInterval 1.5；ax/ay/aw/ah=0 走白图占位。
 * 重跑生成器时请保留这条。 */
	/* v306（维护者 2026-11-15）平衡裁定：原作 cost=200 / packetCooldown=7.5s，
	 * 且 pck 里没有 plantCover（同族的冰瓜 / 忧郁菇 / 原始钢刺果都有）。
	 * 它 1.5s 一轮 40 穿盾 + 3s 后每只僵尸 3x3 自爆 100，却没有升级底座，
	 * 这才是超模根源。改成「必须种在大喷菇上」的升级卡（见 s_upgrade_base /
	 * CHB_DEPS），价格 225、CD 20s；连底座真实门槛 100+225=325，与忧郁菇
	 * 250 / 原始钢刺果 340 同档。白天睡觉与咖啡豆 75 的成本保持不变。
	 * 人为偏离 pck 原值，重跑生成器时请保留。 */
	{ "PlantFumeShroomC", "樱桃大喷菇", 225, 20.0f, 300.0f, 1.5f, 0, 0, 20.0f, 0.0f, 0, 1156, 152, 136, 132, 0x0C00004, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 40.0f, 1, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGargantuarShroom", "红眼菇", 50, 50.0f, 150.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1305, 148, 125, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGarlicChomper", "大蒜大嘴花", 75, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 6, 292, 132, 136, 0x0400000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 0.0f, 1, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGarlicJalapeno", "大蒜辣椒", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 148, 296, 136, 132, 0x0010000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGatlingCat", "机枪香蒲", 400, 30.0f, 300.0f, 2.0f, 2, 1, 20.0f, 0.0f, 0, 292, 305, 136, 123, 0x00802F6, 0x00044000, 0, 3, 0x0000006C, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	/* ↓↓↓ 手工补录（2026-10-31）：忧郁菇本体。
	 * 生成器 gen_assets_v11.py 只收「有 *Custom0.png 选卡立绘」的植物，
	 * 忧郁菇的立绘在 adobe_animate 资源里、pck 没有独立 Custom0 图，
	 * 所以被漏掉，导致 plantCover 里的 "PlantFumeShroom" 关系无对应植物可查。
	 * 数值全部取自 TD_PLANT_META / plant_attrs.json（cost150 cd50 hp300
	 * attackInterval2.0、3x3 范围见 plant_behavior_overrides.h）。
	 * ax/ay/aw/ah = 0 -> 绘制走白图占位（按用户要求美术最后统一处理）。
	 * 重跑生成器时请把这条保留（或同步进 gen_assets_v11.py）。 */
	{ "PlantGloomShroom", "忧郁菇", 150, 50.0f, 300.0f, 2.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C00006, 0x00004100, 0, 0, 0x00000000, 0, 0x00000000, 0, 2.0f, 73.0f, 33.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSplitPea", "裂荚射手", 100, 7.5f, 300.0f, 1.5f, 2, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0080004, 0x00000000, 0, 1, 0x00000000, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGloomSquash", "窝瓜忧郁菇", 350, 30.0f, 300.0f, 2.0f, 0, 0, 20.0f, 0.0f, 0, 436, 298, 136, 130, 0x0C18004, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 2.0f, 224.0f, 34.0f, 0.0f, 0, 0, 9, 59, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGloompult", "忧郁菇投手", 350, 15.0f, 300.0f, 3.0f, 1, 39, 10.0f, 0.0f, 0, 580, 308, 136, 120, 0x0C08404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 3.0f, 73.0f, 33.0f, 10.0f, 0, 0, 9, 59, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGoldMelonpult", "黄金西瓜投手", 600, 30.0f, 1000.0f, 3.0f, 2, 15, 160.0f, 0.0f, 0, 724, 299, 136, 129, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGraveMine", "墓碑埋雷者", 75, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 868, 315, 136, 113, 0x0010000, 0x00000000, 0, 0, 0x00000100, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGravebusterG", "宝藏吞噬者", 88, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1012, 303, 136, 125, 0x0000010, 0x00000000, 0, 0, 0x00000706, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHamburger", "汉堡射手", 400, 30.0f, 8000.0f, 2.0f, 1, 40, 20.0f, 25.0f, 50, 1156, 299, 136, 129, 0x000000C, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHotDog", "热狗射手", 350, 30.0f, 1000.0f, 3.0f, 1, 1, 20.0f, 50.0f, 25, 1300, 299, 136, 129, 0x008010C, 0x00000000, 0, 1, 0x00000000, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoDoomShroom", "魅惑毁灭菇", 999, 150.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 4, 443, 136, 129, 0x0030000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 2.5f, 2.5f, 1800.0f },
	/* v203：魅惑大蒜血量 400 -> 200（维护者 2026-11-10 定）。啃一口
	 * 走 SkipInvincibleHurt 至少掉 10 血，所以血量减半是实打实的削弱。 */
	{ "PlantHypnoGarlic", "魅惑大蒜", 75, 15.0f, 50.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 148, 440, 136, 132, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoShroomShooter", "Cupid魅惑菇射手", 520, 100.0f, 300.0f, 2.0f, 1, 12, 0.0f, 0.0f, 0, 292, 443, 136, 129, 0x03800F4, 0x00000000, 0, 1, 0x0000066E, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1, 11, 0, 0.0f, 0.0f, 0.0f },
	/* v296（维护者 2026-11-15）：费用 300 -> 325、攻击间隔 1.5s -> 2.0s。
	 * 它是三路同发（shotCount/fireOffsets 三条）的寒冰仙人掌，1.5 秒一轮
	 * 三路 20 伤 + 弱冰冻过强；其余字段（血量 / 冷却 / 伤害 / 弹种）不动。 */
	{ "PlantIceCactus", "寒冰仙人掌", 275, 15.0f, 300.0f, 2.0f, 1, 18, 20.0f, 0.0f, 0, 436, 440, 136, 132, 0x0380004, 0x00000000, 0, 1, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceCobCannon", "寒冰加农炮", 500, 50.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 580, 443, 136, 129, 0x0000100, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceKing", "寒冰菇王", 325, 100.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 724, 445, 136, 127, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceSeaShroom", "海冰菇", 0, 15.0f, 300.0f, 0.0f, 0, 41, 20.0f, 0.0f, 0, 868, 469, 136, 103, 0x0000020, 0x00000000, 0, 1, 0x00000008, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	/* v315（维护者 2026-11-15）：按原作 pck 全量对齐。
	 * IceSpearDefault.tres / Fire_Resource_0311a 两处 baseDamage 都是 60，
	 * 此前误用基类默认 20（1.5s 一发的冰锥被砍成「20 伤冰豌豆」）。 */
	{ "PlantIceSpearPea", "冰锥射手", 125, 30.0f, 300.0f, 1.5f, 1, 17, 60.0f, 0.0f, 0, 1013, 436, 134, 136, 0x0000006, 0x00004000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceSquash", "冰菇窝瓜", 100, 30.0f, 99999.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1161, 436, 125, 136, 0x0C10000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 224.0f, 34.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceSunMine", "寒光土豆雷", 50, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1300, 453, 136, 119, 0x0C38092, 0x00004000, 0, 0, 0x00000044, 0, 0x00000000, 0, 1.5f, 70.0f, 49.5f, 0.0f, 1, 0, 25, 25, 0, 0.5f, 0.5f, 1800.0f },
	{ "PlantIceSunShroom", "寒光菇", 100, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 4, 586, 136, 130, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceTallnut", "高冰果", 500, 30.0f, 8000.0f, 1.5f, 1, 2, 20.0f, 0.0f, 0, 148, 587, 136, 129, 0x2020004, 0x00000000, 0, 1, 0x00000000, 4, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 17, 1, 1, 0, 0.0f, 0.0f, 1000.0f },
	/* v373（用户 2026-12-31）：冰冻坚果 225 -> 150；死亡冻结全场 3s（v319 已有）。
	 * v246（用户 2026-11-12）：冰冻坚果 175 -> 225；一次只吐一颗冰豌豆。
	 * fireNum 是 plant_update_shooting 的 burst_left 初值（一轮弹数），
	 * 与 v208 阳光南瓜掌「改 4 秒打一下」用的是同一字段；2 -> 1。
	 * 弹种仍是 2=SnowPea，射击间隔 1.5s、4000 血都不动。 */
	{ "PlantIcenut", "冰冻坚果", 150, 30.0f, 4000.0f, 1.5f, 1, 2, 20.0f, 0.0f, 0, 292, 584, 136, 132, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantImitaterW", "坚果模仿者", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 442, 580, 124, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaCherryBomb", "樱桃辣椒", 325, 100.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 580, 580, 136, 136, 0x0010000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaGhost", "魔鬼辣椒", 150, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 729, 580, 126, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaJoker", "黄油Joker", 175, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 871, 580, 130, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaNut", "火爆坚果", 125, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1016, 580, 127, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 129, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaSunShroom", "辣椒阳光菇", 35, 10.0f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 15, 1158, 580, 132, 136, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalapult", "川菜投手", 100, 7.5f, 300.0f, 1.4f, 1, 42, 20.0f, 0.0f, 0, 1300, 601, 136, 115, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantKabbageTail", "玉米卷香蒲", 225, 30.0f, 300.0f, 1.3f, 2, 7, 20.0f, 0.0f, 0, 4, 731, 136, 129, 0x00002F4, 0x00000000, 0, 3, 0x0000006C, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f }, /* v324（用户 2026-11-22）：阳光 250 -> 225。种法同步收口为「只能落在莲叶类上」，见 plant_behavior.c::s_upgrade_base 与 challenge_balance.h::CHB_DEPS。 */ /* v353（用户 2026-11-27）：阳光 225 -> 245，fireInterval 1.5 -> 1.3 秒（攻速 +15%）。 */
	{ "PlantMagicStoneNut", "魔法石坚果", 150, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 148, 731, 136, 129, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4097, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* v197 磁力土豆雷：费用 25 -> 35（维护者 2026-11-10 定），同时磁力效果
	 * 从「扯护甲」改成「把整只受磁力影响的僵尸拖到身上引爆」，见
	 * battle_plants_magnet_mine_explode()。 */
	{ "PlantMagnetMine", "磁力土豆雷", 0, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 292, 735, 136, 125, 0x0C38090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 1.5f, 70.0f, 49.5f, 0.0f, 1, 0, 25, 25, 0, 0.5f, 0.5f, 1800.0f },
	{ "PlantMagnetShroomIce", "寒冰磁力菇", 75, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 437, 724, 134, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMagnetnut", "磁力坚果", 100, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 589, 724, 118, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMariGoldMagnet", "金盏吸金磁", 75, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 0, 725, 724, 134, 136, 0x0100008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	/* v393（用户）：血量 1500 -> 2000 */
	{ "PlantMelonnut", "西瓜坚果", 75, 30.0f, 2000.0f, 3.0f, 1, 20, 40.0f, 0.0f, 0, 871, 724, 130, 136, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 35, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMelonpultSpike", "地刺西瓜投手", 125, 7.5f, 300.0f, 3.0f, 1, 25, 40.0f, 0.0f, 0, 1012, 740, 136, 120, 0x2000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 16, 9, 43, 0, 0.0f, 0.0f, 0.0f }, /* v198 阳光 325->225 / 本体伤害 100->40；对车 50 在 bullet_hit 单独判 */
	{ "PlantMoonGodBean", "月神咖啡豆", 200, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1156, 733, 136, 127, 0x0000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantNutFlower", "坚果向日葵", 150, 50.0f, 400.0f, 0.0f, 0, 0, 20.0f, 40.0f, 25, 1303, 724, 130, 136, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantNutleaf", "坚果保护伞", 150, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 5, 868, 134, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	/* v194 坚果投手：按用户规格重做（275 阳光 / 30s CD / 800 血 / 3.5s 一发 /
	 * 首发 4 豆 = 80 点）。弹道与命中结算全部由 battle_plants.c +
	 * battle_projectiles.c 的 v194 分支接管；这里只改数值，trajectory
	 * 仍留 LOB=2，别处（卡牌分类 / collisionFlags=43）还按投手读它。
	 * 1 豆 = 一颗豌豆的伤害 20，与全库 baseDamage 默认口径一致。 */
	{ "PlantNutpult", "坚果投手", 200, 30.0f, 4000.0f, 3.5f, 1, 21, 80.0f, 0.0f, 0, 148, 879, 136, 125, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPeaCannon", "豌豆大炮", 400, 50.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 292, 875, 136, 129, 0x0000100, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	/* v295（用户 2026-11-15）：豌豆香蒲价格 110 -> 225。
	 * 原版 work/plant_attrs.json 里 PlantPeaCat 的 cost 就是 225，原表 110
	 * 是移植时写低了。注意版本注释必须独立成行、不能挂在这行行尾 ——
	 * tools/check_v138.py 用 ^...\},$ 逐行解析 TD_PLANTS，行尾带注释会
	 * 让整行漏解析（tracks 计数少 1）。 */
	{ "PlantPeaCat", "豌豆香蒲", 225, 30.0f, 300.0f, 1.5f, 1, 1, 20.0f, 0.0f, 0, 436, 879, 136, 125, 0x00802F4, 0x00000000, 0, 3, 0x0000006C, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPeaLilyPad", "豌豆睡莲", 50, 7.5f, 300.0f, 1.6f, 1, 1, 20.0f, 0.0f, 0, 580, 883, 136, 121, 0x0000024, 0x00000000, 0, 1, 0x00000008, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4, 9, 41, 5, 0.0f, 0.0f, 0.0f },
	{ "PlantPeaPot", "豌豆花盆", 50, 7.5f, 300.0f, 1.6f, 1, 1, 20.0f, 0.0f, 0, 725, 868, 134, 136, 0x0000014, 0x00000000, 0, 1, 0x00000406, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantPeaWell", "豌豆许愿池", 250, 30.0f, 2000.0f, 2.5f, 0, 1, 20.0f, 0.0f, 0, 868, 875, 136, 129, 0x00000F4, 0x00000000, 0, 1, 0x0000006C, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPinata", "消消乐糖果", 100, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1023, 868, 113, 136, 0x1C00000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 73.0f, 33.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPlanternSix", "6号路灯花", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1156, 872, 136, 132, 0x1400000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 120.0f, 147.0f, 10.0f, 0, 64, 9, 43, 0, 0.0f, 0.0f, 0.0f }, /* v283: meleeDamage 20 -> 10（维护者：冰冻对僵尸伤害减半）；v141 起 20 是 EventHurt.num 默认，旧 1800 是灰烬爆炸兜底误配 */
	/* v308：大蒜花盆 50 -> 125（用户 2026-11-15 定）。
	 * 本体 300 血、只占 SURROUND 槽，价值全在「为本格所有植物染上蒜味」——
	 * 僵尸每啃一口都可能被赶去相邻行，等于给整格挂了一条持续驱散。
	 * 50 阳光买一条永久驱散明显低于同档功能植物（大蒜本体 50，但只保护
	 * 自己一格、还会被啃掉），故按用户口径提到 125。 */
	{ "PlantPotGarlic", "大蒜花盆", 50, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1302, 868, 132, 136, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantPotSpike", "地刺花盆", 50, 7.5f, 300.0f, 1.0f, 0, 0, 20.0f, 0.0f, 0, 4, 1027, 136, 121, 0x2C00014, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 1.5f, 73.0f, 33.0f, 0.0f, 0, 18, 8, 9, 6, 0.0f, 0.0f, 0.0f },
	/* v306（维护者 2026-11-15）平衡裁定：原作 cost=200 / fireInterval=2.0 /
	 * restTime=30、无 plantCover。文案「大喷换大炮！」与同族升级链口径一致，
	 * 改成必须种在大喷菇上的升级卡：价格 100（连底座 200），与忧郁菇 250 /
	 * 冰瓜 500 拉开档次。
	 * fireInterval 2.0 -> 30.0 落地原作 restTime=30 的「炮弹单独装填」：
	 * 近战喷火由 pb_melee() 读 meleeInterval=2.0，不受影响；只有炮弹走
	 * pb_fire_interval() / plant_update_shooting()，变成 30 秒一发。
	 * 人为偏离 pck 原值，重跑生成器时请保留。 */
	{ "PlantPowShroom", "辣椒大炮菇", 100, 15.0f, 300.0f, 30.0f, 0, 43, 20.0f, 0.0f, 0, 148, 1016, 136, 132, 0x1C00004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 2.0f, 100.0f, 100.0f, 40.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPuffPot", "小盆菇", 0, 7.5f, 300.0f, 1.5f, 1, 4, 20.0f, 0.0f, 0, 294, 1012, 132, 136, 0x0000014, 0x00000000, 0, 1, 0x00000406, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinCannon", "南瓜加农炮", 300, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 436, 1029, 136, 119, 0x0000090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinFire", "火焰南瓜壳", 200, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 580, 1019, 136, 129, 0x0000000, 0x00000000, 0, 0, 0x00000080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinFireIce", "冰焰南瓜壳", 100, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 724, 1028, 136, 120, 0x0000002, 0x00000000, 0, 0, 0x00000080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinSun", "阳光南瓜掌", 225, 30.0f, 4000.0f, 1.4f, 1, 3, 20.0f, 25.0f, 25, 868, 1031, 136, 117, 0x000040C, 0x00000000, 0, 2, 0x00000080, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	/* v223（维护者 2026-11-12）：双发仙人掌伤害 20 -> 10（减半）。
	 * 它一轮两发、刺还能穿透 3 只，20 点太强。 */
	/* v366（用户 2026-12-12）「伤害加 10 点」：projectileDamage 10 -> 20（v223 减半前的原值）。
	 * 一轮仍是两发、刺仍穿透 3 只，只动这一个数。 */
	{ "PlantReCactus", "双发仙人掌", 175, 7.5f, 300.0f, 1.5f, 2, 3, 20.0f, 0.0f, 0, 1013, 1012, 134, 136, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* 2026-12-10（用户）：阳光费用 100 -> 25。 */
	/* 2026-12-28（用户）：阳光费用 25 -> 0（免费种下；回收阳光仍按被回收植物自身 cost 结算，不受本费影响）。 */
	{ "PlantRelife", "生命重塑者", 0, 20.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1156, 1016, 136, 132, 0x0000000, 0x00000000, 0, 0, 0x00001080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	/* v257（维护者 2026-11-13）：阳光胆小菇攻击间隔 1.5s -> 2.2s。
	 * 只动 fireInterval（这是通用射击路径的唯一节奏源，pb_fire_interval()
	 * 没有为它登记 PBOV 覆盖值）；伤害 20、产阳光 25s/15 点、费用 50 全不变。 */
	{ "PlantScaredySunShroom", "阳光胆小菇", 25, 7.5f, 300.0f, 2.2f, 1, 4, 20.0f, 25.0f, 15, 1304, 1012, 128, 136, 0x000000C, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSeaNut", "海坚果", 100, 30.0f, 8000.0f, 3.0f, 1, 4, 20.0f, 0.0f, 0, 4, 1162, 136, 130, 0x0000024, 0x00000000, 0, 1, 0x00000008, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 41, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSeaStar", "海洋星", 175, 7.5f, 300.0f, 1.5f, 1, 24, 20.0f, 0.0f, 0, 148, 1163, 136, 129, 0x01800F4, 0x00000000, 0, 1, 0x0000006C, 5, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 41, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSnowBlover", "寒冰三叶草", 150, 50.0f, 300.0f, 0.0f, 0, 2, 20.0f, 0.0f, 0, 292, 1165, 136, 127, 0x0000000, 0x00000000, 0, 1, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSnowCornpult", "寒冰投射手", 125, 7.5f, 300.0f, 3.0f, 1, 2, 20.0f, 0.0f, 0, 436, 1177, 136, 115, 0x0080404, 0x00000000, 0, 2, 0x00000000, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSnowPeaCat", "寒冰香蒲", 250, 30.0f, 300.0f, 1.5f, 1, 2, 20.0f, 0.0f, 0, 580, 1167, 136, 125, 0x01802F4, 0x00000000, 0, 3, 0x0000006C, 2, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSnowShroom", "雪花寒冰菇", 175, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 724, 1163, 136, 129, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 35, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSpikeShroom", "雷果子", 350, 30.0f, 400.0f, 2.0f, 0, 0, 20.0f, 0.0f, 0, 868, 1163, 136, 129, 0x2C20004, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 2.0f, 2000.0f, 2000.0f, 10.0f, 1, 4112, 9, 9, 0, 0.0f, 0.0f, 1000.0f },
	{ "PlantSpringFumeShroom", "QQ弹弹大喷菇", 50, 30.0f, 400.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1012, 1162, 136, 130, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSquashKing", "窝瓜王", 100, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1156, 1158, 136, 134, 0x0C10000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 224.0f, 34.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSquidGloomShroom", "章鱼忧郁菇", 325, 30.0f, 300.0f, 2.0f, 0, 0, 20.0f, 0.0f, 0, 1300, 1162, 136, 130, 0x0C08024, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 2.0f, 73.0f, 33.0f, 0.0f, 0, 0, 9, 59, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantStarleaf", "杨桃保护伞", 125, 7.5f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 4, 1313, 136, 123, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantStressShroom", "增压大喷菇", 85, 7.5f, 300.0f, 2.0f, 0, 0, 20.0f, 0.0f, 0, 148, 1304, 136, 132, 0x0C00006, 0x00000000, 1, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunBean", "阳光豆", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 15, 298, 1300, 124, 136, 0x4000009, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 8, 2, 2, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunBomb", "阳光炸弹", 175, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 436, 1328, 136, 108, 0x0030000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	/* 这一行叠了三版改动，按时间读：
	 *   v285 阳光 600 -> 350、直伤 20 -> 40；
	 *   v319 一度改成三路（shotCount 3 / offsetLineMask 0x5）；
	 *   v321（用户 2026-11-17）：「不要三路射击了，还是单路吧，只能打一路，
	 *        不然太强了」-> 回退 shotCount 1 / offsetLineMask 0，并把
	 *        checkAllLine 1 -> 0。最后这条别漏：多路没了以后 wide 射线
	 *        （plant_shot_targets 里 all_line = shot->wide）会让它锁到隔壁行的
	 *        僵尸、刺却打在本行走空。单路仙人掌 PlantCactus 就是 1/0/0。
	 *        同批：冷却 30 -> 25、血量 1000 -> 400。
	 * 穿透 4 / 对空优先 / 灼烧 5dps×5s / 冰冻免疫 / 间隔 1.5 / 伤害 40 不动。 */
	{ "PlantSunCactus", "骄阳仙人掌", 325, 25.0f, 400.0f, 1.5f, 0, 33, 40.0f, 0.0f, 0, 580, 1307, 136, 129, 0x0100004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f }, /* v285 阳光 600->350 / 直伤 20->40；v319 三路；v321 回单路 + 冷却 25 + 血 400；v322 阳光 350->325 */
	/* v192：费用 100 -> 45（用户 2026-11-10 定）。其余字段与原作一致。 */
	{ "PlantSunMine", "阳光土豆雷", 25, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 724, 1317, 136, 119, 0x0C38090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 1.5f, 70.0f, 49.5f, 0.0f, 1, 0, 25, 25, 0, 0.5f, 0.5f, 1800.0f },
	/* v329（用户 2026-11-26）：阳光 45 -> 50；同时移除「点燃豌豆」能力（见 battle_projectile_change.c）。 */
	{ "PlantSunPad", "骄阳睡莲", 50, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 868, 1321, 136, 115, 0x0000028, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4, 9, 41, 5, 0.0f, 0.0f, 0.0f },
	{ "PlantSunPeashooter", "骄阳豌豆射手", 225, 7.5f, 300.0f, 1.5f, 1, 32, 20.0f, 0.0f, 0, 1015, 1300, 130, 136, 0x000000C, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunPot", "阳光花盆", 50, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 1156, 1316, 136, 120, 0x0000018, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f }, /* v313 75 -> 100 阳光；单次产阳光 25 -> 10；v363 100 -> 50、单次产阳光 10 -> 25，与普通向日葵一致 */
	/* v223（维护者 2026-11-12）：阳光向日葵幼体每颗只给 15 阳光
	 * （原 25），长成后 35（拆成 15 + 20 两颗，见 battle_plants.c
	 * plant_update_sun 的 PlantSunShroom 分支）。 */
	/* v366（用户 2026-12-12）：「小的时候就给 25 点阳光，价格提升到 55」。
	 * 幼体 sunNum 15 -> 25（长成后仍是 15+20 两颗，见 battle_plants.c 的 PlantSunShroom 分支），
	 * cost 50 -> 55，产出周期 25s 不动。 */
	/* v320（用户 2026-12-12）「阳光菇价格改成 20」：55 -> 20（即会长大的阳光向日葵，粉丝常称阳光菇）。 */
	{ "PlantSunShroom", "阳光向日葵", 50, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 1300, 1302, 136, 134, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* v366（用户 2026-12-12）「攻击速度提高到 2 秒以下」：fireInterval 3.0 -> 1.5 秒。
	 * 单发仍是 20 点；产阳光 22s -> 25s、每颗 25 点不变（用户 2026-12-12）。 */
	{ "PlantSunflowerPea", "豌豆向日葵", 100, 7.5f, 300.0f, 1.5f, 1, 1, 20.0f, 25.0f, 25, 4, 1451, 136, 129, 0x000000C, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunpult", "阳光菇投手", 25, 7.5f, 300.0f, 3.0f, 1, 31, 20.0f, 25.0f, 15, 148, 1453, 136, 127, 0x000040C, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTabooBean", "禁忌咖啡豆", 100, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 292, 1457, 136, 123, 0x0000001, 0x00000000, 0, 0, 0x00001010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	/* v318（用户 2026-11-17）：「禁忌毁灭菇伤害提高 800 点」
	 * —— explodeHurt 1800 -> 2600。只动这一个数；范围 2.5x2.5 格、
	 * 价格 200 / CD 150s / 白天睡觉都不动。重跑生成器时请保留。 */
	{ "PlantTabooDoomShroom", "禁忌毁灭菇", 200, 150.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 436, 1451, 136, 129, 0x0030000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 2.5f, 2.5f, 2600.0f },
	{ "PlantThreePeaterG", "大蒜三线射手", 325, 7.5f, /* v311 325->400；v345 400 -> 375（同步降伤） */ 300.0f, 1.5f, 1, 44, 12.0f, 0.0f, 0, 580, 1448, 136, 132, 0x0380004, 0x00000000, 0, 1, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTwinKabbage", "双重玉米卷香蒲", 150, 30.0f, 300.0f, 1.5f, 2, 7, 20.0f, 0.0f, 0, 724, 1448, 136, 132, 0x00802F6, 0x00005000, 0, 3, 0x0000006C, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTwinSunShroom", "双子阳光向日葵", 500, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 868, 1451, 136, 129, 0x000000A, 0x00004000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantUmbrellaTorch", "火炬保护伞", 125, 7.5f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1012, 1446, 136, 134, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantVIPNut", "至尊VIP坚果", 50, 50.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 25.0f, 15, 1156, 1451, 136, 129, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutSquash", "窝瓜坚果", 125, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 1304, 1444, 127, 136, 0x0C10000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 224.0f, 34.0f, 0.0f, 0, 1, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutZ", "僵尸坚果", 200, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 8, 1588, 128, 136, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWildPea", "狂野机枪射手", 300, 30.0f, 1000.0f, 1.5f, 1, 1, 20.0f, 0.0f, 0, 148, 1595, 136, 129, 0x0180004, 0x00000000, 0, 1, 0x00000000, 5, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWinterMelonCat", "冰瓜香蒲", 600, 30.0f, 1000.0f, 3.0f, 2, 34, 20.0f, 0.0f, 0, 292, 1595, 136, 129, 0x01002F4, 0x00000000, 0, 3, 0x0000006C, 1, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWinterMelonShroom", "冰瓜大喷菇", 250, 15.0f, 300.0f, 2.0f, 0, 34, 80.0f, 0.0f, 0, 436, 1594, 136, 130, 0x0C00004, 0x00000000, 0, 1, 0x00000000, 0, 0x00000000, 0, 2.0f, 100.0f, 100.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	/* v310：极寒冰瓜投手 350 -> 500 / CD 15s -> 20s（用户 2026-11-15 定）。
	 * 同批把攻击重做成「3 秒一发、主目标 100、溅射 40、每只被命中的僵尸
	 * 15% 概率完全冻结 1 秒、被溅射到的强减速」——fireInterval(3.0) 与
	 * projectileDamage(100) 本来就符合，故这两列不动；溅射与冻结在
	 * battle_projectiles.c / battle.c 里实现，见 WMX_* 常量。
	 * 另外它自带 3x3 冰霜光环（v303 is_cold_aura_plant），本轮不动。 */
	{ "PlantWinterMelonX", "极寒冰瓜投手", 500, 20.0f, 300.0f, 3.0f, 1, 35, 120.0f, 0.0f, 0, 580, 1600, 136, 124, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	/* 手工补录：单发豌豆射手（基因炸弹 JackGene 的植物变种目标）。
	 * 原作 TowerDefensePlantPeaShooterSingle.cs：fireInterval=1.5 / fireNum=1 /
	 * projectileName="Pea"。原作 GeneExplode 里 plantTransformName 默认即此。
	 * 无 Custom0 静态立绘（纯 adobe_animate 动画），故 ax/ay/aw/ah=0 白图占位，
	 * 与 PlantGloomShroom 同理，美术最后统一处理。数值取自 meta 表 314 行 +
	 * 原作 C# 字段默认值（cost100 cd5 hp300 dmg20）。*/
	{ "PlantPeaShooterSingle", "豌豆射手", 75, 5.0f, 300.0f, 1.5f, 1, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
    /* 原始 Snowwood：IceFireOffset3 转换组件，225 阳光，7.5 秒冷却。 */
    { "PlantSnowwood", "冰炬树桩", 125, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
/* ==== v89 原版植物增量开始 ==== */
/* 原版 PvZ1 植物（pck Chapter0 + Cover）增量接入。
 * 数值取自 .res 覆盖值，能力标签取自 TD_PLANT_META，
 * 中文名取自 Translate.zh.translation，卡面由 Idle 首帧合成。
 * 本段已冻结：现为手工维护的正式源码，禁止重跑生成器覆盖。 */
	{ "PlantBlover", "三叶草", 100, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCabbageCobX", "玉米卷重炮手", 500, 30.0f, 300.0f, 3.0f, 3, 9, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0100406, 0x00004007, 0, 2, 0x00000000, 1, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCabbagepult", "卷心菜投手", 75, 7.5f, 300.0f, 3.0f, 1, 7, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCactus", "仙人掌", 75, 7.5f, 300.0f, 1.5f, 1, 3, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCaltrop", "Caltrop", 100, 7.5f, 300.0f, 1.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2C00014, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 1.5f, 73.0f, 33.0f, 0.0f, 0, 16, 8, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCatTail", "猫尾草", 200, 30.0f, 300.0f, 1.5f, 2, 3, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0100236, 0x00086000, 0, 3, 0x0000006C, 1, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f }, /* v323（用户 2026-11-22）：攻速 3.0 -> 1.5 秒；每轮 2 发不变，故 1.5 秒两下。 */
	{ "PlantCherryBomb", "樱桃炸弹", 150, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0010000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantChomper", "大嘴花", 125, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0400000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 0.0f, 1, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCobCannon", "玉米加农炮", 500, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000100, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCoffeebean", "咖啡豆", 50, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00001010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCornRotater", "玉米旋转机", 250, 30.0f, 300.0f, 3.0f, 0, 47, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00002F6, 0x00004020, 0, 3, 0x0000006C, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCornpult", "玉米投手", 75, 7.5f, 300.0f, 3.0f, 1, 40, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDoomShroom", "毁灭菇", 125, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0030000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 2.5f, 2.5f, 1800.0f },
	{ "PlantDoomShroomGar", "红眼毁灭菇", 250, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0030002, 0x00004200, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 2.5f, 2.5f, 1800.0f },
	{ "PlantFireSnowPeaG", "冰火裂荚机枪射手", 550, 30.0f, 1000.0f, 1.5f, 4, 38, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0080006, 0x00004040, 0, 1, 0x00000000, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGarlic", "大蒜", 50, 7.5f, 400.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGatlingPea", "机枪射手", 225, 30.0f, 300.0f, 1.5f, 4, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000006, 0x00204000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGatlingPeaZ", "GatlingPeaZ", 350, 30.0f, 300.0f, 1.5f, 4, 36, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000006, 0x00404000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGatlingPot", "机枪花盆", 325, 30.0f, 300.0f, 1.5f, 4, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000016, 0x5F910410, 0, 1, 0x00000406, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantGoldMagnet", "吸金磁", 50, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000002, 0x0000C000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGravebuster", "墓碑吞噬者", 75, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000100, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoPatch", "魅惑菇丛", 150, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000002, 0x00004800, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoShroom", "魅惑菇", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoShroomIce", "冰炬魅惑菇", 125, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000002, 0x00004800, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceShroom", "寒冰菇", 75, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalapeno", "火爆辣椒", 125, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0010000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantLilyPad", "睡莲", 25, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000020, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4, 9, 41, 5, 0.0f, 0.0f, 0.0f },
	{ "PlantLmitater", "Lmitater", 100, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMagnetsShroom", "MagnetsShroom", 50, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMarigold", "金盏花", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 0, 0, 0, 0, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMelonpult", "西瓜投手", 300, 7.5f, 300.0f, 3.0f, 1, 20, 80.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPeaShooter", "双发射手", 150, 7.5f, 300.0f, 1.5f, 2, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPlantern", "路灯花", 25, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 64, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	/* v315（维护者 2026-11-15）：按原作 pck 全量对齐。
	 * Popcorn.tres / Butter.tres / Fire_Resource_s7kx0 / Fire_Resource_qpt1r
	 * 的 baseDamage 都是 40（Popcorn 750 / Butter 250 的加权树见
	 * plant_behavior.c::PB_SHOT_MIX）；此前误用基类默认 20。
	 * 25% 黄油不走本行，但默认路径也应对齐 40，避免抽签失败时数值跳变。 */
	{ "PlantPopcornpult", "爆米花投手", 200, 15.0f, 300.0f, 3.0f, 1, 48, 40.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000406, 0x00004020, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPot", "花盆", 25, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	/* v320（用户 2026-12-12）：土豆雷 10 -> 0，与「小喷菇 0 费」同口径的免费垫底位。 */
	{ "PlantPotatoMine", "土豆雷", 0, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C38090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 1.5f, 70.0f, 49.5f, 0.0f, 1, 0, 25, 25, 0, 0.5f, 0.5f, 1800.0f },
	{ "PlantPuffShroom", "小喷菇", 0, 7.5f, 300.0f, 1.5f, 1, 4, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkin", "南瓜壳", 125, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinFort", "南瓜堡垒", 125, 30.0f, 12000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000002, 0x80000000, 0, 0, 0x00000080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantScaredyShroom", "胆小菇", 25, 7.5f, 300.0f, 1.5f, 1, 4, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSeaShroom", "海蘑菇", 0, 15.0f, 300.0f, 1.5f, 1, 4, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000024, 0x00000000, 0, 1, 0x00000008, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSnowPea", "寒冰射手", 150, 7.5f, 300.0f, 1.5f, 1, 2, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSpikeRock", "地刺王", 125, 50.0f, 450.0f, 0.8f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2C20016, 0x00000008, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.8f, 73.0f, 33.0f, 0.0f, 0, 16, 8, 9, 0, 0.0f, 0.0f, 25.0f },
	{ "PlantSpringFumeShroomIceCold", "冰冰凉凉大喷菇", 50, 30.0f, 600.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000002, 0x00004000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSquash", "窝瓜", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C10000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 224.0f, 34.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantStarfruit", "杨桃", 125, 7.5f, 300.0f, 1.5f, 1, 28, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0180004, 0x00000000, 0, 1, 0x00000000, 5, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	/* v366（用户 2026-12-12）「普通向日葵价格降低到 45」。产量 25s/25 点不动。 */
	/* v320（用户 2026-12-12）：向日葵 45 -> 40。 */
	{ "PlantSunFlower", "向日葵", 40, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 0, 0, 0, 0, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunShroomO", "SunShroomO", 25, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 15, 0, 0, 0, 0, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTallnut", "高坚果", 125, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTallnutPS", "原始钢刺果", 225, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2020002, 0x20004000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 17, 1, 1, 0, 0.0f, 0.0f, 1000.0f },
	{ "PlantTanglekelp", "缠绕海草", 25, 20.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C00020, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 1.5f, 84.0f, 36.0f, 0.0f, 0, 0, 1, 33, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantThreeCactus", "三叶仙人掌", 200, 15.0f, 300.0f, 1.5f, 2, 3, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000006, 0x00004000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 3, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantThreePeater", "三线射手", 225, 7.5f, 300.0f, 1.5f, 1, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0380004, 0x00000000, 0, 1, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* v235（2026-11-12）：火炬树桩阳光 175 -> 165。
	 * v395（用户）：165 -> 125。 */
	{ "PlantTorchwood", "火炬树桩", 125, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTwinSunflower", "双子向日葵", 150, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 50, 0, 0, 0, 0, 0x000000A, 0x00004000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantUmbrellaleaf", "Umbrellaleaf", 100, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnut", "坚果墙", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutBowling", "WallnutBowling", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWinterMelon", "WinterMelon", 200, 30.0f, 300.0f, 3.0f, 1, 34, 80.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000406, 0x00024000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
/* ==== v89 原版植物增量结束 ==== */
/* ==== gen_all_plants 全量增量开始 ==== */
/* 全量未入主表植物（White/Star/Diamond/Gold/Colour 等全分类）统一接入。
 * 数值取自 plant_attrs.json derive，能力标签取自 TD_PLANT_META，
 * 中文名取自 Translate.zh.translation，卡面由 Idle 首帧合成。
 * 本段已冻结：现为手工维护的正式源码，禁止重跑生成器覆盖。 */
	{ "PlantApple", "苹果闹钟", 50, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantAppleGreen", "逆时闹钟", 50, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantBowlingEasterEgg", "BowlingEasterEgg", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantBowlingWallnutShooterBoom", "BowlingWallnutShooterBoom", 150, 50.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantBowlingWallnutShooterNormal", "BowlingWallnutShooterNormal", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantBungiSquash", "蹦极窝瓜", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C10000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCabbageCob", "玉米卷迫击炮", 100, 7.5f, 300.0f, 1.4f, 1, 8, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCabbagepultInside", "内卷投手", 100, 7.5f, 300.0f, 3.0f, 1, 7, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCactusQX", "全息仙人掌", 225, 7.5f, /* v303 275 -> 225 */ 300.0f, 2.0f, 1, 26, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000014, 0x00000000, 0, 1, 0x00000406, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCaltropMelon", "CaltropMelon", 50, 30.0f, 300.0f, 1.5f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2C00004, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 73.0f, 33.0f, 0.0f, 0, 16, 8, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCaltropSnow", "寒冰地刺", 125, 30.0f, 300.0f, 1.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2C00014, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 1.5f, 73.0f, 33.0f, 0.0f, 0, 16, 8, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCaltropZ", "僵尸地刺", 150, 15.0f, 300.0f, 1.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2C00014, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 1.5f, 73.0f, 33.0f, 0.0f, 0, 16, 8, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCatGatlingPea", "猫猫星机枪", 300, 30.0f, 1000.0f, 1.5f, 4, 28, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000204, 0x00000000, 0, 3, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* v217（用户 2026-11-11 平衡性调整）：350 -> 125 费；fireInterval 5.0 -> 1.43 秒 1 发；
	 * 伤害仍是 20（projectileDamage），卡片 CD 30 秒不动。
	 * projectile 从 0（无图元、隐形弹）改成 3(Spike，与普通猫尾草同款)：
	 * 传送演出的「渐隐 / 渐现」必须有可见弹体才看得出来。 */
	/* v221（用户 2026-11-11）：传送猫尾草价格 125 -> 175。 */
	/* v353（用户 2026-11-27）：175 -> 235。同族三株统一按 235 / 245 / 255 阶梯定价。 */
	{ "PlantCatTailTP", "传送猫尾草", 235, 30.0f, 300.0f, 1.43f, 1, 3, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x01002F4, 0x00000000, 0, 3, 0x0000006C, 1, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCatTailZ", "僵尸猫尾草", 265, 30.0f, 300.0f, 1.5f, 2, 27, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000F4, 0x00000000, 0, 3, 0x0000006C, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f }, /* v311 弹道 1(LINE) -> 3(TRACK)：复用猫尾草本体的全场追踪 + 气球优先 */ /* v324（用户 2026-11-22）：阳光 250 -> 265。 */
	/* v318（用户 2026-11-15）：300 -> 175 阳光。其余一列未动 ——
	 * fireInterval 3.0 = 每 3 秒一发；trajectory 3 + checkAllLine 1 =
	 * 全屏追踪；projectile 50 = SpikeMagic，20 伤、命中即销毁（不穿透）。
	 * 30% 淡紫传送演出挂在 battle.c::bullet_hit() 的同名弹种分支。 */
	/* v323（维护者 2026-11-22）：flags 0x01002F0 -> 0x01002F4，补 TD_AF_SHOOT(0x4)。
	 * 这一位缺了就过不了 pb_shot() 的首道闸门（plant_behavior.c:2056
	 * 的 `if (!(flags & TD_AF_SHOOT) && !(ov & PBOV_SHOOT)) return 0;`），
	 * 数据行写着 projectile=50(SpikeMagic) 也永远不出弹 —— 表现就是
	 * 魔法猫尾草只抬手不打人。同族另三株都带这一位：
	 *   猫尾草 0x0100236 / 传送猫尾草 0x01002F4 / 僵尸猫尾草 0x00000F4，
	 * 只有它漏了，属于数据缺位而不是行为设计，故直接补位而不走 PBOV 覆盖表。 */
	/* v353（用户 2026-11-27）：225 -> 255。 */
	{ "PlantCattailMagic", "魔法猫尾草", 255, 30.0f, 300.0f, 3.0f, 1, 50, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x01002F4, 0x00000000, 0, 3, 0x0000006C, 1, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4352, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCherryBean", "樱桃豆", 125, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x4000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 8, 2, 2, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCherryMine", "樱桃土豆雷", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C18090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 1.5f, 70.0f, 49.5f, 0.0f, 1, 0, 25, 25, 0, 0.0f, 0.0f, 0.0f },
	/* v215（维护者 2026-11-11）：阳光 150 -> 200，射程 1.75 -> 3 格且能吃空中单位。
	 * 卡片费用运行时读 pdef(t)->cost，没有第二份费用表。 */
	{ "PlantChomperBlow", "三叶大嘴花", 200, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0400000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 0.0f, 1, 0, 9, 3, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantChomperMagic", "魔法大嘴花", 200, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantChomperPot", "大嘴花盆", 150, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0400010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 1.5f, 92.0f, 46.0f, 0.0f, 1, 0, 8, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantChomperZ", "僵尸大嘴花", 200, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0400000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 0.0f, 1, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCoffeeBlover", "咖啡三叶草", 200, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCoffeeSheild", "护盾咖啡豆", 150, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00001010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCoffeebeanSale", "促销豆", 200, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00001010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCornpultGene", "基因玉米投手", 200, 7.5f, 300.0f, 3.0f, 1, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000404, 0x00000000, 0, 2, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantCubeBox", "魔方盒子", 225, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDayVase", "日月罐子", 100, 100.0f, 2000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000F0, 0x00000000, 0, 0, 0x0000046E, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* v312：300 阳光 / 2000 血 / 1.4s 一发 60 伤，钻石弹缩图并随弹道转向 */
	{ "PlantDiamondseed", "钻石种子", 300, 50.0f, 2000.0f, 1.4f, 1, 10, 60.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000204, 0x00000000, 0, 3, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDiceBomb", "科技骰子炸弹", 200, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00100D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDisguiserBlover", "伪装的三叶草", 100, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDisguiserCherry", "伪装的樱桃炸弹", 150, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDisguiserGatling", "伪装的机枪射手", 150, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantDisguiserSunFlower", "伪装的向日葵", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 25, 0, 0, 0, 0, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantEMPCherry", "脉冲小樱桃", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0030000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.5f, 0.5f, 1800.0f },
	{ "PlantEMPlantern", "电磁路灯花", 75, 30.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 64, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantEnergyBean", "蓄能咖啡豆", 125, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantFeverBlover", "狂热三叶草", 150, 80.0f, 300.0f, 0.0f, 0, 3, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0100000, 0x00000000, 0, 1, 0x00000000, 0, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 7, 0.0f, 0.0f, 0.0f },
	{ "PlantFirenutBowling", "FirenutBowling", 150, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantFirework", "潜艇烟花", 200, 100.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0030000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 25, 11, 0, 2.5f, 2.5f, 1800.0f },
	{ "PlantFumeSeaShroom", "大海菇", 75, 7.5f, 300.0f, 2.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C00024, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 0.0f, 1, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantFumeShroomMagic", "魔法大喷菇", 150, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGWC", "狗尾草", 275, 30.0f, 1000.0f, 2.0f, 1, 3, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00002F4, 0x00000000, 0, 3, 0x0000006C, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGarCobCannon", "僵尸加农炮", 700, 50.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000100, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGardenSet", "花园套装", 250, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGarlicBird", "蒜鸟", 200, 30.0f, 600.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGarlicBomb", "大蒜炸弹", 100, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0010000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGarlicTallnut", "大蒜高坚果", 150, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGarlicWood", "大蒜火炬树桩", 225, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGatlingCabbage", "机枪卷心菜投手", 450, 7.5f, 300.0f, 2.0f, 2, 7, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0080404, 0x00000000, 0, 2, 0x00000000, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGhostbuster", "幽灵吞噬者", 50, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000100, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGiftMachine", "礼盒机", 200, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGoldCat", "招财猫", 388, 50.0f, 1000.0f, 1.4f, 2, 11, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x01002F4, 0x00000000, 0, 3, 0x0000006C, 1, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGoldHammer", "黄金锤子", 100, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000200, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGoldPea", "吸金磁射手", 350, 15.0f, 1000.0f, 1.4f, 1, 16, 50.0f, 25.0f, 0, 0, 0, 0, 0, 0x018000C, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGravebomber", "墓碑爆破者", 100, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000100, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantGuardNut", "坚果护卫", 200, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHWC", "狐尾草", 625, 50.0f, 1000.0f, 2.0f, 1, 3, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00002F4, 0x00000000, 0, 3, 0x0000006C, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHammerLight", "荧光木槌", 50, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000200, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHurtTallnut", "受伤的高坚果", 25, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoBean", "魅惑咖啡豆", 75, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00001010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoBlover", "魅惑三叶草", 300, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0008000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 55, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoPot", "魅惑花盆", 75, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoSeed", "HypnoSeed", 0, 7.5f, 100.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoShroomGhost", "鬼影魅惑菇", 800, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000064, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoShroomLight", "荧光魅惑菇", 100, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4160, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantHypnoShroomSun", "阳光魅惑菇", 175, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceBomb", "寒冰炸弹", 200, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0010000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceKelp", "寒冰海草", 100, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000020, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1, 33, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceShroomGene", "基因寒冰菇", 202, 100.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantIceStinky", "水晶蜗牛", 123, 80.0f, 800.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2020010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 16, 1, 9, 0, 0.0f, 0.0f, 100.0f },
	{ "PlantIcenutBowling", "IcenutBowling", 175, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantInsaniKelp", "怪怪水草", 50, 30.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C00020, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 1.5f, 84.0f, 36.0f, 0.0f, 0, 0, 1, 33, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaNutBowling", "JalaNutBowling", 175, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaPurify", "净化辣椒", 150, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaTorch", "火炬辣椒", 175, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalaVase", "泡椒罐子", 50, 30.0f, 2000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000F0, 0x00000000, 0, 0, 0x0000046E, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJalapenopepe", "泡椒炸弹", 125, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0010000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantJewelBomb", "宝石炸弹", 150, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x1C10000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 73.0f, 33.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantKelpMine", "缠绕水雷", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C30020, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 1.5f, 70.0f, 49.5f, 0.0f, 1, 0, 1, 33, 0, 0.5f, 0.5f, 1800.0f },
	/* v305：灵感菇改成「手动供能」引擎 —— 价格 200、CD 60s（不随时间走）、
	 * 每 10 秒产一枚灵感。produceInterval 从 0 改成 10 才能进产阳光链，
	 * 产物分派见 battle_plants.c::plant_update_sun 的 PlantLampShroom 分支。 */
	{ "PlantLampShroom", "灵感菇", 0, 60.0f, 300.0f, 0.0f, 0, 0, 20.0f, 10.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantLightBean", "荧光豆", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00001010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantLilyLeaf", "荷叶伞", 125, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 2, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantLilyPadMagic", "魔法睡莲", 25, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000020, 0x00000000, 0, 1, 0x00000008, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4100, 9, 41, 5, 0.0f, 0.0f, 0.0f },
	{ "PlantLilyPot", "花盆睡莲", 25, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000030, 0x00000000, 0, 0, 0x0000040E, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 514, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantLuckyBlover", "幸运四叶草", 50, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000064, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMagicBean", "魔术咖啡豆", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00001010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMagicRoot", "魔法树根", 25, 15.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0008090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 25, 25, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMagnetBomb", "磁力樱桃炸弹", 200, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0010000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMagnetPumpkin", "磁力南瓜壳", 300, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000002, 0x00000000, 1, 0, 0x00000080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMagnetShroomDM", "毁灭磁力菇", 250, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0030000, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 2.5f, 2.5f, 1800.0f },
	{ "PlantMagnetnutBowling", "MagnetnutBowling", 150, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMagnetshroomS", "杨桃磁力菇", 100, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMarigoldG", "财神金盏花", 888, 30.0f, 1000.0f, 6.0f, 8, 10, 100.0f, 0.0f, 0, 0, 0, 0, 0, 0x0100204, 0x00000000, 0, 1, 0x00000000, 0, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMedicPlantern", "治愈路灯花", 75, 30.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 64, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMedicPot", "治愈花盆", 50, 7.5f, 600.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantMelonnutBowling", "MelonnutBowling", 150, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMiniPinata", "迷你软糖", 100, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x1C00000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 73.0f, 33.0f, 0.0f, 0, 0, 25, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMininut", "Mininut", 0, 7.5f, 500.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantMoneyNut", "坚果存钱罐", 65, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantNutSeed", "瓜子", 25, 7.5f, 600.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPanGoldBean", "淘金豆", 75, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPeaShooterMagic", "魔法豌豆射手", 150, 7.5f, 300.0f, 1.5f, 1, 19, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPeaVase", "罐子豌豆射手", 150, 15.0f, 2000.0f, 1.5f, 1, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000F4, 0x00000000, 0, 1, 0x0000046E, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPeashooterZ", "僵尸豌豆射手", 150, 7.5f, 300.0f, 1.5f, 1, 36, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPiratePeater", "海盗三线射手", 225, 7.5f, 300.0f, 1.5f, 1, 70, 40.0f, 0.0f, 0, 0, 0, 0, 0, 0x0380004, 0x00000000, 0, 1, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPlanternTanglekelp", "缠绕灯草", 175, 30.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C000F0, 0x00000000, 0, 0, 0x0000006C, 0, 0x00000000, 0, 1.5f, 73.0f, 73.0f, 6.6667f, 0, 64, 33, 43, 0, 0.0f, 0.0f, 0.0f }, /* v324（用户 2026-11-22）：攻击伤害削到 1/3。本条只动 meleeDamage（0 = 默认 20 -> 6.6667，int 结算为 6）；另一条 3x3 真伤光环在 battle_plant_lantern.c::TLKELP_AURA_DMG 同步改成 6.6667，两条合计仍是原来的 1/3。 */
	{ "PlantPlanternTime", "时光路灯花", 200, 80.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 64, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPorTallnut", "传送门高坚果", 150, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C00000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 0.0f, 0.0f, 0.0f, 1, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPotQX", "全息投影花盆", 50, 7.5f, /* v303 与普通花盆同价同 CD */ 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantPotSale", "促销花盆", 75, 10.0f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 0, 0, 0, 0, 0x0000018, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantPotVampire", "吸血花盆", 100, 30.0f, 600.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4098, 9, 9, 6, 0.0f, 0.0f, 0.0f },
	{ "PlantPotatoCobCannon", "土豆加农炮", 200, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPotatoMineQX", "全息土豆雷", 150, 30.0f, /* v303 75 -> 150 */ 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C38010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 1.5f, 70.0f, 49.5f, 0.0f, 1, 0, 25, 25, 0, 0.5f, 0.5f, 1800.0f },
	{ "PlantPotatoMineR", "火爆地雷", 25, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C18090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 1.5f, 70.0f, 49.5f, 0.0f, 1, 128, 25, 25, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPotatoSquash", "土豆窝瓜雷", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C10000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 368.0f, 320.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPotatoStar", "土杨桃", 175, 7.5f, 300.0f, 1.5f, 1, 51, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0180004, 0x00000000, 0, 1, 0x00000000, 5, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 41, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPresentBox", "抽奖盒子", 200, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPresentBoxGreen", "自费盒子", 0, 10.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 128, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	/* v306（维护者 2026-11-15）平衡裁定：原作 cost=75。
	 * 它在 td_plant_smash.h 里 smashHurt/spikeHurt=1000，砸击 / 碾压要 4 下才倒，
	 * 而同为 4000 血的坚果墙（50 阳光）是一锤一碾即死 —— 只差 25 阳光却是质变。
	 * 提到 115；原始钢刺果保持 225，升级底座组合总价 115+225=340。
	 * 这是人为偏离 pck 原值，重跑生成器时请保留。 */
	{ "PlantPrimalNut", "原始坚果", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 17, 1, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPuffShroomElf", "精灵小喷菇", 0, 7.5f, 300.0f, 1.5f, 1, 23, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpLantern", "南瓜灯", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 64, 9, 11, 0, 0.0f, 0.0f, 0.0f }, /* v302 维护者：简化成「4000 血的照明灯」—— 只保留普通路灯花的驱雾，价格 75（一个坚果 + 一个路灯花）；原作那套 8 格 500 点护盾 + 50 秒刷新不接 */
	{ "PlantPumpSled", "巨型南瓜雪橇", 300, 50.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000100, 0x00000000, 0, 0, 0x00000880, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 7, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinBig", "巨型南瓜壳", 250, 50.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000100, 0x00000000, 0, 0, 0x00000080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinNut", "坚果南瓜壳", 200, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinPea", "豆荚壳", 200, 15.0f, 2000.0f, 2.0f, 1, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0080006, 0x00000000, 1, 1, 0x00000080, 2, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinPult", "南瓜投手", 200, 30.0f, 4000.0f, 3.0f, 1, 49, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000404, 0x00000000, 0, 2, 0x00000080, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantPumpkinRobot", "机械防爆南瓜", 125, 30.0f, 2000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0030000, 0x00000000, 0, 0, 0x00000080, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.5f, 0.5f, 1800.0f },
	{ "PlantPumpkinWizard", "巫师南瓜", 500, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4097, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* 2026-11-07 按杂交版原版补齐环形弹幕。依据 TowerDefensePlantQueenSunFlower.cs：
	 * fireNum=6 / fireInterval=3.0 均为 C# 类默认值（:82/:85），场景 .res 的
	 * sub 只覆盖 produceInterval/sunNum/projectileName/skinName，没有覆盖
	 * fireNum——旧表里的 1 是生成器 derive 的连带错误。弹种 38=FirePea、
	 * 伤害 40（Resource_cg625.baseDamage）、trajectory=3（TRACK，
	 * fireMethodFlags=32）。环形 6 发的实际发射由
	 * battle/battle_plants.c 的 queen_ring_update 专用接管（女王 .res
	 * flags 没有 TD_AF_SHOOT 位，走不了通用发射分支）。
	 * 2026-11-11 用户平衡性调整（本行同步修改）：价格 500->400、
	 * 生命 1000->400、环形弹伤害 40->15（6 发不变）、灼烧 30->10 DPS；
	 * 产阳光改为首产 20s / 50 点（25+25）、之后 50s / 115 点（50+50+15），
	 * 节奏由 battle_plants.c::queen_update_sun 接管，本行 produceInterval /
	 * sunNum 即「后续周期 / 单轮产量」。原版为 25.0f / 150。 */
	{ "PlantQueenSunFlower", "向日葵女王", 300, 30.0f, 400.0f, 3.0f, 6, 38, 15.0f, 50.0f, 115, 0, 0, 0, 0, 0x0D00208, 0x00000000, 0, 3, 0x00000000, 0, 0x00000000, 1, 3.0f, 73.0f, 73.0f, 0.0f, 0, 0, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantRichwood", "宝藏树桩", 75, 15.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantRobot", "植物组合机甲", 1500, 100.0f, 8000.0f, 0.0f, 0, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x01A05F0, 0x00000000, 0, 2, 0x0000046E, 2, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 1000.0f },
	{ "PlantSWC", "鼠尾草", 50, 15.0f, 300.0f, 1.5f, 1, 3, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00002F4, 0x00000000, 0, 3, 0x0000006C, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantScaredyShroomElf", "精灵胆小菇", 25, 7.5f, 300.0f, 0.0f, 0, 23, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* v307：projectile 52（MagicBubble）-> 66（MagicBubbleShot）、伤害 20 -> 40。
	 * 原作的魔法海蘑菇射的从来不是通用 MagicBubble：
	 *   SeaShroomMagic 的 ComponentSet 里 fireProjectileList 明确写
	 *   projectileName = MagicBubbleShot，而 MagicBubbleShot.tres 的
	 *   baseDamage = 40。52 号 MagicBubble 是土杨桃（PlantPotatoStar）在用的
	 *   另一枚，两者只是长得像，不能共用。
	 * v347（维护者 2026-11-26）：fireInterval 3.0 -> 1.5（原作 FireComponent
	 *   默认 fireIntervalBase = fireInterval = 1.5，图鉴也写「(魔法)/1.5s」），
	 *   普通泡伤害 40 -> 25 做平衡；封印泡 80 -> 50 见 battle_plants.c 的
	 *   SEA_MAGIC_SEAL_DMG，触发方式同时改为「每次开火 15% 概率替换」。 */
	{ "PlantSeaShroomMagic", "魔法海蘑菇", 50, 15.0f, 300.0f, 1.5f, 1, 66, 25.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000020, 0x00000000, 0, 1, 0x00000008, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSealeaf", "海叶伞", 50, 15.0f, 300.0f, 1.5f, 1, 4, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000024, 0x00000000, 0, 1, 0x00000008, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	/* v317（维护者 2026-12-03）：流星从「种下即降流星雨的一次性植物」改成
	 * **持续五行射手** —— 每 2.5s 向全场 5 行各射一颗 Star（杨桃同款弹种）。
	 * 复用三线射手那套多路机制：shotCount=5 + checkAllLine=1 + offsetLineMask=0
	 * 会让 lane_offsets() 走 FILL 补足成 {-2,-1,0,+1,+2}，正好一行一颗；
	 * 名字**不进** k_starfruit_five_names，所以走通用逐行齐射（水平直飞），
	 * 不是杨桃那套角度弹。CD 从 80s（一次性）收到 20s，价格保持 125。 */
	{ "PlantShootingStars", "流星", 125, 20.0f, 300.0f, 2.5f, 1, 28, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0180004, 0x00000000, 0, 1, 0x00000000, 5, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 35, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSnowManPea", "雪球射手", 300, 30.0f, 1000.0f, 0.5f, 1, 2, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 1, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSpikeChomper", "大王钢齿花", 300, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2420000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 100.0f, 100.0f, 0.0f, 1, 16, 9, 1, 0, 0.0f, 0.0f, 500.0f },
	{ "PlantSplitPeaCat", "裂荚香蒲", 245, 30.0f, 300.0f, 1.5f, 1, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x01802F4, 0x00000000, 0, 3, 0x0000006C, 3, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 256, 9, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSquashCandy", "窝瓜跳跳糖", 125, 50.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C10000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 1.5f, 224.0f, 34.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSquashVase", "罐子窝瓜", 100, 30.0f, 2000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C100F0, 0x00000000, 0, 0, 0x0000046E, 0, 0x00000000, 0, 1.5f, 224.0f, 34.0f, 0.0f, 0, 0, 9, 41, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantStarCaltrop", "地刺杨桃", 175, 7.5f, 300.0f, 1.5f, 1, 29, 10.0f, 0.0f, 0, 0, 0, 0, 0, 0x2D80014, 0x00000000, 0, 1, 0x00000406, 5, 0x00000000, 1, 1.5f, 73.0f, 33.0f, 0.0f, 0, 16, 8, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantStarPeater", "杨桃三线射手", 225, 7.5f, 300.0f, 1.5f, 1, 6, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0380004, 0x00000000, 0, 1, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f }, /* v314 50->30；v344 30 -> 20（削 1/3）；v341 弹道 2->1 */
	{ "PlantStarRobot", "机械杨桃", 150, 7.5f, 300.0f, 3.0f, 1, 30, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x01B0004, 0x00000000, 0, 1, 0x00000000, 5, 0x00000000, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.5f, 0.5f, 1800.0f },
	{ "PlantSunFlagbean", "旗帜阳光豆", 0, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunFlowerMagic", "魔法向日葵", 50, 7.5f, 300.0f, 25.0f, 25, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4096, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunFlowerQX", "全息向日葵", 100, 10.0f, /* v303 50 -> 100 */ 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 0, 0, 0, 0, 0x0000018, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunFlowerZ", "僵尸向日葵", 100, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 25, 0, 0, 0, 0, 0x0000008, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunGodBean", "太阳神咖啡豆", 300, 150.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunShroomCharge", "充能阳光菇", 25, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 15, 0, 0, 0, 0, 0x000000A, 0x00000000, 1, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantSunTransfer", "阳光中转站", 0, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTallnutArmed", "装甲高坚果", 300, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 17, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTallnutSurf", "洋流高坚果", 175, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000020, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 4097, 41, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTallnutUmbrella", "叶子高坚果", 100, 30.0f, 8000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTanglekelpH", "魅惑海草", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C00020, 0x00000000, 0, 0, 0x00000008, 0, 0x00000000, 0, 1.5f, 84.0f, 36.0f, 0.0f, 0, 0, 1, 33, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantThreeCornpult", "三线玉米投手", 185, 7.5f, 300.0f, 3.0f, 1, 40, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0380404, 0x00000000, 0, 2, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 43, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantThreeHybirdPeater", "杂交三线射手", 225, 7.5f, 300.0f, 1.5f, 1, 2, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0380004, 0x00000000, 0, 1, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f }, /* v305 350 -> 400；v348 400 -> 350；v363 350 -> 225 用户要求 */
	{ "PlantThreePeaterU", "浴火三线射手", 600, 30.0f, 1000.0f, 2.0f, 1, 14, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0380004, 0x00000000, 0, 1, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantThreePeaterZ", "僵尸三线射手", 350, 7.5f, 300.0f, 1.5f, 1, 36, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0380004, 0x00000000, 0, 1, 0x00000000, 3, 0x00000005, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTorchwoodStar", "杨桃树桩", 225, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantTorchwoodZ", "僵尸火炬树桩", 175, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantUpgradebean", "升值豆", 25, 15.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantVIPNutBowling", "VIPNutBowling", 100, 50.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutABC_A", "WallnutABC_A", 100, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 17, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutABC_B", "WallnutABC_B", 50, 30.0f, 2000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x2000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 17, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutABC_C", "WallnutABC_C", 25, 30.0f, 1000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 0, 0x00000000, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	/* v320（用户 2026-12-12）：坑洞坚果 25 -> 0（免费位）。 */
	{ "PlantWallnutHole", "坑洞坚果", 0, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000264, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutHoleBowling", "WallnutHoleBowling", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000664, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutQX", "全息激光坚果", 200, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0C00010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 2.0f, 160.0f, 160.0f, 20.0f, 1, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f }, /* v306 身前两格(160) / 伤害 40 -> 20 */
	{ "PlantWallnutSale", "促销坚果", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutShooter", "WallnutShooter", 300, 30.0f, 4000.0f, 0.0f, 0, 1, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000000, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutSquashBowling", "WallnutSquashBowling", 50, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00100D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 9, 9, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWallnutZBowling", "WallnutZBowling", 200, 30.0f, 4000.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x00000D0, 0x00000000, 0, 0, 0x00000466, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 1, 0, 0.0f, 0.0f, 0.0f },
	{ "PlantWildMine", "狂野土豆雷", 125, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0038090, 0x00000000, 0, 0, 0x00000044, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 25, 25, 0, 0.5f, 0.5f, 1800.0f },
/* ==== gen_all_plants 全量增量结束 ==== */

/* ==== v246（用户 2026-11-12）：小喷菇丛 ===============================
 * 表尾追加，绝不插在中间 —— p->type 是本数组 1-based 下标，中间插一行
 * 会让后面所有植物的 type 整体 +1，存档 / app.picked / 卡槽里存的下标
 * 全部错位。追加只让新植物拿到最后一个下标，已有植物逐像素不变。
 *
 * 数值照抄 PlantPuffShroom 母本（7.5s 卡 CD / 300 血 / 1.5s 射击间隔 /
 * 弹种 4=Puff / 20 伤害），只改三处：
 *   cost     0  -> 15     用户指定
 *   fireNum  1  -> 3      一轮连发三颗小喷菇子弹（burst_left 初值）
 *   ax..ah   全 0        没有自己的图集立绘；卡面/本体都由渲染层
 *                        puff_cluster.h 别名复用 PlantPuffShroom 叠出来
 * 攻击距离 1.5 格不在这张表里，走 plant_behavior.c::pb_shot_range() 的
 * fireLength 手写表；60 秒退化走 battle_plants.c::plant_update_puff_cluster()。
 * 详情见 native/src/gameplay/puff_cluster.h 头注释。 */
	{ "PlantPuffShroomCluster", "小喷菇丛", 25, 7.5f, 300.0f, 1.5f, 3, 4, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
/* ==== v246 小喷菇丛结束 ====
 * 尾逗号必须保留：tools/plant_table.py::_split_row() 靠行尾的逗号加右花括号
 * 判断行结束，少这个逗号会让植物表解析脚本读错最后一列。
 * 本注释刻意不写花括号字符，避免破坏 check_v235 的花括号平衡断言。 */
/* ==== v267（用户 2026-11-13）：盛水陶盆 ==============================
 * 一株**可以种下去的底座**：占花盆槽（gridOverride=6），代价 50 阳光，
 * 可以种在屋顶瓦片和陆地上（gridMask 0x406 = 裸土|草地|屋顶），水面不行。
 * 作用是给这一格提供「水」：水生植物（海蘑菇 / 缠绕水草 / 睡莲 …）因此能
 * 种在原本没有水的陆地与屋顶上。
 *
 * 数值照抄 PlantPot（7.5s 卡 CD / 300 血 / 无攻击 / 不产阳光），只改两处：
 *   cost   25 -> 50     用户指定
 *   cnName 花盆 -> 盛水陶盆
 * 其余逐字段与花盆相同：flags=0x10(LAND)、physiqueType=2、mask=9、
 * collision=9、gridOverride=6。
 *
 * ax..ah 全 0：它在 pck 里既没有立绘也没有烘焙 Idle 页。战场本体由
 * plant_sprite.c 的 PlantWaterPot 分支直接画 zen_v2/pot_water.png（13 帧
 * 水面微波，和禅境花园水盆共用一份素材），卡面由 plant_card.c 的同名分支
 * 画首帧；「呼吸」是渲染层给的纵向弹性形变，不依赖动画资源。
 *
 * 「水盆让本格变成水」的判定不在 flags 里（TD_AF_WATER 在本工程没有消费方，
 * 写进去只会误导后来者），而是 plant_behavior.c::pb_can_place() 读
 * PBCellState.pot_water（battle_actions.c 按本格花盆槽的 saveName 填）。 */
	{ "PlantWaterPot", "盛水陶盆", 50, 7.5f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000010, 0x00000000, 0, 0, 0x00000406, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 2, 9, 9, 6, 0.0f, 0.0f, 0.0f },
/* ==== v316（用户 2026-12-03）：辣椒小喷菇 ============================
 * 表尾追加（理由同上面的小喷菇丛 / 盛水陶盆 —— p->type 是 1-based 下标，
 * 插在中间会让后面所有植物的 type 整体 +1，存档与卡槽全部错位）。
 *
 * 数值照抄 PlantPuffShroom 母本，只改两处（用户指定）：
 *   cost           0    -> 25      「价格是 25」
 *   packetCooldown 7.5  -> 12.5    「cd 比小喷菇长 5 秒」
 * 其余逐字段与母本相同：300 血 / fireInterval 1.5 / fireNum 1 /
 * 弹种 4=Puff / 20 伤害 / trajectory 1（直线）/ shotCount 1 /
 * flags 0x4(TD_AF_SHOOT) / mask 9 / collision 9 / gridOverride 0。
 * 射程 3.0 格与母本一致，写在 plant_behavior.c::pb_shot_range() 的手写表里。
 *
 * ax..ah 全 0：pck 里没有它的 Custom0 立绘。战场本体走
 * animation/plant_idle_catalog.h 的 `Idle.png@hue50` —— 同一个源 PNG
 * 挂上色相后缀就是另一页独立纹理，解码完原地点做 HSV 色相 +240°
 * （小喷菇绿相 ≈120° → 红相 0°），见 rendering/sprite_hue.h 与
 * png_sprite_cache.c::key_variant()。卡面用同一页，见
 * rendering/render.c::draw_jala_puff_card()。
 *
 * 两条玩法特性都不在本表（数据表没有对应字段）：
 *   · 「温暖周围九格（3x3）」= battle/battle_night_rules.h 的
 *     battle_night_heat_plant() 白名单，消费方是
 *     battle_plants.c::battle_night_plant_is_heat_source()；
 *   · 「5% 概率打出 50 点辣椒伤害」= battle_plants.c 的
 *     projectile_spawn_apply_shooter_overrides() 抽签（命中落点火，
 *     结算在 battle.c::projectile_impact()）。
 *
 * 寒气免疫同样要显式登记：battle/highland_cold_rules.h 的冻结白名单。 */
	{ "PlantJalaPuffShroom", "辣椒小喷菇", 10, 12.5f, 300.0f, 1.5f, 1, 4, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000004, 0x00000000, 0, 1, 0x00000000, 1, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 9, 9, 0, 0.0f, 0.0f, 0.0f },
/* ==== v380（用户）：成长咖啡豆 =====================================
 * 完整复制升值豆（PlantUpgradebean）的跨格机制：漂浮植物（FLOAT + AIR 槽）、
 * 25 阳光、300 血、30 秒 CD。效果改为「唤醒同格 + 让成长表里的植物立即成长」：
 * 一次性豆子（种下停顿 1s 后崩解消失，同咖啡豆），消失时触发
 * plant_behavior.h 的 PB_DEATH_GROW_CELL（见 plant_behavior.c DEATH_EVENTS[]），
 * 由 battle_plants.c 的 grow_cell_effect() 结算。
 * 美术全部别名到 plants_anim/Upgradebean/*（四张目录各加一行本名）。 */
	{ "PlantGrowCoffeebean", "成长咖啡豆", 25, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 0.0f, 0, 0, 0, 0, 0, 0x0000001, 0x00000000, 0, 0, 0x00000010, 0, 0x00000000, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 2, 11, 0, 0.0f, 0.0f, 0.0f },
/* ==== v316 辣椒小喷菇结束 ====
 * 尾逗号必须保留（同上面的小喷菇丛）：tools/plant_table.py::_split_row()
 * 靠「行尾逗号 + 右花括号」判断一行结束。本注释同样刻意不写花括号字符，
 * 避免破坏 check_v235 的花括号平衡断言。 */
};

#define TD_PLANT_COUNT ((int)(sizeof(TD_PLANTS)/sizeof(TD_PLANTS[0])))

#endif /* TD_PLANT_H */
