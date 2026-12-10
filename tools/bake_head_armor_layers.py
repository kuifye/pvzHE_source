#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_head_armor_layers.py — 把「头部护甲件」拆成独立可绘制层。

为什么必须拆
------------
v147 把植物头做成独立部件时，`__nohead` 的取法是「DamagePoint.head_close ∪
名字像头的图层」，而橄榄球头盔（`zombie_football_helmet`）、矿工安全帽
（`Zombie_digger_hardhat`）正是后者 —— 于是头盔跟着头一起从身体里消失了。

但原作里它们根本不是一个东西：每个僵尸有一份 `ArmorData.res`，里面
`fliterAllDictionary` 写明「某件护甲 = 哪几个图层」，护甲自身还有血量
（`Registry/Armor/Config/<Kind>.res` 的 `damagePoint`）和三个破损阶段
（同文件的 `stageAnimeTexturePaths`，阶段阈值 0.666 / 0.333）。头盔被啃、
被磁力菇吸走、或者植物头要顶在脖子上，都必须能单独画 / 单独不画。

所以这里按 Cone/Bucket 已经在用的那套规则，为头部护甲烘：
    <V>_<clip>__armor_<kind>_stage0.png   完好
    <V>_<clip>__armor_<kind>_stage1.png   第二阶（ratio <= 0.666）
    <V>_<clip>__armor_<kind>_stage2.png   第三阶（ratio <= 0.333）
cell / 帧数 / 帧序与 body 条完全一致，运行时按同一帧号叠加 —— 不猜挂点。

kind 怎么定（不写死人名）
------------------------
1) 只看图层名带 helmet / hardhat 的层；
2) 拿该层在实际游戏里用的媒体图（换色变体用替换后的图），去和
   `Armor/Texture/Character/Armor/<Kind>/Zombie<Kind>{1,2,3}.png`
   的 stage0 比：**先看尺寸是否相等，再按平均通道差取最近的一组**。
   于是红橄榄球盔自动落到 Helmet、黑橄榄球盔落到 BlackHelmet、
   安全帽落到 HardHat，不必按目录名维护例外表。

几何怎么保证
------------
植物头变体自己没有 .res，cell 是 compose 时抄基底的（本脚本断言
`cell_w/cell_h` 与基底一致）。所以头盔层一律按**基底**的 props 和
export_character 同一套 `(ox, oy, cw, ch)` 求解栅格化，再 resize 到正式
body 条的 cell —— 与 bake_plant_head_layers.py 同一条链路。

另有一道自检：把基底的完整帧按同一 `(ox,oy,cw,ch)` 重渲一遍，和
`work/anime_out/<base>/<base>_<clip>.png` 比，差得多的直接拒绝这个目录
（说明原点没复现出来，继续烘只会错位）。

用法
  python3 tools/bake_head_armor_layers.py                 # 试烘到临时目录
  python3 tools/bake_head_armor_layers.py --only A,B      # 只处理指定目录
  python3 tools/bake_head_armor_layers.py --write         # 落正式资源 + 查表头
