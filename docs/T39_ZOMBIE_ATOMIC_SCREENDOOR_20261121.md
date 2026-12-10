# T39：PNG 缺页、完整姿态提交与铁门层同步

本补丁建立在 Draft PR #20（T36–T37 渲染分支）上，以独立 stacked branch 提交，不改 `main`、不修改 T38 的水生行为状态机。

## 真实根因

### 1. 特殊动画会借最近缓存页、但被记成“完整目标帧”

`zb_draw_strip()` 原来传 `png_sprite_page_aligned(..., &disp, 1)`：当目标页尚未就绪，PNG 缓存会找**同一 clip 的邻近 resident 页**借帧。这保障单张 sprite 不空白，但 `draw_zombie_sprite_profiled()` 仅以 `sprite_draw_stats_serial()` 增加来判定成功，再把当次指定的 `st/time` 写入 `ZHold.last_drawn`。

结果：实际上是邻近页的旧画面，历史却记成目标时间；回放再按目标时间重新选择页，会产生“卡帧、跳页、回退甚至空白”。海豚、蹦极、气球等 `zb_draw_strip()` 调用都受影响。

**本轮修正**：特殊条带要求 exact frame，禁用 nearest page；缺页时不提交该姿态，使用当前实体上一**真正画完整的同族特殊动作**。没有可回放姿态时等待加载，而不是在 DolphinJump/JumpInWater 中退回陆地 Walk。

### 2. 绘制成功与“完整姿态成功”是不同事件

此前对于早返回的特殊动画，`draw_*_state` 经常返回 `1` 仅表示已经消费状态；即使 PNG 不到位，也没有区别。甚至气球的 PopBurst 可以先画，身体随后因为缺页未画，历史仍有机会误以为更新成功。

新增 `g_zs_pose_complete` 作为每次独立绘制的临时标志：

- `draw_zombie_legacy` / `draw_zombie_layered`：只有显式组装全部必需层后才标完整；
- 海豚、蹦极：仅在**精确帧确实成功提交**后标完整；
- 气球：burst／body／prop 三部分全部先用缓存做尺寸与页前置校验，然后绘制；全部成功才标完整；
- 巨人投小鬼的 Fire：身体与所需护甲在提交前先确认同一完整帧；
- Pogo、车辆专用直达 clip：补回完整绘制成功的判定；
- `ZHold`：除已经绘出顶点，还必须 `g_zs_pose_complete && !no_commit && !g_draw_replayed` 才能写入。

缓存 `png_sprite_cache_prepare()` 本来就禁止在绘制期解码/淘汰。T39 的预检查只读缓存或排队，不进行同步解码；因此检查到的一套有效 resident 页能在本次提交期间保持稳定。**不能**把该结论推广到绕过缓存或其他自行释放 GPU 纹理的路径。

### 3. 缓存已有页，仍可携带不合法的图层尺寸

原 `draw_zombie_layered()` 绘制列表循环里 `fw<=0 || th<=0` 会直接 `continue`，随后 `g_zvs.complete=1`。这样一张损坏／不匹配的常驻 PNG 页可以导致部分图层没提交、快照却被标完整。

新函数 `zs_pose_layer_drawable()` 严格校验每张**必需图层**（基础、头、护甲、前景手）的纹理尺寸、页帧数、局部帧；验证**发生在第一张顶点提交之前**。不合法则整只回放已有姿态，不伪造新帧完整性。

注意：确认**永久不存在**的可选胡子/水等独立图层仍按原兼容策略跳过；这不能替代核对烘焙资产是否齐全。对于已配置而实际缺少阶段图的护甲，原有“完整资源不存在则退完好版”逻辑目前仍保留，是否符合该变体必须对照资源确认。

### 4. 回放只保存帧、方向，但没保存池水/海豚 clip 环境

T37 已修正 `facing_right` 快照；T39 再为 `ZVState` 和 `ZHold` 增加 `in_pool` / `dolphin`。当上一完整帧属于陆上 Walk，而下一帧正在进入 Swim/Dolphin clip 且缺页时，不能用**当前**的池水标志去重新解释**上一**动作。现在回放期间临时恢复历史 clip 环境，回放后还原当前环境。槽位与 generation 身份隔离保留，`Zombie` 存档布局不变。

### 5. 铁门拿着门却不跟随身体

源码确认一处几何不一致：

```c
// 原身体镜像锚点：
mirrored_x = cx + ZSPR[type].ref_cx * scale * g_zs_sx;
// 原护甲和前景手镜像锚点：
draw_x = cx + ZSPR[type].ref_cx * scale; // 缺 g_zs_sx
```

当角色因压扁／横向视觉缩放而改变 `g_zs_sx` 时，门板与前景手可能不再贴在本体相同位置。现在身体、镜像护甲、握门手共用 **唯一 `mirrored_x`**。此外，水中的 `SwimEat` 身体在护甲缺页后，优先向对应的陆地 `Eat` 条寻找可用护甲，而不是无条件使用 `Walk` 护甲时间轴。

源代码可确认锚点/选帧错位，但**正常非镜像状态下门板是否逐帧随胳膊摆动，还需要实际 PNG 素材和真机确认**：烘焙脚本 `bake_head_armor_layers.py` 理论上对每个 frame 分别使用源动画 `raster_frame(only_layers=...)`，但不证明用户打包的 PNG 就是那份正确产物。

新增 `tools/inspect_screendoor_strip_motion.py`，对打包资源中 `__shield`（身体）、`__armor_screendoor_stage0`（门）、`__shield_front`（手）逐帧输出透明包围盒、质心和变动幅度。用于比对源图有没有真正运动，不自动编造或猜测正确的门板偏移。

## 验收与限制

源码契约：`python3 tools/host_probe/check_zombie_pose_atomic_t39.py`

旧的 T36/T37 脚本仍需同步运行：`tools/check_render_stage_equivalence.py`、`tools/check_t37_zombie_render_contracts.py`。

实际 PNG 逐帧检验命令示意（需要现成 VPK 资源）：

```sh
python3 tools/inspect_screendoor_strip_motion.py \
  --body   '<asset-folder>/ZombieNormal_Walk1__shield.png' \
  --door   '<asset-folder>/ZombieNormal_Walk1__armor_screendoor_stage0.png' \
  --hands  '<asset-folder>/ZombieNormal_Walk1__shield_front.png' \
  --frames <clip实际帧数>
```

检查用真实 `zombie_sprites_data.h` 中该 Clip 的帧数，不能用相近条代替。

真机需覆盖：海豚 JumpInWater/DolphinJump/DolphinRun/UpToEat、潜水进出水、撑杆 Jump、Pogo、车辆动作、巨人 Fire 完整护甲、气球 Pop，特别是在同屏 200–300 只、连续波次、护甲三个破损阶段切换、页面被 LRU 淘汰后重新载入时，不能闪成普通僵尸、不能门身错位、不能错误提交部分图层。

**验证界限**：本轮通过 GitHub 接口完成源码检查与离线测试脚本编写；尚未在完整工作树执行 Python、C11/VitaSDK 编译或运行 PSV 真机。没有触发 GitHub Actions，也没有合并主分支。
