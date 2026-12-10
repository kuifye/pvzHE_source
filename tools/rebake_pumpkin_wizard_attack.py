#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v310：巫师南瓜（PlantPumpkinWizard）Attack 动作页重烘 —— 对称加宽，运行时零改动。

问题
----
巫师南瓜的 Attack 剪辑从来没有接进游戏，两个原因叠在一起：

1. `plant_action_catalog.h` 里**没有本株的 FIRE 条目** ——
   `plant_visual_prepare()` 查不到 profile 直接 return，
   `comp_wizard_update()` 里那句 prepare 永远不生效；
2. 就算补上条目，页几何也不对。现有 Attack 页是 128x100，而按源切片算的自然
   画布是 160x125 —— 早期 `work/gen-allplants-attack` 批次把它整体压到了
   **0.8 倍**（128/160 = 100/125 = 0.8）。Idle 页是 134x124（1:1，来自
   c36-idle-scale1）。绘制侧 `scale = height / tex_height` 只认页高，于是播
   Attack 时整株被拉到 1.24 倍再缩回，等于「胀大一下」+ 掉 20% 分辨率。

修法（为什么不走 v226 那套运行时补偿）
--------------------------------------
v226 给三叶大嘴花加的是 `plant_wide_canvas.h` 的几何补偿（scale 换基准 +
cx 补 (R-L)/2 + top 上移 T）。那套能用，但要在 `plant_sprite.c` 的公共绘制
路径里再加一条 `strcmp` 分支 —— 巫师南瓜只有**单侧溢出 9px**，用不着这么重。

实测：21 帧 Attack 的 alpha 并集在源坐标是 x[-13,115] y[-36,80]，
Idle 画布是 x[-28,106] y[-38,86] —— **上下都不出框，只有右边超 9px**
（抬手施法时手臂伸出去）。所以只要把页**左右对称**各加 L=R=11（9 + 2px
安全边），页高保持 124 不变：

  · 页高不变 → `scale = height / tex_height` 与 Idle 完全相同，不用换基准；
  · 左右对称 → `draw_cx = cx` 仍然把 Idle 画布摆在正中（`draw_page_slice`
    的 facing_left 也是绕 cx 镜像，对称留白让翻转同样不会偏）；
  · 页底 = Idle 画布底（T=B=0）→ `draw_top = bottom - height` 不用动。

也就是说 **`plant_sprite.c` 一个字都不用改**，页宽 134→156 只多两列透明像素，
屏幕占用与现在那张被拉大的 128x100（等效 158.7x124）几乎一样。

门禁（任一不过即拒绝 --write）
-----------------------------
1. Idle 复现：用推测画布 (-28,-38,134,124) 重栅格 21 帧 Idle，与现有 6 页
   **逐帧逐像素一致** —— 证明画布原点与 1:1 比例都对（错了这里立刻红）；
2. 对齐：每帧 Attack 在新页里「裁回 Idle 画布区域」与直接按 Idle 画布栅格的
   结果逐像素一致 —— 证明零偏移、零重采样；
3. 不裁：每帧 alpha 包围盒离四边 >= 2px；
4. 对称：L == R（不对称就必须上运行时补偿，本脚本直接拒绝）；
5. 分页：单帧宽 x4 <= 2048、页高 <= 2048（package_data.py 硬限制）。

用法（需要 Pillow）
-------------------
  python tools/rebake_pumpkin_wizard_attack.py --out work/wizard-attack-v310
  # 看过 <out>/wizard_attack_sheet.png 与 wide_canvas.json 之后再写正式资源：
  python tools/rebake_pumpkin_wizard_attack.py --out work/wizard-attack-v310 --write

重建链位置：与 Idle/Damage 无关，可单独跑；但若之后有人重跑
`gen_plants_anim.py` 且该株来源指回 gen-allplants-attack，本页会被 0.8 倍版
覆盖 —— 重跑后请再执行一次本脚本（check_v310_wizard_attack.py 会挡住）。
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

CHAR = 'PumpkinWizard'
ASSETS = ROOT / 'native/assets/game/plants_anim' / CHAR
# 现有 Idle 页画布（由源切片 alpha 并集 + 1px 推出，脚本用 21 帧复现来验证）。
IDLE_CANVAS = (-28, -38, 134, 124)
ATTACK_CLIP = (21, 41)
MARGIN = 2


