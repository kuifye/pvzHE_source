# pvzHE_source

> 「植物大战僵尸杂交版」→ PS Vita 原生 C 重实现（原工程 `pvzHE_psv`）的**公开源码镜像**。
> 只导出「干净源码 + 构建管线 + 文档」，供把同一套玩法逻辑移植到其它平台参考。
> **不含美术、音频、数据包与烘焙产物**，单独克隆无法编译出可直接运行的版本。

## 仓库里有什么

| 目录 | 内容 |
|---|---|
| `native/src/` | 全部 C 源码与数据表（战斗、关卡、植物/僵尸行为、场景流程、渲染、音频、存档） |
| `native/pc/` | PC(SDL2) 移植层 shim、`psp2/*.h` 桩头文件、主机测试 |
| `native/CMakeLists.txt`、`native/build.sh`、`native/package_data.py` | 构建入口与数据打包 |
| `tools/` | **构建管线**：pck 资源导出、贴图/动画烘焙、数据表生成（`gen_*.py`）、`mksfo.py`、`build_vpk.py`，以及公共库 `pvztool/` |
| `docs/`、根目录 `*.md` | 设计、审计与构建说明 |

## 移植者请先看这里

代码是「逻辑」与「平台」分层的，换平台主要替换下面这几处，其余与平台无关：

| 关注点 | 位置 | 说明 |
|---|---|---|
| 渲染后端 | `native/src/rendering/` | 直接调用 `vita2d_*` 与 `sceGxm`；`gpu_arena.c` 是 Vita 的 CDRAM/USER 双区纹理分配器，其它平台可换成普通 `malloc` |
| 输入 | `native/src/platform/input.c` | 唯一读 `SceCtrl` 的地方，映射成 `inp.pressed / inp.tap_x / inp.tap_y` 即可接任意手柄或触屏 |
| 音频 | `native/src/audio/audio.c` | `SceAudio` 输出 + 混音线程，可换成 SDL/OpenSL 回调 |
| 文件与存档 | `native/src/rendering/asset_path.c`、`native/src/save_record.h` | 资源根目录与存档读写都在这里收口 |
| 参考实现 | `native/pc/` | 同一套源码在 PC 上用 SDL2 跑起来的 shim 与桩 |

数据侧：`native/src/orig/` 是从原版资源整理出的关卡/植物/僵尸数值表（纯 C 结构体），换平台不用改；
运行时仍需要一份资源（精灵页 `sprite_pages.pak`、字体、音效），本仓库不提供。

## 不包含什么

| 类别 | 说明 |
|---|---|
| 美术 / 音频 | `assets-src/`、`native/assets/` 下的 png/ttf/ogg 原件，以及烘焙产物 `native/generated/` |
| 打包产物 | `vpk/`、`.pak` 数据包、SFO、`eboot.bin` |
| 工具链 | VitaSDK、Android SDK/NDK 不在仓库内，需自行安装 |
| 测试与审计 | `tools/host_probe/` 主机测试台、`check_*` / `verify_*` / `audit_*` / `test_*` 脚本、`tools/_deprecated/` |
| 历史备份 | `backup-*` / `_bak_*` / `archive/` 版本快照，`docs-开发日志/` |
| CI | `.github/workflows/` 依赖测试台，未包含（PR / issue 模板保留） |

> `cmake` 直接配置会失败：`native/CMakeLists.txt` 会 `configure_file` 一份
> `assets-src/app/icon0.png`。移植时把 `native/src` 当纯逻辑层，资源与图标自行替换。

## 许可

本仓库**不附带开源许可证**（All rights reserved）。关卡、植物、僵尸数值表由原版游戏资源整理而来，
仅供学习、研究与移植参考；未获授权不得商用或再分发。
美术与音频素材的一切权利归原权利方所有，本仓库不含这些素材。

植物大战僵尸杂交版 → PS Vita 原生 C 移植工程。唯一活跃路线是 `native/`（原生 C 重实现），
目标与硬红线见 [PVZ-PSV-01-目标.md](PVZ-PSV-01-目标.md)。

> 本仓库不包含原版 EXE/PCK、反编译源码、第三方参考工程、美术/音频原件、VPK 与构建缓存。
> 单独克隆源码无法直接打包运行，需要另外准备本地资源和 VitaSDK。

