#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v87：把原作烘焙中间产物里每个僵尸「各自的脑袋」整理进 VPK 可用资源。

【v186 修正】下面那个 `sy = ZSPR.ref_h / ZSPR.world_h` 是错的：它把「世界刻度」
当成了「页面刻度」，头图因此比身体页里的头小 25%~70%（读报 33 vs 41、海魔 27 vs 95），
还被缩小再放大，看起来又小又糊。现在改用 tools/rebuild_zombie_heads.py
（按「烘焙页/美术页的单帧画布比」重采样，并重算 bbox）。**不要再用本脚本重生成
zombie_head_data.h**，只保留它做「从 anime_out 抽头图」这一步的说明。

背景：tools/pvztool/animation/anime_extract.py 的 render_detached_piece()
会按 DamagePoint.Head 关掉的图层，单独渲染出 <Folder>__head.png，
并把它在 cell 里的 bbox 记进 manifest 的 head_png。但现役
zombie_sprites_data.h 里除 ZombieNormal 外 part[0..3] 全是 -1，
VPK 里也只有 ZombieNormal__head.png —— 所以读报 / 橄榄球等僵尸
死亡时既不掉头，也用不上自己的头。

本脚本不改僵尸精灵表（那是 bake 生成物，重跑会牵动 198 条实体和差分
基线），而是把已导出的头图按 bake 的同一缩放系数整理成一份独立目录，
另生成一张 C 侧查的表，由 zombie_head_art.c 在运行时覆盖 part=-1 的情况。

缩放系数：bake_zombie_sprites.py 里
    sy = target / ch ; ref_h = art_h * sy ; world_h = art_h * ART2WORLD
该工程 ART2WORLD=1，故 sy = ZSPR.ref_h / ZSPR.world_h。
用 ZombieNormal 校验：91.3/130 = 0.7023，48px * 0.7023 = 33.7px，
正好等于 VPK 里 34x34 的头图和 ZSPR.part 里的 33.7f。

产物（均入库）：
  assets-src/zombie_heads/<Folder>__head.png
  native/src/animation/zombie_head_data.h   （本脚本生成，勿手改）

运行：
  cd <repo> && python3 tools/extract_zombie_heads.py --source <anime_out>
