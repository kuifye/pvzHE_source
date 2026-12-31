# 工具入口与目录边界

**禁止重跑植物表生成器**（2026-11-07 项目纪律）

`gen_all_plants.py` / `gen_original_plants.py` 已退役到 `tools/_deprecated/`
并加了硬退出保护。它们会整块重写 `native/src/orig/td_plant.h` 与
`td_plant_unlocks.h` 的标记块，把已手工修正的植物数据覆盖回旧的
`plant_attrs.json derive` 值（例如向日葵女王 `fireInterval` 变回 0、
v116/v117 弹种引用丢失）。**植物表现为手工维护的正式源码**，改数值请直接
编辑头文件，查原版数值去 `PVZ_Hybrid/pvz_src_decompiled/pvz_src/` 的 C# 类默认
与 `plant_attrs.json` 的 `comps`。`tools/catalog.json` 里这两个脚本的「用法」
条目已失效，不要照抄执行。详见 `tools/_deprecated/README.md`。


统一入口：`python tools/pvz.py --help`。历史补丁不属于构建流程，不要按版本号重放。

> **文档口径（2026-11-05 统一）**：本文只写工具入口、目录边界与维护约束。
> 工具数量、测试文件数、源码/资产规模等**所有数字**看
> [../docs/现状数据-自动采集.md](../docs/现状数据-自动采集.md)（脚本生成，勿手抄）；
> 逐功能状态看 [../docs/功能实现状态矩阵.md](../docs/功能实现状态矩阵.md)；
> 现状总述看 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md) §0。
> 维护规则的权威版是 [AGENTS.md](AGENTS.md)，本文与之冲突时以 AGENTS.md 为准。

## 目录

| 位置 | 职责 |
|---|---|
| `pvztool/formats/` | PCK、Godot RES、纹理和图集清单解析 |
| `pvztool/animation/` | 动画提取、PNG 编译、事件表、审计和预览 |
| `pvztool/tests/` | 工具迁移和可配置路径的回归测试 |
| `host_probe/` | C 主机行为探针 |
| 根目录的九个薄兼容入口 | 保持旧脚本调用和模块导入；实现以包内模块为准 |
| `../archive/legacy_scripts/` | 111 个历史源码/文档修改脚本，保留原文，不自动执行 |
| `../archive/snapshots/` | 旧工具快照 |
| `../research/scripts/` | 十个研究探针，输出路径和依赖需逐个核实 |
| `pvztool/status_snapshot.py` | 采集工程现状数值，生成 `../docs/现状数据-自动采集.md`（11-05 新增） |
| `pvztool/animation/zombie_handmade.py` | 僵尸手工素材层 `extract / check / restore`（11-05 新增，`build.sh` 前置调用 `check`；素材层现位于 `handle_bake/zombie_handmade/`） |
| `pvztool/animation/bake_zombie_sprites.py` | 全量烘焙；输出指向正式源时受手工层保护（`--allow-index-rebuild` 放行），见 [`../handle_bake/README.md`](../handle_bake/README.md) |
| `catalog.json` | 静态清单：角色、摘要、导入、引用位置、I/O 表达式、替代入口、待核实状态。**2026-11-05 21:40 已重生成**（`python tools/pvz.py inventory`；Windows 遇 git dubious ownership 时加 `GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=safe.directory GIT_CONFIG_VALUE_0=*`） |
| `migration.json` | 原路径、新路径、分类证据和迁移前 SHA256 |

其余保留在根目录的脚本**尚未全部审定为正式工具**。清单中 `retained-tool-needs-further-review` 是明确待办，不因无人导入而删除。清单不执行脚本；文本引用不是实际调用证明，I/O 表达式也不是已求值的输入输出路径。

## 小 VPK 与外置游戏素材

默认 VPK 仅包含程序与 LiveArea 安装资源。游戏图片和字体统一经
`rendering/asset_path.c` 查找外置数据包；分页还可从 PNG 容器读取。
CMake 从同一份资源清单生成 `external_assets.tsv`，`native/build.sh` 将它传给
`native/package_data.py --app-assets-manifest`，避免漏掉原来内嵌的字体或 UI。
兼容构建可显式设置 `PVZ_EMBED_GAME_ASSETS=ON`。

已有瘦身发布目录可用 `pvztool.external_release` 迁移内嵌素材，并保留其调色板结果。
新 VPK 必须与新数据包同时部署；安装说明随数据包提供。

## PSV 数据包瘦身

`pvztool.release_slim` 从已通过资源审计的发布目录创建隔离的瘦身版，保留源素材。
动画页的调色板转换受透明边缘和合成颜色误差限制，变化明显的页面保留原图。
`--pack-pages` 将分页合并以减少内存卡簇浪费，必须配合 `--eboot` 指定包含
`animation/sprite_pack.c` 的新程序。首次切换时按发布包安装说明移除旧素材目录，保留玩家存档。

