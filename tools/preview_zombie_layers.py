#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""preview_zombie_layers.py — 按「权威层序」出护具 × 鸭子 / 摇旗 × 鸭子总览。

只用来审阅层序与组件开关，**不写游戏资源**。默认全部输出到系统临时目录。

层序（从后往前，见 docs/僵尸组件渲染层次.md）：
    ZombieFlagpole -> body -> mustache -> water(泳圈) -> arm_front(外侧右手)
    -> 护甲/铁门本体 -> 前景手(拿门的手)
用户明确要求：鸭子要在铁门后面、拿门的手要在画面最前；泳圈僵尸的右手
要压在鸭子上；摇旗 + 铁门即便原作没有正式类型，也必须渲染正确——只画
拿门的右手(26)，不画拿门的左臂(5/25)。旧样张把 water 叠在整套组合之后，
导致鸭子盖住门；本工具不会再犯。

另外输出「护甲破损四阶段」总览与局部放大，完整展示 stage0/1/2 的形变。

用法：
  python tools/preview_zombie_layers.py
  python tools/preview_zombie_layers.py --out D:/tmp --frame 5
"""
from __future__ import annotations

import argparse
import math
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from PIL import Image, ImageDraw, ImageFont

from pvztool.animation import anime_extract as ae
from pvztool.paths import ROOT, default_pck
from pvztool.formats.pck_tool import Pck

Image.MAX_IMAGE_PIXELS = None

ASSETS = os.path.join(ROOT, 'native', 'assets', 'game', 'zombies')
FW, TARGET = 140, 125
FONT = 'C:/Windows/Fonts/msyh.ttc'


def font(sz):
    if os.path.isfile(FONT):
        try:
            return ImageFont.truetype(FONT, sz)
        except OSError:
            pass
    return ImageFont.load_default()


def over(base, layer):
    if layer is None:
        return base
    out = base.copy()
    out.alpha_composite(layer)
    return out


def official(folder, clip, suffix=''):
    p = os.path.join(ASSETS, folder, '%s_%s%s.png' % (folder, clip, suffix))
    if not os.path.isfile(p):
        return None
    return Image.open(p).convert('RGBA')


class Renderer:
    """所有层在同一 canvas 上栅格化，再统一缩放到正式 cell 规格。"""

    def __init__(self, pck, char='ZombieNormal'):
        mraw = pck.read(pck.find(ae.DEFAULT_MANIFEST)).decode('utf-8', 'replace')
        self.mo = ae.GlobalAtlasManifest(mraw)
        self.res = ae.find_char_res(pck, char)
        if not self.res:
            raise RuntimeError('no .res for ' + char)
        self.props = ae.parse_res(pck.read(self.res))
        self.clips = ae.get_clips(self.props)
        _, _, self.rects, self.pages = self.mo.resolve(self.props.get('animeFile'))
        self.atlas = ae.Atlas(pck.read(pck.find(ae.DEFAULT_ATLAS)))
        self.skip = ae.detect_fill_media(self.atlas, self.rects, self.pages)

        ld = self.props.get('layerDictionary')
        ld = ld.get('__dict__', ld) if isinstance(ld, dict) else ld
        self.ld = {str(k).strip('"'): int(v) for k, v in ld.items()}
        self.auto_drop, self.armor_map = ae.layer_masks(self.props, char)
        self.hidden_media = ae.visual_default_hidden_media(self.props)
        self.base_override = {m: Image.new('RGBA', (1, 1)) for m in self.hidden_media}
        md = self.props.get('mediaDictionary')
        md = md.get('__dict__', md) if isinstance(md, dict) else md
        self.md = {str(k).strip('"'): int(v) for k, v in (md or {}).items()}
        self.mustache_media = {self.md[k] for k in ('Zombie_mustache1.png',)
                               if k in self.md}
        self.clean_override = {k: v for k, v in self.base_override.items()
                               if k not in self.mustache_media}
        self.flag = ae.load_overlay(pck, self.atlas, self.mo,
                                    'ZombieFlagpole', 'Idle')
        gross = Image.open(os.path.join(ROOT, 'native', 'assets', 'game',
                                        'ZombieHeadGrossout.png')).convert('RGBA')
        self.gross_override = dict(self.base_override)
        head_mid = self.md.get('Zombie_head.png')
        if head_mid is not None:
            self.gross_override[head_mid] = gross

        # canvas 与 bake_zombie_layers.py 同源
        hidden = ae.visual_default_hidden_layers(self.props, 'ZombieNormal')
        drop = set(self.auto_drop) | hidden
        bb = drop - set(self.armor_map.values())
        minx = miny = 1e18
        maxx = maxy = -1e18
        for f in range(int(self.props['frameMax'])):
            b = ae.slice_bbox(self.props, f, self.rects, self.pages,
                              self.skip, drop_layers=bb)
            if b[0] >= 1e17:
                continue
            minx, maxx = min(minx, b[0]), max(maxx, b[2])
            miny, maxy = min(miny, b[1]), max(maxy, b[3])
        self.ox, self.oy = math.floor(minx), math.floor(miny)
        self.cw = int(math.ceil(maxx) - self.ox)
        self.ch = int(math.ceil(maxy) - self.oy)

    def ids(self, *names):
        return {self.ld[n] for n in names if n in self.ld}

    def frame(self, f, drop_layers=None, only_layers=None, media_override=None):
        img = ae.raster_frame(self.props, self.atlas, f, self.rects, self.pages,
                              self.ox, self.oy, self.cw, self.ch,
                              skip_media=self.skip, drop_layers=drop_layers,
                              only_layers=only_layers,
                              media_override=media_override or self.base_override)
        if img is None:
            return None
        return img.resize((FW, TARGET), Image.LANCZOS)

    def flagpole(self, f, clip_first):
        if not self.flag:
            return None
        of = ae.overlay_frame_at(self.flag, f - clip_first,
                                 float(self.props.get('frameRate', 12.0)))
        img = ae.raster_frame(self.flag['props'], self.atlas,
                              self.flag['frame0'] + of, self.flag['rects'],
                              self.flag['pages'], self.ox, self.oy,
                              self.cw, self.ch, self.flag['skip'])
        return img.resize((FW, TARGET), Image.LANCZOS) if img else None


def build_sheet(rows, title, path, scale=3):
    """rows: [(行标题, [(列标题, img), ...]), ...]"""
    cols = max(len(r[1]) for r in rows)
    w, h = FW * scale, TARGET * scale
    label = 56
    sheet = Image.new('RGB', (cols * w, len(rows) * (h + label) + 34),
                      (248, 248, 248))
    d = ImageDraw.Draw(sheet)
    d.text((8, 6), title, fill=(20, 20, 20), font=font(16))
    for ri, (rlabel, cells) in enumerate(rows):
        y0 = 34 + ri * (h + label)
        for ci, (clabel, img) in enumerate(cells):
            x0 = ci * w
            d.text((x0 + 5, y0 + 2), clabel, fill=(20, 20, 20), font=font(14))
            if ri == 0:
                d.text((x0 + 5, y0 + 22), rlabel,
                       fill=(120, 120, 120), font=font(12))
            panel = Image.new('RGBA', (FW, TARGET), (255, 255, 255, 255))
            if img:
                panel.alpha_composite(img)
            sheet.paste(panel.resize((w, h), Image.LANCZOS).convert('RGB'),
                        (x0, y0 + label))
    sheet.save(path)
    print('[sheet]', path)


def build_compare(groups, title, path, scale=4, label_w=176):
    """groups: [(组标题, [(列标题, img), ...]), ...]，一行一组，左右对照。"""
    cols = max(len(g[1]) for g in groups)
    w, h = FW * scale, TARGET * scale
    head = 46
    sheet = Image.new('RGB', (label_w + cols * w,
                              len(groups) * (h + head) + 36), (248, 248, 248))
    d = ImageDraw.Draw(sheet)
    d.text((8, 6), title, fill=(20, 20, 20), font=font(17))
    for gi, (glabel, cells) in enumerate(groups):
        y0 = 36 + gi * (h + head)
        d.text((8, y0 + 10), glabel, fill=(20, 20, 20), font=font(15))
        d.text((8, y0 + 32), '旧 → 新', fill=(140, 140, 140), font=font(12))
        for ci, (clabel, img) in enumerate(cells):
            x0 = label_w + ci * w
            d.text((x0 + 6, y0 + 4), clabel,
                   fill=(170, 40, 40) if ci == 0 else (20, 110, 50), font=font(15))
            panel = Image.new('RGBA', (FW, TARGET), (255, 255, 255, 255))
            if img:
                panel.alpha_composite(img)
            sheet.paste(panel.resize((w, h), Image.LANCZOS).convert('RGB'),
                        (x0, y0 + head))
    sheet.save(path)
    print('[compare]', path)


def build_stack(steps, title, path, scale=4):
    """steps: [(标题, img), ...] 横排展示逐层叠加过程（从后往前）。"""
    w, h = FW * scale, TARGET * scale
    head = 62
    sheet = Image.new('RGB', (len(steps) * w, h + head + 36), (248, 248, 248))
    d = ImageDraw.Draw(sheet)
    d.text((8, 6), title, fill=(20, 20, 20), font=font(17))
    for i, (label, img) in enumerate(steps):
        x0 = i * w
        d.text((x0 + 6, 36), label, fill=(20, 20, 20), font=font(15))
        d.text((x0 + 6, 36 + 22), '第 %d 步' % (i + 1),
               fill=(140, 140, 140), font=font(12))
        panel = Image.new('RGBA', (FW, TARGET), (255, 255, 255, 255))
        if img:
            panel.alpha_composite(img)
        sheet.paste(panel.resize((w, h), Image.LANCZOS).convert('RGB'),
                    (x0, head + 36))
    sheet.save(path)
    print('[stack]', path)


def stage_cell(folder, clip, kind, stage, frame):
    """取正式护甲条带的单帧。stage=None 是无后缀的「完整」回退条带。"""
    suffix = '__armor_%s' % kind
    if stage is not None:
        suffix += '_stage%d' % stage
    im = official(folder, clip, suffix)
    if im is None:
        return None
    return im.crop((frame * FW, 0, (frame + 1) * FW, TARGET))


def build_stage_sheets(a, body_normal, body_flag, make):
    """护甲破损四阶段总览：cone / bucket × 普通 / 摇旗 × 陆地 / 鸭子。

    不用离线重渲染，直接读正式 stage 条带叠在 body 上——预览与游戏内
    用的是同一批 PNG，避免「预览好看、游戏里没有」。
    """
    states = [
        ('完整(无后缀·回退)', None),
        ('stage0  HP>2/3', 0),
        ('stage1  1/3~2/3', 1),
        ('stage2  HP<=1/3', 2),
    ]
    bodies = [
        ('普通 · 路障', 'ZombieNormal', 'cone', body_normal),
        ('普通 · 铁桶', 'ZombieNormal', 'bucket', body_normal),
        ('摇旗 · 路障', 'ZombieFlag', 'cone', body_flag),
        ('摇旗 · 铁桶', 'ZombieFlag', 'bucket', body_flag),
    ]
    rows = []
    missing = []
    for label, folder, kind, body in bodies:
        for duck, mode in ((False, '陆地'), (True, '鸭子')):
            cells = []
            for sname, stage in states:
                arm = stage_cell(folder, 'Walk1', kind, stage, a.frame)
                if arm is None:
                    missing.append('%s/%s/%s' % (folder, kind, sname))
                cells.append((sname, over(make(body, duck=duck), arm)))
            rows.append(('%s · %s' % (label, mode), cells))
    if missing:
        print('[stage] 缺少正式资源: %s' % ', '.join(missing))
    build_sheet(rows,
                '护甲破损四阶段（完整 / stage0 / stage1 / stage2；阈值 0.666 / 0.333）',
                os.path.join(a.out, 'pvz_armor_stages.png'), scale=2)

    # 只看护甲本身的形变，避免身体/泳圈干扰判断。
    zoom = []
    for kind in ('cone', 'bucket'):
        for sname, stage in states:
            arm = stage_cell('ZombieNormal', 'Walk1', kind, stage, a.frame)
            zoom.append(('%s %s' % (kind, sname),
                         arm.crop((50, 0, 112, 62)) if arm else None))
    w, h = 62 * 7, 62 * 7
    sheet = Image.new('RGB', (len(zoom) * w, h + 58), (248, 248, 248))
    d = ImageDraw.Draw(sheet)
    d.text((8, 6), '护甲局部放大：四个阶段的形变（Walk1 frame %d）' % a.frame,
           fill=(20, 20, 20), font=font(17))
    for i, (label, crop) in enumerate(zoom):
        x0 = i * w
        d.text((x0 + 6, 32), label, fill=(20, 20, 20), font=font(14))
        panel = Image.new('RGBA', (62, 62), (255, 255, 255, 255))
        if crop:
            panel.alpha_composite(crop)
        sheet.paste(panel.resize((w, h), Image.LANCZOS).convert('RGB'), (x0, 58))
    q = os.path.join(a.out, 'pvz_armor_stage_detail.png')
    sheet.save(q)
    print('[stage]', q)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--pck', default=default_pck())
    ap.add_argument('--out', default=os.path.join(tempfile.gettempdir(),
                                                  'pvz_zombie_layers'))
    ap.add_argument('--frame', type=int, default=2)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)

    pck = Pck(a.pck)
    r = Renderer(pck)
    f0, _ = r.clips['Walk1']
    f = f0 + a.frame

    # -- 层：单独栅格化，同 cell ------------------------------------------
    L = {
        'cone': r.ids('anim_cone'),
        'bucket': r.ids('anim_bucket'),
        'door': r.ids('anim_screendoor'),
        'water': r.ids('Zombie_duckytube', 'Zombie_whitewater', 'Zombie_whitewater2'),
        # v139：外侧右手 27/28/30 的 drawOrder 大于泳圈 15/16，必须画在
        # water 之后，否则整条带叠加会把鸭子盖在手上。
        'arm_front': r.ids('Zombie_outerarm_hand', 'Zombie_outerarm_upper',
                           'Zombie_outerarm_lower'),
        'front': r.ids('Zombie_innerarm_screendoor_hand',
                       'Zombie_outerarm_screendoor'),
        # v140 预留组合「摇旗 + 铁门」：只补右手 26；拿门的左臂 5/25
        # 由 body 掩码关掉，绝不绘制，也不会残留一截棕色袖子。
        'front_right': r.ids('Zombie_outerarm_screendoor'),
        'mustache': r.ids('Zombie_mustache'),
    }
    LEFT_DOOR_ARM = r.ids('Zombie_innerarm_screendoor',
                          'Zombie_innerarm_screendoor_hand')
    layer = {}
    for k, ids in L.items():
        ov = r.clean_override if k == 'mustache' else r.base_override
        layer[k] = r.frame(f, only_layers=ids, media_override=ov)
    # 破损护甲用正式 stage 条带（媒体替换，离线重渲染成本高）。
    # v139：铁桶同样有 stage0/1/2，之前总览只出了路障破损，用户看不到
    # 铁桶的破损表现。两种护具都补上 stage2（最破损）。
    broken_map = {}
    for kind in ('cone', 'bucket'):
        im = official('ZombieNormal', 'Walk1', '__armor_%s_stage2' % kind)
        if im:
            broken_map[kind] = im.crop(
                (a.frame * FW, 0, (a.frame + 1) * FW, TARGET))

    # -- 三种 body --------------------------------------------------------
    mustache_id = r.ids('Zombie_mustache')
    normal_drop = set(r.auto_drop) | mustache_id | set(
        ae.visual_default_hidden_layers(r.props, 'ZombieNormal'))
    flag_drop = set(r.auto_drop) | mustache_id | set(
        ae.visual_default_hidden_layers(r.props, 'ZombieFlag'))
    door_drop = set(r.auto_drop) | mustache_id | set(
        ae.visual_default_hidden_layers(r.props, 'ZombieNormalScreendoor')) | L['front']

    # v139：ZombieFlagpole 是背景子精灵，旗帜层次低于脑袋与护具。
    # 以前 over(body, pole) 把旗子压在身体前面，改成 over(pole, body)。
    pole = r.flagpole(f, f0)
    body_normal = r.frame(f, drop_layers=normal_drop)
    body_flag = over(pole, r.frame(f, drop_layers=flag_drop))
    body_door = r.frame(f, drop_layers=door_drop)
    # v140：摇旗 + 铁门专用 body。左臂 5/25 与右手 26 都从 body 抽走，
    # 只保留握旗杆的手(4)；26 稍后在门板之后作为前景手单独补画。
    flag_door_drop = flag_drop | LEFT_DOOR_ARM | L['front_right']
    body_flag_door = over(pole, r.frame(f, drop_layers=flag_door_drop))
    body_gross = r.frame(f, drop_layers=normal_drop,
                         media_override=r.gross_override)
    body_flag_gross = over(pole, r.frame(f, drop_layers=flag_drop,
                                         media_override=r.gross_override))

    def make(body, armor=None, gross=None, mus=False, duck=False, door=False,
             flag=False):
        img = (gross if gross is not None else body).copy()
        # 层序：mustache -> water -> 外侧右手 -> 护甲/门 -> 前景手
        if mus:
            img = over(img, layer['mustache'])
        if duck:
            img = over(img, layer['water'])
            img = over(img, layer['arm_front'])   # 右手压在鸭子泳圈上
        if door:
            img = over(img, layer['door'])
            # v140：摇旗 + 铁门仍要画「拿门的右手」(26)，只是不能画左臂
            # 5/25（已在举旗杆）；前两版分别错在「两只都画」和「一只都不画」。
            img = over(img, layer['front_right'] if flag else layer['front'])
        elif armor:
            img = over(img, layer[armor])
        return img

    # -- 总览 1：普通护具 × 鸭子 ------------------------------------------
    specs = [
        ('普通',           dict()),
        ('路障 cone',      dict(armor='cone')),
        ('路障 破损',      dict(armor='cone', broken='cone')),
        ('铁桶 bucket',    dict(armor='bucket')),
        ('铁桶 破损',      dict(armor='bucket', broken='bucket')),
        ('铁门 shield',    dict(door=True)),
        ('厌恶脸+路障',    dict(armor='cone', gross=True)),
        ('胡子+铁桶',      dict(armor='bucket', mus=True)),
    ]
    rows = []
    for rlabel, duck in (('陆地形态', False), ('水面 / 鸭子形态', True)):
        cells = []
        for label, kw in specs:
            kw = dict(kw)
            bk = kw.pop('broken', None)
            if kw.pop('gross', False):
                kw['gross'] = body_gross
            if bk:
                kw.pop('armor', None)
            body = body_door if kw.get('door') else body_normal
            img = make(body, duck=duck, **kw)
            if bk and bk in broken_map:
                img = over(img, broken_map[bk])
            cells.append((label, img))
        rows.append((rlabel, cells))
    build_sheet(rows,
                '护具 × 鸭子 层序（body -> mustache -> water -> 门 -> 前景手）',
                os.path.join(a.out, 'pvz_armor_water_overview.png'))

    # -- 总览 2：摇旗 × 鸭子 ----------------------------------------------
    specs2 = [
        ('摇旗',            dict()),
        ('摇旗 路障',       dict(armor='cone')),
        ('摇旗 路障破损',   dict(armor='cone', broken='cone')),
        ('摇旗 铁桶',       dict(armor='bucket')),
        ('摇旗 铁桶破损',   dict(armor='bucket', broken='bucket')),
        ('摇旗 铁门',       dict(door=True)),
        ('摇旗 厌恶脸',     dict(gross=True)),
        ('摇旗 胡子',       dict(mus=True)),
    ]
    rows2 = []
    for rlabel, duck in (('陆地形态（修正左手）', False), ('水面 / 鸭子形态', True)):
        cells = []
        for label, kw in specs2:
            kw = dict(kw)
            bk = kw.pop('broken', None)
            if kw.pop('gross', False):
                kw['gross'] = body_flag_gross
            if bk:
                kw.pop('armor', None)
            kw['flag'] = True               # 摇旗 + 铁门不补拿门的手
            body = body_flag_door if kw.get('door') else body_flag
            img = make(body, duck=duck, **kw)
            if bk and bk in broken_map:
                img = over(img, broken_map[bk])
            cells.append((label, img))
        rows2.append((rlabel, cells))
    build_sheet(rows2,
                '摇旗 × 鸭子 层序（摇旗左手举旗杆；摇旗铁门只留右手 26；鸭子被门挡住）',
                os.path.join(a.out, 'pvz_flag_overview.png'))

    # -- 总览 3：修正前 / 修正后 逐组对照 ------------------------------------
    # v138 之前摇旗把 RaisedArms 全关、LoweredArms 全开，正好配反。
    legacy_hidden = r.ids('Zombie_innerarm_screendoor',
                          'Zombie_innerarm_screendoor_hand',
                          'Zombie_outerarm_screendoor')
    legacy_flag_drop = set(r.auto_drop) | mustache_id | legacy_hidden
    body_flag_legacy = over(r.frame(f, drop_layers=legacy_flag_drop),
                            r.flagpole(f, f0))

    # 旧铁门：拿门的手留在 body 里被门板盖住；water 又叠在整套组合最后。
    door_drop_legacy = set(r.auto_drop) | mustache_id | set(
        ae.visual_default_hidden_layers(r.props, 'ZombieNormalScreendoor'))
    body_door_legacy = r.frame(f, drop_layers=door_drop_legacy)
    legacy_door = over(body_door_legacy, layer['door'])
    legacy_door_duck = over(legacy_door, layer['water'])

    groups = [
        ('① 摇旗左手', [('修正前：垂手 + 举手同时出现', body_flag_legacy),
                        ('修正后：只留举旗杆的手', body_flag)]),
        ('② 铁门右手', [('修正前：拿门的手被门板盖住', legacy_door),
                        ('修正后：拿门的手压在最前', make(body_door, door=True))]),
        ('③ 鸭子 / 铁门', [('修正前：鸭子盖在门板上', legacy_door_duck),
                          ('修正后：鸭子被门板挡住',
                           make(body_door, door=True, duck=True))]),
    ]
    build_compare(groups,
                  '组件开关与层序修正对照（左：旧；右：新）',
                  os.path.join(a.out, 'pvz_fix_compare.png'))

    # -- 总览 4：铁门 + 鸭子 逐层拆解 ---------------------------------------
    s1 = body_door
    s2 = over(s1, layer['mustache'])
    s3 = over(s2, layer['water'])
    s4 = over(s3, layer['arm_front'])
    s5 = over(s4, layer['door'])
    s6 = over(s5, layer['front'])
    build_stack([
        ('底图 body（含头、去护甲/前景手）', s1),
        ('+ 胡子 23', s2),
        ('+ 水面 15 / 16 / 29', s3),
        ('+ 外侧右手 27 / 28 / 30', s4),
        ('+ 门板 24', s5),
        ('+ 前景手 25 / 26（最前）', s6),
    ], '铁门 + 鸭子：按组件编号从后往前逐层合成（编号即 drawOrder）',
        os.path.join(a.out, 'pvz_layer_stack.png'))

    # -- 总览 5：v139 三条新规则的旧 → 新对照 --------------------------------
    # 旗帜层次用 Walk1 frame 9：逐帧实测该帧旗面与脑袋重叠最明显。
    # 用默认展示帧 f(2) 时旗面在头侧完全不重叠，会误判成「改了没效果」。
    f9 = f0 + min(9, r.clips['Walk1'][1] - f0)
    flag_body9 = r.frame(f9, drop_layers=flag_drop)
    pole9 = r.flagpole(f9, f0)
    old_flag = over(flag_body9, pole9)            # 旗压在身体前
    new_flag = over(pole9, flag_body9)            # 旗在身体后
    # 不叠铁桶：护甲条带本来就画在 body 之后（一直在旗前），叠上去反而
    # 把「旗面 vs 脑袋」的差异遮住了。护具遮挡见护具总览与逐层拆解图。

    # v140：把「摇旗 + 铁门」的三代方案摆在一起，确认最终是「只留右手」，
    # 而不是 v139 那种「干脆一只手都不画」的偷懒做法。
    old_fd = over(over(body_flag, layer['door']), layer['front'])   # v138 25+26 全开
    mid_fd = over(body_flag, layer['door'])                         # v139 全关
    new_fd = make(body_flag_door, door=True, flag=True)              # v140 只留 26
    new_fd_duck = make(body_flag_door, door=True, flag=True, duck=True)

    old_water = over(body_normal, layer['water'])
    new_water = make(body_normal, duck=True)

    build_compare([
        ('① 旗帜层次', [('旧：旗面盖住脑袋（Walk1 f9）', old_flag),
                        ('新：脑袋压住旗面（Walk1 f9）', new_flag)]),
        ('② 摇旗 + 铁门', [('v138：多出拿门的左手', old_fd),
                          ('v140：只留拿门的右手 26', new_fd)]),
        ('③ 泳圈右手', [('旧：鸭子盖住右手', old_water),
                        ('新：右手压在泳圈上', new_water)]),
    ], 'v139 三条组件规则修正对照（左：旧；右：新）',
        os.path.join(a.out, 'pvz_v139_compare.png'))

    build_compare([
        ('摇旗 + 铁门（预留组合）', [
            ('v138 两只手全开：多一只左手', old_fd),
            ('v139 全关：门上光秃秃', mid_fd),
            ('v140 只留右手 26：正确', new_fd),
            ('v140 + 鸭子：鸭子被门挡住', new_fd_duck),
        ]),
    ], '摇旗 + 铁门组合层序（原作无此类型，但渲染规则必须完整）',
        os.path.join(a.out, 'pvz_composite_compare.png'))

    build_stage_sheets(a, body_normal, body_flag, make)
    return 0


if __name__ == '__main__':
    sys.exit(main())
