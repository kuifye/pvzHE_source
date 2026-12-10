#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把僵尸精灵条升级到「屏幕像素密度」，让运行时 scale 恒为 1.0。

背景
----
烘焙脚本早年用 DENSITY=0.75（TARGET_MAX=200）把原始条带压到很小的画布，
运行时 draw_zombie_sprite() 再按 scale = S(world_h) / ref_h 放大回去。
实测全场 scale 中位 **1.476**、最大 **5.653** —— 也就是普通僵尸普遍被
GPU 双线性拉大一半，糊是必然的。

v80 起 bake_zombie_sprites.py 改成 target = ch * world_h * WORLD_SCALE / art_h，
使 ref_h 恰好等于屏幕高度 S(world_h)，scale == 1.0。但重跑主烘焙会重建
ZSCLIP / ZSPR 索引（785 -> 905 clips、ZS_COUNT 199 -> 196），而正式源里还
混着 v76/v77 手工合并的矿工钻地、撑杆跳死亡、换色变体等素材 —— 直接整体
替换会打断这些修复。

所以这里做**增量升级**，只动两样东西：
  1. 对「整目录所有 PNG 都在新烘焙里有同名高分辨率版本」的目录，逐文件覆盖；
     目录里只要有一个文件缺新版本、或带护甲/碎片等无帧数信息的文件，就整目录
     跳过（否则同一角色的 cell 高度会不一致）。
  2. 只更新 ZSPR 行里的 ref_h / foot_y / ref_cx 与 part[8]（乘 k），
     ZSCLIP、starts[]、counts[]、armor、world_h、ZS_COUNT **一律不动**。

world_h 已核对：新旧烘焙从同一 pck 量的 art_h 完全一致（119 个共同 folder
差异 0.0%），所以新条带与旧 world_h 天然配套，僵尸屏幕尺寸一点不变。

用法
----
  python3 tools/upgrade_zombie_sprite_density.py \
      --baked work/zombies-v80 \
      --baked-header work/zombie_sprites_data_v80.h \
      [--dry-run] [--allow-partial]

