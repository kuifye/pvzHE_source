#!/usr/bin/env python3
"""v367 校验：UI 壳常驻 RAM（启动阶段解像素、进场景只上传）。

盯住的是六件事：
  1. 清单是生成物、唯一、字典序、没有 % 模式串；
  2. 清单和源码不漂移 —— 白名单场景里每一条真实 PNG 字面量都在表里；
  3. asset_load_png_impl 在读盘/解码之前就问 RAM 副本；
  4. RAM 副本的装载排在 decoded_page_cache_reset() 之后
     （png_sprite_cache_init → decoded_page_cache_reset 会把表清空，
      早装等于白装）；
  5. 主循环不再盲轮转预热商店/图鉴（那是 v366 的卡顿源）；
  6. ui: 键在两种 cache 策略下都拿最高保留级。

用法：python3 tools/check_v367_ui_shell.py
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
checks = []
failures = []


def check(name, cond, detail=""):
    checks.append(name)
    if not cond:
        failures.append("%s %s" % (name, detail))


def read(rel):
    with open(os.path.join(ROOT, rel), "rb") as f:
        return f.read().decode("utf-8", "replace")


MANIFEST = read("native/src/rendering/ui_shell_manifest.h")
CACHE_C = read("native/src/rendering/ui_shell_cache.c")
CACHE_H = read("native/src/rendering/ui_shell_cache.h")
ASSET = read("native/src/rendering/asset_path.c")
MAIN = read("native/src/main.c")
WORKSET = read("native/src/animation/png_workset.inc")
CMAKE = read("native/CMakeLists.txt")
GEN = read("tools/gen_ui_shell_manifest.py")

rows = re.findall(r'\{"([A-Z_]+)", "(app0:[^"]+)"\}', MANIFEST)
paths = [p for _, p in rows]

# ---------------------------------------------------------------- 1. 清单本体
check("1 manifest non-empty", len(rows) > 60, "rows=%d" % len(rows))
check("2 manifest paths unique", len(paths) == len(set(paths)),
      "%d/%d" % (len(set(paths)), len(paths)))
check("3 manifest sorted by path", paths == sorted(paths))
check("4 manifest has no % pattern", not any("%" in p for p in paths))
check("5 manifest generated header", "由 tools/gen_ui_shell_manifest.py 生成" in MANIFEST
      and "勿手改" in MANIFEST)
check("6 manifest count macro", "UI_SHELL_MANIFEST_COUNT" in MANIFEST)
check("7 manifest group order table", "UI_SHELL_GROUP_ORDER[UI_SHELL_GROUP_COUNT]" in MANIFEST)
group_counts = dict(re.findall(r"#define UI_SHELL_GROUP_([A-Z_]+)_COUNT (\d+)", MANIFEST))
total_macro = sum(int(v) for v in group_counts.values())
check("8 group counts add up to rows", total_macro == len(rows),
      "macro=%d rows=%d" % (total_macro, len(rows)))

# ------------------------------------------------------- 2. 清单与源码不漂移
SCAN = [
    ("native/src/scenes/scene_menu.c", "MENU"),
    ("native/src/scenes/scene_almanac.c", "ALMANAC"),
    ("native/src/scenes/scene_shop.c", "SHOP"),
    ("native/src/scenes/scene_zen.c", "ZEN"),
    ("native/src/scenes/scene_award.c", "AWARD"),
    ("native/src/scenes/scene_profiles.c", "PROFILES"),
    ("native/src/scenes/scene_achievements.c", "ACHIEVEMENTS"),
]
LITERAL = re.compile(r'"(app0:assets/game/[^"\\]+\.png)"')
MACRO_USE = re.compile(r'SHOP_ART_PATH\s*"([^"]+\.png)"')
exclude = set(re.findall(r'^    "(app0:[^"]+)",$', GEN, re.M))
missing = []
for rel, group in SCAN:
    text = read(rel)
    found = set(LITERAL.findall(text))
    for name in MACRO_USE.findall(text):
        found.add("app0:assets/game/shop/" + name)
    for app0 in found:
        if "%" in app0 or app0 in exclude:
            continue
        if not os.path.isfile(os.path.join(ROOT, "native", app0[5:])):
            continue
        if app0 not in paths:
            missing.append("%s(%s)" % (app0, group))
check("9 no drifted UI path", not missing, "缺 %d 条: %s" % (len(missing), missing[:4]))
check("10 shop macro expanded", "app0:assets/game/shop/DaveShopBG.png" in paths)
check("11 shared/battle art excluded", "app0:assets/game/pick/PacketNormal.png" not in paths
      and "app0:assets/game/pick/plant_cards_original.png" not in paths)

# --------------------------------------------------- 3. 资产加载先问 RAM 副本
impl = ASSET.split("asset_load_png_impl(const char *path,AssetLoadSample *sample){", 1)
check("12 impl found", len(impl) == 2)
body = impl[1][:1200] if len(impl) == 2 else ""
check("13 impl asks RAM copy first", "ui_shell_restore(path)" in body)
if "ui_shell_restore(path)" in body and "read_start=asset_diag_now" in body:
    check("14 restore before read/decode",
          body.index("ui_shell_restore(path)") < body.index("read_start=asset_diag_now"))
else:
    check("14 restore before read/decode", False, "锚点缺失")
check("15 restore labels diagnostic source", "ui_shell_ram" in ASSET)

# ------------------------------------------------- 4. 装载时机排在 reset 之后
enum_match = re.search(r"enum \{ (BOOT_PRE_[^}]+)\}", MAIN)
stages = [s.strip() for s in enum_match.group(1).split(",")] if enum_match else []
stages = [s.split("=")[0].strip() for s in stages if s.strip()]
check("16 boot stage enum", stages[:4] == ["BOOT_PRE_RENDER", "BOOT_PRE_ZSPRITE",
                                           "BOOT_PRE_APP", "BOOT_PRE_AUDIO"],
      str(stages))
check("17 ui shell stage before done",
      stages[-2:] == ["BOOT_PRE_UI_SHELL", "BOOT_PRE_DONE"], str(stages))
check("18 ui shell after cache reset",
      "BOOT_PRE_UI_SHELL" in stages and "BOOT_PRE_ZSPRITE" in stages and
      stages.index("BOOT_PRE_UI_SHELL") > stages.index("BOOT_PRE_ZSPRITE"))
check("19 stage machine case", "case BOOT_PRE_UI_SHELL:" in MAIN and
      "ui_shell_preload_step()" in MAIN)
check("20 stage logs summary", "ui_shell_log_summary()" in MAIN)
check("21 preload begin before logo loop",
      "ui_shell_preload_begin();" in MAIN and
      MAIN.index("ui_shell_preload_begin();") < MAIN.index("while (!boot_title_ready())"))

# reset 会清空 CPU 层：这点写进模块注释，防止以后有人把 begin 提到 ZSPRITE 之前
check("22 cache reset hazard documented",
      "decoded_page_cache_reset" in CACHE_C or "decoded_page_cache_reset" in CACHE_H
      or "reset" in CACHE_H)

# ------------------------------------------------------ 5. 不再盲轮转预热
check("23 no round-robin turn", "ui_prewarm_turn" not in MAIN)
prewarm_zone = MAIN[MAIN.find("int ui_prewarm_loaded = 0;"):]
prewarm_zone = prewarm_zone[:prewarm_zone.find("unsigned long long fixed_prepare_us")]
check("24 menu prewarm no shop", "shop_prewarm(" not in prewarm_zone)
check("25 menu prewarm no almanac", "almanac_prewarm_shell(" not in prewarm_zone)
check("26 menu prewarm keeps adventure", "menu_prewarm_adventure()" in prewarm_zone)

# ------------------------------------------------------------ 6. 保留优先级
prio = WORKSET.split("static int ws_priority_for(const char *key,int dynamic,int warm){", 1)
if len(prio) == 2:
    tail = prio[1][:400]
    check("27 ui keys pinned", 'if(!strncmp(key,"ui:",3))return 4;' in tail)
    check("28 pin before dynamic short-circuit",
          tail.index('"ui:"') < tail.index("if(!dynamic)return 0;"))
else:
    check("27 ui keys pinned", False, "ws_priority_for 未找到")
    check("28 pin before dynamic short-circuit", False, "ws_priority_for 未找到")

# --------------------------------------------------------------- 7. 接线完整
check("29 cmake lists module", "src/rendering/ui_shell_cache.c" in CMAKE)
check("30 key prefix namespaced", 'UI_SHELL_KEY_PREFIX "ui:"' in CACHE_C)
check("31 budget configurable", "ui_shell_mb.txt" in CACHE_C)
check("32 graceful fallback", "asset_load_png(entry->path)" in CACHE_C)
check("33 binary search lookup", "strcmp(path, UI_SHELL_MANIFEST[mid].path)" in CACHE_C)
check("34 generator has exclude list", "EXCLUDE = {" in GEN and "DaveIdleAtlas.png" in GEN)
check("35 restore returns caller-owned", "vita2d_free_texture(texture)" in CACHE_C)

# --------------------------------------------- 8. 生成物与生成器一致（复跑）
try:
    out = subprocess.run([sys.executable, os.path.join(ROOT, "tools/gen_ui_shell_manifest.py")],
                         capture_output=True, text=True, timeout=120)
    counted = re.search(r"TOTAL\s+(\d+)", out.stdout)
    check("36 generator reproduces count",
          bool(counted) and int(counted.group(1)) == len(rows),
          "gen=%s manifest=%d" % (counted.group(1) if counted else "?", len(rows)))
except Exception as exc:  # noqa: BLE001 - 生成器跑不起来本身就是失败
    check("36 generator reproduces count", False, str(exc))

print("v367 ui_shell: %d/%d checks passed" % (len(checks) - len(failures), len(checks)))
for line in failures:
    print("  FAIL", line)
sys.exit(1 if failures else 0)
