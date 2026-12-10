#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_plant_muzzle.py — 从 pck 场景解析植物发射点（Marker2D）生成偏移表。

背景
----
杂交版发射点 = 植物战斗场景 .scn 里 firePosMarkerPaths 指向的 Marker2D 节点
（FireComponent.cs:3041 用 _firePosMarkers[posId].Position 出膛）。

本工具：
  1. 遍历 work/plant_attrs.json 里带 FireComponent.firePosMarkerPaths 的植物；
  2. 在 pck 里找该植物的战斗场景 Scene/TowerDefensePlantXxx.scn；
  3. 解析 PackedScene 节点树（parent 关系 + position）；
  4. 沿父链累加 position，得到 Marker2D「相对植物根」的坐标；
  5. 用 followSlotId / followParentSpriteLayerId 找到 Marker2D 跟随的动画图层，
     取 Idle 首帧的 stage 仿射，把 Marker2D 局部坐标变换到动画舞台坐标系；
  6. 输出「相对格子中心」的偏移表 native/src/battle/plant_muzzle_catalog.h +
     work/plant_muzzle_report.json（中间产物，C 侧查 gen_plant_anchor.py 合成表）。

重要口径（2026-11-09 三次修订）
------------------------------
两种跟随的**父子链不同，坐标系也不同**，不能一刀切加 sprite.offset：

  A) followSlotId（投手 / 香蒲等 47 株）
     Marker2D 挂在 AdobeAnimateSlot 下。AdobeAnimateSlot.cs:624 把
     slot.Transform 设成 layer_pose.Translated(sprite.offset)，
     FireComponent.cs:3041 的 GetLogicalGlobalPosition(Marker2D) 拿到的是
     「含 offset」的运行时全局位置，而 GetLogicalGlobalPosition() 无参版
     返回植物根 GlobalPosition（= 格心）。故：
         muzzle_rel = layer_pose * marker_local + sprite.offset

  B) followParentSpriteLayerId（豌豆/寒冰/机枪/裂荚/仙人掌射手 11 株）
     与「无 follow 的纯父链」（杨桃族 3 株）
     Marker2D 挂在 AdobeAnimateSprite.UpdateChild 管理的 Head 或直接父链下。
     follow_layer.child_transform() 的 parent visual offset 已抵消，算出的
     坐标本来就相对植物根，**不能再加 sprite.offset**。原版 C++ 豌豆系
     mX+24, mY-33（Plant.cpp Launch 表）与这里的 (+30,-16) 同象限；
     多加一次 offset 会变成 (-10,-56)，子弹从格心左侧冒出 —— v162 的 bug。

坐标约定：x 向右、y 向下为正，1 美术像素 = 1 世界单位（与 raster_frame 同系）。
report 同时保留 muzzle_stage（画布 stage 原值，供诊断图画点）与
offset_applied（本株实际加了多少），便于追溯。

用法：
  python tools/gen_plant_muzzle.py
  python tools/gen_plant_muzzle.py --only PlantCabbagepult   # 只跑单株调试
