#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v133：补齐新格式（Feature[]）关卡的开局预置，产出 td_preplant_extra.h。

原作关卡有两套格式：
  旧格式（120 关）：顶层 PreSpawn.Packet[]  —— gen_levels.py / gen_challenge_level.py
                     / gen_minigame_levels.py 已经消费。
  新格式（27+ 关）：Feature[Name=="PreSpawn"].Data.Packet[] —— 三个老生成器
                     都没读，导致第 9/10 章主线、新格式挑战关的预置花盆、
                     莲叶、路障（CloneTank / FloorQX / 墓碑）全部静默丢失。
                     屋顶/瓦片格没有预置花盆就无处落脚，弹坑/宝箱没落位
                     就多出一堆本该不可种的空格。

本脚本只收「关卡名不在三张既有预置表里」的 Feature 预置，避免重复放置；
gen_levels.py 含手工调整且禁止重跑，所以这里另出一张独立表，不改任何旧产物。
GridPos 原作是 [col, row]（1-based，可能是浮点），转成 0-based row/col。
"""
import os
import re
import sys
import json
import io
import collections

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pvztool.formats.pck_tool import Pck

ROOT = os.path.dirname(HERE)
PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
OUT = os.path.join(ROOT, "native", "src", "orig", "td_preplant_extra.h")
LEVEL_PREFIX = "Asset/Config/Level/TowerDefense/"
EXISTING_TABLES = (
    "native/src/orig/td_preplant.h",
    "native/src/orig/td_challenge_levels.h",
    "native/src/orig/td_minigame_levels.h",
    "native/src/orig/td_minigame_special.h",
)
LEVEL_TABLES = (
    "native/src/orig/td_levels_data.h",
    "native/src/orig/td_challenge_levels.h",
    "native/src/orig/td_minigame_levels.h",
)
ROW_LIMIT, COL_LIMIT = 7, 9        # 移植侧 MAX_ROWS / COLS

ROW_RE = r'\{\s*"([^"]+)",\s*-?\d+,\s*-?\d+,\s*"[^"]*"\s*\}'
NAME_RE = r'\{\s*\d+,\s*0x[0-9A-Fa-f]+,\s*0x[0-9A-Fa-f]+,\s*"([^"]+)"'


def cstr(s):
    return '"' + str(s).replace('\\', '\\\\').replace('"', '\\"') + '"'


def existing_levels():
    names = set()
    for rel in EXISTING_TABLES:
        p = os.path.join(ROOT, rel)
        if os.path.exists(p):
            names |= set(re.findall(ROW_RE, io.open(p, encoding="utf-8").read()))
    return names


def ported_levels():
    names = set()
    for rel in LEVEL_TABLES:
        p = os.path.join(ROOT, rel)
        if os.path.exists(p):
            names |= set(re.findall(NAME_RE, io.open(p, encoding="utf-8").read()))
    return names


def main():
    pk = Pck(PCK)
    known = existing_levels()
    ported = ported_levels()
    rows = []
    levels = set()
    skipped = collections.Counter()
    nonplant = collections.Counter()
    unmatched = set()

    entries = [e for e in pk.entries
               if e["path"].startswith(LEVEL_PREFIX)
               and e["path"].endswith(".json")
               and not e["path"].endswith("_D.json")]
    for e in sorted(entries, key=lambda x: x["path"]):
        try:
            j = json.loads(pk.read(e).decode("utf-8-sig"))
        except Exception:
            continue
        pkts = []
        for f in (j.get("Feature") or []):
            if isinstance(f, dict) and f.get("Name") == "PreSpawn":
                d = f.get("Data") or {}
                pkts += (d.get("Packet") or []) if isinstance(d, dict) else []
        if not pkts:
            continue
        name = str(j.get("Name") or os.path.splitext(os.path.basename(e["path"]))[0])
        if name in known:
            continue
        # 未移植关卡（IZM / TryLevel / Vase / Quiz …）的预置永远不会命中，
        # 编进表里只会白占 eboot 的 .rodata，直接跳过并在报告里列出。
        if name not in ported:
            unmatched.add(name)
            continue
        for it in pkts:
            if not isinstance(it, dict):
                continue
            nm = str(it.get("Name") or "")
            gp = it.get("GridPos") or []
            if not nm or len(gp) < 2:
                skipped["bad entry"] += 1
                continue
            try:
                col, row = int(float(gp[0])) - 1, int(float(gp[1])) - 1
            except (TypeError, ValueError):
                skipped["bad GridPos"] += 1
                continue
            if not (0 <= row < ROW_LIMIT and 0 <= col < COL_LIMIT):
                skipped["out of grid"] += 1
                continue
            rows.append((name, row, col, nm))
            levels.add(name)
            if not nm.startswith("Plant"):
                nonplant[nm] += 1

    L = []
    L.append("/* td_preplant_extra.h —— 新格式关卡开局预置（tools/gen_preplant_extra.py 生成，勿手改）")
    L.append(" * v133：Feature[PreSpawn].Data.Packet[] 里 53 个旧生成器没读到的关卡。")
    L.append(" * 只收不在 TD_PREPLANTS / CHALLENGE_PREPLANTS / MINIGAME_PREPLANTS 里的关卡名，")
    L.append(" * 运行时由 battle_actions_apply_preplants() 的第四个循环落位。 */")
    L.append("#ifndef TD_PREPLANT_EXTRA_H")
    L.append("#define TD_PREPLANT_EXTRA_H")
    L.append("")
    L.append("typedef struct {")
    L.append("    const char *level;")
    L.append("    short row, col;")
    L.append("    const char *plant;")
    L.append("} TDPreplantExtra;")
    L.append("")
    L.append("static const TDPreplantExtra TD_PREPLANTS_EXTRA[] = {")
    for name, row, col, nm in rows:
        L.append("    { %s, %d, %d, %s }," % (cstr(name), row, col, cstr(nm)))
    L.append("};")
    L.append("")
    L.append("#define TD_PREPLANT_EXTRA_COUNT ((int)(sizeof(TD_PREPLANTS_EXTRA) / sizeof(TD_PREPLANTS_EXTRA[0])))")
    L.append("#endif /* TD_PREPLANT_EXTRA_H */")
    io.open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")

    print("levels=%d rows=%d bytes=%d" % (len(levels), len(rows), os.path.getsize(OUT)))
    print("skipped:", dict(skipped))
    print("non-plant preplants:", dict(nonplant))
    print("levels not in ported level tables (%d):" % len(unmatched),
          sorted(unmatched)[:12])


if __name__ == "__main__":
    main()
