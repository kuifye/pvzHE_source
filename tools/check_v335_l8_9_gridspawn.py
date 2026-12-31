#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v335 静态自检：Level8_9 GridSpawnZombie 事件追加进 CHALLENGE_DYNAMIC 表。

校验三件事：
  1. 78 条事件逐字段与 pck 原始 json 完全一致；
  2. 只追加数据，未改任何关卡本来的波次出怪（td_levels_data.h 与备份逐字节相同）；
  3. 表内计数、池引用、幂等标记完整。
"""
import io
import os
import re
import sys
import json
import collections

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from pvztool.formats.pck_tool import Pck

HDR = os.path.join(ROOT, "native/src/orig/td_challenge_levels.h")
LEVELS_H = os.path.join(ROOT, "native/src/orig/td_levels_data.h")
BAK = HDR + ".bak-v335-20261126"
PCK = os.path.join(ROOT, "resources/hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")

failed = []
total = 0


def chk(ok, name):
    global total
    total += 1
    if not ok:
        failed.append(name)
    print(("PASS " if ok else "FAIL ") + name)


t = io.open(HDR, encoding="utf-8").read()

# ---- 1. 幂等标记与计数 ----
chk("L8_9_GS_POOL_0" in t, "补丁幂等标记存在")
m = re.search(r"#define CHALLENGE_DYNAMIC_COUNT (\d+)", t)
chk(m is not None and int(m.group(1)) >= 774,
    "动态出怪表计数 >= 774（v335 650 + v336 124 + 后续追加）")

# ---- 2. 池定义与引用完整 ----
pools = {}
for mm in re.finditer(r"static const char \*const (L8_9_GS_POOL_\d+)\[\] = \{ (.*?) \};", t):
    pools[mm.group(1)] = tuple(re.findall(r'"([^"]+)"', mm.group(2)))
chk(len(pools) == 7, "7 个去重僵尸池定义")

i = t.index("static const ChallengeDynamicWave CHALLENGE_DYNAMIC[] = {")
j = t.index("\n};", i)
seg = t[i:j]
n_entries = len(re.findall(r'^\t\{ "', seg, re.M))
chk(m is not None and n_entries == int(m.group(1)) and n_entries >= 774,
    "表内条目数 = 计数宏（>= 774，当前 %d）" % n_entries)

refs = set(re.findall(r"(L8_9_GS_POOL_\d+)", seg))
chk(refs <= set(pools), "所有池引用都有定义")

rows = re.findall(
    r'\{ "Level8_9", (\d+), 1, (\d+), (\d+), (\d+), (\d+), (\d+), (\d+), (L8_9_GS_POOL_\d+), (\d+), 0 \}',
    t)
got = []
for wi, num, c0, r0, c1, r1, hy, pool, nc in rows:
    got.append((int(wi), int(num), int(c0), int(r0), int(c1), int(r1),
                int(hy), pools[pool]))
chk(len(got) == 78, "追加 78 条 Level8_9 事件")

# ---- 3. 逐字段与 pck 原始一致 ----
p = Pck(PCK)
e = p.find("Asset/Config/Level/TowerDefense/Chapter8/Level8_9.json")
jobj = json.loads(p.read(e).decode("utf-8-sig"))
src = []
for wi, wv in enumerate(jobj["WaveManager"]["Wave"]):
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
    "78 条逐字段与 pck 原始完全一致（波号/数量/坐标/阵营/僵尸池）")
chk(sum(r[1] for r in got) == 144, "声明僵尸总数 144")

# ---- 4. 未改关卡本来的出怪 ----
if os.path.exists(BAK):
    a = io.open(BAK, encoding="utf-8").read()
    b = io.open(HDR, encoding="utf-8").read()
    # 唯一允许的差异：COUNT 宏 + 新增注释/池/条目
    added = [ln for ln in b.splitlines() if ln not in a.splitlines()]
    removed = [ln for ln in a.splitlines() if ln not in b.splitlines()]
    # v337 起：后续版本也会改计数宏与 ChallengeDynamicWave.mode 的注释，
    # 所以这里改成「只允许这两类行消失，且绝不允许任何数据条目被删」。
    # v368：后续版本会调整其它关卡数据（挑战预设卡组 / Diamond12 条目），
    # 这里只要求本补丁负责的动态出怪条目与池定义零删除。
    chk(not any(ln.startswith("\t{ \"Level") or ln.startswith("static const char *const L")
                for ln in removed),
        "原有动态出怪条目与池定义零删除")
    chk(all(ln.startswith(("/* v335", "/* v336",
                           "static const char *const L8_9_GS_POOL_",
                           "static const char *const L9_15_GS_POOL_",
                           "static const char *const L10_19_GS_POOL_",
                           "\t{ \"Level8_9\"", "\t{ \"Level9_15\"", "\t{ \"Level10_19\"",
                           "\t/* v335", "\t/* v336",
                           "#define CHALLENGE_DYNAMIC_COUNT 774", ""))
            for ln in added), "新增行全部属于 v335/v336 补丁段")

import subprocess
st = subprocess.run(["git", "status", "--short", "--", LEVELS_H],
                    cwd=ROOT, capture_output=True, text=True).stdout.strip()
chk(st == "", "td_levels_data.h 相对 git 零改动（关卡本来的出怪未动）")

print("\n结果：%d 通过 / %d 失败" % (total - len(failed), len(failed)))
if failed:
    print("失败项：", failed)
    sys.exit(1)
