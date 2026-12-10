#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_armor_split.py — 把僵尸自带的护甲件从 body 条里拆成独立图层。

为什么必须重烘
--------------
`anime_extract.ARMOR_LAYER_NAMES` 只认 `anim_cone / anim_bucket /
anim_screendoor / axe` 四个图层名。橄榄球盔（`zombie_football_helmet`）、
矿工安全帽（`Zombie_digger_hardhat`）、梯子（`Zombie_ladder_1`）都不在里面，
于是被当成普通装饰层，**直接烘进了 body 条**。后果是三件事一起做不到：

  * 打不爆 —— 没有各阶段图，扣血也不换形态；
  * 磁力菇吸不走 —— 运行时没有「这一层」可以关掉；
  * 打爆 / 吸走没有掉落精灵 —— 没有独立 PNG 可画到别处。

本脚本做两件事（同一套 canvas，保证逐像素对位）：
  1. 重烘 body 条：把这些护甲图层 drop 掉再栅格化，覆盖原来的 body PNG；
  2. 烘独立护甲条：`<V>_<clip>__armor_<kind>[_stageN].png`，
     stage0/1/2 用 `Registry/Armor/Config/<Kind>.res` 的
     `stageAnimeTexturePaths` 三张图逐个替换该层媒体。

权威映射不是猜的
----------------
每只僵尸一份 `ArmorData.res`，`fliterAllDictionary` 写明
「护甲种类 -> 图层名列表」，例如：

    ZombieFootballArmorData  Helmet       -> [zombie_football_helmet]
    ZombieDiggerArmorData    HardHat      -> [Zombie_digger_hardhat]
                             Pick         -> [Zombie_digger_pickaxe]
    ZombieLadderArmorData    Ladder       -> [Zombie_ladder_1]

一只僵尸可能有多件护甲（矿工 = 安全帽 + 镐）。本脚本**每只只拆一件**：
优先「有阶段图 + 图层还没被现有管线处理过」的那件，具体种类靠像素比对
（该层实际用的媒体图 vs 各候选 Kind 的 stage0）决定，不按目录名硬编码。

安全阀
------
* 先用同一 canvas、**不 drop 护甲**重渲首帧，和现有 body 条比；平均通道差
  超过 `--geo-max-diff` 就跳过该目录（说明原点没复现，继续写只会整体错位）。
* `--write` 才会覆盖正式资源，且先把原 body 条备份到
  `work/armor_split/backup/<folder>/`。
* 默认写临时目录，先看 `__armor_*` 图对不对再决定。

用法
  python tools/bake_armor_split.py                      # 试烘到临时目录
  python tools/bake_armor_split.py --only ZombieFootball,ZombieDigger
  python tools/bake_armor_split.py --write               # 落正式资源 + 表头
