#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# ==========================================================================
#  [已停用 / DEPRECATED]  严禁运行本脚本      2026-11-07
#
#  本脚本是早期「植物表生成器」：它会先删除 td_plant.h / td_plant_unlocks.h
#  里的标记块，再整块重写，把当前已大量手工修正的植物数据覆盖回旧的
#  逆向派生值（plant_attrs.json 的 derive），且不会给出任何提示。
#
#  >>> 植物表现为手工维护的正式源码，任何生成器都不再是可信来源。 <<<
#  >>> 详见 tools/_deprecated/README.md / tools/README.md / tools/AGENTS.md <<<
# ==========================================================================
"""把「原版」章节（Chapter0 / Cover）的植物增量接入 TD_PLANTS 主表。

背景
----
移植版主表 native/src/orig/td_plant.h 只收录了杂交版新增植物（121 株），
原作 PvZ1 的植物整章没进来。逆向 pck 里 Chapter0 目录正好是原作植物，
其 Config/*.res 已含完整数值（cost / packetCooldown / hitpoints / fireInterval /
fireNum / projectileName / produceInterval / sunNum），能力标签在
td_plant_meta.h 里 59/59 全覆盖，中文名在 Translate.zh.translation 里。

本脚本做**增量追加**：在 TD_PLANTS 数组末尾按现有 32 列格式追加新行，
不改动已有 121 行的顺序与内容 —— 索引稳定是硬约束（关卡/卡片都按下标引用）。

数据来源
--------
* 数值   work/plant_full.json（.res 覆盖值 + C# 字段初值）
* 能力   native/src/orig/td_plant_meta.h 的 TD_PLANT_META[]
* 中文名 pck 内 Asset/Translate/Translate.zh.translation（tools/pvz_i18n.py）
* 卡片   原版植物没有 Custom0 立绘 PNG，卡面是「角色 Idle 首帧 ×
         packetAnimeScale + packetAnimeOffset」合成的，见
         work/original_packet_cfg.json

用法
----
    python3 tools/gen_original_plants.py            # 写入主表 + 卡片 + 解锁
    python3 tools/gen_original_plants.py --dry-run  # 只报告，不落盘
"""
if __name__ == '__main__':
    raise SystemExit('已停用批量植物数据生成：现有数据包含手工调整，禁止覆盖。')
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

PLANT_H = os.path.join(ROOT, 'native/src/orig/td_plant.h')
META_H = os.path.join(ROOT, 'native/src/orig/td_plant_meta.h')
UNLOCK_H = os.path.join(ROOT, 'native/src/orig/td_plant_unlocks.h')

MARK_BEGIN = '/* ==== v89 原版植物增量开始 ==== */'
MARK_END = '/* ==== v89 原版植物增量结束 ==== */'

# 原作里靠升级/合成或关卡内解锁获得的 21 株，Packet .res 没有 levelSaveKey，
# 因此不在 work/original_unlock_levels.json 里、在选卡界面选不出来。
# 这里按「同类基础植物所在章节」挂到关卡表里真实存在的关卡
# （td_levels_data.h 共 170 个 key，全是 LevelN_M，见下方 INVALID_LEVEL_FIX）。
# 依据：交接文档 docs-开发日志/交接-原版植物补全-v89.md §4.2 的方案 1。
FALLBACK_UNLOCKS = {
    # 豌豆 / 坚果系（与 PeaShooter / Wallnut 同为 Level1_10）
    "PlantSnowPea":             "Level1_10",
    "PlantWallnutBowling":      "Level1_10",
    "PlantFireSnowPeaG":        "Level1_10",
    # 夜间蘑菇 / 一次性系（与 HypnoShroom / IceShroom 同为 Level2_10）
    "PlantDoomShroom":          "Level2_10",
    "PlantDoomShroomGar":       "Level2_10",
    "PlantHypnoPatch":          "Level2_10",
    "PlantHypnoShroomIce":      "Level2_10",
    "PlantSpringFumeShroomIceCold": "Level2_10",
    # 三线 / 坚果 / 地刺 / 套壳系（Level3_10）
    "PlantGatlingPea":          "Level3_10",
    "PlantGatlingPeaZ":         "Level3_10",
    "PlantPumpkin":             "Level3_10",
    "PlantPumpkinFort":         "Level3_10",
    "PlantSpikeRock":           "Level3_10",
    "PlantTallnutPS":           "Level3_10",
    # 仙人掌系（与 Cactus 同为 Level4_10）
    "PlantThreeCactus":         "Level4_10",
    # 投手 / 玉米炮系（与 Cabbagepult / Cornpult 同为 Level5_10）
    "PlantCabbageCobX":         "Level5_10",
    "PlantCobCannon":           "Level5_10",
    "PlantCornRotater":         "Level5_10",
    "PlantPopcornpult":         "Level5_10",
    "PlantWinterMelon":         "Level5_10",
    # 模仿者属后期解锁，与 TwinSunflower 同批
    "PlantLmitater":            "Level8_10",
}

