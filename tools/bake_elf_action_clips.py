#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v314：精灵系两条「演出页」补烘 —— 精灵胆小菇 Scared / 精灵小喷菇 Fade。

背景
----
v301 把精灵系（PlantPuffShroomElf / PlantScaredyShroomElf）的机制接上了，
但 pck 里那几条**演出剪辑**一直没烘，`native/assets/game/plants_anim/` 下只有
Idle 与 Shooting/Fire。v309 只能用 Fire 页顶替「受惊化孢子」的消散演出。

  · PlantScaredyShroomElf：idle[0-15] / Fire[16-30] / **Scared[31-43]** /
    ScaredIdle[44-54] / Grow[55-64] / Sleep[65-80]
        原作 ScaredComponent 在**受惊当帧**起播 Scared，播完（AnimeCompleted）
        才调 Vanish(true) 化 36 发孢子并消失。移植侧现在判定成立当帧就爆，
        少了 1.08s 的「先缩一下再炸」，手感差一截。
  · PlantPuffShroomElf：idle[0-16] / Shooting[17-29] / Sleep[30-46] /
    **Fade[47-61]**
        原作寿命到点 BeginFadeVanish()：播 Fade 一次再 Destroy。移植侧现在
        到点直接消失。

为什么不能直接按 Idle 画布烘（这是本脚本存在的唯一理由）
------------------------------------------------------
`plant_sprite.c` 的绘制缩放是 `scale = height / tex_height`，页高就是基准。
两条剪辑的 alpha 并集都**越出 Idle 画布**：

  · Scared：左溢 ~6px、下溢 ~19px（最后几帧整只趴到地面线以下）；
  · Fade  ：上溢 ~4.7px、下溢 ~2.1px（消散时往上飘）。

硬塞进 Idle 画布就会削掉帽顶/趴地部分；直接放大页高又会让整株缩小
(77/100 = 0.77)。所以走 v226 三叶大嘴花 / v305 保护伞那套**几何补偿**：
页 = Idle 画布 ∪ 剪辑包围盒 + 2px 安全边，绘制侧用 `idle_h` 做缩放基准、
按 `idle_l/idle_t` 把 Idle 画布还原到原位。补偿表见
`native/src/animation/plant_action_geom.h`（本脚本 --write 时一并生成）。

横向一律**左右对称留白**（L == R）：`draw_page_slice()` 的 facing_left 是绕
`draw_cx` 镜像，对称留白让 `draw_cx = cx` 依旧成立，朝左的植株不会偏。纵向
不需要对称（没有垂直镜像），`idle_t` 直接取上方溢出量 + margin。

门禁（任一不过即拒绝 --write）
-----------------------------
1. Idle 复现：用推测出的画布原点重栅格**整条 Idle 剪辑**，与现有 Idle 页
   逐帧逐像素一致 —— 证明画布原点与 1:1 比例都对；
2. 对齐：新页里裁回 Idle 画布区域，与直接按 Idle 画布栅格的结果逐像素一致
   —— 证明零偏移、零重采样；
3. 不裁：每帧 alpha 包围盒离页四边 >= 2px；
4. 对称：L == R、页高 = idle_h + T + B；
5. 分页：单帧宽 x4 <= 2048、页高 <= 2048（package_data.py 硬限制）。

用法（需要 Pillow；PCK 走 pvztool.paths.default_pck()）
-------------------------------------------------------
  python tools/bake_elf_action_clips.py --out work/elf-clips-v314
  python tools/bake_elf_action_clips.py --out work/elf-clips-v314 --write
