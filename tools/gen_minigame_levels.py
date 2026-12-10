#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""从 0.30.0 pck 生成「小游戏」页全部 58 关的战斗数据表。

产物（只有两个头文件，不写任何中间文件）：
  native/src/orig/td_minigame_levels.h    关卡/波次/卡组/预置/动态波次/墓碑
  native/src/orig/td_minigame_special.h   Conveyor / Rain 配置

数据源：pck 内 Asset/Config/Level/TowerDefense/MiniGames/ 的 58 个 json，
按文件名 natural_key 排序，顺序与 MODE_LEVELS_TAB0 严格一致，故 UI index
可直接传给 app_enter_minigame(index)。

实现：导入 tools/gen_challenge_level.py 复用它的 parse() / natural_key() /
dedupe_const_arrays() / 僵尸成本表 / 植物名过滤，再对输出做一次精确改名，
避免复制 260 行 emit 逻辑。生成的表自带 Minigame* 类型，不依赖
td_challenge_levels.h，也就不会把 910KB 挑战表重复拉进其它翻译单元。
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_challenge_level as g

ROOT = g.ROOT
DIRS = [("Asset/Config/Level/TowerDefense/MiniGames/", 58)]
OUT_LEVELS = os.path.join(ROOT, "native", "src", "orig", "td_minigame_levels.h")
OUT_SPECIAL = os.path.join(ROOT, "native", "src", "orig", "td_minigame_special.h")
MODE_HEADER = os.path.join(ROOT, "native", "src", "orig", "td_mode_levels.h")


def minigame_ui_labels():
    """MODE_LEVELS_TAB0 的 58 个中文名（与关卡表同序）。"""
    src = open(MODE_HEADER, encoding="utf-8").read()
    m = re.search(r"MODE_LEVELS_TAB0\[\] = \{(.*?)\n\};", src, re.S)
    if not m:
        raise SystemExit("找不到 MODE_LEVELS_TAB0")
    out = []
    for line in m.group(1).strip().splitlines():
        line = line.strip().rstrip(",").strip()
        if line.startswith('"'):
            out.append(line[1:-1])
    if len(out) != 58:
        raise SystemExit("MODE_LEVELS_TAB0 数量不符: %d != 58" % len(out))
    return out


# 精确改名：CHALLENGE_* 数组/宏 -> MINIGAME_*，类型改叫 Minigame*，
# 局部 tag CH_ -> MG_，注释里的「挑战」->「小游戏」。
RENAMES = [
    ("TD_CHALLENGE_LEVELS_H", "TD_MINIGAME_LEVELS_H"),
    ("TD_CHALLENGE_SPECIAL_H", "TD_MINIGAME_SPECIAL_H"),
    ("td_challenge_levels.h", "td_minigame_levels.h"),
    ("td_challenge_special.h", "td_minigame_special.h"),
    ("gen_challenge_level.py", "gen_minigame_levels.py"),
    ("MODE_LEVELS_TAB3", "MODE_LEVELS_TAB0"),
    ("CHALLENGE_", "MINIGAME_"),
    ("CH_", "MG_"),
    ("ChallengeDeck", "MinigameDeck"),
    ("ChallengeReward", "MinigameReward"),
    ("ChallengeWaveSpawn", "MinigameWaveSpawn"),
    ("ChallengeDynamicWave", "MinigameDynamicWave"),
    ("ChallengeZombieCard", "MinigameZombieCard"),
    ("挑战页全部 147 关，顺序 = MODE_LEVELS_TAB0（Gold 60 / Diamond 84 / HybridPark 3）。",
     "小游戏页全部 58 关，顺序 = MODE_LEVELS_TAB0（按 pck 文件名自然排序）。"),
    ("挑战", "小游戏"),
]