# PlantGatlingPot 的 levelSaveKey = "Challenge_Level2_3"，但移植版关卡表里
# 根本没有 Challenge_* 关卡（交接文档 §4.3）。改挂到玉米炮同批的 Level5_10。
INVALID_LEVEL_FIX = {
    "PlantGatlingPot": "Level5_10",
}

# 主表列顺序（与 TowerDefensePlantRow 定义严格一致，共 32 列）
COLS = (
    'name', 'cn', 'cost', 'cd', 'hp', 'fire', 'fn', 'pj', 'dmg',
    'prod', 'sun', 'ax', 'ay', 'aw', 'ah', 'flags', 'coverMask',
    'coverSelf', 'traj', 'gridMask', 'shotCount', 'offsetLineMask',
    'checkAllLine', 'meleeInterval', 'meleeWidth', 'meleeHeight',
    'meleeDamage', 'meleeCheckLine', 'physiqueTypeFlags', 'maskFlags',
    'collisionFlags', 'gridOverride', 'explodeRangeX', 'explodeRangeY',
    'explodeHurt',
)

RE_META = re.compile(
    r'\s*\{\s*"([^"]*)",\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*'
    r'(\d+),\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*'
    r'([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*(\d+),'
    r'\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),'
    r'\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f\s*\}')

RE_ROW = re.compile(r'\{\s*"(Plant\w+)"\s*,')


def load_meta():
    """解析 TD_PLANT_META[] -> name -> 18 个 meta 字段。"""
    text = open(META_H, encoding='utf-8').read()
    m = re.search(r'TD_PLANT_META\[\] = \{(.*?)\n\};', text, re.S)
    out = {}
    for ln in m.group(1).split('\n'):
        mm = RE_META.match(ln)
        if not mm:
            continue
        out[mm.group(1)] = dict(
            flags=int(mm.group(2), 16),
            coverMask=int(mm.group(3), 16),
            coverSelf=int(mm.group(4)),
            traj=int(mm.group(5)),
            gridMask=int(mm.group(6), 16),
            shotCount=int(mm.group(7)),
            offsetLineMask=int(mm.group(8), 16),
            checkAllLine=int(mm.group(9)),
            meleeInterval=float(mm.group(10)),
            meleeWidth=float(mm.group(11)),
            meleeHeight=float(mm.group(12)),
            meleeDamage=float(mm.group(13)),
            meleeCheckLine=int(mm.group(14)),
            physiqueTypeFlags=int(mm.group(15)),
            maskFlags=int(mm.group(16)),
            collisionFlags=int(mm.group(17)),
            gridOverride=int(mm.group(18)),
            explodeRangeX=float(mm.group(19)),
            explodeRangeY=float(mm.group(20)),
            explodeHurt=float(mm.group(21)),
        )
    return out


def load_projectiles():
    """解析 TD_PROJECTILES[] -> 弹种名 -> 索引。

    v101 修正：旧实现直接把 `split('\\n')` 的**行号**当索引。`{` 之后的
    第一行是空串，于是每个弹种整体 +1（Pea 变 2、SnowPea 变 3、Spike 变 4），
    而且 `proj.get('')` 会命中「空弹种」拿到 1 —— 所以不发射弹丸的植物
    （坚果墙 / 向日葵 / 火炬树桩 / 南瓜壳…）全被填成 Pea。
    真机表现：「寒冰射手打仙人掌刺」「双发射手打两发雪豌豆」。
    索引必须按**实际匹配到的条目**计数（0 号仍是空弹种）。
    """
    text = open(PLANT_H, encoding='utf-8').read()
    m = re.search(r'TD_PROJECTILES\[\] = \{(.*?)\n\};', text, re.S)
    out = {}
    idx = 0
    for ln in m.group(1).split('\n'):
        mm = re.match(r'\s*\{\s*"([^"]*)"', ln)
        if mm:
            out[mm.group(1)] = idx
            idx += 1
    return out


