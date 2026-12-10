#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
update_manifests.py — 给已抽出的角色 manifest.json 回填「逐帧事件 / clip_groups」。

事件信息只来自 .res（不需要再解码图集），所以这个脚本很快，可以反复跑：
  1. 扫描 <out> 下每个 <Char>/manifest.json；
  2. 用 manifest['path'] 回 pck 读对应 .res，重新解析 events / clip_groups；
  3. 原地更新 manifest.json（strip PNG 不动）。

用法
  python update_manifests.py [--out OUT] [--pck PCK]
"""
import sys, os, json, argparse, re
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pck_tool import Pck
import godot_res4
from anime_extract import get_clips, parse_res

DEFAULT_PCK = r"Q:/pvzHE_psv/PVZ_Hybrid/植物大战僵尸杂交重制版/植物大战僵尸杂交版发布版0.30.0.Csharp.pck"
DEFAULT_OUT = "Q:/pvzHE_psv/work/anime_out"


def parse_events(props):
    raw = props.get('events')
    out = []
    if isinstance(raw, (list, tuple)):
        for fi, lst in enumerate(raw):
            if not lst:
                continue
            for item in lst:
                d = item['__dict__'] if isinstance(item, dict) and '__dict__' in item else item
                if not isinstance(d, dict):
                    continue
                cmd = d.get('"Command"', d.get('Command'))
                arg = d.get('"Argument"', d.get('Argument'))
                out.append({'frame': fi, 'command': cmd, 'argument': arg})
    return out


def clip_groups_of(clips):
    def split_prefix(name):
        m = re.match(r'^([A-Z][a-z]+)', name)
        return m.group(1) if m else name
    g = {}
    for c in clips:
        g.setdefault(split_prefix(c), []).append(c)
    return g


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=DEFAULT_OUT)
    ap.add_argument('--pck', default=DEFAULT_PCK)
    a = ap.parse_args()
    pck = Pck(a.pck)
    ents = {e['path']: e for e in pck.entries}

    n = 0
    for d in sorted(os.listdir(a.out)):
        mp = os.path.join(a.out, d, 'manifest.json')
        if not os.path.exists(mp):
            continue
        m = json.load(open(mp, encoding='utf-8'))
        res_path = m.get('path')
        e = ents.get(res_path)
        if e is None:
            print('[skip] %s: res not found in pck (%s)' % (d, res_path))
            continue
        props = parse_res(pck.read(e))
        clips = get_clips(props)
        events = parse_events(props)
        groups = clip_groups_of(clips.keys())
        # 回填
        m['events'] = events
        m['clip_groups'] = groups
        for clip, (f0, f1) in clips.items():
            if clip in m['clips']:
                m['clips'][clip]['events'] = [
                    {'rel': ev['frame'] - f0, 'command': ev['command'], 'argument': ev['argument']}
                    for ev in events if f0 <= ev['frame'] <= f1
                ]
        json.dump(m, open(mp, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        n += 1
    pck.close()
    print('[done] updated %d manifests (events + clip_groups)' % n)


if __name__ == '__main__':
    main()