<anime_out> 是 anime_extract.py 的输出目录；缺省 work/anime_out。
若本机没有缓存，先用 anime_extract.py 的 run/char 从 pck 重新导出即可。
"""
import os
import re
import sys
import json
import glob
import argparse

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_H = os.path.join(ROOT, 'native/src/animation/zombie_sprites_data.h')
OUT_DIR = os.path.join(ROOT, 'assets-src/zombie_heads')
GEN_H = os.path.join(ROOT, 'native/src/animation/zombie_head_data.h')

# 「身体是僵尸、脑袋是植物」的杂交僵尸：基础僵尸名 + 植物名后缀。
# 只用于死亡时把植物头从画面上摘掉，不影响任何数值逻辑。
BASES = ('ZombieNormal', 'ZombieFootballBlack', 'ZombieFootball',
         'ZombieLadder', 'ZombieImp')
PLANTS = ('PeaShooter', 'Peashooter', 'FumeShroom', 'GloomShroom',
          'PuffShroom', 'SeaShroom', 'SunShroom', 'HypnoShroom',
          'DoomShroom', 'IceShroom', 'Cabbagepult', 'Melonpult',
          'WinterMelon', 'Chomper', 'ThreePeater', 'Starfruit',
          'Sunflower', 'Wallnut', 'Squash', 'Jalapeno', 'Jalatorch',
          'PotatoMine', 'Spray')


def is_plant_head(folder):
    # 巨人系是「手里抱着植物投掷物」、PresentBox 是礼盒，头仍是僵尸头，
    # 别把它们误判成植物头，否则死亡时会被平白削掉脑袋。
    if 'Gargantuar' in folder or 'PresentBox' in folder:
        return False
    for b in BASES:
        if folder.startswith(b) and any(p in folder[len(b):] for p in PLANTS):
            return True
    return False


# v146：植物头变体的权威名单来自 td_packet.h.json 的配方（kind == 'plant'），
# 不再靠 BASES/PLANTS 的子串启发式 —— 那套规则漏掉了 Firenut / Icenut /
# CobCannon / Cornpult / GatlingPea / WildPea / Lmitater / FireTallnut /
# IceTallnut / RakerWallnut / CatWinterMelonCat 等一大半变体（旧表 27 条，
# 真实配方 54 条）。巨人基础（ZombieGargantuar）的植物头画在身体图层里、
# 拆不出无头身体，compose 阶段本来就跳过，这里同样排除。
PLANT_SKIP_BASE = ('ZombieGargantuar',)


def packet_plant_heads(folders):
    """按 td_packet.h.json 配方返回「可独立拆分植物头」的变体名集合。"""
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import variant_map
    recipes = variant_map.load_packet_json(
        os.path.join(ROOT, 'native/src/orig/td_packet.h.json')) or {}
    out = set()
    for name, r in recipes.items():
        if r.get('kind') != 'plant':
            continue
        if r.get('base') in PLANT_SKIP_BASE:
            continue
        if name in folders:
            out.add(name)
    return out


def refresh_plant_list():
    """只重写 GEN_H 里的 ZOMBIE_PLANT_HEADS，保留已生成的 head bbox 行。

    不重跑逐角色头图导出（那要把整个 anime_out 重扫一遍并覆盖 assets-src），
    所以这里把现有表原样读回来，只换「哪些变体有独立植物头」这一段。
    """
    text = open(GEN_H, encoding='utf-8').read()
    rows = re.findall(r'^\s*\{ "([^"]+)", (-?[\d.]+)f, (-?[\d.]+)f, '
                      r'(-?[\d.]+)f, (-?[\d.]+)f \},$', text, re.M)
    if not rows:
        sys.exit('现有 %s 里没有可复用的 ZHeadData 行' % GEN_H)
    old = set(re.findall(r'^\s*"([^"]+)",$', text.split('ZOMBIE_PLANT_HEADS')[1], re.M))
    # 必须拿 ZSPR 的**全部** folder 当过滤器：植物头变体的头是植物，
    # manifest 里没有 head_png，因此不会出现在上面的 ZOMBIE_HEAD_DATA 行里。
    _zspr, all_folders = read_zspr()
    new = packet_plant_heads(set(all_folders))
    L = [
        '/* zombie_head_data.h —— 由 tools/extract_zombie_heads.py 生成，勿手改。',
        ' * bbox 是烘焙像素、cell 局部坐标；运行时乘 h/ref_h 得到屏幕尺寸。 */',
        '#ifndef ZOMBIE_HEAD_DATA_H',
        '#define ZOMBIE_HEAD_DATA_H',
        '',
        'typedef struct { const char *folder; float x, y, w, h; } ZHeadData;',
        '',
        'static const ZHeadData ZOMBIE_HEAD_DATA[] = {',
    ]
    for f, x, y, w, h in rows:
        L.append('    { "%s", %sf, %sf, %sf, %sf },' % (f, x, y, w, h))
    L += [
        '};',
        '#define ZOMBIE_HEAD_COUNT %d' % len(rows),
        '',
        '/* 脑袋是植物的杂交僵尸（td_packet.h.json 里 kind == plant 的全部变体，',
        ' * 排除巨人基础）。运行时据此把身体/植物头分成两层画：',
        ' * 身体 -> 植物头 -> 头部护甲，并且磁力菇吸走护甲时头不受影响。 */',
        'static const char *const ZOMBIE_PLANT_HEADS[] = {',
    ]
    for f in sorted(new):
        L.append('    "%s",' % f)
    L += [
        '};',
        '#define ZOMBIE_PLANT_HEAD_COUNT %d' % len(new),
        '',
        '#endif',
        '',
    ]
    with open(GEN_H, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(L))
    added = sorted(new - old)
    removed = sorted(old - new)
    print('[plant-heads] %d -> %d 条' % (len(old), len(new)))
    if added:
        print('  新增: %s' % ', '.join(added))
    if removed:
        print('  移除: %s' % ', '.join(removed))
    print('[plant-heads] 已写入 %s' % GEN_H)
    return 0



def read_zspr():
    """folder -> (world_h, ref_h)，取 ZSPR 里第一条（同名 armor 变体度量一致）。"""
    txt = open(DATA_H, encoding='utf-8').read()
    pat = re.compile(
        r'^\s*\{\s*"([^"]+)"\s*,\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),',
        re.M)
    out = {}
    for m in pat.finditer(txt):
        folder = m.group(1)
        if '/' in folder or folder in out:   # 跳过 ZSCLIP 的路径条目
            continue
        out[folder] = (float(m.group(4)), float(m.group(5)))
    return out, list(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--source', default=os.path.join(ROOT, 'work/anime_out'))
    ap.add_argument('--refresh-plant-list', action='store_true',
                    help='只按 td_packet 配方重写「植物头变体」名单，不动头图')
    a = ap.parse_args()
    if a.refresh_plant_list:
        return refresh_plant_list()
    src = a.source
    if not os.path.isdir(src):
        sys.exit('anime_out not found: %s\n先用 anime_extract.py 从 pck 导出。' % src)

    zspr, all_folders = read_zspr()
    print('[zspr] folders=%d unique=%d' % (len(all_folders), len(zspr)))

    os.makedirs(OUT_DIR, exist_ok=True)
    rows = []
    for p in sorted(glob.glob(os.path.join(src, '*', 'manifest.json'))):
        folder = os.path.basename(os.path.dirname(p))
        if folder not in zspr:
            continue
        try:
            d = json.load(open(p, encoding='utf-8'))
        except Exception:
            continue
        hp = d.get('head_png')
        if not hp:
            continue
        png = os.path.join(src, hp['png'].replace('\\', '/'))
        if not os.path.isfile(png):
            print('  [skip] %s: head png missing' % folder)
            continue
        world_h, ref_h = zspr[folder]
        sy = ref_h / world_h if world_h > 0.0 else 1.0
        bb = [float(v) for v in hp['bbox']]
        im = Image.open(png).convert('RGBA')
        nw = max(1, int(round(im.width * sy)))
        nh = max(1, int(round(im.height * sy)))
        im.resize((nw, nh), Image.LANCZOS).save(
            os.path.join(OUT_DIR, '%s__head.png' % folder))
        rows.append((folder, bb[0] * sy, bb[1] * sy,
                     (bb[2] - bb[0]) * sy, (bb[3] - bb[1]) * sy))

    # 缩放系数自检：普通僵尸应对得上 ZSPR 里已经存在的 part 值。
    nz = next((r for r in rows if r[0] == 'ZombieNormal'), None)
    if nz:
        print('[check] ZombieNormal head box = %.1f,%.1f %.1fx%.1f '
              '(ZSPR 61.8,26.0 33.7x33.7)' % nz[1:])
        assert abs(nz[3] - 33.7) < 1.0, 'scale mismatch, check ART2WORLD'

    plant = sorted({f for f in zspr if is_plant_head(f)})
    os.makedirs(os.path.dirname(GEN_H), exist_ok=True)
    L = [
        '/* zombie_head_data.h —— 由 tools/extract_zombie_heads.py 生成，勿手改。',
        ' * bbox 是烘焙像素、cell 局部坐标；运行时乘 h/ref_h 得到屏幕尺寸。 */',
        '#ifndef ZOMBIE_HEAD_DATA_H',
        '#define ZOMBIE_HEAD_DATA_H',
        '',
        'typedef struct { const char *folder; float x, y, w, h; } ZHeadData;',
        '',
        'static const ZHeadData ZOMBIE_HEAD_DATA[] = {',
    ]
    for f, x, y, w, h in rows:
        L.append('    { "%s", %.1ff, %.1ff, %.1ff, %.1ff },' % (f, x, y, w, h))
    L += [
        '};',
        '#define ZOMBIE_HEAD_COUNT %d' % len(rows),
        '',
        '/* 脑袋是植物的杂交僵尸：死亡瞬间要让植物头直接消失。 */',
        'static const char *const ZOMBIE_PLANT_HEADS[] = {',
    ]
    for f in plant:
        L.append('    "%s",' % f)
    L += [
        '};',
        '#define ZOMBIE_PLANT_HEAD_COUNT %d' % len(plant),
        '',
        '#endif',
        '',
    ]
    with open(GEN_H, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(L))
    print('wrote %d head pngs -> %s' % (len(rows), OUT_DIR))
    print('wrote %s (%d heads / %d plant-head zombies)' %
          (GEN_H, len(rows), len(plant)))
    print('[targets] ZombiePaper=%s ZombieFootball=%s' %
          (any(r[0] == 'ZombiePaper' for r in rows),
           any(r[0] == 'ZombieFootball' for r in rows)))


if __name__ == '__main__':
    main()
