# 原生源码目录迁移

> **归档文档（按日期/主题冻结，不代表现状）**：现行状态看 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md) §0「现行快照」、
> [功能实现状态矩阵.md](功能实现状态矩阵.md)（逐功能）与 [现状数据-自动采集.md](现状数据-自动采集.md)（自动采集的数值）。
> 本文保留当时的判断与验收数字，仅用于追溯，不要据此判断当前完成度。

独立进行目录分类，不修改玩法、数值、结构体布局或动画格式。50 个 .c/.h 文件按 battle、animation、scenes、platform、rendering、gameplay、debug 分类；main.c、app.c/.h 留在 src 根，orig 不动。动画生成索引随旧 PNG 后端迁入 animation。

源码与头文件逐字节移动；CMake 显式维护源列表和 include 搜索路径，保留现有 basename include，不创建根目录兼容文件。Python 的 native_source()/native_include_flags() 统一服务当前源码路径；冻结 Git 基线和 C 测试夹具不改写。
动画烘焙、clip catalog 和预览默认路径已更新；相关诊断工具的文件读取位置同步调整。历史 verify_vXX 的旧规则断言不在此次目录迁移中重写。

验证：50 个目标文件均与迁移前 SHA256 一致，旧路径消失；完整战斗主机回归、4 个工具入口测试、动画 bake/preview 帮助入口、Vita 完整构建和 VPK 结构检查通过。未进行真机画面测试。
日志位于 work/logs/layout-host-tests.log、layout-build.log、layout-vpk-check.log。
映射见 native/source-layout-migration.json：提交版本记录已提交基线的哈希，当前工作区记录实际迁移前哈希，因此既有未提交源码修改可单独追溯。原有玩法差异随文件移动继续留在工作区，研究脚本与其他目录整理的暂存不并入本提交。