## Alpha 阶段协作

`main` 是唯一长期集成分支。新开发从 main 建短分支并提交 PR，协作、测试及发布规范见 [CONTRIBUTING.md](CONTRIBUTING.md)。旧阶段分支以归档标签保存，见 [分支归档清单](docs/phase1-branch-archive-20261122.json)。

## 文档口径（先看这一节）

工程多实例并行推进，历史上出现过「同一件事几份 md 说法不同」。**自 2026-11-05 21:30 起统一为单一口径**：

| 文档 | 职责 | 是否随现状更新 |
|---|---|---|
| [PVZ-PSV-01-目标.md](PVZ-PSV-01-目标.md) | 目标、关键标识、硬红线 | 不变（红线） |
| [PVZ-PSV-02-当前情况.md](PVZ-PSV-02-当前情况.md) **顶部「现行快照」** | 现状总述、版本沿革、根因与决策 | **是，唯一现状入口** |
| [docs/功能实现状态矩阵.md](docs/功能实现状态矩阵.md) | 逐功能「做到哪一步」+ 代码证据 | **是，唯一定性口径** |
| [docs/现状数据-自动采集.md](docs/现状数据-自动采集.md) | 行数/文件数/资产数/包名/SFO/git 状态 | **是，唯一数值口径**（脚本生成，勿手抄） |
| [PVZ-PSV-03-工具链.md](PVZ-PSV-03-工具链.md) | 构建、抽取、生成、校验、部署规范 | 是（流程变更时） |
| [PVZ-PSV-04-逆向源码说明.md](PVZ-PSV-04-逆向源码说明.md) | 反编译源码溯源 | 否（资料） |
| [native/README.md](native/README.md) | `native/` 架构与操作说明 | 是，但数字一律引用自动采集 |
| [手写补充表.md](手写补充表.md) | 全部手写补充表的全文、条目数、契约与恢复流程 | **是**（改表时同步） |
| [handle_bake/README.md](handle_bake/README.md) | 人工烘焙保护区：防覆盖规则、目录边界、回放流程 | 是（流程变更时） |
| [tools/README.md](tools/README.md) / [tools/AGENTS.md](tools/AGENTS.md) | 工具入口、目录边界、维护约束 | 是 |
| `docs/*.md`（专题审计/基线） | 某一时点的专题结论 | **否，历史快照** |
| [docs/植物动画锚点与发射点管线操作手册.md](docs/植物动画锚点与发射点管线操作手册.md) | 植物动画渲染语义 + 锚点/发射点/状态替代页管线的**现行操作口径**（坐标链、生成命令、排障、回退） | **是**（流程变更时） |
| `docs-开发日志/*.md`（逐版本日志） | 按日期冻结的改动记录 | **否，历史快照**，索引见 [docs-开发日志/README.md](docs-开发日志/README.md) |

**规则**：改功能状态改矩阵，改数字重跑采集脚本，改结论写 `02` 顶部快照。
不要在 README / `03` / `native/README` 里再抄一份数字或「还没做」清单。
`02` 里 §1 / §3.1 / §7 / §8.1 等 11-04 以前的描述均标注为历史快照，保留用于追溯，不代表现状。

刷新数值：

```sh
PYTHONPATH=tools python3 -m pvztool.status_snapshot
```

## 目录

- `native/src/`：原生游戏逻辑、渲染、场景与生成的数据表（源码在 `.gitignore` 白名单内）。
- `native/assets/`、`native/generated/`：打包用正式资源（可重建部分不入库）。
- `assets-src/`：不可重建素材源，目前是 `plants_anim_extras/`（植物多节点分页），**必须入库**。
- `handle_bake/`：**人工烘焙保护区**（维护者 2026-11-05 指定），专门放手工合并 / 手写产物，
  当前工程没有任何烘焙脚本以它为输出目标。含 `zombie_handmade/`（67 变体目录 / 338 PNG /
  手写表 / 合并索引快照）、`handwritten_tables/`、`recipes/`、`rebake_reference/`。
  规则见 [handle_bake/README.md](handle_bake/README.md)，手写表全文见 [手写补充表.md](手写补充表.md)。
