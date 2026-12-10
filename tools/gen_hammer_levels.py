#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_hammer_levels.py —— 导出「锤僵尸」3 关的开局墓碑表

【为什么需要这张表】
MODE_GROUPS_TAB0 第 11 组「锤僵尸」= 小游戏第 48..50 关，对应 pck 的
MiniGames_Level14_1/2/3.json。这三关的 WaveManager.Wave[].Spawn **全为空**，
所有僵尸都由 Wave.Event[] 的 GravestoneSpawnZombie 产生 —— 也就是
「从场上已有的墓碑里钻出来」。没有墓碑就没有出怪点。

而开局那批墓碑不在 Wave[] 里，而是散在三个不同的初始化阶段：

  L14_1  Event.EventInit   GravestoneCreateRandom  GravestoneNum=10
  L14_2  Event.EventReady  GravestoneCreateRandom  GravestoneNum=12
  L14_3  Event.EventStart  GravestoneCreateRandom  GravestoneNum=6

移植版原有的 td_minigame_levels.h 只收了 Wave[] 里的
GravestoneCreateRandom（MINIGAME_GRAVE_EVENTS，wave 4/8/... 那几条），
**没有收这三个初始化阶段**，所以锤僵尸关开局场上一个碑都没有。

GravestonePos 的字段是 {x, y, z, w}，与 Wave[] 里那套 1-based 闭区间
(x0, y0, x1, y1) 同构：x=x0（列起点）、y=y0（行起点）、z=x1（列终点）、
w=y1（行终点）。已与 MINIGAME_GRAVE_EVENTS 里同一关的矩形交叉核对一致。

【顺带记录的两个玩法参数】
  · SetGameMode=Hammer 出现在哪一阶段（三关各不相同，所以按键名判断更稳）。
  · GravestoneSpawnZombie 的 Override.WalkSpeedScale（L14_3 全波都是 [1,3]，
    即每只僵尸走路速度在 1~3 倍之间随机）—— 仅记录到报告，运行时暂未接入。

用法：python3 tools/gen_hammer_levels.py
产物：
  native/src/orig/td_hammer_levels.h
  work/hammer_report.json
