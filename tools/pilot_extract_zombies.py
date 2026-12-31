#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""anime_out 重建试点：从 pck 抽若干角色，测耗时与体积。

用法（只在系统 temp 跑，不写 NAS）：
  py -3.12 tools/pilot_extract_zombies.py --out C:/Users/58330/AppData/Local/Temp/pvz_anime_pilot \
      --chars ZombieNormal,ZombieFootball,ZombieJalapeno
"""
import argparse
import os
import sys
import time

_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/')
sys.path.insert(0, _ROOT + '/tools')

from pvztool.animation import anime_extract as ae
from pvztool.paths import default_pck, ROOT

ATLAS = ('.godot/imported/AdobeAnimateVisualTextureArray.png-'
         '8715e364d35f68768e479fefe3c2387b.s3tc.ctexarray')
MANIFEST = 'addons/AdobeAnimateEditor/GeneratedAtlas/AdobeAnimateGlobalAtlasManifest.tres'


def dir_size(d):
    total = 0
    files = 0
    for root, _dirs, names in os.walk(d):
        for n in names:
            total += os.path.getsize(os.path.join(root, n))
            files += 1
    return total, files


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', required=True)
    ap.add_argument('--chars', default='ZombieNormal')
    ap.add_argument('--pck', default=str(default_pck()))
    a = ap.parse_args()

    want = [x.strip() for x in a.chars.split(',') if x.strip()]
    t0 = time.time()
    pck = ae.Pck(a.pck)
    print('[pck] %d entries  %.1fs' % (len(pck.entries), time.time() - t0))
    atlas = ae.Atlas(pck.read(pck.find(ATLAS)))
    gm = ae.GlobalAtlasManifest(
        pck.read(pck.find(MANIFEST)).decode('utf-8', 'replace'))
    print('[ready] %.1fs' % (time.time() - t0))

    # 定位每个角色的 .res（同一 base 可能有多个路径，取第一个能导出的）
    found = {}
    for e in pck.entries:
        p = e['path']
        if '/Character/Zombie/' not in p or not p.endswith('.res'):
            continue
        if any(k in p for k in ('/Config/', '/Packet/', '/Scene/', '/Armor/',
                                '/DamagePoint/', 'StateMachine',
                                'ComponentSet', 'Animation')):
            continue
        base = os.path.basename(p)[:-4]
        if base in want:
            found.setdefault(base, []).append(e)

    os.makedirs(a.out, exist_ok=True)
    grand = 0
    for name in want:
        entries = found.get(name) or []
        if not entries:
            print('[miss] %s 无 .res' % name)
            continue
        t1 = time.time()
        ok = False
        for e in entries:
            try:
                m = ae.export_character(pck, atlas, gm, e, a.out)
            except Exception as ex:
                print('[err] %s: %s' % (name, ex))
                continue
            if m:
                ok = True
                break
        dt = time.time() - t1
        d = os.path.join(a.out, name)
        if not os.path.isdir(d):
            print('[fail] %s 未产出目录（%.1fs）' % (name, dt))
            continue
        size, files = dir_size(d)
        grand += size
        clip_n = len(m.get('clips') or {})
        print('[ok] %-26s %6.1fs  %3d clips  %4d files  %7.1f MB  cell=%sx%s'
              % (name, dt, clip_n, files, size / 1048576.0,
                 m.get('cell_w'), m.get('cell_h')))

    print('[total] %.1fs  %.1f MB  -> %s'
          % (time.time() - t0, grand / 1048576.0, a.out))


if __name__ == '__main__':
    main()
