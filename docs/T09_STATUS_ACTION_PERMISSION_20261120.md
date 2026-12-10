# T09 — 僵尸持续效果与行动许可分离

日期：2026-11-20。基于 T08 分支 `refactor/t08-pose-cache-20261120` 的堆叠变更。

## 实际修改

- 在 `battle_zombies.c` 增加 `zombie_tick_status_phase()`，将冻结、黄油、眩晕的时间推进与持续伤害计时组合为明确阶段；对“被控制且仍活着”的实体也结算中毒、燃烧、冻伤、削弱和封印，不再仅因冻结／黄油的早退而跳过 DoT。
- 普通控制保持既有优先级：冻结优先于黄油；冻结阻止黄油倒计时。眩晕分支仍同时推进冻结和黄油的计时。若持续伤害致死，即刻停止攻击、行走和之后的伤害回调。
- 修复中毒伤害致死后仍继续对同一僵尸调用燃烧／冻伤伤害回调的问题。
- `tools/host_probe/check_zombie_status_phase.py` 从**真正生产文件**中抽取四个函数进行宿主机 C11 编译：`zombie_try_frozen`、`zombie_try_butter`、`zombie_update_debuffs`、`zombie_tick_status_phase`。平台／场景依赖采用测试替身而非重复抄写游戏决策代码。
- `tools/check_render_phase.py` 增加每个阶段仅有一处 DoT 执行入口的静态守护。

## 与原先机制的差异和边界

**有意改变**：此前非眩晕情况下的 Freeze/Butter 分支提前返回并跳过 poison/burn/frost。现在持续伤害和对应计时正常推进；控制仍禁止行动。

**有意保留**：僵王、蹦极、传送离场、吹飞等位于这段状态阶段之前的特种演出仍按旧短路规则运行；尚未对它们全局重排。魅惑解除 Frozen 的既有规则仍保留。此变更没有擅自断言其是否完全符合上游 C# 原作。

## 验证命令

```sh
python3 tools/host_probe/check_zombie_status_phase.py
python3 tools/check_render_phase.py
```

验证了冻结／黄油／眩晕、连续伤害每帧唯一结算、冻结优先级、致死提前退出等函数行为。完整 VitaSDK、整个游戏 update 流程、真机结果尚未验证。

**本分支依赖 T08；不要孤立 cherry-pick 到旧 main。**
