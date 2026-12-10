# 历史说明

> **归档文档（按日期/主题冻结，不代表现状）**：现行状态看 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md) §0「现行快照」、
> [功能实现状态矩阵.md](功能实现状态矩阵.md)（逐功能）与 [现状数据-自动采集.md](现状数据-自动采集.md)（自动采集的数值）。
> 本文保留当时的判断与验收数字，仅用于追溯，不要据此判断当前完成度。

本文记录的切片运行时及其预览和构建命令已停用，相关代码现位于 `Q:\pvzHE_PSV_OLD\animate-slice-runtime-20261104`。当前游戏使用 PNG 分页渲染。

# Animate 组件运行时：准备与首个样例

## 范围

在现有 animation_clip 时间线之上，解释杂交版导出的 AdobeAnimateData 逐帧切片；不重做 Animate 编辑器或通用 Godot 运行时。首个样例对齐 ZombieNormal 的 Walk1/Eat/Death1，旧 PNG 后端继续工作。此阶段只完成资源审计与接口准备，尚未接入 C 组件渲染。

## 已读取的真实数据

| 资源 | 总帧 | 切片记录 | 单帧最多切片 | 引用图集页 | 事件记录 |
|---|---:|---:|---:|---:|---:|
| ZombieNormal | 504 | 10306 | 29 | 7 | 0 |
| ZombiePolevaulter | 319 | 6847 | 25 | 8 | 6 |
| ZombieGargantuar | 229 | 6595 | 41 | 7 | 2 |

数据直接从本地 PCK 和全局 atlas manifest 读取，不从烘焙 PNG 反推。三个样例的帧索引、切片数组与矩阵长度检查通过；没有观察到越界媒体引用、退化矩阵或非单位区间 alpha。资源与 manifest 的 SHA256 已写入本地审计输出。
撑杆 Jump 的源事件包含 audio、check、jumpOver；巨人包含 smash、fire。保留 command/argument 与原帧位置，不把无关事件自动解释成攻击。

## 已发现的端点疑点

ZombieNormal 引用的 RasterCompositeData 已解析：tileSize=[105,134]、origin=[-52,-86]、columns=32、variantFrameStride=131；原始 clipTiles 为 Walk1=[44,46,0]、Walk2=[91,46,46]、Eat=[138,39,92]。
但现有 PNG 解析器把 clips 的范围视为闭区间，因此 Walk1=[44,90] 得到 47 帧、Eat=[138,177] 得到 40 帧。两者差一帧，可能涉及循环闭合帧或端点定义，尚未由原作运行时代码证实。不能据此直接修改旧动画时长；实现 C 播放器之前先核对原作 clip 采样、循环及 raster cache 的选择逻辑。
签名值为 64 位整数，审计输出使用十进制字符串保留，不经过浮点数。raster 的 ignoredMediaReplaceMask 和图层签名语义也需要对照原作，不能作为普通图层位掩码猜测。

## 数据与接口草案

1. 角色资源：保留帧索引、slice key、media id、layer id、draw order、6 个仿射分量、alpha、clip 与完整事件。纹理页和源矩形取全局 manifest 的解析结果。
2. 采样输入：资源/clip、时间、循环策略、图层开关、媒体替换。循环策略由调用方明确给出，源 clip 的范围不是 loop 标志。
3. 采样输出：按层次排序的绘制项，每项包含目标纹理页/源矩形、局部到角色的矩阵、alpha 及稳定来源标识。输出先不依赖 vita2d，便于主机验证。
4. 放置与绘制：战斗适配层提供世界位置、尺度和方向，PSV 后端消费绘制项。保留源舞台坐标；不把 PNG 裁剪 pivot 当作原作锚点。
5. 时间与事件：复用 animation_clip，推进和事件派发只发生一次；绘制阶段只读采样结果。切状态、跨循环及大 dt 的事件顺序沿用现有验证原则。