```sh
PYTHONPATH=tools OMP_NUM_THREADS=1 python3 -m pvztool.release_slim \
  --source /path/to/audited-release --output /path/to/new-compact-release \
  --pack-pages --eboot /path/to/new/eboot.bin
python3 native/pc/test_sprite_pack.py /path/to/new-compact-release
```

## 动画命令

```sh
python tools/pvz.py animation extract --help
python tools/pvz.py animation bake --help
python tools/pvz.py animation catalog --help
python tools/pvz.py animation audit --help
python tools/pvz.py animation preview --help
```

单角色可复现转换入口（从 PCK 到源 manifest/精灵条，再到目标精灵条和完整 Clip 事件表）：

```sh
python tools/pvz.py animation sample ZombieNormal --pck /path/to/game.pck --out work/sample-normal
```

原始切片运行时及其专用转换、预览工具已移至 `Q:\pvzHE_PSV_OLD\animate-slice-runtime-20261104`，不再是当前工具入口。

咖啡豆化灰剪辑（`plants_anim/Coffeebean/Crumble__partNNN.png`）**不走这套批量烘焙**：
Coffeebean 在 `work/` 里没有任何批次来源，页只能直接写进正式源，所以单独给了一个
可重跑入口（`*.png` 被 .gitignore 忽略，重拉仓库后要靠它重建）。

```sh
python3 tools/bake_coffeebean_crumble.py                          # Coffeebean，只补缺失页（幂等）
python3 tools/bake_coffeebean_crumble.py --force                  # 全部重烘
python3 tools/bake_coffeebean_crumble.py --character SunGodBean   # 太阳神咖啡豆（7 页）
```

裁剪窗口复用 Idle 并集（Coffeebean cell 44x126 / SunGodBean 128x128）；密度不写死，
按磁盘 Idle 页页高反算 scale（两株的 Idle 页分别出自 WORLD_SCALE 与 legacy 128px
封顶两种口径，跟着各自 Idle 走才不会在切换时缩放跳变）；脚本自带「重烘 Idle 首帧
与磁盘页逐像素比对」的自检，参数一旦漂移就拒绝写盘。
原理与「为什么不会被管线吞掉」见根目录 `V139_COFFEE_CRUMBLE_20261108.md`，
太阳神咖啡豆那一段见 `V140_SUNGOD_CRUMBLE_20261108.md`。

输出目录须为新目录或空目录。不会清空已有目录，且拒绝输出到源码、原版资源及其父目录。`build.json` 记录输入 PCK 路径/大小/修改时间（不是内容哈希）、源 manifest 哈希、产物哈希和命令；`compiled/` 中包含编译后的 PNG、护甲条和 Clip 元数据。此入口是现有 PNG 后端的隔离样例，不是完整游戏重建，也不是尚未实现的组件动画后端。

正式全量烘焙可显式指定：`--source`、`--assets-out`、`--data-header`、`--catalog-header`、`--recipes`、`--definitions`。它会生成资源和指定数据头，不应当指定手写源码作为输出。不加参数时沿用工程默认目标。

资源包默认取项目本地游戏目录，也可设置 `PVZ_PCK`；命令行 `--pck` 优先。共享默认值在 `pvztool/paths.py`，不要在新增模块里写死盘符或服务器路径。

## 清单、研究与验证

```sh
python tools/pvz.py inventory
python tools/pvz.py research
python tools/pvz.py research dump_dancer.py
PYTHONPATH=tools python3 -m unittest discover -s tools/pvztool/tests
python tools/test_animation_parts.py
sh tools/host_probe/check_animation.sh

# 11-05 新增：现状采集 + 僵尸手工素材层
PYTHONPATH=tools python3 -m pvztool.status_snapshot
PYTHONPATH=tools python3 -m pvztool.animation.zombie_handmade check
PYTHONPATH=tools python3 -m pvztool.animation.zombie_handmade restore   # 默认 dry-run
```

研究命令只在显式指定脚本时运行，可能依赖反编译源码并写入固定临时路径；迁移不等于这些探针已在当前环境验证。归档脚本没有统一运行入口。

> **回归现状（2026-11-05，构建机实测）**：`unittest discover` 跑 62 项、**10 条 error**，
> 全部是 host C 探针编译失败（新 `native/src/zen/` 模块的 include 路径未同步到探针编译命令）。
> Windows 本机另因缺 Pillow 出现 import error，属环境差异，以构建机结果为准。
> 旧的「62 OK (skipped=30)」记录已不成立，见
> [../docs/功能实现状态矩阵.md](../docs/功能实现状态矩阵.md) §六。

## 维护约束

