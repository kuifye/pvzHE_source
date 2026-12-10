#!/usr/bin/env python3
"""烘焙气球僵尸的飞行 / 破裂姿态条（v150）。

问题：`.res` 里气球角色有 8 条 clip，我们只烘了 Walk / Eat / FlyEat / Death
四条，而且运行时把 FlyEat 当成「啃食变体」随机挑、飞行时直接播地面的 Walk，
再在头顶画一个代码画的椭圆当气球 —— 场上看到的是「没有气球的僵尸踩着空气
走路，头上飘一个红椭圆」。

原作的分法是**整套替换**：
    Idle      悬停 / 飞行循环（气球 + 悬挂身体 + 螺旋桨帽）
    Swing     气球向左漂 + 身体甩动（18 帧，带位移，原作是一次性演出）
    FlyEat    飞行中啃食
    Pop       气球破裂 -> 掉到地上（28 帧，末尾已经是站立姿势）
    propeller 螺旋桨 3 帧，叠在帽子上转
    Walk/Eat  气球破掉之后的地面动作（无气球）
这些条的**画布原点完全相同**（同一 .res 的符号画布），所以只要用与 body 条
一致的 (fw, target) 重采样，运行时按 ZSPR 的 ref_cx / foot_y / ref_h 定位就
能逐帧对齐，不需要额外的锚点表。

产物：
    native/assets/game/zombies/<Folder>/<Folder>_<Clip>.png
    native/src/animation/zombie_balloon_clips.h   （生成表，仅本模块使用）
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from pvztool.animation.bake_zombie_sprites import resize_strip  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ANIME_OUT = ROOT / 'work' / 'anime_out'
ASSETS = ROOT / 'native' / 'assets' / 'game' / 'zombies'
HEADER = ROOT / 'native' / 'src' / 'animation' / 'zombie_balloon_clips.h'

# 只做真正的「气球飞行」角色。ZombieBalloonBomb / ZombieBalloonpult 是地面单位
# （collisionFlags 带 GROUND 位），ZombieAircraft 是飞行器，各有自己的素材。
FOLDERS = ('ZombieBalloon', 'ZombieBalloonColour', 'ZombieBalloonJackson')

# clip 名 -> 表字段。名字必须与 .res 的 clips 键一致。
CLIP_FIELDS = (
    ('fly', 'Idle'),        # 悬停 / 飞行循环
    ('swing', 'Swing'),     # 气球漂移 + 身体甩动
    ('fly_eat', 'FlyEat'),  # 飞行中啃食
    ('pop', 'Pop'),         # 气球破裂 + 落地
    ('prop', 'propeller'),  # 螺旋桨
)

# 播放帧率。manifest 一律写 12，但这三条在原作里不是按 12 播的：
#   · 螺旋桨要转得看不清叶片（12fps 的 3 帧 = 0.25s 一圈，像慢动作）
#   · Pop 全程 28 帧，按 12fps 要 2.3 秒，僵尸会站着发两秒呆
# 表里直接记**运行时要用的帧率**，运行时就按表播，不用再乘系数。
FPS_OVERRIDE = {'prop': 30.0, 'pop': 24.0}

# 六色气球（ZombieBalloonColour）的 Pop 条里**没有气球**：6 只彩色气球各自
# 有一条 3 帧的爆开效果 Pop1..Pop6（画布位置各不相同，正好对应簇里那一只的
# 位置）。这里把它们合成成一条 3 帧的 PopBurst，运行时和 Pop 条一起播 ——
# 否则六只气球会在破裂当帧整体消失，比不修还难看。
# 错帧必须为 0：错开 1 帧虽然更「自然」，但这 6 条只有碎片、没有「还没爆的
# 气球」，错帧期间那几只气球是**不画**的（艺术里就没有），结果是一串空洞帧。
BURST_CLIPS = ('Pop1', 'Pop2', 'Pop3', 'Pop4', 'Pop5', 'Pop6')
BURST_STAGGER = 0

# Pop 条只能播前几帧的例外（0 = 整条播完）。
# ZombieBalloonJackson 的 Pop 只有前 2 帧是「杰克逊骑气球被炸开」，
# 第 3 帧起就只剩那只小气球僵尸在独自落地 —— 整条播完会让杰克逊当场消失。
POP_FRAME_LIMIT = {'ZombieBalloonJackson': 2}


def load_manifest(folder):
    path = ANIME_OUT / folder / 'manifest.json'
    if not path.is_file():
        return None
    return json.loads(path.read_text(encoding='utf-8'))


def baked_cell(folder):
    """取该目录**已烘好**的条，(cell 宽, cell 高)。

    所有条都按同一 (fw, target) 烘，所以拿任意一条量出来就是整目录的规格。
    优先 Walk（61 帧里最长，宽度最稳），没有再退到任何一条。
    """
    d = ASSETS / folder
    for name in ('Walk', 'Eat', 'Death', 'FlyEat'):
        p = d / ('%s_%s.png' % (folder, name))
        if not p.is_file():
            continue
        man = load_manifest(folder)
        clips = (man or {}).get('clips') or {}
        rec = clips.get(name)
        if not rec:
            continue
        frames = int(rec.get('frames') or 0)
        if frames <= 0:
            continue
        with Image.open(p) as im:
            if im.width % frames:
                continue
            return im.width // frames, im.height
    return None


def bake(folder, clip_name, cell, write):
    man = load_manifest(folder)
    if not man:
        return None
    rec = (man.get('clips') or {}).get(clip_name)
    if not rec:
        return None
    src = ANIME_OUT / folder / Path(str(rec['strip']).replace('\\', '/')).name
    if not src.is_file():
        return None
    frames = int(rec.get('frames') or 0)
    if frames <= 0:
        return None
    cw, ch = cell
    out = ASSETS / folder / ('%s_%s.png' % (folder, clip_name))
    with Image.open(src) as im:
        im = im.convert('RGBA')
        if im.width % frames:
            print('  [skip] %s/%s 宽 %d 不能被帧数 %d 整除'
                  % (folder, clip_name, im.width, frames))
            return None
        baked = resize_strip(im, frames, cw, ch)
    if write:
        out.parent.mkdir(parents=True, exist_ok=True)
        baked.save(out)
    return {'file': 'zombies/%s/%s' % (folder, out.name),
            'frames': frames,
            'fps': float(FPS_OVERRIDE.get(dict((v, k) for k, v in CLIP_FIELDS)[clip_name], 12.0)),
            'loop': 1 if rec.get('loop') else 0,
            'size': baked.size}


def bake_burst(folder, cell, write):
    """把 Pop1..Pop6 错帧合成为一条 PopBurst（只有六色气球有）。"""
    man = load_manifest(folder)
    if not man:
        return None
    clips = man.get('clips') or {}
    names = [n for n in BURST_CLIPS if n in clips]
    if len(names) < 2:
        return None
    parts = []
    for name in names:
        rec = clips[name]
        src = ANIME_OUT / folder / Path(str(rec['strip']).replace('\\', '/')).name
        if not src.is_file():
            return None
        frames = int(rec.get('frames') or 0)
        with Image.open(src) as im:
            im = im.convert('RGBA')
            if frames <= 0 or im.width % frames:
                return None
            cw = im.width // frames
            parts.append([im.crop((i * cw, 0, (i + 1) * cw, im.height))
                          for i in range(frames)])
    cw, ch = parts[0][0].size
    total = (len(parts) - 1) * BURST_STAGGER + len(parts[0])
    wide = Image.new('RGBA', (cw * total, ch), (0, 0, 0, 0))
    for f in range(total):
        frame = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
        for i, part in enumerate(parts):
            idx = f - i * BURST_STAGGER
            if 0 <= idx < len(part):
                frame.alpha_composite(part[idx])
        wide.paste(frame, (f * cw, 0))
    baked = resize_strip(wide, total, cell[0], cell[1])
    out = ASSETS / folder / ('%s_PopBurst.png' % folder)
    if write:
        baked.save(out)
    return {'file': 'zombies/%s/%s' % (folder, out.name),
            'frames': total,
            'fps': float(FPS_OVERRIDE['pop']),
            'loop': 0,
            'size': baked.size}


def main(argv):
    write = '--write' in argv
    rows = []
    total = 0
    for folder in FOLDERS:
        cell = baked_cell(folder)
        if not cell:
            print('[skip] %s：没有已烘好的条，先跑 bake_zombie_sprites' % folder)
            continue
        print('== %s  cell %dx%d' % (folder, cell[0], cell[1]))
        entry = {'folder': folder}
        for field, clip in CLIP_FIELDS:
            rec = bake(folder, clip, cell, write)
            if not rec:
                print('   %-8s %-10s 缺' % (field, clip))
                entry[field] = None
                continue
            print('   %-8s %-10s %2d 帧 @%.0ffps  %dx%d%s'
                  % (field, clip, rec['frames'], rec['fps'],
                     rec['size'][0], rec['size'][1],
                     '  循环' if rec['loop'] else ''))
            entry[field] = rec
            total += 1
        burst = bake_burst(folder, cell, write)
        if burst:
            print('   %-8s %-10s %2d 帧 @%.0ffps  %dx%d  （Pop1..6 错帧合成）'
                  % ('burst', 'PopBurst', burst['frames'], burst['fps'],
                     burst['size'][0], burst['size'][1]))
            total += 1
        entry['burst'] = burst
        entry['pop_frames'] = POP_FRAME_LIMIT.get(folder, 0)
        rows.append(entry)

    print('\n共 %d 条 / %d 个目录（%s）'
          % (total, len(rows), '已写盘' if write else '只试跑'))

    if write:
        HEADER.write_text(render_header(rows), encoding='utf-8')
        print('表 ->', HEADER.relative_to(ROOT))
    return 0


def render_header(rows):
    def clip(rec):
        if not rec:
            return '{ "", 0, 0.0f, 0 }'
        return '{ "%s", %d, %.1ff, %d }' % (rec['file'], rec['frames'], rec['fps'], rec['loop'])

    out = []
    a = out.append
    a('/* AUTO-GENERATED by tools/bake_balloon_clips.py -- do not edit */')
    a('#ifndef ZOMBIE_BALLOON_CLIPS_H')
    a('#define ZOMBIE_BALLOON_CLIPS_H')
    a('')
    a('/* v150：气球僵尸的飞行 / 破裂姿态。')
    a(' *')
    a(' * 气球角色在 .res 里的 8 条 clip 分成「飞」与「落地」两套完整合成条：')
    a(' *   Idle / Swing / FlyEat / Pop  整张都带气球与悬挂姿势')
    a(' *   Walk / Eat / Death           气球破掉之后的地面条（在 ZSPR 里）')
    a(' * 两套共用同一张符号画布，origin 一致，所以运行时用 ZSPR 的')
    a(' * ref_cx / foot_y / ref_h 定位即可逐帧对齐，不需要单独记锚点。')
    a(' *')
    a(' * fps 是**运行时要用的播放帧率**，不是 manifest 的 12：螺旋桨 30（转得')
    a(' * 起糊）、Pop 24（28 帧按 12fps 要 2.3 秒，僵尸会站着发两秒呆）。')
    a(' * 本头文件只被 zombie_sprite.c 包含，自带字符串比较，不依赖调用方')
    a(' * 先 include <string.h>。')
    a(' */')
    a('')
    a('typedef struct {')
    a('\tconst char *file;')
    a('\tint frames;')
    a('\tfloat fps;')
    a('\tint loop;')
    a('} ZBClip;')
    a('')
    a('typedef struct {')
    a('\tconst char *folder;')
    a('\tZBClip fly;      /* 悬停 / 飞行循环 */')
    a('\tZBClip swing;    /* 气球向左漂 + 身体甩动（带位移，别当循环叠位移） */')
    a('\tZBClip fly_eat;  /* 飞行中啃食 */')
    a('\tZBClip pop;      /* 气球破裂 -> 落地，一次性 */')
    a('\tZBClip prop;     /* 螺旋桨，叠在帽子上转 */')
    a('\tZBClip burst;    /* 气球爆开效果（六色气球要单独叠，Pop 条里没有气球） */')
    a('\tint pop_frames;  /* Pop 条实际播到第几帧就切地面 Walk（0 = 播完） */')
    a('} ZBalloonSet;')
    a('')
    a('#define ZBALLOON_COUNT %d' % len(rows))
    a('')
    a('static const ZBalloonSet ZBALLOON[ZBALLOON_COUNT] = {')
    for e in rows:
        a('\t{ "%s",' % e['folder'])
        fields = [clip(e.get(f)) for f, _c in CLIP_FIELDS]
        fields.append(clip(e.get('burst')))
        for f in fields:
            a('\t  %s,' % f)
        a('\t  %d },' % e.get('pop_frames', 0))
        a('')
    a('};')
    a('')
    a('static int zb_streq(const char *a, const char *b)')
    a('{')
    a('\tif (!a || !b) return 0;')
    a('\twhile (*a && *a == *b) { ++a; ++b; }')
    a('\treturn *a == *b;')
    a('}')
    a('')
    a('static const ZBalloonSet *zombie_balloon_set(const char *folder)')
    a('{')
    a('\tif (!folder) return 0;')
    a('\tfor (int i = 0; i < ZBALLOON_COUNT; ++i)')
    a('\t\tif (zb_streq(ZBALLOON[i].folder, folder)) return &ZBALLOON[i];')
    a('\treturn 0;')
    a('}')
    a('')
    a('#endif')
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    raise SystemExit(main(sys.argv[1:]))
