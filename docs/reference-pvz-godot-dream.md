# 参考项目对照：PVZ-Godot-Dream（2026-11-05 加入）

> **归档文档（按日期/主题冻结，不代表现状）**：现行状态看 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md) §0「现行快照」、
> [功能实现状态矩阵.md](功能实现状态矩阵.md)（逐功能）与 [现状数据-自动采集.md](现状数据-自动采集.md)（自动采集的数值）。
> 本文保留当时的判断与验收数字，仅用于追溯，不要据此判断当前完成度。

路径：`pvz原版、杂交版github代码参考/projects/PVZ-Godot-Dream参考/`

## 这是什么

Godot 4 做的**原版 PVZ 高保真复刻**开源工程（作者 hsk-dream），规模和形态：

| 项 | 数值 |
|---|---|
| GDScript | 470 个 `.gd` |
| 场景 / 资源 | 233 `.tscn` / 620 `.tres` |
| 体积 | 87 MB（其中 `animation/` 71 MB 是动画 tres） |
| 美术素材 | **已按版权删除**（只剩 5 张 pck 无关的图标） |

对我们最有价值的不是美术，而是**可读的完整行为实现**：杂交版 pck 里的 `.cs` 全是 1 字节 stub，
只能靠 `.tres`/二进制 strings 反推；这份工程是同样规则的自然语言可读版本，能用来校准语义。

自带四篇文档（`docs/`）：`开发相关.md`、`子弹说明文档.md`、`卡牌说明文档.md`、`僵王说明文档.md`。

**局限**：它是原版（1 代），不是杂交版。植物/僵尸的**数量与数值**不能照抄；能照抄的是
**机制模型**（种植判定、碰撞层面、攻击节拍、渲染层级、子弹运动学）。

## 直接能修正我们现有实现的几条

### 1. 种植判定模型（对应「第 5 章以后大量关卡种植错误」）

参考的做法（`scripts/resources/plant_condition/condition_000_plant_base.gd`）：

- **地形是位掩码**，一个植物可以同时接受多种地形：
  `1 无 / 2 草地 / 4 花盆 / 8 水 / 16 睡莲 / 32 屋顶裸地`，
  例如豌豆射手 `22 = 2 + 4 + 16`（草地、花盆、睡莲都能种）。
- **格子分位置槽**（`PlacePlantInCell`）：`Norm / Shell / Down / Float / Imitater`。
  种植要同时满足「地形位与格子地形相交」+「该位置槽为空」。
- 三类特例：`is_special_plants`（重写判定，如墓碑吞噬者/咖啡豆）、
  `is_purple_card`（紫卡需要有前置植物，如玉米炮需要两个相邻的玉米投手）、
  `Shell` 槽有玉米炮时不能再放南瓜头。

我们现在的实现是 `gridType` 自制枚举（`1 裸土 2 草地 3 水面 4 空中 10 硬地`）
+ 关卡 `plantMask`（只有 5 位）+ `MAP_CELLS[]` 逐格查表。这是三条并行规则，
杂交版关卡里的地形变体（花盆/睡莲/屋顶裸地/墓碑）根本表达不出来 —— 这是种植错误的**结构性根因**，
不是某一关的数据错。建议改成：地形位掩码（每格一个 int）+ 位置槽数组 `plants[row][col][slot]`。

### 2. 屋顶「检测层面 / 真实层面」分离（对应「屋顶僵尸碰撞/子弹被屋顶挡」）

参考（`scripts/main_game_item/back_ground/slope.gd` + `docs/开发相关.md`「斜面地图」）：

- 每个斜面有两套范围一致的区域：**检测层面**（水平线）与**真实层面**（沿斜面的线）。
- 僵尸本体（root）跟随斜面移动，**检测用碰撞盒移回该行的水平位置**；
  所以僵尸在斜面上视觉在斜面上，判定仍旧按行水平线走。
- 哪些用真实层面：**子弹检测目标**、**无行属性攻击组件的直线子弹（杨桃）**、**小推车检测僵尸**；
  其余一律用检测层面（植物受击、僵尸啃食、爆炸检测框）。
- 直线子弹打到斜面：按「移动方向 vs 斜面法向量」判断是否 `attack_once(null)`，
  不是简单的 y 低于屋顶就删——穿透/非穿透在这一步不区分，之后的特效与销毁仍按弹自身规则。