- 功能进入已有模块；不新增 `fix_vXXb.py` 或按文本替换手写 C 的生产步骤。
- 新入口必须说明输入、输出、副作用、来源和验证边界。
- 公共解析逻辑在 `formats/`；各渲染后端不得复制一份独立解析规则。
- 游戏数据转写仍需注明源配置/C#消费逻辑；静态扫描不能代替语义核实。
- 默认输出使用 `work/`；生产资源和生成头需要明确的专用命令。
- 旧入口保持兼容；移除兼容层必须先检查代码调用、Shell、文档和外部使用记录。

## 植物动画渲染管线（锚点 / 发射点 / 状态页，v161 → V162D）

植物 PNG 烘焙后丢失「根茎在哪」「子弹从哪出」，由 `gen_plant_muzzle.py`
（stage 中间表）→ `gen_plant_anchor.py`（C 侧合成表）补回，`battle_render.c` /
`battle_plants.c` 查表消费。四个坐标系、字段字典、诊断图读法、排障与变更纪律见
[../docs/植物动画锚点与发射点管线操作手册.md](../docs/植物动画锚点与发射点管线操作手册.md)
（**现行操作口径**；`docs/植物锚点与发射点-v161.md` 是推导与证据的历史快照）。

最小复现（需要 Python 3.12 + Pillow、本地 pck；默认 `python` 3.13 无 Pillow）：

```sh
PY="C:/Users/58330/AppData/Local/Programs/Python/Python312/python.exe"
mkdir -p work/anchor-rebuild
$PY tools/gen_plant_muzzle.py --only PlantCabbagepult \
    --out work/anchor-rebuild/muzzle.h --report work/anchor-rebuild/muzzle.json
$PY tools/gen_plant_anchor.py \
    --out work/anchor-rebuild/anchor.h --report work/anchor-rebuild/anchor.json
$PY tools/render_plant_anchors.py PlantCabbagepult --out work/anchor-rebuild/preview
```

**两个生成器不带 `--out` 时会直接覆盖 `native/src/battle/` 下的正式头文件**，
调试一律先输出到 `work/`。C 侧只 include `plant_anchor_catalog.h`；
`plant_muzzle_catalog.h` 是 61 株的中间产物（缺 `anchor_dx`），不要 include；两张表的
`muzzle` 现在都是「相对格心」成品值，C 侧不要再自己加 `sprite.offset`。

> v162（2026-11-09）：`gen_plant_anchor.py` 与 `gen_plant_world_size.py` 曾各用一套
> catalog 索引，导致 125 株有 Idle 页却没拿到锚点修正。现在严格匹配优先、失败时
> 用入库的 `assets-src/plant_canvas_source.json` 做等比兜底，覆盖率 212 → 275 株；
> `battle_render.c::draw_plants()` 同时改为行主序。审计命令与完整口径见手册 §13。
>
> V162C（2026-11-09）：发射点**按父子链分别换算**——`followSlotId` 补 `sprite.offset`，
> Head / 纯父链不补。v162 对所有株统一补，把豌豆射手 `(+29,-16)` 算成 `(-10,-56)`，
> 这就是「连豌豆射手发射点也不对」的原因。report 新增 `coord_frame` / `offset_applied`
> / `muzzle_stage` 便于排障；见手册 §3.5 / §14。

### 状态替代页（V162D）

同一批烘焙还丢过**多段状态剪辑**，由 `tools/bake_plant_state_clips.py` 统一补回：
12 株护盾壳的前后两层（补 6 株 `IdleBack` 与 3 株动作 `Back` 页）、7 门手动炮的
`Rest`（空膛）/ `Charge`（上膛）、8 株土豆雷的 `Ready`（土里）/ `Rise`（出土）。
它们是「由玩法状态长期决定的待机替代页」，**不是** `PlantVisualAction` 的一次性动作；
语义、原版剪辑真值、运行时判据见手册 §15。

```sh
$PY tools/bake_plant_state_clips.py --out work/plant-state-v1               # 只写隔离目录
$PY tools/bake_plant_state_clips.py --out work/plant-state-v1 --install      # 确认后入库
$PY tools/bake_plant_state_clips.py --out work/plant-state-v1 --install-only # 只装已有试跑件
$PY tools/bake_plant_state_clips.py --out work/mine-only --group mine        # 单组重烘
```

> **两个坑**：① 输出故意叫 `state_catalog.json`，别改名回 `catalog.json` ——
> `gen_plant_world_size.py` / `render_plant_anchors.py` 会扫 `work/**/catalog.json`
> 当源画布，同名会污染别的植物尺寸表；② `plant_world_size_catalog.h` 本轮**不重跑**
> （会改动 43 株历史快照），新页与 `Idle` 同画布就不需要重算尺寸表。
>
> C 侧只 include 生成头 `plant_state_catalog.h`，且必须排在 `plant_sprite.h` 之后
> （依赖 `PlantStateClip` 与回退开关 `PLANT_STATE_ENABLE`；开关定义在 `plant_sprite.h`，
> 生成头只引用不重复定义）。护盾前后层是资源 + 绘制次序改动，回退时**先还原**
> `work/plant-state-v6/backup/` 的 60 页旧资源再改 split 名单，顺序见手册 §15.6。

