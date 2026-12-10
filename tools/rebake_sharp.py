#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""rebake_sharp.py — 把「运行时被放大」的僵尸按屏幕密度重烘（只改这些目录）。

背景
----
`draw_zombie_sprite()` 的 scale = world_h * (544/600) / ref_h。ZSPR 里有一批行
是 v80（烘焙密度 = 屏幕密度）之前留下的，ref_h 只有屏幕需要的一半甚至 1/5，
于是这些僵尸一直在被拉伸 —— 天使/猫战士/小鬼/巨人/植物头系列"糊"的机械原因。

做法
----
对每个 scale > 1.02 的目录：

  target = cell_h * world_h * (544/600) / art_h * headroom

  · art_h 取 manifest 的 stand 站立包围盒高（与烘焙器同一个口径）
  · world_h 保持现值 —— 屏幕上多大完全不动，只提高像素密度
  · headroom 默认 1.2：图鉴立绘是 142px，比场上的 world_h*0.907 大约 1.2 倍，
    留这点余量让图鉴也是缩小采样而不是放大
  · 撞 2048 上限（一页 4 帧，4*fw <= 2048）时按上限截断并报出最终 scale

然后把该目录的 body 条与全部层条（`__nohead` / `__planthead` / `__armor_*` /
`__shield*` …）按同一个 (fw, target) 重新缩放，最后只改这一行的
cell_w / cell_h / ref_h / foot_y / ref_cx 与 part box —— **不动 ZSCLIP 索引**，
也不碰其它行。

用法
  py -3.12 tools/rebake_sharp.py                 # 试算，只报数
  py -3.12 tools/rebake_sharp.py --write         # 落盘（先全量生成到 temp 再拷）
  py -3.12 tools/rebake_sharp.py --only A,B --headroom 1.0 --write
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from pvztool.paths import ROOT  # noqa: E402
from pvztool.animation.bake_zombie_sprites import (  # noqa: E402
    resize_strip, measure_stand)

from PIL import Image  # noqa: E402

DATA_H = ROOT / 'native/src/animation/zombie_sprites_data.h'
ASSETS = ROOT / 'native/assets/game/zombies'
ANIME = ROOT / 'work/anime_out'
BACKUP = ROOT / 'work'

WORLD_SCALE = 544.0 / 600.0
PAGE_MAX = 2048
TARGET_MAX = 1024
TOL = 1.02
FRAGMENTS = ('__head', '__arm')

ROW_RE = re.compile(
    r'^(  \{ ")([A-Za-z0-9_]+)(", )([\d.]+)(, )([\d.]+)(, )([\d.]+)(, )([\d.]+)'
    r'(, )([\d.]+)(, )([\d.]+)(, \{)([^}]*)(\}, \{)([^}]*)(\}, ")([^"]*)("[,]? \{)([^}]*)'
    r'(\} \},)\s*$')


def load():
    text = DATA_H.read_text(encoding='utf-8')
    clips = {}
    seg = text[text.find('static const struct ZSClip ZSCLIP'):]
    for m in re.finditer(r'\{\s*"zombies/([^/"]+)/([^"]+)\.png"\s*,\s*(\d+),', seg):
        clips.setdefault(m.group(1), {})[m.group(2)[len(m.group(1)) + 1:]] = int(m.group(3))
    rows = []
    for line in text.splitlines():
        m = ROW_RE.match(line)
        if not m:
            continue
        g = m.groups()
        rows.append({'line': line, 'folder': g[1],
                     'cw': float(g[3]), 'ch': float(g[5]), 'world_h': float(g[7]),
                     'ref_h': float(g[9]), 'foot_y': float(g[11]), 'ref_cx': float(g[13]),
                     'starts': g[15], 'counts': g[17], 'armor': g[19], 'part': g[21]})
    return text, clips, rows


def manifest(folder):
    p = ANIME / folder / 'manifest.json'
    if not p.is_file():
        return None
    try:
        return json.loads(p.read_text(encoding='utf-8'))
    except Exception:
        return None


