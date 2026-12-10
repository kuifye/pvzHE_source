#!/usr/bin/env python3
"""gen_mode_levels.py —— 生成小游戏/解谜/生存/挑战「模式选择 UI」的关卡名录。

数据来源：work/pck_extract/Asset/Config/Level/TowerDefense/ 下的关卡 json。
产物：native/src/orig/td_mode_levels.h

【重要】本表只含 UI 展示用的页签名、分类名、关卡中文名与分组区间，
不含波次/阳光/卡槽/地图等任何战斗数据，也不参与 battle 逻辑。
模式玩法尚未移植，UI 里所有关卡都是「暂未开放」占位。

用法：python3 tools/gen_mode_levels.py
"""

if __name__ == '__main__':
    raise SystemExit('已停用批量关卡生成：现有数据包含手工调整，禁止覆盖。')
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LEVEL_ROOT = os.path.join(ROOT, "work", "pck_extract", "Asset", "Config", "Level", "TowerDefense")
OUT = os.path.join(ROOT, "native", "src", "orig", "td_mode_levels.h")

# (页签名, [(分类名, 相对目录, 名字处理器)])
TABS = [
    ("小游戏", [("AUTO", "MiniGames")]),
    ("解谜", [
        ("砸罐子", "Vase"),
        ("我是僵尸", "IZM"),
        ("我是僵尸·进阶", "IZM2"),
        ("有奖竞猜", "Quiz"),
    ]),
    ("生存", [
        ("生存模式", "Survival"),
        ("射击模式", "Shooting"),
        ("沙盒", "Sandbox"),
    ]),
    ("挑战", [
        ("黄金挑战", "Challenge/Gold"),
        ("钻石挑战", "Challenge/Diamond"),
        ("杂交公园", "HybridPark"),
    ]),
]

# 反编译资源里残留的本地化 key，UI 上替换成可读中文
KEYMAP = {
    "PLAYERS_MORDEN_LEVEL_NAME": "我是僵尸",
    "PLAYERS_MORDEN_IZM2_LEVEL_NAME": "我是僵尸·进阶",
    "PLAYERS_MORDEN_IZM2_NIGHT_LEVEL_NAME": "我是僵尸·夜晚",
    "PLAYERS_MORDEN_IZM2_BACKYARD_LEVEL_NAME": "我是僵尸·后院",
    "PLAYERS_MORDEN_IZM2_BACKYARD_NIGHT_LEVEL_NAME": "我是僵尸·后院夜",
    "CHALLENGE_LEVEL_NAME_": "黄金挑战",
    "CHALLENGE_LEVEL_DIALMONDNAME_": "钻石挑战",
}


def natural_key(s):
    return [int(t) if t.isdigit() else t.lower() for t in re.split(r"(\d+)", s)]


def display_name(raw, k, group):
    """把资源里的 LevelName 变成 UI 上可区分的一行文字。"""
    s = KEYMAP.get(raw, raw) or ""
    key_hit = raw in KEYMAP
    if not s or s.startswith("PLAYERS_") or s.startswith("CHALLENGE_") or re.fullmatch(r"[A-Z0-9_]+", s):
        s = group
        key_hit = True
    if "{LevelNumber}" in s or "{levelNumber}" in s:
        # 例如「植物僵尸 - {LevelNumber}」→「植物僵尸 1」
        s = s.replace("{LevelNumber}", str(k)).replace("{levelNumber}", str(k))
        return re.sub(r"\s*[-－]\s*(\d+)\s*$", r" \1", s).strip()
    s = re.sub(r"\s*[-－]\s*\d+\s*$", "", s).strip()
    # 本地化 key / 与分类同名的，追加序号避免整页重名
    if key_hit or s == group or not s:
        s = "%s %d" % (s or group, k)
    return s.strip() or group


def group_base(raw, fallback):
    """小游戏按「去掉 - {LevelNumber}」后的玩法名分组。"""
    s = str(raw or "").strip()
    s = KEYMAP.get(s, s)
    s = re.sub(r"\s*[-－]\s*\{?LevelNumber\}?\s*$", "", s, flags=re.I)
    s = re.sub(r"\s*[-－]\s*\d+\s*$", "", s)
    return s.strip() or fallback