"""
from __future__ import annotations

import argparse
import json
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from PIL import Image  # noqa: E402

from pvztool.animation import anime_extract as ae  # noqa: E402
from pvztool.animation.bake_zombie_sprites import resize_strip  # noqa: E402
from pvztool.formats.pck_tool import Pck  # noqa: E402
from pvztool.paths import default_pck  # noqa: E402

# 复用 head-armor 工具的几何/选型辅助，避免两套口径
from bake_head_armor_layers import (  # noqa: E402
    dict_of, load_stage_textures, mean_abs_diff, solve_canvas, unq,
    FRONT_LAYER_RULES,
)

Image.MAX_IMAGE_PIXELS = None

ROOT = HERE.parent
ANIME_OUT = ROOT / 'work/anime_out'
ASSETS = ROOT / 'native/assets/game/zombies'
HEADER = ROOT / 'native/src/animation/zombie_head_armor.h'
BACKUP = ROOT / 'work/armor_split/backup'

# 现有管线（export_character 的 armor_map）已经处理过的图层名。
# 落到这些层上的护甲种类不用本脚本再拆，避免重复产两套图。
ALREADY_SPLIT_LAYERS = {'anim_cone', 'anim_bucket', 'anim_screendoor', 'axe'}

# 这些目录在 ArmorData 里确实有一条 Helmet，但拆层前后 body **逐像素相同**
# （2026-11-10 全量对账：6 个目录里只有这两个是真没动静的）。
# 说明那顶「盔」不是可拆的独立图层，而是 body 固有装饰的一部分；
# 强行写进 zombie_head_armor.h 的后果是运行时在装饰上再叠一层
# blackhelmet 美术（黑橄榄球盔 + 45 号），巨型僵尸变成双头盔。
# 所以显式排除，不烘、也不进表头。
NO_SEPARABLE_LAYER = {'ZombieGargantuar', 'ZombieGargantuarRedEyes'}


def unquote(v):
    return str(v).strip('"')


def armour_map_for(pck, folder, media_variants):
    """返回 (下面要用 .res 的角色名, 换色变体名, {kind: [layer name]})。

    变体（黑橄榄球等）自己没有 .res，动画复用本体、逐张换图，
    所以护甲定义要向 base 借。
    """
    def read(res_char):
        res = ae.find_char_res(pck, res_char)
        if res is None:
            return None
        tail = 'Asset/Anime/Character/Zombie/'
        p = res['path']
        i = p.find(tail)
        if i < 0:
            return None
        rel = p[i + len(tail):]
        parts = rel.split('/')
        if len(parts) < 3:
            return None
        # ArmorData 与角色 .res 不在同一棵导出树里：
        #   .godot/exported/adobe_animate/Asset/.../<Char>.res
        #   .godot/exported/gameplay/Asset/.../Armor/<Char>ArmorData.res
        data = ('%s%s/Armor/%sArmorData.res'
                % (tail, '/'.join(parts[:-1]), parts[-1][:-len('.res')]))
        e = pck.find('.godot/exported/gameplay/' + data)
        if e is None:
            return None
        pr = ae.parse_res(pck.read(e))
        fa = dict_of(pr.get('fliterAllDictionary')) or {}
        out = {}
        for k, layers in fa.items():
            lst = [unq(l) for l in (layers or []) if l]
            if lst:
                out[unq(k)] = lst
        return out or None

    direct = read(folder)
    if direct:
        return folder, None, direct
    mv = media_variants.get(folder)
    if mv:
        base = mv['base']
        got = read(base)
        if got:
            return base, folder, got
    # 退一步：去掉常见变体后缀再试，避免必须依赖 media_replace 扫描
    for suf in ('BlackWhiteEyes', 'WhiteEyes', 'Black', 'RedEyes', 'Ash',
                'Vehicle', 'Diamond', 'FB', 'Ice', 'Fire', 'Pult'):
        if folder.endswith(suf):
            got = read(folder[:-len(suf)])
            if got:
                return folder[:-len(suf)], folder, got
    return None


def layer_ids(props, names):
    d = {unq(k): int(v) for k, v in dict_of(props.get('layerDictionary')).items()}
    low = {k.lower(): v for k, v in d.items()}
    out = []
    for n in names:
        lid = d.get(n)
        if lid is None:
            lid = low.get(n.lower())
        if lid is not None:
            out.append(lid)
    return sorted(set(out))


def layer_art(props, atlas, rects, pages, lid, over):
    """该图层实际使用的第一张媒体图（换色变体优先用替换图）。"""
    mids = set()
    for f in range(min(int(props['frameMax']), 24)):
        for media_id, _p, l, _o, _t, _a in ae.slice_iter(props, f, pages):
            if l == lid and media_id >= 0:
                mids.add(media_id)
    for mid in sorted(mids):
        if mid in over:
            return over[mid], mids
        fx, fy, fw, fh = rects[mid]
        return atlas.layer(pages[mid]).crop(
            (int(fx), int(fy), int(fx + fw), int(fy + fh))), mids
    return None, mids


def pick_kind(pck, props, atlas, rects, pages, cand, over):
    """在候选护甲种类里选一个：先看有没有阶段图，再按 stage0 像素差最小。

    `cand` 的 value 是**图层名**（来自 fliterAllDictionary），这里转成 id 再取值。
    """
    best = None
    for kind, names in cand.items():
        texs, hp, pct = load_stage_textures(pck, kind)
        if not texs:
            continue
        ids = layer_ids(props, names)
        if not ids:
            continue
        art = None
        mids = set()
        for lid in ids:
            art, mids = layer_art(props, atlas, rects, pages, lid, over)
            if art is not None:
                break
        if art is None:
            continue
        d = mean_abs_diff(art, texs[0])
        if d >= 254.0:          # 尺寸都对不上
            continue
        if best is None or d < best['diff']:
            best = dict(diff=d, kind=kind, texs=texs, hp=hp, pct=pct,
                        lids=ids, mids=mids)
    return best


def base_drop_set(props, char):
    """复现 export_character 的 drop 集合（不额外 drop 护甲）。"""
    auto_drop, _armor_map = ae.layer_masks(props, char)
    hidden = set(ae.visual_default_hidden_layers(props, char))
    names = {unq(k): int(v) for k, v in dict_of(props.get('layerDictionary')).items()}
    front = {names[n] for n in FRONT_LAYER_RULES.get(char, ()) if n in names}
    return set(auto_drop) | hidden | front


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--pck', default=default_pck())
    ap.add_argument('--anime-out', type=Path, default=ANIME_OUT)
    ap.add_argument('--assets', type=Path, default=ASSETS)
    ap.add_argument('--out', type=Path,
                    default=Path(tempfile.gettempdir()) / 'pvz_armor_split')
    ap.add_argument('--header', type=Path, default=HEADER)
    ap.add_argument('--backup', type=Path, default=BACKUP)
    ap.add_argument('--only', default='', help='逗号分隔的目录名，默认全扫')
    ap.add_argument('--write', action='store_true', help='写回正式资源 + 生成表头')
    ap.add_argument('--no-body', action='store_true',
                    help='只烘护甲条，不重写 body（排障用）')
    ap.add_argument('--restore-body', action='store_true',
                    help='反向：按原始 drop 集合重出 body（不拆护甲），用于从误备份中恢复')
    ap.add_argument('--geo-max-diff', type=float, default=24.0,
                    help='几何自检允许的平均通道差（默认 24）')
    a = ap.parse_args()

    if a.write and a.out.resolve() == a.assets.resolve():
        print('ERROR: --out 不能与 --assets 相同；--write 会自己写回 assets')
        return 2

    pck = Pck(a.pck)
    atlas = ae.Atlas(pck.read(pck.find(ae.DEFAULT_ATLAS)))
    gmanifest = ae.GlobalAtlasManifest(
        pck.read(pck.find(ae.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    import media_replace as M  # noqa: E402
    from ctex_dump import decode_ctex  # noqa: E402

    media_variants = M.scan(pck, ae.parse_res)
    media_cache = {}

    def override_for(folder, props):
        if folder not in media_variants:
            return {}
        if folder not in media_cache:
            media_cache[folder] = M.load_override_images(
                pck, media_variants[folder]['replace'], decode_ctex)
        md = {unq(k): int(v) for k, v in dict_of(props.get('mediaDictionary')).items()}
        return {md[n]: im for n, im in media_cache[folder].items() if n in md}

    want = {x.strip() for x in a.only.split(',') if x.strip()}
    report = {'dirs': {}, 'skipped': {}, 'header': []}
    total_png = 0

    for vdir in sorted(p for p in a.anime_out.iterdir() if p.is_dir()):
        v = vdir.name
        if want and v not in want:
            continue
        mp_p = vdir / 'manifest.json'
        if not mp_p.is_file() or not (a.assets / v).is_dir():
            continue
        man = json.loads(mp_p.read_text(encoding='utf-8'))
        if not (man.get('clips') or {}):
            continue
        if v in NO_SEPARABLE_LAYER:
            report['skipped'][v] = 'no_separable_layer'
            continue

        got = armour_map_for(pck, v, media_variants)
        if not got:
            continue
        res_char, over_char, armap = got

        # 只留「现有管线没处理过」的护甲件
        cand = {}
        for kind, names in armap.items():
            if all(n in ALREADY_SPLIT_LAYERS for n in names):
                continue
            cand[kind] = names
        if not cand:
            continue

        res = ae.find_char_res(pck, res_char)
        if res is None:
            report['skipped'][v] = 'no_res'
            continue
        props = ae.parse_res(pck.read(res))
        _s, _c, rects, pages = gmanifest.resolve(props.get('animeFile'))
        skip_media = ae.detect_fill_media(atlas, rects, pages)
        over = override_for(over_char or v, props)
        base_over = dict(over)
        for mid in ae.visual_default_hidden_media(props):
            base_over[mid] = Image.new('RGBA', (1, 1))

        pick = pick_kind(pck, props, atlas, rects, pages, cand, over)
        if not pick:
            report['skipped'][v] = 'no_kind'
            print('  [skip] %-34s 选不出带阶段图的护甲种类' % v)
            continue

        canvas = solve_canvas(props, res_char, rects, pages, skip_media)
        if canvas is None:
            report['skipped'][v] = 'no_canvas'
            continue
        ox, oy, cw, ch = canvas
        if (cw, ch) != (man['cell_w'], man['cell_h']):
            report['skipped'][v] = 'canvas_mismatch'
            print('  [skip] %-34s 画布 %dx%d != manifest %sx%s'
                  % (v, cw, ch, man['cell_w'], man['cell_h']))
            continue

        drop = base_drop_set(props, res_char)
        lids = set(pick['lids'])
        if a.restore_body:
            # 只重建 body：用原始 drop 集合（不 drop 护甲层），f w/fh 沿用现有条，
            # 因此与 bake_zombie_sprites 的产物等价。
            fixed = 0
            for clip, rec in sorted((man.get('clips') or {}).items()):
                f0, f1 = int(rec['frame0']), int(rec['frame1'])
                frames = f1 - f0 + 1
                if frames <= 0 or not rec.get('strip'):
                    continue
                dst = a.assets / v / Path(str(rec['strip'])).name
                if not dst.is_file():
                    continue
                with Image.open(dst) as im:
                    fw, fh = im.width // frames, im.height
                ims = []
                for f in range(f0, f1 + 1):
                    im = ae.raster_frame(props, atlas, f, rects, pages, ox, oy,
                                         cw, ch, skip_media=skip_media,
                                         drop_layers=drop, media_override=base_over)
                    if im is None:
                        ims = []
                        break
                    ims.append(im)
                if not ims:
                    continue
                # 恢复模式不备份：此刻磁盘上是「拆过的」，备份它没有意义。
                # 恢复完再跑 --write 时才会把真正的原始 body 存进 backup。
                resize_strip(ae.make_strip(ims), frames, fw, fh).save(dst)
                fixed += 1
            print('  [restore] %-30s %d 条 body' % (v, fixed))
            report['dirs'][v] = {'kind': pick['kind'].lower(), 'restored': fixed}
            total_png += fixed
            continue
        kind_low = pick['kind'].lower()
        print('  [armor] %-30s kind=%-12s layer_ids=%s diff=%.1f hp=%s'
              % (v, pick['kind'], sorted(lids), pick['diff'], pick['hp']))

        entry = {'kind': kind_low, 'base': res_char, 'clips': {},
                 'geo_diff': None}
        made = 0

        for clip, rec in sorted((man.get('clips') or {}).items()):
            f0 = int(rec['frame0'])
            f1 = int(rec['frame1'])
            frames = f1 - f0 + 1
            if frames <= 0 or not rec.get('strip'):
                continue
            body_src = a.anime_out / str(rec['strip']).replace('\\', '/')
            body_dst = a.assets / v / Path(str(rec['strip'])).name
            if not body_src.is_file():
                continue
            ref = body_dst if body_dst.is_file() else body_src
            with Image.open(ref) as im:
                fw = im.width // frames
                fh = im.height
            if fw <= 0:
                continue

            # ---- 几何自检：同一 canvas、不 drop 护甲，重渲首帧比现有 body ----
            # 注意：正式 body 条是按 physique 缩放过的（高度 217/216/169…，
            # 不等于 cell_h），所以必须走同一条 resize_strip 再比，直接拿
            # cw×ch 的原始栅格去比会得到 255（尺寸不同）。
            # 重复跑时 body 已经是「去掉护甲」的版本，拿它比会整目录失败。
            # 所以几何自检优先用备份（= 原始 body），保证 --write 幂等。
            geo_ref = a.backup / v / body_dst.name
            if not geo_ref.is_file():
                geo_ref = body_dst
            if entry['geo_diff'] is None and geo_ref.is_file():
                probe_frames = []
                for f in range(f0, f1 + 1):
                    im = ae.raster_frame(props, atlas, f, rects, pages, ox, oy,
                                         cw, ch, skip_media=skip_media,
                                         drop_layers=drop, media_override=base_over)
                    if im is None:
                        probe_frames = []
                        break
                    probe_frames.append(im)
                if probe_frames:
                    probe = resize_strip(ae.make_strip(probe_frames),
                                         frames, fw, fh)
                    with Image.open(geo_ref) as off:
                        off = off.convert('RGBA')
                        if off.width >= fw and off.height == fh:
                            d = mean_abs_diff(probe.crop((0, 0, fw, fh)),
                                              off.crop((0, 0, fw, fh)))
                            entry['geo_diff'] = round(d, 3)
                            if d > a.geo_max_diff:
                                print('    [geo] %s/%s 差 %.2f > %.0f，跳过该目录'
                                      % (v, clip, d, a.geo_max_diff))
                                entry['geo_failed'] = True
            if entry.get('geo_failed'):
                break

            # ---- 1) body：drop 掉护甲层后重烘 ----
            if not a.no_body:
                ims = []
                for f in range(f0, f1 + 1):
                    im = ae.raster_frame(props, atlas, f, rects, pages, ox, oy,
                                         cw, ch, skip_media=skip_media,
                                         drop_layers=drop | lids,
                                         media_override=base_over)
                    if im is None:
                        ims = []
                        break
                    ims.append(im)
                if ims:
                    out = resize_strip(ae.make_strip(ims), frames, fw, fh)
                    root = a.assets if a.write else a.out
                    dst = root / v / body_dst.name
                    dst.parent.mkdir(parents=True, exist_ok=True)
                    # 备份必须在覆盖之前 —— 早期版本写在 save 之后，
                    # 等于把「已经拆过护甲的新图」当原始备份存下来，
                    # 之后 restore 是空操作、真原始 body 就永久丢了。
                    if a.write and body_dst.is_file():
                        bak = a.backup / v / body_dst.name
                        if not bak.is_file():
                            bak.parent.mkdir(parents=True, exist_ok=True)
                            shutil.copy2(body_dst, bak)
                    out.save(dst)

            # ---- 2) 护甲条：stage0/1/2 ----
            # 有的护甲只配了两张阶段图（HatFarmer）。运行时 stage 只会是 0/1/2，
            # 缺哪一档就会退回无后缀那条（不存在）→ 护甲整层消失。所以这里
            # 把缺的阶段用最后一张补齐，保证三个后缀都在。
            texs = [t for t in pick['texs'] if t is not None]
            if not texs:
                continue
            staged_texs = [texs[min(i, len(texs) - 1)] for i in range(3)]
            for stage, tex in enumerate(staged_texs):
                mo = dict(base_over)
                applied = 0
                for mid in pick['mids']:
                    if mid < len(rects) and (
                            int(round(rects[mid][2])), int(round(rects[mid][3]))
                    ) == tex.size:
                        mo[mid] = tex
                        applied += 1
                if not applied:
                    continue
                ims = []
                for f in range(f0, f1 + 1):
                    im = ae.raster_frame(props, atlas, f, rects, pages, ox, oy,
                                         cw, ch, skip_media=skip_media,
                                         only_layers=lids, media_override=mo)
                    if im is None:
                        ims = []
                        break
                    ims.append(im)
                if not ims or not any(im.getbbox() for im in ims):
                    continue
                out = resize_strip(ae.make_strip(ims), frames, fw, fh)
                root = a.assets if a.write else a.out
                name = '%s_%s__armor_%s_stage%d.png' % (v, clip, kind_low, stage)
                dst = root / v / name
                dst.parent.mkdir(parents=True, exist_ok=True)
                out.save(dst)
                entry['clips'].setdefault(clip, {})['stage%d' % stage] = name
                made += 1

        if made:
            total_png += made
            report['dirs'][v] = entry
            report['header'].append({'folder': v, 'kind': kind_low})
            print('    -> %d 张 / %d clip' % (made, len(entry['clips'])))
        else:
            report['skipped'][v] = 'nothing_baked'

    print('[armor-split] 共 %d 张，%d 个目录，跳过 %d'
          % (total_png, len(report['dirs']), len(report['skipped'])))
    if report['skipped']:
        print('[armor-split] 跳过: %s'
              % json.dumps(report['skipped'], ensure_ascii=False))

    rep_root = (ROOT / 'work/armor_split') if a.write else a.out
    rep_root.mkdir(parents=True, exist_ok=True)
    (rep_root / 'report.json').write_text(
        json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')
    print('[armor-split] 报告 %s' % (rep_root / 'report.json'))

    if a.write and report['header'] and not a.restore_body:
        write_header(a.header, report['header'])
    return 0


def write_header(path, rows):
    """生成 folder -> 护甲种类 的运行时查表（沿用 zombie_head_armor.h 的接口）。

    **必须与已有条目合并**：植物头变体（ZombieFootballFumeShroom 这类）的护甲
    是旧的 bake_head_armor_layers.py 烘的，它们的 manifest 没有 `clips`，
    本脚本跳过它们；若直接覆盖表头，这些变体的护甲层会在运行时消失。
    """
    merged = {}
    p = Path(path)
    if p.is_file():
        import re
        for m in re.finditer(r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}',
                             p.read_text(encoding='utf-8')):
            merged[m.group(1)] = m.group(2)
    for r in rows:
        merged[r['folder']] = r['kind']

    L = [
        '/* AUTO-GENERATED by tools/bake_armor_split.py -- do not edit */',
        '#ifndef ZOMBIE_HEAD_ARMOR_H',
        '#define ZOMBIE_HEAD_ARMOR_H',
        '',
        '/* 僵尸自带护甲件的独立图层归属（头部护甲 + 梯子 / 车斗 / 报纸等）。',
        ' * 资源文件名：',
        ' *   <Folder>/<Folder>_<Clip>__armor_<kind>_stage<0|1|2>.png',
        ' * 与 body 条同 cell、同帧序，运行时按同一帧号叠加。',
        ' * 来源：各僵尸 ArmorData.fliterAllDictionary + Registry/Armor/Config。',
        ' *',
        ' * 两个烘焙器共用本表：',
        ' *   bake_head_armor_layers.py  植物头变体（compose 产物）',
        ' *   bake_armor_split.py        本体：拆层 + 重烘 body',
        ' * 所以新增条目要合并写，不能整表覆盖。 */',
        'typedef struct {',
        '\tconst char *folder;',
        '\tconst char *kind;   /* helmet / blackhelmet / specialhelmet / cathelmet',
        '\t                       helmetep / helmetmagnet / helmetportal / helmetnano',
        '\t                       helmetdiamond / gargantuargdhelmet / hardhat',
        '\t                       workerhardhat / ladder / barrow / paper / target',
        '\t                       hat / hatfarmer / hatgold / chess */',
        '} ZHeadArmorEntry;',
        '',
        'static const ZHeadArmorEntry ZHEAD_ARMOR[] = {',
    ]
    for folder in sorted(merged):
        L.append('\t{ "%s", "%s" },' % (folder, merged[folder]))
    L += [
        '};',
        '#define ZHEAD_ARMOR_COUNT '
        '(int)(sizeof(ZHEAD_ARMOR) / sizeof(ZHEAD_ARMOR[0]))',
        '',
        '/* 没有独立护甲件时返回 NULL。',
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
    p.write_text('\n'.join(L), encoding='utf-8')
    print('[armor-split] 查表头 %s（新增 %d 条，合计 %d 条）'
          % (path, len(rows), len(merged)))


if __name__ == '__main__':
    sys.exit(main())
