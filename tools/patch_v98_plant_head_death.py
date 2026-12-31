#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v98：把「植物头僵尸」的死亡条替换成无头身体条。

问题（用户 2026-11-06 反馈）
--------------------------
「植物僵尸出倒地动画时（就是切换倒地动画出来的瞬间），头应该立刻消失，
  为什么那个头还会在原地停留一会？」

根因
----
植物头僵尸（ZombieNormalPeaShooter 等）不是独立 Anime 角色，而是
「基础僵尸的无头身体条 + 一张静态植物头贴片」在烘焙期合成的
（tools/compose_plant_zombies.py）。旧脚本对**所有 clip** 都贴头，包括
Death1/Death2；而死亡 clip 求不出 head_region（full 与 nohead 都是无头），
于是回退到「站立姿态的 head_bbox」—— 身体已经倒地，植物头仍钉在站立时
的头部坐标上，看起来就是「头在原地停留一会」。

做法
----
死亡类 clip 直接用基础僵尸的 `<Base>_<clip>__nohead.png`（本来就无头）
按成品条的目标单帧尺寸逐帧 LANCZOS 缩放后拼回去，覆盖
`native/assets/game/zombies/<Variant>/<Variant>_<clip>.png`。

为什么不用重跑 compose+bake
--------------------------
bake 会重写 187 个僵尸的整棵资产树和两份索引头，容易带进无关漂移。
这里只改死亡条，帧数/单帧尺寸/文件命名都沿用现有成品，运行时
`zombie_sprites_data.h` 一行都不用动。

用法
  python tools/patch_v98_plant_head_death.py --dry-run
  python tools/patch_v98_plant_head_death.py
"""
import os
import sys
import json
import shutil
import argparse

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import variant_map
from PIL import Image

Image.MAX_IMAGE_PIXELS = None
ROOT = os.path.dirname(HERE)
ANIME_OUT = os.path.join(ROOT, 'work', 'anime_out')
ASSETS = os.path.join(ROOT, 'native', 'assets', 'game', 'zombies')
PACKETS_JSON = os.path.join(ROOT, 'native', 'src', 'orig', 'td_packet.h.json')
BACKUP = os.path.join(ROOT, 'work', '_bak_v98_death')


def death_clips(bmp):
    return sorted(c for c in (bmp.get('nohead_strips') or {}) if 'death' in c.lower())


def frames_of(path, n):
    im = Image.open(path).convert('RGBA')
    fw = im.size[0] // n
    return im, fw, im.size[1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--out', default=ASSETS)
    a = ap.parse_args()

    recipes = variant_map.load_packet_json(PACKETS_JSON)
    targets = {v: r for v, r in recipes.items() if r.get('kind') == 'plant'}
    print('[v98] 植物头变体 %d 个' % len(targets))

    done = skipped = missing = 0
    for v in sorted(targets):
        base = targets[v].get('base') or ''
        # 巨人（Gargantuar 系）的死亡条走 noimp/携带植物那一套，
        # 头也在身体图层里（compose 阶段就跳过），不在这里动。
        if 'Gargantuar' in base:
            print('  [skip] %-34s base=%s（巨人另行处理）' % (v, base))
            skipped += 1
            continue
        mp_path = os.path.join(ANIME_OUT, base, 'manifest.json')
        if not base or not os.path.isfile(mp_path):
            print('  [skip] %-34s base=%s 无 manifest' % (v, base))
            skipped += 1
            continue
        bmp = json.load(open(mp_path, encoding='utf-8'))
        vdir = os.path.join(a.out, v)
        if not os.path.isdir(vdir):
            print('  [skip] %-34s 成品目录不存在' % v)
            skipped += 1
            continue
        changed = []
        for clip in death_clips(bmp):
            dst = os.path.join(vdir, '%s_%s.png' % (v, clip))
            src = os.path.join(ANIME_OUT, base, '%s_%s__nohead.png' % (base, clip))
            if not os.path.isfile(dst):
                continue                       # 该变体成品里没有这条死亡动画
            if not os.path.isfile(src):
                print('  [miss] %-34s 缺 %s' % (v, os.path.basename(src)))
                missing += 1
                continue
            n = int((bmp['nohead_strips'][clip]).get('frames') or 0)
            if n <= 0:
                continue
            dim, dfw, dh = frames_of(dst, n)
            sim, sfw, sh = frames_of(src, n)
            strip = Image.new('RGBA', (dfw * n, dh), (0, 0, 0, 0))
            for i in range(n):
                fr = sim.crop((i * sfw, 0, (i + 1) * sfw, sh))
                if (sfw, sh) != (dfw, dh):
                    fr = fr.resize((dfw, dh), Image.LANCZOS)
                strip.paste(fr, (i * dfw, 0))
            if not a.dry_run:
                os.makedirs(os.path.join(BACKUP, v), exist_ok=True)
                shutil.copy2(dst, os.path.join(BACKUP, v, os.path.basename(dst)))
                strip.save(dst)
            changed.append(clip)
        if changed:
            done += 1
            print('  [ok] %-34s base=%-18s %s' % (v, base, ','.join(changed)))
        else:
            print('  [skip] %-34s 无死亡条可改' % v)
            skipped += 1

    print('[v98] 变体 %d 个已处理，跳过 %d，缺源 %d%s'
          % (done, skipped, missing, '（dry-run）' if a.dry_run else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main())
