# native/ —— PvZ 杂交版 PS Vita 原生移植（路线 C）

**本文是 `native/` 的架构与操作说明（11-04 基线，2026-11-05 校正）**。
架构结论仍成立：单文件 `battle.c` 已拆成模块，动画从预烘精灵条换成
「PNG 分页图集 + 运行时缓存」，战斗 / 植物 / 僵尸 / 弹道数据链路保留。

> **文档口径（2026-11-05 统一）**：本文不再手抄行数、文件数、资产数与包体积 ——
> 所有数字看 [../docs/现状数据-自动采集.md](../docs/现状数据-自动采集.md)（脚本生成）；
> 逐功能完成度看 [../docs/功能实现状态矩阵.md](../docs/功能实现状态矩阵.md)；
> 现状总述看 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md) §0。
> 本文里 11-04 的「38 .c / 22,440 行 / 164 株植物 / 106 角色」等数值均已过时，保留仅作沿革说明。
>
> 真机由维护者多轮手动实机验证、主线无阻塞（2026-11-05 确认）；没有自动回传日志只是留档方式问题。
> 老版本文档（v2 / 2026-10-30「首个可玩里程碑」）描述的 6 株坚果系植物草坪循环早已被覆盖，
> 不要再按那份理解当前工程。

---

## 一句话（11-04 阶段描述，已完成）

草坪战斗 + 全部杂交版植物/僵尸数据已经能跑；当时的前沿是**把美术管线换成原作同款的逐帧 PNG 动画**
并把主菜单复刻成经典布局 —— 这两项在 11-05 均已完成，现行功能状态见
[../docs/功能实现状态矩阵.md](../docs/功能实现状态矩阵.md)。

---

## 当前能玩到什么（11-04 快照，已大幅扩充）

> ⚠️ 下面这份清单写于 11-04。商店 / 图鉴 / 禅境花园 / 模式选择、Ch5–10 非前院地图、
> 存档、原作植物补全等均为 11-05 新增或推进中，未列在此处。以矩阵为准。

- **主菜单**：经典原作布局（背景 + Adventure / Debug / Quit），方向键上下 + ✕ 确认，也支持触摸点选
- **关卡选择**：10 章 170 关，L/R 切章
- **选卡 → 战斗**：164 种植物（有立绘的）元数据驱动行为，199 种僵尸含独立外观
- **战斗系统**：多路出怪、波次驱动、小推车、阳光经济、6 槽位卡组、重开退出
- **三类弹道**：直线 / 抛射 / 追踪；近战 / AOE / 爆炸 / 护盾 / 漂浮
- **僵尸演出**：断肢掉头（半血掉臂 → 归零掉头 → 无头尸体倒地）、死亡动画、撑杆三段式、
  读报暴走、舞王召唤、巨人砸击（动画事件帧驱动）
- **动画**：僵尸 walk/eat/attack/death/run/jump/gasp/anger… 共 12 个状态槽，逐帧 PNG 播放

---

## 规模（不再手抄，统一自动采集）

| 项 | 去哪里看 |
|---|---|
| 源码 `.c` / `.h` 数量与总行数、各模块文件数 | [../docs/现状数据-自动采集.md](../docs/现状数据-自动采集.md) §1 |
| 植物 / 僵尸 / 投射物数据表行数 | 同上 §4 |
| 僵尸源图、植物分页、数据包页数 | 同上 §3 |
| VPK 大小、时间、SFO 字段 | 同上 §5 |
| 逐功能做到哪一步 | [../docs/功能实现状态矩阵.md](../docs/功能实现状态矩阵.md) |

刷新命令：`PYTHONPATH=tools python3 -m pvztool.status_snapshot`（工程根目录执行）。
11-04 的旧值（22,440 行 / 38 `.c` + 52 `.h`、164 株植物、106 角色 / 933 页植物动画、
8,795 分页 PNG / 391 MB、24 MB VPK）**均已变化**，不要再引用。

---

## 构建

**本地没有 Vita 工具链，必须在构建机 x99 上编。**

```sh
ssh <user>@<nas-host>
cd /mnt/nas/project/pvzHE_psv/native
bash ./build.sh          # 注意：build.sh 无可执行位，用 bash 调用
```

`build.sh` 做四件事：

