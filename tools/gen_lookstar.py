# -*- coding: utf-8 -*-
"""生成 native/src/orig/td_lookstar.h —— 「观星 / 看星星」关卡的拼图图案表。

用法（仓库根目录）：
    python3 tools/gen_lookstar.py

原作逻辑（resources/pvz_src/TowerDefenseBattleFeatureLookStar.cs）
----------------------------------------------------------------
    TowerDefenseLevelLookStarManagerConfig
        open / checkInterval(0.5) / previewOpacity(0.5) / previewLayer(2)
        checkList: Array<TowerDefenseLevelLookStarCheckConfig{ packetName, gridPos }>

    GameInit() -> InitializeChecks(createPreviews: true) -> EnsureCheckPreview()
        每个 check 建一个 AdobeAnimateSprite（GetCharacterSprite(packetName)），
        放到 GetMapCellPlantPos(gridPos)，meshColor.A = previewOpacity，
        pause = true —— 就是一格静止的半透明植物虚影。

    Process 每 checkInterval -> FreshGround()
        mapCell.HasCharacter(check.packetName) 为真 -> 隐藏该格虚影；
        所有 check 都满足且至少一个格子有效 -> control.process.TryFinish()
        -> Wave.waveFinal = true / spawnOver = true -> 通关。

    OnWaveReachFinal()（TowerDefenseBattleFeatureWave.cs:622 调用）
        图案没拼完前把波次回卷到最后一组旗帜波，否则打完波次就结算，
        玩家根本来不及种。

    提示虚影与「种植前光标虚影」是同一套东西：都是该植物刚落位的
    待机第 0 帧 + 一个 alpha。移植版因此直接复用 draw_plant_ghost()
    的绘制链路，见 battle_render.c 的 draw_plant_preview_at()。

坐标口径
--------
TowerDefenseBattleFeatureMap.GetPlantGridCell() 要求 gridPos.X/Y > 0，
GetMapCellPlantPos() 里有一句 `gridPos -= Vector2I.One`；即 GridPos 是
**1-based 的 Vector2I(X=列, Y=行)**。故：

    col = GridPos[0] - 1
    row = GridPos[1] - 1

移植侧网格（v161 起，native/src/battle/battle_internal.h）：
GRID_MAX_COLS=27 / GRID_MAX_ROWS=15 是数组定长上限；本关实际尺寸由
battle_start 按 .tres gridNum 写入 g.cols / g.rows（普通 9x5 / 9x6、
Big 11x7、SuperBig 27x15）。生成器按该关地图自己的 gridNum 判越界。

观星 6 用的 FrontlawnNightBig 是 11x7，GridPos[10,7] → col=9 / row=6
是合法格，v159 里「clamp 到最右列 8」的临时处理已撤销，图案按原作坐标还原。

数据源
------
    resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck
      Asset/Config/Level/TowerDefense/**/<X>.json -> LookStarManager.Check
    native/src/orig/td_plant.h  -> 把 packetName 解析成 TD_PLANTS 的 1-based 索引

只写 td_lookstar.h 一个文件；work/lookstar_report.json 是可选的核对清单。
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.path.join(ROOT, "tools")
if TOOLS not in sys.path:
    sys.path.insert(0, TOOLS)

from pvztool.formats.pck_tool import Pck  # noqa: E402

PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
TD_PLANT = os.path.join(ROOT, "native", "src", "orig", "td_plant.h")
OUT_H = os.path.join(ROOT, "native", "src", "orig", "td_lookstar.h")
OUT_JSON = os.path.join(ROOT, "work", "lookstar_report.json")

# v161：移植版网格已还原原作 .tres 的 gridNum —— 普通 9x5 / 9x6、
# Big 11x7、SuperBig 27x15。图案坐标不再一律按 COLS=9 / MAX_ROWS=8 裁剪，
# 而是按该关地图自己的 gridNum 判越界（观星 6 的 GridPos[10,7] 在
# FrontlawnNightBig 的 11 列里是合法格，v159 那次 clamp 现在不需要了）。
GRID_MAX_COLS = 27  # battle_internal.h（数组定长上限，防御性封顶）
GRID_MAX_ROWS = 15
DEFAULT_COLS, DEFAULT_ROWS = 9, 5


def plant_index_map():
    text = open(TD_PLANT, encoding="utf-8", errors="replace").read()
    start = text.index("TD_PLANTS[]")
    end = text.index("#define TD_PLANT_COUNT", start)
    body = text[start:end]
    names = re.findall(r'^\s*\{\s*"([A-Za-z0-9_]+)"\s*,', body, re.M)
    out = {}
    for i, name in enumerate(names):
        if name in out:
            raise RuntimeError("TD_PLANTS 里 saveName 重复: %s" % name)
        out[name] = i + 1          # pdef() / ptype_by_name() 用 1-based
    if len(out) < 300:
        raise RuntimeError("TD_PLANTS 解析异常，只拿到 %d 行" % len(out))
    return out


def map_grid_limits(pk):
    """从 Asset/Config/Map/**/*.tres 读 gridNum，返回 {关卡 Map 短名: (cols, rows)}。

    .tres 文件名形如 FrontlawnMapFrontlawnNightBig.tres，
    关卡 json 的 Map 字段是短名 FrontlawnNightBig —— 与 gen_map_cells.py
    的 stem.rsplit('Map',1)[-1] 口径一致。
    """
    limits = {}
    for e in pk.entries:
        path = e["path"]
        if not path.startswith("Asset/Config/Map/") or not path.endswith(".tres"):
            continue
        txt = pk.read(e).decode("utf-8", "replace")
        m = re.search(r"gridNum\s*=\s*Vector2i\(\s*(\d+)\s*,\s*(\d+)\s*\)", txt)
        if not m:
            continue
        stem = os.path.basename(path)[:-5]
        short = stem.rsplit("Map", 1)[-1] if "Map" in stem else stem
        limits[short] = (int(m.group(1)), int(m.group(2)))
    return limits


def collect_levels():
    p = Pck(PCK)
    found = {}
    for e in p.entries:
        path = e["path"]
        if not path.startswith("Asset/Config/Level/") or not path.endswith(".json"):
            continue
        try:
            d = json.loads(p.read(e).decode("utf-8-sig"))
        except Exception:
            continue
        ls = d.get("LookStarManager")
        if not isinstance(ls, dict) or not ls.get("Open"):
            continue
        checks = ls.get("Check") or []
        if not checks:
            continue
        name = d.get("Name") or d.get("LevelName")
        if not name:
            continue
        # _D.json 是同一关的难度变体，图案通常一致；主文件优先。
        if name not in found:
            found[name] = (path, checks, d)
        elif not path.endswith("_D.json"):
            found[name] = (path, checks, d)
    return found


def main():
    pidx = plant_index_map()
    levels = collect_levels()
    limits = map_grid_limits(Pck(PCK))
    if not levels:
        raise RuntimeError("pck 里没找到任何启用 LookStar 的关卡")

    out = []
    report = []
    for idx, name in enumerate(sorted(levels)):
        path, checks, cfg = levels[name]
        map_name = cfg.get("Map") or ""
        cols, nrows = limits.get(map_name, (DEFAULT_COLS, DEFAULT_ROWS))
        cols, nrows = min(cols, GRID_MAX_COLS), min(nrows, GRID_MAX_ROWS)
        rows = []
        seen = set()
        clamped = []
        for ck in checks:
            gp = ck.get("GridPos") or [1, 1]
            plant = ck.get("PacketName") or ""
            if plant not in pidx:
                raise RuntimeError("%s: %s 不在 TD_PLANTS 里" % (name, plant))
            col, row = int(gp[0]) - 1, int(gp[1]) - 1
            if col < 0 or row < 0:
                raise RuntimeError("%s: GridPos 非 1-based: %r" % (name, gp))
            ccol, crow = min(col, cols - 1), min(row, nrows - 1)
            if (ccol, crow) != (col, row):
                clamped.append({"gridPos": gp, "packetName": plant,
                                "from": [col, row], "to": [ccol, crow]})
            key = (ccol, crow, pidx[plant])
            if key in seen:      # clamp 后撞格：重复检查没有意义，虚影也会重画
                continue
            seen.add(key)
            rows.append((ccol, crow, pidx[plant], gp, plant))
        if not rows:
            raise RuntimeError("%s: 没有有效格子" % name)

        sym = "LOOKSTAR_CHK_%d" % idx
        out.append("/* %s | %s | %s | %d 格 */" %
                   (name, cfg.get("Map", "?"), os.path.basename(path), len(rows)))
        out.append("static const LookStarCheck %s[] = {" % sym)
        for col, row, pt, gp, plant in rows:
            out.append("\t{ %d, %d, %d },  /* GridPos[%d,%d] %s */" %
                       (col, row, pt, gp[0], gp[1], plant))
        out.append("};")
        out.append("")
        report.append({"level": name, "map": cfg.get("Map"),
                       "grid": [cols, nrows], "source": path,
                       "count": len(rows), "clamped": clamped,
                       "checks": [{"col": c, "row": r, "plant": n, "gridPos": gp}
                                  for c, r, _, gp, n in rows]})

    head = []
    head.append("/* 自动生成，勿手改 —— 由 tools/gen_lookstar.py 从 pck 关卡 json 生成。")
    head.append(" * 「观星 / 看星星」：把星星种成指定图案即通关；未种到的格子显示半透明虚影。")
    head.append(" *")
    head.append(" * 原作：TowerDefenseBattleFeatureLookStar.cs")
    head.append(" *   EnsureCheckPreview() —— GetCharacterSprite(packetName) + previewOpacity")
    head.append(" *   FreshGround()        —— mapCell.HasCharacter(packetName) 全中 -> TryFinish()")
    head.append(" *   OnWaveReachFinal()  —— 图案未完成前循环最后一组旗帜波")
    head.append(" *")
    head.append(" * GridPos 是 1-based 的 [列,行]（GetMapCellPlantPos 里 -= Vector2I.One），")
    head.append(" * 这里已转成 0-based。plant 是 TD_PLANTS[] 的 1-based 索引（同 pdef()）。")
    head.append(" * v161：越界坐标按该关地图 .tres gridNum 的 (cols,rows) clamp，")
    head.append(" *       网格已还原原作尺寸（Big 11x7 / SuperBig 27x15），不再一律按 9x8。")
    head.append(" *       明细见 work/lookstar_report.json 的 grid / clamped 字段。")
    head.append(" * ⚠️ plant 是 TD_PLANTS[] 的下标，依赖 td_plant.h 的行序；")
    head.append(" *    td_plant.h 增删植物后必须重跑 tools/gen_lookstar.py，否则索引会错位。")
    head.append(" */")
    head.append("#ifndef TD_LOOKSTAR_H")
    head.append("#define TD_LOOKSTAR_H")
    head.append("")
    head.append("typedef struct {")
    head.append("\tunsigned char col, row;  /* 0-based，列在前、行在后 */")
    head.append("\tint plant;               /* TD_PLANTS[] 的 1-based 索引 */")
    head.append("} LookStarCheck;")
    head.append("")
    head.append("typedef struct {")
    head.append("\tconst char *level;")
    head.append("\tconst LookStarCheck *checks;")
    head.append("\tint count;")
    head.append("} LookStarLevel;")
    head.append("")

    tail = ["static const LookStarLevel LOOKSTAR_LEVELS[] = {"]
    for i, r in enumerate(report):
        tail.append("\t{ \"%s\", LOOKSTAR_CHK_%d, %d }," %
                    (r["level"], i, r["count"]))
    tail.append("};")
    tail.append("#define LOOKSTAR_LEVEL_COUNT \\")
    tail.append("\t((int)(sizeof(LOOKSTAR_LEVELS) / sizeof(LOOKSTAR_LEVELS[0])))")
    tail.append("")
    tail.append("#endif /* TD_LOOKSTAR_H */")

    os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
    with open(OUT_H, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(head + out + tail) + "\n")
    with open(OUT_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump(report, f, ensure_ascii=False, indent=2)

    total = sum(r["count"] for r in report)
    nclamp = sum(len(r["clamped"]) for r in report)
    print("关卡 %d 个 / 图案格 %d 个 / clamp %d 处 -> %s" %
          (len(report), total, nclamp, OUT_H))
    for r in report:
        print("  %-24s %-28s %2d 格%s" %
              (r["level"], r["map"], r["count"],
               ("  clamp=%s" % r["clamped"]) if r["clamped"] else ""))


if __name__ == "__main__":
    main()
