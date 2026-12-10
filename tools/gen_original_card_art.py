#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""为「原版」植物生成选卡卡面（卡片图集 + 索引表）。

为什么原版植物要单独做卡面
--------------------------
移植版现有 116 张卡面全部来自 pck 的 `*Custom0.png`（角色专属手绘立绘）。
但**原作 PvZ1 的植物没有 Custom0 图** —— 原作运行时直接实例化一个
AdobeAnimateSprite 放进卡片预览区，见反编译源码
`resources/pvz_src/TowerDefenseInGamePacketShow.cs::CreateSprite/UpdateSpriteLayout`：

    sprite.Position = config.packetAnimeOffset;   // 直接坐标，不乘 scale
    sprite.Scale    = config.packetAnimeScale;

`TowerDefenseInGamePacketShow.scn` 里 PreviewClip 的几何是
(3,6)-(47,53) = 44x47，BackgroundTexture 是 50x70。默认的 (21,23)
基本就是这 44x47 的中心 —— **offset 是注册点位置，不是「脚底锚点」**。

v89 的三处错误（v91 修复）
-------------------------
1. `extract_original_packet_cfg.py` 只收带 packetAnimeClip 的记录，53/59 株
   变成 null，这里又把所有株硬编码成 (21,23)/(0.5,0.5)。实际每株不同
   （offset 15~30、scale 0.25~0.5），大嘴花 0.4、玉米炮 0.325 都被放大了。
2. `compose()` 把 offset 又乘了一次 scale，还把「角色底边中点」对齐到
   (ox*sx, oy*sy) ≈ (10.5, 11.5)，于是整株角色几乎全被推到 y<0，
   64x64 卡面只剩顶部一条，实测 59/59 张的可见包围盒都贴着 y=0 且 y1<40。
3. `first_frame()` 用 catalog 的 cell[0] 当帧宽；cell 是整套动画的联合画布，
   19/59 株与 Idle 页真实帧宽不符（例如玉米炮页宽 340 → 帧宽 85，
   cell[0] 却是 185），会横向跨进相邻帧、把下一帧也抠进卡面。

v91 的做法：从每株 Packet .res 取真实 offset/scale，把 44x47 预览区等比
映射到 64x64 卡面，按「4 帧一页」精确取 Idle 首帧，注册点对齐帧中心。
卡片底纹仍由 `pick/PacketNormal.png` 提供，卡面本身只画角色透明图层 ——
不自己设计任何背景/边框。

用途
----
    python3 tools/gen_original_card_art.py                       # 补新卡
    python3 tools/gen_original_card_art.py --rebuild             # 重做 59 张
    python3 tools/gen_original_card_art.py --rebuild --only PlantPeaShooter
    python3 tools/gen_original_card_art.py --rebuild --dry-run   # 只报告