1. `cmake -B ../vpk/build` + 编译（VitaSDK 默认 `/home/x99/misc/env/vitasdk`）
2. `check_plants_anim.py` —— 植物目录表声明的页必须都在正式源里，缺一页 `exit 1`
3. `pvztool.animation.zombie_handmade check` —— 手工变体贴图哈希 +
   索引契约（`ZS_COUNT=199` / `ZSCLIP 785` / `ZOMBIE_CLIP_COUNT=785`）+ catalog 缺源图
4. `python3 package_data.py --plants-dir ...` → 生成 `vpk/PVZH/`，再把 `pvzhyb.vpk` 拷到 `vpk/`

**⚠️ 两个产物要分别上机**：`pvzhyb.vpk` 是游戏本体，`vpk/PVZH/` 是外置动画数据包，
需整个目录放进 `ux0:data/PVZH/`。

> **订正**：旧文写「运行时按 `DATA_PACK_VERSION.txt` 校验」—— 全源码 grep 并无该字符串，
> 运行时**没有**数据包版本校验；只有 `scene_gallery.c` 查一个 `.anim` 是否存在来提示「数据包未安装」。
> `DATA_PACK_VERSION.txt` 只是 `package_data.py` 写出的标记文件。

---

## 代码结构

已从单文件 `battle.c` 重构为按职责分目录（`source-layout-migration.json` 记录了旧→新映射）：

| 目录 / 文件 | 职责 | 文件数 |
|---|---|---|
| `src/main.c` | 平台入口：vita2d 初始化、固定时间步、主循环、日志 | 1 |
| `src/app.c` / `src/app.h` | 应用层：场景状态机、资源生命周期、进度存档 | 2 |
| `src/battle/` | 战斗核心：植物/僵尸/子弹/波次/碰撞/索敌/伤害/渲染/动作/实体/几何/输入/世界，含 `battle_common.*` 共享 helper | 38 |
| `src/gameplay/` | 植物行为：`plant_behavior.c/h` 行为真值表与判定、`plant_behavior_overrides.h` 覆盖规则 | 3 |
| `src/animation/` | **动画子系统**：见下节 | 26 |
| `src/rendering/` | 渲染与 UI：`render.c` 贴图/精灵绘制、`ui.c` 界面 | 4 |
| `src/platform/` | 平台层：`input.c/h` 手柄 + 触摸 | 2 |
| `src/scenes/` | 场景：`scene_menu / scene_pick / scene_select` | 5 |
| `src/debug/` | 调试：`debug_cheat.c/h` 作弊开关 | 2 |
| `src/orig/` | 自动导出的原始数据表（`td_level.h`、`td_plant_meta.h`、`td_zombie.h` 等，**勿手改**） | 8 |

### `src/animation/` 明细

| 文件 | 职责 |
|---|---|
| `png_sprite_cache.c/h` | **运行时核心**：按页加载 PNG、LRU 缓存、预算控制（48 MiB / 256 项元数据） |
| `sprite_atlas.c/h` | 多页图集索引与页选择 |
| `texture_retire.c/h` | 纹理退休队列（8 项 · 4 MiB · 30 帧延迟释放，避免帧间抖动） |
| `sprite_draw_stats.c/h` | 绘制统计（页命中率/解码耗时采样） |
| `zombie_sprite.c/h` | 僵尸切片状态机（12 个 `ZS_*` 状态槽、部件绘制、护甲叠加） |
| `zombie_visual_profile.c/h` | 僵尸视觉档案库（体型/护甲/矿工/舞王附加层） |
| `zombie_clip_catalog.h` | clip 目录（28 KB，自动生成） |
| `zombie_sprites_data.h` | 僵尸精灵数据表（100 KB，**自动生成，勿手改**） |
| `zombie_disco_extra.h` / `zombie_digger_extra.h` | 舞王 / 矿工的额外 clip（补进 catalog） |
| `plant_sprite.c/h` | 植物 PNG 动画播放 |
| `plant_idle_catalog.h` / `plant_visual_action.c/h` | 植物 idle 目录 + 视觉动作 |
| `animation_clip.c/h` / `animation_data_path.c/h` | clip 描述与数据包路径解析 |

### 素材与打包

素材**已预烘进仓库**，构建时不再回读 `work/`：