### 核弹菇爆炸演出（V173）

毁灭菇系的爆炸**不是一张动画**：pck 的 `DoomShroomExplosion.scn` 是 6 组
`GPUParticles2D`（Stem / Base / Top / Top2..4）+ 一个 `Doom` 拟声字 `Sprite2D`，
三张 PNG 都是**单个粒子**的贴图。关键结构：

| 素材 | 真实语义 |
|---|---|
| `DoomShroomExplosionBase.png` 471×85 | **3 帧 × 157×85，连续播放**（碗状云边扩散）；不是三个并排粒子 |
| `DoomShroomExplosionStem.png` 136×229 | 紫柱，单帧 |
| `DoomShroomExplosionTop.png` 147×157 | 单个云团，单帧；云顶靠多实例叠 |
| `Doom.png` / `HypnoDoom.png` | 「轰隆!!」/「魅惑!」漫画拟声字；后者属于**毁灭诱惑菇**，不是毁灭菇变体 |

屏幕演出真值来自 `ExplodeComponent.cs:466-472`：5 株全部
`screenColorBlinkUse=True` → `FullScreenColorBlink(DarkSlateBlue #483D8B, 0.5, rise=false)`，
外加 `CameraShake(force=5, interval=0.05, time=4)`。

PC 复现探针（与 C 侧常量逐行对齐，只出图、不写正式资源）：

```sh
$PY tools/render_doom_show_probe.py --out work/doom-show-v4
```

产物 `show_timeline.png` / `layers.png` / `curves.png` / `single_t0.22.png`。
C 侧入口在 `battle_render.c` 的 `draw_impacts()` kind 20..24 与
`draw_doom_screen_fx()`；`-DDOOM_SHOW_ENABLE=0` 可整体退回 v166 的三层静态贴图。
语义、时间轴与限制见手册 §16。

#### 舞台化重做（V174，现行口径）

V174 按「一格 75×88、弹坑底心为原点」重排，并把演出抽成**四张图一套**，
换图即可复用给别的核弹：

| 贴图 | 要求 |
|---|---|
| `base` | 471×85 = 3 帧 ×157×85 横向 |
| `stem` | 蘑菇柱，单帧 |
| `cloud` | 单朵云团，单帧 |
| `text` | 漫画拟声字（脚本按 alpha bbox 定位，不依赖固定边距） |

```sh
$PY tools/render_doom_cloud_stage.py --out work/doom-cloud-v174
```

输出 `frames/cloud_%04d.png`（60 张透明一体 PNG，360×470，锚点 180,420）、
`cloud_sheet.png`、`cloud_preview.gif/.mp4`、`annotated.png`、`stage_report.json`。
C 侧 `DOOM_ART[5]` 与 `DOOM_CLOUDS[17]` 已与该脚本逐项核对一致；
`-DDOOM_CLOUD_COUNT=11` 可在真机掉帧时减云。详见手册 §16.8。

### 炮弹 / 地雷落点爆炸（V179）

手动炮（玉米/寒冰/南瓜/土豆/花瓶）和地雷（土豆雷/全息/樱桃雷）的落点是
**三层拼接**：碎块粒子 + 贴地痕迹（`Mashed` / `BlastMark`）+ 拟声字
（`唏噗!!` / `嘭!!`）。素材在 `assets-src/effects/explosion/`（13 张）。

```sh
$PY tools/render_explode_probe.py --out work/explosion-v179 --anim
```

输出 `explode_timeline.png`（6 种 × 5 时刻）、`explode_layers.png`（kind 33
分层）、`mine_explode.gif`。C 侧 `EXPLODE_ART[6]` 与该脚本常量逐项一致。

**坑**：`CobCannonPopcorn.png`（140×30 = 5 帧 ×28×30）这类是**单个碎块**的
多帧贴图，不是整团爆炸的展开过程 —— 整张居中画只会得到一根竖条，必须按
实例铺开（见手册 §19.3）。

从 pck 重新提取这 13 张（换版本时用）：

```sh
PCK="//192.168.3.10/NAS/.../植物大战僵尸杂交版发布版0.30.0.Csharp.pck"
$PY tools/ctex_dump.py --pck "$PCK" --outdir <dir> --filter CobCannonPopcorn
```
详见手册 §19。

### 僵尸护甲拆层重烘（V182）

`anime_extract.ARMOR_LAYER_NAMES` 只认 `anim_cone / anim_bucket /
anim_screendoor / axe`，其余护甲层（橄榄球盔、矿工安全帽、梯子…）会被烘进
body，导致「打不爆 / 磁力吸不走 / 没有掉落精灵」。本工具重烘：

