#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""extract_media_variants.py — 提取「换色/换皮」变体僵尸（MediaReplace）。

这些变体在 pck 里没有自己的 .res，精灵场景 = 本体动画时间线 + 按媒体名换图。
本脚本对每个变体：拿本体 .res，把替换图塞进 raster_frame，产出一份**独立的**
精灵条目录 <Variant>/ —— 后续 bake 按普通僵尸处理，运行时零改动。

用法：
    python3 tools/extract_media_variants.py [--only Name1,Name2] [--list]
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import anime_extract as A
import media_replace as M
from ctex_dump import decode_ctex

# 工程根从脚本自身位置推导（脚本在 <root>/tools/ 下）。
# 早期写死 /mnt/misc/pvzHE_psv（WSL 挂载点），在 Windows 本地跑就找不到文件。
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/')
OUT = HERE + '/work/anime_out'


def find_res(pck, name):
    """找某个僵尸自己的 Animate .res（排除 Config/Packet/Scene/Armor）。"""
    for x in pck.entries:
        p = x['path']
        if not p.endswith('/%s.res' % name):
            continue
        if '/adobe_animate/' not in p or '/Anime/Character/Zombie/' not in p:
            continue
        if any(k in p for k in ('/Config/', '/Packet/', '/Scene/', '/Armor/')):
            continue
        return x
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--pck', default=A.DEFAULT_PCK)
    ap.add_argument('--out', default=OUT)
    ap.add_argument('--only', default='', help='逗号分隔，只处理这些变体')
    ap.add_argument('--list', action='store_true', help='只列出变体，不导出')
    a = ap.parse_args()

    A.DEFAULT_PCK = a.pck
    pck = A.Pck(a.pck)
    atlas = A.Atlas(pck.read(pck.find(A.DEFAULT_ATLAS)))
    mo = A.GlobalAtlasManifest(pck.read(pck.find(A.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    variants = M.scan(pck, A.parse_res)
    print('[media-replace] 发现 %d 个换色变体' % len(variants))
    want = set(s.strip() for s in a.only.split(',') if s.strip())
    if a.list:
        for v, info in sorted(variants.items()):
            print('  %-40s <- %-24s %d 张' % (v, info['base'], len(info['replace'])))
        return 0

    ok = fail = 0
    for v, info in sorted(variants.items()):
        if want and v not in want:
            continue
        base = info['base']
        res = find_res(pck, base)
        if res is None:
            print('  [skip] %-36s 本体 %s 无 .res' % (v, base))
            fail += 1
            continue
        imgs = M.load_override_images(pck, info['replace'], decode_ctex)
        if not imgs:
            print('  [skip] %-36s 替换图解不出来' % v)
            fail += 1
            continue
        # 用改过 path 的浅拷贝让 export_character 输出到 <Variant>/ 而不是 <Base>/
        fake = dict(res)
        fake['path'] = res['path'].rsplit('/', 1)[0] + '/%s.res' % v
        print('=== %s <- %s (%d/%d 张替换图)'
              % (v, base, len(imgs), len(info['replace'])))
        m = A.export_character(pck, atlas, mo, fake, a.out, media_replace=imgs)
        if m is None:
            print('  [fail] 导出为空')
            fail += 1
            continue
        print('  [ok] %s: %d clips' % (v, len(m['clips'])))
        ok += 1
    print('[media-replace] 完成 ok=%d fail=%d' % (ok, fail))
    return 0 if fail == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