def load_translations():
    """pck 内中文本地化 -> key -> 文本。"""
    from pvz_i18n import Translation
    return Translation(os.path.join(ROOT, 'work', 'trans-zh.bin'))


# ---------------------------------------------------------------- 弹种名归一
# 源数据里的弹种名 -> TD_PROJECTILES 里的名字（大小写差异 / 无独立图元的别名）
COMP_ALIAS = {
    'kernal': 'Kernal',        # 玉米投手：FireComponent 里写的是小写 "kernal"
    'Popcorn': 'Kernal',       # 爆米花投手：pck 无独立图元，借玉米粒
    'PopcornX': 'Kernal',
    'FriedKernel': 'Kernal',   # 玉米旋转机：油炸玉米粒，同上
    'Magnet': 'MagnetDisable',
    'Garlic': 'GarlicP',
    'Jala': 'JalaCabbage',
    'PeaCobCannonCob': 'CabbageCob',
}


def load_comp_projectiles():
    """FireComponent 内部的 projectileName（植物级属性抓不到时用它）。

    v101：卷心菜投手 / 玉米投手 / 海蘑菇这类植物的弹种只写在 FireComponent
    的子资源里（TowerDefensePlantCabbagepult.cs 的 public 字段
    projectileName="Cabbage" 不会被 .res 序列化），work/plant_full.json 里
    是空的。旧生成器直接把它们写成 0 —— 明明会开火却没有弹种，
    pb_is_shooter() 判 false，等于整株不攻击。
    多套 Fire 配置时优先「能打地面」（collisionFlags & 1）那套，再取第一套。
    """
    path = os.path.join(ROOT, 'work', 'plant_attrs.json')
    if not os.path.isfile(path):
        return {}
    attrs = json.load(open(path, encoding='utf-8'))
    out = {}
    for name, v in attrs.items():
        cands = []
        for c in (v.get('comps') or {}).values():
            if isinstance(c, dict) and c.get('projectileName'):
                cands.append((c['projectileName'], c.get('collisionFlags'),
                              c.get('weight')))
        if not cands:
            continue
        ground = [c for c in cands if isinstance(c[1], int) and (c[1] & 1)]
        pool = ground or cands
        if any(isinstance(c[2], (int, float)) for c in pool):
            pool.sort(key=lambda c: -c[2] if isinstance(c[2], (int, float)) else 0)
        out[name] = pool[0][0]
    return out


def pj_key(name, proj):
    """弹种名 -> TD_PROJECTILES 下标（找不到返回 0）。"""
    if not name:
        return 0
    if name in proj:
        return proj[name]
    low = {k.lower(): v for k, v in proj.items()}
    if name.lower() in low:
        return low[name.lower()]
    alias = COMP_ALIAS.get(name) or COMP_ALIAS.get(name.lower())
    if alias and alias in proj:
        return proj[alias]
    return 0


def cstr(s):
    return '"%s"' % str(s).replace('\\', '\\\\').replace('"', '\\"')


def find_cn(trans, name, pkt):
    """取植物中文名。

    原作的翻译 key 是「全大写连写」（POTATOMINE 而不是 POTATO_MINE），
    且少数株在原作里就没有 NAME 条目（Caltrop / SunShroomO /
    WallnutBowling / Lmitater）。所以按几种变体依次试，最后回退到
    Packet .res 里的 name key，再不行用植物名本身。
    """
    key = name[5:]
    cands = [
        'TOWERDEFENSE_PLANT_%s_NAME' % key.upper(),
        'TOWERDEFENSE_PLANT_%s_NAME' % key.upper().replace('_', ''),
    ]
    # 少数原作条目带连字符变体
    for c in list(cands):
        cands.append(c.replace('_', ''))
    # Packet .res 的 name 字段是最准的来源
    pc = pkt.get(name) or {}
    if pc.get('name'):
        cands.append(str(pc['name']))
    for c in cands:
        try:
            v = trans.get(c)
        except Exception:
            v = None
        if v:
            return v
    return key


