# 僵尸结构整理：Boss 状态机独立模块（2026-11-21）

## 范围与动机

基线 `main@5d6b445`：`battle_zombies.c` 为 6249 行，包含僵王博士（Classic、Dave、Edgar II）、普通僵尸接触行为、碾压载具、各种特殊能力和死亡表现，模块边界混杂。此前 T14 已把 `zombie_update_one()` 缩到 65 行；继续拆这个总调度函数并没有实质价值。

本轮**只迁走完整的 Boss 区域**：所有 Boss-specific 的 Smash、Fireball、Pulse、Summon、Classic 投放/弹丸、Dave 飞弹和毁灭菇技能，以及 Classic/Edgar II 的状态机。新 `battle_zombie_boss.c` 与同名头文件由独立编译单元链接。

## 调度与行为契约

1. `battle_zombies.c` 原来调用 `zombie_try_boss(ctx,z,dt)` 的位置不变。小适配器构建 `BattleZombieBossContext` 后直接调用 `battle_zombie_boss_try()`；非 Boss 仍返回 0，Boss 独占帧仍返回 1。
2. 共享的 `zombie_smash_impact()`、`zombie_projectile_index()`、`plant_is_zombie_target()` **不复制逻辑**，由三个具名同步端口注入。这样 Boss 不会硬依赖 general zombie TU 的 `static` 内部实现。
3. `battle_zombie_boss.c` 保留旧代码原有计时常量和原版时序注释；不重排 switch、随机抽签、伤害/产生实体/播放音效事件顺序。
4. `battle_zombie_boss_is_boss()` 向传送资格等非 Boss 代码提供身份判断，禁止维护另一份 Boss 名字白名单。
5. **没有改变** `Game` / `Zombie` 内存布局、地图 `ROWS/COLS` 语义、关卡 RNG、实例生命周期和存档协议。

## 继续推进的僵尸端优先级

- 后续第一块：将碾压载具/地刺接触/冰道行为从 `battle_zombies.c` 拆到独立车辆模块。保持 `zombie_update_crush()` → `zombie_update_ice()` → `zombie_walk()` 的原阶段顺序。
- 再下一块：把 180 行出生初始化拆分为数据初始化与地图/模式附加效果，禁止重新抽取 RNG 或变更出生后行动标签。
- 状态 Buff、死亡和主动特殊技能拆分放在模块所有权清晰后继续进行。

## 验收

本轮是纯逻辑迁移，**不是 Boss 机制重写**。需要执行主机静态契约、VitaSDK 编译/链接，以及至少一轮 Classic、Dave、Edgar II 的技能事件序列冒烟检查。用户当前不要求 A/B 性能对照，不提供未经测量的性能提升数字。GitHub Actions 若仍未分配 runner，不能把工作流失败解释成源码测试失败。

## T24 车辆与冰道/碾压模块拆分

新增 `battle_zombie_vehicle.c/.h` 并登记 CMake，迁入冰车铺冰、雪橇小队散架、雪人冰道加速、车体格列包围盒及地刺/普通植物接触碾压。一般僵尸 TU 留两个短适配器，保持接触阶段调用点不动。免伤判定从原 `plant_bite_immune` 通过函数指针同步注入，避免复制政策。

**行为冻结**：按原流程先获取接触目标、处理地刺碾压，再更新冰道并行走；地刺 `spikeHurt` 上限、车辆触刺死亡、未上膛土豆雷可以碾掉、上膛和引爆动画植物豁免、压扁快照在销毁之前捕获，以及普通车辆连续行走均不改变。公共 `battle_zombie_body_cols/spans_col/in_grid_window` 保留函数名与 ABI，但定义迁到车辆 TU；原爆炸路径无需改动。

仍留待后续的车辆动画远程开火 `zombie_try_vehicle_fire`，它与 `ZombieFireDef`/发射器耦合较深，本轮不混入碾压重构。已加源码契约脚本；未声明 PSV 构建或真机验证完成，不做 A/B 性能测试。