没有 Pillow 时自动用 `pvztool.image.png_mini`（纯标准库）跑，产物一致。
"""
import argparse
import json
import os
import re
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

try:
    from PIL import Image
    BACKEND = 'Pillow'
except ImportError:
    from pvztool.image.png_mini import Image
    BACKEND = 'png_mini'

CARD_ATLAS = os.path.join(ROOT, 'native/assets/game/pick/plant_cards_original.png')
CARD_INDEX = os.path.join(ROOT, 'native/src/scenes/plant_card_art.h')
CATEGORIES_H = os.path.join(ROOT, 'native/src/orig/td_packet_categories.h')
PLANT_H = os.path.join(ROOT, 'native/src/orig/td_plant.h')
BACKUP = os.path.join(ROOT, 'work', 'backup-plant-cards-v89-badcard.png')
ANIM_DIRS = [
    os.path.join(ROOT, 'native/assets/game/plants_anim'),
    os.path.join(ROOT, 'work/gen-orig-idle/plants_anim'),
    os.path.join(ROOT, 'work/gen-orig-multi/plants_anim'),
]
PKT_CFG = os.path.join(ROOT, 'work', 'original_packet_cfg.json')
IDLE_CATALOG = os.path.join(ROOT, 'work', 'gen-orig-single2/catalog.json')
MULTI_CATALOG = os.path.join(ROOT, 'work', 'gen-orig-multi/catalog.json')
MULTI2_CATALOG = os.path.join(ROOT, 'work', 'gen-orig-multi2/catalog.json')
ATTACK_CATALOG = os.path.join(ROOT, 'work', 'gen-orig-fire/catalog.json')

CELL = 64
COLS = 16

# TowerDefenseInGamePacketShow.scn 中 PreviewClip 的 offset_right/bottom - left/top
PREVIEW_W, PREVIEW_H = 44.0, 47.0
# 提取脚本漏配时的兜底（TowerDefensePacketConfig.cs 默认值实为 Zero，
# 这里用出现频率最高的原作值，只在 .res 确实缺失时才生效）
FALLBACK_OFFSET = (21.0, 23.0)
FALLBACK_SCALE = (0.5, 0.5)


def load_cards():
    """现有卡片索引 -> [(name, x, y)]，保持原顺序。"""
    text = open(CARD_INDEX, encoding='utf-8').read()
    return [(n, int(x), int(y)) for n, x, y in
            re.findall(r'\{"(Plant\w+)",\s*(\d+),\s*(\d+)\}', text)]


def first_frame(character, cell):
    """从 Idle 精灵条的第一页里精确裁出第 0 帧。

    烘焙约定：每页 4 帧、页宽 = 4 * 帧宽、页高 = 帧高；单帧株（荷叶）
    只有 1 页 1 帧。catalog 的 cell 是整套动画的联合画布，只在「页宽能
    被它整除」时才可信，否则一律按 4 帧切，避免跨帧抠图。
    """
    for base in ANIM_DIRS:
        d = os.path.join(base, character)
        if not os.path.isdir(d):
            continue
        pages = sorted(x for x in os.listdir(d) if x.startswith('Idle__part'))
        if not pages:
            continue
        im = Image.open(os.path.join(d, pages[0])).convert('RGBA')
        h, pw = im.height, im.width
        cw = int(cell[0]) if (cell and cell[0] and cell[0] > 0) else 0
        if cw and pw % cw == 0 and pw // cw >= 1:
            w = cw
        elif pw % 4 == 0 and len(pages) > 1:
            w = pw // 4
        else:
            w = pw
        w = min(max(1, w), pw)
        if h <= 0:
            continue
        return im.crop((0, 0, w, h))
    return None


def missing_from_pool():
    """Original 卡池里、已在主表、但还没有卡面索引的植物。

    v89 只给新加进主表的 59 株做了卡面；另有 4 株（豌豆射手 / 大喷菇 /
    忧郁菇 / 裂荚射手）本来就在主表，既没有 Custom0 也没有合成卡面，
    battle_render.c 的 draw_original_plant_card() 会直接留空。
    """
    cat = open(CATEGORIES_H, encoding='utf-8').read()
    pool = re.findall(r'^\s*\{"[^"]+",\s*"Original",\s*"(Plant\w+)"', cat, re.M)
    main = set(re.findall(r'\{\s*"(Plant\w+)"\s*,',
                          open(PLANT_H, encoding='utf-8').read()))
    have = {n for n, _, _ in load_cards()}
    return [n for n in dict.fromkeys(pool) if n in main and n not in have]


def load_idle_cells():
    """character -> cell [w,h]，来自烘焙 catalog。"""
    out = {}
    for p in (IDLE_CATALOG, MULTI_CATALOG, MULTI2_CATALOG, ATTACK_CATALOG):
        if not os.path.isfile(p):
            continue
        for e in json.load(open(p, encoding='utf-8')):
            ch = e.get('character') or e.get('name')
            if ch and e.get('cell'):
                out[ch] = e['cell']
    return out


def compose(frame, offset, scale):
    """按原作语义把 Idle 首帧放进 64x64 卡面。

    * PreviewClip 44x47 等比映射到 64x64：k = 64/47，水平居中留边
    * sprite.Scale = scale，映射后总缩放 = scale * k
    * sprite.Position = offset，注册点落在 offset*k
    * 注册点用「角色内容包围盒中心」而不是画布中心：烘焙出来的 Idle 帧
      常常带一大片空白（投手/玉米炮的联合画布），画布中心并不在角色身上。
      用内容中心对齐 offset，等价于把原作 sprite 的注册点对回角色本体，
      仍是同一套逆向参数，只是消掉了烘焙画布的空白。
    * PreviewClip 的 clip_contents=True，超出 64x64 的部分直接裁掉

    注意：offset **不能再乘 scale**（v89 就错在这里），也不能把角色底边
    对齐锚点 —— 那会把整株推到卡面上方之外。
    """
    k = CELL / PREVIEW_H
    pad_x = (CELL - PREVIEW_W * k) * 0.5
    ox, oy = float(offset[0]), float(offset[1])
    sx, sy = float(scale[0]), float(scale[1])
    kx, ky = sx * k, sy * k
    tw = max(1, int(round(frame.width * kx)))
    th = max(1, int(round(frame.height * ky)))
    small = frame.resize((tw, th), Image.LANCZOS if hasattr(Image, 'LANCZOS') else None)
    card = Image.new('RGBA', (CELL, CELL), (0, 0, 0, 0))
    box = frame.getbbox()
    if box:
        cx, cy = (box[0] + box[2]) * 0.5, (box[1] + box[3]) * 0.5
    else:
        cx, cy = frame.width * 0.5, frame.height * 0.5
    px = int(round(ox * k + pad_x - cx * kx))
    py = int(round(oy * k - cy * ky))
    # 只贴与卡片相交的矩形，避免给 alpha_composite 传负坐标（PIL 不接受）
    l, t = max(0, -px), max(0, -py)
    r, b = min(tw, CELL - px), min(th, CELL - py)
    if r > l and b > t:
        card.alpha_composite(small.crop((l, t, r, b)), (px + l, py + t))
    return card


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--rebuild', action='store_true',
                    help='重新合成已存在的原版卡面（修 v89 的错位卡面）')
    ap.add_argument('--only', nargs='*', default=None,
                    help='只处理指定植物，如 --only PlantPeaShooter')
    ap.add_argument('--missing', action='store_true',
                    help='补 Original 卡池里在主表但缺卡面索引的植物')
    args = ap.parse_args()

    all_originals = json.load(open(os.path.join(ROOT, 'work', 'original_plants.json'),
                                   encoding='utf-8'))
    pkt = json.load(open(PKT_CFG, encoding='utf-8'))
    cells = load_idle_cells()
    existing = load_cards()
    have = {n for n, _, _ in existing}
    only = set(args.only) if args.only else None

    targets = []          # (name, x, y, is_new)
    if args.missing:
        wanted = missing_from_pool()
        targets = [(n, 0, 0, True) for n in wanted]
        print('Original 卡池补漏:', ', '.join(wanted))
    elif args.rebuild:
        wanted = [n for n in all_originals if n in have and (not only or n in only)]
        pos = {n: (x, y) for n, x, y in existing}
        targets = [(n, pos[n][0], pos[n][1], False) for n in wanted]
    else:
        wanted = [n for n in all_originals if n not in have and (not only or n in only)]
        targets = [(n, 0, 0, True) for n in wanted]
    print('后端 %s；待处理 %d 株（图集现有 %d 张）' % (BACKEND, len(targets), len(existing)))

    atlas = Image.open(CARD_ATLAS).convert('RGBA')
    n_new = sum(1 for _n, _x, _y, is_new in targets if is_new)
    last_idx = len(existing) + n_new - 1
    need_h = max(atlas.height, (last_idx // COLS + 1) * CELL)
    if need_h > atlas.height:
        grown = Image.new('RGBA', (atlas.width, need_h), (0, 0, 0, 0))
        grown.alpha_composite(atlas)
        atlas = grown
        print('图集扩容 -> %s' % (atlas.size,))
    added = []
    skipped = []
    fallback_used = []
    for name, tx, ty, is_new in targets:
        key = name[5:]
        cfg = pkt.get(name) or {}
        offset = cfg.get('packetAnimeOffset') or FALLBACK_OFFSET
        scale = cfg.get('packetAnimeScale') or FALLBACK_SCALE
        if not cfg.get('packetAnimeOffset'):
            fallback_used.append(name)
        frame = first_frame(key, cells.get(key))
        if frame is None:
            skipped.append((name, '无 Idle 首帧'))
            continue
        card = compose(frame, offset, scale)
        if is_new:
            idx = len(existing) + len(added)
            tx, ty = (idx % COLS) * CELL, (idx // COLS) * CELL
        # 先清空这一格再贴，否则旧的错误卡面残影会叠上来
        atlas.paste(Image.new('RGBA', (CELL, CELL), (0, 0, 0, 0)), (tx, ty))
        atlas.alpha_composite(card, (tx, ty))
        added.append((name, tx, ty))

    print('生成卡面 %d 张，跳过 %d 株' % (len(added), len(skipped)))
    for n, why in skipped:
        print('  跳过 %-26s %s' % (n, why))
    if fallback_used:
        print('  用兜底参数（.res 缺配置）: %s' % ', '.join(fallback_used))
    if args.dry_run:
        for n, x, y in added[:8]:
            print('  ', n, x, y)
        return

    if args.rebuild and not os.path.isfile(BACKUP):
        shutil.copy2(CARD_ATLAS, BACKUP)
        print('旧图集已备份 ->', BACKUP)

    atlas.save(CARD_ATLAS)
    print('卡片图集 -> %s %s' % (CARD_ATLAS, atlas.size))

    final = list(existing)
    known = {n: i for i, (n, _x, _y) in enumerate(existing)}
    for n, x, y in added:
        if n in known:
            final[known[n]] = (n, x, y)
        else:
            final.append((n, x, y))
    raw = open(CARD_INDEX, 'rb').read()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    lines = ['/* Generated by pvztool.animation.export_plant_cards; original PCK card images. */',
             'typedef struct { const char *name; int x, y; } PlantCardArt;',
             'static const PlantCardArt PLANT_CARD_ART[] = {']
    for n, x, y in final:
        lines.append('    {"%s", %d, %d},' % (n, x, y))
    lines.append('};')
    open(CARD_INDEX, 'w', encoding='utf-8', newline='').write(nl.join(lines) + nl)
    print('卡片索引 -> %s（%d 条）' % (CARD_INDEX, len(final)))

    # 卡片图集坐标（仅供卡面查表使用；**不是** plants_atlas 的 ax/ay）
    rects = {n: [x, y, CELL, CELL] for n, x, y in final
             if n in set(all_originals)}
    json.dump(rects, open(os.path.join(ROOT, 'work', 'original_card_rects.json'),
                          'w', encoding='utf-8'), ensure_ascii=False, indent=1)


if __name__ == '__main__':
    main()