当前抽取器使用 (layer_id, draw_order) 排序，不按 atlas page 排序；sliceFlags 只保留元数据，不直接当可见性门控。这些规则在接入前仍应与原作构建绘制项的实现交叉核对。

## 最小实施顺序与验收

- 先确认原作帧端点、矩阵方向、排序和 RasterCompositeData 的处理边界，固定带来源的样例。
- 建立保留语义的中间数据与只读 C 采样器，覆盖首末帧、负缩放、透明度、图层开关与媒体替换。不先设计完整二进制包格式。
- 用真实样例比较 Python 切片解释与 C 绘制项的页号、源矩形、矩阵、alpha 和顺序；通过后再做 PSV 四边形绘制。
- 第一阶段只接普通僵尸三条 clip；随后以撑杆验证事件、以巨人验证攻击事件，最后扩展护甲/断臂/子动画。
- 在 PSV 记录加载耗时、常驻/峰值内存、每帧切片数、绘制批次和帧耗时，再决定 atlas 重排、缓存和批处理。

媒体裁剪的 RGBA 面积估算为普通僵尸约 296320 字节、撑杆约 304428 字节、巨人约 534292 字节。它们仅是被引用媒体矩形面积之和，不包含 padding/mipmap/重复矩形消除，也不是实际显存；不能据此宣称 PSV 性能已达标。目标纹理可重新打包媒体块，避免常驻整个原始全局图集；仍不烘焙整帧角色 PNG。

## 可复现审计入口

`python tools/pvz.py animation component-audit ZombieNormal --out work/animation-runtime-prep/new-run/ZombieNormal.audit.json`

可替换为 ZombiePolevaulter、ZombieGargantuar。命令只读原包，拒绝覆盖输出文件，不写生产 C/资源。最终样例输出位于 work/animation-runtime-prep/20261102-final/，不上传原包或纹理。
验证命令：`PYTHONPATH=tools python3 -m unittest pvztool.tests.test_component_audit pvztool.tests.test_entrypoints`。
结构审计与 8 项单元测试通过；尚未验证组件渲染像素、真机内存或帧率。

## 2026-11-03：原生运行时接入后的安全约束

当前分支已接入 C 切片采样器、Vita 图集绘制后端和部分僵尸行为事件查询。以下约束用于避免资源生成成功、运行时却无法完整绘制的情况：

- native/src/animation/animate_vita.h 定义 ANIMATE_VITA_MAX_FRAME_PAGES；Python 资源生成器必须与它一致。
- 资源生成器按每帧引用的媒体页数做保守校验，超过运行时缓存容量时在生成阶段失败，而不是让战斗中途丢失整只僵尸。媒体替换按替换页计数；永久跳过的填充媒体不占缓存预算。
- 写入 native/generated/animate 必须使用 --all-zombies。生成先进入同级 staging 目录，全部角色完成后才替换正式目录；失败时保留上一次完整资源，避免旧 .anim 和新 atlas 混装。
- 原生播放和原生事件时间使用角色资源中的 frameRate。事件帧保持零基索引，按 global_frame - clip_first 映射到 AnimEvent.frame；jumpOver 可以额外使用 exclusive clip end 作为完成标记。
- `native-preview` 已提供电脑端 C 采样预览；使用方式及与 PSV 运行时的区别见 `docs/动画预览调试.md`。

主机回归入口：

    sh tools/host_probe/check_animate_sample.sh
    sh tools/host_probe/check_animation.sh
    PYTHONPATH=tools python -m unittest pvztool.tests.test_component_audit pvztool.tests.test_entrypoints pvztool.tests.test_native_assets -v

上述主机测试通过不等于完成 PSV 真机验收。当前仓库 CI 不包含真实 PCK 的全量资源生成，也不替代 VitaSDK 构建、真机显存/帧率测量；这两项仍需在有原始资源和 Vita 环境的机器上执行。
