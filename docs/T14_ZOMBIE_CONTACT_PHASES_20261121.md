# T14 — 僵尸主调度与接触战斗阶段化（2026-11-21）

基线：T13 合并主线 `00086c8`。本轮严格以**构筑/重构优先、集中测试后置**为原则：不强制执行 VitaSDK、宿主测试、CI 或真机。仅做源码边界与差异核查。

## 目的

原 `zombie_update_one()` 约 427 行，直接混合吹退、吹飞、落地、死亡、持续效果、技能动作、植物接触、特殊互动、车辆碾压、啃食、脑子与进屋判断，多个 `return 0` 的含义不可见。

不改变动画时间与伤害时机的前提下，将其改为**生命周期调度表 + 互斥职责阶段**，在同一 C 翻译单元内拆分，避免引入新跨模块状态、虚表、堆分配或存档变化。

## 实际布局

- `zombie_tick_early_visual_exit()`：Buff 免疫清理、天使吹退滑行、三叶草吹飞离场（包含滑行期间的独立状态推进）。返回 true 表示整帧被视觉行为接管。
- `zombie_tick_presentation_and_death()`：气球破裂、小鬼空中抛物线、泳池落地、友军附魔死亡结算、死亡动画；仍位于 Buff/特殊能力之前。
- `zombie_update_one()`：约 63 行，负责状态生命周期、引信控制快照、前置独占能力、基础速度与状态许可、后置能力、火力/生产/常规特殊行为，最后交给接触阶段。
- `zombie_contact_prepare()`：目标资格、接触型能力、泳池/全息/大嘴花吸附、园丁/扶梯、撑杆/跳跳/海豚、伴舞、敌对僵尸、窝瓜/大嘴花/海草和车辆冰道/碾压。通过 `ZombieContactFrame` 输出 `Plant*`、`Zombie*`、目标列和本帧速度。
- `zombie_contact_tick()`：接触阶段收尾；植物 → 敌对僵尸 → 我是僵尸脑子 → 无目标行走，最后 push 与进屋检查。
- `zombie_bite_plant()`：矿工接触自爆、大蒜/魅惑、啃咬时伤害与音效、巨人砸击/弹开、尖刺反弹、冻伤、全息嫌弃、吸血和咬合帧魅惑反应。返回 1 仅表示原本会提前终止本帧的互动；返回 0 表示应继续由外层推进推挤与进屋。

## 不应改变的顺序

```text
early_visual_exit
  -> presentation_and_death
  -> passive/status (T09/T13)
  -> precontrol exclusives (T12)
  -> move speed / ordinary action gate
  -> postcontrol exclusives (T12)
  -> vehicle fire / projectile fire / produce
  -> jalapeno/doom/launch/hypno/digger/dancer
  -> contact_prepare
     (contact gift -> snorkel -> crush -> holo/suction -> gardener/ladder
      -> pole/pogo/dolphin -> dancer sync -> foe selection
      -> squash/chomper/kelp -> vehicle ice/walk)
  -> bite plant OR bite foe OR eat brain OR walk
  -> push -> house check
```

在 `zombie_contact_prepare` 中用显式三态 `ZCONTACT_CONTINUE`、`ZCONTACT_CONSUMED`、`ZCONTACT_HOUSE` 代替内层多处混淆的 `return 0 / return zombie_check_house`。**只有 HOUSE 转换为外层返回值 1**，其它互动消费当帧返回 0。

## 兼容边界

- 保留原 `zombie_try_pogo()` 和车辆移动后的 `zombie_check_house()`，不能吞掉导致整局失败的返回值。
- 原有植物啃食的五个提前退出点转换为 `zombie_bite_plant()==1`，仍由上层消费本帧；普通持续啃食继续处理 push/入屋。
- 动画推进、`zombie_try_hypno_reaction()` 和 `plant_apply_damage()` 的执行顺序不重排。
- 不更改 `Zombie`/`Game` 的布局和存档，不改资源、缓存、sprite draw call，也没有新增任何每帧动态分配。
- `tools/host_probe/check_zombie_priority_stages.py` 的**源码阶段位置断言**同步到新的 helper，不在本轮执行宿主测试。

## 本轮未执行的验收

按维护者要求，真实宿主执行、VitaSDK 完整构建、PS Vita 真机和 C# 原作逐动作核验留作集中批次。当前有代码改动与静态源码审阅记录，**不应把这些当作编译通过、原作机制一致或性能提升证据**。

回退锚点：`backup/main-before-t14-contact-20261121`。
