# 禅境花园动画：原版 reanim 复现与现有实现差异

> 目的：浇水 / 幼苗 / 喇叭（留声机）/ 施肥 四条动画的权威来源与播放语义。
> 结论全部来自原版资源与源码，不引用工程里已有的 `native/assets/game/zen/**`。

## 1. 权威来源

| 内容 | 文件 |
| --- | --- |
| 动画数据 | `pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/Resources/reanim/ZenGarden_{wateringcan,fertilizer,phonograph,sprout,bugspray}.reanim` |
| 花盆 | `.../reanim/Pot.reanim`（REANIM_FLOWER_POT） |
| 播放逻辑 | `ports/PVZ-XPLAT-main/src/Lawn/ZenGarden.cpp`（`MouseDownWithFeedingTool` / `PlacePottedPlant` / `DrawPottedPlant`） |
| 播放器语义 | `src/Sexy.TodLib/Reanimator.cpp`（`DrawTrack` / `MatrixFromTransform` / `GetFramesForLayer` / `Update`） |

## 2. 三条必须先搞对的渲染语义

1. **缺省字段承袭前一帧**（`ReanimationFillInMissingData`，初值 x=y=skew=0、scale=1、frame=0、alpha=1、image=null）。
   每帧只写变化的字段，逐帧独立取默认值会把零件丢回原点。
2. **枢轴是图像左上角**。`DrawTrack` 里 `aMatrix = A * T(celW/2, celH/2)`，而 `BltMatrix` 的四边形以原点为中心，
   两者相消后 `p_out = A·p + (x,y)`，p ∈ [0,w]×[0,h]。按「画布中心 + x − w/2」当中心枢轴，零件必然被拆开。
3. **`kx`/`ky` 是角度，两轴可以不相等**（`MatrixFromTransform` 用 `DEG_TO_RAD`，带入 sin/cos）。
   相等时是纯旋转，不等时是真的斜切（幼苗花瓣 `kx=135, ky=-44.9`，只按 kx 转会把花瓣甩飞）。

## 3. 四条动画的规格

| 动画 | 图层（SetFramesForLayer） | 帧窗口 | fps | 原版播放速率 | 循环 | 生成位置 |
| --- | --- | --- | --- | --- | --- | --- |
| 浇水（普通壶） | `anim_water` | 0..16（17帧） | 20 | 20 | PLAY_ONCE_AND_HOLD | `plant.mX+32, plant.mY` |
| 浇水（金壶/区域） | `anim_water_area` | 17..33（17帧） | 20 | **8.0** | PLAY_ONCE_AND_HOLD | 跟随鼠标 `x, y` |
| 施肥 | 整条（bag+seed） | 0..30（31帧） | 20 | 20 | PLAY_ONCE_AND_HOLD | `plant.mX, plant.mY` |
| 喇叭（留声机） | 整条 | 0..36（37帧） | 30 | **20** | REANIM_LOOP | `plant.mX+20, plant.mY+34` |
| 杀虫剂 | 整条 | 0..25（26帧） | 30 | 30 | PLAY_ONCE_AND_HOLD | `plant.mX+54, plant.mY` |

幼苗（`ZenGarden_sprout.reanim`，fps 12，共 60 帧，`anim_*` 全是无图的标记轨道）：

| 图层 | 帧窗口 | 用途 |
| --- | --- | --- |
| `anim_sprout` | 0..9（10帧） | 土块崩开 → 苗冒头（一次性） |
| `anim_flower` | 10..17（8帧） | 开花（一次性） |
| `anim_idle` | 18..38（**21** 帧） | 带花待机循环 |
| `anim_idle_noflower` | 39..59（21帧） | 无花待机循环（非万寿菊盆栽用这个） |

花盆 `Pot.reanim` 在禅境用的是 `anim_zengarden` 层（13..25，13 帧），水培用 `anim_waterplants`（26..38）。

`mAnimRate` 与帧数的关系（`Reanimation::Update`）：`mAnimTime += dt * rate / frameCount`，
即 **rate ≈ 每秒帧数**，整条播放时长 = `frameCount / rate`。所以留声机 37 帧 / 20 = 1.85s，
不是 37/30 = 1.23s；金壶 17 帧 / 8 = 2.125s（原版故意慢放，配合水花散开）。

## 4. 现有实现的具体错误（逐条对得上现象）

