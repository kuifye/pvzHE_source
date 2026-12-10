#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""extract_overlay_variants.py — 「宿主 body + 子精灵叠加」型僵尸。

适用：原作 Sprite 场景里 root 用本体动画、再挂一个子 Sprite 节点的变体。

关键前提（已实测确认）
------------------
**所有 Adobe Animate 导出共用同一舞台坐标系**。所以只要用宿主自己的
(ox, oy, cw, ch) 去栅格化子精灵，位置天然正确，不需要猜挂点、
也不需要复刻节点变换。旗子僵尸（ZombieNormal + ZombieFlagpole）用这条
一次对位成功。

配方
----
  ZombieFlag        = ZombieNormal   + ZombieFlagpole(Idle)
  ZombieBobsledTeam = ZombieBobsledVehicle + ZombieBobsledMember × N

用法：python3 tools/extract_overlay_variants.py [--only Name]
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import anime_extract as A
import media_replace as M

# 工程根从脚本自身位置推导（脚本在 <root>/tools/ 下）。
# 早期写死 /mnt/misc/pvzHE_psv（WSL 挂载点），在 Windows 本地跑就找不到文件。
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/')
OUT = HERE + '/work/anime_out'

# variant -> (base, [ (overlayName, clip|None) ... ])
RECIPES = {
    'ZombieFlag': ('ZombieNormal', [('ZombieFlagpole', 'Idle')]),
    # v140 预留组合：原作没有「摇旗铁门」正式类型，但用户要求渲染规则不能
    # 留坑、以后想加就能加。宿主/子精灵与 ZombieFlag 完全相同，差别只在
    # export_character() 按变体名取的掩码：这个变体关掉拿门的左臂(5/25)
    # 与 body 里的右手(26)，只产只含 26 的 __shield_front 前景条带。
    # 对应 docs/僵尸组件渲染层次.md 第 9 节的接入清单。
    'ZombieFlagScreendoor': ('ZombieNormal', [('ZombieFlagpole', 'Idle')]),
}


def bobsled_offsets(pck, parse):
    """读 BobsledTeamNormalDefinition 的 passengerOffsets（4 个乘客位置）。"""
    e = None
    for x in pck.entries:
        if x['path'].endswith('/BobsledTeamNormalDefinition.res') and '/gameplay/' in x['path']:
            e = x
            break
    if e is None:
        return []
    props = parse(pck.read(e))
    for k in ('passengerOffsets', '"passengerOffsets"'):
        v = props.get(k)
        if isinstance(v, list) and v:
            return [p for p in v if isinstance(p, list) and len(p) >= 2]
    return []


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--pck', default=A.DEFAULT_PCK)
    ap.add_argument('--out', default=OUT)
    ap.add_argument('--only', default='')
    a = ap.parse_args()

    A.DEFAULT_PCK = a.pck
    pck = A.Pck(a.pck)
    atlas = A.Atlas(pck.read(pck.find(A.DEFAULT_ATLAS)))
    mo = A.GlobalAtlasManifest(pck.read(pck.find(A.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    want = set(s.strip() for s in a.only.split(',') if s.strip())
    recipes = dict(RECIPES)

    # 雪橇队：车体当 body，成员按 passengerOffsets 摆 N 份。
    # 注：offsets 是节点坐标，方向/单位需与舞台一致（同一坐标系下直接加即可）。
    offs = bobsled_offsets(pck, A.parse_res)
    print('[overlay] 雪橇乘客位置 %d 个: %s' % (len(offs), offs))
    if len(offs) >= 2:
        recipes['ZombieBobsledTeam'] = (
            'ZombieBobsledVehicle',
            [('ZombieBobsledMember', 'Walk', (float(o[0]), float(o[1]))) for o in offs])

    ok = fail = 0
    for variant, (base, ols) in sorted(recipes.items()):
        if want and variant not in want:
            continue
        res = A.find_char_res(pck, base)
        if res is None:
            print('  [skip] %-24s 宿主 %s 无 .res' % (variant, base))
            fail += 1
            continue
        overlays = []
        for item in ols:
            name, clip = item[0], item[1]
            dv = item[2] if len(item) > 2 else (0.0, 0.0)
            ov = A.load_overlay(pck, atlas, mo, name, clip)
            if ov:
                ov['dx'], ov['dy'] = dv
                overlays.append(ov)
        if not overlays:
            print('  [skip] %-24s 子精灵载入失败' % variant)
            fail += 1
            continue
        fake = dict(res)
        fake['path'] = res['path'].rsplit('/', 1)[0] + '/%s.res' % variant
        print('=== %s <- %s + %s' % (variant, base, [o['name'] for o in overlays]))
        m = A.export_character(pck, atlas, mo, fake, a.out, overlay=overlays)
        if m is None:
            print('  [fail] 导出为空')
            fail += 1
            continue
        # 记录配方，供 gen_packet_map / 文档追溯
        m['overlay_of'] = base
        m['overlay_names'] = [o['name'] for o in overlays]
        if m.get('clips'):
            import json
            with open(os.path.join(a.out, variant, 'manifest.json'), 'w', encoding='utf-8') as fp:
                json.dump(m, fp, ensure_ascii=False, indent=1)
        print('  [ok] %s: %d clips' % (variant, len(m['clips'])))
        ok += 1
    print('[overlay] 完成 ok=%d fail=%d' % (ok, fail))
    return 0 if fail == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
