#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_portal_levels.py —— 从 pck 关卡 json 提取「传送门」事件，生成独立静态表。

为什么单独一张表：tools/gen_wave_events.py 只遍历 WaveManager.Wave[i].Event，
而原作 CreateProtal 绝大多数写在 Event.EventStart / Event.EventReady（开局），
所以「保护传送门」这 6 关在 td_wave_events.h 里一条都没有 —— 门根本没生成。
本脚本扫全部三个位置 + 波次事件，产 td_portal_levels.h，不改任何既有表。

逆向依据：
  TowerDefenseBattleFeaturePortal.PortalCreate(shape, posRange, changeTime)
  TowerDefenseLevelEventCreateProtal / ChangeProtalPos
  TowerDefensePortal.Init / ChangePos: 一对门从 posRange 里随机取两个不同格，
    且排除其它 Portal 已占格；changeTime 秒后先 Dissapper 再 Appear+Pulse。

用法：python3 tools/gen_portal_levels.py
产物：native/src/orig/td_portal_levels.h、work/portal_levels_report.json
"""
import io
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from pvztool.formats.pck_tool import Pck   # noqa: E402

PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
PREFIX = "Asset/Config/Level/TowerDefense/"
OUT = os.path.join(ROOT, "native", "src", "orig", "td_portal_levels.h")
REPORT = os.path.join(ROOT, "work", "portal_levels_report.json")

SHAPES = {"Circle": 0, "Square": 1, "Rhombus": 2}
# 原作 C# 写 "Dissappar"，.res 里是 "Dissapper"；本表只存门形，不受拼写影响。


def as_int(v, default=0):
    try:
        return int(float(v))
    except (TypeError, ValueError):
        return default


def as_float(v, default=0.0):
    try:
        return float(v)
    except (TypeError, ValueError):
        return default


def cstr(s):
    s = str(s or "")
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    pck = Pck(PCK)
    files = [e for e in pck.entries
             if e["path"].startswith(PREFIX) and e["path"].endswith(".json")
             and not e["path"].endswith("_D.json")]
    spawns, changes, seen = [], [], set()
    for entry in sorted(files, key=lambda x: x["path"]):
        stem = os.path.splitext(os.path.basename(entry["path"]))[0]
        try:
            j = json.loads(pck.read(entry).decode("utf-8-sig"))
        except Exception:
            continue
        runtime_names = [stem]
        alt = str(j.get("Name") or "")
        if alt and alt not in runtime_names:
            runtime_names.append(alt)

        def handle(ev, wave):
            if not isinstance(ev, dict):
                return
            name = str(ev.get("EventName") or "")
            v = ev.get("Value") or {}
            if not isinstance(v, dict):
                v = {}
            if name == "CreateProtal":
                shape = SHAPES.get(str(v.get("Shape") or "Square"), 1)
                p = v.get("PosRange") or {}
                x0 = as_int(p.get("x"), 1)
                y0 = as_int(p.get("y"), 1)
                x1 = as_int(p.get("z"), 9)
                y1 = as_int(p.get("w"), 5)
                ct = as_float(v.get("ChangeTime"), 0.0)
                for nm in runtime_names:
                    key = (nm, wave, shape, x0, y0, x1, y1, ct)
                    if key in seen:
                        continue
                    seen.add(key)
                    spawns.append((nm, wave, shape, x0, y0, x1, y1, ct))
            elif name == "ChangeProtalPos":
                for nm in runtime_names:
                    key = (nm, wave)
                    if key in seen:
                        continue
                    seen.add(key)
                    changes.append((nm, wave))

        ev = j.get("Event") or {}
        if isinstance(ev, dict):
            # EventInit / EventReady / EventStart 都是开局阶段，统一 wave=-1
            for slot in ("EventInit", "EventReady", "EventStart"):
                for e in (ev.get(slot) or []):
                    handle(e, -1)
        # 主线第 9/10 章用 Feature[Wave].Wave，其余用 WaveManager.Wave
        # （与 tools/gen_wave_events.py 的 waves_of() 同口径）。
        if j.get("Feature"):
            feat = {f.get("Name"): (f.get("Data") or {})
                    for f in (j.get("Feature") or [])}
            waves = (feat.get("Wave") or {}).get("Wave") or []
        else:
            waves = ((j.get("WaveManager") or {}).get("Wave") or [])
        for wi, w in enumerate(waves):
            if not isinstance(w, dict):
                continue
            for e in (w.get("Event") or []):
                handle(e, wi)

    # Python 排序是稳定的：只按 (关卡, 波次) 排，同关同波内保留 pck 事件顺序。
    # 原作 PortalCreate 依次调用、先开门的先占格子；若按 shape 重排，
    # MiniGames_Level10_2 的 Square -> Circle 会被换成 Circle -> Square。
    spawns.sort(key=lambda r: (r[0], r[1]))
    changes.sort(key=lambda r: (r[0], r[1]))
    lines = [
        "/* 自动生成，勿手改 —— tools/gen_portal_levels.py 从 pck 关卡 json 提取。",
        " * 原作：TowerDefenseBattleFeaturePortal.PortalCreate(shape,posRange,changeTime)",
        " *       TowerDefenseLevelEventCreateProtal / ChangeProtalPos。",
        " * 本表独立于 td_wave_events.h：后者只收 Wave[i].Event，漏掉了 EventStart/Ready。",
        " * wave = -1 表示开局（battle_start 里一次性创建）；>=0 表示该波发波时创建。",
        " * shape: 0=Circle 1=Square 2=Rhombus；矩形为 1-based (x0,y0)-(x1,y1)。 */",
        "#ifndef TD_PORTAL_LEVELS_H",
        "#define TD_PORTAL_LEVELS_H",
        "",
        "typedef struct {",
        "    const char *level;",
        "    short wave;",
        "    unsigned char shape;",
        "    short x0, y0, x1, y1;",
        "    float change_time;",
        "} TDPortalSpawn;",
        "",
        "typedef struct { const char *level; short wave; } TDPortalChange;",
        "",
        "static const TDPortalSpawn TD_PORTAL_SPAWNS[] = {",
    ]
    for nm, wave, shape, x0, y0, x1, y1, ct in spawns:
        lines.append("    { %s, %d, %d, %d, %d, %d, %d, %.2ff }," %
                     (cstr(nm), wave, shape, x0, y0, x1, y1, ct))
    lines += [
        "};",
        "#define TD_PORTAL_SPAWN_COUNT ((int)(sizeof(TD_PORTAL_SPAWNS)/sizeof(TD_PORTAL_SPAWNS[0])))",
        "",
        "static const TDPortalChange TD_PORTAL_CHANGES[] = {",
    ]
    for nm, wave in changes:
        lines.append("    { %s, %d }," % (cstr(nm), wave))
    lines += [
        "};",
        "#define TD_PORTAL_CHANGE_COUNT ((int)(sizeof(TD_PORTAL_CHANGES)/sizeof(TD_PORTAL_CHANGES[0])))",
        "",
        "#endif /* TD_PORTAL_LEVELS_H */",
        "",
    ]
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with io.open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    report = {
        "source": os.path.relpath(PCK, ROOT).replace("\\", "/"),
        "levels": sorted(set(r[0] for r in spawns)),
        "spawns": [dict(level=r[0], wave=r[1], shape=r[2],
                        posRange=[r[3], r[4], r[5], r[6]], changeTime=r[7])
                   for r in spawns],
        "changes": [dict(level=r[0], wave=r[1]) for r in changes],
    }
    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with io.open(REPORT, "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    print("levels=%d spawns=%d changes=%d" %
          (len(report["levels"]), len(spawns), len(changes)))


if __name__ == "__main__":
    main()
