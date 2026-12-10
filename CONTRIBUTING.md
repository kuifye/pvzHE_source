# Alpha 阶段协作约定

`main` 是唯一长期维护的集成分支。旧阶段分支以 `archive/phase1-20261122/` 标签保留，来源见 [归档清单](docs/phase1-branch-archive-20261122.json)。归档表示保存历史，不表示其中的旧实现被重新启用。

## 开始一个修改

没有仓库写权限时先 Fork，再向本仓库 main 提 PR；有写权限的协作者从最新 `main` 建短分支：`fix/问题`、`feat/功能` 或 `perf/实验`。一次 PR 处理一个完整问题，合入后删除短分支。不要从旧阶段分支继续叠加。多人修改同一模块时，先在 Issue/PR 说明范围，避免同时覆盖动画表、关卡表、存档结构。

PR 写清触发条件、修改后的行为、验证命令、未验证范围。保持提交可审查；玩法数值、资源转换和渲染架构尽量分开。不提交私人存档、日志、游戏原始包、VitaSDK、构建目录或发布二进制。不可重建的修复素材放 `assets-src/` 并提供来源和生成方式。

## 必须保留的约束

- 保留现有玩法、植物、僵尸和动画，不用降低 FPS、跳过实体、降低清晰度解决性能问题。
- 透明图层的视觉顺序不可为批处理让路。保留实体 generation 与完整姿态回放机制。
- 禁止运行退役植物表生成器，禁止全量重排僵尸索引。先读 [工具约束](tools/AGENTS.md) 和 [手工素材保护](handle_bake/README.md)。
- PNG 母版和离线工具保留，转换输出先进入隔离目录，不得覆盖手工成果。
- 存档格式、资源格式或包路径变更须在 PR 中说明兼容性、迁移或明确的不兼容范围。

## 验证

源码检查需要 Python、GCC 和 requirements-dev.txt 中的依赖，不需要私人资源目录或 VitaSDK：

```sh
python -m pip install -r requirements-dev.txt
python tools/host_probe/check_alpha_baseline.py
```

其他针对性测试仍需按模块运行，CI 通过不能替代 PSV 测试。构建环境和资源恢复步骤见 [工具链](PVZ-PSV-03-工具链.md)、[native](native/README.md) 与 [手工素材保护](handle_bake/README.md)。仓库不是独立可运行的完整游戏资源包；不要通过重建旧生成表绕过资源检查。

## Alpha 验收与发布

测试报告注明源码提交、VPK/数据包版本、PSV 型号、复现步骤和发生频率。性能问题附同一次运行的 `boot.log`、`summary.log`、`workset.log`、`frames.csv`，关注最长帧及 P95/P99；PC 对照不能冒充真机性能结论。不要上传包含个人信息的存档。

发布从明确的提交创建预发布标签；VPK 与完整 PVZH 数据必须配套，提供校验和、安装说明、已知问题。区分编译通过、PC 回归、PSV 实测。预览版未完成的项目进入 Issue，不写成已修复。

推荐通过 PR 合入 main。仓库管理员可在 GitHub 设置要求 CI 通过和审核；本文档不代表已经启用服务器端保护，也不锁死紧急修复流程。

独立构建输出可用 `PVZ_BUILD_DIR` 和 `PVZ_OUTPUT_DIR` 指定，默认行为保留。完整交付使用 `pvztool.release_audit` 审计后再压缩，并对压缩后的容器再次审计；源码母版不由发布压缩覆盖。`pvztool.status_snapshot --release-dir <交付目录>` 可把本次审计数据加入现行快照。

真实草坪采样可用 `python -m pvztool.grass_capture --capture <日志目录> --output <报告.json> --platform PSV --require-complete` 检查完整性。PC 测试改为 `--platform PC`；离屏运行另加 `--offscreen`。不要把渲染帧数上限误当成逻辑步数：CSV 还保留换场采样行，截断的数据不得冒充完整对照。PC 构建的音频桩与 SDL 渲染不能代表 PSV 的音频/GXM 耗时。
发布压缩需要 Pillow 的 libimagequant 支持；工具会显式检查，不能用跳过品质审计替代。源码检查所需依赖见 requirements-dev.txt。