```sh
$PY tools/bake_armor_split.py                      # 试烘到临时目录
$PY tools/bake_armor_split.py --only ZombieFootball,ZombieLadder
$PY tools/bake_armor_split.py --write              # 落正式资源 + 表头
```

* 护甲定义来自各僵尸 `ArmorData.res` 的 `fliterAllDictionary`（不猜名字）；
* 种类（`helmet` / `blackhelmet` / `hardhat` / `ladder` …）靠「该层媒体图 vs
  各 `Kind` 的 stage0」像素比对选出；
* 同一 canvas 下重出 body（drop 掉护甲层）+ `__armor_<kind>_stage0..2`，
  两道路径都要过：几何自检（和不含 drop 的重渲比）+ 合成回归（body+armor
  应还原原图）；
* `--write` 会先把原 body 备份到 `work/armor_split/backup/<folder>/`。

**顺序**：必须在 `bake_zombie_sprites.py` 之后跑（自检要读 body 条）。
`native/assets/game/zombies/` 不入库，换机器要重跑这两步。详见手册 §22。

### 僵尸头碎片（掉头演出）

`tools/extract_zombie_heads.py` 会导出 `<Folder>__head.png` 到 `assets-src/zombie_heads/`，
并生成 `native/src/animation/zombie_head_data.h`（bbox 表）。

**注意**：运行时读的是 `assets/game/zombie_heads/`。`CMakeLists.txt` 的 VPK 侧会
glob `assets-src`，但 `package_data.py` 的数据包通路必须显式登记（V183 补），
否则包里没有这个目录 —— 表现为「除普通僵尸外，死亡都不掉头」。

```sh
$PY tools/extract_zombie_heads.py --source work/anime_out   # 重新导出
cp -f assets-src/zombie_heads/*.png native/assets/game/zombie_heads/
```

`package_data.py` 会自动在 `native/assets/game/zombie_heads` 缺失时回退到
`assets-src/zombie_heads`，所以 clone 后不拷也能打包。详见手册 §23.1。

## 组件动画运行时准备

只读检查导出帧/切片、全局图集映射、事件及 raster composite 引用：

```sh
python tools/pvz.py animation component-audit ZombieNormal --out work/animation-runtime-prep/new-run/ZombieNormal.audit.json
```

输出文件须为新文件；不会烘焙 PNG 或修改生产资源。审计策略与尚待确认的帧端点见 [准备记录](../docs/animate-runtime-preparation.md)。

## 植物动画样例

普通豌豆射手的身体 `BodyIdle` 和第 8 层跟随的头部 `HeadIdle` 来自原始 PCK。
以下命令写入新的独立目录，生成供游戏使用的四帧 PNG 页及电脑审阅图，
不会覆盖源码或正式资源。需先安装 Pillow 并准备原作 PCK。

```sh
PYTHONPATH=tools python -m pvztool.animation.bake_plant_sample --pck /path/to/game.pck --out work/plant-idle-sample
python native/package_data.py --zombies-dir /path/to/zombie/png --plants-dir work/plant-idle-sample/plants_anim --output-dir work/plant-test-pack
```

游戏复用动画时间线和 PNG 分页缓存，未提供植物页时回退静态图。样例仅包括
普通豌豆射手待机；射击、其他植物及 PSV 性能/外观仍需实现或实机验证。

射击动作审阅图（只渲染原始 `HeadFire` 和 `BodyIdle`，不包含弹丸和状态切换）：

```sh
PYTHONPATH=tools python -m pvztool.animation.preview_plant_fire --pck /path/to/game.pck --out work/plant-fire-preview
```

输出目录必须为空，含透明 PNG 精灵条、正常和慢速 GIF。原作组件设置射击头部
3 倍速；GIF 的帧间隔受 10 毫秒精度限制，正常预览为近似速度。

单节点植物的多个动作审阅（按原始场景默认图层可见性绘制）：

```sh
PYTHONPATH=tools python -m pvztool.animation.preview_plant_clips Gloompult --clips Idle,Fire,Attack --speeds Idle=1,Fire=4,Attack=0.75 --pck /path/to/game.pck --out work/gloompult-preview
```

输出透明 PNG 精灵条与 GIF，目录必须为空。GIF 仅展示动画片段，不模拟状态切换、
弹丸或特效；播放速度从组件配置取样，实际游戏可受时间倍率与增益影响。

## 单节点植物待机批量候选

```sh
PYTHONPATH=tools python -m pvztool.animation.bake_plant_batch --pck /path/to/game.pck --definitions native/src/orig/td_plant.h --out work/plant-idle-batch
```

