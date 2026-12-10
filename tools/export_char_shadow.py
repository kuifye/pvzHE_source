#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""导出杂交版「角色脚底阴影」原图，可重跑、幂等。

来源与依据
----------
pck: resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck
  Asset/Texture/Character/Effect/Shadow.png.import
    -> res://.godot/imported/Shadow.png-9da0d5b728fe877f43bd0e88f77c1d7d.ctex
  实测 86x36 RGBA，中心 (0,0,0,128) 的软边黑椭圆。

反编译源码里这张图就是角色阴影的默认贴图：
  TowerDefenseShadowMultiMeshRenderer.cs:300/346
      DefaultShadowTexturePath = "res://Asset/Texture/Character/Effect/Shadow.png"
  DamagePartBatcher.cs:129/275  断肢 / 掉落头颅的地面影子也用它
  ShadowComponent.cs            followHeight / heightScaleFactor=900
                                控制「飞得越高影子越小」，影子钉在地面

原版 XPLAT 同样有这套：Zombie.cpp:11295 DrawShadow() 用
  IMAGE_PLANTSHADOW（夜间 IMAGE_PLANTSHADOW2）以 mScaleZombie 缩放，
  画在 aShadowOffsetY + 92 的地面脚线上 —— 影子指示的是**地面位置**，
  不跟僵尸一起飘到空中。Plant.cpp 也有同名植物阴影。

注意：native/assets/game/shadow.png（96x48，中心 alpha 163）是 v30 给
抛射弹/大蒜臭气用的本地椭圆，颜色更浓、比例不同，两者不要混用。
本脚本只新增角色用的那一张，不改动旧素材。

产物：native/assets/game/char_shadow.png
注册：native/src/rendering/render.h 的 S_CHAR_SHADOW / render.c 的 DEFS
打包：native/CMakeLists.txt 的 FILE 列表

用法：python3 tools/export_char_shadow.py
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from pvztool.formats.ctex_dump import decode_ctex  # noqa: E402
from pvztool.formats.pck_tool import Pck  # noqa: E402

PCK_LIST = sorted((ROOT / "resources" / "hybrid_game").glob("*.pck"))
IMPORT = "Asset/Texture/Character/Effect/Shadow.png.import"
OUT = ROOT / "native" / "assets" / "game" / "char_shadow.png"


def main() -> int:
    if not PCK_LIST:
        print("ERR: 找不到 pck", file=sys.stderr)
        return 1
    for pck_path in PCK_LIST:
        pck = Pck(str(pck_path))
        imp = pck.find(IMPORT)
        if imp is None:
            continue
        # .import 里的 remap path 形如 res://.godot/imported/<name>.ctex
        text = pck.read(imp).decode("utf-8", "replace")
        ctex_path = ""
        for line in text.splitlines():
            if line.strip().startswith("path="):
                ctex_path = line.split("=", 1)[1].strip().strip('"')
                break
        if not ctex_path:
            continue
        entry = pck.find(ctex_path.replace("res://", ""))
        if entry is None:
            continue
        img, info = decode_ctex(pck.read(entry))
        OUT.parent.mkdir(parents=True, exist_ok=True)
        img.save(str(OUT))
        print("# %s -> %s  %s  %dx%d" %
              (pck_path.name, OUT.relative_to(ROOT), info["fmt"], img.width, img.height))
        return 0
    print("ERR: pck 里没有 %s" % IMPORT, file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
