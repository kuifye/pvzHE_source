#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""variant_map.py — 变体僵尸解析（基础僵尸 body + Packet 装饰层）。

背景
----
杂交版里绝大多数「某某僵尸」不是独立角色，pck 里没有它们自己的 Animate 动画，
而是靠 **基础僵尸 body + 装饰层** 叠出来的。装饰层有两种：

  1) 护甲装饰（路障 / 铁桶 / 铁门 / 斧头）
     TowerDefensePacketConfig.initArmor = ['Cone']
     基础僵尸的 .res 里就带预置图层 anim_cone / anim_bucket / anim_screendoor / axe，
     提取时按图层单独成条（<Base>_<Clip>__armor_cone.png），
     运行时按**同一帧号**叠加即可精确对位（图层自带仿射，不需要猜挂点）。
     护甲被打掉后停止绘制 —— 这是运行时叠加、而不是烘焙成图的主要原因。

  2) 植物头装饰（豌豆头 / 坚果头 / 火爆辣椒头 ...）
     变体名 = <基础僵尸名><植物名>，如 ZombieNormalPeaShooter。
     原作是一个独立 Sprite 场景：root 节点用基础僵尸的 flashAnimeData，
     Head 子节点用植物的 flashAnimeData（clip 多为 HeadIdle），
     位置是固定的（BatchPhysicsUpdate 只同步播放状态，不跟随身体头部抖动）。
     本移植在**烘焙期**把植物头贴到「无头身体」上——
     因为本工程的植物只有单张静态 PNG（assets/game/plant_*.png），
     运行时没有植物动画条可用，烘焙期合成是唯一能保住动画的方案。

  3) 其余（黑皮/红眼换色、Boss、Flag 等）暂按基础僵尸本体绘制。

