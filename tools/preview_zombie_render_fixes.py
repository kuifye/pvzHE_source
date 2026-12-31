#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""preview_zombie_render_fixes.py — 三类僵尸渲染问题的「修复前 / 修复后」样张。

只做离线审阅，**不改游戏资源**；默认全部输出到系统临时目录。

三类问题（v145）：
  A 密度：89/198 个 ZSPR 仍是 DENSITY=0.75 老条带，运行时放大 1.05~5.65 倍。
         本样张把正式低清条带按运行时倍率双线性放大，与 work/zombies-v80
         的高清候选条带按同一屏幕尺寸对比。
  B 地面：Godot 图集打包器给 Ground.png 参考层塞了 120x120 彩色/品红竖条
         占位图，旧 detect_fill_media() 只认纯蓝，4 个角色把「地面」一起烘进
         了贴图。本样张用同一画布、同一帧，分别按旧/新 skip_media 栅格化。
  C 植物头：compose_plant_zombies.py 早先用整条 clip 的头部并集框当每一帧
         的锚点，头没有真正挂到 head 节点。本样张用 ZombieNormal 的
         __head / __nohead 分层条带按帧重算锚点，重贴植物头。

用法：
  py -3.12 tools/preview_zombie_render_fixes.py
  py -3.12 tools/preview_zombie_render_fixes.py --out C:/Users/.../Temp --only abc