"""
from __future__ import annotations

import argparse
import json
import math
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from PIL import Image, ImageChops  # noqa: E402

from pvztool.animation import anime_extract as ae  # noqa: E402
from pvztool.animation.bake_zombie_sprites import resize_strip  # noqa: E402
from pvztool.formats.pck_tool import Pck  # noqa: E402
from pvztool.paths import default_pck  # noqa: E402

Image.MAX_IMAGE_PIXELS = None

ROOT = HERE.parent
ANIME_OUT = ROOT / 'work/anime_out'
ASSETS = ROOT / 'native/assets/game/zombies'
OVERRIDE_HEADER = ROOT / 'native/src/animation/zombie_head_armor.h'

# 头部护甲的候选种类；顺序无关，选型靠像素比对。
HEAD_KINDS = ('Helmet', 'BlackHelmet', 'SpecialHelmet', 'HardHat')
# 没有独立贴图目录 / 注册表的别名：WorkerHardHat 复用安全帽那三张图。
KIND_TEXTURE_ALIAS = {'WorkerHardHat': 'HardHat'}
LAYER_HINTS = ('helmet', 'hardhat')
ARMOR_TEX_FMT = ('res://Asset/AtlasSource/Armor/Texture/Character/Armor/'
                 '%s/Zombie%s%d.png')

# 与 anime_extract.export_character 一致：这些变体要把「拿门的手」抽走。
FRONT_LAYER_RULES = {
    'ZombieNormalScreendoor': ('Zombie_innerarm_screendoor_hand',
                               'Zombie_outerarm_screendoor'),
    'ZombieFlagScreendoor': ('Zombie_outerarm_screendoor',),
}


def unq(v):
    return str(v).strip('"')


def dict_of(v):
    return v.get('__dict__', v) if isinstance(v, dict) else {}


# ---------------------------------------------------------------- 护甲纹理
def load_stage_textures(pck, kind):
    """按注册表拿某个护甲的三张阶段图 + 血量。

    优先读 `Registry/Armor/Config/<Kind>.res` 的 `stageAnimeTexturePaths`
    —— 那是原作真正使用的路径，连命名不规范的种类也能拿到。注册表里没有
    这个种类时退回 `Zombie<Kind>{1,2,3}.png` 的命名约定。
    """
    kind_dir = KIND_TEXTURE_ALIAS.get(kind, kind)
    paths, hp, pct = [], None, []
    e = pck.find('.godot/exported/gameplay/Registry/Armor/Config/%s.res' % kind)
    if e is not None:
        pr = ae.parse_res(pck.read(e))
        paths = [unq(p) for p in (pr.get('stageAnimeTexturePaths') or []) if p]
        hp = pr.get('damagePoint')
        pct = [float(x) for x in (pr.get('stagePersontage') or [])]
    if not paths:
        paths = [ARMOR_TEX_FMT % (kind_dir, kind_dir, n) for n in (1, 2, 3)]
    imgs = []
    for p in paths:
        im = ae.media_image(pck, p)
        if im is None:
            return None, hp, pct
        imgs.append(im)
    return imgs, hp, pct


def mean_abs_diff(a, b):
    """平均通道差（0..255）；尺寸不同直接判落选。"""
    if a.size != b.size:
        return 255.0
    d = ImageChops.difference(a.convert('RGBA'), b.convert('RGBA'))
    total = a.size[0] * a.size[1] * 4
    s = 0
    for ch in range(4):
        seg = d.histogram()[ch * 256:(ch + 1) * 256]
        s += sum(i * v for i, v in enumerate(seg))
    return s / float(total)


# ---------------------------------------------------------------- 画布求解
def solve_canvas(props, char, rects, pages, skip_media):
    """复现 export_character 的 (ox, oy, cw, ch)。

    必须逐项一致，否则渲染出来的像素和已有 body 条差半像素，叠上去头盔就
    跟着帧抖。调用方会拿 cw/ch 和 manifest 对账，不做「差不多就行」。
    """
    auto_drop, armor_map = ae.layer_masks(props, char)
    hidden_layers = set(ae.visual_default_hidden_layers(props, char))
    names = {unq(k): int(v) for k, v in dict_of(props.get('layerDictionary')).items()}
    front = {names[n] for n in FRONT_LAYER_RULES.get(char, ()) if n in names}
    drop = set(auto_drop) | hidden_layers | front
    bbox_drop = (drop - hidden_layers - (front & drop)) - set(armor_map.values())
    minx = miny = 1e18
    maxx = maxy = -1e18
    for f in range(int(props['frameMax'])):
        b = ae.slice_bbox(props, f, rects, pages, skip_media, drop_layers=bbox_drop)
        if b[0] >= 1e17:
            continue
        minx, maxx = min(minx, b[0]), max(maxx, b[2])
        miny, maxy = min(miny, b[1]), max(maxy, b[3])
    if minx >= 1e17:
        return None
    ox, oy = math.floor(minx), math.floor(miny)
    return ox, oy, max(1, int(math.ceil(maxx) - ox)), max(1, int(math.ceil(maxy) - oy))


def media_of_layer(props, layer_id, frames, pages):
    """反查某个图层在指定帧里用到的媒体 id（同层可能用多张）。"""
    out = set()
    for f in frames:
        for media_id, _page, lid, _order, _t, _a in ae.slice_iter(props, f, pages):
            if lid == layer_id and media_id >= 0:
                out.add(media_id)
    return out


# ---------------------------------------------------------------- 主流程
def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--pck', default=default_pck())
    ap.add_argument('--anime-out', type=Path, default=ANIME_OUT)
    ap.add_argument('--assets', type=Path, default=ASSETS)
    ap.add_argument('--out', type=Path,
                    default=Path(tempfile.gettempdir()) / 'pvz_head_armor')
    ap.add_argument('--header', type=Path, default=OVERRIDE_HEADER)
    ap.add_argument('--only', default='', help='逗号分隔的目录名，默认全扫')
    ap.add_argument('--write', action='store_true', help='写回正式资源 + 生成查表头')
    ap.add_argument('--geo-max-diff', type=float, default=40.0,
                    help='几何自检允许的平均通道差（默认 40，超过即跳过该目录）')
    a = ap.parse_args()

    if a.write and a.out.resolve() == a.assets.resolve():
        print('ERROR: --out 不能和 --assets 同一目录；--write 会自动写回 assets')
        return 2

    pck = Pck(a.pck)
    atlas = ae.Atlas(pck.read(pck.find(ae.DEFAULT_ATLAS)))
    global_atlas = ae.GlobalAtlasManifest(
        pck.read(pck.find(ae.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    import media_replace as M  # noqa: E402  （tools/ 下的同名模块）
    from ctex_dump import decode_ctex  # noqa: E402

    media_variants = M.scan(pck, ae.parse_res)
    media_cache = {}

    def override_for(folder, props):
        """换色变体的媒体替换（黑橄榄球等没有自己的 .res）。"""
        if folder not in media_variants:
            return {}
        if folder not in media_cache:
            media_cache[folder] = M.load_override_images(
                pck, media_variants[folder]['replace'], decode_ctex)
        md = {unq(k): int(v) for k, v in dict_of(props.get('mediaDictionary')).items()}
        return {md[n]: im for n, im in media_cache[folder].items() if n in md}

    want = {x.strip() for x in a.only.split(',') if x.strip()}
    candidates = []
    for vdir in sorted(p for p in a.anime_out.iterdir() if p.is_dir()):
        v = vdir.name
        if want and v not in want:
            continue
        mp = vdir / 'manifest.json'
        if not mp.is_file() or not (a.assets / v).is_dir():
            continue
        man = json.loads(mp.read_text(encoding='utf-8'))
        if not (man.get('plant_head_strips') or {}):
            continue  # 只处理「植物头已经独立成层」的变体
        candidates.append((v, man))

    print('[head-armor] 候选 %d 个目录' % len(candidates))
    report = {'dirs': {}, 'header': [], 'skipped': {}}
    total_png = 0

    for v, man in candidates:
        base = (man.get('decor') or {}).get('base') or v
        bman_p = a.anime_out / base / 'manifest.json'
        if not bman_p.is_file():
            report['skipped'][v] = 'base_no_manifest'
            continue
        bman = json.loads(bman_p.read_text(encoding='utf-8'))
        if (man['cell_w'], man['cell_h']) != (bman['cell_w'], bman['cell_h']):
            report['skipped'][v] = 'cell_mismatch'
            print('  [skip] %-34s cell 与基底不一致' % v)
            continue

        # 基底可能自己也没有 .res（ZombieFootballBlack 这类换色变体：
        # 复用 ZombieFootball 的时间线 + 按媒体名换图），这时要退到它的上游。
        res_char, over_char = base, None
        res = ae.find_char_res(pck, res_char)
        if res is None and base in media_variants:
            res_char = media_variants[base]['base']
            over_char = base
            res = ae.find_char_res(pck, res_char)
        if res is None:
            report['skipped'][v] = 'base_no_res'
            print('  [skip] %-34s 基底 %s 无 .res' % (v, base))
            continue
        if media_variants.get(v) and v != base:
            over_char = v          # 变体自己就是换色变体
        props = ae.parse_res(pck.read(res))
        _start, _count, rects, pages = global_atlas.resolve(props.get('animeFile'))
        skip_media = ae.detect_fill_media(atlas, rects, pages)

        # ---- 先看有没有头部护甲图层，没有就别去算画布（省下上百帧的包围盒）----
        ld = {unq(k): int(vv) for k, vv in dict_of(props.get('layerDictionary')).items()}
        cand_layers = {n: i for n, i in ld.items()
                       if any(h in n.lower() for h in LAYER_HINTS)}
        if not cand_layers:
            report['skipped'][v] = 'no_helmet_layer'
            continue

        over = override_for(over_char, props) if over_char else {}
        base_over = dict(over)
        for mid in (ae.visual_default_hidden_media(props)
                    if '/Zombie/' in res['path'] else set()):
            base_over[mid] = Image.new('RGBA', (1, 1))

        canvas = solve_canvas(props, res_char, rects, pages, skip_media)
        if canvas is None:
            report['skipped'][v] = 'no_canvas'
            continue
        ox, oy, cw, ch = canvas
        if (cw, ch) != (bman['cell_w'], bman['cell_h']):
            report['skipped'][v] = 'canvas_mismatch'
            print('  [skip] %-34s 画布 %dx%d != manifest %sx%s'
                  % (v, cw, ch, bman['cell_w'], bman['cell_h']))
            continue

        # ---- 选头部护甲图层 ----
        pick = None
        for name, lid in cand_layers.items():
            mids = media_of_layer(props, lid, [0, 1], pages)
            art = None
            for mid in sorted(mids):
                if mid in over:
                    art = over[mid]
                    break
            if art is None:
                for mid in sorted(mids):
                    fx, fy, fw, fh = rects[mid]
                    art = atlas.layer(pages[mid]).crop(
                        (int(fx), int(fy), int(fx + fw), int(fy + fh)))
                    break
            if art is None:
                continue
            for kind in HEAD_KINDS:
                texs, hp, pct = load_stage_textures(pck, kind)
                if not texs:
                    continue
                d = mean_abs_diff(art, texs[0])
                if d >= 254.0:
                    continue  # 尺寸都不对
                if pick is None or d < pick['diff']:
                    pick = {'diff': d, 'kind': kind, 'texs': texs, 'hp': hp,
                            'pct': pct, 'layer': name, 'lid': lid, 'mids': mids}
        if not pick:
            report['skipped'][v] = 'no_kind'
            print('  [skip] %-34s 选不出护甲种类' % v)
            continue

        kind, kind_low = pick['kind'], pick['kind'].lower()
        lids = {lid for n, lid in cand_layers.items()
                if n.lower() == pick['layer'].lower()
                or n.lower().startswith(pick['layer'].lower())}
        if not lids:
            lids = {pick['lid']}
        print('  [armor] %-34s base=%-22s kind=%-13s layer=%-30s diff=%.1f hp=%s'
              % (v, base, kind, pick['layer'], pick['diff'], pick['hp']))

        entry = {'base': base, 'kind': kind, 'layers': sorted(lids),
                 'hp': pick['hp'], 'stage_pct': pick['pct'],
                 'geo_diff': None, 'clips': {}}
        made = 0
        geo_bad = False

        for clip, rec in sorted((man.get('plant_head_strips') or {}).items()):
            ref = a.assets / v / ('%s_%s.png' % (v, clip))
            bclip = (bman.get('clips') or {}).get(clip)
            if not ref.is_file() or not bclip:
                continue
            frames = int(rec['frames'])
            f0 = int(bclip['frame0'])
            f1 = int(bclip['frame1'])
            frame_ids = list(range(f0, min(f0 + frames, f1 + 1)))
            if len(frame_ids) != frames:
                continue  # 基底 clip 帧数对不上，不猜

            # ---- 几何自检：同一画布重渲基底完整帧，与 anime_out 基底条比 ----
            if entry['geo_diff'] is None:
                probe = ae.raster_frame(props, atlas, f0, rects, pages,
                                        ox, oy, cw, ch, skip_media=skip_media,
                                        media_override=base_over)
                nref = a.anime_out / str(bclip['strip']).replace('\\', '/')
                if probe is not None and nref.is_file():
                    with Image.open(nref) as off:
                        off = off.convert('RGBA')
                        if off.width >= cw * frames and off.height == ch:
                            d = mean_abs_diff(probe, off.crop((0, 0, cw, ch)))
                            entry['geo_diff'] = round(d, 3)
                            if d > a.geo_max_diff:
                                geo_bad = True
                                print('    [geo] %s/%s 差 %.2f > %.0f，'
                                      '原点没复现，跳过该目录'
                                      % (v, clip, d, a.geo_max_diff))
            if geo_bad:
                break

            with Image.open(ref) as ref_im:
                fw, fh = ref_im.width // frames, ref_im.height

            for stage in (0, 1, 2):
                tex = pick['texs'][stage]
                mo = dict(base_over)
                applied = 0
                for mid in pick['mids']:
                    if mid < len(rects) and (int(round(rects[mid][2])),
                                             int(round(rects[mid][3]))) == tex.size:
                        mo[mid] = tex
                        applied += 1
                if not applied:
                    continue  # 阶段图和该层媒体尺寸不符，宁可不产
                ims = []
                for f in frame_ids:
                    im = ae.raster_frame(props, atlas, f, rects, pages,
                                         ox, oy, cw, ch, skip_media=skip_media,
                                         only_layers=lids, media_override=mo)
                    if im is None:
                        ims = []
                        break
                    ims.append(im)
                if not ims or not any(im.getbbox() for im in ims):
                    continue
                out = resize_strip(ae.make_strip(ims), frames, fw, fh)
                root = a.assets if a.write else a.out
                dst = root / v / ('%s_%s__armor_%s_stage%d.png'
                                  % (v, clip, kind_low, stage))
                dst.parent.mkdir(parents=True, exist_ok=True)
                out.save(dst)
                entry['clips'].setdefault(clip, {})['stage%d' % stage] = \
                    str(dst.relative_to(root)).replace('\\', '/')
                made += 1

        if made:
            total_png += made
            report['dirs'][v] = entry
            report['header'].append({'folder': v, 'kind': kind_low})
            print('    -> %d 张 / %d clip' % (made, len(entry['clips'])))
        else:
            report['skipped'][v] = 'nothing_baked'
            print('    -> 0 张')

    print('[head-armor] 共 %d 张，%d 个目录，跳过 %d'
          % (total_png, len(report['dirs']), len(report['skipped'])))
    if report['skipped']:
        print('[head-armor] 跳过明细: %s' % json.dumps(
            report['skipped'], ensure_ascii=False))

    rep_root = (ROOT / 'work/head_armor') if a.write else a.out
    rep_root.mkdir(parents=True, exist_ok=True)
    rep_path = rep_root / 'report.json'
    rep_path.write_text(json.dumps(report, ensure_ascii=False, indent=1),
                        encoding='utf-8')
    print('[head-armor] 报告 %s' % rep_path)

    if a.write and report['header']:
        write_header(a.header, report['header'])
    return 0


def write_header(path, rows):
    """生成 folder -> 头部护甲种类 的运行时查表。

    为什么不塞进 zombie_sprites_data.h：那张表是全量烘焙产物，加一列就得
    整表重烘（199 行 ZSPR + 上百个手工变体目录）。「这个目录有没有一层
    头部护甲」是纯增量信息，独立成一张小表，烘焙器完全不用动。
    """
    L = [
        '/* AUTO-GENERATED by tools/bake_head_armor_layers.py -- do not edit */',
        '#ifndef ZOMBIE_HEAD_ARMOR_H',
        '#define ZOMBIE_HEAD_ARMOR_H',
        '',
        '/* 头部护甲件（橄榄球盔 / 安全帽）的独立图层归属。',
        ' * 资源文件名：',
        ' *   <Folder>/<Folder>_<Clip>__armor_<kind>_stage<0|1|2>.png',
        ' * 与 body 条同 cell、同帧序，运行时按同一帧号叠加。',
        ' * 来源：各僵尸 ArmorData.fliterAllDictionary + Registry/Armor/Config。 */',
        'typedef struct {',
        '\tconst char *folder;',
        '\tconst char *kind;   /* helmet / blackhelmet / specialhelmet / hardhat */',
        '} ZHeadArmorEntry;',
        '',
        'static const ZHeadArmorEntry ZHEAD_ARMOR[] = {',
    ]
    for r in sorted(rows, key=lambda x: x['folder']):
        L.append('\t{ "%s", "%s" },' % (r['folder'], r['kind']))
    L += [
        '};',
        '#define ZHEAD_ARMOR_COUNT '
        '(int)(sizeof(ZHEAD_ARMOR) / sizeof(ZHEAD_ARMOR[0]))',
        '',
        '/* 没有头部护甲件时返回 NULL。',
        ' * 自带字符串比较：这张表会被不止一个编译单元包含，不能依赖调用方',
        ' * 先 include <string.h>（MSVC 也没有 __builtin_strcmp）。 */',
        'static inline const char *zombie_head_armor_kind(const char *folder) {',
        '\tif (!folder) return 0;',
        '\tfor (int i = 0; i < ZHEAD_ARMOR_COUNT; ++i) {',
        '\t\tconst char *a = folder, *b = ZHEAD_ARMOR[i].folder;',
        '\t\twhile (*a && *a == *b) { ++a; ++b; }',
        '\t\tif (!*a && !*b) return ZHEAD_ARMOR[i].kind;',
        '\t}',
        '\treturn 0;',
        '}',
        '',
        '#endif',
        '',
    ]
    Path(path).write_text('\n'.join(L), encoding='utf-8')
    print('[head-armor] 查表头 %s（%d 条）' % (path, len(rows)))


if __name__ == '__main__':
    sys.exit(main())
