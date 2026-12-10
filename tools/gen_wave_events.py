#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v132：把原作波次事件（MapChange / TipsPlay / RuneStorm / ...）编成静态表。

背景：gen_challenge_level.py 只消费 4 类「出怪 / 墓碑」事件，其余 8 类一直
落在 events_ignored 里（挑战关 20 个，全库 199 个）。主线表 td_levels_data.h
由 gen_levels.py 生成且含手工调整、禁止重跑，所以这里另出一张**独立**事件表
native/src/orig/td_wave_events.h，按 (level->name, wave) 在运行时查询，
不改动任何既有表，也不与主线/挑战/小游戏关卡表耦合。

原作语义（PVZ_Hybrid/pvz_src_decompiled/pvz_src/）：
  MapChange                    TowerDefenseLevelEventMapChange.Execute -> MapChange(mapName,duration,delay)
  TipsPlay                     TowerDefenseManager.TipsPlay(text, duration)
  RuneStorm                    TowerDefenseLevelEventRuneStorm + RuneStormEffect
                               Red 5% maxHp/s、Green +50hp/s、Blue 半速、
                               Purple 植物睡眠/僵尸眩晕、Orange 5 格+5 僵尸各 500 护盾
  CoralTrioSpawn               TrioAmbushRuntime.Schedule(coral) 2s 后 3 只
                               (ZombieNormal/Cone/Bucket 权重 40/40/20) 从右侧 4 列冒出
  CreateProtal                 TowerDefenseBattleFeaturePortal.PortalCreate(shape, posRange, changeTime)
  ChangeProtalPos              PortalChangePos()：重新随机一对门格
  CurrentMapFunctionExecute    TowerDefenseMap.LineUseSet(line, open)，1-based 行号
  CurrentMapUseStripe          UseStripe(row)：该行画条纹