该命令只读取 PCK 和植物定义，将单节点场景的 Idle 动作输出为四帧 PNG 页、
`catalog.json`、`pending.json` 和生成的 `plant_idle_catalog.h`，不修改 C 源码或
正式数据包。多节点和不能识别的场景会出现在 `pending.json`。明确核对后，
将生成的头文件复制到 `native/src/animation/plant_idle_catalog.h` 并重新编译；
可用 `native/package_data.py --plants-dir work/plant-idle-batch/plants_anim`
生成包含这些图片的数据包。普通豌豆射手使用单独的双节点样例，需要将
`work/plant-idle-sample/plants_anim/PeaShooterSingle` 放入同一植物页目录。

这批仅包含待机，不能代表攻击、产阳光、休眠、成长、爆炸或死亡等状态已接入。
105 个单节点和豌豆射手的分页形状已检查；视觉一致性和 PSV 显存、性能仍待验证。

## 普通豌豆射手与忧郁投手攻击候选

将审阅过的待机和攻击透明条按各自的源舞台边界对齐，再生成候选 PNG 页：

```sh
PYTHONPATH=tools python -m pvztool.animation.compile_plant_actions --pea-idle work/plant-idle-sample --pea-fire "archive/实际动画表现/植物/普通豌豆射手_射击" --gloompult "archive/实际动画表现/植物/忧郁投手" --out work/plant-action-candidate
```

输出只包含这两种植物的候选页；须覆盖到独立的植物分页目录再打包。普通豌豆
射手使用原作第 12 帧射击事件、忧郁投手使用 Fire 第 13 帧和 Attack 第 10 帧，
按原作组件速度将动作起始点与现有玩法效果近似对齐。游戏逻辑仍负责发射与伤害；
当前同时发生多种攻击时按先开始的动作显示，切换过渡和真机表现尚未验证。

## PNG 分页包只读检查

```sh
PYTHONPATH=tools python -m pvztool.animation.audit_paged_assets --assets /path/to/PVZH/assets/game
```

检查僵尸 Clip 目录、植物待机目录及现有两类植物攻击动画引用的分页是否存在、PNG 是否可读取、单帧尺寸与分页是否一致且不超过 2048。另检查普通僵尸 Walk1 的铁门身体、前景手及路障/铁桶各损坏阶段叠加页是否存在且画布尺寸与身体一致。此检查不验证实际外观、锚点、其他动画的护甲覆盖层或运行时其他按需构造路径。

## 实验性二维图集打包

```sh
PYTHONPATH=tools python -m pvztool.animation.pack_sprite_atlas --assets /path/to/PVZH/assets/game --clip zombies/ZombieNormal/ZombieNormal_Walk1.png --out work/atlas-normal-walk1
```

输出必须是新目录，默认使用 1024×1024 图集，可通过 `--size` 调整。该工具记录每帧裁剪偏移并在黑白背景上逐像素检查重建结果；目前试接普通僵尸 Walk1、Eat、Death1 和普通巨人 Walk、Smash、Death；每条动画的 `frames.bin` 与所有 `atlas_*.png` 放在数据包的 `assets/game/atlas/<角色_动画>/`，启动时读取元数据。缺失时回退四帧分页；其他动画暂不使用图集。PVA2 元数据包含各 PNG 的校验值，启动时会校验实验图集；不匹配时回退分页。不要混用不同生成批次的文件。早先 PVA1 候选包与对应旧 VPK 只用于该次测试。

## 主菜单参考素材

PSV 主菜单采用本地 `pvz原版、杂交版github代码参考/projects/PythonPlantsVsZombies-master/resources/graphics/Screen/` 中的 `MainMenu.png`、`Adventure_0.png`、`Adventure_1.png`，分别放入 `native/assets/game/menu/main_menu.png`、`adventure_0.png`、`adventure_1.png` 并打入 VPK。背景裁切及冒险按钮位置参考该工程 `source/state/mainmenu.py`；僵尸展示和退出为 PSV 附加入口。参考工程和图片属于本地素材，Git 克隆后需自行准备，勿误认为已由仓库提供。

## 植物攻击片段批量候选

```sh
PYTHONPATH=tools python -m pvztool.animation.bake_plant_attacks --pck /path/to/game.pck --out work/plant-attacks-candidate
```

按原始 `fire` / `attack` 帧事件选择单节点动画片段，统一待机和动作画布并生成四帧 PNG 页、`catalog.json` 和 `pending.json`。输出为待审阅候选：事件帧不证明组件播放速度、状态机或动作选择已正确；多节点、无事件和超大画布单独列入待处理。生成文件不会自动接入游戏或覆盖数据包。


## 多节点植物待机候选

生成到不存在的独立目录，绝不自动覆盖正式资源或修改 C 目录表：

```sh
PYTHONPATH=tools python3 -m pvztool.animation.bake_plant_multinode --definitions native/src/orig/td_plant.h --out work/multinode-candidate-unique
```

