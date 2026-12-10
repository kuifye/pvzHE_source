# T37：僵尸多遍渲染、姿态回放与泳池/海豚标志修复

基线：`main@5d6b445`，叠加于渲染 Draft PR #20 的 T36 工作。与并行 PR #14（PNG 预热）、PR #15（僵尸行为）分开，不改它们的游戏逻辑与预热策略。

## 审计确认的真实风险

### 1. clip 环境标志只设置一次，但每个身体绘制遍都会清除它

原代码 `draw_one_zombie()` 在进入本体之前仅执行一次：

```c
zombie_sprite_set_pool(z->in_pool);
zombie_sprite_set_dolphin(z->dolphin);
```

但是 `draw_zombie_body()` 的收尾每次都调用 `zombie_sprite_set_entity(NULL, -1, 0)`；这个 API 在 `zombie_sprite.c` 中**同时把** `g_zs_in_pool` / `g_zs_dolphin` 清零。

当某只泳池僵尸有 `slow`，它首先以正确 Swim/Dolphin clip 画冷蓝轮廓，紧接的正常身体却会以错误的陆地环境选条；当只出现受击/产阳光高光时则反过来，高光遍读到错误的环境标志。两者最终会造成多遍间的外观/帧源不一致，尤其在缺页时更显眼。

**修正：** 把环境绑定移到 `draw_zombie_body()` 内、`zombie_sprite_set_entity()` 之前。每遍自己建立环境，画完保持原先的 reset。适用于正常本体、冷蓝轮廓、受击/阳光高光，以及破土状态的单次绘制。

### 2. 冷蓝/受击高光可能覆盖上一完整姿态

`draw_zombie_body()` 会使用 `draw_zombie_sprite()`。在真实 PNG 正常绘制时，`zvs_slot()` 以及 `ZHold.last_drawn` 有提交历史的能力。旧的冷蓝辉光画在本体之前，渲染高度 `gh = h*COLD_GLOW_SCALE`（中心锚也变化）；受击高光画在本体之后。它们都是**辅助视觉投影**，绝不应成为“上一帧完整身体姿态”的权威记录。

**修正：** 新增 `draw_zombie_body_aux()`，只在辅助绘制期间成对设置 `zombie_sprite_set_no_commit(1/0)`。保留原 blend 开关位置和实际绘制，正常身体遍保持唯一的姿态写入权限。不会改变 gameplay tick、伤害、冻结、护甲状态或资源解码时间线。

### 3. 原快照没有方向，回放会拿旧 clip 拼新镜像

`ZVState` 的原子完整帧和 `ZHold.last_drawn` 保存了实体 identity/type、动画条/帧、护甲和挂件、坐标，但**没有保存 facing_right**。资源页缺失后，回放使用上次 clip + 当前 `facing_right`，方向翻转时可能出现“上次姿态突然镜像”的不连续。

**修正：** 两种快照均保存 `facing_right`，回放均用快照的方向。仍按 `(slot,generation,type)` 做身份校验；没有跨槽或跨类型借图。普通新姿态就绪后立刻恢复当前方向。每个实体槽新增少量状态内存，不修改存档格式、`Zombie` 或 `Game` 结构。

## `draw_one_zombie()` 职责拆分

- `draw_zombie_bungee_cargo()`：只负责将被蹦极偷走的植物绘制在既有僵尸身体之前，保持 rise / ash 提前退出前可见。
- `zombie_pool_clip_begin()` / `zombie_pool_clip_end()`：封装 vita2d 裁剪状态保存、池面矩形、恢复、恢复后绘制泡沫带；冰壳/火焰仍在裁剪区内。
- `draw_zombie_body_aux()`：辅助 pass 的快照只读作用域。
- `draw_one_zombie()`：仍决定早退、外观叠加先后、血条与部件合成，不决定资源是否常驻。

函数主体从约 133 行降到约 101 行。动画决策 `ZombieVisualDecision` 仍只解析一次，且本体与两种辅助绘制遍使用相同 `frame` / `pose` / `slot` / `generation`。地面阴影层依然复用已有 `no_commit` 纪律。

## 验证、与 PR #14 的合并关系

源码核查：复核每个 body pass 的 `pool/dolphin -> entity -> sprite draw -> entity reset` 顺序、两种附加 pass 的 `no_commit` 作用域、覆盖层与裁剪范围恢复、两条快照的方向与代际身份隔离。

可离线运行的源码检查：

```sh
python3 tools/check_t37_zombie_render_contracts.py
python3 tools/check_render_stage_equivalence.py
```

独立 PR #14 也改动 `native/src/animation/zombie_sprite.c`，但其补丁仅在 `zombie_sprite_anim_ev()` 后新增 `zombie_sprite_prefetch_spawn()`，与本轮的快照结构、提交及回放逻辑不重叠。合并时仍须重新进行冲突检查和双分支编译。

**尚未进行：** 真实仓库内 Python 脚本执行、VitaSDK 编译/链接、VPK 和真机视觉验证。不因 GitHub Actions 配额耗尽而反复触发 CI；也不能由静态源代码检查宣称所有错帧问题已经根除。

建议真机按同一关卡强制检查：

- 泳池/海豚僵尸在无效果、强减速、受击闪光、减速+受击同时发生时，`SwimWalk/SwimEat/Dolphin` 是否无突变为陆地条；
- 护甲从完整 → 损坏 → 消失时连续播放，缺页时停在同一完整“身体+护甲”姿态，绝不闪回完好护甲；
- 矿工反向、魅惑转向瞬间缺页时，上一完整 pose 的方向是否稳定，页到位后及时转向；
- 高频召唤、死亡复用槽位（200–300 只）以及新关卡开始时，没有串用上个实体的快照；
- 冰壳/火焰仍裁在水面内、泡沫仍在裁剪外、血条与掉落部件不受水面裁剪；蹦极携带植物仍在早退之前画；
- 专属贴图缺页时宁可等待/使用**同一角色**的可用帧，不允许退回共享普通僵尸图。

这次解决的重点是**上下文污染与快照所有权**，不是 PNG 单页同步解码、VRAM 容量或 GPU 合批。后者仍由 T21/T22 以及后续性能任务处理。