- `tools/`：资源解析、烘焙、清单与校验脚本；实现放 `tools/pvztool/`，见 `tools/AGENTS.md`。
- `docs/`、`docs-开发日志/`：专题文档与历史日志。
- `vpk/`：`pvzhyb.vpk`（本体）+ `PVZH/`（外置动画数据包），两者都要上机。
- `work/`：暂存区（候选烘焙、备份、日志），构建不读，可清理。

## 构建

在安装 VitaSDK 的 Linux 构建机上执行（默认 `/home/x99/misc/env/vitasdk`，可用 `VITASDK` 覆盖）：

```sh
cd /mnt/nas/project/pvzHE_psv        # 或 /mnt/nas/project/pvzHE_psv
bash native/build.sh          # SMB 共享上没有可执行位，用 bash 调用
```

`build.sh` 会先做三道前置校验，任一失败即拒绝打包：

1. `tools/check_plants_anim.py` —— 植物目录表声明的页必须都在正式源里；
2. `pvztool.animation.zombie_handmade check` —— 338 张手工变体贴图哈希、
   手写补充表、索引契约（`ZS_COUNT=199` / `ZSCLIP 785` / `ZOMBIE_CLIP_COUNT=785`）
   与 catalog 缺源图；
3. `native/package_data.py` —— 生成 `vpk/PVZH/`，再复制 VPK。

完整数据包默认收录 `assets-src/fixes/` 下的正式资源和预分页贴图。
该资源组在直接运行 `native/package_data.py` 时也会打包。发布时配套提供 VPK 和完整数据包。

复现公开测试版时，Vita 构建设 `PVZ_WRITE_DIAGNOSTIC_FILES=OFF`、
`PVZ_ASSET_LOAD_DIAGNOSTICS=OFF`、`PVZ_PERF_STATS=OFF` 和 `PVZ_COMPACT_PALETTE=OFF`。
压实数据包时保留实机验证过的修正版分页布局：

```sh
PYTHONPATH=tools python3 -m pvztool.sprite_pack --data-dir vpk/PVZH --remove-pages --keep-fixes-loose
```

另：`bake_zombie_sprites.py` 的输出若指向正式源，会自动跳过冻结名单里的 67 个手工变体目录，
并**默认拒绝覆写** `zombie_sprites_data.h` / `zombie_clip_catalog.h`；确需重建加
`--allow-index-rebuild`（先备份），之后必须 `restore --apply` 回放。
把三个输出参数都指到 `work/` 候选目录则完全不受限制。
产物必须**分别上机**：`vpk/pvzhyb.vpk` 装到 Vita，`vpk/PVZH/` 整个目录放进
`ux0:data/PVZH/`。只装 VPK 会没有动画。详见 [03 §1.1](PVZ-PSV-03-工具链.md)。

## 当前状态（摘要，细节见上述口径文档）

- 主线流程（菜单 → 选关 → 选卡 → 战斗 → 解锁）与 8 个场景已在跑；
  Ch5–10 非前院地图、传送带/雨/商店规则、存档、图鉴、禅境花园、模式选择都有实现，
  各项完成度逐条列在 [功能实现状态矩阵](docs/功能实现状态矩阵.md)。
- **真机**：维护者已多次手动实机验证，主线无阻塞，进度与各 AI 汇报基本一致。
  仓库里没有自动回传的 `boot.log` 只是留档方式问题，不是验收缺口。