- `assets/game/`：背景、植物图集、子弹图集、**僵尸未分页源图（`zombies/` 885 张）**、字体、菜单
- `generated/animate/`：143 组 `.anim` + `.json` + `atlas/page-*.png`

`assets/game/sun.png` 是**16 帧横条**（2048×128，每帧 128 见方），由
`tools/export_sun_sprite.py` 从原作动画 `Asset/Anime/Effect/Sun/Sun/Sun.res`
（61 帧 / 60fps 脉动循环）抽帧生成。**别再用 `SunBankMobile` 的计数器图标代替**
——那是 ~33px 的 UI 图标，放大后糊且带木框灰边，也不是掉在地上的阳光实体。

`package_data.py` 的规则（**改之前务必理解**）：

1. 遍历 `assets/game/zombies/**/*.png`，把路径喂进 catalog 查帧数
2. 命中 → 按 **4 帧一页**切成 `文件名__partNNN.png`，校验条宽能被帧数整除、单页 ≤ 2048px
3. 未命中 → **原样拷贝**（不切页）。当前有 27 张走这个分支：`_Fire` 演出帧 + 断肢碎片
   `ZombieNormal__arm.png` / `__head.png`
4. 护甲/盾/无小鬼层靠后缀归一化查父 clip：`__armor_*`、`__shield`、`__shield_front`、`__noimp`

> **⚠️ 缺页本来是静默的，现已堵住（11-05）。** `package_data.py` 只校验「已有文件的帧数一致」，
> **不校验「catalog 引用的文件是否都存在」**。少一张源图 → 数据包里就少一组分页 →
> 运行时该 clip 取不到，但打包照样成功。现在 `build.sh` 前置的 `zombie_handmade check`
> 会做反向校验并 `exit 1`，详见下方「资源自查」与
> [../handle_bake/zombie_handmade/README.md](../handle_bake/zombie_handmade/README.md)。

### 植物分页动画（`plants_anim/`，2026-11-05 定稿）

植物动画曾经**两处手工整理**：`work/release-current/plants_anim`（早期暂存，只有 15 页攻击）
和 `vpk/PVZH-plant-action-test/.../plants_anim`（手工并进攻击页的测试树）。两边互相覆盖过，
结果 `build.sh` 指向了那份只有 15 页的旧副本 —— **37 条攻击动画目录全部找不到贴图，
运行时静默回退到待机帧，表现为「所有植物都不攻击」**。现在改成固定路径 + 可重建。

**正式源**：`assets/game/plants_anim/`。**11-05 校正**：v89 补进 59 株原作植物后，
目录表已到 262 条 / 179 角色 / 0 问题；下面这段「106 角色 / 933 页」是 11-05 凌晨的快照，
现行页数与角色数一律看 [../docs/现状数据-自动采集.md](../docs/现状数据-自动采集.md) §3。
它**不入库**，因为可以重建：

```sh
cd /mnt/nas/project/pvzHE_psv
# 1. 待机（单节点场景，105 株）
PYTHONPATH=tools python3 -m pvztool.animation.bake_plant_batch \
    --definitions native/src/orig/td_plant.h --out work/gen-idle
# 2. 攻击（36 株；顺带产出与 Fire 共用画布的 Idle）
PYTHONPATH=tools python3 -m pvztool.animation.bake_plant_attacks --out work/gen-fire
# 3. 合并成正式源，并写出来源清单
python3 tools/gen_plants_anim.py
```

**手写补充表全文与恢复流程见 [`../手写补充表.md`](../手写补充表.md)，保护区规则见 [`../handle_bake/README.md`](../handle_bake/README.md)。**

**必须入库的有两类不可重建素材**：`assets-src/plants_anim_extras/`（植物多节点分页，
规模见自动采集）与 [../handle_bake/zombie_handmade/](../handle_bake/zombie_handmade/README.md)
（v76/v77 手工合并的 67 个僵尸变体目录 / 338 PNG / 手写表 / 合并索引快照）。
判断依据分别写进 `assets/game/plants_anim_provenance.json` 与
`handle_bake/zombie_handmade/MANIFEST.json`。两者同策略：可重建的不入库，不可重建的必须入库。

合并规则（`gen_plants_anim.py` 里三条，改之前想清楚）：

