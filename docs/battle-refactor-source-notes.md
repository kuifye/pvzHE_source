# 迁移前场景注释存档

> **归档文档（按日期/主题冻结，不代表现状）**：现行状态看 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md) §0「现行快照」、
> [功能实现状态矩阵.md](功能实现状态矩阵.md)（逐功能）与 [现状数据-自动采集.md](现状数据-自动采集.md)（自动采集的数值）。
> 本文保留当时的判断与验收数字，仅用于追溯，不要据此判断当前完成度。

以下是从场景入口迁出的历史注释，保留逆向来源与旧版判断。部分数量、版本和近似规则已经过时；这是来源存档，不代表当前实现的正确性结论。对应实现现位于 battle_plants、battle_zombies、battle_actions、battle_damage 等模块。

```c
/* 玩法核心：PvZ 草坪循环（阳光经济 / 种植 / 射击 / 啃食 / 波次 / 割草机 / 胜负）
 *
 * 数值基准沿用 PvZ 原版量级（阳光 25/50 起手、豌豆 20 伤害/1.4s、僵尸啃食 100 dps 等），
 * 植物阵容用杂交版里有独立贴图的坚果系杂交植物，机制按杂交版"复合型植物"的思路（射手/灼烧/反伤/产阳光）。
 */

/* battle.c —— 战斗场景（草坪循环）
 *
 * 这一层只对外暴露 battle.h 的三个接口，内部结构在 battle_internal.h。
 * 关卡数据来自 orig/td_levels_data.h（Chapter1~10 全量），
 * 植物数值来自 orig/td_plant.h（原作 .res + C# 字段初始值）。
 */

/* ---------------- 植物定义 ----------------
 * 全部来自 orig/td_plant.h（原作 .res 覆盖值 + C# 字段初始值转写），
 * 这里不再有任何一个自造的植物。
 */

/* 僵尸会不会把这个植物当攻击目标？
 *
 * 原作 TargetSystem.cs:398：(攻击方 collisionFlags & 目标 maskFlags) != 0
 * 普通僵尸 collisionFlags=1，于是：
 *    豌豆/坚果 mask=9 -> 1&9=1   走过去啃
 *    地刺      mask=8 -> 1&8=0   直接穿过去（边走边被扎）
 *    阳光豆    mask=2 -> 1&2=0   从下面走过去
 *
 * 旧实现完全没接这个判定，把「本格第一个植物」无条件当目标，
 * 结果僵尸不但会停下来啃地刺，地刺还因为 pb_melee 不认它而毫无反击。
 * maskFlags==0 视为数据缺失，按「可啃」保守处理，
 * 免得某株植物的掩码没抓到就变成透明的、僵尸直接穿过去。 */

/* 该植物此刻是否「拒绝被啃」（原作 ProtectsFromBites）。
 *
 * 【为什么不能只看类型】
 *   土豆雷能不能被啃是**随时间变化**的：刚种下是一片嫩芽（能被啃），
 *   15 秒上膛之后才是「僵尸啃不动的地雷」。
 *   原作 PotatoComponent.ProtectsFromBites 就是 `rise && isCharge`，
 *   AttackComponent.IsBiteImmune() 在挑目标时直接把它跳过。
 *
 * 【跳过之后发生什么】
 *   target 变 NULL -> 僵尸继续往前走 -> 走进 ±40px 的接触框 ->
 *   土豆雷的爆炸分支当帧结算 -> 炸掉 1800 血。这正是用户要的效果。 */

/* 弹种 -> 是否带冰冻（按原作 projectileName 里的 Snow/Ice 判断） */

/* 弹种 -> 是否抛射（投手）。
 * 原作的权威判据是 fireMethodFlags（FireComponent.cs:3051-3055）：
 *     & 0x02 -> 抛射（FindCatapultTarget 找落点）
 *     & 0x20 -> 追踪（GetProjectileInitialTrackTarget 选目标）
 * 植物的 fireMethodFlags 已在元数据表里（TD_PLANT_META.trajectory），
 * 这里按弹种名兜底（老表没有 flags 时仍可用）。 */

/* ---------------- 僵尸定义 ----------------
 * v28：类型不再是写死的五种枚举，而是 orig/td_zombie.h 里
 * TD_ZOMBIE_DEFS[] 的下标（72 种，覆盖全部 Frontlawn* 关卡会刷出的名字）。
 * 血量/护甲/啃食 dps/速度/是否空中单位全部来自各僵尸自己的 .res 配置，
 * 详见该表头部的字段说明与来源标注。 */

/* 越界兜底也要落回普通僵尸，不能是 DEFS[0]——第 0 条是 ZombieAngel，
	 * 那是空中单位（会飞、600 血），兜底成它比兜底成普通僵尸更离谱。 */

/* 砸击型僵尸砸植物造成的单次伤害（原作 ResolveVehicleSmashDamage）：
 *   车类（冰车/投石车/雪橇…）碾压植物 = 10000 秒杀；
 *   袋鼠 smashPlantAttack=10000（唯一 physique=HUGE 的秒杀特例）；
 *   其余砸击型（巨人 1800 / 海豚骑士 150 / 女巫 300…）= smashAttack。
 * 返回 0 表示不是砸击型（走持续啃食）。 */

/* 砸击攻击间隔：原作 AttackComponent.attackIntervalBase = 1.5s */

/* ---- 舞王召唤伴舞（v50）----
 * 按类型名查 TD_DANCER_DEFS，找不到返回 NULL（普通僵尸不触发舞王机制）。
 * 舞王的「走满几轮 -> 指人 -> 召唤伴舞 -> 一起跳舞」循环全靠这一张表驱动，
 * 时序（walk_sec / point_sec / spawn_sec / dance_sec）已把动画 timeScale 算进去。 */

/* 伴舞出土动画时长（原作 RiseComponent.Rise 默认 duration=1.5） */

/* ---------------- 关卡 ---------------- */

/* [CHEAT] 上一帧的植物血量倍率，用于「面板里切了 x10 立刻对场上植物生效」 */

/* 本局选卡，重开时复用 */

/* 原作 TowerDefenseLevelSpawnConfig.zombie 是字符串 -> 本引擎的僵尸类型下标。
 *
 * 以前这里是 if/strstr 兜底：只认 Bucket/Screendoor/Cone/Gargantuar/Zamboni，
 * 其余一律变普通僵尸——气球关（1-6 起）里的 ZombieBalloon 也是这样被吞掉的，
 * 场上根本没有"飞在天上"的单位。现在改成精确查表，名字对不上只会落回
 * ZombieNormal，且不会再被 "Cone" 这类子串抢先命中（BalloonCone 是气球+路障）。 */

/* 按名字取定义下标（给「魅惑成巨人」这类运行期换类型用） */

/* 撑杆跳：向前看一格，返回最近的可啃植物，并回填它所在的列（v60）。
 *
 * 为什么不能直接用主循环算好的 target：那个 target 只在僵尸**已经贴上**
 * 植物（前沿距植物中心 < 26 世界单位）时才有值，而原作
 * TowerDefenseZombiePolevaulter.RunProcessing 用的是 AttackComponent 的
 * 检测区（覆盖前方一整格）来判断「该不该起跳」——所以撑杆跳僵尸在离植物
 * 还有大半格时就已经在助跑、还没贴脸就撑杆了。若拿 target 当触发条件，
 * 助跑只存在一两帧，观感上等于没有助跑。
 *
 * 返回列的用途：撞上高个植物时原作把位置钉在
 *   GlobalPositionX = blocker.X + 40（植物中心右侧半格），
 * 需要知道 blocker 在哪一列才能算出这个 x。 */

/* ---------------- 关卡可用行 ----------------
 * 原作在 EventInit 里用 LineUseSet [row, false] 关掉某些行：
 *   1-1 只留第 3 行、1-2 留 2/3/4 行、1-4 起五行全开。
 * 不可用的行：不铺草坪、不能种植、不出僵尸、不放小推车。
 */

/* 可种植行：与「车道」是两套独立机制（照抄原作）
 *   lineUse  (lineMask)  -> 该行有没有车道：决定出怪与小推车
 *   gridType (plantMask) -> 该行能不能种地面植物：
 *        Frontlawn 普通前院 -> 全行 GROUND+AIR
 *        FrontlawnEmpty 裸地 -> 默认 SOIL+AIR（裸土），只有被
 *        Row1Create/Row3CreateFromRow1/Row5CreateFromRow3 打开的行
 *        才会 SetMapGridType(GROUND+AIR)
 * 判定依据 TowerDefenseCellInstance.CanPacketPlant:989
 *   植物 plantGridType 与格子 gridType 必须有交集
 */

/* 发射一发弹药：直射走匀速，抛射走抛物线
 * 抛射公式照抄 BulletField.cs:8847-8858：
 *   G=2000, t_up=sqrt(2h/G), t_down=sqrt(2(h+dy)/G), T=t_up+t_down
 *   vx=(targetX-x)/T, vy0=-sqrt(2*G*h)
 */

/* 发射一发弹药。
 * 弹道参数由 plant_behavior 的 pb_shot() 统一给出，按 trajectory 分派：
 *   TD_TRAJ_LINE  直线匀速
 *   TD_TRAJ_LOB   抛物线（G=2000，照抄 BulletField.cs:8847-8858）
 *   TD_TRAJ_TRACK 追踪（朝目标归一化方向 + LerpAngle 转向，
 *                    照抄 BulletField.ProcessTrackData:2956）
 * 这样同类植物共享同一套实现，新增植物只改元数据表。 */

/* 发射一发子弹。
 *   dir = +1 向右（默认），-1 向左（裂荚类向后射）
 *
 * 原作 FireComponent 的 firePosMarkerPaths 有两组发射点：
 *   .../HeadRight/Marker2D -> 向右
 *   .../HeadLeft/Marker2D  -> 向左
 * 二者的偏移量基本对称，这里按 ±22 处理。 */

/* 发射一颗指定弹种/伤害的弹丸。
 *
 * 普通植物走 fire_bullet_dir()，弹种和伤害都来自植物行；
 * 汉堡射手要「每发现抽弹种」，所以把这两项提成参数（v24）。 */

/* 前向声明（抛小鬼用） */

/* v62：僵尸当前绘制高度（世界单位）。
 * 与绘制段同一套取值规则：有独立贴图用 world_h，否则按 physique 分档兜底。
 * 抽出来是因为「抛肢体碎片」要按同一高度算起点，否则头和身体不是一个尺度。 */

/* v62：把一块肢体当碎片抛出去。
 *
 * 素材来源：extract 阶段用「完整帧 - 缺部件帧」差分出纯部件像素
 * （<Folder>__head.png / <Folder>__arm.png），形状完全是原素材里被摘掉的那块，
 * 运行时只做抛物线位移 + 旋转 —— 没有手绘帧。
 *
 * 起点就是零件此刻在身体上的位置（ZSpr.part 盒按当前倍率换算成屏幕矩形），
 * 方向一律 +x（远离房子：僵尸朝左走，子弹从左边来）。
 * 头重、转得慢；胳膊轻、转得快。落地后各自滚动衰减再淡出。 */

/* v62：碎片物理。死亡态也要推进（尸体已经躺下，但头还在空中飞）。 */

/* Metadata and visual/world side effects stay at the scene boundary. */

/* Immutable table metadata: avoid a name scan on every damage callback. */

/* 子弹命中结算（统一入口，v24）
 *
 * 原作弹丸命中后按类型挂不同 buff：
 *   frozen（SnowXxx / IceXxx） -> 冰系减速 3 秒
 *   butter（黄油）        -> TowerDefenseCharacterBuffButter
 *        time = 8.0；Step() 里 character.timeScale *= 0.0，
 *        即**完全静止**（不走、不啃、动画停），而不是"走得慢"。
 *        Enter() 里还有一条：maskFlags&2（空中单位）直接 DeleteBuff，
 *        所以气球这类空中僵尸对黄油免疫。
 *        重复命中会刷新计时（原作靠 freezeOrder 让最后一次覆盖前面的）。 */

/* ---------------- checkRay 射线索敌（v39）----------------
 *
 * 【为什么要有它】
 *   原作 FireComponent 的核心索敌不是「前方本行有没有僵尸」的粗判定，
 *   而是 **checkRay 射线索敌**：从植物发射点向目标方向打一条射线，
 *   对射线上每一只符合掩码的僵尸做「线段 vs 碰撞矩形」求交，
 *   取 enterT 最小（即沿射线最近）的那只作为锁定目标。
 *   见 FireComponent.cs 的 RayAttackGridSelector + CheckRayHit，
 *   以及 AabbShapeUtil.SegmentIntersectsRect（Slab 方法）。
 *   旧引擎用「z->x > self_x - 10」的行扫描近似，射线拐角、
 *   斜向弹道、越行命中的语义全部丢失。
 *
 * 【算法】Slab 方法（线段 vs AABB，两轴分别裁剪）
 *   对每轴：把线段投影到 [tMin,tMax] = [0,1]，与矩形区间求交，
 *   交到空区间则无交点；两轴都交到，则 enterT = 两轴 tMin 的最大值。
 *   这等价于 AabbShapeUtil.SegmentIntersectsRect 的实现
 *   （ClipSegmentAxis 对 X/Y 各调一次，enterT = tMin）。
 *
 * 【僵尸碰撞矩形】以 (z->x, cell_bottom(row)) 为底边中点，
 *   宽一格 S(CELL_W)、高按体型（普通 118 / 巨人 172 / 车 132 / 小鬼 92），
 *   空中单位整体抬高 S(54)。与绘制层 draw_zombie 完全一致。
 */

/* 目前只有前院（Frontlawn*）系列做了背景与网格；其余章节待移植 */

/* 下一次要刷的波次 */

/* 距上一波的时间 */

/* 选卡结果 -> 种子卡；seeds 为空则给全部植物 */

/* 原作：GetMapCellPlantPos((0,line)) + (mowerSpawnOffsetX, 0)
		 *     = 260 + (-1)*80 + 40 + 10 = 230（世界坐标） */

/* 返回新僵尸在 zombies[] 里的下标（-1 = 池满）。 */

/* 按 explodeMethod 结算一次范围伤害（**不含**触发判定）。
 *
 * 抽成函数的原因：这套五种形态不只「种下即炸」用得上，
 * 亡语爆炸（火爆坚果/高冰果/雷果子）也必须走同一套逻辑——
 * 火爆坚果的亡语是 LINE（烧整行 1800），不是矩形。
 * 以前亡语分支硬编码成矩形，导致火爆坚果只有一格伤害。 */

/* 备用物资死亡掉落的种子池。
 * 原作 Explode()：AudioPlay("Diamond") 后
 *   SpawnPacket(GetPacketConfigCostLowerWithTypeList(100, [WHITE, ORIGINAL])
 *               .PickRandom(), pos, aliveTime=15.0, isFall=false)
 * **没有任何伤害**。关键是：原作从「游戏内全部花费 <=100 的植物」里随机抽，
 * 与本局卡组无关（你卡组里没有的便宜植物照样可能掉）。
 *
 * 旧实现从「本局卡组」里抽 cost<=100 的植物，几个真实问题：
 *   1) 卡组里没有便宜植物时直接退化成抽任意卡组卡（原作仍会掉便宜植物）；
 *   2) 容易抽到你已经有的卡（重复、纯浪费）；
 *   3) 可能抽到 备用物资自己，掉一张 备用物资 -> 种掉再掉 -> 连锁；
 *   4) 第 1 点极端情况下（卡组为空）根本不掉卡。
 * 这里改成固定目录池：全部 0<cost<=100 的植物，排除自身，懒初始化一次。 */

/* 樱桃 buff 自爆（v32）：BuffCherry 计时归零时在僵尸原地炸开。
 * 原作 TowerDefenseCharacterBuffCherry（time=3.0，重复命中 time=max）：
 *   TowerDefenseExplode.CreateExplode(pos, (1.5,1.5), [ExplodeHurt 100],
 *       exclude=空, camp=对方阵营)
 * exclude 为空 -> 自爆的僵尸**自己也在范围里**（本来就该死），
 * ExplodeHurt 只作用地面（collisionFlags 默认 9），气球不吃。 */

/* ---------------- 更新 ---------------- */

/* ---- 组件：A. 三叶草 BloverComponent：一次性吹飞/击退 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */

/* Projectile phase stays after mowers and before pickups. */

/* ---------------- 交互 ---------------- */

/* ---------------- 绘制 ---------------- */

/* ============================================================================
 * 输入层：手柄 + 触摸屏
 *
 * 触摸由 input.c 统一给出屏幕坐标（960x544），这里负责三件事：
 *   1) 顶部卡片区点选种子卡
 *   2) 点阳光收集
 *   3) 点草坪格子种植
 * ==========================================================================*/

/* 屏幕点 -> 格子（世界坐标反算） */

/* 点阳光：半径按世界 50 单位换算到屏幕 */

/* 点种子卡 */
```

