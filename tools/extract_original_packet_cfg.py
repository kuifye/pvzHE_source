#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""提取原版植物的 Packet 卡片配置（packetAnimeClip / offset / scale）。

原作的「原版」植物没有独立的 Custom0 立绘 PNG，卡面是运行时实例化一个
AdobeAnimateSprite，然后按下面三个字段摆放，见反编译源码
`resources/pvz_src/TowerDefenseInGamePacketShow.cs::UpdateSpriteLayout()`：

    ((Node2D)sprite).Position = config.packetAnimeOffset;   // 直接坐标，不乘 scale
    ((Node2D)sprite).Scale    = config.packetAnimeScale;    // 缩放

`packetAnimeOffset` 落在 `TowerDefenseInGamePacketShow.scn` 的 PreviewClip
(3,6)-(47,53)，即 44x47 的预览区；(21,23) 差不多正是它的中心。

v89 版本的本脚本只收「带 packetAnimeClip 的记录」，于是 53/59 株被写成
null，生成脚本只能对全部株硬编码 (21,23)/(0.5,0.5) —— 但实际上每株的
offset / scale 都不同（15~30 / 0.25~0.5）。v91 起改为：
  * 只要有 offset 或 scale 就收；clip 缺失时用 C# 默认值 "Idle"
  * 卡面名 -> 素材名走 plant_char_alias（Lmitater/Imitater 等）

用法：
    PYTHONPATH=tools python3 tools/extract_original_packet_cfg.py
"""
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from pvztool.formats import godot_res4 as G  # noqa: E402
from pvztool.animation.plant_char_alias import resolve  # noqa: E402

PCK_ROOT = os.path.join(ROOT, 'work', 'pck_extract', '.godot', 'exported',
                        'gameplay', 'Asset', 'Anime', 'Character', 'Plant')
OUT = os.path.join(ROOT, 'work', 'original_packet_cfg.json')
CATEGORIES_H = os.path.join(ROOT, 'native/src/orig/td_packet_categories.h')
PLANT_H = os.path.join(ROOT, 'native/src/orig/td_plant.h')
DEFAULT_CLIP = 'Idle'  # TowerDefensePacketConfig.cs:207 的 C# 字段初值

KEYS = ('packetAnimeClip', 'packetAnimeOffset', 'packetAnimeScale',
        'saveKey', 'name', 'levelSaveKey')


def original_pool_plants():
    """Original 卡池里、已在主表但不在 work/original_plants.json 的植物。

    v89 只把 59 株新植物补进主表；另有 4 株（豌豆射手 / 大喷菇 /
    忧郁菇 / 裂荚射手）本来就在主表里，却既没有 Custom0 也没有合成卡面，
    战斗种子栏 draw_original_plant_card() 会直接留空。这里把它们一并纳管，
    用同一套逆向参数补卡面。PlantPeaShooterBack 不在主表，排除。
    """
    cat = open(CATEGORIES_H, encoding='utf-8').read()
    pool = re.findall(r'^\s*\{"[^"]+",\s*"Original",\s*"(Plant\w+)"', cat, re.M)
    main = set(re.findall(r'\{\s*"(Plant\w+)"\s*,',
                          open(PLANT_H, encoding='utf-8').read()))
    known = set(json.load(open(os.path.join(ROOT, 'work', 'original_plants.json'),
                               encoding='utf-8')))
    return [n for n in dict.fromkeys(pool) if n in main and n not in known]


def find_packet_res(key):
    """在 Chapter0 / Cover 下找 <素材名>/Packet/Plant*.res（排除 Back）。"""
    material = resolve(key)
    for chap in ('Chapter0', 'Cover'):
        pattern = os.path.join(PCK_ROOT, chap, material, 'Packet', '*.res')
        for f in sorted(glob.glob(pattern)):
            if 'Back' not in os.path.basename(f):
                return f
    return None


def main():
    todo = json.load(open(os.path.join(ROOT, 'work', 'original_plants.json'),
                           encoding='utf-8'))
    extra = original_pool_plants()
    todo = list(dict.fromkeys(todo + extra))
    out = {}
    for name in todo:
        key = name[5:]
        path = find_packet_res(key)
        if not path:
            out[name] = None
            continue
        try:
            rec = None
            for _pth, _rtype, props in G.load_file(path).read_all():
                if 'packetAnimeOffset' not in props and 'packetAnimeScale' not in props:
                    continue
                rec = {k: props.get(k) for k in KEYS}
                # 53/59 株的 .res 不写 clip，用 C# 默认值；不要让下游再猜。
                rec['packetAnimeClip'] = rec.get('packetAnimeClip') or DEFAULT_CLIP
                rec['res'] = os.path.relpath(path, ROOT)
                break
            out[name] = rec
        except Exception as e:
            out[name] = {'err': '%s: %s' % (type(e).__name__, e)}

    ok = sum(1 for v in out.values() if v and v.get('packetAnimeOffset'))
    json.dump(out, open(OUT, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('Packet 配置: %d / %d 有真实 offset -> %s' % (ok, len(todo), OUT))
    missing = [k for k, v in out.items() if not v or not v.get('packetAnimeOffset')]
    if missing:
        print('  仍缺配置:', missing)
    for name in todo[:5]:
        v = out[name]
        print(' ', name, (v or {}).get('packetAnimeOffset'),
              (v or {}).get('packetAnimeScale'), (v or {}).get('packetAnimeClip'))


if __name__ == '__main__':
    main()
