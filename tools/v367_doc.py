#!/usr/bin/env python3
"""v367 文档同步：功能矩阵新增一行 + §0 快照一句话。"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    return open(os.path.join(ROOT, rel), "rb").read().decode("utf-8")


def write(rel, text):
    with open(os.path.join(ROOT, rel), "wb") as f:
        f.write(text.encode("utf-8"))


MATRIX_ROW = (
    "| UI 界面壳预载（RAM 常驻） | 已可用（**v367 启动阶段解像素、进场景只上传**） | "
    "`rendering/ui_shell_cache.c/h`、`rendering/ui_shell_manifest.h`（生成）、"
    "`rendering/asset_path.c`、`main.c`、`tools/gen_ui_shell_manifest.py`、"
    "`tools/check_v367_ui_shell.py` | "
    "维护者 2026-12-14：「把各个 UI 里面的图片预热放到加载阶段，而不是选中了再预热对应的界面」+"
    "「不能常驻显存，要常驻内存」。"
    "① 清单：`gen_ui_shell_manifest.py` 扫 7 个 UI 场景源码的 PNG 字面量 + 目录 glob，产出 **119 条**"
    "（MENU 32 / ALMANAC 10 / SHOP 17 / ZEN 25 / AWARD 5 / PROFILES 14 / ACHIEVEMENTS 16），"
    "表体按 path 全局字典序（运行期二分查找），装载顺序由 `UI_SHELL_GROUP_ORDER` 决定"
    "（= 玩家最可能先打开的顺序）；跨场景共用的图只留一条、归到最靠前的组。"
    "共享层与战斗常驻资源（`PacketNormal` / `plant_cards_original` / `BattleSunBar` / `BattleShovel` / "
    "`BattleCardSlot` / `shop_icons` / `DaveIdleAtlas` / `pause_panel`）排除 —— 它们已经常驻显存，"
    "再存一份 RAM 副本没有收益。"
    "② 常驻的是**像素、不是显存**：启动阶段 `asset_load_png()` 解一张 → "
    "`decoded_page_cache_store(\"ui:<path>\")` → 立刻 `vita2d_free_texture`（显存峰值只多一张），"
    "进场景时 `asset_load_png_impl()` 开头问 `ui_shell_restore()`，命中就只 `create_texture` + "
    "`memcpy` 上传 —— 不读 ux0、不做 PNG inflate。各场景 `*_leave()` 照旧释放显存，"
    "所以显存峰值口径完全不变，多出来的只有 RAM（当前清单解码合计约 61 MiB）。"
    "③ 时序硬约束：`png_sprite_cache_init()` 会 `decoded_page_cache_reset()` 清空整个 CPU 层，"
    "所以阶段机新增的 `BOOT_PRE_UI_SHELL` 必须排在 `BOOT_PRE_ZSPRITE` 之后、`BOOT_PRE_DONE` 之前"
    "（提前装等于白装）。挂在加载条阶段而不是 LOGO 段，是因为 LOGO 两个全亮窗口合计不到 1 秒、"
    "119 张装不下；加载条本来就显示「正在加载」，让进度条封顶 96% 等一会儿比在 LOGO 掉帧诚实。"
    "④ 降级：`ux0:data/PVZH/ui_shell_mb.txt` 可调上限（默认 96 MiB）；逐条 `store` 被预算或 "
    "`decoded_page_cache` 的 48 MiB 空闲 RAM 保留线拒绝时只记账跳过，该条目自动退回原来的按需装载 —— "
    "装不完不会坏。"
    "⑤ 主循环删掉 v366 的商店/图鉴盲轮转预热（`ui_prewarm_turn`）—— 那正是「上下切高光偶尔顿一下」"
    "的来源；只保留「冒险目标关」的战斗美术预热（关卡数据相关，进不了静态清单）。"
    "⑥ 保留优先级：`png_workset.inc` 的 `ws_priority_for()` 在 `!dynamic` 短路**之前**给 `ui:` 键返回 4，"
    "两种 cache 策略下都不让动画页把它们挤掉。"
    "真机观测量：`boot.log` 的 `[v367] ui_shell store=M/119 failed=… skipped=… ram_mb=… elapsed_ms=…` "
    "＋每组 `stored=n/expect`，M 停在哪一组就知道预算/空闲 RAM 在哪断。"
    "代价：启动多解 119 张（真机一两秒级），换的是进任何界面不再当场解 PNG。"
    "校验 `tools/check_v367_ui_shell.py` 36 项（清单唯一/有序/无 % 模式、清单与源码零漂移、"
    "restore 必须在读盘之前、阶段顺序必须在 cache reset 之后、主循环不得再出现 shop/almanac 预热、"
    "`ui:` 键须在 dynamic 短路前拿最高保留级、生成器复跑条数一致）；变异测试：删一条清单 → 2 项红、"
    "预热换回商店 → 2 项红、摘掉 restore 分支 → 2 项红。 |"
)

rel = "docs/功能实现状态矩阵.md"
text = read(rel)
lines = text.split("\n")
anchor = [i for i, l in enumerate(lines) if l.startswith("| 启动过场（授权页")]
if len(anchor) != 1:
    raise SystemExit("matrix anchor matched %d" % len(anchor))
lines.insert(anchor[0] + 1, MATRIX_ROW)
write(rel, "\n".join(lines))
print("matrix row inserted at line", anchor[0] + 2)

rel = "PVZ-PSV-02-当前情况.md"
text = read(rel)
lines = text.split("\n")
anchor = [i for i, l in enumerate(lines) if l.startswith("功能面正并行推进，不是")]
if len(anchor) != 1:
    raise SystemExit("snapshot anchor matched %d" % len(anchor))
note = (
    "\n**v367（2026-12-14）**：UI 界面固定图改为启动阶段就解成像素存 RAM、进场景只上传"
    "（`native/src/rendering/ui_shell_cache.c`，119 条生成清单）；显存峰值口径不变，"
    "换掉的是 v366「菜单里盲轮转预热」造成的切高光顿挫。条目与数字见功能矩阵「UI 界面壳预载」。"
)
lines.insert(anchor[0] + 1, note)
write(rel, "\n".join(lines))
print("snapshot note inserted at line", anchor[0] + 2)
