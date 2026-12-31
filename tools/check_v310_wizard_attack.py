#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v310 巫师南瓜 Attack 接线核对。

背景（为什么这株一直播不出攻击动画，两层原因叠在一起）
--------------------------------------------------------
1. `plant_action_catalog.h` 没有本株的 FIRE 条目 →
   `plant_visual_prepare()` 查不到 profile 直接 return，
   `comp_wizard_update()` 里那句 prepare 从来没生效过；
2. 就算补上条目，页几何也不对：旧 Attack 页 128x100 是早期
   `work/gen-allplants-attack` 批次按 **0.8 倍**压出来的（自然画布 160x125），
   而 Idle 页是 134x124。绘制侧 `scale = height / tex_height` 只认页高，
   于是整株被拉到 1.24 倍 + 丢 20% 分辨率。

本版做法：按 1:1 重烘成 156x124（与 Idle 同高，左右各 11px 对称透明留白），
**运行时零补偿** —— `plant_sprite.c` 一个字没改（只有一处预取）。

核对项
------
A. 动作表条目存在且参数正确（21 帧 / event 0 / 12fps）
B. 触发点仍传 0.0f，且过时的「没有 FIRE 条目」注释已删
C. 贴图几何：6 页 624x124 + 末页 156x124、页高与 Idle 相同、四边不贴边、
   左侧留白确实是空的、右侧留白里确实有内容（证明手臂/魔法阵没被裁）
D. Idle / Damage 页没被动过
E. 预取只排首页；绘制侧没有为本株新增几何补偿（v226 那套常量也没动）

