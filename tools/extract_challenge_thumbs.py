#!/usr/bin/env python3
"""把杂交版挑战选关界面的关卡缩略图烘成一张图集 + 一张索引表。

背景
----
`scene_modes.c` 的 tab=3 是「挑战」页（黄金挑战 60 / 钻石挑战 84 / 杂交公园 3）。
小游戏与生存的卡片缩略图是「分组图标」（`mini%02d` / `surv%02d`），一个图标对应一大类；
而杂交版的挑战界面是**每个关卡一张照片式插图**，所以这里不走分组图标，直接按关卡取图。

素材来源（pck 内）
----------------
    Asset/Texture/GUI/TowerDefense/Level/Challenge/Gold/Challenge_LEVEL_A###.png
    Asset/Texture/GUI/TowerDefense/Level/Challenge/Diamond/Challenge_LEVEL_B###.png
原图 308x257，卡框里的缩略图位是 80x65（与 mini00.png 同尺寸），所以烘焙时降采样。

编号怎么对到关卡
--------------
关卡 json 名里带章号与小节号：
    黄金挑战   Challenge_Level<C>_<n>[D]        -> 图 A(3*(C-1)+n)
    钻石挑战   Challenge_Level_Diamond<C>_<n>   -> 图 B(6*(C-1)+n)
（已实测：A001=挑战1、A029=挑战2、A030=挑战3，即每章 3 关重新从挑战1 数起；
  Diamond 每章 6 关，同理。）

素材有缺章：Gold 缺第 11 章（A031~A033 不存在），Diamond 缺第 8/11/12/14 章。
缺图时**退回该组第 k 张现有图**（k = 关卡在本组内的序号），保证卡片不空着。

产出（都是构建产物，gitignored，可随时重跑）
----------------------------------------
    native/assets/game/mode_ui/chal_atlas.png          12 列图集，每格 80x65
    native/src/orig/td_challenge_thumbs.h              关卡 -> 图集格子 的索引表

用法：
    python3 tools/extract_challenge_thumbs.py
"""
import os
import re
import sys

try:
    from PIL import Image
except ImportError:
    raise SystemExit("需要 Pillow：pip install pillow")

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
sys.path.insert(0, HERE)
from pck_tool import Pck                      # noqa: E402
from ctex_dump import decode_ctex             # noqa: E402

PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
LEVEL_ROOT = os.path.join(ROOT, "work", "pck_extract", "Asset", "Config", "Level", "TowerDefense")
ART_ROOT = "Asset/Texture/GUI/TowerDefense/Level/Challenge/"

ATLAS_OUT = os.path.join(ROOT, "native", "assets", "game", "mode_ui", "chal_atlas.png")
HEADER_OUT = os.path.join(ROOT, "native", "src", "orig", "td_challenge_thumbs.h")

THUMB_W, THUMB_H = 80, 65      # 与 mode_ui_card 的缩略图位一致
ATLAS_COLS = 12

# (分组标签, 关卡 json 子目录, 图集子目录, 期望关卡数 = MODE_TABS[3] 里的 count)
GROUPS = [
    ("黄金挑战", "Challenge/Gold",    "Gold",    60),
    ("钻石挑战", "Challenge/Diamond", "Diamond", 84),
    ("杂交公园", "HybridPark",        None,       3),
]


def natural_key(s):
    return [int(t) if t.isdigit() else t.lower() for t in re.split(r"(\d+)", s)]


def level_stems(subdir):
    """按 gen_mode_levels.py 完全相同的规则枚举关卡 json（自然排序、跳过 _D 变体）。"""
    d = os.path.join(LEVEL_ROOT, subdir)
    if not os.path.isdir(d):
        raise SystemExit("缺少关卡目录：" + d)
    stems = [fn[:-5] for fn in os.listdir(d)
             if fn.endswith(".json") and not fn.endswith("_D.json")]
    stems.sort(key=natural_key)
    return stems


def art_number(group, stem):
    """关卡 json 名 -> 素材编号；没有对应关系返回 None。"""
    if group == "Gold":
        m = re.fullmatch(r"Challenge_Level(\d+)_(\d+)D?", stem)
        if m:
            return 3 * (int(m.group(1)) - 1) + int(m.group(2))
    elif group == "Diamond":
        m = re.fullmatch(r"Challenge_Level_Diamond(\d+)_(\d+)", stem)
        if m:
            return 6 * (int(m.group(1)) - 1) + int(m.group(2))
    return None


