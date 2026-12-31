#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v336 静态自检：主线 GridSpawnZombie 事件（8-9 / 9-15 / 10-19）
全部追加进 CHALLENGE_DYNAMIC 表，且只追加数据、不改关卡本来的波次出怪。"""
import io
import os
import re
import sys
import json
import collections
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from pvztool.formats.pck_tool import Pck

HDR = os.path.join(ROOT, "native/src/orig/td_challenge_levels.h")
LEVELS_H = os.path.join(ROOT, "native/src/orig/td_levels_data.h")
BAK = HDR + ".bak-v336-20261126"
PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
LEVELS = ((8, 9, 78, 144), (9, 15, 65, 113), (10, 19, 59, 88))

failed = []
total = 0


def chk(ok, name):
    global total
    total += 1
    if not ok:
        failed.append(name)
    print(("PASS " if ok else "FAIL ") + name)


t = io.open(HDR, encoding="utf-8").read()
m = re.search(r"#define CHALLENGE_DYNAMIC_COUNT (\d+)", t)
chk(m is not None and int(m.group(1)) >= 774, "动态出怪表计数 >= 774（v336 起基线化）")

i = t.index("static const ChallengeDynamicWave CHALLENGE_DYNAMIC[] = {")
j = t.index("\n};", i)
seg = t[i:j]
n_entries = len(re.findall(r'^\t\{ "', seg, re.M))
chk(m is not None and n_entries == int(m.group(1)) and n_entries >= 774,
    "表内条目数 = 计数宏（>= 774，当前 %d）" % n_entries)

p = Pck(PCK)
for ch, lv, want_rows, want_num in LEVELS:
    prefix = "L%d_%d_GS_POOL_" % (ch, lv)
    chk(prefix + "0" in t, "Level%d_%d 幂等标记存在" % (ch, lv))
    pools = {}
    for mm in re.finditer(r"static const char \*const (%s\d+)\[\] = \{ (.*?) \};" % re.escape(prefix), t):
        pools[mm.group(1)] = tuple(re.findall(r'"([^"]+)"', mm.group(2)))
    refs = set(re.findall(r"(%s\d+)" % re.escape(prefix), seg))
    chk(refs <= set(pools), "Level%d_%d 的 %d 个池引用全部有定义" % (ch, lv, len(refs)))

    rows = re.findall(
        r'\{ "Level%d_%d", (\d+), 1, (\d+), (\d+), (\d+), (\d+), (\d+), (\d+), (%s\d+), (\d+), 0 \}' % (ch, lv, re.escape(prefix)),
        t)
    got = []
    for wi, num, c0, r0, c1, r1, hy, pool, nc in rows:
        got.append((int(wi), int(num), int(c0), int(r0), int(c1), int(r1),
                    int(hy), pools[pool]))
    chk(len(got) == want_rows, "Level%d_%d 追加 %d 条事件" % (ch, lv, want_rows))

    e = p.find("Asset/Config/Level/TowerDefense/Chapter%d/Level%d_%d.json" % (ch, ch, lv))
    jobj = json.loads(p.read(e).decode("utf-8-sig"))
    wm = jobj.get("WaveManager", {})
    if not wm and jobj.get("Feature"):
        f = {x.get("Name"): x.get("Data") or {} for x in jobj["Feature"]}
        wm = f.get("Wave") or {}
    src = []
    for wi, wv in enumerate(wm.get("Wave", [])):  # 表内 wave 为 0-based
        for ev in wv.get("Event", []):
            if ev.get("EventName") != "GridSpawnZombie":
                continue
            v = ev.get("Value") or {}
            pos = v.get("SpawnPos") or {}
            src.append((wi,
                        int(float(v.get("ZombieNum", 1))),
                        int(float(pos.get("x", 0))),
                        int(float(pos.get("y", 0))),
                        int(float(pos.get("z", 0))),
                        int(float(pos.get("w", 0))),
                        1 if v.get("hypnoses") else 0,
                        tuple(str(z) for z in (v.get("ZombieNames") or []))))
    chk(collections.Counter(src) == collections.Counter(got),
        "Level%d_%d 逐字段与 pck 原始一致（波号/数量/坐标/阵营/僵尸池）" % (ch, lv))
    chk(sum(r[1] for r in got) == want_num,
        "Level%d_%d 声明僵尸总数 %d" % (ch, lv, want_num))

# 未改关卡本来的出怪
if os.path.exists(BAK):
    a = io.open(BAK, encoding="utf-8").read()
    b = io.open(HDR, encoding="utf-8").read()
    removed = [ln for ln in a.splitlines() if ln not in b.splitlines()]
    # v337 起：后续版本也会改计数宏与 ChallengeDynamicWave.mode 的注释，
    # 所以这里改成「只允许这两类行消失，且绝不允许任何数据条目被删」。
    # v368：后续版本会调整其它关卡数据（挑战预设卡组 / Diamond12 条目），
    # 这里只要求本补丁负责的动态出怪条目与池定义零删除。
    chk(not any(ln.startswith("\t{ \"Level") or ln.startswith("static const char *const L")
                for ln in removed),
        "原有动态出怪条目与池定义零删除")

st = subprocess.run(["git", "status", "--short", "--", LEVELS_H],
                    cwd=ROOT, capture_output=True, text=True).stdout.strip()
chk(st == "", "td_levels_data.h 相对 git 零改动（关卡本来的出怪未动）")

print("\n结果：%d 通过 / %d 失败" % (total - len(failed), len(failed)))
if failed:
    print("失败项：", failed)
    sys.exit(1)