我们现在的做法是所有对象（植物/血条/僵尸/光标/弹丸）统一加 `roof_dy`，**等于把检测层面也斜了**，
这正是屋顶关判定偏移的来源。正确改法：`battle_map` 暴露两个函数
`battle_map_ground_dy_col(lv, col)`（视觉，本体用）与
`battle_map_detect_dy_row(lv, row)`（判定，恒为 0 或该行基准线），
渲染层与判定层分别取用。

### 3. 小推车是三类，不是两类

参考 `scripts/main_game_item/lawn_mover/`：`lawn_mower.gd` / `pool_cleaner.gd` / `roof_cleaner.gd`。
屋顶推车额外要在移动时按斜面修正 y（`update_move_dir_y_correct()` + `position.y += move_x / dir.x * dir.y`）。
我们目前只有 `S_MOWER` / `S_POOL_CLEANER`，屋顶行还在用陆地推车、且不跟随斜面。

### 4. 受击状态位（索敌过滤应该照这个建）

```
植物: IsNorm=1 IsFloat=2 IsDown=4(地刺) IsShort=8(低矮)
僵尸: IsNorm=1 IsJump=2 IsDownPool=4(水下) IsSky=8(空中) IsDownGround=16(地下) IsJumpInPool=32
```

我们前面为了修「忧郁菇不索敌空中/地下」「地刺只打地面」零散加了判断，应该统一成这组位掩码，
由 `battle_entities` 维护，索敌侧只做 `target->status & 允许位`。

### 5. 啃食伤害节拍

参考：普通僵尸的啃食每 **8 个物理帧**结算一次，伤害 = 攻击值 × `delta * 8`；
动画里的 `attack_once()` 只负责单次表现、音效、以及「啃到脑子」的结算。
我们目前是每帧按 dps 折算，表现与伤害没有解耦——数值上等价，但音效/动画卡点对不上。

### 6. 渲染层级公式

参考 `docs/开发相关.md`：同画布内按行 `lane * 50 + 固定值`：
植物格 10、ZombieRow 30、小推车 40、普通子弹 45；追踪弹/玉米炮 4000、Bombs 4001、Suns 4002。
CanvasLayer：背景 −10、卡槽 −1/10、默认 0、浓雾 5、掉落 6、临时种植 20、全屏特效 30、UI 50、图鉴 60。
我们 `battle_render_order.c` 的顺序可逐条对一遍。

### 7. 关卡参数 schema（含我们缺的几个开关）

`scripts/resources/level/level_data.gd` 的 `ResourceLevelData` 里有：
`game_round`（−1 无尽）、`is_fog`、`is_rain`、`is_day`（控制蘑菇睡不睡）、
`is_day_sun`（天降阳光，传送带关没有）、`is_lawn_mover`、`is_zombie_can_home`、`can_choosed_card`。
我们的 `TowerDefenseLevelConfig` 缺 `is_day`/`is_day_sun`/`is_lawn_mover`，目前靠关卡名猜。

### 8. 子弹三基类 + 加农炮独立

`Bullet000Base → Bullet000NormBase → {Linear, Parabola(贝塞尔), Track}`；
玉米炮直接继承 `Bullet000Base`，走 `init_cannon()` + Tween + 炸弹组件，不经过标准运动组件。
初始化一律 `instantiate() → init_bullet(dict) → add_child()`（入树前完成）。
追踪弹每帧更新方向，无目标时减速/跟鼠标/回原点——和我们已实现的「有目标与无目标两套判定」一致。

## 建议落地顺序

1. **种植条件改造**（地形位掩码 + 位置槽）——一次性修掉第 5 章以后一大片种植错误；
2. **屋顶双层面**（视觉/判定分离）+ 屋顶推车；
3. 受击状态位统一 + 啃食节拍对齐。

## 引用路径速查

| 主题 | 参考路径 |
|---|---|
| 种植条件基类 | `scripts/resources/plant_condition/condition_000_plant_base.gd` |
| 种植条件资源实例 | `resources/character_resource/plant_condition/*.tres` |
| 植物格子/槽位 | `scripts/manager/...`（`PlantCell`）、`character_registry.gd` 的 `PlacePlantInCell` |
| 斜面 | `scripts/main_game_item/back_ground/slope.gd`、`main_game_slope.gd` |
| 推车 | `scripts/main_game_item/lawn_mover/{lawn_mower,pool_cleaner,roof_cleaner}.gd` |
| 子弹 | `scripts/bullet/`、`scripts/bullet/component/movement/` |
| 关卡参数 | `scripts/resources/level/level_data.gd`、`resources/level_date_resource/` |
| 文档 | `docs/开发相关.md`、`docs/子弹说明文档.md`、`docs/卡牌说明文档.md`、`docs/僵王说明文档.md` |