class ArtSource:
    """按需从 pck 解出挑战插图，缓存成 80x65。"""

    def __init__(self):
        self.pck = Pck(PCK)
        self.cache = {}
        self.suffixes = {}
        for e in self.pck.entries:
            pth = e["path"]
            if pth.startswith(ART_ROOT) and pth.endswith(".png.import"):
                rest = pth[len(ART_ROOT):]
                if "/" not in rest:
                    continue
                grp, name = rest.split("/", 1)
                name = name.replace(".png.import", "")
                if name.startswith("Challenge_LEVEL_"):
                    self.suffixes.setdefault(grp, {})[name[len("Challenge_LEVEL_"):]] = pth

    def available(self, group):
        return self.suffixes.get(group, {})

    def get(self, group, code):
        key = (group, code)
        if key in self.cache:
            return self.cache[key]
        imp = self.suffixes.get(group, {}).get(code)
        img = None
        if imp:
            e = self.pck.find(imp)
            m = re.search(rb'path="res://([^"]+)"', self.pck.read(e)) if e else None
            ce = self.pck.find(m.group(1).decode()) if m else None
            if ce:
                raw, _meta = decode_ctex(self.pck.read(ce))
                img = raw.resize((THUMB_W, THUMB_H), Image.LANCZOS)
        self.cache[key] = img
        return img


def main():
    art = ArtSource()
    cells = []          # [(group, code)] 图集顺序
    index = {}          # (group, code) -> cell
    level_cells = []    # 所有关卡（按 MODE_TABS[3] 顺序）-> cell 或 -1

    for label, subdir, art_group, expect in GROUPS:
        stems = level_stems(subdir)
        if len(stems) != expect:
            raise SystemExit("%s 关卡数 %d 与 MODE_TABS[3] 的 %d 不一致，先核对再跑"
                             % (label, len(stems), expect))
        print("%s：%d 关" % (label, len(stems)))

        if art_group is None:
            level_cells.extend([-1] * len(stems))
            continue

        present = sorted(art.available(art_group))
        numbers = []
        for stem in stems:
            numbers.append(art_number(art_group, stem))

        miss = 0
        for k, num in enumerate(numbers):
            code = None
            if num is not None:
                cand = "A%03d" % num if art_group == "Gold" else "B%03d" % num
                if cand in art.available(art_group):
                    code = cand
            if code is None:                      # 缺图 -> 退回本组第 k 张现有图
                code = present[min(k, len(present) - 1)]
                miss += 1
            img = art.get(art_group, code)
            if img is None:
                level_cells.append(-1)
                continue
            key = (art_group, code)
            if key not in index:
                index[key] = len(cells)
                cells.append(key)
            level_cells.append(index[key])
        print("   素材 %d 张，其中 %d 关按编号取到、%d 关退回近似图"
              % (len(present), len(stems) - miss, miss))

    rows = (len(cells) + ATLAS_COLS - 1) // ATLAS_COLS
    atlas = Image.new("RGBA", (ATLAS_COLS * THUMB_W, rows * THUMB_H), (0, 0, 0, 0))
    for i, (grp, code) in enumerate(cells):
        img = art.get(grp, code)
        atlas.paste(img, ((i % ATLAS_COLS) * THUMB_W, (i // ATLAS_COLS) * THUMB_H))

    os.makedirs(os.path.dirname(ATLAS_OUT), exist_ok=True)
    atlas.save(ATLAS_OUT)

    lines = [
        "/* 自动生成，勿手改 —— 由 tools/extract_challenge_thumbs.py 从 pck 生成",
        " * 用途：挑战页(tab=3)每张卡片的缩略图在图集里的位置。",
        " * -1 表示该关卡在 pck 里没有配图（杂交公园三关就是这种情况）。",
        " */",
        "#ifndef TD_CHALLENGE_THUMBS_H",
        "#define TD_CHALLENGE_THUMBS_H",
        "",
        "#define CHALLENGE_THUMB_W    %d" % THUMB_W,
        "#define CHALLENGE_THUMB_H    %d" % THUMB_H,
        "#define CHALLENGE_THUMB_COLS %d" % ATLAS_COLS,
        "#define CHALLENGE_LEVEL_COUNT %d" % len(level_cells),
        "",
        "/* 与 MODE_TABS[3].levels 同序 */",
        "static const short CHALLENGE_LEVEL_THUMB[CHALLENGE_LEVEL_COUNT] = {",
    ]
    for r in range(0, len(level_cells), 18):
        lines.append("    " + ",".join("%4d" % v for v in level_cells[r:r + 18]) + ",")
    lines += ["};", "", "#endif /* TD_CHALLENGE_THUMBS_H */", ""]
    with open(HEADER_OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))

    print("图集 %s  %s  共 %d 格（%d 列 x %d 行）"
          % (os.path.relpath(ATLAS_OUT, ROOT), atlas.size, len(cells), ATLAS_COLS, rows))
    print("索引 %s  %d 关" % (os.path.relpath(HEADER_OUT, ROOT), len(level_cells)))


if __name__ == "__main__":
    main()
