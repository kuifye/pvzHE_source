#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_ash_clips.py — 把原作 ashScene（爆炸致死的「化灰 / 掉脑袋」动画）烘成
移植版可用的一次性 PNG 帧条，并生成两张 C 表。

背景
----
V193g 只做了 EFFECT_ASH 纯黑剪影，结论不完整。原作 DestroyComponent.cs:

    if (character.isExplode && (character.config == null || character.config.ashScene == null))
        await SpecialDestroyAsync(SpecialDestroyType.Ash, ...);   // 纯黑剪影兜底

也就是说**绝大多数僵尸都有 ashScene**，被炸死时走的是
TowerDefenseCharacterInstance.CreateExplosionAshEffect() ->
TowerDefenseManager.CreateCharacterAshEffect() 实例化的一次性
TowerDefenseEffectSpriteOnce，播 "Idle" clip（ZIndex -= 6，压在角色下面）。
纯黑剪影只是没有 ashScene 的角色（以及 AshDestroy 手动调用）的兜底。

pck 里一共 6 套灰烬场景：
    Ash/General/ZombieGeneralAsh.res         169 帧 60fps frameScale 4
    Ash/Imp/ZombieImpAsh.res                137 帧 60fps frameScale 4
    Ash/Digger/ZombieDiggerAsh.res          293 帧 两条 clip:
        Idle       0..144   （镐还在）
        IdleNoAxe 148..292  （镐已经丢了；TowerDefenseZombieDigger.ConfigureAshSprite
                             按 instance.ArmorHas("Pick") 选）
    Ash/Gargantuar/ZombieGargantuarAsh.res  211 帧 60fps frameScale 5
    Ash/Catapult/ZombieCatapultAsh.res      146 帧 60fps frameScale 5
    Ash/Zamboni/ZombieZamboniAsh.res         213 帧 60fps frameScale 4

frameScale 是 Adobe Animate 导出时的帧过采样倍率：60fps 时间线里每
frameScale 个 tick 才是真正的一张姿势。所以按步长按抽帧，播放帧率写成
60/frameScale（15 或 12fps），总时长与原作一致。

⚠️ 关键：灰烬动画的图层名带 _head / _head_eye 等后缀（Zombie_charred_head、
   Zombie_hair…），**绝对不能套 anime_extract.layer_masks() 的头部剔除**，
   否则「只留脑袋 → 脑袋掉下来」这段会被整个删掉。这里 drop_layers=None。

画布口径
--------
每套按该 clip 所有有效帧的并集 bbox 取统一 (ox,oy,cw,ch)，与本体
ZSPR 完全同一套「舞台坐标」；再按 ASH_REF_H 把整条等比降采样，并同步
缩放 ref_h / foot_y / ref_cx。运行时用与 draw_zombie_sprite 相同的公式
    scale_x = stage_w / cell_w
    scale_y = stage_h / cell_h
    left    = cx - ref_cx*scale_x
    top     = foot - foot_y*scale_y
即可把灰烬动画精确钉在原来那只僵尸的中心与脚底线上。

产物
----
    native/assets/game/effects/ash/<Name>_<Clip>.png
    native/src/animation/zombie_ash_clips.h    6 套 × clip 的帧条表
    native/src/animation/zombie_ash_map.h     type 下标 -> 灰烬套编号（含 -1 兜底）

用法
----
    py -3.12 tools/bake_ash_clips.py --probe  # 只渲染关键帧拼图到 work/ash_probe.png
    py -3.12 tools/bake_ash_clips.py           # 打印计划
    py -3.12 tools/bake_ash_clips.py --write   # 落盘 + 生成两张表