只产一个头文件，不写任何中间数据。
"""
import os
import sys
import json
import io
import collections

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pvztool.formats.pck_tool import Pck
from pvz_i18n import Translation

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PCK = os.path.join(ROOT, "PVZ_Hybrid", "植物大战僵尸杂交重制版",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
TRANS = os.path.join(ROOT, "work", "trans-zh.bin")
OUT = os.path.join(ROOT, "native", "src", "orig", "td_wave_events.h")
PREFIX = "Asset/Config/Level/TowerDefense/"

KINDS = {
    "MapChange":                  "WAVE_EV_MAP_CHANGE",
    "TipsPlay":                   "WAVE_EV_TIPS",
    "RuneStorm":                  "WAVE_EV_RUNE",
    "CoralTrioSpawn":             "WAVE_EV_CORAL_TRIO",
    "CreateProtal":               "WAVE_EV_CREATE_PORTAL",
    "ChangeProtalPos":            "WAVE_EV_PORTAL_CHANGE",
    "CurrentMapFunctionExecute":  "WAVE_EV_LINE_USE",
    "CurrentMapUseStripe":        "WAVE_EV_STRIPE",
}

# 未本地化的 UI key 兜底（pck 里 TipsPlay.Text 既有中文也有 key）
KEY_FALLBACK = {
    "TOWERDEFENSE_TIPS_NIGHT":       "夜幕降临",
    "TOWERDEFENSE_TIPS_DAY":         "天亮了",
    "TOWERDEFENSE_TIPS_AFTERNOON":   "午后",
    "TOWERDEFENSE_TIPS_NIGHT_DEEP":  "深夜",
}


def waves_of(j):
    """两套关卡格式的波次数组（与 gen_challenge_level.parse 同口径）。"""
    if j.get("Feature"):
        feat = {f.get("Name"): (f.get("Data") or {})
                for f in (j.get("Feature") or [])}
        return (feat.get("Wave") or {}).get("Wave") or []
    return (j.get("WaveManager") or {}).get("Wave") or []


def cstr(s):
    s = str(s or "")
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", " ") + '"'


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


def truthy(v):
    return v is True or v == 1 or str(v).lower() == "true"


def encode(level, wi, ev, trans):
    en = str(ev.get("EventName") or "")
    if en not in KINDS:
        return None
    v = ev.get("Value") or {}
    if not isinstance(v, dict):
        v = {}
    s, a, b, c, d, f = "", 0, 0, 0, 0, 0.0
    if en == "MapChange":
        s = str(v.get("MapName") or "")
        f = as_float(v.get("Duration"), 0.0)
        a = as_int(v.get("Delay"), 0)
    elif en == "TipsPlay":
        s = str(v.get("Text") or "")
        f = as_float(v.get("Duration"), 2.0)
        if s.startswith("TOWERDEFENSE_"):
            tr = None
            try:
                tr = trans.get(s)
            except Exception:
                tr = None
            s = (tr if tr and tr != s else None) or KEY_FALLBACK.get(s, s)
    elif en == "RuneStorm":
        s = str(v.get("Type") or "Random")
        a = round(as_float(v.get("DurationMin"), 10.0) * 10)
        b = round(as_float(v.get("DurationMax"), 15.0) * 10)
        c = round(as_float(v.get("FormingDelay"), 2.0) * 10)
    elif en == "CreateProtal":
        s = str(v.get("Shape") or "Square")
        f = as_float(v.get("ChangeTime"), 0.0)
        p = v.get("PosRange") or {}
        a, b, c, d = (as_int(p.get("x"), 1), as_int(p.get("y"), 1),
                      as_int(p.get("z"), 9), as_int(p.get("w"), 5))
    elif en == "CurrentMapFunctionExecute":
        s = str(v.get("FunctionName") or "")
        val = v.get("Value") or []
        if not isinstance(val, (list, tuple)):
            val = [val]
        a = as_int(val[0], 0) if len(val) > 0 else 0
        b = 1 if len(val) > 1 and truthy(val[1]) else 0
    elif en == "CurrentMapUseStripe":
        row = v.get("Row")
        if isinstance(row, (list, tuple)) and row:
            row = row[0]
        a = as_int(row, 0)
    return (level, wi, KINDS[en], s, a, b, c, d, f)


def main():
    pk = Pck(PCK)
    trans = None
    if os.path.exists(TRANS):
        try:
            trans = Translation(TRANS)
        except Exception:
            trans = None
    rows, seen = [], set()
    by_kind = collections.Counter()
    by_cat = collections.Counter()
    files = [e for e in pk.entries
             if e["path"].startswith(PREFIX) and e["path"].endswith(".json")
             and not e["path"].endswith("_D.json")]
    for e in sorted(files, key=lambda x: x["path"]):
        p = e["path"]
        cat = p[len(PREFIX):].split("/")[0]
        stem = os.path.splitext(os.path.basename(p))[0]
        try:
            j = json.loads(pk.read(e).decode("utf-8-sig"))
        except Exception:
            continue
        names = [stem]
        alt = str(j.get("Name") or "")
        if alt and alt != stem:
            names.append(alt)
        for wi, w in enumerate(waves_of(j)):
            if not isinstance(w, dict):
                continue
            for ev in (w.get("Event") or []):
                if not isinstance(ev, dict):
                    continue
                r = encode(stem, wi, ev, trans)
                if not r:
                    continue
                by_kind[r[2]] += 1
                by_cat[cat] += 1
                for nm in names:
                    key = (nm, wi, r[2], r[3], r[4], r[5], r[6], r[7], r[8])
                    if key in seen:
                        continue
                    seen.add(key)
                    rows.append((nm,) + r[1:])

    L = []
    L.append("/* td_wave_events.h —— 波次事件表（由 tools/gen_wave_events.py 从 pck 生成，勿手改）")
    L.append(" * v132：覆盖主线 / 挑战 / 小游戏 / 生存等全部关卡的 8 类非出怪事件。")
    L.append(" * 运行时按 (level->name, wave_idx) 查询，见 gameplay/wave_events.c。 */")
    L.append("#ifndef TD_WAVE_EVENTS_H")
    L.append("#define TD_WAVE_EVENTS_H")
    L.append("")
    L.append("typedef enum {")
    L.append("    WAVE_EV_MAP_CHANGE = 1,   /* s=地图名 f=过渡时长 a=延迟 */")
    L.append("    WAVE_EV_TIPS,             /* s=提示文本 f=显示秒数 */")
    L.append("    WAVE_EV_RUNE,             /* s=颜色 a/b/c=min/max/forming(x10) */")
    L.append("    WAVE_EV_CORAL_TRIO,       /* 2 秒后右侧 3 只僵尸 */")
    L.append("    WAVE_EV_CREATE_PORTAL,    /* s=形状 a..d=矩形 f=换位周期 */")
    L.append("    WAVE_EV_PORTAL_CHANGE,    /* 立即重新随机门格 */")
    L.append("    WAVE_EV_LINE_USE,         /* s=函数名 a=行(1-based) b=开/关 */")
    L.append("    WAVE_EV_STRIPE            /* a=行(1-based) */")
    L.append("} TDWaveEventKind;")
    L.append("")
    L.append("typedef struct {")
    L.append("    const char *level;")
    L.append("    unsigned short wave;")
    L.append("    unsigned char kind;")
    L.append("    const char *s;")
    L.append("    short a, b, c, d;")
    L.append("    float f;")
    L.append("} TDWaveEvent;")
    L.append("")
    L.append("static const TDWaveEvent WAVE_EVENTS[] = {")
    for r in rows:
        L.append('    { %s, %d, %s, %s, %d, %d, %d, %d, %.2ff },' %
                 (cstr(r[0]), r[1], r[2], cstr(r[3]),
                  r[4], r[5], r[6], r[7], r[8]))
    L.append("};")
    L.append("")
    L.append("#define WAVE_EVENT_COUNT ((int)(sizeof(WAVE_EVENTS) / sizeof(WAVE_EVENTS[0])))")
    L.append("#endif /* TD_WAVE_EVENTS_H */")
    io.open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
    print("levels=%d events=%d bytes=%d" % (len(files), len(rows), os.path.getsize(OUT)))
    print("by kind:", ", ".join("%s=%d" % kv for kv in sorted(by_kind.items())))
    print("by category:", ", ".join("%s=%d" % kv for kv in sorted(by_cat.items())))


if __name__ == "__main__":
    main()
