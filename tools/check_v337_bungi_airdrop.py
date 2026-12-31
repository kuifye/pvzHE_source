#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v337 校验：蹦极空投（BungiSpawnZombie）数据 + 运行时接线。

检查项
------
A. 数据：CHALLENGE_DYNAMIC 里 62 条 mode=2 逐字段与 pck 原始一致
   （关卡/波号/数量/落点矩形/阵营/僵尸池），声明总数 234。
B. 计数：表内条目 == CHALLENGE_DYNAMIC_COUNT == 836。
C. 原有 774 条：过滤掉 v337 新增行后与 v337 备份逐字节一致。
D. 关卡波次表 td_levels_data.h 相对 git 零改动。
E. 僵尸池里的名字都能被 td_zombie_find 解析（定义表或别名表）。
F. 代码接线锚点齐全：mode=2 展开、空投生成、载体下落/升空、渲染抬升、
   空中不可打、效果表注册。
"""
import io
import os
import re
import sys
import json
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from pvztool.formats.pck_tool import Pck

PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
HDR = os.path.join(ROOT, "native", "src", "orig", "td_challenge_levels.h")
BAK = os.path.join(ROOT, "native", "src", "orig",
                   "td_challenge_levels.h.bak-v337-20261126")
TABLE_START = "static const ChallengeDynamicWave CHALLENGE_DYNAMIC[] = {"

total = 0
failed = []


def chk(ok, msg):
    global total
    total += 1
    if not ok:
        failed.append(msg)
        print("  FAIL  %s" % msg)
    else:
        print("  ok    %s" % msg)


def read(path):
    return io.open(path, encoding="utf-8").read()


def wave_manager(j):
    wm = j.get("WaveManager", {})
    if not wm and j.get("Feature"):
        feats = {x.get("Name"): x.get("Data") or {} for x in j["Feature"]}
        wm = feats.get("Wave") or {}
    return wm


def pck_rows():
    pck = Pck(PCK)
    rx = re.compile(r"Asset/Config/Level/TowerDefense/Chapter(\d+)/Level(\d+)_(\d+)\.json$")
    out = []
    for e in pck.entries:
        m = rx.search(e["path"])
        if not m:
            continue
        ch, lv = int(m.group(1)), int(m.group(3))
        j = json.loads(pck.read(e).decode("utf-8-sig"))
        for wi, wv in enumerate(wave_manager(j).get("Wave", [])):
            for ev in wv.get("Event", []):
                if ev.get("EventName") != "BungiSpawnZombie":
                    continue
                v = ev.get("Value") or {}
                pos = v.get("SpawnPos") or {}
                out.append(((ch, lv), wi, int(float(v.get("ZombieNum", 1))),
                            int(float(pos.get("x", 0))), int(float(pos.get("y", 0))),
                            int(float(pos.get("z", 0))), int(float(pos.get("w", 0))),
                            1 if (v.get("hypnoses") or v.get("Hypnoses")) else 0,
                            tuple(str(z) for z in (v.get("ZombieNames") or []))))
    return out


def table_rows(text):
    pools = {}
    for m in re.finditer(r"static const char \*const (L\d+_\d+_AD_POOL_\d+)\[\] = \{ (.*?) \};", text):
        pools[m.group(1)] = tuple(re.findall(r'"([^"]+)"', m.group(2)))
    rows = []
    for m in re.finditer(
            r'\t\{ "(Level\d+_\d+)", (\d+), 2, (\d+), (\d+), (\d+), (\d+), (\d+), (\d+), '
            r'(L\d+_\d+_AD_POOL_\d+), (\d+), 0 \},', text):
        lvl, wave, num = m.group(1), int(m.group(2)), int(m.group(3))
        col0, row0, col1, row1, hypno = [int(m.group(i)) for i in range(4, 9)]
        pool = pools.get(m.group(9))
        ch, lv = [int(x) for x in lvl.replace("Level", "").split("_")]
        rows.append(((ch, lv), wave, num, col0, row0, col1, row1, hypno, pool))
    return rows, pools


def main():
    text = read(HDR)

    print("A. 空投数据与 pck 原始逐条比对")
    want = pck_rows()
    got, pools = table_rows(text)
    chk(len(got) == len(want), "条目数 %d == pck 事件数 %d" % (len(got), len(want)))
    chk(sorted(got) == sorted(want), "62 条逐字段（关卡/波号/数量/矩形/阵营/池）完全一致")
    chk(sum(r[2] for r in got) == 234, "声明僵尸总数 = 234（实际 %d）" % sum(r[2] for r in got))
    lvls = sorted(set(r[0] for r in got))
    chk(lvls[0][0] == 5 and lvls[-1][0] == 6, "覆盖章节 = Ch5/Ch6（%d 关）" % len(lvls))

    print("B. 计数一致性")
    m = re.search(r"#define CHALLENGE_DYNAMIC_COUNT (\d+)", text)
    ti = text.index(TABLE_START) + len(TABLE_START)
    body = text[ti:text.index("\n};", ti)]
    n_all = len(re.findall(r"^\t\{ \"", body, re.M))
    chk(m and int(m.group(1)) == n_all, "表内条目 %d == 计数宏 %s" % (n_all, m.group(1) if m else "?"))
    chk(n_all == 836, "总条目 = 836（774 + 62）")

    print("C. 原有 774 条零改动")
    if os.path.exists(BAK):
        old = read(BAK)
        def tbody(t):
            i = t.index(TABLE_START) + len(TABLE_START)
            return t[i:t.index("\n};", i)]
        old_body = tbody(old)
        kept = [ln for ln in tbody(text).splitlines()
                if not ln.startswith("\t/* v337")
                and not re.match(r'\t\{ "Level[56]_\d+", \d+, 2,', ln)]
        chk("\n".join(kept) == old_body, "过滤 v337 新增行后与备份逐字节一致")
        chk(len(re.findall(r"^\t\{ \"", old_body, re.M)) == 774, "备份表体仍是 774 条")
    else:
        chk(False, "缺少备份 %s" % BAK)

    print("D. 关卡波次表零改动")
    try:
        out = subprocess.check_output(["git", "status", "--short", "native/src/orig/td_levels_data.h"],
                                      cwd=ROOT).decode().strip()
        chk(out == "", "td_levels_data.h 相对 git 无改动")
    except Exception as exc:
        chk(False, "git 检查失败: %s" % exc)

    print("E. 池内僵尸名可解析")
    zh = read(os.path.join(ROOT, "native/src/orig/td_zombie.h"))
    al = read(os.path.join(ROOT, "native/src/orig/td_zombie_alias.h"))
    defs = set(re.findall(r'\{ "([A-Za-z0-9_]+)",\s*[\d.]+f,', zh))
    alias = dict(re.findall(r'\{ "([A-Za-z0-9_]+)", "([A-Za-z0-9_]+)" \}', al))
    bad = []
    for _, pool in pools.items():
        for nm in pool:
            if nm in defs:
                continue
            tgt = alias.get(nm)
            if not (tgt and tgt in defs):
                bad.append(nm)
    chk(not bad, "空投池全部名字有定义/别名（异常: %s）" % (sorted(set(bad)) or "无"))

    print("F. 运行时接线锚点")
    cw = read(os.path.join(ROOT, "native/src/gameplay/challenge_wave.c"))
    chk("else if (d->mode == 2)" in cw, "challenge_wave.c 有 mode=2 展开分支")
    chk("out[n].mode = 2;" in cw and "cells[idx] = cells[--ncells];" in cw,
        "mode=2 按格子不放回抽样（还原原作 spawnPositions.Remove）")
    bw = read(os.path.join(ROOT, "native/src/battle/battle_wave.c"))
    chk("if (extra[ei].mode == 2)" in bw and "spawn_bungi_airdrop" in bw,
        "battle_wave.c 把 mode=2 路由到空投生成")
    bc = read(os.path.join(ROOT, "native/src/battle/battle.c"))
    chk("static int spawn_bungi_airdrop(" in bc, "battle.c 实现 spawn_bungi_airdrop")
    chk("spawn_zombie_frozen, spawn_bungi_airdrop}" in bc, "效果表已注册空投回调")
    chk('ztype_by_name("ZombieBungi")' in bc, "载体复用 ZombieBungi（不新增素材）")
    chk("p->airdrop = 1;" in bc and "c->bungi_carry = 1;" in bc,
        "payload 进入下落态、载体打上 carry 标记")
    bg = read(os.path.join(ROOT, "native/src/battle/battle_zombie_bungee.c"))
    chk("if (z->bungi_carry)" in bg and "z->bungi_state = 3;" in bg,
        "载体 Drop 到 payload 站立高度直接转 Rise（不偷植物）")
    chk("float battle_bungi_carry_end_z(int payload_type)" in bg,
        "载体终点高度 = payload 站立高度（防止穿透叠图）")
    bz = read(os.path.join(ROOT, "native/src/battle/battle_zombies.c"))
    chk("static int zombie_try_airdrop(Zombie *z, float dt)" in bz,
        "battle_zombies.c 有 payload 下落 tick")
    chk("if (zombie_try_airdrop(z, dt)) return 1;" in bz, "下落段已接入独占前置阶段")
    rd = read(os.path.join(ROOT, "native/src/battle/battle_render.c"))
    chk("if (z->drop_z > 0.0f) lift += S(z->drop_z);" in rd, "渲染按 drop_z 抬升")
    cm = read(os.path.join(ROOT, "native/src/battle/battle_common.h"))
    chk("if (z->airdrop) return 1;" in cm, "下落中不可被索敌/伤害（收在统一判定里）")
    hd = read(os.path.join(ROOT, "native/src/orig/td_challenge_levels.h"))
    chk("int mode;   /* v337：来源模式。" in hd, "ChallengeWaveSpawn 增加 mode 字段")

    print("\n结果：%d 通过 / %d 失败" % (total - len(failed), len(failed)))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