1. 只保留目录表真正引用的 106 个角色，不把 60 多个基础版植物也塞进包
2. **有攻击动画的角色整目录取自 attack bake** —— 它的 Idle 与 Fire 共用并集画布，
   混用两棵树会导致攻击瞬间整株缩放跳变（`plant_sprite.c` 用 `height / tex_height` 归一化）
3. 无攻击动画的角色取 idle bake（纯待机画布，构图更紧）

`build.sh` 打包前会跑 `tools/check_plants_anim.py`：**目录表声明什么，源里就必须有什么，
缺一页直接 exit 1**。这个反向校验正是当初缺的那一环（旧源跑它立刻报 99 处缺 Fire）。

**动作目录的 kind 不是剪辑名，是「运行时用哪个事件来问动画」**（`plant_visual_profile`
按 `(name, kind)` 匹配）。`battle_plants.c` 里射手开火和吐雾/近战分支问的都是
`PLANT_VISUAL_FIRE`，而 `PLANT_VISUAL_ATTACK` 目前只对 `PlantGloompult` 硬编码。
攻击烘焙产出的剪辑名却有两种：射手是 `Fire`，忧郁菇/地刺这类 AOE 是 `Attack`。
所以 `generate_plant_action_catalog.py` 对「只有 Attack 剪辑」的植物**把同一条登记到两个
kind 上**（当前 6 株：黄油忧郁菇、忧郁菇、窝瓜忧郁菇、章鱼忧郁菇、玉米地刺、地刺花盆），
两条路径才都能命中。共 49 条动作档案 = 37 条 Fire + 6×2 条 Attack。

**已知缺口（11-05 快照，v89 后已部分补齐，现行见矩阵）**：15 株没有待机动画（`PlantWildPea` 狂野机枪射手、`PlantSplitPea`、`PlantReCactus`、
`PlantIceSpearPea`、`PlantSunPeashooter`、`PlantSunflowerPea`、`PlantThreePeaterG`、
`PlantCatPumpkin`、`PlantRelife`、`PlantPumpkinFire`/`FireIce`/`Sun`、`PlantFireSnowPea`、
`PlantPeaShooterSingle`）。根因统一：**场景是多节点（2–4 层），而两个烘焙器只接收
`len(nodes)==1`**，资源本身齐全。补齐需要多节点合成（`follow_layer.follow_pose` 已具备
子层跟随语义），这是下一步的活。

---

## 资源自查（2026-11-05 起用统一命令）

`build.sh` 打包前会自动跑；手工改动资源后也可单独执行：

```sh
cd /mnt/nas/project/pvzHE_psv   # 或 /mnt/nas/project/pvzHE_psv
PYTHONPATH=tools python3 -m pvztool.animation.zombie_handmade check
python3 tools/check_plants_anim.py --plants-dir native/assets/game/plants_anim
PYTHONPATH=tools python3 -m pvztool.status_snapshot
```

第一条同时校验：338 张手工变体贴图与手写补充表的 sha256、
索引契约（`ZS_COUNT=199` / `ZSCLIP 785` / `ZOMBIE_CLIP_COUNT=785`）、
67 个手工目录存在性、以及 catalog 登记的 clip 是否有源图（期望 `catalog 缺源 0`）。
旧文里那段手写 heredoc 已废弃，逻辑收进工具并接进构建。

---

## 操作（战斗）

| 键 | 作用 |
|---|---|
| 方向键 | 移动格子光标 / 菜单上下 |
| L / R 扳机 | 左右切换种子卡 |
| ✕ | 种下手里那张卡 / 若光标附近有阳光则先收阳光 / 菜单确认；**加农炮瞄准态下 = 朝光标格开炮** |
| ○ | 收走屏幕上全部阳光；**手里有卡时 = 放下这张卡**；**加农炮瞄准态下 = 取消瞄准** |
| □ | 重开 |
| START | 退出 |

**卡片有「焦点」**（对齐原作 `ClearCursor`）：点卡片或按 L/R 只是把它拿在手里，
**种下的那一瞬间焦点就交出去**——想再种一株得重新点卡，不能连点草地一直种。
只有手里真的拿着卡时，草坪点击才优先种植；种子种不下去（该槽已占 / 阳光不够 /
这一行不能种）时，这一点按「空手点击」处理：先收阳光，再轮到加农炮。

