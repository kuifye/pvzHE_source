#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""探测每株植物在原始动画舞台坐标里的美术尺寸（等价世界单位）。

对 TD_PLANTS 的每个 saveName：
  1. 找到它的 Animate .res 与 .scn；
  2. 按 .scn 的节点结构合成 Idle 动画的舞台包围盒：
       - 单节点：Idle clip 各帧 slice_bbox 的并集；
       - 多节点：根节点同上，子节点按 follow_pose + child_transform
         （scale/offset/offsetRotate）逐帧变换后并入，behind 子节点只并入不做变换；
  3. 全程按 bake 的规则丢弃 LayerVisible=false 的图层、跳过纯填充图层。

输出宽度/高度即「美术像素」，本项目约定 1 美术像素 = 1 世界单位
（与 zombie 烘焙的 ART2WORLD=1.0 同一套口径）。
"""
import argparse
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pvztool.animation import anime_extract as a
from pvztool.animation.follow_layer import follow_pose, child_transform
from pvztool.animation.rebake_plant_giants import scene_nodes

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def plant_names():
    src = open(os.path.join(ROOT, 'native/src/orig/td_plant.h'), encoding='utf-8').read()
    out = []
    for line in src.splitlines():
        s = line.strip()
        if not s.startswith('{ "') or s.count(',') < 28:
            continue
        b = s.rstrip(',')
        b = b[b.index('{') + 1:b.rindex('}')]
        p = [x.strip() for x in re.split(r',(?=(?:[^"]*"[^"]*")*[^"]*$)', b)]
        out.append(p[0].strip('"'))
    return out


def hidden_layers(props, node):
    layers = props['layerDictionary']
    layers = layers.get('__dict__', layers)
    layers = {str(k).strip('"'): int(v) for k, v in layers.items()}
    return {layers[k.split('/', 2)[-1]] for k, v in node.items()
            if k.startswith('Animation/LayerVisible/') and not v
            and k.split('/', 2)[-1] in layers}


def idle_clip_name(node, clips, default_multi):
    name = node.get('Animation/Clip')
    if name and name in clips:
        return name
    for cand in (default_multi, 'Idle', 'Idle1'):
        if cand and cand in clips:
            return cand
    for k in clips:
        if 'idle' in k.lower():
            return k
    return None


def union(a, b):
    if a is None:
        return b
    if b is None:
        return a
    return (min(a[0], b[0]), min(a[1], b[1]), max(a[2], b[2]), max(a[3], b[3]))


def affine_box(box, t):
    sa, sb, sc_, sd, stx, sty = t
    xs, ys = [], []
    for (px, py) in ((box[0], box[1]), (box[2], box[1]), (box[0], box[3]), (box[2], box[3])):
        xs.append(sa * px + sc_ * py + stx)
        ys.append(sb * px + sd * py + sty)
    return (min(xs), min(ys), max(xs), max(ys))


def norm(s):
    return re.sub(r'[^a-z0-9]', '', s.lower())


def build_res_index(pck):
    """角色名 -> res 条目。大小写/下划线差异（PeaShooter vs Peashooter）统一掉。"""
    idx = {}
    for e in pck.entries:
        p = e['path']
        if not p.endswith('.res') or '/adobe_animate/' not in p or '/Anime/Character/Plant/' not in p:
            continue
        if any(k in p for k in ('/Config/', '/Packet/', '/Scene/', '/Armor/')):
            continue
        idx.setdefault(norm(p.rsplit('/', 1)[1][:-4]), e)
    return idx


_RES_INDEX = {}


def measure(pck, atlas, manifest, name):
    global _RES_INDEX
    if not _RES_INDEX:
        _RES_INDEX = build_res_index(pck)
    key = name[5:] if name.startswith('Plant') else name
    entry = _RES_INDEX.get(norm(key))
    if entry is None:
        return {'error': 'no res'}
    key = entry['path'].rsplit('/', 1)[1][:-4]
    props = a.parse_res(pck.read(entry))
    clips = a.get_clips(props)
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = a.detect_fill_media(atlas, rects, pages)

    scenes = [e for e in pck.entries
              if '/Anime/Character/Plant/' in e['path'] and e['path'].endswith('/' + key + '.scn')]
    nodes = scene_nodes(pck.read(scenes[0])) if len(scenes) == 1 else [('Root', {})]
    sprites = [(n, d) for n, d in nodes if 'flashAnimeData' in d] or nodes[:1]
    root_name, root = sprites[0]

    root_clip = idle_clip_name(root, clips, 'BodyIdle' if 'BodyIdle' in clips else 'Idle')
    if root_clip is None:
        return {'error': 'no idle clip', 'clips': list(clips)[:8]}
    lo, hi = clips[root_clip]
    root_hidden = hidden_layers(props, root)

    box = None
    for f in range(int(lo), int(hi) + 1):
        b = a.slice_bbox(props, f, rects, pages, skip, drop_layers=root_hidden)
        if b[0] > 1e17:
            continue
        box = union(box, b)

    children = []
    for cname, node in sprites[1:]:
        clip = idle_clip_name(node, clips, 'HeadIdle' if 'followParentSpriteLayerId' in node else 'Idle')
        if clip is None:
            continue
        c0, c1 = clips[clip]
        follow = node.get('followParentSpriteLayerId')
        behind = bool(node.get('show_behind_parent')) or node.get('z_index', 0) < 0
        children.append((cname, node, clip, int(c0), int(c1), follow, behind,
                         hidden_layers(props, node)))

    for cname, node, clip, c0, c1, follow, behind, hidden in children:
        if c1 - c0 != hi - lo:
            # 子动画循环长度不同：按比例取帧（与运行时 overlay_frame_at 同思路）
            pass
        for i in range(int(hi) - int(lo) + 1):
            cf = c0 + i if c1 - c0 == hi - lo else c0 + int(round(i * (c1 - c0) / max(1, hi - lo)))
            cb = a.slice_bbox(props, cf, rects, pages, skip, drop_layers=hidden)
            if cb[0] > 1e17:
                continue
            if follow is not None:
                pose = follow_pose(props, int(lo) + i, follow)
                if pose is None:
                    continue
                t = child_transform(pose, node.get('scale', [1, 1]),
                                    node.get('offset', [0, 0]), float(node.get('offsetRotate', 0)))
                cb = affine_box(cb, t)
            box = union(box, cb)

    if box is None:
        return {'error': 'empty bbox'}
    return {'clip': root_clip,
            'minx': round(box[0], 2), 'miny': round(box[1], 2),
            'maxx': round(box[2], 2), 'maxy': round(box[3], 2),
            'w': round(box[2] - box[0], 2), 'h': round(box[3] - box[1], 2),
            'sprites': len(sprites)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--pck', default=a.DEFAULT_PCK)
    ap.add_argument('--out', default=os.path.join(ROOT, 'work/plant_size_probe.json'))
    ap.add_argument('--only', nargs='*')
    args = ap.parse_args()
    pck = a.Pck(str(args.pck))
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf8', 'replace'))
    names = args.only or plant_names()
    result = {}
    for nm in names:
        try:
            r = measure(pck, atlas, manifest, nm)
        except Exception as exc:
            r = {'error': str(exc)}
        result[nm] = r
        if 'error' in r:
            print('ERR  %-28s %s' % (nm, r['error']), flush=True)
        else:
            print('OK   %-28s %-8s w=%7.2f h=%7.2f sprites=%d'
                  % (nm, r['clip'], r['w'], r['h'], r['sprites']), flush=True)
    json.dump(result, open(args.out, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('->', args.out)


if __name__ == '__main__':
    main()
