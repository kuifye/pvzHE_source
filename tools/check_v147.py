#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""check_v147.py — 「anime_out 重建 + 头盔随头落 + 地面块重算几何」静态回归（只读）。

覆盖：
  1. 抽取器：extract_all_zombies 用 pvztool.paths.default_pck（不再写死旧机器
     的 PVZ_Hybrid 绝对路径），支持 --type/--only/--resume。
  2. 缺头条：__nohead 关的图层 = head_close ∪ head_layers，也就是帽子类
     （_helmet/_hardhat/_cap…）必须跟着头一起摘掉，否则植物头会被头盔顶穿。
  3. 打包：package_data 的 4 帧切页白名单包含 planthead，否则运行时找不到
     <body>__planthead__partNNN.png，植物头整层落空。
  4. 落盘：bake_plant_head_layers 用 anime_out 根解析 manifest 里的 strip
     （不能再拼一次变体目录，否则 <V>/<V>/<V>_clip.png）。
  5. 地面块：四个角色按真实美术重算了几何 —— world_h 不再是占位图撑大的值
     （BobsledMember 221 / Necromancer 218 是错的），foot_y 也不再等于画布底边。
  6. 落地结果：51 个植物头变体都有 __nohead / __planthead 条，且条宽与 body
     一致（同 cell、同帧序），没有一条是空图。

