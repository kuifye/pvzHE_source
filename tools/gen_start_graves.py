#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_start_graves.py —— 导出「开局就立在场上的」占格障碍事件表

【为什么需要这张表】
原作 GravestoneCreateRandom 事件挂在两个完全不同的时机：

  1) Event.EventInit / EventReady / EventStart —— 进关时（开局）铺好，
     玩家一进场这些占格障碍就已经立在场上；
  2) WaveManager.Wave[].Event[]              —— 某一波开始时才长出来。

tools/gen_grave_tables.py 只扫 (2)，产出 td_grave_events.h；
tools/gen_hammer_levels.py 单独补了「锤僵尸」3 关的 (1)。
其余所有关卡的 (1) 一直没人接：开局本该立在右侧几列的障碍全空，
于是「明明是石头 / 墓碑地形却能种植物」。第七章宝藏岛 16 关是最早
报出来的，但同一个缺口在第二章（夜晚开局墓碑）、第八章（亡灵村打靶
墓碑）、挑战关与小游戏里同样存在。

【数据口径】
扫 Asset/Config/Level/TowerDefense/ 下全部关卡 json，排除：
  · *_D.json              —— 生存/难度后半段，移植版不直接用；
  · 锤僵尸 3 关            —— MiniGames_Level14_1/2/3 已有
                              td_hammer_levels.h::hammer_prepare() 铺碑，
                              再收会重复铺一遍；
  · Survival/ 与 Shooting/ —— 移植版这两个模式不可达（生存是数据驱动
                              重建，关卡名是 SV_Lxxx 中文名；射击关无
                              入口），收进来也只是永远命中不了的死数据。
                              顺带避开了 Survival_Level16_* 里两个
                              td_gravestone.h 未登记的名字与 12 个候选名
                              超出 TD_START_GRAVE_MAX_NAMES 的问题。

收录范围（均为移植版可达、关卡名与 g_level->name 一致）：
  Chapter2 / Chapter7 / Chapter8 / Challenge(Diamond+Gold) / MiniGames。

GravestonePos 的 {x,y,z,w} 对应 1-based 闭区间 (x0,y0)-(x1,y1)，
与 Wave[] 那套完全同构（见 gen_hammer_levels.py 的交叉核对）。
运行时 battle_world_apply_start_graves() 循环这张表，按 level->name
匹配；同一关多条事件依次执行，spawn_grave_kind 自带同格判重。