def plan_row(row, man, headroom):
    """算出新的 (target, fw) 与该行的新数值；不可行返回 None + 原因。

    art_h 必须用 measure_stand()（从导出的 PNG 上量 alpha 包围盒），不能用
    manifest 的 stand —— 后者是图层媒体矩形的并集（符号画布），比真实美术高
    10~30%。植物头变体尤其明显：ZombieNormalWallnut 的 stand 是 166，真实
    站立像素只有 118，拿 166 去算会把整只缩小 1/4。
    """
    if not man:
        return None, '无 manifest'
    meas = measure_stand(row['folder'], man)
    st = meas or man.get('stand')
    if not st or len(st) != 4:
        return None, '量不到站立包围盒'
    cw = float(man.get('cell_w') or row['cw'])
    ch = float(man.get('cell_h') or row['ch'])
    if cw <= 0 or ch <= 0 or row['world_h'] <= 0:
        return None, '几何为 0'
    art_h = float(st[3]) - float(st[1])
    if art_h <= 0:
        return None, '站立高度为 0'
    want = ch * row['world_h'] * WORLD_SCALE / art_h * headroom
    target = int(round(want))
    # 源条只有 ch 这么多像素，超过它就是凭空插值 —— 没必要，也省体积
    if target > ch:
        target = int(round(ch))
    fw_unclamped = max(1, int(round(cw * target / ch)))
    # 一页 4 帧：4*fw <= 2048
    fw_cap = PAGE_MAX // 4
    capped = False
    if fw_unclamped > fw_cap:
        target = int(round(target * fw_cap / float(fw_unclamped)))
        capped = True
    target = max(24, min(target, TARGET_MAX))
    fw = max(1, int(round(cw * target / ch)))
    sy = target / ch
    ref_h = max(1.0, art_h * sy)
    foot_y = float(st[3]) * sy
    ref_cx = (float(st[0]) + float(st[2])) * 0.5 * (fw / cw)
    scale_after = row['world_h'] * WORLD_SCALE / ref_h
    return {'target': target, 'fw': fw, 'ref_h': ref_h, 'foot_y': foot_y,
            'ref_cx': ref_cx, 'sy': sy, 'scale_after': scale_after,
            'capped': capped, 'art_h': art_h, 'cell': (cw, ch)}, ''


def split_asset(folder, name):
    """'ZombieX_Walk__nohead.png' -> ('Walk', 'nohead')；碎片图 -> (None, 'head')。"""
    stem = name[:-4] if name.lower().endswith('.png') else name
    for fr in FRAGMENTS:
        if stem == folder + fr:
            return None, fr[2:]
    if not stem.startswith(folder + '_'):
        return None, None
    rest = stem[len(folder) + 1:]
    if '__' in rest:
        clip, suffix = rest.split('__', 1)
    else:
        clip, suffix = rest, ''
    return clip, suffix


