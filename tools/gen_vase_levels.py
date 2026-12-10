#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_vase_levels.py —— 【已退役 v191】从杂交版 pck 生成 40 关数据表。

砸罐子已改为原版 PVZ 一代 9 关，权威数据表由
tools/gen_vase_levels_original.py 生成。本脚本保留仅供追溯，main() 加了硬
退出守卫：重跑会用杂交版 40 关覆盖新表。确需恢复时先手工删除该守卫。

数据源
  Asset/Config/Level/TowerDefense/Vase/VaseLevel1..40.json
  （pck: resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck）

玩法口径（逆向依据）
  Prefab/TowerDefense/GameMode/…/TowerDefenseBattleProcessVase.cs
    · FinishMethod = "VASE"/"Vase" → CheckFinal()：全场罐子数量为 0 且
      植物阵营（GetCampTarget(PLANT)）里没有可算作目标的僵尸，才 TryFinish()。
    · FinishMethod = "WAVE"（仅 VaseLevel15「幸运罐子」）→ 走普通波次战斗，
      罐子由传送带当卡片发下来，不是开局铺罐；本表标 unsupported=1。
    · GameInit()：VaseManager.Shuffle=true 时把「格位 / 罐壳类型 / 罐内容」
      三个列表各自独立洗牌，再按内容类型挑罐壳 —— 详见 battle_vase.c。
    · 罐壳三型：VaseNormal(0) / VasePlant(1) / VaseZombie(2)，
      Plant/Zombie 罐壳会把内容图标画在罐身上（明牌提示）。

名字解析
  罐内容 PacketName 是「包的 saveKey」，可能是植物（PlantXxx）也可能是僵尸
  （ZombieXxx）。这里在**生成期**就解析成原生表索引，避免运行时按名字查表：
    > 0  → TD_PLANTS[packet-1]（1-based，与 td_plant.h 一致）
    < 0  → TD_ZOMBIE_DEFS[-(packet)-1]（0-based 取负再减一）
      0  → 解析失败（运行时按空罐处理，报告里会列出）
  解析顺序：td_plant.h / td_zombie.h 直连 → td_zombie_alias.h 别名 →
  「剥装饰后缀」启发式（SpecialHelmet / BlackHelmet / Helmet / Bucket /
  Cone / Screendoor / Shield）→ 少数已知缺失植物的显式映射
  （PlantPeaShooterBack → PlantPeaShooter，移植版没有反向豌豆射手）。

产物
  native/src/orig/td_vase_levels.h
  work/vase_levels_report.json