## T25/T26 出生阶段收口与特殊能力迁出

**T25 出生**：`battle_zombies_spawn()` 保留池位分配、generation 与穿透弹命中掩码清理，具体初始化拆为 `zombie_spawn_base()`、`zombie_spawn_components()`、`zombie_spawn_bungee()`、`zombie_spawn_final()`。每一阶段的函数体按原代码连续区间原样截取，随机抽签、属性赋值和蹦极落点查找的先后不变；主函数从 182 行收口至约 20 行。四个函数**仍保留在 battle_zombies.c**，因为它们对本 TU 的表数据与自爆策略有静态依赖；这一轮优先改变职责边界，不通过复制数据表来强行拆新 TU。

**T26 主动特殊能力**：新建 `battle_zombie_special.c/.h`，把 `zombie_special_tick()` 和同一段的“电磁拖车检测前方正常植物”助手迁出。保留安眠术士醒来、魔化怪人变身、天鹅升空、胆小鬼换行、跳棋跳跃、鲨鱼吞食和女巫治疗等原分派顺序与返回语义。唯一私有依赖 `zombie_find_plant()` 由 `BattleZombieSpecialContext` 的同步回调转发，不重新发明植物索敌资格。

T25/T26 的辅助源码契约已纳入 CI，仍需 VitaSDK 构建和真机冒烟。没有做 A/B 跑分。

## T27 车载开火 / 公共弹丸构造拆分

新增 `battle_zombie_vehicle_fire.c/.h`：将载具目标查询、动画事件帧、弹药、投掷释放、Catapow 独立篮球落点和 Imppult 召唤小鬼逻辑从 `battle_zombies.c` 整段迁出。现有 `zombie_ally_row_target`、`plant_is_zombie_target` 通过显式上下文回调沿用，不复制目标筛选。旧调用顺序不变。

新增 `battle_zombie_fire_projectile.c/.h`：把原通用 `zombie_fire_bullet` 和弹种 ID 查询迁成公共弹丸构造器，普通植物僵尸、车载投掷及 Boss 查询使用同一实现。保留弹丸池顺序、阵营、车载弹属性、屋顶高度与抛射轨迹公式。新增 `zombie_imp_flight.h` 共享巨人/Imppult 原本同文件的飞行常量，避免新模块复制配置。

**行为冻结**：`vehicle_t` 事件帧跨越判断原样保留，弹药打光仍停火转碾压；友军投出的召唤物仍同阵营；随机抽取次序不动；未修改 `Game/Zombie/Bullet` 结构和存档协议。新增 CI 源码契约脚本；未完成 VitaSDK 构建及真机验证，不运行 A/B 性能跑分。

## T28 普通僵尸 FireComponent 独立模块

新增 `battle_zombie_fire.c/.h`，将原先混在 `battle_zombies.c` 两个相隔较远的区域中的普通射手目标选择、三线齐射、Fume 4.5 格范围伤害、Gloom 3×3 范围伤害以及 `zombie_try_fire()` 合并为单独编译单元。

职责分段为：`zombie_fire_prepare()` 负责冷却/持续连发激活和有无目标检查；`zombie_fire_emit()` 负责一次发射对应的原实体召唤或范围/弹丸结算；`battle_zombie_fire_tick()` 保持原入口的状态许可、子弹计时和阶段顺序。重点保留 `fire_cd` 在空场归零、`fire_burst_t` 连发间隔、Gloom 特殊 3×3 触发检查、魅惑喷射退化成普通弹丸与每次发射后更新 `fire_burst` 的规则。不调整射速、伤害、索敌标准。

友军索敌 `battle_zombie_fire_ally_row_target()` 是该模块唯一额外导出函数，并被 T27 的车载开火适配器复用；植物目标资格由 `BattleZombieFireContext.plant_target` 同步调用原 `plant_is_zombie_target()`，未复制一个新判断。创建 `Bullet` 仍走 T27 共享的 `battle_zombie_fire_projectile.c`，没有引入第二条发弹路径。