def strip_paishan_leading_empty(s):
    """排山倒海 1-5：删掉每关 WAVES 数组开头的空波（spawnCount=0），
    并把 waveCount 改成删后长度。空波本身无内容（玩家定制：波7 当波1）。
    只认 MG_L037..L041 五个数组，绝不波及其它小游戏关卡。"""
    for lidx in (37, 38, 39, 40, 41):
        tag = "MG_L%03d_WAVES" % lidx
        pat = re.compile(r'(static const TowerDefenseLevelWaveConfig ' + tag +
                         r'\[\] = \{\n)(.*?)(\n\};)', re.S)
        m = pat.search(s)
        if not m:
            continue
        head, body, tail = m.group(1), m.group(2), m.group(3)
        rows = body.split("\n")

        def sc(ln):
            mm = re.search(r'\{\s*\w+\s*,\s*(\d+)\s*,\s*\d+\s*\}', ln)
            return int(mm.group(1)) if mm else None

        old_n = sum(1 for r in rows if sc(r) is not None)
        new_rows, stripping = [], True
        for r in rows:
            v = sc(r)
            if stripping and v == 0:
                continue
            if v is not None:
                stripping = False
            new_rows.append(r)
        new_n = sum(1 for r in new_rows if sc(r) is not None)
        if new_n == old_n:
            continue
        s = s[:m.start()] + head + "\n".join(new_rows) + tail + s[m.end():]
        s = re.sub(r'(' + tag + r', )\d+(\s*\})',
                   lambda mm: mm.group(1) + str(new_n) + mm.group(2), s, count=1)
    return s


def rewrite(path):
    s = open(path, encoding="utf-8").read()
    for old, new in RENAMES:
        s = s.replace(old, new)
    s = s.replace(
        "/* 自动生成，勿手改 —— 由 tools/gen_minigame_levels.py 从 pck 小游戏关卡 json 生成",
        "/* 自动生成，勿手改 —— 由 tools/gen_minigame_levels.py 从 pck 小游戏关卡 json 生成\n"
        " * 顺序 = MODE_LEVELS_TAB0，UI index 可直接传给 app_enter_minigame()。\n"
        " * 类型自带 Minigame* 前缀，不依赖 td_challenge_levels.h。")
    # 小游戏没有魅惑僵尸卡；C 不允许零长数组初始化，放一个哑元，COUNT 仍为 0。
    s = s.replace(
        "static const MinigameZombieCard MINIGAME_ZOMBIE_CARDS[] = {\n};",
        "static const MinigameZombieCard MINIGAME_ZOMBIE_CARDS[] = { { 0, 0, 0, 0.0f } };\n"
        "/* 小游戏关卡无魅惑僵尸卡，COUNT=0 时不会查询此表。 */")
    # 排山倒海 1-5：删空波（原波7 当波1），保证重新生成不回退。
    if path == OUT_LEVELS:
        s = strip_paishan_leading_empty(s)
    open(path, "w", encoding="utf-8", newline="\n").write(s)


def main():
    # 复用 gen_challenge_level.main() 的解析 / emit，只换数据源与输出路径。
    g.DIRS = DIRS
    g.OUT_LEVELS = OUT_LEVELS
    g.OUT_SPECIAL = OUT_SPECIAL
    g.ui_labels = minigame_ui_labels
    g.main()
    rewrite(OUT_LEVELS)
    rewrite(OUT_SPECIAL)

    # 自检：产物里不能再残留挑战表的名字，主表必须是 58 关。
    for path in (OUT_LEVELS, OUT_SPECIAL):
        s = open(path, encoding="utf-8").read()
        leftovers = [x for x in ("CHALLENGE_", "CH_L", "Challenge", "挑战") if x in s]
        if leftovers:
            raise SystemExit("改名残留 %s: %s" % (path, leftovers))
    lv = open(OUT_LEVELS, encoding="utf-8").read()
    m = re.search(r"#define MINIGAME_LEVEL_COUNT (\d+)", lv)
    if not m or int(m.group(1)) != 58:
        raise SystemExit("MINIGAME_LEVEL_COUNT 不是 58")
    print("OK: 58 关数据表 + 特殊规则表已生成，改名自检通过")


if __name__ == "__main__":
    main()
