#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v337 一次性补丁：把 pck 里 BungiSpawnZombie（蹦极空投）事件追加进
CHALLENGE_DYNAMIC 表（mode=2）。纯追加，不重生成整表。

覆盖范围：扫描十章全部关卡，凡带 BungiSpawnZombie 的关卡都收录
（pck 0.30.0 中为 Ch5 38 处 / Ch6 24 处，合计 62 处 / 声明 234 只）。

原则
----
  * 不重生成整表：td_challenge_levels.h 里的手工调参原样保留。
  * 不改关卡本来的波次出怪：td_levels_data.h 一个字节不动。
  * 坐标映射与 GridSpawnZombie 完全一致：
      col0=SpawnPos.x, row0=SpawnPos.y, col1=SpawnPos.z, row1=SpawnPos.w

条目格式：
  { "LevelX_Y", wave, 2, num, col0, row0, col1, row1, hypno, POOL, n, 0 }
  mode=2 = 蹦极空投：运行时由挑战关计划展开成「每只一个格坐标」，
  再交给 battle.c 的 spawn_bungi_airdrop()（载体下落 -> 放下僵尸）。

幂等：逐关检测 L<ch>_<lv>_AD_POOL_0 标记，已应用的关卡跳过。
用法：python3 tools/gen_bungi_airdrop.py
"""
import os
import re
import sys
import json

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from pvztool.formats.pck_tool import Pck

PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
HDR = os.path.join(ROOT, "native", "src", "orig", "td_challenge_levels.h")

TABLE_START = "static const ChallengeDynamicWave CHALLENGE_DYNAMIC[] = {"
COUNT_RE = re.compile(r"#define CHALLENGE_DYNAMIC_COUNT (\d+)")
LEVEL_RE = re.compile(
    r"Asset/Config/Level/TowerDefense/Chapter(\d+)/Level(\d+)_(\d+)\.json$")


def cstr(s):
    return '"%s"' % str(s).replace("\\", "\\\\").replace('"', '\\"')


def marker(ch, lv):
    return "L%d_%d_AD_POOL_0" % (ch, lv)


def wave_manager(j):
    wm = j.get("WaveManager", {})
    if not wm and j.get("Feature"):
        feats = {x.get("Name"): x.get("Data") or {} for x in j["Feature"]}
        wm = feats.get("Wave") or {}
    return wm


def collect(pck, ch, lv, entry):
    j = json.loads(pck.read(entry).decode("utf-8-sig"))
    rows = []
    for wi, wv in enumerate(wave_manager(j).get("Wave", [])):  # 0-based
        for ev in wv.get("Event", []):
            if ev.get("EventName") != "BungiSpawnZombie":
                continue
            v = ev.get("Value") or {}
            pos = v.get("SpawnPos") or {}
            names = [str(z) for z in (v.get("ZombieNames") or [])] or ["ZombieNormal"]
            rows.append({
                "wave": wi,
                "num": max(1, int(float(v.get("ZombieNum", 1)))),
                "col0": int(float(pos.get("x", 0))),
                "row0": int(float(pos.get("y", 0))),
                "col1": int(float(pos.get("z", 0))),
                "row1": int(float(pos.get("w", 0))),
                "hypno": 1 if (v.get("hypnoses") or v.get("Hypnoses")) else 0,
                "names": names,
            })
    return rows


def build_block(ch, lv, rows):
    prefix = "L%d_%d_AD_POOL_" % (ch, lv)
    pools = {}
    pool_lines = []
    for r in rows:
        key = tuple(r["names"])
        if key in pools:
            continue
        var = "%s%d" % (prefix, len(pools))
        pools[key] = var
        pool_lines.append("static const char *const %s[] = { %s };" % (
            var, ", ".join(cstr(z) for z in r["names"])))
    pool_block = ("/* v337: Level%d_%d BungiSpawnZombie 空投池"
                  "（一次性补丁生成，勿重生成整表） */\n" % (ch, lv)
                  + "\n".join(pool_lines) + "\n\n")
    entries = []
    for r in rows:
        var = pools[tuple(r["names"])]
        entries.append('\t{ %s, %d, 2, %d, %d, %d, %d, %d, %d, %s, %d, 0 },' % (
            cstr("Level%d_%d" % (ch, lv)), r["wave"], r["num"],
            r["col0"], r["row0"], r["col1"], r["row1"], r["hypno"],
            var, len(r["names"])))
    entry_block = ("\n\t/* v337: Level%d_%d BungiSpawnZombie —— pck 原始 %d 处蹦极空投事件，"
                   "原表从未收录；纯追加，不改任何关卡本来的波次出怪 */\n"
                   % (ch, lv, len(rows))) + "\n".join(entries)
    return pool_block, entry_block, len(pools), len(rows)


def main():
    text = open(HDR, encoding="utf-8").read()
    if TABLE_START not in text:
        raise SystemExit("找不到 CHALLENGE_DYNAMIC 表定义")

    pck = Pck(PCK)
    found = []
    for e in pck.entries:
        m = LEVEL_RE.search(e["path"])
        if not m:
            continue
        found.append((int(m.group(1)), int(m.group(3)), e))
    found.sort()

    todo = []
    for ch, lv, entry in found:
        if marker(ch, lv) in text:
            print("[skip] Level%d_%d 已应用" % (ch, lv))
            continue
        rows = collect(pck, ch, lv, entry)
        if rows:
            todo.append((ch, lv, rows))

    if not todo:
        print("[skip] 全部关卡已应用，幂等退出")
        return 0

    blocks = [build_block(ch, lv, rows) for ch, lv, rows in todo]

    # 1) 池数组插在表定义之前（表内条目引用它们）
    ti = text.index(TABLE_START)
    text = text[:ti] + "".join(b[0] for b in blocks) + text[ti:]

    # 2) 条目插在表尾 }; 之前
    ti2 = text.index(TABLE_START) + len(TABLE_START)
    endi = text.index("\n};", ti2)
    text = text[:endi] + "".join(b[1] for b in blocks) + text[endi:]

    # 3) 更新计数宏
    m = COUNT_RE.search(text)
    if not m:
        raise SystemExit("找不到 CHALLENGE_DYNAMIC_COUNT")
    old = int(m.group(1))
    new = old + sum(b[3] for b in blocks)
    text = text[:m.start(1)] + str(new) + text[m.end(1):]

    open(HDR, "w", encoding="utf-8", newline="\n").write(text)
    print("[ok] 追加关卡: %s" % ", ".join("Level%d_%d" % (ch, lv) for ch, lv, _ in todo))
    print("[ok] 条目 %d 条 (%d -> %d)，去重池 %d 个" % (
        sum(b[3] for b in blocks), old, new, sum(b[2] for b in blocks)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
