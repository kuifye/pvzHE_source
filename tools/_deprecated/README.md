# 已停用的早期植物表生成器（DO NOT RUN）

退役日期：2026-11-07
适用仓库：`/mnt/nas/project/pvzHE_psv`

## 结论先说

`tools/gen_all_plants.py` 与 `tools/gen_original_plants.py` 已从 `tools/` 移到
`tools/_deprecated/`，并在 `__main__` 入口加了硬退出。**不要运行、不要恢复、
不要照 `tools/catalog.json` 里的旧「用法」执行。**

`native/src/orig/td_plant.h` 和 `native/src/orig/td_plant_unlocks.h` 现在是
**手工维护的正式源码**，任何生成器都不再是它们的权威来源。

## 为什么禁用

这两个脚本是项目早期把逆向数据批量灌进植物表的一次性工具，工作方式是
**先删掉头文件里的标记块、再整块重写**，所以一旦重跑，标记块内所有手工
修正过的植物数据都会被静默覆盖回旧的派生值，不会有任何提示。

会被冲掉的内容包括但不限于：

- 向日葵女王 `PlantQueenSunFlower`：`fireInterval` 0->3.0、`fireNum` 0->1、
  `projectileDamage` 20->40、`meleeInterval` 1.5->3.0
- v115 / v116 / v117 修好的弹种索引与图元坐标
  （`Kernal`、`FriedKernel`、`Popcorn`、`PumpkinKernal`、`Jala`、`Garlic`、`Magnet`）
- 其它会话陆续修正的植物数值、flags、解锁项

根因：`work/plant_attrs.json` 的 `derive` 块是早期静态派生结果，本身就有错
（女王 `derive/fireInterval = 0`，而原版 C# 类默认是 `3.0`）。生成器只认
`derive`，既不会回退去读 C# 类默认，也不知道之后的人工修正。

## 冻结范围（重跑会被整块重写）

| 脚本 | td_plant.h | td_plant_unlocks.h | 数据来源 |
|---|---|---|---|
| `gen_original_plants.py` | v89 标记块 59 行 | 59 行 | `work/original_plants.json`、`plant_full.json` |
| `gen_all_plants.py` | 全量标记块 175 行 | 93 行 | `work/plant_attrs.json` 的 `derive` |

## 现在该怎么改植物数据

直接编辑 `native/src/orig/td_plant.h` / `td_plant_unlocks.h`。查原版数值去这两处：

- `PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefensePlant*.cs`
  —— 反编译的 C# 类默认字段，最权威（例如 `TowerDefensePlantQueenSunFlower.cs`
  的 `fireInterval = 3.0` / `_sunNum = 150` / `_projectileName = "FirePea"`）
- `work/plant_attrs.json` 的 `comps` —— 组件定义（如 `baseDamage = 40.0`、
  `checkAllLine = True`、`fireMethodFlags = 32`）
- 不要用 `plant_attrs.json` 的 `derive` 块作为数值依据

改完遵守项目纪律：只改源码、不主动构建；覆盖前重取基底比 md5；
单次 tar 传输；不在 NAS 留 `.bak` / 探针 / 临时文件。

## 关于 catalog.json

`tools/catalog.json` 里关于这两个脚本的 `summary` / `用法` 条目是
2026-11-05 的静态清单快照，已失效，不要照抄执行。为避免大 IO 没有
重新跑 `inventory`，以本文件与 `tools/README.md`、`tools/AGENTS.md` 为准。

## 若确实要重跑

必须先 `git diff` 备份当前两张表，逐项核对上面的手工修正，并取得项目负责人
明确同意；然后移除两个脚本 `__main__` 里的硬退出保护。

注意 `gen_original_plants.py` 是 git tracked 文件，若有人执行
`git checkout -- tools/gen_original_plants.py`，会从 HEAD 恢复出一个
未加保护的旧版到 `tools/` 根目录——该副本同样禁止运行。

---

## 破罐者（砸罐子）生成器 —— 原地退役 v191 / v286 复核

`tools/gen_vase_levels.py` 从杂交版 pck 的 `VaseLevel1..40.json` 生成 **40 关**
数据表，输出路径与权威表相同（`native/src/orig/td_vase_levels.h`）。
v191 起砸罐子改为**原版 PVZ 一代 9 关**，权威生成器换成
`tools/gen_vase_levels_original.py`，数据源是原版逆向
`PVZ-XPLAT-main/src/Lawn/Challenge.cpp::ScaryPotterPopulate()`。

这个脚本**没有**移进 `_deprecated/`：`tools/catalog.json` 与历史文档仍按
`tools/gen_vase_levels.py` 记录它的路径，移走会留下一堆死链。改为在
`main()` 开头加**硬退出守卫**（v286 已复核仍在），误跑只会立刻退出，
不会覆盖原版表。

- 不要运行、不要删除守卫、不要照 `catalog.json` 的旧用法执行。
- 校验脚本 `tools/check_vase.py` 会检查这个守卫是否还在（v286）。
- 重跑会冲掉的内容：原版 9 关 / 294 罐的全部格位、壳、内容，以及
  `Vase_Orig1..9` 的关卡配置。