可添加 `--plants PlantWildPea,PlantSplitPea` 限定角色。输出包含四帧 PNG 分页、逐帧预览条、`catalog.json` 与无法处理的 `pending.json`。脚本只处理同资源、同长度的待机循环，以及直接跟随图层或场景中位于背后的子节点；图层顺序、跟随和可见性仍需与原作画面复核。单节点、资源关系不支持或缺少挂点会报告为待处理。候选不自动接入游戏。对具备唯一明确 fire 事件且节点关系受支持的角色，同时输出 Fire 页，并与 Idle 共用画布；多头独立攻击和多事件动作尚需单独处理。


植物解锁数据可用 `PYTHONPATH=tools python3 -m pvztool.export_plant_unlocks --pck <原版.pck> --output native/src/orig/td_plant_unlocks.h` 从原始初始存档与主线关卡奖励重新提取。每关完成记录追加在现有进度文件中，旧存档首次加载时按最远关卡迁移；旧文件不能区分过去是否通过作弊跳关。选卡中的植物全开调试开关不修改保存的实际解锁。


主线卡雨配置可用 `PYTHONPATH=tools python3 -m pvztool.export_rain_config --pck <原版.pck> --output native/src/orig/td_rain_config.h` 从原作提取；当前数据包含 Level3_5 的完整 14 项及各自权重、场上数量阈值和倍率。`rain_rules.c` 实现原始 Spawn 的权重与抽取规则，`python3 tools/pvztool/tests/test_rain_rules.py` 可在主机上核验。规则已接入主线 3-5 的战斗计时器和临时卡选中／放置；下落和交互仍需 PSV 实机对照。只在配置的全部植物已移植且类型为 Default 时启用；其他卡雨配置不降级为普通选卡。


主线传送带数据可用 `PYTHONPATH=tools python3 -m pvztool.export_conveyor_config --pck <原版.pck> --output native/src/orig/td_conveyor_config.h` 重新提取。覆盖 26 个关卡的初始卡池、优先序列和大波次新增卡池。`conveyor_rules.c` 包含原作发卡间隔、队列、权重选取与波次追加逻辑，现已接入可完整识别植物且不含波次追加事件的默认传送带关卡；其余关卡保留未实现提示，波次追加尚未连接。主机测试：`PYTHONPATH=tools python3 tools/pvztool/tests/test_conveyor_rules.py`。

### 禅境花园动画（V185）

禅境的花盆和成株本来就走战场那套 `plant_render_draw()`（同一张尺寸表、
同一份待机页），只有**工具动画**和**幼苗**要单独的条带。旧条带不旋转、按
中心枢轴合成，于是浇水壶不倾斜、留声机喇叭飞出去、花盆上下分离。

```sh
$PY tools/export_zen_reanim_v2.py     # 重烘 native/assets/game/zen_v2/
$PY tools/verify_zen_v2.py            # 条带 ↔ scene_zen.c 常量一致性校验
```

* 数据源：原版 `Resources/reanim/ZenGarden_{wateringcan,fertilizer,phonograph,sprout,bugspray}.reanim`
  + `Pot.reanim`，解析/合成在 `tools/zen_reanim_lib.py`（只读原版资源）；
* 三条必须照抄的语义：缺省字段承袭前一帧、**枢轴是图像左上角**、
  `kx/ky` 是角度且两轴可不等（花瓣是真斜切）；
* 帧窗口取 `SetFramesForLayer`：浇水 0..16 / 金壶 17..33、施肥 0..30、
  留声机 0..36、幼苗 10+8+21+21（出土/开花/带花待机/无花待机）；
* `spec.json` 记录每条的画布、原点、fps 与 `rate`（留声机 fps30 但 rate=20，
  金壶 rate=8），`scene_zen.c` 的工具表按它填 `dx/dy/ox/oy`。

**幼苗两版**：带花瓣的必然是金盏菊，无花瓣的可能是任何植物
（原版 `DrawPottedPlant` 只在 `SEED_MARIGOLD` 时用带花变化）。

### 常驻音效清单（V193 补充）

`tools/gen_sfx_pcm.py` 的 `RESIDENT` 就是要常驻内存的音效白名单。**pck 里有资源
不等于能用** —— 没进清单的名字 `audio_sfx_play()` 会静默忽略，很容易误判成
「这个音效缺失」。`ZombieEnteringWater` 就因此在 v191~v192 被 `PlantWater` 顶了两版。

```sh
$PY tools/gen_sfx_pcm.py            # 重建 sfx.pcm + sfx_pcm_table.h（需 ffmpeg）
```

* 加名字时顺手在 `COOLDOWN` 里配一个重复抑制窗口（同帧多只触发的音，200ms 起）；
* 重跑后 **`sfx.pcm` 必须重新打包**：`audio_sfx.c` 会校验 `SFX_PCM_BYTES`
  与实际文件长度，不一致就整组音效静默。

