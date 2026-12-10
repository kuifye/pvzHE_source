# PS Vita《植物大战僵尸杂交版》统一开发分支（2026-11-21）

**唯一后续开发基线：`develop`。** `main` 保持 `5d6b445b9ad1c46572ccab11d9a5b94f94bfcd97`，没有执行任何向 `main` 的合并，也没有主动运行 GitHub Actions。

仓库：https://github.com/kuifye/pvzHE_psv/tree/develop

## 纳入的当前领先成果

| 范围 | 已整合来源 | 决议 |
|---|---|---|
| 植物行为、磁力、Mote 实体身份、复活队列 | PR #13，`refactor/plant-magnet-respawn-20261121` | 保留植物行为拆分、全部新增模块、CMake 和 `Game` 代际字段 |
| 弹丸行索引与 PNG 工作集预热 | PR #14 | 保留 T21/T22；将 newborn prefetch 接口插入 T39 最新僵尸动画引擎而不覆盖原子姿态 |
| 僵尸能力／近战／车辆／舞王／撑杆跳／蹦极 | PR #15 | 保留完整 T23–T35 僵尸专用状态机及宿主探针 |
| 水生僵尸细修 | PR #21 | 保留 T38 海豚 / 潜水 / Raker 行为、索敌门禁与 Jump 时序 |
| 渲染与姿态完整性 | PR #20 与 #22 | 保留 T36–T39 逐阶段渲染、完整 PNG 页前置验证、铁门与姿态回放 |
| 玩家档案／持久化 | PR #16、#18、#19 | 以 T19 的可恢复事务、固定档案槽位、完整头校验、删除墓碑与退避重试为准 |
| 场景状态机／结算 | PR #17 和 `refactor/checkpoint-validated-commit-20261121`（其祖先包含 `app-progress-transactions`、`app-scene-result-flow`） | 使用 V6/V7 事务语义，重新抽取 `app_scene_flow.inc`、`app_battle_flow.inc`；保留一轮只触发一次的回合存档重试 |
| 独立优化 | `refactor/world-pickups-20261121`、`refactor/profile-stable-slots-20261121` | 拾取物改动实质合入；固定档案槽位采用更新的 V6 生命周期代码，旧实现历史仍为祖先 |

GitHub `compare` 检查确认所有**开放 PR #13–#22** 以及上表列出的额外领先分支均是 `develop` 的祖先（每个比较结果 `behind_by=0`）。旧 PR #17／旧档案槽位实现被后来版本语义覆盖时，使用保持新内容的合并决议，而非回滚到旧版本。

## 跨分支冲突和最终处理

1. **`native/CMakeLists.txt`：** 组合植物 15 个拆分模块与僵尸 T38 模块。保留全部注册。
2. **`battle_internal.h`：** 保留僵尸行为字段，同时加入 `mote_identity`、`sunwake_mote_generation`、`mote_owner_identity`、`mote_claim_identity`、`mote_sequence`，不回退一方。
3. **`zombie_sprite.c/.h`：** T39 最新完整姿态／缺页机制优先，手工补 T22 `zombie_sprite_prefetch_spawn`。
4. **`psv-render-guard.yml`：** 合并僵尸 T23–T35 检查与弹丸/PNG 预热探针清单，保留原有事件限制；**没有触发 CI**。
5. **`battle_checkpoint.c`：** 不使用旧 V5 覆盖新式 V6 备份、验证、删除墓碑；新增 Mote 字段后将新存档头版本提升到 **V7**。旧版 V4–V6 只有在原始 `Game` 大小等元数据全部匹配时才考虑读取，不能迁移不同布局的旧存档。
6. **`app.c` 与 .inc：** 以更新的结算、购买回滚、重试语义为源，原样抽离为独立 `app_scene_flow.inc`、`app_battle_flow.inc`。额外修复：回合结束事件为 one-shot，存档失败后直接重试存档而不是重查已经消费的事件；切档案、强制离开战斗时清理待重试标记。
7. **`profile.c`：** 采用 PR #19 的 catalog stable slots/保留 orphan 数据安全策略，不倒退到旧的 3-commit 独立验证分支。

## 检查现状

本轮通过 GitHub 源码和 Git tree 核查：
- 130 个 CMake 登记的 Vita C 源文件全部在统一树中，不缺失、没有重复登记；
- 场景拆分、V7 存档、原子姿态、入水状态机、Mote、PNG 预热、T21/T38 等 14 项综合源码检查均符合；
- 合并后的所有领先 PR/主要分支 ancestry 检查通过。

**不能据此视为编译成功或游戏可玩：本轮尚未在完整 checkout 上运行 Python/C11 测试，未执行 VitaSDK 完整构建，也未做 PSV 真机测试。** 原 Draft PR #13–#22 已标注整合并关闭，以减少重复待办和旧 PR 的 Actions 触发；源分支和历史继续保留供回滚。`main` 暂不改动，亦无正式发布版。

### 下一步在本地统一检验

```sh
python3 tools/check_develop_integration.py
python3 tools/check_app_scene_flow.py
python3 tools/check_persistence_integration.py
python3 tools/host_probe/check_save_checkpoint_recovery.py
python3 native/pc/test_checkpoint_metadata_integrity.py
python3 native/pc/test_app_scene_flow_contract.py
python3 native/pc/test_app_purchase_atomicity.py
python3 native/pc/test_app_win_commit_retry.py
python3 tools/host_probe/check_zombie_aquatic_module.py
python3 tools/host_probe/check_zombie_aquatic_host.py
python3 tools/host_probe/check_zombie_pole_host.py
python3 tools/host_probe/check_t21_t22_contracts.py
python3 tools/host_probe/check_zombie_pose_atomic_t39.py
```

之后用本地 VitaSDK 构建并在真实 PSV 验证：海豚/潜水/撑杆/铁门姿态、200–300 僵尸缓存压力、植物 Mote generation、存档中断恢复、购买失败回滚、胜利只记一次、断点 V7 读写。旧 `Game` 原始布局存档迁移是单独的发布阻塞项，**尚未提供迁移工具**。

## 暂不强行合并的历史分支

`refactor/animate-runtime`、`fix/animate-native-guards`、`refactor/render-phase1-20261120`、`wip/conveyor-20261105`、`wip/live-snapshot`、`wip/nas-full-snapshot-20261109` 仍有独立、较旧的未合祖先提交。它们不是本轮开放的领先 PR；其实现与已合主线/后续重构年代不同，**不可把早期代码直接覆盖到统一版**。备份分支也保留，不批量删除，以免破坏恢复入口。

从现在起，所有新模块和修复**从 `develop` 切新分支或直接以其为基础**；在 VitaSDK + 真机/宿主验收之前，不合并 `develop` 到 `main`。
