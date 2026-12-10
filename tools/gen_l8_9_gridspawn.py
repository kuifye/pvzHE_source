#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v335 一次性补丁：把主线 Chapter8 Level8_9 缺失的 GridSpawnZombie 事件
追加进 CHALLENGE_DYNAMIC 表。

背景
----
gen_challenge_level.py 只遍历 Challenge/Gold、Challenge/Diamond、HybridPark
三个目录，主线 Chapter8 从来不进这张表。于是 Level8_9 原始 json 里 78 处
GridSpawnZombie（pck Wave.Event[]，声明合计 144 只僵尸）从未落地，运行时
challenge_wave_plan() 查不到，这条「格内召唤」出怪路径整条空转。

本脚本只做「追加数据」：
  * 不重生成整表 —— td_challenge_levels.h 里 v296/v246/v250/v306 等所有
    手工调参原样保留；
  * 不改任何关卡本来的波次出怪 —— td_levels_data.h 一个字节不动，
    8-6/8-8/8-9 那几波生成器补的 1 只普通僵尸也原样保留；
  * battle_wave.c 一行不改 —— 它本就无条件查 CHALLENGE_DYNAMIC，落点代码
    extra[ei].col -> sx 早已写好的。

格式与 gen_challenge_level.py 的 mode=1 条目完全一致：
  { "Level8_9", wave, 1, num, col0, row0, col1, row1, hypno, POOL, n, 0 }
坐标映射沿用生成器：col0=SpawnPos.x, row0=SpawnPos.y,
                    col1=SpawnPos.z, row1=SpawnPos.w

幂等：检测到表里已有 L8_9_GS_POOL_0 标记就直接退出，不重复追加。
用法：python3 tools/gen_l8_9_gridspawn.py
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
LEVEL = "Level8_9"
JSON_PATH = "Asset/Config/Level/TowerDefense/Chapter8/Level8_9.json"

MARK = "L8_9_GS_POOL_0"
TABLE_START = "static const ChallengeDynamicWave CHALLENGE_DYNAMIC[] = {"
COUNT_RE = re.compile(r"#define CHALLENGE_DYNAMIC_COUNT (\d+)")


def cstr(s):
    return '"%s"' % str(s).replace("\\", "\\\\").replace('"', '\\"')


def collect(pck):
    e = pck.find(JSON_PATH)
    if not e:
        raise SystemExit("pck 中找不到 %s" % JSON_PATH)
    j = json.loads(pck.read(e).decode("utf-8-sig"))
    rows = []
    for wi, wv in enumerate(j["WaveManager"]["Wave"]):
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


def main():
    text = open(HDR, encoding="utf-8").read()
    if MARK in text:
        print("[skip] 补丁已应用，幂等退出")
        return 0

    rows = collect(Pck(PCK))
    if not rows:
        raise SystemExit("未从 Level8_9.json 提取到 GridSpawnZombie 事件")

    # 按僵尸池内容去重，避免生成 78 个内容相同的数组
    pools = {}
    pool_lines = []
    for r in rows:
        key = tuple(r["names"])
        if key in pools:
            continue
        var = "L8_9_GS_POOL_%d" % len(pools)
        pools[key] = var
        pool_lines.append("static const char *const %s[] = { %s };" % (
            var, ", ".join(cstr(z) for z in r["names"])))

    entries = []
    for r in rows:
        var = pools[tuple(r["names"])]
        entries.append("\t{ %s, %d, 1, %d, %d, %d, %d, %d, %d, %s, %d, 0 }," % (
            cstr(LEVEL), r["wave"], r["num"],
            r["col0"], r["row0"], r["col1"], r["row1"], r["hypno"],
            var, len(r["names"])))

    if TABLE_START not in text:
        raise SystemExit("找不到 CHALLENGE_DYNAMIC 表定义")
    ti = text.index(TABLE_START)

    # 1) 池数组插在表定义之前（表内条目引用它们）
    pool_block = ("/* v335: Level8_9 GridSpawnZombie 事件召唤池"
                  "（一次性补丁生成，勿重生成整表） */\n"
                  + "\n".join(pool_lines) + "\n\n")
    text = text[:ti] + pool_block + text[ti:]

    # 2) 78 条条目插在表尾 }; 之前
    ti2 = text.index(TABLE_START) + len(TABLE_START)
    endi = text.index("\n};", ti2)
    entry_block = ("\n\t/* v335: Level8_9 GridSpawnZombie —— pck 原始 %d 处格内召唤事件，"
                   "原表从未收录；纯追加，不改任何关卡本来的波次出怪 */\n"
                   % len(rows)) + "\n".join(entries)
    text = text[:endi] + entry_block + text[endi:]

    # 3) 更新计数宏
    m = COUNT_RE.search(text)
    if not m:
        raise SystemExit("找不到 CHALLENGE_DYNAMIC_COUNT")
    old = int(m.group(1))
    new = old + len(rows)
    text = text[:m.start(1)] + str(new) + text[m.end(1):]

    open(HDR, "w", encoding="utf-8", newline="\n").write(text)
    print("[ok] 追加 %d 条 (%d -> %d)，去重池 %d 个" % (len(rows), old, new, len(pools)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