新增 `tools/host_probe/check_zombie_fire_module.py` 并登记 CI。完成源码级等价检查后仍需独立 VitaSDK 编译和真机检查，不做 A/B 性能跑分。

## T29 第一阶段：近战索敌模块

将 **T16 的敌方僵尸行索引及等距候选查询**、植物碰撞资格、同格壳优先、多格植物本体索敌、巨人前向一格索敌独立至 `battle_zombie_melee_target.c/.h`。主文件保留两个接口适配器；帧头重建索引、每只僵尸换行脏标记、帧末停用索引的时序不动。未修改护盾优先级、扩展格归属、地刺掩码或索敌距离规则。

该模块使用第二阶段将提供的 `battle_zombie_melee_smash_damage()` 统一砸击白名单，避免 target 与 attack 各自维护一套可砸击资格。两阶段共同纳入这一 PR 的构建输入。

## T29 近战结算：职责分离完成

新增 `battle_zombie_melee_attack.c/.h`：独立维护 `TD_ZBF_SMASH` 白名单、Eat 播放速率、咬合拍 Chomp、动画跨帧 Smash 伤害、整格植物砸击与敌对僵尸伤害、完整 `zombie_bite_plant()` 和 `zombie_bite_foe()`。主文件只保留适配器；植物接触反应、全息恶心、咬后魅惑和免伤资格由旧模块的同步端口传入，原顺序和所有伤害数值不变。巨人攻击仍保留土豆雷引爆哨兵、单次 smashHurt 封顶、护盾双扣抑制、刺反弹、压扁残影和友军不砸植物。

T29 索敌模块复用同一 `battle_zombie_melee_smash_damage()` 白名单；Boss 冲击环复用导出的 `battle_zombie_melee_smash_impact()`。未修改实体布局、游戏存档、事件时间轴。源码级迁移等价不代表 VitaSDK 构建通过。

## T30 接触判定拆分：交互与移动隔离

`zombie_contact_prepare()` 从混合式长函数改为四个连续阶段：
- `zombie_contact_acquire()`：同一帧的格列快照、空中落地、礼物、植物候选、浮潜与车体碰撞；
- `zombie_contact_obstacle_actions()`：撑杆、跳跳、海豚、舞王伴舞；
- `zombie_contact_attack_choice()`：敌对阵营目标与植物优先级、窝瓜/大嘴花/海草独占技能；
- `zombie_contact_vehicle_move()`：仅车辆的冰面规则、位移、击退与进屋检查。

新增 `battle_zombie_contact_special.c/.h`：全息目标跳过、三叶草大嘴花的吸附中断、园丁偷取、扶梯架梯、伴舞等待和速度继承。时钟 `zwalk_var_of` 通过小型同步回调传入，避免复制速度随机规则；所有反应仍在原调度位置执行。新 `ZombieContactState` 只在栈上暂存本帧 col/tcol/target/foe/speed，无额外每帧扫描、动态分配或存档布局变化。

**冻结时序**：先空中落地，后礼物→找植物→浮潜→碾压→全息→吸附锁定→园丁/扶梯→撑杆/跳跳/海豚→伴舞→友军索敌→窝瓜/吞食/缠绕海草→冰车铺冰/散架→车走路/击退/进屋。仍区分 `ZCONTACT_HOUSE` 与 `ZCONTACT_CONSUMED`，车类不走普通啃食，未改动巨人砸击和普通受伤结算。

同步更新 `check_zombie_priority_stages.py`、`check_zombie_vehicle_module.py` 的检查位置，并增加 `check_zombie_contact_phases.py`；静态约束不代表 VitaSDK 真机验收。

## T31（第一阶段）：三项 P1 机制修复

