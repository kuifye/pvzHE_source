# -*- coding: utf-8 -*-
"""生成「冰冻冰壳贴合僵尸脚部」的尺寸表（v100）。

动机
----
v95 的冰壳是固定 52 世界单位高 → 宽 ≈ 94，普通僵尸的脚/腿只占 40 左右，
冰壳宽出去一倍多；小鬼更夸张（用户 2026-11-06「几乎有僵尸的两点三倍宽」）。
按统一「身高×系数」也不行：脚部宽 / 身高 在普通 0.43、小鬼 0.25、巨人 0.55，
差一倍多 —— 因为体型不是等比缩放（巨人的脚特别大、小鬼头大脚小）。

做法
----
对每个僵尸（zombie_sprites_data.h 的 ZSPR 行）读它的 Walk/Idle 精灵条中帧，
在**脚线以上 0..22% 站高**这一带量不透明像素的横向范围，得到：
  · ZTRAP_W[i]  = 脚部宽 / ref_h   （× 渲染高 = 冰壳世界宽）
  · ZTRAP_DX[i] = (脚部中心 - ref_cx) / ref_h（× 渲染高 = 冰壳中心相对 cx 的偏移）
只量脚部而不是整帧：僵尸举着武器/伸着手时整帧 bbox 会宽出一大截（巨人 0.84×身高），
冰壳却只该围住脚。

输出：native/src/anatomy... 见 OUT 常量（native/src/animation/zombie_trap_sizes.h）
"""
import os
import re
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_H = os.path.join(ROOT, 'native/src/animation/zombie_sprites_data.h')
ASSETS = os.path.join(ROOT, 'native/assets/game')
OUT = os.path.join(ROOT, 'native/src/animation/zombie_trap_sizes.h')

BAND = 0.22          # 脚线以上，占站立高的比例
BAND_FALLBACK = 0.35  # 该带内没像素时放宽
MARGIN = 1.05        # 只比脚略宽一点：冰柱贴住脚掌，不向外扩

txt = open(DATA_H, encoding='utf-8', errors='replace').read()

# ZSCLIP：路径 -> 帧数
CLIPS = dict((m.group(1), int(m.group(2)))
             for m in re.finditer(r'\{\s*"(zombies/[^"]+\.png)",\s*(\d+),', txt))

# ZSPR：按行顺序 = type 索引
ROWS = re.findall(
    r'\{\s*"([^"]*)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),',
    txt)
print('ZSPR rows:', len(ROWS))


def pick_strip(folder):
    d = os.path.join(ASSETS, 'zombies', folder)
    if not os.path.isdir(d):
        return None
    names = sorted(os.listdir(d))
    for pat in (r'_Walk1\.png$', r'_Walk\.png$', r'_Idle1\.png$', r'_Idle\.png$'):
        for n in names:
            if re.search(pat, n) and '__armor' not in n and '__noarm' not in n:
                return 'zombies/%s/%s' % (folder, n)
    return None


ws, dxs, missing = [], [], []
for idx, (folder, cw, ch, world_h, ref_h, foot_y, ref_cx) in enumerate(ROWS):
    world_h, ref_h = float(world_h), float(ref_h)
    foot_y, ref_cx = float(foot_y), float(ref_cx)
    if not folder or ref_h <= 0.0 or world_h <= 0.0:
        ws.append(-1.0); dxs.append(0.0); missing.append((idx, folder, 'no folder'))
        continue
    path = pick_strip(folder)
    if not path:
        ws.append(-1.0); dxs.append(0.0); missing.append((idx, folder, 'no strip'))
        continue
    n = CLIPS.get(path, 0)
    if n <= 0:
        ws.append(-1.0); dxs.append(0.0); missing.append((idx, folder, 'no frames'))
        continue
    im = Image.open(os.path.join(ASSETS, path)).convert('RGBA')
    fw = im.width // n
    fr = im.crop(((n // 2) * fw, 0, (n // 2 + 1) * fw, im.height))

    def measure(band):
        y0 = max(0, int(round(foot_y - ref_h * band)))
        y1 = min(fr.height, int(round(foot_y)))
        if y1 <= y0:
            return None
        bb = fr.crop((0, y0, fw, y1)).getbbox()
        if not bb:
            return None
        return bb[2] - bb[0], (bb[0] + bb[2]) * 0.5

    got = measure(BAND) or measure(BAND_FALLBACK)
    if not got:
        ws.append(-1.0); dxs.append(0.0); missing.append((idx, folder, 'empty band'))
        continue
    w_art, cx_art = got
    ws.append(round(w_art * MARGIN / ref_h, 5))
    dxs.append(round((cx_art - ref_cx) / ref_h, 5))

ok = sum(1 for w in ws if w > 0)
print('ok:', ok, 'missing:', len(missing))
if missing[:10]:
    print('missing sample:', missing[:10])

lines = []
lines.append('/* zombie_trap_sizes.h —— 冰冻冰壳（Icetrap）的贴合尺寸表（v100，自动生成）')
lines.append(' *')
lines.append(' * 由 tools/gen_zombie_trap_sizes.py 生成，请勿手改。')
lines.append(' *   ZTRAP_W[i]  = 脚部不透明宽 / ref_h  （× 僵尸渲染高 = 冰壳世界宽）')
lines.append(' *   ZTRAP_DX[i] = 脚部中心相对 ref_cx 的偏移 / ref_h（× 渲染高 = 冰壳中心偏移）')
lines.append(' *  -1 表示该 type 没有可用精灵条（folder 为空 / 缺 Walk 条），')
lines.append(' *  运行时退回「渲染高 × 0.56」的兜底。')
lines.append(' */')
lines.append('')
lines.append('static const float ZTRAP_W[ZS_COUNT] = {')
for i in range(0, len(ws), 10):
    lines.append('    ' + ', '.join('%.5ff' % v for v in ws[i:i + 10]) + ',')
lines.append('};')
lines.append('')
lines.append('static const float ZTRAP_DX[ZS_COUNT] = {')
for i in range(0, len(dxs), 10):
    lines.append('    ' + ', '.join('%.5ff' % v for v in dxs[i:i + 10]) + ',')
lines.append('};')
lines.append('')

open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))
print('wrote', OUT, len(ws), 'entries')