def build_rows(todo, plants, meta, proj, trans, card_rects, pkt, comp_pj=None):
    """构造 59 行主表数据。返回 (rows, notes)。"""
    comp_pj = comp_pj or {}
    rows = []
    notes = []
    for name in todo:
        v = plants.get(name, {})
        m = meta.get(name)
        if m is None:
            notes.append((name, 'meta 缺失，跳过'))
            continue

        cn = find_cn(trans, name, pkt)

        # 弹种（v101：植物级属性优先，其次 FireComponent 内部弹种；
        # 两者都没有才是 0 —— 不能落到「空弹种」下标上，也不能漏掉投手）
        pj_name = v.get('projectileName') or comp_pj.get(name) or ''
        pj = pj_key(pj_name, proj)
        if pj_name and not pj:
            notes.append((name, '弹种 %s 不在表内，projectile=0' % pj_name))

        cost = int(v.get('cost') if v.get('cost') is not None else 100)
        cd = float(v.get('packetCooldown') or 5.0)
        hp = float(v.get('hitpoints') or 300.0)
        fire = float(v.get('fireInterval') or 0.0)
        # fireNum：.res 明确给了才用；没给时只有「确实有弹种」才算会射。
        # 不能按 fireInterval>0 推断 —— 地刺 / 窝瓜这类 .res 里带了
        # fireInterval 字段（来自 C# 初值）但根本不发射弹丸。
        fn = int(v.get('fireNum') or 0)
        if not fn and pj_name and fire > 0:
            fn = 1
        prod = float(v.get('produceInterval') or 0.0)
        sun = int(v.get('sunNum') or 0)

        # v91：card_rects 是 `plant_cards_original.png` 的格子坐标，**不能**
        # 写进主表。td_plant.h 结构注释写明 ax/ay/aw/ah 是
        # `plants_atlas.png` 上的内容区域。原版 59 株没有静态图集立绘，
        # 战场由 plant_sprite_draw() 画 Idle 动画；动画缺失时
        # battle_render.c 回退 draw_plant_at()，aw<=0 才走既有的白图占位。
        #
        # v89 把卡片图集坐标塞进这四列，于是 fallback 会从 plants_atlas.png
        # (1440x1728) 的 (0..960, 448..640) 抠出**别的植物** —— 不是占位，
        # 是错图。卡片图集坐标只由 scenes/plant_card_art.h 消费。
        ax = ay = aw = ah = 0

        f = [cstr(name), cstr(cn),
             '%d' % cost, '%.1ff' % cd, '%.1ff' % hp,
             '%.1ff' % fire, '%d' % fn, '%d' % pj,
             '20.0f', '%.1ff' % prod, '%d' % sun,
             '%d' % ax, '%d' % ay, '%d' % aw, '%d' % ah,
             '0x%07X' % m['flags'],
             '0x%08X' % m['coverMask'],
             '%d' % m['coverSelf'],
             '%d' % m['traj'],
             '0x%08X' % m['gridMask'],
             '%d' % m['shotCount'],
             '0x%08X' % m['offsetLineMask'],
             '%d' % m['checkAllLine'],
             '%.1ff' % m['meleeInterval'],
             '%.1ff' % m['meleeWidth'],
             '%.1ff' % m['meleeHeight'],
             '%.1ff' % m['meleeDamage'],
             '%d' % m['meleeCheckLine'],
             '%d' % m['physiqueTypeFlags'],
             '%d' % m['maskFlags'],
             '%d' % m['collisionFlags'],
             '%d' % m['gridOverride'],
             '%.1ff' % m['explodeRangeX'],
             '%.1ff' % m['explodeRangeY'],
             '%.1ff' % m['explodeHurt'],
             ]
        assert len(f) == len(COLS), (name, len(f), len(COLS))
        rows.append((name, f))
    return rows, notes


def append_to_table(rows):
    """把增量行写进 TD_PLANTS[] 末尾（幂等：先删旧标记块）。"""
    raw = open(PLANT_H, 'rb').read()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    text = raw.decode('utf-8')

    # 去掉旧的增量块（幂等重跑）
    if MARK_BEGIN in text:
        i = text.index(MARK_BEGIN)
        j = text.index(MARK_END) + len(MARK_END)
        while j < len(text) and text[j] in '\r\n':
            j += 1
        text = text[:i] + text[j:]

    block = [MARK_BEGIN,
             '/* 原版 PvZ1 植物（pck Chapter0 + Cover）增量接入。',
             ' * 数值取自 .res 覆盖值，能力标签取自 TD_PLANT_META，',
             ' * 中文名取自 Translate.zh.translation，卡面由 Idle 首帧合成。',
             ' * 由 tools/gen_original_plants.py 生成，勿手改。 */']
    for name, f in rows:
        block.append('\t{ %s },' % ', '.join(f))
    block.append(MARK_END)
    seg = nl.join(block) + nl

    anchor = '\n};\n\n#define TD_PLANT_COUNT'
    if anchor not in text:
        raise SystemExit('主表锚点未找到，未写入')
    text = text.replace(anchor, nl + seg + '};\n\n#define TD_PLANT_COUNT', 1)
    open(PLANT_H, 'w', encoding='utf-8', newline='').write(text)
    return len(rows)