**加农炮（玉米加农炮 / 毁灭 / 寒冰 / 南瓜 / 豌豆大炮）是手动开火**，对齐原作
`CannonComponent.mode="Marker"`：种下后先装填（常规 35s / 豌豆大炮 30s），
装填完成格子右上角出现绿点、装填中格子底部有黄色进度条。

两种手法都能开火：

1. **两段式**：点一下已装填的炮（或把光标移过去按 ✕）→ 炮身亮青框、顶部出现
   `CANNON READY`；再点想轰的草坪格（或移动光标按 ✕）→ 才发射。
2. **拖放**：按住那门炮不放，直接拖到目标格上松手 → 立刻发射；拖动过程中
   预览框跟着手指走，能看清打在哪一格。原地松手则只算选中，不浪费这一发。

再点这门炮 / 选卡 / 拿铲子 / ○ 可取消瞄准。瞄准准星按钮与贴图暂未做
（维护者明确可以先不做），用上面的高亮与提示条代替。

**种植同样支持拖放**：按住卡片拖到草坪上松手即种下，同样交出焦点；只点一下卡片、
再点格子也可以。

**加农炮与南瓜壳完全互斥**（维护者 00:3x 定案）：炮身上不能套壳，已经罩了壳的格子
也不能再种炮，两个方向都直接拒绝种植。两格炮的右半格算同一株，点右半格套壳一样被拒。
普通植物与南瓜壳的叠加不受影响（原作本职），先罩壳再种普通植物也会接管保护关系。
所以拿着保护卡点炮身 = 这一下种不下去 → 交出焦点 → **直接开炮**，
不会再出现「种了覆盖植物就点不动炮」（23:5x 反馈）的问题。

触摸屏同样可用（1920→960 映射）：点阳光收集、点卡片选卡、点格子种植、点菜单项、
点加农炮选炮、点目标格开炮，或按住拖动完成种植 / 开炮。

---

## 日志

真机 `ux0:data/PVZH/boot.log`：启动检查点 + 每 5 秒一行运行状态
（`t=..  sun=..  z=..  wave=..  state=..`），黑屏/卡死时看它。

---

## 调参常量

数值不再散落在各 `.c` 里，改平衡只动这两处：

**`src/battle/battle_internal.h` —— 战斗调参**

| 宏 | 值 | 含义 |
|---|---|---|
| `BUTTER_STUN_SEC` | `8.0f` | 黄油定身时长（原作 `BuffButter.time = 8.0`） |
| `FREEZE_SLOW_SEC` | `3.0f` | 冰冻**持续时长**（`z->slow` 是计时器，每帧减 dt） |
| `FREEZE_SLOW_MULT` | `0.45f` | 冰冻期间速度倍率（原来这 0.45f 在 3 处各写一遍） |
| `PROJECTILE_GRAVITY` | `2000.0f` | 抛射重力，**世界单位**；屏幕空间写 `S(PROJECTILE_GRAVITY)` |
| `SUN_POOL_MAX` | `32` | 阳光池容量 |
| `PACKET_POOL_MAX` | `8` | 草坪免费种子卡池容量 |
| `MAX_SEED_CARDS` | `8` | 一局最多持有卡数（选卡 7 + 免费卡 1） |
| `IMPACT_POOL_MAX` / `GLOOM_BURST_POOL_MAX` | `64` | 特效池 / 忧郁菇爆发池 |
| `SUN_BASE_VALUE` | `25` | 阳光外观基准：**缩放 = 阳光值 / 25** |
| `SUN_MAX_SCALE` | `2.0f` | 阳光外观缩放封顶（原作 `if(num>2f) num=2f`） |
| `SUN_POP_IN_START` / `SUN_POP_IN_SEC` | `0.25f` / `0.1f` | 出现时先 1/4 大小，0.1 秒放大到位 |
| `SUN_LIFETIME_SEC` / `SUN_FADE_SEC` | `12.0f` / `1.5f` | 阳光存在时长 / 末段淡出 |
| `SUN_VIS_SIZE` | `80.0f` | 1 倍阳光的贴图边长（世界单位） |
| `SUN_ANIM_FPS` | `16.0f` | 阳光脉动播放帧率（贴图 `SUN_FRAMES`=16 帧） |

