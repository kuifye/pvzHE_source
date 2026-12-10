#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""补烘「状态动画页」：护盾前后层 / 大炮空膛上膛 / 土豆雷出土三态。

背景
----
烘焙线（`bake_plant_batch.py` / `bake_plant_multinode.py` / `bake_pumpkin_layers.py`）
历史上只导出每株的 `Idle`（和少数 `Fire`），把原版 anime 里另外几段状态剪辑
整段丢掉了：

  · 护盾壳：`bake_pumpkin_layers.py` 的 NAMES 只列了 6 株，而 pck 里 12 株
    SURROUND 壳的 .scn 全都有名为 `Back` 的第二个 sprite 节点 —— 另外 6 株
    被当普通单株合成成一页，前后层无从区分。
  · 手动炮：原版 clips = Rest[0-18] 空膛 / Charge[19-33] 上膛 /
    Idle[34-52] 装填完成 / Fire[53-94] 开火，只导出了 Idle + Fire。
  · 土豆雷：原版 clips = Ready[0] 土里 / Rise[1-19] 出土 / Idle[20-30] 成熟，
    只导出了 Idle，运行时用 0.72 缩放近似「还没长出来」。

核心不变量（本工具的全部价值）
------------------------------
**所有新页与现有 `Idle__part000.png` 共用完全相同的画布与像素尺寸**。
切换状态时 `plant_sprite.c` 用 `height / tex_height` 归一化；只要页高一致，
缩放、底边锚点、根茎修正、world_size / anchor 两张表全都不用动。

画布参数按下面的优先级取，并用「重烘 Idle 首帧 vs 正式页逐像素比对」做门禁：
  1. `assets-src/plant_canvas_source.json` 的 fire[].canvas（7 门炮的权威记录）
  2. `assets-src/plants_anim_extras/<Char>/source.json` 的 source_bounds
  3. 按 `slice_bbox` 现算所选 clips × masks 的并集 bbox
尺寸统一强制定为 `Idle__part000.png` 的 (width/4, height)，不猜缩放系数。

输出
----
隔离目录 `<out>/plants_anim/<Char>/<Clip>__partNNN.png`，外加：
  · `<out>/state_catalog.json` —— 逐株画布 / 帧数 / fps / 验证结果
    （**故意不叫 catalog.json**：gen_plant_world_size.py / render_plant_anchors.py
     会扫 work/**/catalog.json 当烘焙批次源画布，同名会污染别的植物尺寸表）
  · `<out>/plant_state_catalog.h` —— C 侧状态剪辑表（试跑件）
  · `<out>/state_report.json` —— 人读摘要

默认**不碰正式资源**。确认无误后用 `--install` 才写入
`native/assets/game/plants_anim/` 与 `native/src/animation/plant_state_catalog.h`，
覆盖前把旧页备份到 `<out>/backup/`。

用法（Python 3.12 + Pillow，PCK 走 pvztool.paths.default_pck()）
---------------------------------------------------------------
  python tools/bake_plant_state_clips.py --out work/plant-state-v1
  python tools/bake_plant_state_clips.py --out work/plant-state-v1 --install
  python tools/bake_plant_state_clips.py --out work/plant-state-v1 --group mine