本模块只做「名字 -> 配方」的解析，供 gen_packet_map.py（生成 C 表）、
compose_plant_zombies.py（烘焙期合成）、bake_zombie_sprites.py（找目录）共用。
"""
import os
import re
import json

# 只有这些护甲的「预置图层」能直接从基础僵尸动画里拿到（fliterAllDictionary 非空）。
# Helmet / BlackHelmet / SpecialHelmet / Ladder / Paper 走 Media 替换或独立 Sprite，
# 基础动画里没有对应图层。
ARMOR_WITH_LAYER = ('Cone', 'Bucket', 'Screendoor', 'Axe')
ARMOR_LAYER_SUFFIX = {'Cone': 'cone', 'Bucket': 'bucket',
                      'Screendoor': 'screendoor', 'Axe': 'axe'}

# 原作里的拼写错误，导致名字后缀匹配不上真实植物目录。
PLANT_ALIAS = {
    'Lmitater': 'Imitater',      # ZombieNormalLmitater
}

# 这些变体的「基础僵尸前缀」不在 anime_out 里，但有等价的本体可借。
# 值为 (基础僵尸名, 备注)。目前只在 bake 里做安全回退，不参与合成。
EXTRA_BASE = {}


def read_zombie_names(td_zombie_h):
    """从 native/src/orig/td_zombie.h 读出 198 个僵尸名（按 def 顺序）。"""
    txt = open(td_zombie_h, encoding='utf-8', errors='replace').read()
    i = txt.find('TD_ZOMBIE_DEFS')
    if i < 0:
        return []
    seg = txt[i:]
    end = seg.find('\n};')
    if end > 0:
        seg = seg[:end]
    return [n[1:-1] for n in re.findall(r'"Zombie[A-Za-z0-9]+"', seg)]


def scan_manifests(anime_out):
    """扫描 work/anime_out，返回 (zombie_dirs, plant_dirs) —— 都是 小写名 -> 真实目录名。"""
    zd, pd = {}, {}
    if not os.path.isdir(anime_out):
        return zd, pd
    for d in sorted(os.listdir(anime_out)):
        mp = os.path.join(anime_out, d, 'manifest.json')
        if not os.path.isfile(mp):
            continue
        try:
            m = json.load(open(mp, encoding='utf-8'))
        except Exception:
            continue
        t = m.get('type')
        if t == 'zombie':
            zd[d.lower()] = d
        elif t == 'plant':
            pd[d.lower()] = d
    return zd, pd


def load_packet_json(path):
    """读 gen_packet_map.py 落下的 <base>.json -> {saveKey: {base, armor}}。"""
    if not os.path.isfile(path):
        return {}
    try:
        return json.load(open(path, encoding='utf-8'))
    except Exception:
        return {}


def _match_plant(variant, zombie_dirs, plant_dirs):
    """变体名后缀匹配植物名（大小写不敏感），返回 (baseName, plantDir) 或 None。"""
    lv = variant.lower()
    for pl in sorted(plant_dirs, key=len, reverse=True):
        if not lv.endswith(pl):
            continue
        if len(lv) <= len(pl) + 6:      # 至少得留下 'Zombie' 六个字符
            continue
        base = variant[:len(variant) - len(pl)]
        if base.lower() in zombie_dirs:
            return base, plant_dirs[pl]
    return None


def _match_zombie_prefix(variant, zombie_dirs):
    """变体名前缀匹配已抽取的僵尸（最长优先），用于黑皮/红眼这类换色变体。"""
    lv = variant.lower()
    for zn in sorted(zombie_dirs, key=len, reverse=True):
        if lv.startswith(zn) and len(lv) > len(zn):
            return zombie_dirs[zn]
    return None


def resolve_all(names, zombie_dirs, plant_dirs, packets=None):
    """为每种僵尸给出绘制配方。

    返回 {name: recipe}，recipe = {
        'kind' : 'self' | 'armor' | 'plant' | 'base' | 'none',
        'folder'  : 用于精灵条的目录（None = 无）
        'base'    : 基础僵尸名
        'armor'   : 'cone'/'bucket'/'screendoor'/'axe'/''  （kind=='armor'）
        'plant'   : 植物目录名（kind=='plant'）
        'plant_head': 植物头用的 clip 名（kind=='plant'）
        'note'    : 备注
    }
    """
    packets = packets or {}
    out = {}
    for v in names:
        lv = v.lower()
        if lv in zombie_dirs:
            out[v] = {'kind': 'self', 'folder': zombie_dirs[lv], 'base': v,
                      'armor': '', 'plant': '', 'plant_head': '', 'note': ''}
            continue

        # 1) 护甲变体：以 packet 配置为准（initArmor 是权威数据）
        pk = packets.get(v)
        if pk and 'kind' in pk:     # 传进来的其实是配方 json，不是原始 packet
            pk = None
        if pk:
            armors = pk.get('armor') or []
            if isinstance(armors, str):
                armors = [armors]
            hit = [a for a in armors if a in ARMOR_WITH_LAYER]
            base = pk.get('base') or ''
            if hit and base.lower() in zombie_dirs:
                out[v] = {'kind': 'armor', 'folder': zombie_dirs[base.lower()],
                          'base': base, 'armor': ARMOR_LAYER_SUFFIX[hit[0]],
                          'plant': '', 'plant_head': '', 'note': 'packet.initArmor=%s' % hit[0]}
                continue
            if base.lower() in zombie_dirs:
                out[v] = {'kind': 'base', 'folder': zombie_dirs[base.lower()],
                          'base': base, 'armor': '', 'plant': '', 'plant_head': '',
                          'note': 'packet base, armor=%s 无预置图层' % (armors,)}
                continue

        # 2) 植物头变体：变体名 = 基础僵尸名 + 植物名
        m = _match_plant(v, zombie_dirs, plant_dirs)
        if m is None:
            for wrong, right in PLANT_ALIAS.items():
                if lv.endswith(wrong.lower()):
                    fixed = v[:len(v) - len(wrong)] + right
                    m = _match_plant(fixed, zombie_dirs, plant_dirs)
                    if m:
                        break
        if m:
            base, pdir = m
            out[v] = {'kind': 'plant', 'folder': None, 'base': base, 'armor': '',
                      'plant': pdir, 'plant_head': '', 'note': 'name suffix -> %s' % pdir}
            continue

        # 3) 换色/换皮变体：名前缀命中本体，直接复用本体精灵条
        hit = _match_zombie_prefix(v, zombie_dirs)
        if hit:
            out[v] = {'kind': 'base', 'folder': hit, 'base': hit, 'armor': '',
                      'plant': '', 'plant_head': '', 'note': 'name prefix -> %s' % hit}
            continue

        out[v] = {'kind': 'none', 'folder': None, 'base': '', 'armor': '',
                  'plant': '', 'plant_head': '', 'note': 'unresolved'}
    return out


def plant_head_clip(plant_manifest):
    """植物头用哪条 clip：原作 Head 节点多半用 HeadIdle，退而求其次用 Idle。"""
    clips = plant_manifest.get('clips') or {}
    for want in ('HeadIdle', 'Idle', 'BodyIdle'):
        if want in clips:
            return want
    # 再退：任意非死亡/Bite 的首条
    for c in sorted(clips):
        n = c.lower()
        if 'death' in n or 'bite' in n or 'chew' in n or 'swallow' in n or 'fire' in n:
            continue
        return c
    return sorted(clips)[0] if clips else None


def plant_head_clips(plant_manifest):
    """v324：植物头要用的 clip **列表**（多物理头需要多个节点叠加）。

    绝大多数植物只有一个头（HeadIdle / Idle），返回单元素列表，行为与
    plant_head_clip() 完全一致。但 ThreePeater 是**三个独立的 Head 节点**：

        clip_groups = {"Body": ["BodyIdle"],
                       "Head": ["HeadFire1","HeadFire2","HeadFire3",
                                "HeadIdle1","HeadIdle2","HeadIdle3"]}

    旧代码走 plant_head_clip()，它只认 'HeadIdle' 这个精确名字，找不到就
    退到 'BodyIdle' —— 于是把**整株植物的茎叶**当成脑袋贴到僵尸脖子上，
    三个豌豆头一个都没有（用户 2026-12-04 报的「多节点脑袋表现不正确」）。

    判定：Head 组里以 HeadIdle 开头、且带数字后缀的条目多于一个 -> 全部
    返回（按名字排序，保证 1/2/3 顺序稳定），由合成端逐帧叠加。
    注意 PeaShooter 系是 ['HeadFire','HeadIdle'] —— 那是同一个头的两条
    动画，不带数字后缀，仍然走单条路径。
    """
    groups = (plant_manifest.get('clip_groups') or {}).get('Head') or []
    numbered = [c for c in groups
                if c.lower().startswith('headidle') and c[-1:].isdigit()]
    if len(numbered) > 1:
        return sorted(numbered)
    one = plant_head_clip(plant_manifest)
    return [one] if one else []


def summary(recipes):
    """统计并返回按 kind 分组的中文摘要行。"""
    g = {}
    for v, r in recipes.items():
        g.setdefault(r['kind'], []).append(v)
    lines = []
    label = {'self': '独立动画', 'armor': '护甲装饰（运行时叠加）',
             'plant': '植物头装饰（烘焙期合成）', 'base': '复用本体', 'none': '无资源'}
    for k in ('self', 'armor', 'plant', 'base', 'none'):
        if k in g:
            lines.append('  %-22s %3d 种' % (label[k], len(g[k])))
    return lines