用法：py -3.12 tools/check_v147.py
"""
from __future__ import annotations

import json
import os
import re
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pvztool.paths import ROOT  # noqa: E402

import variant_map  # noqa: E402

Image.MAX_IMAGE_PIXELS = None
PASS = FAIL = 0

HDR = ROOT / 'native/src/animation/zombie_sprites_data.h'
HEAD_H = ROOT / 'native/src/animation/zombie_head_data.h'
ASSETS = ROOT / 'native/assets/game/zombies'
EXTRACT = ROOT / 'tools/extract_all_zombies.py'
PACKAGE = ROOT / 'native/package_data.py'
LAYERS = ROOT / 'tools/bake_plant_head_layers.py'


def ok(cond, msg):
    global PASS, FAIL
    if cond:
        PASS += 1
        print('  [ok] %s' % msg)
    else:
        FAIL += 1
        print('  [!!] %s' % msg)


def zspr():
    text = HDR.read_text(encoding='utf-8')
    out = {}
    pat = re.compile(r'\{\s*"([A-Za-z0-9_]+)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),'
                     r'\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),')
    for m in pat.finditer(text):
        out.setdefault(m.group(1), dict(
            cw=float(m.group(2)), ch=float(m.group(3)), world_h=float(m.group(4)),
            ref_h=float(m.group(5)), foot_y=float(m.group(6)), ref_cx=float(m.group(7))))
    return out


def frames_of():
    text = HDR.read_text(encoding='utf-8')
    out = {}
    for m in re.finditer(r'\{\s*"zombies/([^/"]+)/([^"]+)\.png"\s*,\s*(\d+)', text):
        out.setdefault(m.group(1), {})[m.group(2)] = int(m.group(3))
    return out


def test_extractor():
    print('--- 1 抽取器 ---')
    src = EXTRACT.read_text(encoding='utf-8')
    ok('default_pck' in src and 'PVZ_Hybrid/植物大战僵尸杂交重制版' not in src,
       'pck 路径走 pvztool.paths.default_pck，不写死旧机器路径')
    for flag in ("'--type'", "'--only'", "'--resume'"):
        ok(flag in src, '支持参数 %s' % flag)
    ok('manifest.json' in src and 'resume' in src,
       '--resume 以 manifest.json 存在为完成判据（manifest 最后写，天然是完成标记）')


def test_head_drop():
    print('--- 2 头盔随头一起摘 ---')
    src = (ROOT / 'tools/pvztool/animation/anime_extract.py').read_text(encoding='utf-8')
    ok('set(head_close or ()) | set(head_layers or ())' in src,
       '__nohead 的关层集合 = head_close ∪ head_layers')
    ok("'_helmet'" in src or '_helmet' in src,
       '帽子类后缀（_helmet 等）在 HEAD_LAYER_SUFFIX 里')


def test_package():
    print('--- 3 打包切页 ---')
    src = PACKAGE.read_text(encoding='utf-8')
    i = src.find('planthead')
    window = src[max(0, i - 200):i + 200] if i >= 0 else ''
    ok(i >= 0, '切页白名单包含 planthead')
    ok('nohead' in window, '白名单同一分支仍然包含 nohead')


def test_layer_paths():
    print('--- 4 层条路径解析 ---')
    src = LAYERS.read_text(encoding='utf-8')
    ok("a.anime_out / rec['strip']" in src,
       'planthead 用 anime_out 根解析 strip，不再拼 vdir')
    ok("a.anime_out / brec['strip']" in src, 'nohead 同样按根解析')


def test_ground_geometry():
    print('--- 5 地面块角色几何重算 ---')
    rows = zspr()
    # 旧值（占位图撑大）作为上限：如果回退，这些角色会重新超过阈值。
    limits = {'ZombieBobsledMember': 160.0,
              'ZombieBobsledMemberRedHelmet': 165.0,
              'ZombieNecromancer': 175.0,
              'ZombieSkeleton': 140.0}
    for name, cap in limits.items():
        r = rows.get(name)
        ok(r is not None, '%s 在 ZSPR 里' % name)
        if not r:
            continue
        ok(r['world_h'] <= cap,
           '%s world_h=%.0f <= %.0f（旧值被 Ground.png 撑大）'
           % (name, r['world_h'], cap))
        ok(r['foot_y'] < r['ch'] - 1.0,
           '%s foot_y=%.1f 不再等于画布底边 %.0f' % (name, r['foot_y'], r['ch']))
        ok(abs(r['world_h'] / max(1e-6, r['ref_h']) - 600.0 / 544.0) < 0.02,
           '%s world/ref=%.3f 与全局 1.103 一致'
           % (name, r['world_h'] / max(1e-6, r['ref_h'])))


def test_imported_layers():
    print('--- 6 落地层条 ---')
    recipes = variant_map.load_packet_json(
        str(ROOT / 'native/src/orig/td_packet.h.json')) or {}
    targets = sorted(v for v, r in recipes.items()
                     if r.get('kind') == 'plant' and r.get('base') != 'ZombieGargantuar')
    fr = frames_of()
    miss_nh, miss_ph, bad_size, empty = [], [], [], []
    checked = 0
    for v in targets:
        table = fr.get(v) or {}
        for strip_name, frames in table.items():
            if not strip_name.startswith(v + '_') or '__' in strip_name:
                continue
            clip = strip_name[len(v) + 1:]
            body = ASSETS / v / ('%s_%s.png' % (v, clip))
            if not body.is_file():
                continue
            checked += 1
            with Image.open(body) as b:
                size = b.size
            for suf, bucket in (('__nohead', miss_nh), ('__planthead', miss_ph)):
                p = ASSETS / v / ('%s_%s%s.png' % (v, clip, suf))
                if not p.is_file():
                    bucket.append('%s/%s' % (v, clip))
                    continue
                with Image.open(p) as im:
                    if im.size != size:
                        bad_size.append('%s/%s%s %s!=%s' % (v, clip, suf, im.size, size))
                    elif im.convert('RGBA').getchannel('A').getbbox() is None:
                        empty.append('%s/%s%s' % (v, clip, suf))
    ok(checked > 150, '扫到 %d 条植物头变体主体条' % checked)
    ok(not bad_size, '层条与 body 同尺寸（异常 %d）: %s' % (len(bad_size), bad_size[:3]))
    ok(not empty, '层条不是空图（空图 %d）: %s' % (len(empty), empty[:3]))
    # 死亡条本来就没有植物头、也不单独写 __nohead（尸体就是无头身体，
    # 主体条本身已经是无头版），这两种缺失是设计如此。
    def alive(x):
        return not re.search(r'death|die', x.split('/')[-1], re.I)
    missing_real = [x for x in miss_ph if alive(x)]
    ok(not missing_real,
       '非死亡 clip 都有 __planthead（缺 %d）: %s'
       % (len(missing_real), missing_real[:3]))
    miss_nh_real = [x for x in miss_nh if alive(x)]
    ok(not miss_nh_real,
       '非死亡 clip 都有 __nohead（缺 %d）: %s'
       % (len(miss_nh_real), miss_nh_real[:3]))


def test_head_table():
    print('--- 7 植物头名单 ---')
    txt = HEAD_H.read_text(encoding='utf-8')
    seg = txt.split('ZOMBIE_PLANT_HEADS')[1].split('};')[0]
    table = set(re.findall(r'"([^"]+)"', seg))
    recipes = variant_map.load_packet_json(
        str(ROOT / 'native/src/orig/td_packet.h.json')) or {}
    targets = {v for v, r in recipes.items()
               if r.get('kind') == 'plant' and r.get('base') != 'ZombieGargantuar'}
    ok(targets <= table,
       '配方里的 %d 个植物头变体全在 ZOMBIE_PLANT_HEADS（缺 %s）'
       % (len(targets), sorted(targets - table)[:4]))


def main():
    test_extractor()
    test_head_drop()
    test_package()
    test_layer_paths()
    test_ground_geometry()
    test_imported_layers()
    test_head_table()
    print('\nv147: %d passed, %d failed' % (PASS, FAIL))
    return 1 if FAIL else 0


if __name__ == '__main__':
    sys.exit(main())
