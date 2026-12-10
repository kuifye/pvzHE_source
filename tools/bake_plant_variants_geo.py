#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_plant_variants_geo.py — 把重合成后的植物头变体按**现有几何**重烘。

为什么需要它
------------
compose_plant_zombies.py 输出的条带用的是「基础僵尸抽取时的 cell 几何」
（例如 ZombieNormal 199×178），而正式资源里每个变体都有自己的烘焙密度
（ZombieNormalPeaShooter 是 140×125），两者不相等。

tools/pvztool/animation/rebake_plant_variants.py 要求两者**严格相等**，否则
整变体跳过 —— 所以重合成后的变体它一个都吃不进去。本脚本改为和
rebake_normal_variants.py 同一口径：**以现有正式 PNG 为几何基准**，用
resize_strip 逐帧等比缩放，索引（ZSPR/ZSCLIP）一律不动。

只替换像素，不改表；所以跑完不需要动 native/src/animation/zombie_sprites_data.h。

用法
  # 试烘到临时目录（默认，不碰正式资源）
  python3 tools/bake_plant_variants_geo.py --out C:/Temp/pvz_variants

  # 写回正式资源（需显式 --write）
  python3 tools/bake_plant_variants_geo.py --out native/assets/game/zombies --write
"""
import argparse
import json
import os
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from pvztool.animation.bake_zombie_sprites import resize_strip  # noqa: E402
import variant_map  # noqa: E402

from PIL import Image  # noqa: E402
Image.MAX_IMAGE_PIXELS = None

ROOT = HERE.parent
ANIME_OUT = ROOT / 'work/anime_out'
ASSETS = ROOT / 'native/assets/game/zombies'
PACKETS_JSON = ROOT / 'native/src/orig/td_packet.h.json'
SPRITES_H = ROOT / 'native/src/animation/zombie_sprites_data.h'


def frame_counts(header):
    """从 ZSCLIP 读 (文件夹, 条带名) -> 帧数，用于校验帧序没漂。"""
    text = header.read_text(encoding='utf-8')
    out = {}
    for m in re.finditer(r'\{\s*"zombies/([^/"]+)/([^"]+)\.png"\s*,\s*(\d+)', text):
        out[(m.group(1), m.group(2))] = int(m.group(3))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--anime-out', type=Path, default=ANIME_OUT)
    ap.add_argument('--assets', type=Path, default=ASSETS)
    ap.add_argument('--recipes', type=Path, default=PACKETS_JSON)
    ap.add_argument('--sprites-h', type=Path, default=SPRITES_H)
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--only', default='')
    ap.add_argument('--write', action='store_true',
                    help='允许直接写进正式资源目录（否则只写独立目录）')
    args = ap.parse_args()

    if args.out.resolve() == args.assets.resolve() and not args.write:
        print('拒绝直接覆盖正式资源：加 --write 或换一个 --out 目录')
        return 2

    recipes = variant_map.load_packet_json(str(args.recipes)) or {}
    targets = sorted(v for v, r in recipes.items() if r.get('kind') == 'plant')
    if args.only:
        want = {x.strip() for x in args.only.split(',') if x.strip()}
        targets = [v for v in targets if v in want]
    counts = frame_counts(args.sprites_h)
    print('[bake] 目标变体 %d 个' % len(targets))

    made = 0
    variants_done = 0
    skip = {'no_manifest': [], 'no_ref': [], 'frame_mismatch': [], 'new_clip': []}
    for v in targets:
        mpath = args.anime_out / v / 'manifest.json'
        if not mpath.is_file():
            skip['no_manifest'].append(v)
            continue
        man = json.loads(mpath.read_text(encoding='utf-8'))
        clips = man.get('clips') or {}
        if not clips:
            skip['no_manifest'].append(v)
            continue
        v_ok = 0
        for clip, rec in sorted(clips.items()):
            rel = '%s/%s_%s.png' % (v, v, clip)
            ref = args.assets / rel
            key = ('zombies/' + rel)
            if not ref.is_file():
                # 正式资源里没有这条 clip：没有几何基准就不猜，也不擅自加 ZSCLIP。
                skip['new_clip'].append('%s/%s' % (v, clip))
                continue
            frames = int(rec['frames'])
            strip_name = '%s_%s' % (v, clip)
            if (v, strip_name) in counts and counts[(v, strip_name)] != frames:
                skip['frame_mismatch'].append('%s/%s(%d!=%d)'
                                              % (v, clip, frames, counts[(v, strip_name)]))
                continue
            src = args.anime_out / rec['strip'].replace('\\', '/')
            if not src.is_file():
                skip['no_ref'].append('%s/%s(src)' % (v, clip))
                continue
            with Image.open(ref) as ref_im, Image.open(src) as raw:
                fw, fh = ref_im.width // frames, ref_im.height
                new = resize_strip(raw.convert('RGBA'), frames, fw, fh)
                dst = args.out / rel
                dst.parent.mkdir(parents=True, exist_ok=True)
                new.save(dst)
            made += 1
            v_ok += 1
        if v_ok:
            variants_done += 1

    print('[bake] 落盘 %d 张条带，覆盖 %d 个变体' % (made, variants_done))
    if skip['new_clip']:
        print('[bake] 正式资源里没有的 clip（跳过，未加表）：%d 条' % len(skip['new_clip']))
        for s in skip['new_clip'][:12]:
            print('   ', s)
    for k in ('no_manifest', 'frame_mismatch'):
        if skip[k]:
            print('[bake] %s: %d 个' % (k, len(skip[k])))
            for s in skip[k][:8]:
                print('   ', s)
    if made and args.out.resolve() == args.assets.resolve():
        print('[bake] 已写入正式资源目录')
    return 0


if __name__ == '__main__':
    sys.exit(main())