### 僵尸头碎片尺寸（V186）

旧 `extract_zombie_heads.py` 用 `sy = ZSPR.ref_h / ZSPR.world_h` 缩头，把「世界刻度」
当成了「页面刻度」——身体页是按各僵尸自己的烘焙比例出的，头图却多缩了一次，
所以头普遍偏小、还因为「缩小再放大」发虚。实测各僵尸的偏差并不统一（0.32~0.75）。

```sh
$PY tools/rebuild_zombie_heads.py            # 只报告
$PY tools/rebuild_zombie_heads.py --write    # 落盘头图 + 重算 bbox 表头
```

* 正确比例 `k = 烘焙页单帧画布宽 / 美术页单帧画布宽`（同一 clip 对比，逐 clip 取中位）；
* 交叉校验：`ZombieNormal` 美术头 48px × 0.905 = **43.4px**，正好等于
  `zombie_sprites_data.h` 里 `ZSPR.part` 的头部宽度 43.4；
* 118 只全部重算（k 0.83~1.41，中位 0.91），bbox 同步 ×k；
* 同时写 `assets-src/zombie_heads/`（源）与 `native/assets/game/zombie_heads/`（打包用）；
* `ZombieNormal__head_{mustache,grossout*}` 没有独立美术源，按 `k/旧sy` 重采样。

### 护甲掉落的「底边比例」表（V189）

护甲条是整帧画布，护甲只占上半截：掉落时若让画布底边贴地，路障会悬空、
梯子会埋进土里。`gen_armor_art_table.py` 按 kind 统计护甲像素的
`bbox_bottom / 页高`，生成 `native/src/animation/zombie_armor_art.h`：

```sh
$PY tools/gen_armor_art_table.py            # 只打印
$PY tools/gen_armor_art_table.py --write    # 重生成表头
```

* 产三列：`cx/cy` = 护甲 bbox 中心（掉落自转的支点）、`bottom` = bbox 底边（落地对齐）；
* 只统计 **Walk** 条（运行时 `zombie_armor_sprite_info()` 固定取 ZS_WALK，
  拿 Eat/Dig 的姿势测会把安全帽算成 0.15 而不是 0.5）；
* 比例与缩放无关，素材重烘不用重算，但**换过护甲条后要重跑**；
* 表里没有的 kind 在 C 侧回落 0.45。

### 植物场景真值（影子 / 出膛点，V190）

```sh
$PY tools/dump_plant_scene.py PlantThreePeater     # 单株节点树
$PY tools/dump_plant_scene.py --all                # 影子 y 分布
$PY tools/dump_plant_scene.py --shadow-table       # 非主流株明细
```

读的是 pck 里 `.../Character/Plant/<章>/<角色>/Scene/TowerDefensePlant<角色>.scn`
（Godot PackedScene 二进制）。三个关键节点：

* `ShadowSprite.position` —— 影子画在哪，相对**根 = 格中心**；
  主流值 `y=30`（336 株里 246 株），即相对 `cell_bottom` 是 −12 世界单位，
  正好是 `battle_shadow.h` 的 `CHAR_SHADOW_PLANT_DY(-12 屏幕像素)`；
  花盆/睡莲族是 47~54，地雷/海藻族是 0；
* `Marker2D` —— 出膛点（`gen_plant_muzzle.py` 的输入）；
* `<角色>.position` —— 精灵画布锚点。

**解析坑**：name/type 是 names 索引带 `0x40000` 高位，要 `& 0xFFFF`；
prop 的 key 是**直接**下标；根节点 `parent = -1` 也带 `0x40000000` 位，
必须先判 −1 再取低 30 位，否则拿到 1073741823 直接越界。

### 泳池水效：水线 + 入水水花（V192）

```sh
$PY tools/bake_pool_effects.py            # 报告
$PY tools/bake_pool_effects.py --write    # 烘到 native/assets/game/effects/pool/
$PY tools/bake_pool_effects.py --verify   # C 常量 ↔ 素材一致性
```

* 源：pck 的 `Anime/Character/Zombie/WaterLine`（4 帧 foam 带）与
  `Anime/Effect/Splash`（40 帧 @54fps 水花）；切片几何走全局图集 manifest；
* 输出 `waterline`（62×18，1 页）、`splash`（107×76，10 页），4 帧一页；
* `--verify` 从 `battle_internal.h` 读 `WATERLINE_* / WATER_SPLASH_*` 比对，
  对不上就 FAIL —— 改素材忘了改常量时，症状是位置整段偏掉但不报错；
* effects 组在 `package_data.py` 里是 `rglob('*.png')`，新目录自动进包，
  但**必须重跑打包**才会上设备。
