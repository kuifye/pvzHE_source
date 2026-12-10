#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""media_replace.py — 杂交版「换色/换皮变体」的 MediaReplace 解析。

背景
----
黑橄榄球（ZombieFootballBlack）、红眼巨人（ZombieGargantuarRedEyes）这类变体
在 pck 里**没有自己的 Animate .res**，它们的精灵场景是这样搭的：

    ZombieFootballBlack.scn
      ├─ flashAnimeData = res://.../Football/ZombieFootball.tres   ← 复用本体动画
      └─ Animation/MediaReplace/<媒体名>.png = res://...xxxBlack.png
                                                                   ← 按「媒体名」替换图

也就是说：**同一份动画时间线，逐张把命名的 media 换成另一张图**，
几何（rect 尺寸、仿射）完全不变 —— 实测 Zombie_football_upperbodyBlack.png
是 133×84，与图集里 Zombie_football_upperbody 的 rect 一模一样。

所以本移植只要在**提取期**把替换图塞进 raster_frame 的「取图源」即可，
运行时零改动，也不占额外显存。

名字对齐（关键）
----------------
.scn 是 Godot 二进制场景，`_bundled` 里有 `names`（字符串表）和 `variants`
（Variant 表）。实测两者是**固定偏移**关系：names[i] ↔ variants[i-offset]，
offset 通常 = names 里 'script' 的下标（多数场景为 2）。

不能靠文件名猜 —— 例：Zombie_imp_redhead.png 替换的是 Zombie_imp_head.png，
Zombie_football_impR_arm1.png 替换的是 Zombie_football_imp_arm1.png，
前缀匹配全部落空。所以这里用 LayerVisible 那一长串布尔值当路标，
反解出 offset，再逐条取 MediaReplace 的值。
"""
import os
import re

ZOMBIE_SCN_MARK = '/Asset/Anime/Character/Zombie/'
MEDIA_PREFIX = 'Animation/MediaReplace/'

# 只认精灵场景（TowerDefense*.scn 是战斗场景，里面的 MediaReplace 与外观无关）
SPRITE_MARK = '/Sprite/'

_BASE_TRES_RE = re.compile(
    r'res://Asset/Anime/Character/Zombie/[^"\x00]*?/([A-Za-z0-9_]+)\.tres')
_IMPORT_CTEX_RE = re.compile(r'path="res://(\.godot/imported/[^"]+\.ctex)"')


def _bundled(parse, blob):
    """parse_res(.scn) -> _bundled 的纯 dict（键去掉外层引号）。"""
    props = parse(blob)
    bd = props.get('_bundled')
    if isinstance(bd, dict) and '__dict__' in bd:
        bd = bd['__dict__']
    out = {}
    if isinstance(bd, dict):
        for k, v in bd.items():
            out[str(k).strip('"')] = v
    return out


def _guess_offset(names, variants):
    """求 names -> variants 的固定偏移。

    路标：LayerVisible 是一长串布尔值，几乎每帧动画必备，且类型唯一，
    用它反解 offset 比猜 'script' 的下标可靠。
    返回 None 表示场景里没有可用的路标。
    """
    idx = [i for i, n in enumerate(names) if str(n).startswith('Animation/LayerVisible/')]
    if len(idx) >= 3:
        for o in range(0, min(len(names), 8)):
            ok = True
            for i in idx:
                j = i - o
                if j < 0 or j >= len(variants) or not isinstance(variants[j], bool):
                    ok = False
                    break
            if ok:
                return o
    # 退化：'script' 一般是根节点第一个属性，对应 variants[0]
    if 'script' in names:
        o = names.index('script')
        if o < len(variants) and isinstance(variants[o], dict) and '__external_index__' in variants[o]:
            return o
    return None


def parse_scn(parse, blob):
    """解析单个 .scn -> {'base': name, 'replace': {media_name: png_res_path}}"""
    bd = _bundled(parse, blob)
    names = bd.get('names') or []
    variants = bd.get('variants') or []

    # 基础僵尸：_bundled 里没有直接的 tres 字段，退回字符串扫描。
    # 约定：第一个 Asset/Anime/Character/Zombie/**/<X>.tres 就是本体的配置
    # （植物头变体后面还会出现植物的 .tres，取第一个即可）。
    base = None
    for m in re.finditer(rb'[ -~]{8,}', blob):
        s = m.group().decode('ascii', 'replace')
        mm = _BASE_TRES_RE.match(s)
        if mm:
            base = mm.group(1)
            break

    off = _guess_offset(names, variants)
    replace = {}
    if off is not None:
        for i, nm in enumerate(names):
            nm = str(nm)
            if not nm.startswith(MEDIA_PREFIX):
                continue
            j = i - off
            if j < 0 or j >= len(variants):
                continue
            v = variants[j]
            if isinstance(v, str) and v.startswith('res://') and v.lower().endswith('.png'):
                replace[nm[len(MEDIA_PREFIX):]] = v
    return {'base': base, 'replace': replace, 'offset': off}


def scan(pck, parse, verbose=False):
    """扫描整个 pck，返回 {变体名: {'scn','base','replace'}}（只要非空替换）。"""
    out = {}
    for e in pck.entries:
        p = e['path']
        if not p.endswith('.scn') or ZOMBIE_SCN_MARK not in p or SPRITE_MARK not in p:
            continue
        info = parse_scn(parse, pck.read(e))
        if not info['replace'] or not info['base']:
            continue
        info['scn'] = p
        out[os.path.basename(p)[:-4]] = info
        if verbose:
            print('  %-38s <- %-24s %d 张替换'
                  % (os.path.basename(p)[:-4], info['base'], len(info['replace'])))
    return out


def ctex_path(pck, res_png):
    """res://.../x.png -> .godot/imported/x.png-<md5>.ctex（读同名 .import 旁车）。"""
    bare = res_png[len('res://'):] if res_png.startswith('res://') else res_png
    e = pck.find(bare + '.import')
    if e is None:
        return None
    m = _IMPORT_CTEX_RE.search(pck.read(e).decode('utf-8', 'replace'))
    return m.group(1) if m else None


def load_override_images(pck, replace_map, decode_ctex):
    """{media_name: png_res} -> {media_name: PIL.Image}；解不出来的跳过。"""
    out = {}
    for name, respng in replace_map.items():
        ctex = ctex_path(pck, respng)
        if not ctex:
            continue
        e = pck.find(ctex)
        if e is None:
            continue
        try:
            img, _info = decode_ctex(pck.read(e))
        except Exception:
            continue
        out[name] = img.convert('RGBA')
    return out


def media_name_index(props):
    """props['mediaDictionary'] -> {mediaId: 媒体名}（去掉外层引号）。"""
    md = props.get('mediaDictionary')
    if isinstance(md, dict) and '__dict__' in md:
        md = md['__dict__']
    out = {}
    if not isinstance(md, dict):
        return out
    for k, v in md.items():
        out[int(v)] = str(k).strip('"')
    return out
