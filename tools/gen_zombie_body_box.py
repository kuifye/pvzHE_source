# -*- coding: utf-8 -*-
"""生成「僵尸模型的实际水平包围盒」表（v194）。

动机
----
两处都缺同一份数据，各自硬编码出了错：

1. 碾压判定（battle_zombies.c::zombie_update_crush）原来只看 `zombie_col(z->x)`，
   即**锚点**所在格。车类的锚点在精灵中下部，雪橇车 / 床车 / 冰车的前端
   探出去将近一整格，于是「车头已经压过植物、植物还活着」，玩家看到的
   就是「碾压位置太靠后」（维护者 2026-11-12）。

2. 脚底阴影（battle_render.c::draw_zombie_shadows）只按**身高**缩放椭圆，
   车类又扁又长，椭圆还是按身高的比例，于是「影子特别短」。椭圆要按模型的
   水平宽度拉伸才像车底。

做法
----
对每个僵尸（zombie_sprites_data.h 的 ZSPR 行）取 Walk/Idle 条的中帧，
量**整帧不透明像素**的横向包围盒，再按 ref_h 归一：

  ZBODY_W[i]  = 包围盒宽 / ref_h          （× 渲染高 = 模型世界宽）
  ZBODY_DX[i] = (包围盒中心 - ref_cx) / ref_h（× 渲染高 = 中心相对 cx 的偏移）

于是「前端探出多少」= (W/2 - DX) × 渲染高，「后端」= (W/2 + DX) × 渲染高。

只量中帧而不是整条并集：整条并集会把举手、抬腿这些极端姿势的宽度算进去，
车类的前端反而会被「乘员探身」那一帧撑大。中帧就是最普通的站姿。

输出：native/src/animation/zombie_body_box.h
"""
import os
import re

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_H = os.path.join(ROOT, 'native/src/animation/zombie_sprites_data.h')
ASSETS = os.path.join(ROOT, 'native/assets/game')
OUT = os.path.join(ROOT, 'native/src/animation/zombie_body_box.h')

txt = open(DATA_H, encoding='utf-8', errors='replace').read()

CLIPS = dict((m.group(1), int(m.group(2)))
             for m in re.finditer(r'\{\s*"(zombies/[^"]+\.png)",\s*(\d+),', txt))

ROWS = re.findall(
    r'\{\s*"([^"]*)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),',
    txt)
print('ZSPR rows:', len(ROWS))


def pick_strip(folder):
    d = os.path.join(ASSETS, 'zombies', folder)
    if not os.path.isdir(d):
        return None
    names = sorted(os.listdir(d))
    # 车类没有 Walk：雪橇车 / 冰车 / 雪人雪橇是 Drive，床车只有 Idle。
    # 这一批正是本脚本的主要目标，必须覆盖到。
    for pat in (r'_Walk1\.png$', r'_Walk\.png$', r'_Idle1\.png$', r'_Idle\.png$',
                r'_Drive\.png$'):
        for n in names:
            if re.search(pat, n) and '__armor' not in n and '__noarm' not in n:
                return 'zombies/%s/%s' % (folder, n)
    return None


ws, dxs, missing = [], [], []
for idx, (folder, cw, ch, world_h, ref_h, foot_y, ref_cx) in enumerate(ROWS):
    world_h, ref_h = float(world_h), float(ref_h)
    ref_cx = float(ref_cx)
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
    k = n // 2
    fr = im.crop((k * fw, 0, (k + 1) * fw, im.height))
    bb = fr.getbbox()
    if not bb:
        ws.append(-1.0); dxs.append(0.0); missing.append((idx, folder, 'empty frame'))
        continue
    w_art = bb[2] - bb[0]
    cx_art = (bb[0] + bb[2]) * 0.5
    ws.append(round(w_art / ref_h, 5))
    dxs.append(round((cx_art - ref_cx) / ref_h, 5))

ok = sum(1 for w in ws if w > 0)
print('ok:', ok, 'missing:', len(missing))
if missing[:10]:
    print('missing sample:', missing[:10])

lines = []
lines.append('/* zombie_body_box.h —— 僵尸模型的水平包围盒（v194，自动生成）')
lines.append(' *')
lines.append(' * 由 tools/gen_zombie_body_box.py 生成，请勿手改。')
lines.append(' *   ZBODY_W[i]  = 站立中帧不透明宽 / ref_h        （× 渲染高 = 世界宽）')
lines.append(' *   ZBODY_DX[i] = 包围盒中心相对 ref_cx 的偏移 / ref_h')
lines.append(' *  -1 = 该 type 没有可用精灵条（folder 为空 / 缺 Walk 条），')
lines.append(' *  调用方按「宽度 = 渲染高 × 0.7、偏移 0」兜底。')
lines.append(' *')
lines.append(' * 用途：车类碾压的「车头碰到就算」与车底阴影的横向拉伸。')
lines.append(' * 前端探出量 = (W/2 - DX) × 渲染高；后端 = (W/2 + DX) × 渲染高。')
lines.append(' */')
lines.append('')
lines.append('static const float ZBODY_W[ZS_COUNT] = {')
for i in range(0, len(ws), 10):
    lines.append('    ' + ', '.join('%.5ff' % v for v in ws[i:i + 10]) + ',')
lines.append('};')
lines.append('')
lines.append('static const float ZBODY_DX[ZS_COUNT] = {')
for i in range(0, len(dxs), 10):
    lines.append('    ' + ', '.join('%.5ff' % v for v in dxs[i:i + 10]) + ',')
lines.append('};')
lines.append('')

open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))
print('wrote', OUT, len(ws), 'entries')
