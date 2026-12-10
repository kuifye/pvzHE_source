# T09–T11 收尾审计与分支验证（2026-11-20）

基线：T11 94fbeb9（依赖 T08 → T09 → T10），本分支不改 main、不改 T09 机制、默认不启用合批。原四个 PR 的审核历史保留。

## T09：原作机制核验仍有证据缺口

当前生产代码 zombie_tick_status_phase() 在进入状态阶段后会每帧推进 Frozen/Butter/Dizzy 与 Poison/Burn/Frost；冻结/黄油拒绝行动而不会再跳过持续伤害。冻结优先黄油且可暂停后者的计时；眩晕阶段同时推进两种硬控。中毒致死后不会继续触发燃烧/冻伤伤害回调。

**重要：这只是 PSV 当前行为，不是已经核验的 0.30 C# 原作结论。** 需要对照 TowerDefenseCharacterBuffFrozen、TowerDefenseCharacterBuffButter、BuffBurn、Poison 的 Step/Exit/时间缩放/伤害及死亡回调，确认：冻结+黄油是否分别计时；timeScale*=0 是否也暂停 Buff；眩晕是否共享计时；DoT 致死回调顺序。当前 repo 没有可直接定位的原始反编译类源码；网络文章和其他衍生作品不作为原作依据。

此外，zombie_update_one() 中的传送渐隐、Boss、蹦极、自爆、寒冰车、基因等短路分支仍发生于普通 T09 状态阶段之前。当前实现不能保证**所有**处于这些特殊状态的实体都会持续结算 DoT；原作核验后才能决定是否上移全局状态阶段，暂不贸然改动。核验完成前 T09 保持 Draft。

## T10：新增真实召唤与小鬼生成入口宿主测试

新增 tools/host_probe/check_t10_spawn_callbacks.py，从实际 battle_zombies.c 原样提取 necro_spawn_zombie、necro_summon_skeletons、zombie_garg_release_imp，使用 C11 -Wall -Wextra -Werror -pedantic 编译。验证回调及 fallback 的 type/row/x；双骷髅生成位置、Rise(2.5)、魅惑阵营；首个生成失败时仍处理第二个；巨人小鬼的出生点、飞行参数、魅惑继承和生成失败。将此探针接入 psv-render-guard.yml。

原有 check_zombie_pool_integration.py 继续验证真实 320 槽调度、T07/T09 和死亡阶段。新探针不是完整 zombie_update_one，也没有替代真实地图碰撞、植物伤害或 VitaSDK。独立的测试原型已在合成源码片段环境编译通过；必须在 GitHub 分支源码上再实际执行，才能判定真正通过。

## T11：第一处封闭、可选的实际绘制区间

在 battle_render.c::draw_ice_trails 的 Ice Tile 横向平铺循环增加编译开关 PVZH_T11_ICE_TRAIL_BATCH（默认 0）。所有 tile 使用提前取到的同一纹理、同一白 Tint、正缩放，循环内部没有混合/裁剪/外部 draw/缓存查询，按 x 顺序生成至多 32 条 SpriteQuadCommand，然后同步提交。必须在 IceCap 收边和切换下一行之前 flush，不跨实体、不跨 draw layer。关闭时保留原版立即绘制代码。

理论提交次数：冰道素材约 152 像素宽、WORLD_SCALE 约 0.9067 时，铺满 960 屏一行约 7 次，连续同纹理合批理论约 1 次；五行约 35→5 次冰面 tile 提交，IceCap 的提交不变。这只是理论调用上界，**不等于实际 FPS 提升**；无冰道时没有收益。

实机验收：相同 100/200/300 僵尸及冰道负载，分别以编译标志 0/1 运行，比对 P50/P95/P99 帧时间、CPU/GPU、实际提交数、顶点池用量、贴图采样与冰道接缝，观察透明叠放。未过图像与性能 A/B 前保持关闭。Body/Armor/ColdGlow/HitGlow 存在纹理、混合与剪裁切换，绝不能把僵尸多图层跨调用批处理。
