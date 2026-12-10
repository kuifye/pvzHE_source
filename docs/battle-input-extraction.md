# 输入与操作边界

> **归档文档（按日期/主题冻结，不代表现状）**：现行状态看 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md) §0「现行快照」、
> [功能实现状态矩阵.md](功能实现状态矩阵.md)（逐功能）与 [现状数据-自动采集.md](现状数据-自动采集.md)（自动采集的数值）。
> 本文保留当时的判断与验收数字，仅用于追溯，不要据此判断当前完成度。

battle_input.c 负责按键、触摸、选卡及流程事件；battle_actions.c 负责种植、铲除、阳光/免费卡拾取。显式传入 Game、关卡、按钮绑定和同步规则查询。没有引用全局 inp 或调用 battle_start/battle_tick。
输入结果包括 BATTLE_INPUT_RESTART 和 BATTLE_INPUT_TICK；battle_update 保留实际重开及战斗调度。作弊血量倍率持有位置仍在场景，查询时机、按键优先级、repeat 短路、种植清零、免费卡消耗和结束确认顺序保持原样。

验证：冻结迁移前输入与操作代码，9600 步完整 Game、倍率状态、返回码、repeat/作弊查询以及重开/tick 调用顺序差分。主机使用合成按钮绑定和场景流程适配器，不模拟设备采样或整个战斗 tick。ASan/UBSan、O1/O2、Vita 完整构建通过，日志 work/logs/input-extraction-build.log。未做真机触摸或画面验证。
原生入口继续使用原 SCE_CTRL 常量逐项绑定；没有修改 input.c。
