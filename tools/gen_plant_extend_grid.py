#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成「多格植物」数据表 native/src/orig/td_plant_extend_grid.h。

来源：pck 解包后每个植物的 TowerDefensePlantConfig：
  .godot/exported/gameplay/Asset/Anime/Character/Plant/**/Config/*.res
字段 extendGrid 是 Vector2i 数组，列出**除自身格外**还要占用的相对格：
  PlantCobCannon / PlantHotDog ...  extendGrid = [[1, 0]]  -> 右邻一格
  extendCoverDictionary 里的 PlantCornpult 则是「视觉上盖住这两格的素材」，
  不是额外实体，本端口不建影子植物（见 battle_geometry.h 的 grid_* helper）。

用法（在 Linux 构建机上，pck 解包目录较大，别在 SMB 上跑）：
    python3 tools/gen_plant_extend_grid.py
    python3 tools/gen_plant_extend_grid.py --src <pck/.../Plant> --out <header>

生成结果按植物名排序；只收 dc>0 / dr==0 的横向扩展（目前 9 株全是 [1,0]）。
竖向扩展若将来出现会原样保留在表里，但 pb_plant_col_span() 仍返回 1，
需要先在种植/僵尸/渲染里补竖向语义才能启用。
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import godot_res4 as G  # noqa: E402

DEFAULT_SRC = ROOT / "work/pck_extract/.godot/exported/gameplay/Asset/Anime/Character/Plant"
DEFAULT_OUT = ROOT / "native/src/orig/td_plant_extend_grid.h"


def collect(src: Path) -> dict:
    rows = {}
    files = sorted(src.glob("**/Config/*.res"))
    for f in files:
        try:
            objects = list(G.load_file(str(f)).read_all())
        except Exception:
            continue
        for _path, _type, props in objects:
            name = props.get("name")
            eg = props.get("extendGrid")
            if not isinstance(name, str) or not name.startswith("Plant") or not eg:
                continue
            if not isinstance(eg, (list, tuple)):
                continue
            for cell in eg:
                if not isinstance(cell, (list, tuple)) or len(cell) < 2:
                    continue
                try:
                    dc, dr = int(cell[0]), int(cell[1])
                except (TypeError, ValueError):
                    continue
                if dc == 0 and dr == 0:
                    continue
                rows.setdefault(name, set()).add((dc, dr))
    return rows, files


def render(rows: dict, files: list) -> str:
    out = []
    out.append("/* 自动生成，勿手改 —— tools/gen_plant_extend_grid.py")
    out.append(" *")
    out.append(" * 来源：pck 内 .godot/exported/gameplay/Asset/Anime/Character/Plant/")
    out.append(" *       <植物目录>/Config/TowerDefensePlant*.res 的 TowerDefensePlantConfig.extendGrid。")
    out.append(" * 语义：植物除自身所占的格以外，还要占据这些相对格（col+dc, row+dr）。")
    out.append(" *       [[1,0]] = 同时占右邻一格，即「玉米加农炮 / 热狗射手」这类两格植物。")
    out.append(" *")
    out.append(" * 逆向口径（原作 TowerDefenseCellInstance.CanPacketPlant 检查 extendGrid）：")
    out.append(" *   · 种下时右邻格必须可种且为空；")
    out.append(" *   · 右邻格此后被这株植物占住，不能再种任何东西；")
    out.append(" *   · 僵尸踩进右邻格时啃的是这株植物本体；铲子点右邻格也铲掉本体。")
    out.append(" * 移植版不建「影子植物」实体，改由 battle_geometry.h 的 grid_* helper")
    out.append(" * 动态解析，避免影子被渲染/更新/索敌当成第二株植物。")
    out.append(" *")
    out.append(f" * 扫描 Config 下的 .res 共 {len(files)} 个，命中多格植物 {len(rows)} 株。")
    out.append(" */")
    out.append("#ifndef TD_PLANT_EXTEND_GRID_H")
    out.append("#define TD_PLANT_EXTEND_GRID_H")
    out.append("")
    out.append("typedef struct {")
    out.append("\tconst char *name;  /* TD_PLANTS[].saveName */")
    out.append("\tint dc, dr;        /* 相对自身格的偏移 */")
    out.append("} TowerDefenseExtendGridRow;")
    out.append("")
    out.append("static const TowerDefenseExtendGridRow TD_PLANT_EXTEND_GRID[] = {")
    for name in sorted(rows):
        for dc, dr in sorted(rows[name]):
            out.append(f'\t{{ "{name}", {dc}, {dr} }},')
    out.append("};")
    out.append("#define TD_PLANT_EXTEND_GRID_COUNT \\")
    out.append("\t((int)(sizeof(TD_PLANT_EXTEND_GRID) / sizeof(TD_PLANT_EXTEND_GRID[0])))")
    out.append("")
    out.append("#endif /* TD_PLANT_EXTEND_GRID_H */")
    return "\n".join(out) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--src", type=Path, default=DEFAULT_SRC)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = ap.parse_args()
    if not args.src.is_dir():
        print(f"ERROR: 解包资源目录不存在：{args.src}", file=sys.stderr)
        return 2
    rows, files = collect(args.src)
    if not rows:
        print("ERROR: 没扫到任何 extendGrid，拒绝写出空表（源目录可能不对）", file=sys.stderr)
        return 2
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(render(rows, files), encoding="utf-8")
    print(f"wrote {args.out} ({len(files)} configs, {len(rows)} multi-cell plants)")
    for name in sorted(rows):
        print(f"  {name}: {sorted(rows[name])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