| # | 现象 | 原因 |
| --- | --- | --- |
| 1 | 浇水壶不倾斜、水花悬在壶嘴上方 | `tools/export_zen_reanim.py` 明确「不做旋转矩阵」，`kx/ky` 被丢弃 |
| 2 | 浇水播到一半壶变成金色 | 一条 reanim 被整体当 34 帧导出，0..16（普通）与 17..33（金壶）首尾相接；原版是两个图层、两种触发方式 |
| 3 | 金壶浇水速度不对 | `anim_water_area` 原版 `PlayReanim(..., 8.0f)`，按 20fps 播会快 2.5 倍 |
| 4 | 留声机喇叭、摇柄与木箱分离漂浮 | 中心枢轴（`cx = canvas/2 + x - w/2`）把 5 个零件各自偏移了半个自身尺寸 |
| 5 | 施肥袋被切掉一半、颗粒浮在画面右缘 | 固定 160×120 画布装不下倾倒姿态（实测包围盒 81×122），且颗粒同样因枢轴错位飞出去 |
| 6 | 幼苗花瓣过大、脱离茎顶 | 花瓣轨道是真的斜切（`kx=135, ky=-44.9`），只做 sx/sy 缩放不旋转就会放大并漂移 |
| 7 | 幼苗待机 20 帧、缺一档形态 | 取 (18,38) 得 20 帧，原版区间是 18..38 闭区间 21 帧；`anim_idle_noflower`(39..59) 完全没导出 |
| 8 | 花盆上下分离 | 同 #4；`Pot_top`(83×64 @7.2,13.3) 与 `Pot_bottom`(67×21 @13.6,53.5) 只有在左上枢轴下才咬合 |

## 5. 复现产物

- 渲染器：`work/zen_probe_20261110/zen_reanim.py`（解析 + 三段式复现 + 接触表）
- 烘焙器：`work/zen_probe_20261110/export_zen_v2.py` → `native/assets/game/zen2c/`
  （`<key>__partNNN.png` 4 帧一页，沿用 `png_sprite_page` 约定；`spec.json` 记录 canvas/origin/fps/rate/loop/锚点）
- 对照图：`cmp_wateringcan.png`、`cmp_fertilizer.png`、`cmp_phonograph.png`、`cmp_sprout_idle.png`
- 总览：`final_four_anims.png`

烘焙按 **1:1 原版像素**，运行时统一乘 `ZS`（544/600），与战场上植物的缩放口径一致。
`spec.json` 的 `origin` 是 reanim (0,0) 在帧画布内的位置；绘制时把 `origin * ZS` 对到
`(cell_left + dx*ZS, cell_top + dy*ZS)`，dx/dy 见第 3 节最后一列。

## 6. 已接入（V185）

`scene_zen.c`：

1. **条带表**：`FR_*` 改成 `SetFramesForLayer` 的窗口（浇水 17 / 金壶 17 /
   施肥 31 / 杀虫 26 / 留声机 37 / 幼苗 10+8+21+21），工具表 `s_tool_art`
   带 `frames / rate / dx,dy / ox,oy` 五组参数；
2. **播放速率**：`s_anim_frame = time * rate`，留声机 20（不是 fps 30）、
   金壶 8 —— 与 `ZenGarden.cpp` 的 `mAnimRate` / `PlayReanim(...,8.0f)` 对齐；
3. **锚点**：`zen_draw_strip_at()` 用「reanim 原点对原点」，工具落在
   格左上角 + `(dx,dy)` + `POT_SINK`；幼苗的扎根线（reanim y=71）对到土面；
4. **幼苗两版**：`zen_is_marigold()` 判 `SEED_MARIGOLD`；`s_sprout_t[]` 每株
   一根时钟走 `出土 → 开花(仅金盏菊) → 待机(带花/无花)`；进场景时存档里的
   老盆栽直接进待机，新种的从出土播起；
5. **复用战场资源**：花盆仍是 `PlantPot`、成株仍是 `plant_render_draw()`，
   禅境不再单独维护盆/植物的贴图；只有工具和幼苗是 zen 专有素材；
6. **状态机**（zen_model.c，与原版逐函数对应）：`GetPlantsNeed` 的
   浇水→施肥循环、FULL 阶段的虫剂/留声机随机需求、每小时的施肥冷却、
   跨天刷新、掉币面值都保持原样；本次只补了演出与音效：
   施肥 `PlantfoodApply` + 0.5 秒放大、浇水 `PlantWater`、满足需求 `Prize`。

打包：`native/CMakeLists.txt` 用 `file(GLOB)` 收 `assets/game/zen_v2/*.png`
（旧的 `zen/{tools,sprout,pot}` 不再进包，目录保留回滚）。
`tools/verify_zen_v2.py` 校验条带页数与 `scene_zen.c` 常量一致。

## 7. 仍未做

- 金壶（`wateringcan_area`）的**交互**没接：原版是花钱升级后用鼠标区域内浇水，
  条带已烘好，但场景还没有「金壶模式」；
- 盆土变深的 `Pot_top → IMAGE_REANIM_POT_TOP_DARK` 覆盖（原版
  `UpdatePlantEffectState` 在浇水/需求/开心时换图）还没做，需要再烘一版暗土；
- 夜间植物在主园「睡着」的 `mIsAsleep` 分支（不产币、不刷新需求）仍缺；
- 本机无 VitaSDK：只做了静态语法检查（MSVC `/Zs`）与 PC 合成预览，
  **没有整包编译、没有真机**。