"""
import argparse
import json
import math
import re
import shutil
import sys
from pathlib import Path

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / 'tools') not in sys.path:
    sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as a          # noqa: E402
from pvztool.animation import plant_char_alias            # noqa: E402
from pvztool.animation.rebake_plant_giants import scene_nodes  # noqa: E402
from pvztool.paths import default_pck                     # noqa: E402

ASSETS = ROOT / 'native/assets/game/plants_anim'
C_HEADER = ROOT / 'native/src/animation/plant_state_catalog.h'

# ---- 三组角色 -------------------------------------------------------------
# 已有 Idle/IdleBack 的 6 株不动；这里只补缺失的 6 株。判据是 pck 场景里的
# `Back` sprite 节点 + td_plant.h 的 SURROUND 槽（gridMask 0x80），不是名字像不像南瓜。
SHELL_NEW = ('MagnetPumpkin', 'PumpkinBig', 'PumpkinNut',
             'PumpkinPea', 'PumpkinPult', 'PumpkinRobot')
# 这三株的动作页也要分前后层，否则一开火就退回 Idle 分体页、动作凭空消失。
SHELL_ACTIONS = {'MagnetPumpkin': ('Shooting',),
                 'PumpkinPea': ('Fire',),
                 'PumpkinPult': ('Fire',)}
# 算法回归门禁：这两株已有正式前后层页，用它证明本工具的分层口径没漂移。
SHELL_REGRESSION = ('Pumpkin', 'PumpkinFort')

CANNON = ('CobCannon', 'DoomCobCannon', 'PeaCannon', 'PotatoCobCannon',
          'IceCobCannon', 'GarCobCannon', 'PumpkinCannon')
CANNON_CLIPS = ('Rest', 'Charge')

# 三叶大嘴花（v193c）：大嘴花 + 三叶草（真空吸尘器）。
# pck 里 clips = Idle[25] / BiteStart[14] / BiteLoop[6] / BiteEnd[11]（attack@rel2）
#               / Chew[16] / Swallow[28]（blow@rel15）/ Bite[25]
#
# 原作状态机（ChomperComponent.cs + ChomperBlowDefinition.res）：
#   Idle -> Attack：BiteStart ->（suckUse=True，BiteLoop 循环把目标往嘴里拽）
#         -> BiteEnd，第 2 帧 `attack` 事件吞下 -> Chew（循环，30 秒）
#         -> Swallow，第 15 帧 `blow` 事件：
#              bloverComponent.ExecuteLine(gridPos.Y)
#              参数取自 ChomperBlowBloverComponentDefinition（**不是**组件默认值）：
#              blowTime=1.0 / blowLength=1.0 / blowAirCharacterLength=3.0 / airOut=true
#         -> Idle
# 此前移植版把 `Swallow` 整段当 Attack：一上来就播「吞咽」，没有咬合动作，
# 而且吹风发生在咬到的那一刻、0.5 格（用户 2026-11-11 报「动画不对」）。
#
# 现在烘 5 条 clip，并把 BiteStart+BiteLoop+BiteEnd 拼成一条 31 帧的
# `BiteChain` 当 Attack（引擎只有「单动作 + 单事件」，合并后 attack 落在第 22 帧）。
CHOMPER = ('ChomperBlow',)
CHOMPER_CLIPS = ('BiteStart', 'BiteLoop', 'BiteEnd', 'Chew', 'Swallow')
# 合并成 Attack 的三段，顺序即播放顺序；合并帧数 = 14+6+11 = 31，事件在第 22 帧。
CHOMPER_CHAIN = ('BiteStart', 'BiteLoop', 'BiteEnd')
CHOMPER_CHAIN_NAME = 'BiteChain'

# 土豆雷族由 clips 自动发现：同时有 Ready 与 Rise 的植物。
# 运行时只有 pb_is_potato_mine() 命中的株才会真正切状态，多烘的页不会被读到。
MINE_CLIPS = ('Ready', 'Rise')

# ---- v256 胆小菇（ScaredComponent）----------------------------------------
# 维护者 2026-11-13：「把胆小菇和阳光胆小菇的胆小动画接上」。
#
# pck 里两株的 clips（ScaredyShroom：Idle[16] / Fire[15] / Scared[13] /
# ScaredIdle[11] / Grow[10] / Sleep[16]）与 ScaredComponent 的状态机一一对应：
#   scared.down       -> SetAnimation("Scared")      loop=false  0.2s 淡入
#   scared.scared_idle-> SetAnimation("ScaredIdle")  loop=true
#   scared.grow       -> SetAnimation("Grow")        loop=false  0.2s 淡入
# 触发条件是 ScaredyShroomDefinition.res 里的 scareShape（RectangleShape2D
# 134x144，没有 LocalTransform 偏移、也没有 scaleScareShapeToMapGrid），
# 也就是以植株为心、约 ±0.84 格宽的矩形；命中期间
# controlledRuntimeInstanceIds 会把 character.fire（阳光胆小菇还带
# character.grow_up）整体 setAlive(false)。
#
# 三条剪辑都烘成与 Idle 同画布的页：
#   Scared / Grow  -> 一次性动作（PLANT_VISUAL_SCARED / _SCARED_RISE）
#   ScaredIdle     -> 状态页（PLANT_STATE_SCAREDY_HIDE，loop=1）
SCAREDY = ('ScaredyShroom', 'ScaredySunShroom')
SCAREDY_CLIPS = ('Scared', 'ScaredIdle', 'Grow')

# C 侧 state 枚举，见 native/src/animation/plant_sprite.h
STATE_CANNON_REST, STATE_CANNON_CHARGE = 1, 2
STATE_MINE_READY, STATE_MINE_RISE = 3, 4
STATE_CHOMPER_CHEW = 5
STATE_SCAREDY_HIDE = 7


def hidden_layers(props, node):
    """复刻 bake_plant_batch.py：场景节点里被关掉的 layer id 集合。"""
    ld = props['layerDictionary']
    ld = ld.get('__dict__', ld) if isinstance(ld, dict) else ld
    layers = {str(k).strip('"'): int(v) for k, v in ld.items()}
    result = {layers[k.split('/', 2)[-1]] for k, v in node.items()
              if k.startswith('Animation/LayerVisible/') and not v
              and k.split('/', 2)[-1] in layers}
    result.update(i for i, visible in enumerate(node.get('layerVisible', []))
                  if not visible)
    return result


def load_canvas_hints():
    """从入库的画布副本收集候选源画布。"""
    hints = {}
    p = ROOT / 'assets-src/plant_canvas_source.json'
    if p.is_file():
        for kind, rows in json.loads(p.read_text(encoding='utf-8')).items():
            if not isinstance(rows, list):
                continue
            for e in rows:
                ch = e.get('name') or e.get('character')
                sb = e.get('canvas') or e.get('source_bounds')
                if ch and sb and len(sb) == 4 and sb[2] > 0 and sb[3] > 0:
                    hints.setdefault(ch, []).append((tuple(map(float, sb)),
                                                     'canvas_source.' + kind))
    for p in (ROOT / 'assets-src/plants_anim_extras').glob('*/source.json'):
        try:
            e = json.loads(p.read_text(encoding='utf-8'))
        except Exception:
            continue
        sb = e.get('source_bounds') or e.get('canvas')
        ch = e.get('character') or p.parent.name
        if ch and sb and len(sb) == 4 and sb[2] > 0 and sb[3] > 0:
            hints.setdefault(ch, []).append((tuple(map(float, sb)),
                                             'extras/' + p.parent.name))
    return hints


def union_bbox(props, rects, pages, skip, clip_ranges, masks):
    """按 bake_plant_batch.py 的口径算所选 clips × masks 的并集源画布。"""
    boxes = [a.slice_bbox(props, f, rects, pages, skip, drop_layers=m)
             for lo, hi in clip_ranges for f in range(lo, hi + 1) for m in masks]
    boxes = [b for b in boxes if b[0] < 1e17]
    if not boxes:
        raise ValueError('empty animation (all clips/masks produced no pixels)')
    ox = math.floor(min(b[0] for b in boxes)) - 1
    oy = math.floor(min(b[1] for b in boxes)) - 1
    w = math.ceil(max(b[2] for b in boxes)) - ox + 1
    h = math.ceil(max(b[3] for b in boxes)) - oy + 1
    if w > 1024 or h > 1024:
        raise ValueError('oversized source cell %dx%d' % (w, h))
    return (ox, oy, w, h), 'computed-union'


def render_first(props, atlas, rects, pages, skip, canvas, mask,
                 frame, cell):
    """烘一页（最多 4 帧），强制定为 cell 尺寸。"""
    ox, oy, w, h = (int(v) for v in canvas)
    frames = []
    for f in range(frame, frame + 4):
        im = a.raster_frame(props, atlas, f, rects, pages,
                            ox, oy, w, h, skip, drop_layers=mask)
        if im.size != cell:
            im = im.resize(cell, Image.Resampling.LANCZOS)
        frames.append(im.convert('RGBA'))
    return a.make_strip(frames).convert('RGBA')


def identical(x, y):
    if x.size != y.size:
        return False
    return ImageChops.difference(x, y).getbbox() is None


def bake_group(pck, atlas, manifest, scenes, hints, group, out):
    """返回 (rows, records, errors)。rows 用于生成 C 表。"""
    if group == 'shell':
        chars = list(SHELL_NEW)
        extra_clips = SHELL_ACTIONS
        split = True
        new_clips = ('Idle',)
    elif group == 'cannon':
        chars = list(CANNON)
        extra_clips = {}
        split = False
        new_clips = CANNON_CLIPS
    elif group == 'chomper':
        chars = list(CHOMPER)
        extra_clips = {}
        split = False
        new_clips = CHOMPER_CLIPS
    elif group == 'scaredy':
        chars = list(SCAREDY)
        extra_clips = {}
        split = False
        new_clips = SCAREDY_CLIPS
    else:
        chars = None                      # 自动发现
        extra_clips = {}
        split = False
        new_clips = MINE_CLIPS

    rows, records, errors = [], [], []
    # 土豆雷：扫 td_plant.h 的全部植物，找 clips 里同时有 Ready / Rise 的。
    if chars is None:
        chars = []
        td = (ROOT / 'native/src/orig/td_plant.h').read_text(encoding='utf-8')
        import re
        for plant in re.findall(r'\{\s*"(Plant[A-Za-z0-9_]+)"\s*,', td):
            ch = plant[5:]
            if not (ASSETS / ch).is_dir():
                continue
            try:
                props = a.parse_res(pck.read(a.find_char_res(
                    pck, plant_char_alias.resolve(ch))))
                cl = a.get_clips(props)
            except Exception:
                continue
            if all(k in cl for k in MINE_CLIPS):
                chars.append(plant)
        # 转成 char 名供下面统一处理
        chars = [c[5:] for c in dict.fromkeys(chars)]

    for ch in chars:
        plant = 'Plant' + ch if not ch.startswith('Plant') else ch
        ch = plant[5:]
        try:
            props = a.parse_res(pck.read(a.find_char_res(
                pck, plant_char_alias.resolve(ch))))
            clips = a.get_clips(props)
            scn = scenes.get(ch)
            if not scn:
                raise ValueError('no plant .scn')
            nodes = scene_nodes(pck.read(scn[0]))
            sprites = [(n, d) for n, d in nodes if 'flashAnimeData' in d]
            if not sprites:
                raise ValueError('no sprite nodes')
            root = next((d for n, d in sprites if n == ch), sprites[0][1])
            back = next((d for n, d in sprites if n == 'Back'), None)
            if split:
                if back is None:
                    raise ValueError('no Back sprite node')
                masks = (hidden_layers(props, back), hidden_layers(props, root))
            else:
                # chomper 组不丢层：正式 Idle 页（work/c36-idle-scale1）本来就是
                # 全图层烘出来的，.scn 里那些 LayerVisible=false 属于其它节点的默认态。
                # 而三叶大嘴花吞食时嘴前那块灰白「吸尘器」恰好落在被判隐藏的层里，
                # 盖上就只剩一只普通大嘴花（对照图见 work/chomper-state-v193c）。
                masks = ((set(),) if group == 'chomper'
                         else (hidden_layers(props, root),))

            _, _, _rects, _pages = manifest.resolve(props['animeFile'])
            skip = a.detect_fill_media(atlas, _rects, _pages)

            idle_path = ASSETS / ch / 'Idle__part000.png'
            if not idle_path.is_file():
                raise ValueError('no formal Idle page')
            im0 = Image.open(idle_path)
            cell = (im0.width // 4, im0.height)

            want = list(new_clips) + [c for c in extra_clips.get(ch, ()) if c != 'Idle']
            # 只烘原版确实存在的 clip；缺了的记进 report，不静默跳过。
            missing = [c for c in want if c not in clips]
            selected = [c for c in want if c in clips]

            # 画布候选：入库记录优先，其次现算并集。用 Idle 首帧逐像素比对挑选。
            # 非分体株**只新增状态页、不替换正式 Idle 页**，所以画布必须严格
            # 等于正式 Idle 页的画布 —— 不能把状态 clip 的 bbox 并进来，否则
            # 切状态时整株会平移/缩放。分体壳连 Idle 一起换成前后层，可以
            # 用所有 clip 的并集，只要 front/back 两页同画布即可。
            ranges = ([clips[c] for c in selected] + [clips['Idle']]) if split \
                else [clips['Idle']]
            candidates = list(hints.get(ch, []))
            computed, src = union_bbox(props, _rects, _pages, skip, ranges, masks)
            candidates.append((computed, src))

            ref = Image.open(idle_path).convert('RGBA')
            chosen, verify = None, 'n/a'
            for canvas, label in candidates:
                try:
                    trial = render_first(props, atlas, _rects, _pages, skip,
                                         canvas, masks[-1], clips['Idle'][0], cell)
                except Exception:
                    continue
                if identical(trial, ref):
                    chosen, verify = (canvas, label), 'idle-identical'
                    break
            if chosen is None:
                # 分层壳的正式 Idle 是「前后层合成页」，front-only 必然不同。
                # 这类只要求尺寸一致，画布取并集口径（与已分体 6 株同源）。
                if split:
                    chosen, verify = (computed, src), 'split-front-differs(size-ok)'
                else:
                    raise ValueError('no canvas reproduces formal Idle page')
            canvas, csrc = chosen

            outdir = out / 'plants_anim' / ch
            outdir.mkdir(parents=True, exist_ok=True)
            made = {}
            for clip in selected:
                lo, hi = clips[clip]
                n = hi - lo + 1
                fps = float(props.get('frameRate', 12))
                for suffix, mask in (('Back', masks[0]), ('', masks[-1])) if split \
                        else (('', masks[0]),):
                    name = clip + suffix
                    for first in range(lo, hi + 1, 4):
                        # render_first 从任意起始帧开始，末页不足 4 帧由 make_strip 处理
                        fs = []
                        for f in range(first, min(first + 4, hi + 1)):
                            img = a.raster_frame(props, atlas, f, _rects, _pages,
                                                 int(canvas[0]), int(canvas[1]),
                                                 int(canvas[2]), int(canvas[3]),
                                                 skip, drop_layers=mask)
                            if img.size != cell:
                                img = img.resize(cell, Image.Resampling.LANCZOS)
                            fs.append(img.convert('RGBA'))
                        a.make_strip(fs).save(
                            outdir / ('%s__part%03d.png' % (name, (first - lo) // 4)))
                    made[name] = {'frames': n, 'fps': fps}
                # C 表：非分体株登记状态剪辑
                if not split:
                    state = {('cannon', 'Rest'): STATE_CANNON_REST,
                             ('cannon', 'Charge'): STATE_CANNON_CHARGE,
                             ('mine', 'Ready'): STATE_MINE_READY,
                             ('mine', 'Rise'): STATE_MINE_RISE,
                             ('chomper', 'Chew'): STATE_CHOMPER_CHEW,
                             ('scaredy', 'ScaredIdle'): STATE_SCAREDY_HIDE}.get((group, clip))
                    if state is not None:
                        # 循环页：上膛完成(Rest) / 咀嚼(Chew) / 胆小躲藏(ScaredIdle)。
                        # 一次性页（Charge / Rise）按状态时间线性前进到末帧停住。
                        loop = 1 if clip in ('Rest', 'Chew', 'ScaredIdle') else 0
                        rows.append({'plant': plant, 'state': state,
                                     'path': 'plants_anim/%s/%s.png' % (ch, clip),
                                     'frames': n, 'fps': fps, 'loop': loop})
            # 三叶大嘴花：把 BiteStart + BiteLoop + BiteEnd 拼成一条 Attack 页。
            # 引擎只有「单动作 + 单事件」，合并后 attack 事件落在这条条带的
            # 第 14+6+2 = 22 帧；分段播放在原作里靠状态机，本工程没有。
            if group == 'chomper':
                seq = []
                for cname in CHOMPER_CHAIN:
                    info = made.get(cname)
                    if not info:
                        continue
                    for pidx in range((info['frames'] + 3) // 4):
                        page = Image.open(outdir / ('%s__part%03d.png' % (cname, pidx))).convert('RGBA')
                        cnt = min(4, info['frames'] - pidx * 4)
                        fw = page.width // cnt
                        for i in range(cnt):
                            seq.append(page.crop((i * fw, 0, (i + 1) * fw, page.height)))
                if seq:
                    for i in range(0, len(seq), 4):
                        a.make_strip(seq[i:i + 4]).save(
                            outdir / ('%s__part%03d.png' % (CHOMPER_CHAIN_NAME, i // 4)))
                    made[CHOMPER_CHAIN_NAME] = {'frames': len(seq),
                                                'fps': float(props.get('frameRate', 12))}
                    print('    + %s %d 帧' % (CHOMPER_CHAIN_NAME, len(seq)), flush=True)
            records.append({'plant': plant, 'character': ch, 'group': group,
                            'canvas': list(canvas), 'canvas_source': csrc,
                            'cell': list(cell), 'verify': verify,
                            'missing_clips': missing, 'pages': made,
                            'masks': [sorted(m) for m in masks]})
            print('%-20s %-8s cell=%s canvas=%s [%s]' %
                  (ch, group, cell, [int(v) for v in canvas], verify), flush=True)
        except Exception as exc:
            import traceback
            errors.append({'plant': plant,
                           'error': '%s: %s' % (type(exc).__name__, exc),
                           'trace': traceback.format_exc()})
            print('PENDING %-20s %s' % (ch, exc), flush=True)
    return rows, records, errors


def regression(pck, atlas, manifest, scenes, hints, out):
    """用两株已有前后层页的壳验证分层算法逐像素可复现。"""
    results = []
    for ch in SHELL_REGRESSION:
        try:
            props = a.parse_res(pck.read(a.find_char_res(pck, ch)))
            clips = a.get_clips(props)
            nodes = scene_nodes(pck.read(scenes[ch][0]))
            sprites = [(n, d) for n, d in nodes if 'flashAnimeData' in d]
            root = next(d for n, d in sprites if n == ch)
            back = next(d for n, d in sprites if n == 'Back')
            masks = (hidden_layers(props, back), hidden_layers(props, root))
            _, _, rects, pages = manifest.resolve(props['animeFile'])
            skip = a.detect_fill_media(atlas, rects, pages)
            im0 = Image.open(ASSETS / ch / 'Idle__part000.png')
            cell = (im0.width // 4, im0.height)
            canvas, src = union_bbox(props, rects, pages, skip,
                                     [clips['Idle']], masks)
            ok = []
            for suffix, mask in (('IdleBack', masks[0]), ('Idle', masks[1])):
                trial = render_first(props, atlas, rects, pages, skip, canvas,
                                     mask, clips['Idle'][0], cell)
                ref = Image.open(ASSETS / ch / (suffix + '__part000.png')).convert('RGBA')
                ok.append((suffix, identical(trial, ref)))
            results.append({'character': ch, 'canvas': list(canvas), 'cell': list(cell),
                            'checks': ok, 'pass': all(v for _, v in ok)})
            print('REGRESSION %-14s %s' % (ch, ok), flush=True)
        except Exception as exc:
            results.append({'character': ch, 'pass': False, 'error': str(exc)})
            print('REGRESSION %-14s FAILED %s' % (ch, exc), flush=True)
    return results


# v230 手工状态页：不是从 pck 烘出来的，原件在
# assets-src/plants_anim_extras/Lmitater/。写进生成器而不是直接改生成的头，
# 否则下次 --install 整表覆盖会把这行冲掉。
MANUAL_STATE_ROWS = [{
    'plant': 'PlantLmitater', 'state': 6,
    'path': 'plants_anim/Lmitater/Transform.png',
    'frames': 4, 'fps': 10.0, 'loop': 1,
}]


def write_c_header(rows, path, with_manual=True):
    rows = list(rows) + (MANUAL_STATE_ROWS if with_manual else [])
    lines = [
        '/* Generated by tools/bake_plant_state_clips.py -- DO NOT EDIT BY HAND.',
        ' *',
        ' * 状态剪辑表：不是「一次性动作」，而是由玩法状态长期决定的待机替代页。',
        ' * 每一行的 path 与同角色 Idle 页共用完全相同的画布/像素尺寸，',
        ' * 因此切换时 height/tex_height 不变，world_size / anchor 表无需重算。',
        ' *',
        ' * state 枚举见 native/src/animation/plant_sprite.h：',
        ' *   1 CANNON_REST / 2 CANNON_CHARGE / 3 MINE_READY / 4 MINE_RISE',
        ' *   5 CHOMPER_CHEW（三叶大嘴花咀嚼 30 秒的循环页）',
        ' *   6 IMITATER_MORPH（模仿者变身等待期的 4 帧循环页）',
        ' *   7 SCAREDY_HIDE（v256 胆小菇/阳光胆小菇被僵尸吓到的躲藏循环页）',
        ' * loop=0 的剪辑（Charge / Rise）按状态已播时间线性前进，到末帧停住。',
        ' *',
        ' * 本头须在 plant_sprite.h 之后 include：依赖 PlantStateClip 类型与',
        ' * 回退开关 PLANT_STATE_ENABLE（定义在 plant_sprite.h，默认 1，可用',
        ' * -DPLANT_STATE_ENABLE=0 覆盖）。这里不重复 #define，避免「改了生成头',
        ' * 却没生效」。开关关闭时整张表不进编译，state_clip_of() 恒返回 NULL。',
        ' */',
        '#ifndef PLANT_STATE_CATALOG_H',
        '#define PLANT_STATE_CATALOG_H',
        '',
        '#if PLANT_STATE_ENABLE',
        'static const PlantStateClip PLANT_STATE_CLIPS[] = {',
    ]
    for r in rows:
        lines.append('    {"%s", %d, "%s", %d, %.6ff, %d},' %
                     (r['plant'], r['state'], r['path'], r['frames'],
                      r['fps'], r['loop']))
    lines += ['};',
              '#define PLANT_STATE_CLIP_COUNT %d' % len(rows),
              '#else',
              '#define PLANT_STATE_CLIP_COUNT 0',
              '#endif',
              '',
              '#endif /* PLANT_STATE_CATALOG_H */',
              '']
    path.write_text('\n'.join(lines), encoding='utf-8')


HEADER_ROW_RE = re.compile(
    r'^\s*\{"(?P<plant>[^"]+)",\s*(?P<state>\d+),\s*"(?P<path>[^"]+)",\s*'
    r'(?P<frames>\d+),\s*(?P<fps>[0-9.]+)f,\s*(?P<loop>\d+)\},')


def read_c_header_rows(path):
    """把已生成头里的行读回来，供 --group 子集安装时合并（不丢别组的状态行）。"""
    rows = []
    if not path.is_file():
        return rows
    for line in path.read_text(encoding='utf-8').splitlines():
        m = HEADER_ROW_RE.match(line)
        if not m:
            continue
        rows.append({'plant': m.group('plant'), 'state': int(m.group('state')),
                     'path': m.group('path'), 'frames': int(m.group('frames')),
                     'fps': float(m.group('fps')), 'loop': int(m.group('loop'))})
    return rows


def install(out, state_rows):
    """把试跑产物写入正式资源；覆盖前备份。

    状态表按 (plant, state) 合并：只跑一个 --group 时，别的组（大炮空膛、
    土豆雷出土、大嘴花咀嚼…）的行仍然留在正式头里，不会被这次子集覆盖掉。
    同键以本次产物为准（本次重烘的那几行）。
    """
    backup = out / 'backup'
    backup.mkdir(parents=True, exist_ok=True)
    staged = sorted((out / 'plants_anim').glob('*/*.png'))
    for p in staged:
        dst = ASSETS / p.parent.name / p.name
        if dst.is_file():
            bak = backup / p.parent.name
            bak.mkdir(parents=True, exist_ok=True)
            if not (bak / p.name).exists():
                shutil.copy2(dst, bak / p.name)
        else:
            dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(p, dst)
    merged = []
    fresh = {(r['plant'], r['state']) for r in state_rows}
    for r in read_c_header_rows(C_HEADER):
        if (r['plant'], r['state']) not in fresh:
            merged.append(r)
    merged += list(state_rows)
    write_c_header(merged, C_HEADER, with_manual=False)
    print('installed %d pages, header rows %d (merged), backup %s' %
          (len(staged), len(merged), backup))


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--pck', default=str(default_pck()))
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--group',
                    choices=('all', 'shell', 'cannon', 'mine', 'chomper', 'scaredy'),
                    default='all')
    ap.add_argument('--install', action='store_true',
                    help='烘焙完写入正式资源（默认只输出到隔离目录）')
    ap.add_argument('--install-only', action='store_true',
                    help='只把已有 --out 试跑件安装到正式资源，不重跑烘焙')
    args = ap.parse_args()

    out = args.out
    if args.install_only:
        report = json.loads((out / 'state_report.json').read_text(encoding='utf-8'))
        if report.get('errors'):
            raise SystemExit('试跑件里有失败角色，拒绝安装')
        install(out, report['rows'])
        return
    if out.exists() and any(out.iterdir()):
        if args.install:
            print('reuse existing stage: %s' % out)
        else:
            raise SystemExit('输出目录必须为空或不存在：%s' % out)
    out.mkdir(parents=True, exist_ok=True)

    pck = a.Pck(args.pck)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(
        pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    scenes = {}
    for e in pck.entries:
        p = e['path']
        if '/gameplay/Asset/Anime/Character/Plant/' in p and p.endswith('.scn'):
            scenes.setdefault(Path(p).stem, []).append(e)
    hints = load_canvas_hints()

    groups = (('shell', 'cannon', 'mine', 'chomper', 'scaredy')
              if args.group == 'all' else (args.group,))
    rows, records, errors = [], [], []
    for g in groups:
        r, rec, err = bake_group(pck, atlas, manifest, scenes, hints, g, out)
        rows += r
        records += rec
        errors += err
    reg = regression(pck, atlas, manifest, scenes, hints, out) \
        if args.group in ('shell',) else []

    (out / 'state_catalog.json').write_text(
        json.dumps(records, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    (out / 'state_report.json').write_text(json.dumps(
        {'groups': list(groups), 'rows': rows, 'errors': errors,
         'regression': reg},
        ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    write_c_header(rows, out / 'plant_state_catalog.h')

    print('\n角色 %d，状态表 %d 行，失败 %d，分层回归 %s' %
          (len(records), len(rows), len(errors),
           'PASS' if all(x.get('pass') for x in reg) else
           ('FAIL' if reg else 'skipped')))
    if errors:
        for e in errors:
            print('  ', e['plant'], e['error'])
    if args.install:
        if errors:
            raise SystemExit('有失败角色，拒绝 --install')
        install(out, rows)


if __name__ == '__main__':
    main()