- 音频已接入（BGM 全关卡 + 92 个常驻音效）；小游戏页 58 关于 v130 完成源码接线（pck 数据驱动）。解谜页「砸罐子」原版 9 关（v165 接入 40 关，v191 换回原版 9 关）、生存页 60 关（v166 接入，v189 改为原版循环：一轮攻势清场后回选卡界面重选卡、保留上一轮阵形继续打，无尽档每轮循环 +0.15 难度）、挑战页均已接入战斗；未解锁关卡在模式页隐藏、按系列顺序解锁（v168/v173）。以上均为源码层改动，尚未在真机构建验证。
- **砸罐子罐子的落位与投影（v196，源码层改动、尚未真机验证）**：罐身锚点改回原作
  `GridItem::DrawScaryPot()` 的口径 —— 罐身左上 = 格左上 + (-5, -15)、底边落在「格顶 + 86」，
  不再把贴图底边贴 `cell_bottom()`（那样罐子会随地图格高上下漂：前院夜间 101 涨满整格、
  后院 87.2 悬空 14px、屋顶 82 沉到格下）。几何收敛成 `vase_pose()` 一个函数，
  渲染 / 指针命中 / 砸罐锤三处共用，不会再现「看着点到了、判定在别处」。
  新增罐子脚底投影：直接复用植物 / 僵尸 / 墓碑的 `draw_char_shadow()`（同一张
  `char_shadow.png`、同一套锚点），原版本就有一圈 `IMAGE_PLANTSHADOW2` @1.3。
  v197 起罐子与墓碑的影子脚线统一再上提 8px（`CHAR_SHADOW_PROP_DY`）：这两类
  是「插在地上的物件」，贴图底边自带罐脚/土堆厚度，椭圆压在底边上会露到物件前面。
  砸开后弹出的卡片 / 罐里爬出的僵尸也改用罐身坐标（不再用格心）。
- **夜间裸地不再铺白天草皮（v198）**：`FrontlawnNightEmpty` 的原版场景
  `TowerDefenseMapFrontlawnNightEmpty.tscn` 里一个 sod Sprite 都没有，背景本身就是
  暗色泥地 `FrontlawnNightEmpty.jpg`；移植版此前按白天裸地同样叠 sod，把亮绿 sod5
  铺满 5 行，于是夜图正中出现一块白天草坪。现已关闭该图的 sod（仍使用该图的
  只剩 4 张挑战关）。
- **第二章夜间段与天亮收尾（v199）**：2-11~2-15 的 `Map` 由 `FrontlawnNightEmpty`
  改回 `FrontlawnNight`（普通夜间草坪，几何与夜间裸地完全一致，种植格不移动）；
  原先挂在 2-10 最后一波的「天亮了！」（MapChange→Frontlawn + Tips）整体挪到
  2-15 第 30 波，2-10 全程保持夜间。
- **统一掉落表 + 墓碑吞噬产出（v201）**：新增 `gameplay/loot_table.{h,c}`，用「权重表 +
  纯函数抽取」描述掉落，战场侧由 `battle/battle_loot.{h,c}` 把结果变成实体。
  一次改表即可调概率，调用点不再各写 `rnd() % N` 的 if-else：
  - 僵尸死亡：沿用 pck 原表（空 539 / 银 50 / 金 10 / 钻 1），新增巧克力 4、禅境盆栽 2
    （相对总权重 606：巧克力 0.66%、盆栽 0.33%）；
  - 墓碑被吞噬：**必掉**一枚币（银 85 / 金 15），不再空手；
  - 掉落池 `Coin` 泛化为「地面掉落物」，新增 `COIN_KIND_CHOCOLATE` / `COIN_KIND_ZEN_PLANT`；
    拾取结算统一走 `battle_world_grant_coin()`（钱记金币、巧克力入存档 `CHO1` 段、
    盆栽入温室，园满折成钻石价）；吸金磁只吸币，不会把道具拉走。
  - **墓碑埋雷者吃掉墓碑后，原地留一株已出土的阳光土豆雷**（`arm_timer=0`、`armed=1`，
    直接是成熟可引爆状态）。
  - 巧克力从「无限工具」改成消耗道具（原版禅境里只有巧克力是有限道具），
    战场捡到即计数，禅境使用时扣 1。
- **毁灭系爆炸收口（v205）**：毁灭海草此前 `explodeRange 2.5×2.5 / 1800` 参数齐全、
  音效也已指向 `ExplodeDoomShroom`，但名字不在 `explosion_visual()` 的「名字 → 云 kind」
  表里 → `cloud_kind = 0` 直接 return，炸完只有一把音效、画面全空。现在它复用毁灭菇
  本尊的 kind 20（同一套 Base/Stem/Top 蘑菇云），并因此自动吃到 `AddACrater` 那一行：
  坑池按地形分流，**水面画的就是 `crater_water_day|night.png`（破碎荷叶）**，所以
  「毁灭菇留坑、毁灭海草留莲叶」是同一份数据、同一个 180s 寿命，没有第二套池子。
  另外新增 `doom_blast_clear_cell()`：毁灭菇五变种 + 毁灭海草自爆后会**清空本格所有
  槽位**（地面 / 空中 / 花盆 / 莲叶 / 水生 / 南瓜壳），死法用 `PLANT_DIE_REPLACE`
  （不跑亡语、不播 Gulp），解决「种在花盆莲叶上炸完只剩载体」的问题。特效名单与清格
  名单由 `tests/test_doom_blast_v205.py` 交叉校验，新增变种只补一边会直接红。