"""
from __future__ import annotations

import argparse
import math
import os
import re
import sys
import tempfile

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

Image.MAX_IMAGE_PIXELS = None

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
from pvztool.paths import ROOT
from pvztool.animation import anime_extract as ae
from pvztool.formats.pck_tool import Pck

PROD = os.path.join(ROOT, 'native/assets/game/zombies')
V80 = os.path.join(ROOT, 'work/zombies-v80')
HDR = os.path.join(ROOT, 'native/src/animation/zombie_sprites_data.h')
FONT = 'C:/Windows/Fonts/msyh.ttc'
WORLD_SCALE = 544.0 / 600.0


def font(sz):
    if os.path.isfile(FONT):
        try:
            return ImageFont.truetype(FONT, sz)
        except OSError:
            pass
    return ImageFont.load_default()


def load_header():
    txt = open(HDR, encoding='utf-8').read()
    clips, rows = {}, {}
    for m in re.finditer(r'\{\s*"(zombies/([^/"]+)/([^"]+\.png))"\s*,\s*(\d+)', txt):
        clips[m.group(3)] = int(m.group(4))
    for line in txt.splitlines():
        m = re.match(r'\s*\{\s*"(Zombie[^"]+)",\s*([\d.]+),\s*([\d.]+),'
                     r'\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+)', line)
        if m:
            rows[m.group(1)] = tuple(float(x) for x in m.groups()[1:])
    return clips, rows


def strip_frames(path, n):
    im = Image.open(path).convert('RGBA')
    cw = im.width // n
    return [im.crop((i * cw, 0, (i + 1) * cw, im.height)) for i in range(n)]


def clip_of(folder, name, clips):
    p = os.path.join(PROD, folder, '%s_%s.png' % (folder, name))
    key = '%s_%s.png' % (folder, name)
    if not os.path.isfile(p) or key not in clips:
        return None
    return strip_frames(p, clips[key])


def fit(img, box, resample=Image.LANCZOS):
    """等比缩放到指定框内，透明背景保留。"""
    w, h = img.size
    k = min(box[0] / max(1, w), box[1] / max(1, h))
    return img.resize((max(1, int(w * k)), max(1, int(h * k))), resample)


def tile(sheet, d, x, y, w, h, title, sub, img, bg=(255, 255, 255)):
    d.rectangle((x + 3, y + 3, x + w - 3, y + h - 3), fill=(255, 255, 255),
                outline=(203, 208, 218))
    d.text((x + 12, y + 9), title, fill=(22, 26, 34), font=font(15))
    d.text((x + 12, y + 31), sub, fill=(112, 122, 138), font=font(12))
    if img is None:
        return
    bx, by, bw, bh = x + 10, y + 52, w - 20, h - 62
    disp = fit(img, (bw, bh))
    canvas = Image.new('RGBA', disp.size, bg + (255,))
    canvas.alpha_composite(disp)
    sheet.paste(canvas.convert('RGB'),
                (bx + (bw - disp.width) // 2, by + (bh - disp.height) // 2))


# --------------------------------------------------------------------------
# A 密度
# --------------------------------------------------------------------------
def sheet_density(out, clips, rows, names):
    W, H, cols = 330, 300, 4
    lines = (len(names) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * W, lines * H * 2), (238, 240, 244))
    d = ImageDraw.Draw(sheet)
    for i, folder in enumerate(names):
        r = rows.get(folder)
        if not r:
            continue
        scale = r[2] * WORLD_SCALE / r[3] if r[3] else 1.0
        # 找一条两边都有的 Walk clip
        pf = os.path.join(PROD, folder)
        common = None
        for f in sorted(os.listdir(pf)):
            if '__' in f or not f.endswith('.png'):
                continue
            if os.path.isfile(os.path.join(V80, folder, f)):
                common = f[:-4]
                break
        if not common:
            continue
        name = common[len(folder) + 1:]
        old = clip_of(folder, name, clips)
        key = '%s_%s.png' % (folder, name)
        vp = os.path.join(V80, folder, key)
        new = strip_frames(vp, clips[key]) if os.path.isfile(vp) else None
        if not old or not new:
            continue
        idx = min(3, len(old) - 1, len(new) - 1)
        of, nf = old[idx], new[idx]
        # 统一到同一屏幕高度：低清按运行时 scale 双线性放大，高清按 1.0
        target_h = int(round(of.height * scale))
        before = of.resize((int(round(of.width * scale)), target_h), Image.BILINEAR)
        after = nf
        x, y = (i % cols) * W, (i // cols) * H * 2
        tile(sheet, d, x, y, W, H, folder + '  修复前',
             'cell %dx%d, runtime x%.2f (GPU bilinear)' % (of.width, of.height, scale),
             before)
        tile(sheet, d, x, y + H, W, H, folder + '  修复后',
             'cell %dx%d, runtime x1.00 (v80 hi-res)' % (nf.width, nf.height),
             after)
    p = os.path.join(out, 'pvz_fix_density.png')
    sheet.save(p)
    print('saved', p, sheet.size)


# --------------------------------------------------------------------------
# B 地面占位块
# --------------------------------------------------------------------------
def sheet_ground(out, names, frame_idx=3):
    pck = Pck(str(ROOT / 'PVZ_Hybrid' / '植物大战僵尸杂交重制版' /
                  '植物大战僵尸杂交版发布版0.30.0.Csharp.pck'))
    atlas_raw = pck.read(pck.find(ae.DEFAULT_ATLAS))
    atlas = ae.Atlas(atlas_raw)
    gm = ae.GlobalAtlasManifest(
        pck.read(pck.find(ae.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    entries = {}
    for e in pck.entries:
        p = e['path']
        b = os.path.basename(p)[:-4]
        if (b in names and p.endswith('.res') and '/Character/Zombie/' in p
                and not any(k in p for k in ('/Config/', '/Packet/', '/Scene/',
                                             '/Armor/', '/DamagePoint/'))):
            entries[b] = e

    W, H, cols = 330, 320, 2
    lines = (len(names) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * W, lines * H * 2), (238, 240, 244))
    d = ImageDraw.Draw(sheet)
    for i, name in enumerate(names):
        e = entries.get(name)
        if not e:
            continue
        props = ae.parse_res(pck.read(e))
        resolved = gm.resolve(props.get('animeFile'))
        if not resolved:
            continue
        _s, _c, rects, pages = resolved
        old_skip = ae.detect_fill_media(atlas, rects, pages)
        new_skip = set(old_skip) | ae.ground_reference_media_ids(props)
        cl = ae.get_clips(props)
        clip = next((c for c in ('Walk', 'Walk1', 'Idle', 'Drive') if c in cl), None)
        if not clip:
            continue
        f0, _f1 = cl[clip]
        f = f0 + frame_idx
        # 用旧 skip 求画布，保证前后两次栅格化几何完全一致
        minx = miny = 1e18
        maxx = maxy = -1e18
        for ff in range(int(props['frameMax'])):
            b = ae.slice_bbox(props, ff, rects, pages, old_skip)
            if b[0] >= 1e17:
                continue
            minx = min(minx, b[0]); maxx = max(maxx, b[2])
            miny = min(miny, b[1]); maxy = max(maxy, b[3])
        if minx >= 1e17:
            continue
        ox, oy = math.floor(minx), math.floor(miny)
        cw = max(1, int(math.ceil(maxx) - ox))
        ch = max(1, int(math.ceil(maxy) - oy))
        before = ae.raster_frame(props, atlas, f, rects, pages, ox, oy, cw, ch,
                                 old_skip)
        after = ae.raster_frame(props, atlas, f, rects, pages, ox, oy, cw, ch,
                                new_skip)
        x, y = (i % cols) * W, (i // cols) * H * 2
        tile(sheet, d, x, y, W, H, name + '  修复前',
             'skip by color only -> Ground.png 被烘进来', before)
        tile(sheet, d, x, y + H, W, H, name + '  修复后',
             'skip Ground.png by media name', after)
    p = os.path.join(out, 'pvz_fix_ground.png')
    sheet.save(p)
    print('saved', p, sheet.size)


# --------------------------------------------------------------------------
# C 植物头按帧锚定
# --------------------------------------------------------------------------
BASE = 'ZombieNormal'
HEAD_SINK = 2.0


def head_bbox_of(full, nohead):
    a1 = full.getchannel('A').point(lambda v: 255 if v > 8 else 0)
    a0 = nohead.getchannel('A').point(lambda v: 255 if v > 8 else 0)
    return ImageChops.subtract(a1, a0).getbbox()


def recover_head(composed, nohead):
    """从已合成条带里把植物头抠出来（不依赖原始植物条带）。

    正式合成用的是原始植物头 PNG（干净 alpha）；这里只是离线样张的近似还原。
    用「合成帧 - 无头帧」的 RGB 差做二值抠图，阈值取高一点以免把两套条带
    在身体上的细微编码差异也当成头像素，产生黑点毛边。
    """
    diff = ImageChops.difference(composed.convert('RGB'), nohead.convert('RGB'))
    mask = diff.convert('L').point(lambda v: 255 if v > 20 else 0)
    # 形态学闭运算：把头部内部因颜色相近产生的孔洞补上，避免黑色麻点。
    mask = mask.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.MinFilter(5))
    # 再把边缘往回收 2px，去掉闭运算带出来的轮廓外扩。
    mask = mask.filter(ImageFilter.MinFilter(3))
    mask = ImageChops.multiply(
        mask, composed.getchannel('A').point(lambda v: 255 if v > 8 else 0))
    bb = mask.getbbox()
    if not bb:
        return None
    # 二值 alpha：边缘不做二次混合，避免出现双重 alpha 造成的暗色晕圈。
    h = composed.crop(bb).convert('RGBA')
    h.putalpha(mask.crop(bb))
    return h


def reanchor(composed, nohead, head_layer):
    h = recover_head(composed, nohead)
    if h is None:
        return composed
    hb = head_layer.getchannel('A').getbbox()
    if not hb:
        return composed
    cx = (hb[0] + hb[2]) * 0.5
    by = hb[3] + HEAD_SINK
    out = nohead.copy().convert('RGBA')
    out.paste(h, (int(round(cx - h.width * 0.5)), int(round(by - h.height))), h)
    return out


def layer_frames(folder, clip, suffix, n):
    """分层条带（__head / __nohead）不在 ZSCLIP 索引里，按主条带的帧数切。"""
    p = os.path.join(PROD, folder, '%s_%s__%s.png' % (folder, clip, suffix))
    if not os.path.isfile(p):
        return None
    return strip_frames(p, n)


def sheet_planthead(out, clips, names, frames=(0, 3, 6, 9)):
    W, H, cols = 300, 300, len(frames)
    lines = len(names)
    sheet = Image.new('RGB', (cols * W, lines * H), (238, 240, 244))
    d = ImageDraw.Draw(sheet)
    for i, folder in enumerate(names):
        comp = clip_of(folder, 'Walk1', clips)
        if not comp:
            continue
        nh = layer_frames(BASE, 'Walk1', 'nohead', len(comp))
        hl = layer_frames(BASE, 'Walk1', 'head', len(comp))
        if not nh or not hl:
            print('  [skip]', folder, 'no layered strips')
            continue
        for j, fi in enumerate(frames):
            if fi >= len(comp):
                continue
            c, n, h = comp[fi], nh[fi], hl[fi]
            fixed = reanchor(c, n, h)
            # 上下对比：同一格内左半当前，右半修复
            x, y = j * W, i * H
            d.rectangle((x + 3, y + 3, x + W - 3, y + H - 3),
                        fill=(255, 255, 255), outline=(203, 208, 218))
            d.text((x + 10, y + 8), '%s  f%d' % (folder.replace('ZombieNormal', ''), fi),
                   fill=(22, 26, 34), font=font(14))
            d.text((x + 10, y + 28), '左: 当前   右: 逐帧挂到 head 节点',
                   fill=(112, 122, 138), font=font(11))
            bw, bh = (W - 24) // 2, H - 60
            for k, img in enumerate((c, fixed)):
                disp = fit(img, (bw, bh))
                cv = Image.new('RGBA', disp.size, (255, 255, 255, 255))
                cv.alpha_composite(disp)
                px = x + 8 + k * (bw + 8) + (bw - disp.width) // 2
                py = y + 50 + (bh - disp.height) // 2
                sheet.paste(cv.convert('RGB'), (px, py))
            d.line((x + W // 2, y + 50, x + W // 2, y + H - 10),
                   fill=(220, 80, 80), width=1)
    p = os.path.join(out, 'pvz_fix_planthead.png')
    sheet.save(p)
    print('saved', p, sheet.size)


def sheet_density_zoom(out, clips, rows, names):
    """头部细节 3 倍放大：同样的最终尺寸下，低清条带的糊一眼可见。"""
    W, H, cols = 300, 290, 4
    sheet = Image.new('RGB', (cols * W, H * 2 * ((len(names) + cols - 1) // cols)),
                      (238, 240, 244))
    d = ImageDraw.Draw(sheet)
    for i, folder in enumerate(names):
        r = rows.get(folder)
        if not r:
            continue
        scale = r[2] * WORLD_SCALE / r[3] if r[3] else 1.0
        common = None
        for f in sorted(os.listdir(os.path.join(PROD, folder))):
            if '__' in f or not f.endswith('.png'):
                continue
            if os.path.isfile(os.path.join(V80, folder, f)):
                common = f[:-4]
                break
        if not common:
            continue
        name = common[len(folder) + 1:]
        key = '%s_%s.png' % (folder, name)
        old = clip_of(folder, name, clips)
        vp = os.path.join(V80, folder, key)
        new = strip_frames(vp, clips[key]) if os.path.isfile(vp) else None
        if not old or not new:
            continue
        idx = min(3, len(old) - 1, len(new) - 1)
        of, nf = old[idx], new[idx]
        # 取相对坐标一致的「头部」区域（cell 上半部中央）
        def crop(im):
            w, h = im.size
            return im.crop((int(w * .22), int(h * .08), int(w * .78), int(h * .55)))
        target = (250, 200)
        zb = of.resize((int(of.width * scale), int(of.height * scale)),
                       Image.BILINEAR)
        zb = crop(zb).resize(target, Image.BILINEAR)
        za = crop(nf).resize(target, Image.LANCZOS)
        x, y = (i % cols) * W, (i // cols) * H * 2
        tile(sheet, d, x, y, W, H, folder + ' 头部放大 · 修复前',
             'cell %dx%d -> GPU x%.2f' % (of.width, of.height, scale), zb)
        tile(sheet, d, x, y + H, W, H, folder + ' 头部放大 · 修复后',
             'cell %dx%d -> x1.00' % (nf.width, nf.height), za)
    p = os.path.join(out, 'pvz_fix_density_zoom.png')
    sheet.save(p)
    print('saved', p, sheet.size)


def sheet_planthead_zoom(out, clips, names, frames=(9, 20)):
    """头颈 4 倍放大 + head 节点锚点十字：看头有没有真正挂到节点上。"""
    W, H, cols = 300, 300, len(frames) * 2
    sheet = Image.new('RGB', (cols * W, len(names) * H), (238, 240, 244))
    d = ImageDraw.Draw(sheet)
    box = (38, 12, 118, 82)
    for i, folder in enumerate(names):
        comp = clip_of(folder, 'Walk1', clips)
        if not comp:
            continue
        nh = layer_frames(BASE, 'Walk1', 'nohead', len(comp))
        hl = layer_frames(BASE, 'Walk1', 'head', len(comp))
        if not nh or not hl:
            continue
        for j, fi in enumerate(frames):
            if fi >= len(comp):
                continue
            c, n, h = comp[fi], nh[fi], hl[fi]
            fixed = reanchor(c, n, h)
            hb = h.getchannel('A').getbbox()
            for k, img in enumerate((c, fixed)):
                zc = img.crop(box).resize((320, 280), Image.NEAREST).convert('RGBA')
                z = Image.new('RGBA', zc.size, (255, 255, 255, 255))
                z.alpha_composite(zc)
                if hb:
                    mx = (hb[0] + hb[2]) * .5 - box[0]
                    my = hb[3] - box[1]
                    dd = ImageDraw.Draw(z)
                    px, py = int(mx * 4), int(my * 4)
                    dd.line((px - 9, py, px + 9, py), fill=(255, 40, 40, 255), width=2)
                    dd.line((px, py - 9, px, py + 9), fill=(255, 40, 40, 255), width=2)
                x = (j * 2 + k) * W
                y = i * H
                tile(sheet, d, x, y, W, H,
                     '%s f%d %s' % (folder.replace('ZombieNormal', ''), fi,
                                    '当前' if k == 0 else '逐帧锚定'),
                     '红十字 = head 节点底边中心', z)
    p = os.path.join(out, 'pvz_fix_planthead_zoom.png')
    sheet.save(p)
    print('saved', p, sheet.size)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(tempfile.gettempdir(), 'pvz_fix'))
    ap.add_argument('--only', default='', help='a/b/c/az/cz 逗号分隔，只跑指定样张')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    only = set(x.strip().lower() for x in a.only.split(',') if x.strip())
    clips, rows = load_header()

    dens = ['ZombieAxe', 'ZombieDigger', 'ZombieNormal',
            'ZombieFootballGargantuar', 'ZombieDuckRider',
            'ZombieDisco', 'ZombieSwanRider', 'ZombieFatGold']
    plants = ['ZombieNormalPeaShooter', 'ZombieNormalWallnut',
              'ZombieNormalSnowPea', 'ZombieNormalSunflower',
              'ZombieNormalChomper', 'ZombieNormalThreePeater']
    if not only or 'a' in only:
        sheet_density(a.out, clips, rows, dens)
    if not only or 'az' in only:
        sheet_density_zoom(a.out, clips, rows, dens[:4])
    if not only or 'b' in only:
        sheet_ground(a.out,
                     ['ZombieBobsledMember', 'ZombieBobsledMemberRedHelmet',
                      'ZombieNecromancer', 'ZombieSkeleton'])
    if not only or 'c' in only:
        sheet_planthead(a.out, clips, plants)
    if not only or 'cz' in only:
        sheet_planthead_zoom(a.out, clips, plants[:3])
    return 0


if __name__ == '__main__':
    sys.exit(main())