**`src/battle/battle_render.h` —— UI 布局**（渲染与触摸命中共用，改一处两边同时生效）

| 宏 | 值 | 含义 |
|---|---|---|
| `CARD_X0` / `CARD_Y` | `140.0f` / `4.0f` | 种子卡栏起点 |
| `CARD_W` / `CARD_H` / `CARD_GAP` | `96.0f` / `40.0f` / `4.0f` | 单卡宽高与间距 |
| `SHOVEL_BTN_X/Y/S` | `906` / `50` / `44` | 铲子按钮位置与边长 |

> 注意 `MAX_SEED_CARDS`（卡槽上限）和 `PACKET_POOL_MAX`（草坪拾取物池）都是 8 但**语义不同**，
> 别合并成一个宏。

## 已知限制

1. **同步解码在主线程**：PNG 解码与绘制同帧，首次加载某页可能掉帧（基线文档已记录，未上真机验证）
2. **实验性图集后端已整体停用**（`zombie_sprite.c:64` 的 `#if 0`）：设备上残留的旧图集会覆盖
   正式 PNG 分页，未经素材校验不要重新启用；多图集 / 空帧推广仍是推进中项
3. `battle_plants.c` / `battle_zombies.c` 仍是 god function，未拆细（行数见自动采集）
4. `battle_plants.c` 里的 `fire_bullet` / `pj_lob` 已是死函数（重构遗留，编译器 `-Wunused-function` 在报）
5. 主菜单只启用 Adventure / Debug / Quit，Options / Help 素材已在但未接线

> 数值调参已集中，见下方「调参常量」。过去「黄油 8.0f / 重力 2000.0f / suns[32] / packets[8] /
> 卡片几何 96·40·4·140 全是裸字面量」的问题已在 11-04 处理完毕。

---

## 踩过的坑

1. `vita_create_vpk` 的 `FILE` 参数顺序是 **源 目的**。
2. 链 vita2d 必须带 `SceGxm_stub / SceIofilemgr_stub / SceCommonDialog_stub` 和 `z`。
3. `scePowerSetArmClock` → `scePowerSetArmClockFrequency`。
4. 这个 vita2d 版本没有 `vita2d_draw_circle`，要用 `vita2d_draw_fill_circle`。
5. 僵尸合成图网格是 **20 列 × 9 行（帧 168×134）**，按 150 切会把下一行切进来。
6. `build.sh` 在 SMB 共享上**没有可执行位**，直接 `./build.sh` 报「权限不够」，要用 `bash ./build.sh`。
7. `.gitignore` 第 21 行是 `/native/*`，但白名单已放开 `native/src/`、`native/CMakeLists.txt`、
   `native/build.sh`、`native/package_data.py`、`native/README.md` —— **源码是入库的**。
   旧文「整个 native 不进版本控制」已过时；真正风险是 16:08 之后的大量改动尚未提交检查点。

---

## 下一步（现行，以矩阵为准）

1. 打检查点：把在途的已修改 + 未跟踪改动提交，至少让新模块可回滚。
2. 修编译机回归里的 10 条 host C 探针编译失败（新 `zen/` 模块 include 路径未同步），
   再跑 62 项清零；Windows 本机的 Pillow 缺失属环境差异。
3. 确认 [../PVZ-PSV-01-目标.md](../PVZ-PSV-01-目标.md) §4 的 SFO 红线后，
   从同一批源码重出 VPK + `PVZH/` 数据包。
4. 收敛 `tools/` 根目录脚本（按 `tools/AGENTS.md` 应进 `pvztool/`；`catalog.json` 已于 11-05 21:40 重生成）。
5. 补 v89 原作植物的行为层 override，清理「本引擎还没有墓碑系统」这类过时注释
   （v74 已建 Grave 池）。
6. 音频已接入；小游戏页 58 关于 v130 完成源码接线（待构建与实机验证），解谜 / 生存页仍待排期。

> 逐项状态、代码证据与「推进中 / 部分可用 / 未开始」分类统一看
> [../docs/功能实现状态矩阵.md](../docs/功能实现状态矩阵.md)，本节不再另写一份清单。