用法：python3 tools/gen_start_graves.py [--root <项目根>] [--out <头文件>]
产物：native/src/orig/td_start_graves.h
"""
import argparse
import collections
import io
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_ROOT = os.path.dirname(HERE)
PCK_REL = "resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck"
OUT_REL = os.path.join("native", "src", "orig", "td_start_graves.h")

LEVEL_RE = re.compile(
    r"Asset/Config/Level/TowerDefense/(?P<sub>.+)/(?P<file>[^/]+)\.json$")
INIT_PHASES = ("EventInit", "EventReady", "EventStart")
MAX_NAMES = 6

# 移植版已有独立开局铺碑实现的关卡，不能重复收。
HAMMER_LEVELS = {
    "MiniGames_Level14_1", "MiniGames_Level14_2", "MiniGames_Level14_3",
}
# 移植版不可达的模式（关卡名对不上 g_level->name）。
SKIP_SUBDIR_PREFIXES = ("Survival", "Shooting")

# orig/td_gravestone.h 里登记的全部名字；未登记的会在运行时被
# battle_world_grave_info() 丢掉，生成阶段就拦住，避免又出现「静默空地」。
KNOWN_NAMES = {
    "ChestCoin", "ChestCoinGold",
    "GraveStoneDefault", "GraveStoneTarget", "GraveStoneTargetBomb",
    "GraveStoneTargetCold", "GraveStoneTargetGargantuar",
    "GraveStoneTargetGhost", "GraveStoneTargetHealth",
    "GraveStoneTargetMagnet", "GraveStoneTargetSheild",
    "GraveStoneTargetSkeleton",
    "RuneStones", "RuneStonesD", "RuneStonesDLow", "RuneStonesLow",
}


def skipped(sub, level):
    if level in HAMMER_LEVELS:
        return True
    return any(sub.startswith(p) for p in SKIP_SUBDIR_PREFIXES)


def collect(root):
    sys.path.insert(0, os.path.join(root, "tools"))
    from pvztool.formats.pck_tool import Pck

    pck = Pck(os.path.join(root, *PCK_REL.split("/")))
    rows = []
    for e in sorted(pck.entries, key=lambda x: x["path"]):
        path = e["path"]
        if path.endswith("_D.json"):
            continue
        m = LEVEL_RE.match(path)
        if not m:
            continue
        sub = m.group("sub")
        d = json.loads(pck.read(e).decode("utf-8-sig"))
        level = d.get("Name") or m.group("file")
        if skipped(sub, level):
            continue
        events = d.get("Event") or {}
        for phase in INIT_PHASES:
            for item in (events.get(phase) or []):
                if item.get("EventName") != "GravestoneCreateRandom":
                    continue
                v = item.get("Value") or {}
                gp = v.get("GravestonePos") or {}
                num = int(float(v.get("GravestoneNum") or 0))
                rect = tuple(int(float(gp.get(k) or 0))
                             for k in ("x", "y", "z", "w"))
                names = [n for n in (v.get("GravestoneNames") or []) if n]
                unknown = [n for n in names if n not in KNOWN_NAMES]
                if unknown:
                    raise RuntimeError("%s %s: 未登记的障碍名 %s"
                                       % (level, phase, unknown))
                if num <= 0 or not names or len(names) > MAX_NAMES:
                    raise RuntimeError("%s %s: num/names 异常 num=%d names=%s"
                                       % (level, phase, num, names))
                x0, y0, x1, y1 = rect
                # 上限 27 列 / 15 行 = 移植版 SuperBig 地图网格。
                if not (0 < x0 <= x1 <= 27 and 0 < y0 <= y1 <= 15):
                    raise RuntimeError("%s %s: 矩形越界 %s" % (level, phase, rect))
                rows.append(dict(level=level, sub=sub, phase=phase, num=num,
                                 x0=x0, y0=y0, x1=x1, y1=y1, names=names))
    return rows


def render(rows):
    L = []
    L.append("/* td_start_graves.h —— 自动生成，勿手改（tools/gen_start_graves.py）")
    L.append(" *")
    L.append(" * v190 全库扩展：所有关卡「开局就立着」的占格障碍")
    L.append(" * （符文石 / 宝箱 / 夜晚墓碑 / 亡灵村打靶墓碑）。原作把它们挂在")
    L.append(" * Event.EventInit / EventReady / EventStart，进关时一次性铺好；")
    L.append(" * td_grave_events.h 只收 Wave[].Event[] 里那些「某一波才长出来」")
    L.append(" * 的，两者互补。少了这张表，右侧几列开局全空，玩家能在不该种")
    L.append(" * 的石头 / 墓碑地形上种植物。")
    L.append(" *")
    L.append(" * 收录 Chapter2 / Chapter7 / Chapter8 / Challenge(Diamond+Gold) /")
    L.append(" * MiniGames 中移植版可达的关卡。排除：*_D.json；锤僵尸 3 关")
    L.append(" * （走 td_hammer_levels.h::hammer_prepare）；Survival 与 Shooting")
    L.append(" * （移植版不可达，关卡名对不上 g_level->name）。")
    L.append(" *")
    L.append(" * x0/y0/x1/y1 为 1-based 闭区间（列, 行），语义同 TDGraveEvent；")
    L.append(" * num 为要生成的个数，names 为候选障碍名，运行时随机挑空格与名字。")
    L.append(" */")
    L.append("#ifndef TD_START_GRAVES_H")
    L.append("#define TD_START_GRAVES_H")
    L.append("")
    L.append("#define TD_START_GRAVE_MAX_NAMES %d" % MAX_NAMES)
    L.append("")
    L.append("typedef struct {")
    L.append("\tconst char *level;        /* 关卡名（g_level->name） */")
    L.append("\tunsigned char x0, y0;     /* 1-based 闭区间左上（列, 行） */")
    L.append("\tunsigned char x1, y1;     /* 1-based 闭区间右下（列, 行） */")
    L.append("\tunsigned char num;        /* GravestoneNum */")
    L.append("\tunsigned char name_count; /* names 有效个数 */")
    L.append("\tconst char *names[TD_START_GRAVE_MAX_NAMES];")
    L.append("} TDStartGrave;")
    L.append("")
    L.append("static const TDStartGrave TD_START_GRAVES[] = {")
    for r in rows:
        ns = list(r["names"]) + ["0"] * (MAX_NAMES - len(r["names"]))
        L.append('\t{ "%s", %d, %d, %d, %d, %d, %d, { %s } },   /* %s %s */'
                 % (r["level"], r["x0"], r["y0"], r["x1"], r["y1"],
                    r["num"], len(r["names"]), ", ".join(
                        ('"%s"' % n) if n != "0" else "0" for n in ns),
                    r["sub"], r["phase"]))
    L.append("};")
    L.append("#define TD_START_GRAVE_COUNT %d" % len(rows))
    L.append("")
    L.append("#endif /* TD_START_GRAVES_H */")
    L.append("")
    return "\n".join(L)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=DEFAULT_ROOT)
    ap.add_argument("--out", default=os.path.join(DEFAULT_ROOT, OUT_REL))
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    rows = collect(root)
    text = render(rows)
    out = os.path.abspath(a.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with io.open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)

    by_sub = collections.defaultdict(lambda: [0, set()])
    for r in rows:
        by_sub[r["sub"]][0] += 1
        by_sub[r["sub"]][1].add(r["level"])
    levels = set(r["level"] for r in rows)
    print("开局障碍事件 %d 条，覆盖 %d 关：" % (len(rows), len(levels)))
    for sub in sorted(by_sub):
        n, lv = by_sub[sub]
        print("  %-24s %3d 条  %3d 关" % (sub, n, len(lv)))
    print("wrote", out)


if __name__ == "__main__":
    main()
