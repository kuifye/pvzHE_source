#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""为「全部未入主表植物」提取 Packet 卡片配置（offset/scale/clip）。

依赖预建的 Packet .res 索引 work/_packet_res_index.json（PlantXxx -> 路径）。
优先精确匹配 Plant<key>.res，其次按 EXTRA_ALIAS 素材名兜底。

用法：
    py tools/extract_all_packet_cfg.py
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from pvztool.formats import godot_res4 as G

INDEX = os.path.join(ROOT, 'work', '_packet_res_index.json')
OUT = os.path.join(ROOT, 'work', 'all_packet_cfg.json')
TODO = os.path.join(ROOT, 'work', '_todo_plants.json')
DEFAULT_CLIP = 'Idle'

KEYS = ('packetAnimeClip', 'packetAnimeOffset', 'packetAnimeScale',
        'saveKey', 'name', 'levelSaveKey')

# 卡面名 -> 素材名（保龄球变体共享 WallnutShooter / 坚果素材）
EXTRA_ALIAS = {
    'BowlingWallnutShooterBoom': 'WallnutShooter',
    'BowlingWallnutShooterNormal': 'WallnutShooter',
    'FirenutBowling': 'Firenut',
    'IcenutBowling': 'Icenut',
    'JalaNutBowling': 'JalaNut',
    'MagnetnutBowling': 'Magnetnut',
    'MelonnutBowling': 'Melonnut',
    'VIPNutBowling': 'VIPNut',
    'WallnutHoleBowling': 'WallnutHole',
    'WallnutSquashBowling': 'WallnutSquash',
    'WallnutZBowling': 'WallnutZ',
}


def main():
    idx = json.load(open(INDEX, encoding='utf-8'))
    todo = json.load(open(TODO, encoding='utf-8'))
    out = {}
    for name in todo:
        key = name[5:]
        # 1) 精确文件名
        path = idx.get(name)
        # 2) 别名素材
        if not path:
            alias = EXTRA_ALIAS.get(key)
            if alias:
                path = idx.get('Plant' + alias)
        if not path:
            out[name] = None
            continue
        try:
            rec = None
            for _pth, _rtype, props in G.load_file(path).read_all():
                if 'packetAnimeOffset' not in props and 'packetAnimeScale' not in props:
                    continue
                rec = {k: props.get(k) for k in KEYS}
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
        print('仍缺配置 %d 株:' % len(missing))
        for m in missing:
            print('   ', m, '->', (out[m] or {}).get('err', '无 res'))


if __name__ == '__main__':
    main()
