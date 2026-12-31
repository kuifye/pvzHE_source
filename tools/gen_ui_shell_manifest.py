#!/usr/bin/env python3
"""v367：生成 UI 壳清单（native/src/rendering/ui_shell_manifest.h）。

口径：清单里只放「进界面必画、且加载后不再变」的 PNG。运行时由
ui_shell_cache.c 在启动加载阶段把它们解成像素存进 RAM（decoded_page_cache），
进场景时只做一次 create_texture + memcpy 上传，不再走 ux0 读盘和 PNG inflate。

清单来源两路：
  1. 白名单源文件里的 "app0:assets/game/..." 字面量（后者被抓进 drif，checker 会报）
  2. 目录 glob（给 achievements/profiles/zen 这类按文件名拼路径的装载器兜底）

排除：
  · 含 '%' 的模式串（不是真实路径）
  · EXCLUDE 里的共享层/战斗常驻资源（shared_texture 与 BART 已经常驻显存，
    再存一份 RAM 副本只是白占内存）

用法：python3 tools/gen_ui_shell_manifest.py [-c generate]
不带 -c 时只打印摘要，不落盘。
"""
import argparse
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "native/src/rendering/ui_shell_manifest.h")

# 组顺序 = 启动装载顺序，也是玩家最可能先看到的顺序。
SCAN = [
    ("MENU", ["native/src/scenes/scene_menu.c"]),
    ("ALMANAC", ["native/src/scenes/scene_almanac.c"]),
    ("SHOP", ["native/src/scenes/scene_shop.c"]),
    ("ZEN", ["native/src/scenes/scene_zen.c"]),
    ("AWARD", ["native/src/scenes/scene_award.c"]),
    ("PROFILES", ["native/src/scenes/scene_profiles.c"]),
    ("ACHIEVEMENTS", ["native/src/scenes/scene_achievements.c"]),
]

# 目录 glob：装载器按文件名拼路径的资源，字面量扫不到。
DIR_GLOBS = [
    ("PROFILES", "native/assets/game/menu/profile_dialog_*.png"),
    ("ACHIEVEMENTS", "native/assets/game/achievements/*.png"),
    ("ZEN", "native/assets/game/zen/icons/*.png"),
    ("ZEN", "native/assets/game/zen/bg/*.png"),
]

# 宏前缀：源码里写成 SHOP_ART_PATH "DaveShopBG.png"。
MACRO_PREFIX = {"SHOP": ("SHOP_ART_PATH", "app0:assets/game/shop/")}

# 共享层 / 战斗常驻：已经不重复解码，存 RAM 副本无收益。
EXCLUDE = {
    "app0:assets/game/pick/plant_cards_original.png",
    "app0:assets/game/pick/PacketNormal.png",
    "app0:assets/game/pick/BattleSunBar.png",
    "app0:assets/game/pick/BattleShovel.png",
    "app0:assets/game/pick/BattleCardSlot.png",
    "app0:assets/game/shop/shop_icons.png",
    "app0:assets/game/shop/DaveIdleAtlas.png",
    "app0:assets/game/effects/pause/pause_panel.png",
    "app0:assets/game/menu/main_menu.png",
}

LITERAL = re.compile(r'"(app0:assets/game/[^"\\]+\.png)"')
MACRO_USE = re.compile(r'(SHOP_ART_PATH)\s*"([^"]+\.png)"')


def rel_to_app0(rel):
    return "app0:" + rel.replace(os.sep, "/")


def scan_file(group, rel_path):
    path = os.path.join(ROOT, rel_path)
    if not os.path.isfile(path):
        return []
    text = open(path, "rb").read().decode("utf-8", "replace")
    found = [m.group(1) for m in LITERAL.finditer(text)]
    if group in MACRO_PREFIX:
        macro, prefix = MACRO_PREFIX[group]
        for m in MACRO_USE.finditer(text):
            if m.group(1) == macro:
                found.append(prefix + m.group(2))
    return found


def scan_glob(group, pattern):
    base = os.path.join(ROOT, "native")
    hits = []
    for full in glob.glob(os.path.join(ROOT, pattern)):
        rel = os.path.relpath(full, base).replace(os.sep, "/")
        hits.append("app0:" + rel)
    return hits