def collect(subdir):
    """返回 [原始 LevelName]，按文件名自然排序（部分 json 带 UTF-8 BOM）。"""
    d = os.path.join(LEVEL_ROOT, subdir)
    out = []
    if not os.path.isdir(d):
        print("  WARN missing dir:", d)
        return out
    files = []
    for root, _dirs, names in os.walk(d):
        for fn in names:
            if fn.endswith(".json") and not fn.endswith("_D.json"):
                files.append(os.path.join(root, fn))
    files.sort(key=lambda p: natural_key(os.path.basename(p)))
    for path in files:
        try:
            with open(path, encoding="utf-8-sig") as f:
                j = json.load(f)
        except Exception as e:
            print("  WARN skip", os.path.basename(path), e)
            continue
        out.append(str(j.get("LevelName") or j.get("Name") or "").strip())
    return out


def build_tab(spec):
    """返回 (groups[(label,first,count)], levels[name...])"""
    groups, levels = [], []
    for label, subdir in spec:
        rows = collect(subdir)
        if not rows:
            continue
        if label == "AUTO":
            # 小游戏：按玩法名自动分桶，保持首次出现顺序
            buckets = {}
            for raw in rows:
                buckets.setdefault(group_base(raw, "其他"), []).append(raw)
            for key, raws in buckets.items():
                groups.append((key, len(levels), len(raws)))
                for k, raw in enumerate(raws, 1):
                    levels.append(display_name(raw, k, key))
        else:
            groups.append((label, len(levels), len(rows)))
            for k, raw in enumerate(rows, 1):
                levels.append(display_name(raw, k, label))
    return groups, levels


def cstr(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def emit():
    tabs = [build_tab(spec) for _label, spec in TABS]
    lines = [
        "/* 自动生成，勿手改 —— 由 tools/gen_mode_levels.py 从 pck 关卡 json 生成",
        " * 用途：模式选择 UI 的页签 / 分类 / 关卡名（仅展示，不含战斗数据）。",
        " * 模式玩法尚未移植，界面里所有关卡均为「暂未开放」占位。",
        " */",
        "#ifndef TD_MODE_LEVELS_H",
        "#define TD_MODE_LEVELS_H",
        "",
        "typedef struct { const char *label; int first; int count; } ModeGroupInfo;",
        "typedef struct {",
        "    const char *label;",
        "    const ModeGroupInfo *groups;",
        "    int group_count;",
        "    const char *const *levels;",
        "    int level_count;",
        "} ModeTabInfo;",
        "",
    ]
    for ti, ((label, _spec), (groups, levels)) in enumerate(zip(TABS, tabs)):
        lines.append("/* ---- %s : %d 关 / %d 分类 ---- */" % (label, len(levels), len(groups)))
        lines.append("static const char *const MODE_LEVELS_TAB%d[] = {" % ti)
        for n in levels:
            lines.append("    %s," % cstr(n))
        lines.append("};")
        lines.append("static const ModeGroupInfo MODE_GROUPS_TAB%d[] = {" % ti)
        for g, first, count in groups:
            lines.append("    { %s, %d, %d }," % (cstr(g), first, count))
        lines.append("};")
        lines.append("")
    lines += [
        "static const ModeTabInfo MODE_TABS[] = {",
    ]
    for ti, ((label, _spec), (groups, levels)) in enumerate(zip(TABS, tabs)):
        lines.append("    { %s, MODE_GROUPS_TAB%d, %d, MODE_LEVELS_TAB%d, %d }," %
                     (cstr(label), ti, len(groups), ti, len(levels)))
    lines += [
        "};",
        "#define MODE_TAB_COUNT ((int)(sizeof(MODE_TABS)/sizeof(MODE_TABS[0])))",
        "",
        "#endif /* TD_MODE_LEVELS_H */",
        "",
    ]
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("written:", OUT)
    for (label, _spec), (groups, levels) in zip(TABS, tabs):
        print("  %-6s %3d 关 / %2d 分类 %s" %
              (label, len(levels), len(groups),
               ", ".join("%s(%d)" % (g, c) for g, _f, c in groups[:6])))


if __name__ == "__main__":
    emit()