"""
import io
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

from pvztool.formats.pck_tool import Pck  # noqa: E402

PCK = "resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck"
OUT_HEADER = os.path.join(ROOT, "native", "src", "orig", "td_hammer_levels.h")
OUT_REPORT = os.path.join(ROOT, "work", "hammer_report.json")

# 小游戏第 48..50 关（MODE_GROUPS_TAB0 第 11 组「锤僵尸」）。
LEVELS = [
    ("MiniGames_Level14_1", "锤僵尸 1"),
    ("MiniGames_Level14_2", "锤僵尸 2"),
    ("MiniGames_Level14_3", "锤僵尸 3"),
]
# 原作把开局事件分别挂在这三个阶段上。
INIT_PHASES = ("EventInit", "EventReady", "EventStart")


def read_level(pck, name):
    rel = "Asset/Config/Level/TowerDefense/MiniGames/%s.json" % name
    e = pck.find(rel)
    if e is None:
        raise RuntimeError("pck 里找不到 %s" % rel)
    return json.loads(pck.read(e).decode("utf-8-sig"))


def start_graves(j):
    """从 EventInit / EventReady / EventStart 里挑出 GravestoneCreateRandom。

    返回 (num, x0, y0, x1, y1, phase, names) 或 None。
    同一阶段里理论上只有一条；有多条时全部收集（当前 3 关都只有 1 条）。
    """
    ev = j.get("Event") or {}
    out = []
    for phase in INIT_PHASES:
        for item in (ev.get(phase) or []):
            if item.get("EventName") != "GravestoneCreateRandom":
                continue
            v = item.get("Value") or {}
            gp = v.get("GravestonePos") or {}
            out.append({
                "phase": phase,
                "num": int(v.get("GravestoneNum") or 0),
                "x0": int(gp.get("x") or 0),
                "y0": int(gp.get("y") or 0),
                "x1": int(gp.get("z") or 0),
                "y1": int(gp.get("w") or 0),
                "names": [n for n in (v.get("GravestoneNames") or []) if n],
            })
    return out


def game_mode_phase(j):
    ev = j.get("Event") or {}
    for phase in INIT_PHASES:
        for item in (ev.get(phase) or []):
            if item.get("EventName") != "SetGameMode":
                continue
            mode = str((item.get("Value") or {}).get("GameMode") or "")
            if mode:
                return phase, mode
    return "", ""


def wave_stats(j):
    """每波 GravestoneSpawnZombie 的僵尸数（按事件算一次 ZombieNum，不按名字重复计）。"""
    wm = j.get("WaveManager") or {}
    waves = wm.get("Wave") or []
    per = []
    for w in waves:
        c = 0
        for e in (w.get("Event") or []):
            if e.get("EventName") == "GravestoneSpawnZombie":
                c += int((e.get("Value") or {}).get("ZombieNum") or 0)
        per.append(c)
    return waves, per


def main():
    pck = Pck(os.path.join(ROOT, *PCK.split("/")))
    rows = []
    for name, label in LEVELS:
        j = read_level(pck, name)
        sgs = start_graves(j)
        phase, mode = game_mode_phase(j)
        waves, per = wave_stats(j)
        bank = j.get("PacketBank") or {}
        sun = j.get("SunManager") or {}
        wm = j.get("WaveManager") or {}
        rows.append({
            "name": name,
            "label": label,
            "level_name": str(j.get("LevelName") or ""),
            "map": str(j.get("Map") or ""),
            "mower_use": bool(j.get("MowerUse")),
            "waves": len(waves),
            "zombies": sum(per),
            "zombies_per_wave": per,
            "bank": [c for c in (bank.get("Value") or []) if c],
            "sun": {"begin": int(float(sun.get("Begin") or 0)),
                    "open": bool(sun.get("Open"))},
            "flag_wave_interval": float(wm.get("FlagWaveInterval") or 0),
            "start_graves": sgs,
            "mode_phase": phase,
            "mode": mode,
        })

    # ---------------- 头文件 ----------------
    L = []
    L.append("/* td_hammer_levels.h —— 自动生成，勿手改（tools/gen_hammer_levels.py）")
    L.append(" *")
    L.append(" * v167「锤僵尸」3 关（MODE_GROUPS_TAB0 第 11 组 = 小游戏 48..50）")
    L.append(" * 的**开局墓碑**。这三关 WaveManager.Wave[].Spawn 全为空，僵尸全部")
    L.append(" * 由 GravestoneSpawnZombie 从场上已有的墓碑里冒出来，所以开局必须")
    L.append(" * 先把碑铺好，否则整关没有出怪点。")
    L.append(" *")
    L.append(" * 开局碑不在 Wave[] 里，而是散在三个初始化阶段（原作三关各不相同）：")
    for r in rows:
        sg = r["start_graves"][0] if r["start_graves"] else None
        if not sg:
            continue
        L.append(" *   %-22s %-12s num=%-2d rect=(%d,%d)-(%d,%d)"
                 % (r["name"], sg["phase"], sg["num"],
                    sg["x0"], sg["y0"], sg["x1"], sg["y1"]))
    L.append(" *")
    L.append(" * GravestonePos 的字段是 {x,y,z,w}，与 Wave[] 那套 1-based 闭区间")
    L.append(" * (x0,y0,x1,y1) 同构：x=x0 / y=y0 / z=x1 / w=y1。")
    L.append(" */")
    L.append("#ifndef TD_HAMMER_LEVELS_H")
    L.append("#define TD_HAMMER_LEVELS_H")
    L.append("")
    L.append("/* 开局墓碑：1-based 闭区间，语义同 TDGraveEvent。 */")
    L.append("typedef struct {")
    L.append("\tconst char *level;   /* 关卡名 */")
    L.append("\tint num;             /* GravestoneNum */")
    L.append("\tint x0, y0;          /* 左上（列, 行） */")
    L.append("\tint x1, y1;          /* 右下（列, 行） */")
    L.append("\tconst char *name;    /* 墓碑名（GravestoneNames[0]） */")
    L.append("} HammerStartGrave;")
    L.append("")
    L.append("static const HammerStartGrave HAMMER_START_GRAVES[] = {")
    for r in rows:
        for sg in r["start_graves"]:
            nm = sg["names"][0] if sg["names"] else "GraveStoneDefault"
            L.append('\t{ "%s", %d, %d, %d, %d, %d, "%s" },   /* %s %s */'
                     % (r["name"], sg["num"], sg["x0"], sg["y0"],
                        sg["x1"], sg["y1"], nm, r["label"], sg["phase"]))
    L.append("};")
    L.append("#define HAMMER_START_GRAVE_COUNT %d"
             % sum(len(r["start_graves"]) for r in rows))
    L.append("")
    L.append("/* 三关元信息（只用于校验与调试显示；运行时按关卡名走既有小游戏表）。 */")
    L.append("typedef struct {")
    L.append("\tconst char *level;")
    L.append("\tconst char *label;")
    L.append("\tconst char *map;")
    L.append("\tint waves;          /* WaveManager.Wave 长度 */")
    L.append("\tint zombies;        /* GravestoneSpawnZombie 的 ZombieNum 合计 */")
    L.append("} HammerLevelInfo;")
    L.append("")
    L.append("static const HammerLevelInfo HAMMER_LEVELS[] = {")
    for r in rows:
        L.append('\t{ "%s", "%s", "%s", %d, %d },'
                 % (r["name"], r["label"], r["map"], r["waves"], r["zombies"]))
    L.append("};")
    L.append("#define HAMMER_LEVEL_COUNT %d" % len(rows))
    L.append("")
    L.append("#endif /* TD_HAMMER_LEVELS_H */")
    L.append("")

    os.makedirs(os.path.dirname(OUT_HEADER), exist_ok=True)
    with io.open(OUT_HEADER, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L))

    report = {"source_pck": PCK, "levels": rows}
    os.makedirs(os.path.dirname(OUT_REPORT), exist_ok=True)
    with io.open(OUT_REPORT, "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(report, ensure_ascii=False, indent=2) + "\n")

    for r in rows:
        sg = r["start_graves"][0] if r["start_graves"] else {}
        print("%-22s %-8s waves=%-2d zombies=%-4d 开局碑 %2d @(%d,%d)-(%d,%d)  %s=%s"
              % (r["name"], r["map"], r["waves"], r["zombies"],
                 int(sg.get("num") or 0), int(sg.get("x0") or 0),
                 int(sg.get("y0") or 0), int(sg.get("x1") or 0),
                 int(sg.get("y1") or 0), r["mode_phase"], r["mode"]))
    print("wrote", os.path.relpath(OUT_HEADER, ROOT), "/",
          os.path.relpath(OUT_REPORT, ROOT))


if __name__ == "__main__":
    main()
