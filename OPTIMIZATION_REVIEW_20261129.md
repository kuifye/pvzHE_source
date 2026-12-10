# PSV 弹道热路径优化与本地启动构建修复

本分支基于主线 `7b27f630e04201b0cb725eb6e91d76f5f4bb2682`。
它是供维护者审阅的候选，不是已验收的发布版。遵循 CONTRIBUTING.md：
短分支、定向回归、保持玩法与图层，不上传存档、真机转储、原始游戏包、SDK 或编译产物。
两类改动分开提交，未合入主线。

## 相对主线的游戏源码改动

1. **绘制弹道只分行一次**：原先每画一行都遍历整个子弹池；现在每次绘制先计算实际显示行，
   用索引链按行绘制。反向建链保留原槽位绘制顺序，落地炮弹仍按原几何判行，
   没有按贴图重排透明对象，也没有跳帧或减怪。
2. **普通豌豆命中后的索引更新缩小范围**：仅明确为普通反馈/非致死普通命中的白名单走免全扫或单槽更新。
   特殊、未知、致死回调仍保留原完整检查；涉及出生、换行与全局成员资格时正确失效重建。
   未改变伤害数值、命中特效或僵尸数量。
3. **无门普通抛射按行查找目标**：在植物更新期间按需建立行索引，只筛候选；
   最终距离与目标合法性仍取当前状态。同距离维持原槽位优先级，
   同一步出现新僵尸或换行会失效重建，传送门与复杂分支仍走原扫描。

涉及 battle_render、battle_projectiles、battle_plants、battle_zombie_row_index 等模块，
并新增 battle_projectile_scope.h、battle_catapult_rows.h 和定向测试。
没有更改植物/僵尸表、资源格式、存档格式、包路径或原版动画。

## 验证命令与实际结果

在仓库根目录运行：

```sh
python3 native/pc/test_projectile_draw_rows.py
python3 native/pc/test_projectile_incremental_index.py
python3 native/pc/test_catapult_row_acquire.py
```

2026-11-29 在隔离工作树复跑通过：

- 绘制：1350 帧逐槽顺序一致，含空池/满池/稀疏池、1–15 行、落地炮弹和槽位复用。
- 命中索引：血量变化、换行、空中/首领/used 状态、出生、意外致死与非法行成员检查通过。
- 抛射：812 项整弹对照及传送门、同距、空行预期通过。

以上是行为等价回归，不是 FPS 跑分。尚无修复版的真机帧率、P95/P99 或完整战斗结论。
不能把减少循环数量写成实测帧率提升，也不能把这些测试表述为全套测试通过。

另执行 `python3 tools/host_probe/check_alpha_baseline.py` 时，
第一项集成检查在 `checkpoint V7 / verified recovery` 失败并停止。
该检查脚本及其读取的 battle_checkpoint.c 与基线提交完全一致，本分支未改存档；
因此作为继承的检查不一致单独披露，没有通过放宽断言伪造全套通过。
其后未执行的检查不计为通过，提交仍应由维护者审阅并补真机验证。

## 启动崩溃：构建依赖修复，不是游戏资源缺失

此前本地优化构建在读取标题图时稳定崩溃。两份真机转储都定位到
图片解码状态释放；标题 PNG 校验正常。
旧静态 libpng/libvita2d/FreeType 使用 92 字节的 jmp_buf（异常返回现场缓冲），
而实际链接的 setjmp 保存 104 字节，越界覆盖了 libpng 的管理字段。
**这是本地混用构建依赖的故障，不能据此声称 kuifye 的原始成品也有该故障。**

修复采用同一 GCC 15.2.0 / VitaSDK 头文件重建以下依赖，没有通过跳过释放或吞错误绕过：

- libpng 1.6.58：官方 pnggroup/libpng，标签 v1.6.58，
  提交 3061454d980de7d53608f594194cfac722721d2a。
- libvita2d：xerpi/libvita2d，源码基线 a8f15ab09d5233f0a4e4ad0e8f6ade0da888cbed。
- FreeType 2.14.3：同一工具链重编；保留 zlib/bzip2/png 支持，禁用 HarfBuzz/Brotli。

库安装到隔离前缀，不覆盖 SDK。libpng 使用静态构建，PNG_ARM_NEON=on；
FreeType 显式指定新 libpng 和当前 SDK 的 libz、libbz2，避免 CMake 误选主机库。
重新编译 libvita2d 的全部 C 对象，不能只换头文件或单独更换图片库的一部分。
本次未修改上述第三方源码；修复在于统一编译和最终链接依赖。

### 维护者重建要点

准备同一 SDK 和三套上述源码，分别在树外构建/安装。不要复用旧静态库对象。
例如 libpng 的配置：

```sh
cmake -S "$PNG_SRC" -B "$PNG_BUILD" \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PNG_PREFIX" \
  -DPNG_SHARED=OFF -DPNG_STATIC=ON -DPNG_TESTS=OFF -DPNG_TOOLS=OFF \
  -DSKIP_INSTALL_EXECUTABLES=ON -DPNG_ARM_NEON=on
cmake --build "$PNG_BUILD" --parallel
cmake --install "$PNG_BUILD"
```

具体安装库名以 CMake 产物为准；本次产物名为 liblibpng16_static.a，隔离前缀中
提供 libpng.a 链接。游戏 CMake 的 include 和 -L 搜索顺序必须优先指向新依赖前缀。
所有变量由构建者指定，不依赖某台 Mac 的绝对路径。此示例不是完整资源重建脚本；
资源准备和完整打包仍遵循 native/README.md 与原项目发布审计，不绕过资源准入。

本次游戏开关：Release、PVZ_VITA_BUILD；PVZ_WRITE_DIAGNOSTIC_FILES、
PVZ_ASSET_LOAD_DIAGNOSTICS、PVZ_PERF_STATS、PVZ_COMPACT_PALETTE 均 OFF，
PVZ_DECODED_PAGE_CACHE ON、PVZ_EMBED_GAME_ASSETS OFF。
保留和 QQ 配套的外置数据，不重新烘焙。

### 最终程序验证（不能只看头文件）

用匹配 SDK 的 objdump 检查最终 ELF，而不是仅检查未链接对象：

- load_indexed、_vita2d_load_PNG_generic、Load_SBit_Png、error_callback
  传给 png_set_longjmp_fn 的大小均为 160，而非旧值 92。
- png_free_jmpbuf 内部临时缓冲具备完整 160 字节空间。
- 检查 FreeType 等其他 setjmp 调用者也重新构建，不能只修首张图。

可选 CPU 指令级对照（Unicorn 2.x；只执行已链接的保存/恢复指令，不是 Vita 模拟器）：

```sh
python3 native/pc/test_vita_jump_context.py \
  --nm "$VITASDK/bin/arm-vita-eabi-nm" "$BUILD/pvzhyb"
```

本次验证旧 92 字节护栏出现 12 字节越界，新 160 字节护栏无越界，
寄存器恢复及非零/零返回语义通过。此测试本身不证明所有调用者都传了正确大小，
必须结合上面的最终 ELF 检查；也不等价于整图解码或 PSV 启动通过。

2026-11-29 修复程序已 USB 部署并保留旧程序回滚，等待用户验证能否进入主菜单。
本仓库只提交源码、测试和这份说明，不提交设备文件、QQ 包或修复后的 VPK。
