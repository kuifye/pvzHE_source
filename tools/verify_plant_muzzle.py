#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""verify_plant_muzzle.py — 烘焙植物 Idle 首帧并把「发射点」画上去，肉眼核对符号/坐标系。

用途
----
发射点 = Marker2D ∘ followSlot 跟随图层变换（见 docs/植物锚点与发射点-v161.md 4.5）。
这里把几种候选换算公式都算出来、在烘焙 PNG 上画成不同颜色的小十字，
肉眼判断哪个十字落在植物的「嘴/投掷手」上，从而锁定正确的坐标符号与合成顺序。

候选公式（stage 坐标，y 向下为正，与 raster_frame 的 sliceTransforms 同系）：
  A) 纯父链累加 + sprite offset（当前 gen_plant_muzzle.py 的简化值）
  B) follow 图层平移 + Marker2D 局部（忽略旋转） + sprite offset
  C) follow 图层仿射 * (Marker2D局部 + sprite.offset) - sprite.offset  （完整合成）
  D) follow 图层仿射 * Marker2D局部  （不含 sprite.offset）

输出 work/muzzle_verify/<Char>_idle0.png。
"""
import argparse
import math
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))

from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.paths import default_pck
from pvztool.animation.follow_layer import follow_pose
from pvztool.animation.anime_extract import slice_bbox
from media_replace import _bundled

_PARENT_MASK = 0x3FFFFFFF


def parse_nodes(blob):
    b = _bundled(a.parse_res, blob)
    names, variants, packed = b['names'], b['variants'], b['nodes']
    pos = 0
    nodes = []
    for _ in range(b['node_count']):
        parent, owner, typ, name, instance, count = packed[pos:pos + 6]
        pos += 6
        props = {}
        for _ in range(count):
            key, val = packed[pos:pos + 2]
            pos += 2
            props[names[key & 0x3FFFFFFF]] = variants[val]
        groups = packed[pos]
        pos += groups + 1
        nodes.append({
            'name': names[name & 0xFFFF],
            'type': names[typ & 0xFFFF] if typ < len(names) else '?',
            'parent': (parent & _PARENT_MASK) if (parent & 0x40000000) else -1,
            'props': props,
        })
    return nodes


def node_position(node):
    p = node['props'].get('position')
    if isinstance(p, (list, tuple)) and len(p) >= 2:
        return float(p[0]), float(p[1])
    return 0.0, 0.0


def marker_global_pos(nodes):
    result = {}
    for i, node in enumerate(nodes):
        px, py = node_position(node)
        if node['parent'] >= 0 and node['parent'] in result:
            bx, by = result[node['parent']]
            px += bx
            py += by
        result[i] = (px, py)
    return result


def find_marker(nodes):
    gpos = marker_global_pos(nodes)
    for i, node in enumerate(nodes):
        if 'Marker2D' in str(node['type']) or node['name'] == 'Marker2D':
            return i, node_position(node), gpos[i]
    return None, None, None


def find_battle_scene(pck, cn):
    key = '/TowerDefensePlant' + cn + '.scn'
    for e in pck.entries:
        if e['path'].endswith(key) and '/Scene/' in e['path']:
            return e['path'], pck.read(e)
    return None, None


def find_sprite_offset(pck, cn):
    key = '/' + cn + '.scn'
    for e in pck.entries:
        p = e['path']
        if p.endswith(key) and '/gameplay/' in p and '/Scene/' not in p:
            nodes = parse_nodes(pck.read(e))
            for n in nodes:
                o = n['props'].get('offset')
                if isinstance(o, (list, tuple)) and len(o) >= 2:
                    return float(o[0]), float(o[1])
    return None


def follow_slot_of(nodes, marker_index):
    i = nodes[marker_index]['parent']
    seen = 0
    while 0 <= i < len(nodes):
        props = nodes[i]['props']
        fs = props.get('followSlotId')
        if isinstance(fs, int):
            return ('followSlotId', fs)
        fp = props.get('followParentSpriteLayerId')
        if isinstance(fp, int):
            return ('followParentSpriteLayerId', fp)
        i = nodes[i]['parent']
        seen += 1
        if seen > 100:
            break
    return None


def apply_affine(t, x, y):
    a, b, c, d, tx, ty = t
    return a * x + c * y + tx, b * x + d * y + ty


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('plants', nargs='*', default=['PlantCabbagepult', 'PlantPeaShooter', 'PlantMelonpult'])
    args = ap.parse_args()

    pck = a.Pck(default_pck())
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    outdir = ROOT / 'work' / 'muzzle_verify'
    outdir.mkdir(parents=True, exist_ok=True)

    for plant in args.plants:
        cn = plant[5:] if plant.startswith('Plant') else plant
        scn_path, blob = find_battle_scene(pck, cn)
        if blob is None:
            print('%-24s 无战斗场景，跳过' % plant)
            continue
        nodes = parse_nodes(blob)
        mi, m_local, m_global = find_marker(nodes)
        if mi is None:
            print('%-24s 无 Marker2D，跳过' % plant)
            continue
        sprite_offset = find_sprite_offset(pck, cn) or (0.0, 0.0)
        fs = follow_slot_of(nodes, mi)

        # 动画资源 + Idle 首帧
        res = a.find_char_res(pck, cn)
        if res is None:
            print('%-24s 无 .res，跳过' % plant)
            continue
        props = a.parse_res(pck.read(res))
        clips = a.get_clips(props)
        idle = clips.get('Idle') or clips.get('BodyIdle')
        if idle is None:
            print('%-24s 无 Idle clip，跳过' % plant)
            continue
        f0 = idle[0]
        _, _, rects, pages = manifest.resolve(props['animeFile'])
        skip = a.detect_fill_media(atlas, rects, pages)

        # 跟随图层 pose（stage 坐标）
        layer = None
        if fs is not None:
            field, val = fs
            lid = (val - 1) if field == 'followSlotId' else val
            layer = follow_pose(props, f0, lid)

        print('\n=== %s (%s) ===' % (plant, cn))
        print('  Marker2D local=%s  global(父链)=%s' % (tuple(round(v, 2) for v in m_local),
                                                        tuple(round(v, 2) for v in m_global)))
        print('  sprite offset=%s  followSlot=%s' % (sprite_offset, fs))
        pose_str = None if layer is None else tuple(round(v, 3) for v in layer)
        print('  follow layer pose=%s' % (pose_str,))

        # 烘焙 Idle 首帧：包围盒做画布，记录 (ox, oy)
        b0, b1, b2, b3 = slice_bbox(props, f0, rects, pages, skip)
        ox = math.floor(b0) - 1
        oy = math.floor(b1) - 1
        cw = math.ceil(b2) - ox + 1
        ch = math.ceil(b3) - oy + 1
        frame = a.raster_frame(props, atlas, f0, rects, pages, ox, oy, cw, ch, skip)

        # 候选发射点（stage 坐标 -> 画布坐标 = stage - (ox,oy)）
        candidates = []
        if layer is not None:
            a0, b0_, c0, d0, tx0, ty0 = layer
            # A) 纯父链 + offset（当前简化值）
            candidates.append(('A parent+offset', m_global[0] + sprite_offset[0],
                               m_global[1] + sprite_offset[1], (255, 0, 0)))
            # B) 平移 + local + offset（忽略旋转）
            candidates.append(('B trans+local+off', tx0 + m_local[0] + sprite_offset[0],
                               ty0 + m_local[1] + sprite_offset[1], (0, 255, 0)))
            # C) 完整合成：affine*(local+offset) - offset
            cx, cy = apply_affine(layer, m_local[0] + sprite_offset[0], m_local[1] + sprite_offset[1])
            candidates.append(('C affine*(l+off)-off', cx - sprite_offset[0], cy - sprite_offset[1], (0, 0, 255)))
            # D) affine*local（不含 offset）
            dx, dy = apply_affine(layer, m_local[0], m_local[1])
            candidates.append(('D affine*local', dx, dy, (255, 255, 0)))
        else:
            candidates.append(('A parent+offset', m_global[0] + sprite_offset[0],
                               m_global[1] + sprite_offset[1], (255, 0, 0)))

        # 画十字
        frame = frame.convert('RGB')
        px = frame.load()
        for label, sx, sy, color in candidates:
            cx = int(round(sx - ox))
            cy = int(round(sy - oy))
            for dx in range(-4, 5):
                for dy in range(-4, 5):
                    if 0 <= cx + dx < cw and 0 <= cy + dy < ch:
                        if abs(dx) <= 1 or abs(dy) <= 1:
                            px[cx + dx, cy + dy] = color
            print('  %-22s stage=(%7.2f,%7.2f)  canvas=(%d,%d)' % (label, sx, sy, cx, cy))

        out = outdir / ('%s_idle0.png' % cn)
        frame.save(out)
        print('  -> %s' % out)


if __name__ == '__main__':
    sys.exit(main())