def build():
    groups = {}
    for group, sources in SCAN:
        bucket = groups.setdefault(group, set())
        for src in sources:
            bucket.update(scan_file(group, src))
    for group, pattern in DIR_GLOBS:
        groups.setdefault(group, set()).update(scan_glob(group, pattern))

    order = [g for g, _ in SCAN]
    # 同一张图可能被多个场景用到（如 Achievements_pedestal_press.png 既是主菜单
    # 按钮也是成就页装饰）。表里只能留一条，归到优先级最高（最靠前）的组，
    # 这样它会尽早进 RAM，也不会破坏字典序唯一性。
    rank = {g: i for i, g in enumerate(order)}
    best = {}
    for group in order:
        for app0 in sorted(groups.get(group, ())):
            if "%" in app0 or app0 in EXCLUDE:
                continue
            local = app0[len("app0:"):] if app0.startswith("app0:") else app0
            full = os.path.join(ROOT, "native", local)
            if not os.path.isfile(full):
                continue
            if app0 not in best or rank[group] < rank[best[app0]]:
                best[app0] = group
    out = [(group, app0) for app0, group in best.items()]
    # 表体按 path 全局字典序，运行期二分查找；装载顺序另由 group 序驱动。
    out.sort(key=lambda e: e[1])
    return order, out


def emit(order, entries):
    lines = []
    lines.append("/* 由 tools/gen_ui_shell_manifest.py 生成，勿手改。")
    lines.append(" * v367：UI 壳清单。启动加载阶段把每条解成像素存进 RAM")
    lines.append(" * （decoded_page_cache），进场景只上传不再上解。")
    lines.append(" * 表体按 path 全局字典序，ui_shell_cache.c 用二分查找判定")
    lines.append(" * 「这张要不要走 RAM 副本」；装载顺序由 UI_SHELL_GROUP_ORDER 决定，")
    lines.append(" * 也就是玩家最可能先打开的顺序。 */")
    lines.append("#ifndef PVZ_UI_SHELL_MANIFEST_H")
    lines.append("#define PVZ_UI_SHELL_MANIFEST_H")
    lines.append("")
    lines.append("typedef struct { const char *group; const char *path; } UiShellEntry;")
    lines.append("")
    lines.append("static const UiShellEntry UI_SHELL_MANIFEST[] = {")
    for group, app0 in entries:
        lines.append('    {"%s", "%s"},' % (group, app0))
    lines.append("};")
    lines.append("")
    lines.append("#define UI_SHELL_MANIFEST_COUNT "
                 "(sizeof(UI_SHELL_MANIFEST) / sizeof(UI_SHELL_MANIFEST[0]))")
    lines.append("")
    lines.append("/* 装载顺序 = 组顺序，不是表顺序。 */")
    lines.append("#define UI_SHELL_GROUP_COUNT %d" % len(order))
    lines.append("static const char *const UI_SHELL_GROUP_ORDER[UI_SHELL_GROUP_COUNT] = {")
    lines.append("    " + ", ".join('"%s"' % g for g in order))
    lines.append("};")
    lines.append("")
    counts = [(group, sum(1 for g, _ in entries if g == group)) for group in order]
    for group, n in counts:
        lines.append("#define UI_SHELL_GROUP_%s_COUNT %d" % (group, n))
    lines.append("")
    lines.append("/* 与 UI_SHELL_GROUP_ORDER 同序，供运行期打印「每组装了几张」。 */")
    lines.append("static const int UI_SHELL_GROUP_EXPECTED[UI_SHELL_GROUP_COUNT] = {")
    lines.append("    " + ", ".join(str(n) for _, n in counts))
    lines.append("};")
    lines.append("")
    lines.append("#endif")
    lines.append("")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-c", "--command", default="check", choices=["check", "generate"])
    args = ap.parse_args()
    order, entries = build()
    if not entries:
        print("ERROR: 清单为空，扫描路径不对？", file=sys.stderr)
        return 1
    groups = {}
    for group, app0 in entries:
        groups.setdefault(group, []).append(app0)
    for group in order:
        print("%-13s %3d" % (group, len(groups.get(group, []))))
    print("%-13s %3d" % ("TOTAL", len(entries)))
    if args.command == "generate":
        text = emit(order, entries)
        with open(OUT, "wb") as f:
            f.write(text.replace("\r\n", "\n").encode("utf-8"))
        print("wrote %s (%d bytes)" % (os.path.relpath(OUT, ROOT), len(text)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