## 已提交基线中的其他历史注释

```c
/* 僵尸死亡动画时长上限（秒）。
 * 原作死亡动画从 0.8s（Death 短版）到 11.4s（Superlongdeath 137 帧）都有，
 * 太长会让战场堆满尸体、拖慢节奏，所以超过上限时**加速播放**而不是截断——
 * 完整放完整个倒地动作，只是在上限时间内放完。 */

/* v62：胳膊断掉判定（原作 DamagePoint "Arm"，damagePersontage 默认 0.5）。
 * 判据用**本体血**（hp - armor_hp）：打铁桶的那一段不该把胳膊打断。
 * 只触发一次（arm_off 幂等），之后绘制切到 NOARM 条。 */

/* 进入死亡态（v49）：播死亡动画，播完才从场景移除。
 * 原作僵尸血量归零后播 Death/Death1… 动画（不是立刻消失），
 * 移植版此前是 z->used=0 直接消失，这里补上死亡窗口。
 * 没有死亡动画的僵尸（无独立贴图 / 无 Death clip）用 0.25s 快速消失，
 * 不会回退去播走路动画（见 zs_pick 的 ZS_DEATH 特判）。 */

/* 雾气穿盾直伤（v32）：大喷菇 damageFlags=2 对「手持盾」僵尸的效果。
 * 池模型 hp = 本体 + 护甲（armor_hp 是护甲子计数）；
 * 穿盾 = 只扣本体那一段，护甲剩余原样保留（铁门不被雾气消耗）。
 * 死亡判据是「本体段耗尽」而不是 hp<=0——盾还挂着时 hp 仍大于 0，
 * 但本体已空就该死（原作 DealHurt 打的就是 body 血条）。 */
```
