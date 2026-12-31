#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""探测：从 pck 场景文件解析植物发射点 Marker2D 坐标。

目标：验证「杂交版发射点 = 场景 .scn 里 firePosMarkerPaths 指向的 Marker2D 节点
      的 position 属性」这条链路能否从 pck 里完整取到坐标。

做法：
  1. 读 work/plant_attrs.json，取某植物 FireComponent.firePosMarkerPaths（NodePath 列表）。
  2. 在 pck 里找该植物场景 .scn，用 scene_nodes() 解析出节点树（含 name/type/parent）。
  3. 按 NodePath 定位 Marker2D 节点，读它的 position / transform 属性。
"""
import json
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as a
from pvztool.paths import default_pck


def find_plant_scenes(pck, name):
    """返回该植物所有 .scn 入口（路径 -> blob）。"""
    out = []
    key = '/' + name + '.scn'
    for e in pck.entries:
        p = e['path']
        if p.endswith(key) and '/gameplay/' in p:
            out.append((p, pck.read(e)))
    return out


def main():
    pck_path = Path(os.environ.get('PVZ_PCK', default_pck()))
    print('pck:', pck_path, 'exists=', pck_path.exists())
    pck = a.Pck(str(pck_path))

    attrs = json.load(open(ROOT / 'work' / 'plant_attrs.json', encoding='utf-8'))

    # 只探测命令行给的植物，默认几个有代表性的投手/射手
    names = sys.argv[1:] or ['PlantCabbagepult', 'PlantPeaShooter', 'PlantMelonpult']

    for plant in names:
        e = attrs.get(plant)
        if not e:
            print('\n===', plant, 'MISSING in plant_attrs ===')
            continue
        print('\n===', plant, '===')
        comps = e.get('comps', {})
        fire = comps.get('FireComponent', {})
        paths = fire.get('firePosMarkerPaths', [])
        print('firePosMarkerPaths:', json.dumps(paths, ensure_ascii=False))

        # 场景名：去掉 Plant 前缀
        scn_name = plant[5:]
        scenes = find_plant_scenes(pck, scn_name)
        print('scenes found:', len(scenes), [s[0] for s in scenes])

        if not scenes:
            continue

        # 解析第一个场景
        path, blob = scenes[0]
        try:
            nodes = a.scene_nodes(blob) if hasattr(a, 'scene_nodes') else None
        except Exception as ex:
            print('  scene_nodes err:', ex)
            continue
        if nodes is None:
            from pvztool.animation.rebake_plant_giants import scene_nodes as sn
            nodes = sn(blob)

        print('  total nodes:', len(nodes))
        for nm, props in nodes:
            # 找 Marker2D / 含 position 的节点
            if 'Marker' in str(nm) or 'position' in props or 'Position' in props:
                print('   node name=%r props=%s' % (nm, json.dumps(props, ensure_ascii=False, default=str)[:300]))


if __name__ == '__main__':
    main()