def append_unlocks(unlock_map):
    """把原作 levelSaveKey 写进 PLANT_UNLOCK_REWARDS[]（幂等）。"""
    if not unlock_map:
        return 0
    raw = open(UNLOCK_H, 'rb').read()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    text = raw.decode('utf-8')
    if MARK_BEGIN in text:
        i = text.index(MARK_BEGIN)
        j = text.index(MARK_END) + len(MARK_END)
        while j < len(text) and text[j] in '\r\n':
            j += 1
        text = text[:i] + text[j:]

    block = [MARK_BEGIN,
             '/* 原版植物按原作解锁关卡发放（Packet .res 的 levelSaveKey）。',
              ' * 由 tools/gen_original_plants.py 生成，勿手改。 */']
    n = 0
    for name in sorted(unlock_map):
        lvl = unlock_map[name]
        if re.search(r'"%s"' % re.escape(name), text):
            continue
        block.append('\t{ "%s", "%s" },' % (lvl, name))
        n += 1
    block.append(MARK_END)
    seg = nl.join(block) + nl

    anchor = '\n};\n'
    m = re.search(r'PLANT_UNLOCK_REWARDS\[\] = \{', text)
    if not m:
        raise SystemExit('解锁表锚点未找到')
    idx = text.index('};', m.end())
    text = text[:idx] + nl + seg + text[idx:]
    open(UNLOCK_H, 'w', encoding='utf-8', newline='').write(text)
    return n


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()

    todo = json.load(open(os.path.join(ROOT, 'work', 'original_plants.json'),
                           encoding='utf-8'))
    plants = json.load(open(os.path.join(ROOT, 'work', 'plant_full.json'),
                             encoding='utf-8'))
    meta = load_meta()
    proj = load_projectiles()
    trans = load_translations()

    card_rects = {}
    cpath = os.path.join(ROOT, 'work', 'original_card_rects.json')
    if os.path.isfile(cpath):
        card_rects = {k: tuple(v) for k, v in
                      json.load(open(cpath, encoding='utf-8')).items()}

    unlock_map = {}
    upath = os.path.join(ROOT, 'work', 'original_unlock_levels.json')
    if os.path.isfile(upath):
        unlock_map = json.load(open(upath, encoding='utf-8'))
    # 补 21 株无 levelSaveKey 的解锁策略 + 修正不存在的 Challenge_Level2_3。
    # 两者都在这里合并，保持 work/ 下的逆向原始数据不被手工污染。
    unlock_map.update(FALLBACK_UNLOCKS)
    unlock_map.update(INVALID_LEVEL_FIX)

    pkt = {}
    ppath = os.path.join(ROOT, 'work', 'original_packet_cfg.json')
    if os.path.isfile(ppath):
        pkt = json.load(open(ppath, encoding='utf-8'))

    rows, notes = build_rows(todo, plants, meta, proj, trans, card_rects, pkt,
                             load_comp_projectiles())
    print('待补原版植物 %d 株 -> 生成主表行 %d 行' % (len(todo), len(rows)))
    for name, why in notes:
        print('  注意 %-26s %s' % (name, why))
    if args.dry_run:
        for name, f in rows[:6]:
            print('  ', name, ' | '.join(f[:11]))
        return
    n1 = append_to_table(rows)
    n2 = append_unlocks(unlock_map)
    print('主表追加 %d 行；解锁表追加 %d 条' % (n1, n2))


if __name__ == '__main__':
    raise SystemExit(
        '\n[已停用 / DEPRECATED] tools/_deprecated/gen_original_plants.py\n'
        '本脚本会整块重写 td_plant.h / td_plant_unlocks.h 的植物标记块，\n'
        '覆盖所有手工修正过的植物数据（数值、弹种索引、解锁）。禁止重跑。\n'
        '植物表现为手工维护的正式源码；详见 tools/_deprecated/README.md。\n'
    )