- 基因爆炸将目标僵尸变成普通僵尸时调用唯一的 `battle_zombie_transform_type()`，并继续使用 `zombie_reset_hp_for_level()` 和原基础步速口径；变身入口补全 `fire_burst`、发射弹药、`produce_id/t`、技能初始延迟、攻防动画和专属移动标记清理，不再让旧类型的射击/召唤/阳光行为残留。原有 `generation` 与场上槽位不变。
- 女巫的 1.25 倍移动强化使用 `hypno_buff` 的第 3 位作为每个实体持久化标记。每只实体一生最多乘速一次；治疗仍按接触发生。无需新增存档字段，避免池位复用 sidecar 与存档恢复导致重复强化。
- 魅惑 Gloom 在目前明确约定的「普通右向弹丸」降级实现中，准备/索敌阶段也改成右侧敌对僵尸检测；敌方 Gloom 仍使用原 3×3 植物范围检测。
- 新增 `tools/host_probe/check_zombie_p1_mechanics.py`；源码检查不替代生产编译与真实战斗测试。

## T32：高频敌对僵尸索敌复用同一候选索引

从 `battle_zombie_melee_target.c` 抽出 T16 行索引到 `battle_zombie_row_index.c/.h`。每次僵尸池更新开始时建表，位置换行后标记 dirty，场上新增僵尸使用 `zombie_sequence` 变更触发惰性重建。模块外/战斗池不活跃时回退到原先按池位 0..319 的完整扫描，不持久化额外字段，不使用堆内存。

三条高频候选查询统一使用该索引：普通近战敌对索敌、友军射手找右侧最近敌方僵尸、女巫同排寻找可强化友军。候选顺序与原池位升序一致，每项仍实时检查阵营、死亡/隐藏、行和距离。巨人逐格 Smash 命中循环可能在死亡回调中生成实体，暂保留直接全池扫描以避免“边迭代边重建行索引”的变化，后续若优化需做实体快照等价测试。

## T33：舞王状态机迁出

`battle_zombie_dancer.c/.h` 接管舞王/迈克尔/迪斯科 MoonWalk、Walk、Point、Dance 状态、技能切换和一次性出生事件时钟；舞伴四槽位 generation 标识与生成位置仍由原 `spawn_backup_slots()` 负责。通过同步回调复用原植物索敌、槽位空缺与生成，保持 Point 时停止进攻、Dance 遇植物可让出当帧等时序，不增加遍历或改变存档字段。

## T34：撑杆跳 Run / Jump 状态机

新增 `battle_zombie_pole.c/.h`；分别管理助跑起跳 `pole_run_tick()` 和 Jump 动画事件、撞高个植物、落地速度/位移的 `pole_jump_tick()`。主文件保留原 `pole_lookahead()` 当前格碰撞资格与薄调用适配器，防止引入第二套目标规则。仍由接触调度同一位置调用，跳跃期间独占帧、没起跳则落回普通移动。全程不修改存档布局。

## T35：蹦极状态机与拥有权分离

新增 `battle_zombie_bungee.c/.h`：独占 Drop/Wait/催眠 Hold/Grab/Rise，植物偷取顺序、保护伞拦截、沉睡与中途中断唤醒均在同一模块。主文件只保留出生时目标选择与 3 行委派，继续在原优先级中运行。未修改事件帧、计时、存档布局或出场 RNG。

## T32–T35 第二轮安全性与可执行验收（2026-11-21）