"""
import io
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

from pvztool.formats.pck_tool import Pck  # noqa: E402

PCK_REL = ("resources/hybrid_game/"
           "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
OUT_HEADER = os.path.join(ROOT, "native", "src", "orig", "td_vase_levels.h")
OUT_REPORT = os.path.join(ROOT, "work", "vase_levels_report.json")

PLANT_H = os.path.join(ROOT, "native", "src", "orig", "td_plant.h")
ZOMBIE_H = os.path.join(ROOT, "native", "src", "orig", "td_zombie.h")
ALIAS_H = os.path.join(ROOT, "native", "src", "orig", "td_zombie_alias.h")

SHELL = {"Normal": 0, "Plant": 1, "Zombie": 2}

# 移植版缺的植物：显式映射（报告里单列，便于以后补齐）
PLANT_FALLBACK = {
    "PlantPeaShooterBack": "PlantPeaShooter",   # 反向豌豆射手：移植版无此株
}

# 「剥装饰后缀」启发式的后缀表（长的先剥）
ARMOR_SUFFIXES = ("SpecialHelmet", "BlackHelmet", "Helmet", "Bucket",
                  "Cone", "Screendoor", "Shield")


def read_table_names(path, pattern, array):
    """只读指定数组体内的条目名。

    **必须限定数组体**：td_plant.h 里在 TD_PLANTS 之前还有一张
    TD_PROJECTILES（62 条，名字如 "Pea"/"Spike"），按行首匹配整个文件会把
    它们算进植物列表，导致 plants.index(name)+1 整体偏移 62 —— 表里写的是
    植物 A，运行时 TD_PLANTS[packet-1] 拿到的是另一株。v165 首版就踩了这个坑
    （VASE 表 1622 个罐的植物内容全错位），v166 修。
    """
    src = io.open(path, encoding="utf-8").read()
    m = re.search(r'static const \w+ ' + array + r'\[\] = \{(.*?)\n\};', src,
                  re.S)
    if not m:
        raise SystemExit("array %s not found in %s" % (array, path))
    return [m.group(1) for m in re.finditer(pattern, m.group(1), re.M)]


def load_tables():
    plants = read_table_names(PLANT_H, r'^\s*\{\s*"([^"]+)",', "TD_PLANTS")
    zombies = read_table_names(ZOMBIE_H, r'^\s*\{\s*"([^"]+)",', "TD_ZOMBIE_DEFS")
    alias = {}
    for m in re.finditer(r'\{\s*"([^"]+)",\s*"([^"]+)"\s*\}',
                         io.open(ALIAS_H, encoding="utf-8").read()):
        alias[m.group(1)] = m.group(2)
    return plants, zombies, alias


def resolve(name, plants, zombies, alias, report):
    """返回 packet 编码：>0 植物(1-based) / <0 僵尸(-(idx+1)) / 0 失败。"""
    if name in plants:
        return plants.index(name) + 1
    if name in zombies:
        return -(zombies.index(name) + 1)
    tgt = alias.get(name)
    if tgt and tgt in zombies:
        report["alias"].append([name, tgt])
        return -(zombies.index(tgt) + 1)
    # 剥装饰后缀
    for suf in ARMOR_SUFFIXES:
        if name.endswith(suf) and len(name) > len(suf):
            base = name[:-len(suf)]
            if base in zombies:
                report["stripped"].append([name, base])
                return -(zombies.index(base) + 1)
    fb = PLANT_FALLBACK.get(name)
    if fb and fb in plants:
        report["fallback"].append([name, fb])
        return plants.index(fb) + 1
    report["missing"].append(name)
    return 0


def main():
    raise SystemExit(
        "gen_vase_levels.py 已退役（v191）：砸罐子改为原版 PVZ 一代 9 关，\n"
        "数据表由 tools/gen_vase_levels_original.py 生成。重跑本脚本会用杂交版\n"
        "40 关覆盖 native/src/orig/td_vase_levels.h。\n"
        "确需恢复杂交版数据时，先手工删除本守卫。")
    pck = Pck(os.path.join(ROOT, *PCK_REL.split("/")))
    plants, zombies, alias = load_tables()

    report = {"source_pck": PCK_REL, "plant_count": len(plants),
              "zombie_count": len(zombies), "levels": [],
              "alias": [], "stripped": [], "fallback": [], "missing": [],
              "pre_missing": [],
              "unsupported": []}

    levels = []
    for i in range(1, 41):
        fn = "VaseLevel%d.json" % i
        entry = None
        for e in pck.entries:
            if e["path"].endswith("/" + fn):
                entry = e
                break
        if entry is None:
            raise SystemExit("missing %s in pck" % fn)
        j = json.loads(pck.read(entry).decode("utf-8-sig"))

        finish = str(j.get("FinishMethod") or "")
        vase_mode = finish.upper() == "VASE"
        vm = j.get("VaseManager") or {}
        raw = vm.get("Vase") or []
        sun = j.get("SunManager") or {}

        spawns = []
        for v in raw:
            gp = v.get("GridPos") or [0, 0]
            col = int(float(gp[0]))
            row = int(float(gp[1]))
            shell = SHELL.get(str(v.get("Type") or "Normal"), 0)
            packet = resolve(str(v.get("PacketName") or ""), plants, zombies,
                             alias, report)
            spawns.append({"packet": packet, "type": shell,
                           "col": col, "row": row,
                           "name": str(v.get("PacketName") or "")})

        # ---- PreSpawn：开局预置物件 ----
        #
        # 原作 TowerDefenseBattleProcessVase.GameInit() 在铺罐之前先按
        # PreSpawn.Packet[] 把植物落位（battle_actions_apply_preplants 同一条路）。
        # 砸罐子关里出现的四种，语义各不相同：
        #   PlantPlantern  路灯花   —— 3x3 照亮附近罐子（VaseLevel5「明牌」）
        #   PlantPot       花盆     —— 给砸出来的植物当落点
        #   PlantPuffPot   小喷菇花盆
        #   PlantJalaVase  辣椒罐   —— 玩家可往里塞辣椒的交互罐
        #   PlantDayVase   日升月恒 —— 白天罐（FinishMethod=WAVE 那关）
        # 全部与罐位不重合（实测 94 条 0 条重合），是独立格。
        pres = []
        for e in ((j.get("PreSpawn") or {}).get("Packet") or []):
            gp = e.get("GridPos") or [0, 0]
            pname = str(e.get("Name") or "")
            pres.append({"plant": plants.index(pname) + 1 if pname in plants else 0,
                         "col": int(float(gp[0])), "row": int(float(gp[1])),
                         "name": pname})
            if pname not in plants:
                report["pre_missing"].append(pname)
        pres.sort(key=lambda x: (x["row"], x["col"]))

        rec = {
            "index": i,
            "file": fn,
            "pre": pres,
            "name": str(j.get("Name") or ("Vase_Level%d" % i)),
            "label": str(j.get("LevelName") or ""),
            "map": str(j.get("Map") or ""),
            "number": j.get("LevelNumber"),
            "mower_use": bool(j.get("MowerUse")),
            "finish": finish,
            "vase_mode": vase_mode,
            "shuffle": bool(vm.get("Shuffle", True)),
            # 原作 json 写 "LAND"，既有表（td_levels_data.h 等）统一成 "Land"；
            # 该字段当前只作注释用（battle_world.c 只按数值走），保持一致便于比对。
            "sun": {"open": bool(sun.get("Open")),
                    "begin": float(sun.get("Begin") or 0.0),
                    "interval": float(sun.get("SpawnInterval") or 0.0),
                    "num": float(sun.get("SpawnNum") or 0.0),
                    "moving": (str(sun.get("MovingMethod") or "Land")).capitalize()},
            "spawns": spawns,
        }
        if not vase_mode or not spawns:
            rec["unsupported"] = 1
            report["unsupported"].append(
                {"index": i, "label": rec["label"], "finish": finish,
                 "vases": len(spawns)})
        levels.append(rec)
        report["levels"].append({"index": i, "name": rec["name"],
                                 "label": rec["label"], "map": rec["map"],
                                 "finish": finish, "vases": len(spawns),
                                 "unsupported": rec.get("unsupported", 0)})

    # ---------- 头文件 ----------
    pre_hist = {}
    for r in levels:
        for p in r["pre"]:
            pre_hist[p["name"]] = pre_hist.get(p["name"], 0) + 1
    pre_total = sum(pre_hist.values())
    pre_levels = sum(1 for r in levels if r["pre"])
    L = []
    L.append("/* td_vase_levels.h —— 自动生成，勿手改（tools/gen_vase_levels.py）")
    L.append(" *")
    L.append(" * 「砸罐子 / 破罐者」40 关，数据源：")
    L.append(" *   pck: Asset/Config/Level/TowerDefense/Vase/VaseLevel1..40.json")
    L.append(" * 玩法依据 TowerDefenseBattleProcessVase.cs：FinishMethod=VASE 时")
    L.append(" *   全场罐子清空且场上无可算作目标的僵尸才通关。")
    L.append(" *")
    L.append(" * VaseSpawn.packet 编码：")
    L.append(" *   > 0  植物，索引 = packet-1 指向 TD_PLANTS（td_plant.h）")
    L.append(" *   < 0  僵尸，索引 = -packet-1 指向 TD_ZOMBIE_DEFS（td_zombie.h）")
    L.append(" *     0  原作包名在本移植版无对应角色（运行时按空罐处理）")
    L.append(" *")
    L.append(" * 统计：%d 关 / %d 个罐 / 可玩 %d 关 / 未支持 %d 关"
             % (len(levels), sum(len(r["spawns"]) for r in levels),
                sum(1 for r in levels if not r.get("unsupported")),
                sum(1 for r in levels if r.get("unsupported"))))
    L.append(" *       名字解析：直连 %d / 别名 %d / 剥后缀 %d / 显式回退 %d / 失败 %d"
             % (sum(len(r["spawns"]) for r in levels)
                - len(report["alias"]) - len(report["stripped"])
                - len(report["fallback"]) - len(report["missing"]),
                len(report["alias"]), len(report["stripped"]),
                len(report["fallback"]), len(report["missing"])))
    L.append(" *       PreSpawn：%d 关 / %d 件（%s）"
             % (pre_levels, pre_total,
                "、".join("%s x%d" % (k, v) for k, v in sorted(pre_hist.items()))))
    L.append(" */")
    L.append("#ifndef TD_VASE_LEVELS_H")
    L.append("#define TD_VASE_LEVELS_H")
    L.append('#include "td_level.h"')
    L.append("")
    L.append("/* 罐壳：0=普通罐(内容未知) 1=植物罐(罐身有植物图标) 2=僵尸罐 */")
    L.append("#define VASE_SHELL_NORMAL 0")
    L.append("#define VASE_SHELL_PLANT  1")
    L.append("#define VASE_SHELL_ZOMBIE 2")
    L.append("")
    L.append("typedef struct {")
    L.append("\tshort packet;          /* 内容：见文件头编码说明 */")
    L.append("\tunsigned char type;    /* VASE_SHELL_* */")
    L.append("\tunsigned char col;     /* 原作 GridPos.x，1-based */")
    L.append("\tunsigned char row;     /* 原作 GridPos.y，1-based */")
    L.append("} VaseSpawn;")
    L.append("")
    L.append("/* 开局预置物件（原作 PreSpawn.Packet[]，单位与 VaseSpawn 同格：1-based）")
    L.append(" *   PlantPlantern 路灯花 -> 3x3 照亮附近罐子，罐子露内容（VaseLevel5「明牌」）")
    L.append(" *   PlantPot / PlantPuffPot 花盆 -> 砸出来的植物有地方种")
    L.append(" *   PlantJalaVase / PlantDayVase 特殊罐 -> 交互罐，本移植按普通植物落位")
    L.append(" * plant = TD_PLANTS 下标 + 1；0 = 本移植版无对应植物（跳过）。 */")
    L.append("typedef struct {")
    L.append("\tshort plant;           /* >0 = TD_PLANTS 下标+1；0 = 无对应 */")
    L.append("\tunsigned char col;     /* 原作 GridPos.x，1-based */")
    L.append("\tunsigned char row;     /* 原作 GridPos.y，1-based */")
    L.append("\tconst char *name;      /* 原作 Packet 名（调试用） */")
    L.append("} VasePreplant;")
    L.append("")
    L.append("typedef struct {")
    L.append("\tconst char *name;      /* 关卡内部名，如 Vase_Level1 */")
    L.append("\tconst char *label;     /* 中文名，如 破罐者 */")
    L.append("\tconst char *map;       /* 原作 Map */")
    L.append("\tint   number;          /* LevelNumber */")
    L.append("\tint   mower_use;       /* MowerUse */")
    L.append("\tint   shuffle;         /* VaseManager.Shuffle */")
    L.append("\tint   unsupported;     /* 1 = 移植版暂不支持（FinishMethod=WAVE） */")
    L.append("\tint   vase_count;")
    L.append("\tconst VaseSpawn *vases;")
    L.append("\tint   pre_count;       /* PreSpawn 条目数 */")
    L.append("\tconst VasePreplant *pre; /* PreSpawn，NULL = 没有 */")
    L.append("} VaseLevelData;")
    L.append("")

    for i, r in enumerate(levels):
        L.append("/* [%d] %s | %s | %s | %d 罐%s */"
                 % (i, r["label"], r["name"], r["map"], len(r["spawns"]),
                    " | 暂不支持" if r.get("unsupported") else ""))
        L.append("static const VaseSpawn VL_%02d[] = {" % i)
        line = []
        for s in r["spawns"]:
            line.append("{ %d, %d, %d, %d }" % (s["packet"], s["type"],
                                                s["col"], s["row"]))
        for k in range(0, len(line), 6):
            L.append("\t" + ", ".join(line[k:k + 6]) + ("," if k + 6 < len(line) else ""))
        L.append("};")
        if r["pre"]:
            L.append("static const VasePreplant VP_%02d[] = {" % i)
            pl = ['{ %d, %d, %d, "%s" }' % (p["plant"], p["col"], p["row"], p["name"])
                  for p in r["pre"]]
            for k in range(0, len(pl), 3):
                L.append("\t" + ", ".join(pl[k:k + 3]) + ("," if k + 3 < len(pl) else ""))
            L.append("};")
    L.append("")
    L.append("static const VaseLevelData VASE_LEVELS[] = {")
    for i, r in enumerate(levels):
        L.append('\t{ "%s", "%s", "%s", %d, %d, %d, %d, %d, VL_%02d, %d, %s },'
                 % (r["name"], r["label"], r["map"],
                    int(float(r["number"] or 0)), 1 if r["mower_use"] else 0,
                    1 if r["shuffle"] else 0, r.get("unsupported", 0),
                    len(r["spawns"]), i, len(r["pre"]),
                    ("VP_%02d" % i) if r["pre"] else "0"))
    L.append("};")
    L.append("#define VASE_LEVEL_COUNT ((int)(sizeof(VASE_LEVELS)/sizeof(VASE_LEVELS[0])))")
    L.append("")
    L.append("/* 关卡配置（供 battle_start 走 normal 流程）：没有波次，只有地图/阳光。")
    L.append(" * 罐子由 battle_vase.c 的 vase_init_level() 单独铺。 */")
    L.append("static const TowerDefenseLevelConfig VASE_LEVEL_CONFIGS[] = {")
    for r in levels:
        mp = r["map"]
        lm = 0x3F if "Backyard" in mp else 0x1F
        s = r["sun"]
        L.append('\t{ 0, 0x%02X, 0x%02X, "%s", "%s", "Cerebraw", "GeneralPlant",'
                 % (lm, lm, r["name"], mp))
        L.append('\t  { %d, %.4ff, %.4ff, %.4ff, "%s" },'
                 % (1 if s["open"] else 0, s["begin"], s["interval"],
                    s["num"], s["moving"] or "Land"))
        L.append('\t  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f,'
                 ' 0, 0 } },')
    L.append("};")
    L.append("#define VASE_LEVEL_CONFIG_COUNT \\")
    L.append("    ((int)(sizeof(VASE_LEVEL_CONFIGS)/sizeof(VASE_LEVEL_CONFIGS[0])))")
    L.append("")
    L.append("#endif /* TD_VASE_LEVELS_H */")
    L.append("")

    os.makedirs(os.path.dirname(OUT_HEADER), exist_ok=True)
    with io.open(OUT_HEADER, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L))

    report["missing"] = sorted(set(report["missing"]))
    report["totals"] = {
        "levels": len(levels),
        "vases": sum(len(r["spawns"]) for r in levels),
        "playable": sum(1 for r in levels if not r.get("unsupported")),
        "unsupported": sum(1 for r in levels if r.get("unsupported")),
        "pre_levels": pre_levels,
        "pre_items": pre_total,
        "pre_hist": pre_hist,
    }
    os.makedirs(os.path.dirname(OUT_REPORT), exist_ok=True)
    with io.open(OUT_REPORT, "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(report, ensure_ascii=False, indent=2) + "\n")

    t = report["totals"]
    print("levels %d  vases %d  playable %d  unsupported %d"
          % (t["levels"], t["vases"], t["playable"], t["unsupported"]))
    print("prespawn: %d levels / %d items  %s"
          % (t["pre_levels"], t["pre_items"],
             "、".join("%s x%d" % (k, v) for k, v in sorted(pre_hist.items()))))
    print("name resolution: alias %d / stripped %d / fallback %d / missing %d"
          % (len(report["alias"]), len(report["stripped"]),
             len(report["fallback"]), len(report["missing"])))
    for m in report["missing"]:
        print("  missing:", m)
    for u in report["unsupported"]:
        print("  unsupported:", u)
    print("wrote", os.path.relpath(OUT_HEADER, ROOT),
          "/", os.path.relpath(OUT_REPORT, ROOT))


if __name__ == "__main__":
    main()
