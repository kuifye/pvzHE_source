#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_plant_head_layers.py — 把「植物头僵尸」拆成可独立绘制的组件层。

背景
----
植物头僵尸（ZombieNormalPeaShooter / ZombieNormalJalapeno / ZombieImpPuffShroom …）
原先由 tools/compose_plant_zombies.py 把植物头**烙进**身体条，运行时只有一张
图，于是有三件事做不到：

  1) 层次：烙进去的头永远在身体里，头部护甲（橄榄球头盔、路障、铁桶）
     只能整帧压在上面；一旦某个变体的护甲是想「单独拿掉」的，头就跟着
     一起错位。
  2) 磁力菇：头盔/梯子/铁门/报纸这类是独立组件，被吸走时不能连头一起动。
  3) 独立演出：火爆辣椒的头要炸、倭瓜头要飞出去，而身体留在原地 ——
     头和身体必须在同一帧序下**分开**画。

所以 v146 起 compose 额外产出两条与 body 完全同 cell、同帧序的层：
    <V>_<clip>__nohead.png     纯身体（基础僵尸的 nohead 条）
    <V>_<clip>__planthead.png  只有植物头，位置=它贴在 cell 里的位置

本脚本负责把这两条层按**现有正式 body 条的 cell 几何**缩放落盘，
与 tools/pvztool/animation/rebake_normal_variants.py 同一套 resize_strip，
保证逐帧像素对齐、不引入新的索引（ZSCLIP / ZSPR 一律不动）。

用法
  # 试烘到临时目录看样张（不碰正式资源）
  python3 tools/bake_plant_head_layers.py --out C:/Temp/pvz_planthead

  # 写回正式资源（需要显式 --write）
  python3 tools/bake_plant_head_layers.py --out native/assets/game/zombies --write
"""
import argparse
import json
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from pvztool.animation.bake_zombie_sprites import resize_strip  # noqa: E402

from PIL import Image  # noqa: E402
Image.MAX_IMAGE_PIXELS = None

ROOT = HERE.parent
ANIME_OUT = ROOT / 'work/anime_out'
ASSETS = ROOT / 'native/assets/game/zombies'

LAYERS = ('nohead', 'planthead')


def convert(source, reference, output, frames):
    """按 reference 的 cell 几何缩放 source，落盘为 output。"""
    with Image.open(reference) as ref, Image.open(source) as raw:
        if ref.width % frames or raw.width % frames:
            raise ValueError('frame count mismatch: %s / %s' % (source, reference))
        cell_w, cell_h = ref.width // frames, ref.height
        out = resize_strip(raw.convert('RGBA'), frames, cell_w, cell_h)
        if out.size != ref.size:
            raise ValueError('geometry changed: %s' % output)
        output.parent.mkdir(parents=True, exist_ok=True)
        out.save(output)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--anime-out', type=Path, default=ANIME_OUT)
    ap.add_argument('--assets', type=Path, default=ASSETS)
    ap.add_argument('--only', default='', help='逗号分隔的变体名，默认全部')
    ap.add_argument('--write', action='store_true',
                    help='允许直接写进正式资源目录（否则只允许写到独立目录）')
    a = ap.parse_args()

    if a.out.resolve() == a.assets.resolve() and not a.write:
        print('拒绝直接覆盖正式资源：加 --write 或换一个 --out 目录')
        return 2
    want = {x.strip() for x in a.only.split(',') if x.strip()}

    made, skipped = [], {'no_manifest': 0, 'no_body': 0, 'no_layer': 0}
    for vdir in sorted(p for p in a.anime_out.iterdir() if p.is_dir()):
        variant = vdir.name
        if want and variant not in want:
            continue
        mpath = vdir / 'manifest.json'
        if not mpath.is_file():
            skipped['no_manifest'] += 1
            continue
        man = json.loads(mpath.read_text(encoding='utf-8'))
        heads = man.get('plant_head_strips') or {}
        bodies = man.get('nohead_strips') or {}
        if not heads:
            skipped['no_layer'] += 1
            continue
        for clip, rec in sorted(heads.items()):
            ref = a.assets / variant / ('%s_%s.png' % (variant, clip))
            if not ref.is_file():
                # 正式资源里还没有这个 clip 的 body 条（例如新变体还没全量重烘），
                # 没有几何基准就不猜，跳过。
                skipped['no_body'] += 1
                continue
            frames = int(rec['frames'])
            # manifest 里的 strip 是相对 anime_out 根的路径（含变体目录名），
            # 不能再拼一次 vdir，否则会变成 <V>/<V>/<V>_clip.png。
            src = a.anime_out / rec['strip'].replace('\\', '/')
            if not src.is_file():
                skipped['no_layer'] += 1
                continue
            convert(src, ref,
                    a.out / variant / ('%s_%s__planthead.png' % (variant, clip)),
                    frames)
            made.append('%s/%s__planthead.png' % (variant, clip))
            brec = bodies.get(clip)
            if brec and int(brec['frames']) == frames:
                bsrc = a.anime_out / brec['strip'].replace('\\', '/')
                if bsrc.is_file():
                    convert(bsrc, ref,
                            a.out / variant / ('%s_%s__nohead.png' % (variant, clip)),
                            frames)
                    made.append('%s/%s__nohead.png' % (variant, clip))

    print('[planthead] 落盘 %d 张层条' % len(made))
    print('[planthead] 跳过: %s' % skipped)
    variants = sorted({m.split('/')[0] for m in made})
    print('[planthead] 覆盖变体 %d 个: %s' % (len(variants), ', '.join(variants[:12]))
          + (' ...' if len(variants) > 12 else ''))
    if made and a.out.resolve() == a.assets.resolve():
        print('[planthead] 已写入正式资源目录')
    return 0


if __name__ == '__main__':
    sys.exit(main())