- **猫蒲（猫尾草）升级植物收口（v206）**：猫蒲（紫卡 `PlantCatTail`）此前 `gridMask`
  只有 `0x0C`（GROUND|WATER），缺 LILYPAD / POT 位，导致 `pb_can_place()` 在
  「莲叶格」上把它判掉（cond 被改写成 `LILYPAD`），反而种不进莲叶。现改成 `0x6C`
  （与它的三个变体 `PlantCatTailTP / PlantCatTailZ / PlantCattailMagic` 一致），
  让它能落莲叶格。逻辑侧新增「升级植物 → 底座名单」表 `pb_upgrade_bases()`：
  猫蒲只能种在**莲叶（`PlantLilyPad`）或豌豆莲叶（`PlantPeaLilyPad`）**上，没有对应
  底座直接拒绝（`return 0`，即「不能直接种、只能种在特定植物上」）；种下后用
  `PLANT_DIE_REPLACE` 把那张底座清掉，实现「替换掉莲叶」。其余紫卡（忧郁菇 / 机枪豌豆
  / 吸金磁）本工程目前仍可落空地，用户只点名收口猫蒲，故不牵连。名单与行为由
  `tests/test_cattail_upgrade_v206.py` 校验（含变体 gridMask 不被改坏、底座植物真实存在）。
- **生存模式断点续玩（v194，源码层改动、尚未真机验证）**：战斗世界 `Game` 做分块稀疏二进制快照（`survival_ckpt.dat`，跟随玩家档案目录，`magic/版本/sizeof(Game)/校验和/原子写`）。每波清空、每轮回选卡各写一个存档点；主动按 START 退出再补一份「精确快照」（半波僵尸、子弹、计时都保留），失败 / 通关 / 重开清档。下次在生存页选中该关会弹「继续上次 / 重新开始」，继续时保留阵形、阳光、割草机、墓碑、卡片冷却、波次与无尽轮次。仅覆盖生存模式；出怪波表本身仍是按原版规则近似重建（每轮 10 波 / 每 5 波一旗 / 无尽每轮出怪数 ×1.15），非逐波还原。已知限制：MapChange 类运行时地图覆盖与部分波次事件 latch 不进档。
- 僵尸「亡灵线」在 v190 对齐杂交版：法师三兄弟 / 骷髅 / 骷髅小鬼免疫全部负面效果
  （`unUseBuffFlags = -1`，每帧兜底清理 + 魅惑/吹飞/弹射的施加端判定）；死灵法师
  三兄弟每 10 秒施法一次（N 召两只骷髅、B 给身后友军 x1.5 血 / x1.2 体型、
  G 给 3x3 友军回 20% 上限血）；四种僵尸陆地首次死亡留专属坑洞，30 秒两阶段塌陷后
  原地满血复活（铲子铲坑立刻塌完），坑洞占格禁种且不可被啃。
  见 [V190 记录](docs-开发日志/V190_NECROMANCER_SKELETON_20261110.md)。
- 最新交付为 v89（2026-11-05 20:07，43,175,091 B）；包内 `APP_VER/VERSION=01.00`
  与 `01-目标` §4 的 `0.01` 存在**待确认偏差**，由维护者决定改包还是改目标，不由文档整理代决。

## 参考入口

- 性能与渲染基线：`docs/渲染性能基线.md`（历史快照）
- 非前院地图专题：`docs/audit_ch5_10_maps_20261105.md`（历史快照）
- 人工烘焙保护区与全量重烘焙回放：[handle_bake/README.md](handle_bake/README.md)
- 手写补充表全文与恢复：[手写补充表.md](手写补充表.md)
- 目录职责与归档映射：`docs-开发日志/目录结构.md`（历史快照）
