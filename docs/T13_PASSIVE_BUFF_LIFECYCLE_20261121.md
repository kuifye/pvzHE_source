# T13 — 僵尸剩余 Buff 生命周期收束（2026-11-21）

基线：已合并的 T09/T12 主线 `b4c0fbea`。本轮只继续整理已有状态阶段，不改 `Zombie` / `Game` 内存布局，不改专属技能原始优先级，不开启绘制合批。

## 本轮实现

1. `zombie_tick_passive_clocks()`：临时魅惑 `hypno_t`、普通减速 `slow`、弱冰冻 `weak_freeze` 从普通行动分支上移到死亡判定之后、早退技能之前。天使吹退滑行也进入该阶段；`blowing`（HitBoxDestroy 离场）和死亡实体仍保持旧退出规则。
2. **当帧速度快照**：减速时钟更新前记录有效标记，计算普通移动速度时使用这个标记；保留倒计时恰好归零的最后一帧移动倍率，避免把“修停表”误变成速度增强。
3. `zombie_update_cherry()`（樱桃爆炸倒计时）和 `zombie_try_hypno_sun_buff()`（魅惑阳光附魔）进入 `zombie_tick_status_phase()` 的 DoT 结算后阶段。冻结／黄油／眩晕／传送／Boss／蹦极的早退不再无意暂停这两个 Buff；毒、烧伤、冻伤已经杀死本体时不会再触发后续爆炸／阳光回调。后置行为阶段不重复执行，确保**每实体每帧最多一次**。
4. **自爆引信控制快照**：先记录本帧入口冻结／黄油／封印状态 `fuse_held_on_entry`，传递给 `zombie_try_selfdestruct()`。避免持续效果阶段提前消耗最后一点冻结计时后，定时自爆因此在原本应该停表的末帧推进一次。
5. **魅惑免疫缺口**：魅惑大蒜只有实际翻阵营才写 `hypno_t`；Cupid 命中与阳光魅惑孢子遵守 `TD_BUF_HYPNOSES`，但 Cupid 的弹丸继续穿透逻辑不依赖魅惑是否成功。**人工生成的友军僵尸仍强制继承植物阵营**，不应受敌对施加的 Buff 免疫规则干扰。

## 顺序契约

```
免疫 Buff 清理
→ 吹退／已销毁 HitBox 的吹飞离场特判
→ 死亡／亡语判定
→ 冻结／黄油／封印对引信的“进入本帧时状态”快照
→ 临时魅惑、普通/弱减速被动时钟（减速有效位快照）
→ 冻结/黄油/眩晕计时、Poison/Burn/Frost DoT
→ 若活着，再处理 Cherry 爆炸与魅惑阳光 Buff
→ 传送、Boss、蹦极、自爆、寒场、基因等前置独占动作
→ 普通行动许可
→ 大蒜、巨人投掷、施法等后置独占动作
→ 近战、射击、生产与移动
```

专属能力计时（`self_t`、`cold_t`、`gene_t`、`mine_t`、`jala_t`、`doom_t`、施法动画、出土动画）属于对应行为状态机，不应误当成“独立 Buff”；它们仍由各行动入口管理。吹飞态与死亡态也不统一推进全部 Buff。

## 检查和边界

仓库测试：
- `python3 tools/host_probe/check_zombie_status_phase.py` — 真正的 Frozen/Butter/DoT/被动时钟/Cherry/Sun 函数体宿主 C11 编译与断言；覆盖冻结、黄油、眩晕、致死早停、限时魅惑、最后一帧减速、樱桃一次性触发和阳光掉落。
- `python3 tools/host_probe/check_zombie_pool_integration.py` — 真正实体池迭代、死亡/特殊动作与被动 Buff 的宿主组合测试。
- `python3 tools/host_probe/check_zombie_priority_stages.py` — 前置与后置动作真实函数体的 C11 编译及源码调用顺序契约。
- `python3 tools/host_probe/check_zombie_selfdestruct_fuse.py` — 实际自爆入口的 C11 抽取编译，验证冻结/黄油/封印入口快照与基因小丑一次性触发。
- `python3 tools/host_probe/check_hypno_buff_entrypoints.py` — Cupid、魅惑大蒜、魅惑孢子入口的静态免疫/穿透守护。
- `python3 tools/check_render_phase.py` — 既有阶段唯一执行入口守护。

**验证声明约束**：宿主探针无法证明完整 6k 行 `battle_zombies.c` 及所有 VitaSDK 依赖成功构建；GitHub Actions 作业如果未分配 runner（`runner_id=0`、`steps=0`），不能视为这些测试通过。还未逐项比对 `0.30` C# 反编译的 Buff 原作时间缩放规则，不应宣称 100% 原作一致。

## 不再盲目继续拆分的范围

此时继续重排 Boss／蹦极专用技能的时间来源，可能改变原作剧本；改 `Game` / `Zombie` 存档布局也会增加与代码外模块的耦合风险。此轮在保留调用顺序的前提下止步，后续应优先用完整构建与原作配置证据验证，再进行深层状态机替换。