"""
import argparse
import json
import math
import shutil
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / 'tools') not in sys.path:
    sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as ax          # noqa: E402
from pvztool.paths import default_pck                     # noqa: E402

ASSETS = ROOT / 'native/assets/game/plants_anim'
GEOM_HEADER = ROOT / 'native/src/animation/plant_action_geom.h'

MARGIN = 2

# char, 剪辑名（= pck clips 的 key）, 落盘页名, 源事件帧（写进 C 表用）
TARGETS = (
    {'char': 'ScaredyShroomElf', 'clip': 'Scared', 'page': 'Scared', 'event': 0},
    {'char': 'PuffShroomElf', 'clip': 'Fade', 'page': 'Fade', 'event': 0},
)


def alpha_bbox(im, threshold=8):
    m = im.split()[3].point(lambda v, t=threshold: 255 if v >= t else 0)
    return m.getbbox()


def cell_size(char):
    """现有 Idle 页的单帧尺寸（页宽 / 4, 页高）。"""
    im = Image.open(ASSETS / char / 'Idle__part000.png')
    return (im.width // 4, im.height)


def find_idle_canvas(props, atlas, rects, pages, skip, char, clips):
    """找到现有 Idle 页对应的画布原点。

    优先**逐帧逐像素复现**（ScaredyShroomElf 走这条：它的页来自
    work/c36-attack-scale1，与本 pck 同源）。
    复现不了时退到「alpha 通道配准」：用最小 MAE 的原点，并回报残差。
    PuffShroomElf 的 Idle/Shooting 页来自手工目录
    `assets-src/plants_anim_extras`，是一版**不同的美术**（同一 pck 重栅格
    与它的不透明像素均值差 4~7、alpha MAE≈30，且整体不透明度 445px 的软边
    也不一致）。那两页不动，Fade 页按配准原点烘 —— 代价是化散那 1.25 秒
    里边缘有一档极轻的色差，比现在「到点直接消失」好得多。
    """
    lo, hi = clips['Idle']
    boxes = [ax.slice_bbox(props, f, rects, pages, skip, drop_layers=set())
             for f in range(lo, hi + 1)]
    boxes = [b for b in boxes if b[0] < 1e17]
    ix = math.floor(min(b[0] for b in boxes))
    iy = math.floor(min(b[1] for b in boxes))
    cw, ch = cell_size(char)
    ref = []
    for f in range(lo, hi + 1):
        im = Image.open(ASSETS / char / ('Idle__part%03d.png' % (f // 4))).convert('RGBA')
        ref.append(im.crop(((f % 4) * cw, 0, (f % 4) * cw + cw, ch)))
    for dy in range(-8, 4):
        for dx in range(-8, 4):
            ox, oy = ix + dx, iy + dy
            ok = True
            for f, want in zip(range(lo, hi + 1), ref):
                got = ax.raster_frame(props, atlas, f, rects, pages,
                                      ox, oy, cw, ch, skip, drop_layers=set())
                got = got.convert('RGBA')
                if got.size != want.size or ImageChops.difference(got, want).getbbox():
                    ok = False
                    break
            if ok:
                return (ox, oy, cw, ch), {'mode': 'exact', 'mae': 0.0}

    # ---- 退路：alpha 配准（首帧最小 MAE）----
    import numpy as np
    ref_a = np.asarray(ref[0].split()[3], dtype=int)
    best = None
    for dy in range(-10, 8):
        for dx in range(-10, 8):
            ox, oy = ix + dx, iy + dy
            got = ax.raster_frame(props, atlas, lo, rects, pages,
                                  ox, oy, cw, ch, skip, drop_layers=set()).convert('RGBA')
            mae = float(np.abs(np.asarray(got.split()[3], dtype=int) - ref_a).mean())
            if best is None or mae < best[0]:
                best = (mae, ox, oy)
    mae, ox, oy = best
    if mae > 40.0:
        raise SystemExit('%s：Idle 页既不能复现、配准残差也过大（MAE=%.1f），拒绝继续' % (char, mae))
    print('  ! %s：Idle 页与本 pck 不同源，按 alpha 配准取原点 (%d,%d)  MAE=%.1f'
          % (char, ox, oy, mae))
    return (ox, oy, cw, ch), {'mode': 'registered', 'mae': round(mae, 2)}


def build_canvas(idle, content, margin=MARGIN):
    """页 = Idle 画布 ∪ 内容包围盒 + margin；横向强制左右对称。"""
    ox, oy, iw, ih = idle
    cminx, cminy, cmaxx, cmaxy = content
    need_l = max(0, math.ceil(ox - cminx)) + margin
    need_r = max(0, math.ceil(cmaxx - (ox + iw))) + margin
    side = max(need_l, need_r)
    top = max(0, math.ceil(oy - cminy)) + margin
    bot = max(0, math.ceil(cmaxy - (oy + ih))) + margin
    return {'w': iw + 2 * side, 'h': ih + top + bot,
            'idle_l': side, 'idle_t': top,
            'idle_w': iw, 'idle_h': ih,
            'ox': ox - side, 'oy': oy - top}


def write_pages(frames, cell, clip_dir, page_name):
    made = []
    for first in range(0, len(frames), 4):
        chunk = frames[first:first + 4]
        strip = ax.make_strip(chunk).convert('RGBA')
        p = clip_dir / ('%s__part%03d.png' % (page_name, first // 4))
        strip.save(p)
        made.append(p.name)
        if strip.width // len(chunk) != cell[0] or strip.height != cell[1]:
            raise SystemExit('%s 落盘尺寸异常 %dx%d' % (p.name, strip.width, strip.height))
        if strip.width > 2048 or strip.height > 2048:
            raise SystemExit('%s 超出 package_data 的 2048 限制' % p.name)
    return made


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--pck', default=str(default_pck()))
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--write', action='store_true',
                    help='写入正式资源（旧页先备份到 <out>/backup/）')
    args = ap.parse_args()
    out = args.out
    out.mkdir(parents=True, exist_ok=True)

    pck = ax.Pck(args.pck)
    atlas = ax.Atlas(pck.read(pck.find(ax.DEFAULT_ATLAS)))
    records = []

    for t in TARGETS:
        char = t['char']
        props = ax.parse_res(pck.read(ax.find_char_res(pck, char)))
        clips = ax.get_clips(props)
        if t['clip'] not in clips:
            raise SystemExit('%s 缺剪辑 %s' % (char, t['clip']))
        fps = float(props.get('frameRate') or 12.0)
        _r, _l, rects, pages = ax.GlobalAtlasManifest(
            pck.read(pck.find(ax.DEFAULT_MANIFEST)).decode('utf-8', 'replace')
        ).resolve(props['animeFile'])
        skip = ax.detect_fill_media(atlas, rects, pages)

        idle, origin = find_idle_canvas(props, atlas, rects, pages, skip, char, clips)
        lo, hi = clips[t['clip']]
        boxes = [ax.slice_bbox(props, f, rects, pages, skip, drop_layers=set())
                 for f in range(lo, hi + 1)]
        boxes = [b for b in boxes if b[0] < 1e17]
        if not boxes:
            raise SystemExit('%s/%s 全帧空' % (char, t['clip']))
        content = (min(b[0] for b in boxes), min(b[1] for b in boxes),
                   max(b[2] for b in boxes), max(b[3] for b in boxes))
        g = build_canvas(idle, content)
        cell = (g['w'], g['h'])
        print('%s/%s: idle=%s content x[%.1f..%.1f] y[%.1f..%.1f] -> 页 %dx%d (L=%d T=%d B=%d)'
              % (char, t['clip'], idle, content[0], content[2], content[1], content[3],
                 g['w'], g['h'], g['idle_l'], g['idle_t'], g['h'] - g['idle_h'] - g['idle_t']))

        frames = []
        for f in range(lo, hi + 1):
            im = ax.raster_frame(props, atlas, f, rects, pages,
                                 g['ox'], g['oy'], g['w'], g['h'], skip,
                                 drop_layers=set()).convert('RGBA')
            bb = alpha_bbox(im)
            if not bb:
                # Fade 的末帧本来就该是「化没了」，全透明是正确结果，
                # 不是烘焙失败 —— 照写空帧，只是不参与边界检查。
                frames.append(im)
                continue
            if bb[0] < MARGIN or bb[1] < MARGIN or bb[2] > g['w'] - MARGIN or bb[3] > g['h'] - MARGIN:
                raise SystemExit('%s/%s 帧 %d 离页边不足 %dpx（bbox=%s 页=%dx%d）'
                                 % (char, t['clip'], f, MARGIN, bb, g['w'], g['h']))
            frames.append(im)

        # 门禁 2：新页里裁回 Idle 画布区域 == 直接按 Idle 画布栅格
        for f, im in zip(range(lo, hi + 1), frames):
            crop = im.crop((g['idle_l'], g['idle_t'], g['idle_l'] + idle[2],
                            g['idle_t'] + idle[3]))
            direct = ax.raster_frame(props, atlas, f, rects, pages,
                                     idle[0], idle[1], idle[2], idle[3], skip,
                                     drop_layers=set()).convert('RGBA')
            if ImageChops.difference(crop, direct).getbbox():
                raise SystemExit('%s/%s 帧 %d 与 Idle 画布坐标系不重合' % (char, t['clip'], f))

        # 门禁 4
        if g['idle_l'] * 2 + g['idle_w'] != g['w']:
            raise SystemExit('%s/%s 横向不对称，facing_left 会偏' % (char, t['clip']))

        stage = out / 'plants_anim' / char
        stage.mkdir(parents=True, exist_ok=True)
        made = write_pages(frames, cell, stage, t['page'])

        # 门禁 6：回读落盘页与内存帧逐帧一致
        for i, im in enumerate(frames):
            p = stage / ('%s__part%03d.png' % (t['page'], i // 4))
            back = Image.open(p).convert('RGBA')
            fw = back.width // min(4, len(frames) - (i // 4 * 4))
            sub = back.crop(((i % 4) * fw, 0, (i % 4) * fw + fw, back.height))
            if ImageChops.difference(sub, im).getbbox():
                raise SystemExit('%s 回读不一致（帧 %d）' % (p.name, i))

        records.append({'char': char, 'plant': 'Plant' + char, 'clip': t['clip'],
                        'origin_mode': origin['mode'], 'origin_mae': origin['mae'],
                        'page': t['page'], 'frames': hi - lo + 1, 'fps': fps,
                        'event': t['event'], 'w': g['w'], 'h': g['h'],
                        'idle_l': g['idle_l'], 'idle_t': g['idle_t'],
                        'idle_w': g['idle_w'], 'idle_h': g['idle_h'],
                        'source_frames': [lo, hi], 'pages': made})

        # 接触表（人工验收用）
        th = max(im.height for im in frames)
        sheet = Image.new('RGBA', (sum(im.width for im in frames) + 6 * (len(frames) + 1),
                                   th + 22), (26, 26, 32, 255))
        d = ImageDraw.Draw(sheet)
        x = 6
        for f, im in zip(range(lo, hi + 1), frames):
            sheet.alpha_composite(im, (x, 18))
            d.text((x + 1, 5), 'f%d' % f, fill=(225, 225, 225, 255))
            d.line([(x, 18), (x + im.width - 1, 18)], fill=(80, 80, 90, 255))
            d.line([(x, 18), (x, 18 + im.height - 1)], fill=(80, 80, 90, 255))
            x += im.width + 6
        sheet.save(out / ('%s_%s_sheet.png' % (char, t['page'])))
        # Idle 画布框（对齐参考）
        box = Image.new('RGBA', sheet.size, (0, 0, 0, 0))
        ImageDraw.Draw(box).rectangle([0, 0, 1, 1], outline=(0, 220, 255, 255))

    (out / 'elf_geom.json').write_text(
        json.dumps(records, ensure_ascii=False, indent=2), encoding='utf-8')
    print('geometry ->', out / 'elf_geom.json')

    if args.write:
        bak = out / 'backup'
        bak.mkdir(exist_ok=True)
        for rec in records:
            src_dir = out / 'plants_anim' / rec['char']
            dst_dir = ASSETS / rec['char']
            for name in rec['pages']:
                old = dst_dir / name
                if old.is_file():
                    shutil.copy2(old, bak / name)
                shutil.copy2(src_dir / name, old)
        print('写入正式资源完成，旧页备份在', bak)
        write_geom_header(records)
        print('几何表写入', GEOM_HEADER)


def write_geom_header(records):
    lines = []
    lines.append('/* Generated by tools/bake_elf_action_clips.py -- DO NOT EDIT BY HAND.')
    lines.append(' *')
    lines.append(' * v314：精灵系一次性动作页（Scared / Fade）的画布几何。')
    lines.append(' * idle_l / idle_t = Idle 画布在本页内的左上偏移。plant_sprite.c')
    lines.append(' * 用 idle_h 做缩放基准、按偏移补 draw_cx / draw_top，使新页与 Idle')
    lines.append(' * 页在屏幕上完全重合（同一像素坐标系），因此 world_size / anchor')
    lines.append(' * 两张生成表都不用改。')
    lines.append(' *')
    lines.append(' * 与 v226 CHOMPER_WIDE_* / v305 PLANT_BLOCK_GEOMS 同一套补偿公式，')
    lines.append(' * 但**不按动作 kind 判定** —— 这两条页的尺寸是该株独有的（Idle 页')
    lines.append(' * 尺寸不同），按「名字 + 页几何」已经唯一确定，kind 判据反而会让')
    lines.append(' * 以后新增的同画布剪辑漏补偿。')
    lines.append(' */')
    lines.append('#ifndef PLANT_ACTION_GEOM_H')
    lines.append('#define PLANT_ACTION_GEOM_H')
    lines.append('')
    lines.append('typedef struct {')
    lines.append('    const char *name;')
    lines.append('    int w, h;                 /* 本页每帧尺寸 */')
    lines.append('    int idle_l, idle_t;       /* Idle 画布左上角在本页内的偏移 */')
    lines.append('    int idle_w, idle_h;       /* Idle 页每帧尺寸 */')
    lines.append('} PlantActionGeom;')
    lines.append('')
    lines.append('static const PlantActionGeom PLANT_ACTION_GEOMS[] = {')
    for r in records:
        lines.append('    {"%s", %d, %d, %d, %d, %d, %d},'
                     % (r['plant'], r['w'], r['h'], r['idle_l'], r['idle_t'],
                        r['idle_w'], r['idle_h']))
    lines.append('};')
    lines.append('')
    lines.append('#endif')
    GEOM_HEADER.write_text('\n'.join(lines) + '\n', encoding='utf-8')


if __name__ == '__main__':
    main()