- **T32 行索引迭代游标：** battle_zombie_row_index_next() 原先无条件读取链表的 next[index]。当前遍历位置对应的僵尸若在惰性重建前换行/销毁，新的行链已不包含该位置，可能过早返回 -1。现在只有当前游标失效时才沿当前行按池位升序查找严格大于旧位置的下一个候选；正常稳定路径保持 O(1)。check_zombie_row_index_host.py 增加换行与移除游标的断言。仍需检查直接调用方在实体池变异期间的其它边界。
- **T35 重叠催眠：** 蹦极被魅惑中断时，原 bungi_wake_plants() 无条件清掉目标格所有 hypno_sleep 位。现在会按当前活跃、尚未完成抓取的其它催眠蹦极重新判断目标层归属，保留其沉睡效果；只在中断时按僵尸池检查，不在每帧状态机热路径增加全池扫描。没有新增存档字段。
- **可执行宿主测试入口：** 新 check_zombie_dancer_host.py、check_zombie_pole_host.py、check_zombie_bungee_host.py 读取各自真实生产 C 源并用最小宿主类型编译，覆盖舞王 Point 仅召一次/舞伴 generation 句柄、撑杆 Run→Jump 早退/高个植物 Bonk、蹦极五阶段/保护伞/催眠中断与重叠认领。它们已接入 PSV render-guard，但不是完整游戏的集成测试。
- **CI 限制：** 工作流 44885455969 对提交 70d1550 返回 failure，作业步骤列表为空，无法获取实际编译/运行日志。因此本节新增宿主脚本尚未由 Actions 证实通过；不能把工作流 failure 当作 C 源码编译失败，也不能宣称通过。仍需可用 runner、VitaSDK 编译/VPK 链接与真机战斗验证。
- **合并边界：** PR #15 继续 Draft；暂不与其它重构 PR 混合，也不修改 main。待 CI 可执行后优先执行新增三组宿主测试，并补真实战斗下基因变身、女巫重复接触、魅惑 Gloom 三组机制用例。

## T36–T37：Actions 额度耗尽后的模块收口

本阶段按用户要求继续重构，但**不依赖 GitHub Actions**；不调整 CI 配额、不要求完整 VitaSDK 编译，不把源码检查当作运行通过。PR 保留 Draft，不触碰 main。

### T36 周期技能系统（Ability）
- 原 battle_zombies.c 中约 262 行能力表、周期触发、目标伤害、生成/施加护盾、足球放置及技能时钟全部移至 battle_zombie_ability.c/.h。
- 原主文件保留 zombie_try_ability() 薄适配器，按相同顺序调用 battle_zombie_ability_tick()；两个初始化入口统一使用 battle_zombie_ability_first_delay()。
- 新上下文只传 world/effects，不持有或复制实体状态；保留原静态 rnd_state、农夫 seq、出生回调、阵营继承、技能计时和返回值（不修改随机序列与存档格式）。
- 同步修改 check_zombie_p1_mechanics.py 的旧源码函数名定位，及 native/CMakeLists.txt 源文件登记。

### T37 啃食后魅惑反应
- 原 zombie_try_hypno_reaction() 约 115 行实现整体迁至 battle_zombie_hypno_reaction.c/.h。原主文件保留在伤害后的同位置委派，以免“咬一口后再魅惑”的顺序变化。
- 阳光/冰炬/荧光三枚 hypno_buff 位移至公共模块头文件；僵尸死亡时的附魔效果和新魅惑处理共用定义，未改位分配或数据结构。
- 等级血量调整仍由原主文件 zombie_reset_hp_for_level() 控制，经过同步函数指针传入，不复制等级公式；红眼菇的既有直接改 type、zbh 的实现保持原样，未顺带更改变形规则。
- 两个模块的接口均使用 const 上下文指针；已对照迁移前源码逐段核对，除上下文类型、导出函数名、同步回调外，原逻辑主体无变化。

### 未验证事项和已识别风险
- 仅完成 GitHub 文件内容对照、导出/实现签名一致性核查、CMake 源登记和回调/优先级位置检查；**没有执行编译、链接、原生宿主测试或真机验证**。
- 现有红眼菇变身仍是直接改 type/zbh 并单独刷新 HP/速度，而基因变身与巫师南瓜走集中组件重绑；历史遗留状态清理不一致，属于另一个需要单独机制验收的风险，不在无测试条件下暗改。
- T36 周期技能内的静态随机/序号跨局生命周期没有更改；是否应该改为世界所属状态涉及确定性与存档兼容，后续独立评估。
- 下一轮建议先审计变身的统一组件重绑策略，再决定是否动自爆/基因炸弹执行链。当前保留 Draft。