def alpha_bbox(im, threshold=8):
    m = im.split()[3].point(lambda v, t=threshold: 255 if v >= t else 0)
    return m.getbbox()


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
    props = ax.parse_res(pck.read(ax.find_char_res(pck, CHAR)))
    clips = ax.get_clips(props)
    if clips['Attack'] != ATTACK_CLIP:
        raise SystemExit('Attack 帧区间漂移：脚本 %s vs pck %s'
                         % (ATTACK_CLIP, clips['Attack']))
    _r, _l, rects, pages = ax.GlobalAtlasManifest(
        pck.read(pck.find(ax.DEFAULT_MANIFEST)).decode('utf-8', 'replace')).resolve(
            props['animeFile'])
    atlas = ax.Atlas(pck.read(pck.find(ax.DEFAULT_ATLAS)))
    skip = ax.detect_fill_media(atlas, rects, pages)

    def raster(frame, canvas):
        return ax.raster_frame(props, atlas, frame, rects, pages,
                               *[int(v) for v in canvas], skip,
                               drop_layers=set()).convert('RGBA')

    # ---- 门禁 1：Idle 画布原点与比例，靠复现现有页来证明 ----
    idle_lo, idle_hi = clips['Idle']
    idle_bad = []
    for f in range(idle_lo, idle_hi + 1):
        page, loc = f // 4, f % 4
        p = ASSETS / ('Idle__part%03d.png' % page)
        im = Image.open(p)
        fw = im.size[0] // (4 if page < (idle_hi - idle_lo) // 4 else 1)
        sub = im.crop((loc * fw, 0, (loc + 1) * fw, im.size[1]))
        got = raster(f, IDLE_CANVAS)
        if sub.size != got.size or ImageChops.difference(sub, got).getbbox() is not None:
            idle_bad.append(f)
    print('Idle 复现：%d/%d 帧逐像素一致'
          % (idle_hi - idle_lo + 1 - len(idle_bad), idle_hi - idle_lo + 1), flush=True)
    if idle_bad:
        raise SystemExit('Idle 画布不对（帧 %s），拒绝继续' % idle_bad[:5])

    ix, iy, iw, ih = IDLE_CANVAS

    # ---- 量 Attack 的真实溢出量（大画布上求 alpha 并集，再换回源坐标） ----
    BIG = (ix - 40, iy - 40, iw + 80, ih + 80)
    ux0 = uy0 = 10 ** 9
    ux1 = uy1 = -1
    for f in range(ATTACK_CLIP[0], ATTACK_CLIP[1] + 1):
        bb = alpha_bbox(raster(f, BIG))
        if not bb:
            continue
        ux0 = min(ux0, BIG[0] + bb[0])
        uy0 = min(uy0, BIG[1] + bb[1])
        ux1 = max(ux1, BIG[0] + bb[2])
        uy1 = max(uy1, BIG[1] + bb[3])
    if ux1 < 0:
        raise SystemExit('Attack 全部帧为空')
    need_l = ix - ux0
    need_r = ux1 - (ix + iw)
    need_t = iy - uy0
    need_b = uy1 - (iy + ih)
    print('Attack alpha 并集 x[%d,%d] y[%d,%d]；相对 Idle 画布 左%d 右%d 上%d 下%d'
          % (ux0, ux1, uy0, uy1, need_l, need_r, need_t, need_b), flush=True)
    if max(need_t, need_b) > -MARGIN:
        raise SystemExit('垂直方向也顶到边了（上%d/下%d），本脚本的对称方案不适用，'
                         '请改用 v226 那套运行时补偿' % (need_t, need_b))

    # ---- 对称留白：页高不动，左右等宽 ----
    pad = max(need_l, need_r, 0) + MARGIN
    wide = (ix - pad, iy, iw + 2 * pad, ih)
    L = ix - wide[0]
    R = (wide[0] + wide[2]) - (ix + iw)
    assert L == R == pad and wide[1] == iy and wide[3] == ih
    if wide[2] * 4 > 2048 or wide[3] > 2048:
        raise SystemExit('页超 2048：%dx%d' % (wide[2] * 4, wide[3]))

    # ---- 门禁 2/3/4：逐帧对齐 + 不裁 + 对称 ----
    n = ATTACK_CLIP[1] - ATTACK_CLIP[0] + 1
    aligned = inside = 0
    for f in range(ATTACK_CLIP[0], ATTACK_CLIP[1] + 1):
        new = raster(f, wide)
        ref = raster(f, IDLE_CANVAS)
        if ImageChops.difference(ref, new.crop((L, 0, L + iw, ih))).getbbox() is None:
            aligned += 1
        bb = alpha_bbox(new)
        if bb and bb[0] >= MARGIN and bb[1] >= MARGIN \
                and bb[2] <= wide[2] - MARGIN and bb[3] <= wide[3] - MARGIN:
            inside += 1
    gates = [
        ('Idle 画布复现 21/21 逐像素一致', not idle_bad),
        ('Attack 旧区裁回后逐像素一致（零偏移）', aligned == n),
        ('每帧离四边 >= %dpx（没有被裁）' % MARGIN, inside == n),
        ('左右留白对称 L == R == %d（运行时零补偿）' % pad, L == R),
        ('单帧宽x4 <= 2048', wide[2] * 4 <= 2048),
    ]
    for label, ok in gates:
        print('%-46s %s' % (label, 'PASS' if ok else 'FAIL'), flush=True)
    if not all(ok for _, ok in gates):
        raise SystemExit('门禁未过，拒绝写盘')

    # ---- 落盘 ----
    stage = out / 'plants_anim' / CHAR
    stage.mkdir(parents=True, exist_ok=True)
    made = []
    for first in range(0, n, 4):
        fs = [raster(ATTACK_CLIP[0] + first + i, wide)
              for i in range(min(4, n - first))]
        p = stage / ('Attack__part%03d.png' % (first // 4))
        ax.make_strip(fs).save(p)
        made.append(p.name)
    print('Attack %d 帧 -> %d 页（单帧 %dx%d）' % (n, len(made), wide[2], wide[3]), flush=True)

    # ---- 门禁 2b：回读落盘的分页 PNG（拼条顺序 / 页内帧号 / 像素）
    # 上面那条对齐门禁是拿内存里的栅格比内存里的栅格，构造上必然相等；
    # 这条才是真的防「帧号排错、跨页错位、make_strip 拼歪」。
    readback_bad = []
    for f in range(ATTACK_CLIP[0], ATTACK_CLIP[1] + 1):
        page, loc = (f - ATTACK_CLIP[0]) // 4, (f - ATTACK_CLIP[0]) % 4
        im = Image.open(stage / ('Attack__part%03d.png' % page)).convert('RGBA')
        # 末页可能只有 1 帧（21 = 5x4 + 1），页宽 / 帧数才是单帧宽
        cnt = min(4, n - page * 4)
        fw = im.size[0] // cnt
        sub = im.crop((loc * fw, 0, (loc + 1) * fw, im.size[1]))
        ref = raster(f, wide)
        if sub.size != ref.size or ImageChops.difference(sub, ref).getbbox() is not None:
            readback_bad.append(f)
    print('%-46s %s' % ('回读分页 PNG 逐帧一致（帧号/拼条正确）',
                        'PASS' if not readback_bad else 'FAIL %s' % readback_bad[:4]),
          flush=True)
    if readback_bad:
        raise SystemExit('落盘分页与源帧不一致，拒绝继续')

    # 验收图：上排 Idle 第 0 帧 vs 新 Attack 全帧（都按屏幕尺寸摆，便于肉眼比对）
    sheet = Image.new('RGBA', (wide[2] * 6, (wide[3] + 12) * 2), (24, 24, 32, 255))
    for i, f in enumerate([0] + list(range(ATTACK_CLIP[0], ATTACK_CLIP[1] + 1))[:5]):
        im = raster(f, wide)
        sheet.alpha_composite(im, (i * wide[2], 12))
    for i, f in enumerate(range(ATTACK_CLIP[0] + 6, ATTACK_CLIP[1] + 1)[:6]):
        sheet.alpha_composite(raster(f, wide), (i * wide[2], (wide[3] + 12) + 12))
    d = ImageDraw.Draw(sheet)
    d.text((2, 0), 'top: Idle f0 + Attack f21..25   bottom: Attack f27..41', fill=(200, 200, 210))
    sheet.save(out / 'wizard_attack_sheet.png')

    info = {
        'character': CHAR,
        'idle_canvas': list(IDLE_CANVAS),
        'page_canvas': list(wide),
        'page_w': wide[2], 'page_h': wide[3],
        'pad_l': L, 'pad_r': R, 'pad_t': 0, 'pad_b': 0,
        'attack_alpha_union': [ux0, uy0, ux1, uy1],
        'overflow': {'left': need_l, 'right': need_r, 'top': need_t, 'bottom': need_b},
        'runtime_compensation': 'none (symmetric padding, page height == Idle canvas height)',
        'old_page': [128, 100],
        'old_page_scale': round(128 / 160.0, 4),
        'frames': n, 'pages': made,
        'source_pck': str(args.pck),
    }
    (out / 'wide_canvas.json').write_text(
        json.dumps(info, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('页画布 %dx%d，左右各 %dpx 透明留白，页高保持 %d' % (wide[2], wide[3], pad, ih),
          flush=True)

    if not args.write:
        print('试跑完成（未 --write）：%s' % stage, flush=True)
        return
    backup = out / 'backup' / CHAR
    backup.mkdir(parents=True, exist_ok=True)
    for p in sorted(stage.glob('Attack__part*.png')):
        dst = ASSETS / p.name
        if dst.is_file() and not (backup / p.name).exists():
            shutil.copy2(dst, backup / p.name)
        shutil.copy2(p, dst)
    # 帧数没变（21 帧 = 6 页），但要防旧页残留
    for p in sorted(ASSETS.glob('Attack__part*.png')):
        if p.name not in made:
            p.unlink()
            print('删除多余页 %s' % p.name, flush=True)
    print('已写入 %d 页 -> %s（备份 %s）' % (len(made), ASSETS, backup), flush=True)


if __name__ == '__main__':
    main()