v145 新增 --allow-partial：v80 候选烘焙没有产出手工变体/碎片/护甲条，
旧版因此把「主条带有高清、但目录不齐」的 22 个角色整目录跳过，运行时
仍被放大 1.3~2.2 倍。开启后按统一倍率补齐（缺的文件 LANCZOS 放大，
保证同目录 cell 高度一致），见 plan_partial()。
"""
import argparse
import glob
import os
import re
import shutil
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OLD_ASSETS = ROOT / 'native/assets/game/zombies'
OLD_HEADER = ROOT / 'native/src/animation/zombie_sprites_data.h'

# { "folder", cw, ch, world_h, ref_h, foot_y, ref_cx, {...}, {...}, "armor", {...} },
ZSPR_ROW = re.compile(
    r'^(\s*\{\s*")(Zombie[^"]+)("\s*,\s*)([\d.]+)(\s*,\s*)([\d.]+)'
    r'(\s*,\s*)([\d.]+)(\s*,\s*)([\d.]+)(\s*,\s*)([\d.]+)'
    r'(\s*,\s*)([\d.]+)(.*?)(\{[^}]*\})\s*\},?\s*$')


def parse_zspr(path):
    """folder -> dict(cw,ch,world_h,ref_h,foot_y,ref_cx,box)"""
    out = {}
    for line in path.read_text(encoding='utf-8').splitlines():
        m = re.match(
            r'\s*\{\s*"(Zombie[^"]+)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),'
            r'\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),.*?,\s*"[^"]*",\s*\{([^}]*)\}',
            line)
        if not m:
            continue
        box = [float(x) for x in re.findall(r'-?[\d.]+', m.group(8))]
        out[m.group(1)] = {
            'cw': float(m.group(2)), 'ch': float(m.group(3)),
            'world_h': float(m.group(4)), 'ref_h': float(m.group(5)),
            'foot_y': float(m.group(6)), 'ref_cx': float(m.group(7)),
            'box': box,
        }
    return out


def clip_paths(header):
    return set(re.findall(r'\{\s*"(zombies/[^\"]+\.png)"\s*,',
                          header.read_text(encoding='utf-8')))


def pick_directories(baked, clips):
    """返回 (可整目录升级的目录, 统计)"""
    good, skipped = [], {'no_bake': 0, 'missing_file': 0, 'extra_asset': 0,
                         'frame_mismatch': 0, 'not_taller': 0}
    frames = {}
    for p, n in re.findall(r'\{\s*"(zombies/[^\"]+\.png)",\s*(\d+)\s*,',
                           OLD_HEADER.read_text(encoding='utf-8')):
        frames[p] = int(n)
    for d in sorted(os.listdir(OLD_ASSETS)):
        od, nd = OLD_ASSETS / d, baked / d
        if not od.is_dir():
            continue
        olds = sorted(Path(f).name for f in glob.glob(str(od / '*.png')))
        if not olds:
            continue
        if not nd.is_dir():
            skipped['no_bake'] += 1
            continue
        bad = None
        for name in olds:
            rel = 'zombies/%s/%s' % (d, name)
            nf = nd / name
            if not nf.is_file():
                bad = 'missing_file'; break
            if rel not in clips:
                bad = 'extra_asset'; break       # 护甲条 / 碎片，帧数未知
            n = frames.get(rel)
            if not n:
                bad = 'frame_mismatch'; break
            ow, oh = Image.open(od / name).size
            nw, nh = Image.open(nf).size
            if nw % n:
                bad = 'frame_mismatch'; break
            if nh <= oh:
                bad = 'not_taller'; break       # 不要把高分辨率换成低分辨率
        if bad:
            skipped[bad] += 1
        else:
            good.append(d)
    return good, skipped


def plan_partial(baked, clips):
    """v145：为「只有部分 PNG 有高清候选」的目录生成补齐方案。

    v80 全量烘焙没有产出手工变体/碎片/护甲条（例如 ZombieAxe 的
    ZombieAxe_Fire.png 与 __armor_axe.png），旧版因此把整个目录判为不可升级，
    22 个本来有高清主条带的角色被整目录留在 0.75 密度、运行时放大 1.3~2.2
    倍 —— 用户反馈「板斧、矿工等一大批僵尸特别模糊」的主因。

    这里放宽为「部分升级」：只要目录里至少一张主条带存在更高分辨率的同名
    候选，就按统一倍率 k 升级整个目录：
      * 有高清候选的文件直接覆盖（真细节）；
      * 没有候选的文件按 k 用 LANCZOS 放大（不新增细节，但保证同目录所有
        cell 高度一致，否则同一角色换动作时脚会跳、护甲会错位）。
    k 由所有「新图确实更高」的同名文件共同算出，必须一致（误差 < 2%），
    否则说明该目录的两套素材不是同一次烘焙，宁可跳过。
    """
    frames = {}
    for p, n in re.findall(r'\{\s*"(zombies/[^\"]+\.png)",\s*(\d+)\s*,',
                           OLD_HEADER.read_text(encoding='utf-8')):
        frames[p] = int(n)
    plans = {}
    for d in sorted(os.listdir(OLD_ASSETS)):
        od, nd = OLD_ASSETS / d, baked / d
        if not od.is_dir() or not nd.is_dir():
            continue
        ratios, hires, upscale = [], [], []
        for old in sorted(Path(f).name for f in glob.glob(str(od / '*.png'))):
            new = nd / old
            if not new.is_file():
                upscale.append(old)
                continue
            ow, oh = Image.open(od / old).size
            nw, nh = Image.open(new).size
            rel = 'zombies/%s/%s' % (d, old)
            n = frames.get(rel)
            if (rel in clips and n and nw % n == 0 and nh > oh):
                ratios.append(nh / oh)
                hires.append(old)
            else:
                upscale.append(old)
        if not ratios:
            continue
        k = sum(ratios) / len(ratios)
        if max(ratios) - min(ratios) > 0.02 or k <= 1.001:
            continue
        plans[d] = {'k': k, 'hires': hires, 'upscale': upscale}
    return plans


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--baked', type=Path, default=ROOT / 'work/zombies-v80')
    ap.add_argument('--baked-header', type=Path,
                    default=ROOT / 'work/zombie_sprites_data_v80.h')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--allow-partial', action='store_true',
                    help='允许「部分文件有高清候选」的目录做补齐升级（v145）')
    args = ap.parse_args()

    new_geo = parse_zspr(args.baked_header)
    clips = clip_paths(OLD_HEADER)
    good, skipped = pick_directories(args.baked, clips)
    replaceable = set(good) & set(new_geo)
    partial = (plan_partial(args.baked, clips) if args.allow_partial else {})
    partial = {d: p for d, p in partial.items() if d not in replaceable}
    targets = replaceable | set(partial)
    print('可整目录升级 %d 个（新几何表覆盖 %d 个）' % (len(good), len(replaceable)))
    print('可部分补齐升级 %d 个' % len(partial))
    print('跳过原因:', skipped)

    files = sum(len(glob.glob(str(OLD_ASSETS / d / '*.png'))) for d in targets)
    print('将覆盖 / 重建 %d 张 PNG' % files)
    if args.dry_run:
        print('dry-run，未写入')
        if partial:
            for d in sorted(partial)[:12]:
                p = partial[d]
                print('  partial %-36s k=%.3f hires=%d upscale=%d'
                      % (d, p['k'], len(p['hires']), len(p['upscale'])))
        return

    # 1) 覆盖贴图（只覆盖旧目录里已有的同名文件，不引入新烘焙多出的碎片图）
    for d in sorted(replaceable):
        for src in glob.glob(str(args.baked / d / '*.png')):
            dst = OLD_ASSETS / d / Path(src).name
            if dst.is_file():
                shutil.copy2(src, dst)

    # 1b) 部分补齐：有高清候选的直接覆盖，其余按同一倍率 LANCZOS 放大，
    #     保证同目录所有条带 cell 高度一致。
    for d, plan in sorted(partial.items()):
        k = plan['k']
        for name in plan['hires']:
            shutil.copy2(args.baked / d / name, OLD_ASSETS / d / name)
        for name in plan['upscale']:
            dst = OLD_ASSETS / d / name
            im = Image.open(dst).convert('RGBA')
            nw, nh = max(1, round(im.width * k)), max(1, round(im.height * k))
            im.resize((nw, nh), Image.LANCZOS).save(dst)

    # 2) 只改 ZSPR 的几何字段，索引一律不动
    raw = OLD_HEADER.read_bytes()
    nl = '\r\n' if b'\r\n' in raw else '\n'   # read_text 会吞掉 CRLF，必须读 bytes
    text = raw.decode('utf-8')
    old_geo = parse_zspr(OLD_HEADER)
    out, changed = [], 0
    for line in text.splitlines():
        m = re.match(r'\s*\{\s*"(Zombie[^"]+)",', line)
        if not m or m.group(1) not in targets:
            out.append(line)
            continue
        folder = m.group(1)
        old = old_geo.get(folder)
        new = new_geo.get(folder)
        if new is None and folder in partial and old:
            # 候选几何表没有该行时，用实测倍率同比放大现有几何。
            k = partial[folder]['k']
            new = dict(old)
            for key in ('ref_h', 'foot_y', 'ref_cx'):
                new[key] = old[key] * k
            new['box'] = [(-1.0 if v < 0 else v * k) for v in old['box']]
        if not old or not new or old['ref_h'] <= 0 or new['ref_h'] <= 0:
            out.append(line)
            continue
        k = new['ref_h'] / old['ref_h']
        # 前 6 个浮点：cw ch world_h ref_h foot_y ref_cx。cw/ch/world_h 保持不变。
        parts = re.match(
            r'^(\s*\{\s*"[^"]+",\s*)([\d.]+)(,\s*)([\d.]+)(,\s*)([\d.]+)'
            r'(,\s*)([\d.]+)(,\s*)([\d.]+)(,\s*)([\d.]+)(,\s*)(.*)$', line)
        if not parts:
            out.append(line)
            continue
        g = parts.groups()
        # g: 0=prefix 1=cw 2=sep 3=ch 4=sep 5=world_h 6=sep 7=old_ref_h
        #    8=sep 9=old_foot_y 10=sep 11=old_ref_cx 12=sep 13=行尾其余部分
        # 行尾（starts/counts/armor/part）必须原样拼回，漏掉会截断整行。
        rebuilt = (g[0] + g[1] + g[2] + g[3] + g[4] + g[5] + g[6]
                   + '%.1f' % new['ref_h'] + g[8] + '%.1f' % new['foot_y']
                   + g[10] + '%.1f' % new['ref_cx'] + g[12] + g[13])
        # part[8] 是行内最后一个花括号组：烘焙像素坐标，按同一比例缩放。
        # -1 是「无此部件」哨兵，必须保留。
        last = rebuilt.rfind('{')
        end = rebuilt.find('}', last) if last >= 0 else -1
        if last >= 0 and end > last:
            vals = [v.strip().rstrip('f') for v in rebuilt[last + 1:end].split(',')]
            if len(vals) == 8:
                scaled = ','.join(
                    '-1.0f' if float(v) < 0 else '%.1ff' % (float(v) * k)
                    for v in vals)
                rebuilt = rebuilt[:last + 1] + scaled + rebuilt[end:]
        out.append(rebuilt)
        changed += 1
    OLD_HEADER.write_bytes((nl.join(out) + nl).encode('utf-8'))
    print('更新 ZSPR 行 %d 条 -> %s' % (changed, OLD_HEADER))


if __name__ == '__main__':
    main()
