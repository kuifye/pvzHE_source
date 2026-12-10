# 原生源码目录

> **2026-11-05 校正**：本清单是 11-04 目录迁移时的结构说明，之后新增了 `zen/`
> （禅境花园模型与存档）、`battle_map` / `battle_entry_preview` 等模块。现行目录与文件数看
> [../../docs/现状数据-自动采集.md](../../docs/现状数据-自动采集.md) §1，功能状态看
> [../../docs/功能实现状态矩阵.md](../../docs/功能实现状态矩阵.md)。

- main.c、app.c/.h：应用入口与场景切换。
- battle/：战斗入口、共享状态及各战斗子系统；battle_render 仍属于战斗场景。
- animation/：动画时间线、旧 PNG 僵尸后端及其生成索引；未来组件运行时也放这里。
- scenes/：菜单、选关、选卡与场景接口。
- platform/：PSV 输入采样。
- rendering/：通用绘图与 UI 基础接口。
- gameplay/：植物能力、机制参数和覆盖表。
- debug/：调试面板。
- orig/：原有转写与生成数据；本次保持原位置。

本次只移动文件，源码/头文件字节保持不变。CMake 显式列出源文件和 include 搜索目录，现有 basename include 继续有效；没有创建根目录兼容头或使用递归源文件 glob。
Python 工具通过 pvztool.paths.native_source() 和 native_include_flags() 定位当前源码。冻结的 Git 历史引用与测试夹具保持原样。
迁移映射及当前工作区迁移前 SHA256 见 ../source-layout-migration.json。