def bake_folder(folder, row, planv, clips, outdir, dry):
    """把该目录所有能对上源的条带重缩放到新 cell，返回 (张数, 跳过列表)。"""
    src_dir = ANIME / folder
    dst_dir = ASSETS / folder
    tmp_dir = outdir / folder
    made, skipped = 0, []
    for p in sorted(dst_dir.glob('*.png')):
        clip, suffix = split_asset(folder, p.name)
        src = src_dir / p.name
        if not src.is_file():
            skipped.append((p.name, '无源'))
            continue
        with Image.open(p) as im:
            w, h = im.size
        with Image.open(src) as sim:
            sw, sh = sim.size
            src_img = sim.convert('RGBA') if not dry else None
        if suffix in ('head', 'arm'):
            # 肢体碎片：单张，按目标密度缩放（烘焙器用 sy 而不是 fw/cw）
            nw = max(1, int(round(sw * planv['sy'])))
            nh = max(1, int(round(sh * planv['sy'])))
            if not dry:
                tmp_dir.mkdir(parents=True, exist_ok=True)
                src_img.resize((nw, nh), Image.LANCZOS).save(tmp_dir / p.name)
            made += 1
            continue
        frames = (clips.get(folder) or {}).get(clip)
        if not frames:
            skipped.append((p.name, 'clip 不在表里'))
            continue
        if sw % frames:
            skipped.append((p.name, '源宽 %d 不能被 %d 帧整除' % (sw, frames)))
            continue
        if abs(sw // frames - planv['cell'][0]) > 0.5:
            # 重抽之后帧数/画布变了：表里的 frames 已经对不上，别硬切
            skipped.append((p.name, '源 cell %dx%d 与 manifest %.0f 不符（帧数变了？）'
                            % (sw // frames, sh, planv['cell'][0])))
            continue
        if not dry:
            tmp_dir.mkdir(parents=True, exist_ok=True)
            resize_strip(src_img, frames, planv['fw'], planv['target']).save(tmp_dir / p.name)
        made += 1
    return made, skipped


def rebuild_row(row, planv):
    """只替换 6 个数值 + part box，其余原样保留。"""
    g = ROW_RE.match(row['line']).groups()
    part = g[21]
    if part and part != '-1.0f,-1.0f,0.0f,0.0f,-1.0f,-1.0f,0.0f,0.0f':
        vals = [float(x.strip().rstrip('f')) for x in part.split(',')]
        vals = [(-1.0 if v < 0 else v * planv['sy']) for v in vals]
        part = ','.join('%.1ff' % v for v in vals)
    return (g[0] + g[1] + g[2]
            + '%.1f' % planv['fw'] + g[4]
            + '%.1f' % planv['target'] + g[6]
            + '%.1f' % row['world_h'] + g[8]
            + '%.1f' % planv['ref_h'] + g[10]
            + '%.1f' % planv['foot_y'] + g[12]
            + '%.1f' % planv['ref_cx'] + g[14]
            + '{' + g[15] + '}, {' + g[17] + '}, "' + g[19] + '", {' + part + '} },')


def fix_orphans(folder, clips, rows=None, dry=False):
    """把「没有 anime_out 源」的层条按当前表的 cell 就地重采样。

    这类条带是 bake_head_armor_layers 直接从 pck 烘的（`__armor_*_stageN`），
    anime_out 里没有对应文件。body 换了 cell 之后它们是唯一还对不上的 ——
    必须跟着缩到同一格，否则护甲会偏、会大小不一。
    """
    if rows is None:
        _t, _c, rows = load()
    row = next((r for r in rows if r['folder'] == folder), None)
    if not row:
        return 0, []
    made, skipped = 0, []
    for p in sorted((ASSETS / folder).glob('*.png')):
        if (ANIME / folder / p.name).is_file():
            continue
        clip, suffix = split_asset(folder, p.name)
        frames = (clips.get(folder) or {}).get(clip)
        if not frames:
            # 用当前条宽和表里的 cell 反推帧数（老条带 cell 可能不一致）
            skipped.append((p.name, '推不出帧数'))
            continue
        with Image.open(p) as im:
            w, h = im.size
            if w % frames:
                skipped.append((p.name, '宽 %d 不能被 %d 整除' % (w, frames)))
                continue
            if (w // frames) == row['cw'] and h == row['ch']:
                continue
            if not dry:
                resize_strip(im.convert('RGBA'), frames, int(row['cw']), int(row['ch'])).save(p)
        made += 1
    return made, skipped


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--headroom', type=float, default=1.2,
                    help='像素密度余量（1.2 = 图鉴 142px 也够用；1.0 = 只够场上）')
    ap.add_argument('--only', default='')
    ap.add_argument('--write', action='store_true')
    ap.add_argument('--fix-orphans', action='store_true',
                    help='顺带把没有 anime_out 源的层条（__armor_*_stageN）缩到同一 cell')
    ap.add_argument('--fix-all-orphans', action='store_true',
                    help='对所有目录（含之前重烘过的）修正孤立层条 cell')
    ap.add_argument('--force', action='store_true', help='连 scale <= 1.02 的也重烘')
    a = ap.parse_args()
    only = {x.strip() for x in a.only.split(',') if x.strip()}

    text, clips, rows = load()
    todo, skip = [], []
    for row in rows:
        f = row['folder']
        if only and f not in only:
            continue
        scale = row['world_h'] * WORLD_SCALE / row['ref_h'] if row['ref_h'] else 0.0
        if scale <= TOL and not (a.force and only):
            continue
        man = manifest(f)
        if man is None:
            skip.append((f, '无 manifest（要从 pck 重抽）', scale))
            continue
        planv, why = plan_row(row, man, a.headroom)
        if planv is None:
            skip.append((f, why, scale))
            continue
        todo.append((row, planv, scale))

    print('[rebake] 目标 %d 个目录，跳过 %d（headroom %.2f）'
          % (len(todo), len(skip), a.headroom))
    print('%-38s %6s -> %6s   target  cell        %s'
          % ('folder', 'scale', 'after', '张数/跳过'))
    stamp = time.strftime('%Y%m%d-%H%M%S')
    outdir = Path(tempfile.gettempdir()) / ('pvz_rebake_' + stamp)
    total = 0
    new_lines = {}
    for row, planv, scale in todo:
        n, sk = bake_folder(row['folder'], row, planv, clips, outdir, dry=not a.write)
        total += n
        new_lines[row['folder']] = rebuild_row(row, planv)
        print('%-38s %6.2f -> %6.2f   %6d  %-10s %d%s'
              % (row['folder'], scale, planv['scale_after'], planv['target'],
                 '%.0fx%.0f' % (planv['fw'], planv['target']), n,
                 (' (跳过 %d)' % len(sk)) if sk else ''))
        for name, why in sk[:2]:
            print('      skip %-42s %s' % (name, why))

    if skip:
        print('\n[rebake] 跳过明细：')
        for f, why, scale in skip:
            print('  %-38s %.2fx  %s' % (f, scale, why))

    if not a.write:
        print('\n[rebake] 试算完成（%d 张待生成，未落盘）。加 --write 落盘。' % total)
        return 0

    # ---- 1) 把临时目录里的 PNG 拷回 assets ----
    copied = 0
    for folder in (outdir.iterdir() if outdir.is_dir() else ()):
        if not folder.is_dir():
            continue
        for p in folder.glob('*.png'):
            shutil.copyfile(p, ASSETS / folder.name / p.name)
            copied += 1
    # ---- 2) 只替换这些行 ----
    BACKUP.mkdir(parents=True, exist_ok=True)
    bak = BACKUP / ('backup-sharp-' + stamp)
    bak.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(DATA_H, bak / 'zombie_sprites_data.h')
    out = []
    replaced = 0
    for line in text.splitlines():
        m = ROW_RE.match(line)
        if m and m.group(2) in new_lines:
            out.append(new_lines[m.group(2)])
            replaced += 1
        else:
            out.append(line)
    DATA_H.write_text('\n'.join(out) + '\n', encoding='utf-8', newline='\r\n')
    print('\n[rebake] 拷回 %d 张 PNG，改写 %d 行；备份 %s'
          % (copied, replaced, bak / 'zombie_sprites_data.h'))
    if a.fix_orphans or a.fix_all_orphans:
        tot, det = 0, []
        targets = (sorted(p.name for p in ASSETS.iterdir() if p.is_dir())
                   if a.fix_all_orphans else (new_lines or sorted(only)))
        _t, _c, all_rows = load()
        for folder in targets:
            if not (ASSETS / folder).is_dir():
                continue
            n, sk = fix_orphans(folder, clips, all_rows)
            tot += n
            if sk:
                det.append((folder, sk))
        print('[rebake] 孤立层条重采样 %d 张%s'
              % (tot, '' if not det else '；跳过：' + ', '.join(
                  '%s(%d)' % (f, len(s)) for f, s in det)))
    print('[rebake] 临时目录 %s（可删）' % outdir)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