"""
import argparse
import json
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as a
from pvztool.animation.follow_layer import follow_pose, child_transform
from pvztool.paths import default_pck
from media_replace import _bundled

# parent 字段高位置位 0x40000000 表示「有父节点」，低 30 位是父索引
_PARENT_MASK = 0x3FFFFFFF


def parse_nodes(blob):
    """解析 Godot PackedScene 节点树，返回 [{name,type,parent,props}]。

    parent 是节点索引（根为 -1）。props 里 position 是 [x,y] 列表。
    """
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
    """返回 {node_index: (gx, gy)}，gx/gy 是每个节点相对「根」的累加 position。

    只累加 position（Godot Node2D 本地平移），不做 scale/rotation（植物场景
    里这些节点通常只有平移）。Marker2D 挂在 AdobeAnimateSlot 下，一路到根
    都是纯平移链。
    """
    result = {}
    # 按拓扑序（节点数组基本是父在前），逐节点累加
    for i, node in enumerate(nodes):
        px, py = node_position(node)
        if node['parent'] >= 0 and node['parent'] in result:
            bx, by = result[node['parent']]
            px += bx
            py += by
        result[i] = (px, py)
    return result


def find_markers(nodes):
    """返回 [{index, name, global_pos}]，global_pos 是相对根的累加坐标。"""
    gpos = marker_global_pos(nodes)
    out = []
    for i, node in enumerate(nodes):
        if node['type'] == 'Marker2D' or node['name'] == 'Marker2D' or 'Marker2D' in str(node['type']):
            out.append({'index': i, 'name': node['name'], 'global_pos': gpos[i],
                        'local_pos': node_position(node)})
    return out


def find_sprite_scene_offset(pck, char_name):
    """找精灵场景 <Char>.scn 根节点的 offset（动画舞台相对精灵根的偏移）。

    返回 [ox, oy] 或 None。精灵场景路径形如
    .../Plant/ChapterX/<Char>/<Char>.scn（注意不是 Scene/ 前缀那个）。
    """
    key = '/' + char_name + '.scn'
    for e in pck.entries:
        p = e['path']
        if p.endswith(key) and '/gameplay/' in p and '/Scene/' not in p:
            nodes = parse_nodes(pck.read(e))
            if nodes:
                off = nodes[0]['props'].get('offset')
                if isinstance(off, (list, tuple)) and len(off) >= 2:
                    return float(off[0]), float(off[1])
                # 有的场景 offset 可能叫别的，回退找任意节点的 offset
                for n in nodes:
                    o = n['props'].get('offset')
                    if isinstance(o, (list, tuple)) and len(o) >= 2:
                        return float(o[0]), float(o[1])
    return None


def find_battle_scene(pck, char_name):
    """找战斗场景 Scene/TowerDefensePlant<Char>.scn，返回 (path, blob) 或 None。

    少数植物场景名不带 Plant 前缀（SeaShroom -> TowerDefenseSeaShroom、
    IceSeaShroom -> TowerDefenseIceSeaShroom），走别名表兜底。
    """
    # 别名：场景名 != char_name（去 Plant 前缀后仍不同）
    alias = {
        'SeaShroom': 'TowerDefenseSeaShroom',
        'IceSeaShroom': 'TowerDefenseIceSeaShroom',
    }
    key = '/TowerDefensePlant' + char_name + '.scn'
    for e in pck.entries:
        if e['path'].endswith(key) and '/Scene/' in e['path']:
            return e['path'], pck.read(e)
    if char_name in alias:
        akey = '/' + alias[char_name] + '.scn'
        for e in pck.entries:
            if e['path'].endswith(akey) and '/Scene/' in e['path']:
                return e['path'], pck.read(e)
    return None, None


def char_name(plant_name):
    """PlantXxx -> Xxx（去掉 Plant 前缀）。"""
    return plant_name[5:] if plant_name.startswith('Plant') else plant_name


def find_anime_res(pck, char_name):
    """找植物的动画 .res（Anime/Character/Plant/.../<Char>.res），返回 props。"""
    key = '/' + char_name + '.res'
    for e in pck.entries:
        p = e['path']
        if p.endswith(key) and '/adobe_animate/' in p:
            return a.parse_res(pck.read(e))
    return None


def layer_id_of(props, track_name):
    """layerDictionary 反查 track 名 -> layer id。"""
    ld = props.get('layerDictionary')
    d = ld.get('__dict__', ld) if isinstance(ld, dict) else ld
    for k, v in d.items():
        if str(k).strip('"') == track_name:
            return int(v)
    return None


def layer_transform_at(props, layer_id, frame):
    """取指定 layer 在指定帧的舞台仿射 (a,b,c,d,tx,ty)，或 None。"""
    offs = props['frameOffsets']
    cnts = props['frameCounts']
    if frame >= len(offs):
        return None
    start = int(offs[frame]); count = int(cnts[frame])
    slid = props.get('sliceLayerIds')
    tr = props['sliceTransforms']
    for k in range(count):
        i = start + k
        if slid is not None:
            if int(slid[i]) != layer_id:
                continue
        t = tr[i*6:i*6+6]
        if len(t) == 6:
            return [float(x) for x in t]
    return None


def marker_marker_chain(nodes, marker_index):
    """返回从根到 Marker2D 的节点索引链（含 Marker2D 自身）。"""
    chain = []
    i = marker_index
    while i >= 0:
        chain.append(i)
        i = nodes[i]['parent']
    chain.reverse()
    return chain


def follow_slot_of(nodes, marker_index):
    """Marker2D 的祖先链里第一个「跟随动画图层」的 slot 信息。

    返回 (field_name, value) 或 None。不同植物的 slot 节点用不同字段：
      - AdobeAnimateSlot: followSlotId（跟随 slotLayerId = followSlotId - 1）
      - Head 等节点: followParentSpriteLayerId（直接是 layer id）
    """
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


def find_sprite_head(pck, char_name):
    """找精灵场景 <Char>.scn 里带 followParentSpriteLayerId 的 Head 节点。

    豌豆射手族（PeaShooter/SnowPea/SplitPea/ThreePeater/GatlingPea…）的战斗场景
    里 Marker2D 挂在一个「空」Head 节点下，真正的跟随信息
    （followParentSpriteLayerId + offset + scale + offsetRotate）写在
    精灵场景 <Char>.scn 的 Head 节点上。返回 props 或 None。
    """
    key = '/' + char_name + '.scn'
    for e in pck.entries:
        p = e['path']
        if p.endswith(key) and '/gameplay/' in p and '/Scene/' not in p:
            for node in parse_nodes(pck.read(e)):
                if 'Head' in node['name'] and isinstance(
                        node['props'].get('followParentSpriteLayerId'), int):
                    return node['props']
    return None


def head_follow_pose(anime, head_props, frame):
    """按精灵场景 Head 的 followParentSpriteLayerId 取 stage 位姿，合成
    child_transform（跟随图层旋转 + Head 的 offset/scale/offsetRotate）。

    返回 6 元 stage 仿射 (a,b,c,d,tx,ty) 或 None。语义与
    AdobeAnimateSprite.UpdateChild / follow_layer.child_transform 一致。
    """
    lid = int(head_props['followParentSpriteLayerId'])
    pose = follow_pose(anime, frame, lid)
    if pose is None:
        return None
    scale = head_props.get('scale', [1.0, 1.0])
    offset = head_props.get('offset', [0.0, 0.0])
    rot = float(head_props.get('offsetRotate', 0.0))
    return child_transform(pose, scale, offset, rot)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--only', default='', help='只跑指定 PlantXxx（逗号分隔，调试用）')
    ap.add_argument('--out', type=Path,
                    default=ROOT / 'native/src/battle/plant_muzzle_catalog.h')
    ap.add_argument('--report', type=Path, default=ROOT / 'work/plant_muzzle_report.json')
    args = ap.parse_args()

    pck_path = Path(os.environ.get('PVZ_PCK', default_pck()))
    pck = a.Pck(str(pck_path))
    attrs = json.load(open(ROOT / 'work' / 'plant_attrs.json', encoding='utf-8'))

    only = {s.strip() for s in args.only.split(',') if s.strip()}

    rows = []
    report = {}
    for plant in sorted(attrs):
        if only and plant not in only:
            continue
        e = attrs[plant]
        fire = e.get('comps', {}).get('FireComponent', {})
        paths = fire.get('firePosMarkerPaths', [])
        if not paths:
            continue
        cn = char_name(plant)
        scn_path, blob = find_battle_scene(pck, cn)
        if blob is None:
            report[plant] = {'cn': cn, 'status': 'no_scene'}
            continue
        nodes = parse_nodes(blob)
        markers = find_markers(nodes)
        if not markers:
            report[plant] = {'cn': cn, 'status': 'no_marker', 'scene': scn_path}
            continue
        # 动画 .res：解析 followSlot 跟随图层的 transform
        anime = find_anime_res(pck, cn)
        # 精灵场景 offset（动画舞台原点相对精灵根的偏移）。
        # 只有 followSlotId 分支才需要它，见文件头「重要口径」A/B。
        offset = find_sprite_scene_offset(pck, cn) or (0.0, 0.0)
        # 取第一个 Marker2D
        m = markers[0]
        # followSlot：Marker2D 父 slot 节点跟随的动画图层
        fs = follow_slot_of(nodes, m['index'])
        follow = None
        head = None
        if fs is not None and anime is not None:
            field, val = fs
            if field == 'followSlotId':
                lid = val - 1
                follow = layer_transform_at(anime, lid, 0)  # Idle 首帧
            else:  # followParentSpriteLayerId：Head 跟随，直接是 layer id
                # 战斗场景里的 Head 是空壳，跟随信息在精灵场景的 Head 上
                head = find_sprite_head(pck, cn)
                if head is not None:
                    follow = head_follow_pose(anime, head, 0)
                elif anime is not None:
                    follow = layer_transform_at(anime, val, 0)
        elif anime is not None:
            # 战斗场景没 follow 信息（如豌豆射手族战斗场景的 Head 是空壳），
            # 退到精灵场景找 Head 的 followParentSpriteLayerId
            head = find_sprite_head(pck, cn)
            if head is not None:
                follow = head_follow_pose(anime, head, 0)
                fs = ('followParentSpriteLayerId', int(head['followParentSpriteLayerId']))
        # 发射点：先算画布 stage 坐标，再按父子链决定是否加 sprite.offset。
        #   follow 是跟随图层的 stage 仿射（sliceTransforms，与 raster_frame
        #   同系）；Marker2D 是其子节点，局部 position 要经该仿射变换。
        lx, ly = m['local_pos']
        if follow is not None:
            a0, b0, c0, d0, tx0, ty0 = follow
            sx, sy = a0 * lx + c0 * ly + tx0, b0 * lx + d0 * ly + ty0
        else:
            # 无跟随图层（杨桃族）：退化为纯父链累加，本身就是节点树坐标
            sx, sy = m['global_pos']

        # A) AdobeAnimateSlot 分支：运行时 slot.Transform 含 sprite.offset，
        #    GetLogicalGlobalPosition(Marker2D) 也含它，要补上才是相对格心。
        # B) Head / 纯父链分支：child_transform 已抵消 parent visual offset，
        #    结果本来就相对植物根，再加一次会把射手挪到格心左侧（v162 bug）。
        if fs is not None and fs[0] == 'followSlotId':
            applied = [float(offset[0]), float(offset[1])]
            coord_frame = 'bake_stage'
        else:
            applied = [0.0, 0.0]
            coord_frame = 'plant_root'
        mx, my = sx + applied[0], sy + applied[1]
        follow_tx = follow_ty = None
        if follow is not None:
            follow_tx, follow_ty = follow[4], follow[5]
        rows.append({
            'plant': plant, 'cn': cn, 'muzzle_x': round(mx, 3), 'muzzle_y': round(my, 3),
            'marker_count': len(markers), 'offset': offset,
            'follow_slot': fs, 'follow_layer_t': follow,
            'coord_frame': coord_frame,
        })
        report[plant] = {'cn': cn, 'muzzle': [round(mx, 3), round(my, 3)],
                         'muzzle_stage': [round(sx, 3), round(sy, 3)],
                         'offset_applied': applied, 'coord_frame': coord_frame,
                         'marker_count': len(markers), 'offset': list(offset),
                         'follow_slot': fs, 'follow_layer_t': follow,
                         'scene': scn_path}
        print('%-28s muzzle=(%8.3f, %8.3f)  %-12s off=%s  followSlot=%s t=(%s,%s)'
              % (plant, mx, my, coord_frame, applied, fs,
                 ('%.1f' % follow_tx) if follow_tx is not None else '-',
                 ('%.1f' % follow_ty) if follow_ty is not None else '-'))

    # 输出 C 头文件
    L = []
    A = L.append
    A('/* 自动生成，勿手改 —— tools/gen_plant_muzzle.py')
    A(' *')
    A(' * 每株植物的弹丸出膛点（相对格子中心 / 植物根，世界单位）。')
    A(' * *** 这是中间产物，C 侧请不要 include 本表 ***')
    A(' * C 侧实际查 gen_plant_anchor.py 合成的 plant_anchor_catalog.h。')
    A(' * 数据来源：pck 战斗场景 .scn 里 firePosMarkerPaths 指向的 Marker2D，')
    A(' * 经跟随图层 Idle 首帧 stage 仿射变换：stage = layer_pose * marker_local。')
    A(' * 两种父子链的坐标系不同，不能一刀切加 sprite.offset：')
    A(' *   followSlotId（AdobeAnimateSlot）：slot.Transform 含 offset，')
    A(' *     muzzle_rel = stage + sprite.offset；')
    A(' *   followParentSpriteLayerId / 纯父链（Head、杨桃族）：')
    A(' *     child_transform 已抵消 parent visual offset，muzzle_rel = stage。')
    A(' * 逐株实际加了多少见 work/plant_muzzle_report.json 的 offset_applied /')
    A(' * coord_frame；画布 stage 原值见 muzzle_stage（供诊断图画点）。')
    A(' * 坐标约定：x 向右为正，y 向下为正；')
    A(' * 1 美术像素 = 1 世界单位，无需缩放或符号翻转。')
    A(' */')
    A('#ifndef PLANT_MUZZLE_CATALOG_H')
    A('#define PLANT_MUZZLE_CATALOG_H')
    A('')
    A('typedef struct {')
    A('\tconst char *name;')
    A('\tfloat muzzle_x;  /* 出膛点相对格子中心的 x（世界单位，+ 朝右） */')
    A('\tfloat muzzle_y;  /* 出膛点相对格子中心的 y（世界单位，+ 朝下） */')
    A('} PlantMuzzle;')
    A('')
    A('static const PlantMuzzle PLANT_MUZZLES[] = {')
    for r in rows:
        A('\t{ "%s", %9.3ff, %9.3ff }, /* %s */' % (r['plant'], r['muzzle_x'], r['muzzle_y'], r['cn']))
    A('};')
    A('')
    A('#define PLANT_MUZZLE_COUNT ((int)(sizeof(PLANT_MUZZLES)/sizeof(PLANT_MUZZLES[0])))')
    A('')
    A('#endif /* PLANT_MUZZLE_CATALOG_H */')
    args.out.write_text('\n'.join(L) + '\n', encoding='utf-8')
    args.report.write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')

    n_ok = len(rows)
    n_fail = len(report) - n_ok
    print('\n发射点植物 %d 株：成功 %d，失败 %d' % (len(report), n_ok, n_fail))
    print('-> %s' % args.out)
    print('-> %s' % args.report)
    return 0


if __name__ == '__main__':
    sys.exit(main())
