#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v336 一次性补丁：把主线关卡缺失的 GridSpawnZombie 事件追加进
CHALLENGE_DYNAMIC 表（沿用 v335 的做法，纯追加、不重生成整表）。

覆盖范围（pck 中所有带 GridSpawnZombie 的主线关卡）：
  * Level8_9  —— 78 处事件 / 声明 144 只（v335 已追加，本脚本会跳过）
  * Level9_15 —— 65 处事件 / 声明 113 只
  * Level10_19—— 59 处事件 / 声明 88 只

原则
----
  * 不重生成整表：td_challenge_levels.h 里 v296/v246/v250/v306 等
    手工调参原样保留（gen_challenge_level.py 是全量覆写且无防覆盖保护）。
  * 不改关卡本来的波次出怪：td_levels_data.h 一个字节不动。
  * battle_wave.c 一行不改：它本就无条件查 CHALLENGE_DYNAMIC，
    mode=1 分支按 SpawnPos 矩形取随机行列落点，执行链路早已现成。

格式与 gen_challenge_level.py 的 mode=1 条目完全一致：
  { "LevelX_Y", wave, 1, num, col0, row0, col1, row1, hypno, POOL, n, 0 }
坐标映射：col0=SpawnPos.x, row0=SpawnPos.y,
          col1=SpawnPos.z, row1=SpawnPos.w

幂等：逐关检测 L<ch>_<lv>_GS_POOL_0 标记，已应用的关卡跳过。
用法：python3 tools/gen_mainline_gridspawn.py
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
LEVELS = ((8, 9), (9, 15), (10, 19))

TABLE_START = "static const ChallengeDynamicWave CHALLENGE_DYNAMIC[] = {"
COUNT_RE = re.compile(r"#define CHALLENGE_DYNAMIC_COUNT (\d+)")


def cstr(s):
    return '"%s"' % str(s).replace("\\", "\\\\").replace('"', '\\"')


def json_path(ch, lv):
    return "Asset/Config/Level/TowerDefense/Chapter%d/Level%d_%d.json" % (ch, ch, lv)


def marker(ch, lv):
    return "L%d_%d_GS_POOL_0" % (ch, lv)


def collect(pck, ch, lv):
    e = pck.find(json_path(ch, lv))
    if not e:
        raise SystemExit("pck 中找不到 %s" % json_path(ch, lv))
    j = json.loads(pck.read(e).decode("utf-8-sig"))
    wm = j.get("WaveManager", {})
    if not wm and j.get("Feature"):
        feats = {x.get("Name"): x.get("Data") or {} for x in j["Feature"]}
        wm = feats.get("Wave") or {}
    rows = []
    for wi, wv in enumerate(wm.get("Wave", [])):  # 0-based，与 ev_wave / wave_idx 一致
        for ev in wv.get("Event", []):
            if ev.get("EventName") != "GridSpawnZombie":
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
                "hypno": 1 if v.get("hypnoses") else 0,
                "names": names,
            })
    return rows


def build_block(ch, lv, rows):
    """返回 (池数组代码块, 表条目代码块, 去重池数)"""
    prefix = "L%d_%d_GS_POOL_" % (ch, lv)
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
    pool_block = ("/* v336: Level%d_%d GridSpawnZombie 事件召唤池"
                  "（一次性补丁生成，勿重生成整表） */\n" % (ch, lv)
                  + "\n".join(pool_lines) + "\n\n")
    entries = []
    for r in rows:
        var = pools[tuple(r["names"])]
        entries.append('\t{ %s, %d, 1, %d, %d, %d, %d, %d, %d, %s, %d, 0 },' % (
            cstr("Level%d_%d" % (ch, lv)), r["wave"], r["num"],
            r["col0"], r["row0"], r["col1"], r["row1"], r["hypno"],
            var, len(r["names"])))
    entry_block = ("\n\t/* v336: Level%d_%d GridSpawnZombie —— pck 原始 %d 处格内召唤事件，"
                   "原表从未收录；纯追加，不改任何关卡本来的波次出怪 */\n"
                   % (ch, lv, len(rows))) + "\n".join(entries)
    return pool_block, entry_block, len(pools), len(rows)


def main():
    text = open(HDR, encoding="utf-8").read()
    if TABLE_START not in text:
        raise SystemExit("找不到 CHALLENGE_DYNAMIC 表定义")

    pck = Pck(PCK)
    todo = []
    for ch, lv in LEVELS:
        if marker(ch, lv) in text:
            print("[skip] Level%d_%d 已应用" % (ch, lv))
            continue
        rows = collect(pck, ch, lv)
        if not rows:
            raise SystemExit("Level%d_%d 未提取到 GridSpawnZombie 事件" % (ch, lv))
        todo.append((ch, lv, rows))

    if not todo:
        print("[skip] 全部关卡已应用，幂等退出")
        return 0

    blocks = [build_block(ch, lv, rows) for ch, lv, rows in todo]

    # 1) 池数组插在表定义之前（表内条目引用它们）
    ti = text.index(TABLE_START)
    pool_text = "".join(b[0] for b in blocks)
    text = text[:ti] + pool_text + text[ti:]

    # 2) 条目插在表尾 }; 之前
    ti2 = text.index(TABLE_START) + len(TABLE_START)
    endi = text.index("\n};", ti2)
    entry_text = "".join(b[1] for b in blocks)
    text = text[:endi] + entry_text + text[endi:]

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