用法：PVZ_ROOT=N:/project/pvzHE_psv python tools/check_v310_wizard_attack.py
"""
import io
import math
import os
import re
import sys

ROOT = os.environ.get('PVZ_ROOT') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OK = 0
BAD = 0


def chk(cond, msg):
    global OK, BAD
    if cond:
        OK += 1
        print('  ok   %s' % msg)
    else:
        BAD += 1
        print('  FAIL %s' % msg)


def read(rel):
    with io.open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    s = re.sub(r'//[^\n]*', '', s)
    return s


BP = read('native/src/battle/battle_plants.c')
BPC = strip_comments(BP)
PS = read('native/src/animation/plant_sprite.c')
CAT = read('native/src/animation/plant_action_catalog.h')

try:
    from PIL import Image
except Exception:      # noqa: BLE001
    Image = None

DIR = os.path.join(ROOT, 'native/assets/game/plants_anim/PumpkinWizard')

print('A. 动作表条目')
ROW = r'\{\s*"PlantPumpkinWizard"\s*,\s*"plants_anim/PumpkinWizard/Attack\.png"\s*,\s*'
m = re.search(ROW + r'PLANT_VISUAL_FIRE\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*([\d.]+)f', CAT)
chk(m is not None, '有 PlantPumpkinWizard 的 Attack/FIRE 条目')
if m:
    chk(int(m.group(1)) == 21, 'frames = 21（源 res Attack=[21,41]）')
    chk(int(m.group(2)) == 0,
        'event = 0（不是源事件的相对 index 11：prepare(0.0f) 会从 event/fps 起播，'
        '记 11 等于吞掉 0.917s 起手）')
    chk(abs(float(m.group(3)) - 12.0) < 1e-3, 'fps = 12（res frameRate）')
chk('v310 巫师南瓜' in CAT, '条目上方注释带 v310 标记（改参数时能追到来源）')

print('B. 触发点')
_wiz = BPC.find('WIZARD_CAST_SEC')
_wizf = BPC.find('if (fired)', _wiz) if _wiz > 0 else -1
chk(_wizf > 0, 'comp_wizard_update() 还在')
chk(_wizf > 0 and re.search(r'plant_visual_prepare\(&p->visual_action,\s*d->saveName,\s*PLANT_VISUAL_FIRE,\s*0\.0f\);',
                            BPC[_wizf:_wizf + 1200]) is not None,
    'fired 之后 prepare(..., PLANT_VISUAL_FIRE, 0.0f)')
chk('没有 FIRE 条目' not in BP, 'v309 那句「本株没有 FIRE 条目」的过时注释已删')

print('C. 贴图几何（1:1，与 Idle 同高，左右对称）')
parts = sorted(f for f in os.listdir(DIR) if f.startswith('Attack__part')) if os.path.isdir(DIR) else []
chk(len(parts) == 6, '6 页（21 帧 = 5x4 + 1），实际 %d' % len(parts))
IDLE_W, IDLE_H, FRAME_W = 134, 124, 156
if parts and Image is not None:
    sizes = [Image.open(os.path.join(DIR, p)).size for p in parts]
    chk(all(h == IDLE_H for _w, h in sizes), '页高全部 = 124（与 Idle 页同高 → scale 不用换基准）')
    chk(all(w == FRAME_W * 4 for w, _h in sizes[:5]), '前 5 页页宽 624（每页 4 帧）')
    chk(sizes[5][0] == FRAME_W, '末页 156（1 帧）')
    chk(FRAME_W - IDLE_W == 22 and (FRAME_W - IDLE_W) % 2 == 0,
        '页宽 - Idle 宽 = 22 = 左右各 11（对称，draw_cx = cx 与 facing_left 镜像都不用改）')

    # 逐帧：不贴边 + 左留白为空 + 右留白有内容
    edge_bad, left_dirty, right_hit = [], [], 0
    for i, p in enumerate(parts):
        im = Image.open(os.path.join(DIR, p)).convert('RGBA')
        cnt = 4 if i < 5 else 1
        fw = im.size[0] // cnt
        for k in range(cnt):
            sub = im.crop((k * fw, 0, (k + 1) * fw, im.size[1]))
            a = sub.split()[3].point(lambda v: 255 if v >= 8 else 0)
            bb = a.getbbox()
            fno = i * 4 + k
            if not bb:
                edge_bad.append((fno, 'empty'))
                continue
            if bb[0] < 2 or bb[1] < 2 or bb[2] > fw - 2 or bb[3] > im.size[1] - 2:
                edge_bad.append((fno, bb))
            if a.crop((0, 0, 11, im.size[1])).getbbox() is not None:
                left_dirty.append(fno)
            if a.crop((fw - 11, 0, fw, im.size[1])).getbbox() is not None:
                right_hit += 1
    chk(not edge_bad, '每帧 alpha 都离四边 >= 2px（没被裁）%s' % (edge_bad[:3] or ''))
    chk(not left_dirty, '左侧 11px 留白确实全透明（对称方案的前提）%s' % (left_dirty[:3] or ''))
    chk(right_hit > 0, '右侧留白里确实有像素（手臂/魔法阵补回来了，%d 帧）' % right_hit)

print('D. Idle / Damage 页未被动过')
for clip, want_w in (('Idle', (536, 134)), ('Damage1', (536, 134)), ('Damage2', (536, 134))):
    ps = sorted(f for f in os.listdir(DIR) if f.startswith(clip + '__part')) if os.path.isdir(DIR) else []
    chk(len(ps) == 6, '%s 仍 6 页' % clip)
    if ps and Image is not None:
        sz = {Image.open(os.path.join(DIR, p)).size for p in ps}
        chk(sz == {(want_w[0], 124), (want_w[1], 124)}, '%s 尺寸仍是 %s/124' % (clip, want_w))

print('E. 预取与「运行时零补偿」')
chk(re.search(r'if\s*\(!strcmp\(plant_name, "PlantPumpkinWizard"\)\)', PS) is not None,
    'plant_sprite.c 有本株的预取分支')
_pp = PS.find('if (!strcmp(plant_name, "PlantPumpkinWizard"))')
chk(_pp > 0 and re.search(r'png_sprite_page_request_ex\(wf->path, wf->frames, 0, gray\);',
                          PS[_pp:_pp + 800]) is not None,
    '只排首页（4 帧 624x124），后 5 页演出中按需加载')
chk(PS.count('PlantPumpkinWizard') == 1,
    'plant_sprite.c 里只有那一处本株引用（公共绘制路径没有任何为本株加的分支）')
chk('PumpkinWizard' not in read('native/src/animation/plant_wide_canvas.h'),
    'plant_wide_canvas.h 没被本株污染（三叶大嘴花那套仍独占）')
chk(re.search(r'#define CHOMPER_WIDE_W\s+221', read('native/src/animation/plant_wide_canvas.h')) is not None
    and re.search(r'#define CHOMPER_WIDE_H\s+167', read('native/src/animation/plant_wide_canvas.h')) is not None,
    'v226 三叶大嘴花常量未变（221x167）')

print()
print('v310 静态核对：%d 项通过，%d 项失败' % (OK, BAD))
sys.exit(1 if BAD else 0)