"""
from __future__ import annotations

import argparse
import math
import os
import re
import sys

from PIL import Image

Image.MAX_IMAGE_PIXELS = None

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from pvztool.animation import anime_extract as a  # noqa: E402
from pvztool.animation.bake_zombie_sprites import resize_strip  # noqa: E402
from pvztool.paths import ROOT  # noqa: E402

ASSETS = ROOT / 'native/assets/game/effects/ash'
CLIPS_H = ROOT / 'native/src/animation/zombie_ash_clips.h'
MAP_H = ROOT / 'native/src/animation/zombie_ash_map.h'
TD_ZOMBIE_H = ROOT / 'native/src/orig/td_zombie.h'
WORK = ROOT / 'work'

# 6 套灰烬场景，顺序即运行时 ZASH_* 编号，不要重排。
SETS = (
    ('ZombieGeneralAsh',     ('Idle',)),
    ('ZombieImpAsh',         ('Idle',)),
    ('ZombieDiggerAsh',      ('Idle', 'IdleNoAxe')),
    ('ZombieGargantuarAsh',   ('Idle',)),
    ('ZombieCatapultAsh',     ('Idle',)),
    ('ZombieZamboniAsh',      ('Idle',)),
)

# 烘焙只统一采样密度，原作舞台尺寸另存供运行时还原。
ASH_REF_H = 150.0

# pck Config 的 ashScene 路径 -> 套编号
ASH_PATH_KIND = {
    'General': 0, 'Imp': 1, 'Digger': 2,
    'Gargantuar': 3, 'Catapult': 4, 'Zamboni': 5,
}
ASH_PATH_RE = re.compile(
    br'res://Asset/Anime/Character/Zombie/Ash/([A-Za-z]+)/([A-Za-z0-9_]+)\.tscn')


def load_context(pck_path):
    pck = a.Pck(pck_path)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    man = a.GlobalAtlasManifest(
        pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    return pck, atlas, man


def clip_frame_info(pck, atlas, man, name, clip):
    """返回 (body, rects, pages, skip, ox, oy, cw, ch, frames, fps, first_frame, step)。"""
    e = a.find_char_res(pck, name)
    if e is None:
        raise RuntimeError('找不到灰烬 .res: %s' % name)
    body = a.parse_res(pck.read(e))
    r = man.resolve(body['animeFile'])
    if r is None:
        raise RuntimeError('manifest 里没有 animeFile: %s' % body.get('animeFile'))
    _start, _count, rects, pages = r
    skip = a.detect_fill_media(atlas, rects, pages)
    clips = a.get_clips(body)
    if clip not in clips:
        raise RuntimeError('%s 没有 clip %s' % (name, clip))
    first, last = clips[clip]
    step = max(1, int(body.get('frameScale', 1) or 1))
    fps = float(body.get('frameRate', 60.0) or 60.0) / step
    # 每 step 张取一张（含首帧），末帧兜底补上，保证「脑袋落地」的结尾不丢。
    idx = list(range(first, last + 1, step))
    if idx[-1] != last:
        idx.append(last)
    bounds = [a.slice_bbox(body, f, rects, pages, skip, drop_layers=None)
              for f in idx]
    valid = [b for b in bounds if b[0] < 1e17]
    if not valid:
        raise RuntimeError('%s/%s 全帧无可见 slice' % (name, clip))
    ox = math.floor(min(b[0] for b in valid))
    oy = math.floor(min(b[1] for b in valid))
    cw = math.ceil(max(b[2] for b in valid)) - ox
    ch = math.ceil(max(b[3] for b in valid)) - oy
    return dict(body=body, rects=rects, pages=pages, skip=skip,
                 ox=ox, oy=oy, cw=cw, ch=ch, idx=idx, fps=fps,
                 step=step, first=first, last=last)


def raster(info, atlas, frame):
    return a.raster_frame(info['body'], atlas, frame, info['rects'],
                          info['pages'], info['ox'], info['oy'],
                          info['cw'], info['ch'], info['skip'],
                          drop_layers=None)


def anchor_metrics(info, atlas):
    """首帧焦黑身体的 bbox = ref_h / foot_y / ref_cx（舞台像素，相对 ox/oy）。

    首帧可能已经是灰堆（有些套从倒地开始），所以取前 3 帧里**最高**的一张
    作为「站立高度」参考，避免把矮灰堆当成人高。脚底线取这几帧的最大 y，
    水平中心取各帧中心的均值。
    """
    ims = [raster(info, atlas, f) for f in info['idx'][:3]]
    boxes = [im.getbbox() for im in ims]
    boxes = [b for b in boxes if b]
    if not boxes:
        return info['ch'] * 0.8, float(info['ch']), info['cw'] * 0.5
    ref_h = max(b[3] - b[1] for b in boxes)
    foot_y = max(b[3] for b in boxes)
    ref_cx = sum((b[0] + b[2]) * 0.5 for b in boxes) / len(boxes)
    return float(ref_h), float(foot_y), float(ref_cx)


def build_clip(pck, atlas, man, name, clip):
    info = clip_frame_info(pck, atlas, man, name, clip)
    ref_h, foot_y, ref_cx = anchor_metrics(info, atlas)
    k = ASH_REF_H / ref_h
    frames = [raster(info, atlas, f) for f in info['idx']]
    strip = a.make_strip(frames)
    tw = max(1, int(round(info['cw'] * k)))
    th = max(1, int(round(info['ch'] * k)))
    strip = resize_strip(strip, len(frames), tw, th)
    return dict(name=name, clip=clip, file='effects/ash/%s_%s.png' % (name, clip),
                frames=len(frames), fps=info['fps'],
                cell_w=float(tw), cell_h=float(th),
                ref_h=ref_h * (th / info['ch']),
                foot_y=foot_y * (th / info['ch']),
                ref_cx=ref_cx * (tw / info['cw']),
                raw_frames=info['last'] - info['first'] + 1,
                step=info['step'], raw_cw=info['cw'], raw_ch=info['ch'],
                image=strip)


# ---------------- 僵尸 -> 灰烬套映射 ----------------

def collect_config_ash(pck):
    """扫描所有 Zombie Config .res，解析 ashScene 路径。

    .res 是 Godot 二进制资源，但 PackedScene 路径以明文 UTF-8 存在，
    直接用正则捞即可（实测 TowerDefenseZombieImp.res 里就是
    'res://Asset/Anime/Character/Zombie/Ash/Imp/ZombieImpAsh.tscn'）。
    """
    out = {}
    for e in pck.entries:
        p = e['path']
        if '/Anime/Character/Zombie/' not in p or '/Config/' not in p:
            continue
        if not p.endswith('.res'):
            continue
        base = p.rsplit('/', 1)[-1][:-4]
        if not base.startswith('TowerDefenseZombie'):
            continue
        raw = pck.read(e)
        m = ASH_PATH_RE.search(raw)
        if not m:
            continue
        kind = m.group(1).decode('ascii', 'replace')
        if kind not in ASH_PATH_KIND:
            continue
        key = base[len('TowerDefense'):]      # TowerDefenseZombieImp -> ZombieImp
        out[key] = ASH_PATH_KIND[kind]
    return out


def td_names():
    txt = TD_ZOMBIE_H.read_text(encoding='utf-8')
    body = txt[txt.index('TD_ZOMBIE_DEFS[] = {'):]
    body = body[:body.index('\n};')]
    return re.findall(r'^\s*\{\s*"([^"]+)"', body, re.M)


def sprite_folders():
    """ZSPR 的 folder 列，用于变体回退（很多变体共用本体贴图目录）。"""
    p = ROOT / 'native/src/animation/zombie_sprites_data.h'
    txt = p.read_text(encoding='utf-8')
    body = txt[txt.index('ZSPR[ZS_COUNT] = {'):]
    return re.findall(r'^\s*\{\s*"([^"]*)"\s*,', body, re.M)


# 名字里带 pult 的绝大多数在 pck 里其实是 General（ZombieNormalCabbagepult /
# Cornpult / Melonpult -> 0）、或小鬼（ZombieImpSunpult -> 1），只有真正的
# 投石车 chassis 才用 CatapultAsh。所以这里只列精确白名单，不做后缀通配。
CATAPULT_FALLBACK = {'ZombieCatapow', 'ZombieBalloonpult'}


def keyword_fallback(name):
    """按体型族推断。优先级严格照 pck 实测：
      GargantuarDigger -> 3（不是 2）、ImpDigger -> 1（不是 2）、
      Zambonipult -> 4（不是 5）、BobsledMember -> 0（不是 5）。
    """
    if 'Gargantuar' in name or 'Skeletuar' in name:
        return 3
    if name in CATAPULT_FALLBACK:
        return 4
    if (name.startswith('ZombieImp') or 'FootballImp' in name
            or name.startswith('ZombieUfo')):
        return 1
    if 'Digger' in name:
        return 2
    if name.startswith('ZombieZamboni'):
        return 5
    return 0


def build_map(pck):
    """优先 pck Config 精确匹配；没配上的按名字体型族推断。

    不用 ZSPR.folder 回退——变体的 folder 常指向不相干的本体目录
    （ZombieYetiBobsledTeam 曾因此错落到 DiggerAsh、
    ZombieGargantuarZamboniRedEyes 错落到 GeneralAsh）。
    """
    cfg = collect_config_ash(pck)
    names = td_names()
    rows, src = [], []
    for name in names:
        if name in cfg:
            v, how = cfg[name], 'config'
        else:
            v, how = keyword_fallback(name), 'name-family'
        rows.append(v)
        src.append((name, v, how))
    return names, rows, src, cfg


# ---------------- main ----------------

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--write', action='store_true')
    ap.add_argument('--probe', action='store_true')
    ap.add_argument('--pck', default=str(a.DEFAULT_PCK))
    args = ap.parse_args()

    pck, atlas, man = load_context(args.pck)

    if args.probe:
        # 关键帧拼图：每套按 8 个等间隔时刻取样，看「化灰→掉脑袋」时序。
        tiles = []
        for name, clips in SETS:
            info = clip_frame_info(pck, atlas, man, name, clips[0])
            picks = [int(round(x * (len(info['idx']) - 1) / 7.0))
                     for x in range(8)]
            for j in picks:
                tiles.append((name, info['idx'][j], raster(info, atlas, info['idx'][j])))
        cw = max(t.width for _, _, t in tiles)
        ch = max(t.height for _, _, t in tiles)
        sheet = Image.new('RGBA', (cw * 8, ch * len(SETS)),
                          (238, 238, 238, 255))
        for row, (name, _c) in enumerate(SETS):
            for col in range(8):
                t = tiles[row * 8 + col][2]
                sheet.alpha_composite(t, (col * cw, row * ch))
        out = WORK / 'ash_probe.png'
        sheet.save(out)
        print('[probe] %d 套 × 8 关键帧 -> %s (%dx%d)'
              % (len(SETS), out, sheet.width, sheet.height))
        return

    built = []
    for name, clips in SETS:
        c = [build_clip(pck, atlas, man, name, clip) for clip in clips]
        built.append(c)
        for d in c:
            print('== %-26s %-11s %3d/%-3d 帧 (step %d, %.0f->%.1ffps) '
                  'raw %dx%d -> cell %dx%d  ref_h=%.1f foot_y=%.1f ref_cx=%.1f'
                  % (name, d['clip'], d['frames'], d['raw_frames'], d['step'],
                     d['fps'] * d['step'], d['fps'], d['raw_cw'], d['raw_ch'],
                     int(d['cell_w']), int(d['cell_h']), d['ref_h'],
                     d['foot_y'], d['ref_cx']))

    names, mapping, src, cfg = build_map(pck)
    from collections import Counter
    how = Counter(h for _, _, h in src)
    print('[map] pck config %d 条; TD %d 种; 命中 %s'
          % (len(cfg), len(names), dict(how)))
    for name, v, h in src:
        if h != 'config':
            print('    fallback %-42s -> %s (%s)' % (name, SETS[v][0], h))

    if not args.write:
        print('\n[ash] 计划模式（加 --write 落盘）')
        return

    ASSETS.mkdir(parents=True, exist_ok=True)
    for group in built:
        for d in group:
            out = ROOT / 'native/assets/game' / d['file']
            d['image'].save(out)
            print('   -> %s (%dx%d)' % (out, d['image'].width, d['image'].height))

    # ---- zombie_ash_clips.h ----
    lines = [
        '/* 灰烬死亡动画表 —— 由 tools/bake_ash_clips.py 生成，勿手改。',
        ' *',
        ' * 原作 ashScene：爆炸致死时在僵尸位置实例化的一次性动画',
        ' * （TowerDefenseManager.CreateCharacterAshEffect），播 "Idle"：',
        ' * 焦黑身体 -> 身体化灰成堆 -> 只剩脑袋 -> 脑袋掉下来 -> 一地灰。',
        ' * 共 6 套（General / Imp / Digger / Gargantuar / Catapult / Zamboni），',
        ' * 同体型复用一套；Digger 另有 IdleNoAxe（镐已掉落）。',
        ' *',
        ' * 画布是原作舞台坐标系按 ASH_REF_H 降采样后的像素；',
        ' * stage_w / stage_h 保存原作舞台尺寸，运行时用以还原烘焙比例。',
        ' */',
        '#ifndef ZOMBIE_ASH_CLIPS_H',
        '#define ZOMBIE_ASH_CLIPS_H',
        '',
        '#define ZASH_REF_H 150.0f',
        '#define ZASH_GENERAL     0',
        '#define ZASH_IMP         1',
        '#define ZASH_DIGGER      2',
        '#define ZASH_GARGANTUAR  3',
        '#define ZASH_CATAPULT    4',
        '#define ZASH_ZAMBONI     5',
        '#define ZASH_COUNT       6',
        '',
        'typedef struct {',
        '\tconst char *file;',
        '\tint   frames;',
        '\tfloat fps;',
        '\tfloat cell_w, cell_h;',
        '\tfloat stage_w, stage_h, foot_y, ref_cx;',
        '} ZAshClip;',
        '',
        'typedef struct {',
        '\tZAshClip idle;        /* 常规（含镐 / 载具） */',
        '\tZAshClip idle_no_axe;/* Digger 专用：镐已掉落，frames=0 表示没有 */',
        '} ZAshSet;',
        '',
        'static const ZAshSet ZASH[ZASH_COUNT] = {',
    ]

    def clip_literal(d):
        return ('{ "%s", %d, %.3ff, %.1ff, %.1ff, '
                '%.1ff, %.1ff, %.2ff, %.2ff }'
                % (d['file'], d['frames'], d['fps'], d['cell_w'], d['cell_h'],
                   d['raw_cw'], d['raw_ch'], d['foot_y'], d['ref_cx']))

    for group in built:
        idle = clip_literal(group[0])
        noaxe = clip_literal(group[1]) if len(group) > 1 else '{ 0 }'
        lines.append('\t{ %s,' % idle)
        lines.append('\t  %s },' % noaxe)
    lines += ['};', '', '#endif /* ZOMBIE_ASH_CLIPS_H */', '']
    CLIPS_H.write_text('\n'.join(lines), encoding='utf-8')
    print('[ash] 帧条表 -> %s' % CLIPS_H)

    # ---- zombie_ash_map.h ----
    ml = [
        '/* 僵尸 type -> 灰烬场景套编号 —— 由 tools/bake_ash_clips.py 生成，勿手改。',
        ' *',
        ' * 下标 = TD_ZOMBIE_DEFS[type]，值 = ZASH_* 编号；-1 表示原作该配置',
        ' * 没有 ashScene，仍走 EFFECT_ASH 纯黑剪影兜底（见 DestroyComponent.cs）。',
        ' * 来源：pck 内每个 Config/TowerDefenseZombie*.res 的 ashScene 明文路径；',
        ' * 没配上的按名字体型族推断（Gargantuar / Imp / Digger / 投石车 / 冰车）。',
        ' */',
        '#ifndef ZOMBIE_ASH_MAP_H',
        '#define ZOMBIE_ASH_MAP_H',
        '#include "zombie_ash_clips.h"',
        '',
        '#define ZASH_MAP_COUNT %d' % len(mapping),
        '',
        'static const signed char ZASH_MAP[ZASH_MAP_COUNT] = {',
    ]
    for i in range(0, len(mapping), 12):
        ml.append('\t' + ' '.join('%2d,' % v for v in mapping[i:i + 12]))
    ml += ['};', '', '#endif /* ZOMBIE_ASH_MAP_H */', '']
    MAP_H.write_text('\n'.join(ml), encoding='utf-8')
    print('[ash] 映射表 -> %s（%d 条）' % (MAP_H, len(mapping)))


if __name__ == '__main__':
    main()
