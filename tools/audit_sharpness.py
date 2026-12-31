#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""audit_sharpness.py — 查「运行时放大」的僵尸（只读）。

`draw_zombie_sprite()` 的 scale = world_h * (544/600) / ref_h。>1 就是把烘好的
像素拉伸铺到屏幕上，越大越糊；1.0 以下才是缩小（清晰）。

ZSPR 里的 ref_h 是**烘焙像素**下的站立高。老表有一批行是 v80（烘焙密度 = 屏幕
密度）之前留下的：ref_h 只有 screen 需要的一半甚至 1/5，于是这些僵尸一直在被
放大 —— 这就是"天使/猫战士/小鬼/巨人这一批糊"的机械原因。

本脚本只读，输出：
  · 每行的 scale、理论 target（让 scale 恰好 *1.0* 的烘焙高度）、可行性
  · 汇总 JSON（默认写到系统 temp，不落 NAS）

用法：
  py -3.12 tools/audit_sharpness.py                  # 表格
  py -3.12 tools/audit_sharpness.py --json out.json  # 另存
  py -3.12 tools/audit_sharpness.py --only A,B       # 只看这些
"""
from __future__ import annotations

import argparse
import json
import re
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from pvztool.paths import ROOT  # noqa: E402

DATA_H = ROOT / 'native/src/animation/zombie_sprites_data.h'
ASSETS = ROOT / 'native/assets/game/zombies'
ANIME = ROOT / 'work/anime_out'

WORLD_SCALE = 544.0 / 600.0
PAGE_MAX = 2048          # PNG 页上限（package_data 会拦）
TARGET_MAX = 1024        # 超过这个高度的条带没有意义（PSV 纹理放不下 4 帧一页）
TOL = 1.02


def parse_all():
    text = DATA_H.read_text(encoding='utf-8')
    clips = []
    seg = text[text.find('static const struct ZSClip ZSCLIP'):]
    for m in re.finditer(r'\{\s*"zombies/([^/"]+)/([^"]+)\.png"\s*,\s*(\d+),', seg):
        clips.append({'folder': m.group(1), 'clip': m.group(2)[len(m.group(1)) + 1:],
                      'frames': int(m.group(3))})
    rows = []
    seg = text[text.find('static const struct ZSpr ZSPR'):]
    pat = re.compile(r'\{\s*"([A-Za-z0-9_]+)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*'
                     r'([\d.]+),\s*([\d.]+),\s*([\d.]+),')
    for m in pat.finditer(seg):
        rows.append({'folder': m.group(1),
                     'cw': float(m.group(2)), 'ch': float(m.group(3)),
                     'world_h': float(m.group(4)), 'ref_h': float(m.group(5)),
                     'foot_y': float(m.group(6)), 'ref_cx': float(m.group(7))})
    return clips, rows


def manifest_of(folder):
    p = ANIME / folder / 'manifest.json'
    if not p.is_file():
        return None
    try:
        return json.loads(p.read_text(encoding='utf-8'))
    except Exception:
        return None


def audit(only=()):
    _clips, rows = parse_all()
    out = []
    for r in rows:
        f = r['folder']
        if only and f not in only:
            continue
        scale = (r['world_h'] * WORLD_SCALE / r['ref_h']) if r['ref_h'] else 0.0
        man = manifest_of(f)
        art_h = None
        plan = None
        why = ''
        if man:
            st = man.get('stand')
            if st and len(st) == 4:
                art_h = float(st[3]) - float(st[1])
        if not (ASSETS / f).is_dir():
            why = '无资源目录'
        elif man is None:
            why = '无 manifest'
        elif not art_h or art_h <= 0:
            why = 'manifest 无 stand'
        else:
            target = int(round(r['ch'] * r['world_h'] * WORLD_SCALE / art_h))
            cw = float(man.get('cell_w') or r['cw'])
            ch = float(man.get('cell_h') or r['ch'])
            fw = max(1, int(round(cw * target / ch)))
            # 一页最多 4 帧：4*fw 必须 <= 2048，且 target <= 2048
            limit = min(TARGET_MAX, int(PAGE_MAX / 4.0 * ch / cw))
            capped = min(target, limit)
            plan = {'art_h': art_h, 'target': target, 'limit': limit,
                    'target_used': capped, 'fw': max(1, int(round(cw * capped / ch))),
                    'man_cw': cw, 'man_ch': ch}
            if capped < target:
                # scale 会停在 target / target_used：2048 页宽是硬上限
                why = '撞 2048 上限，最好只能做到 %.2fx' % (target / float(capped))
            if not (ANIME / f / ('%s_%s.png' % (f, 'Walk'))).is_file() and \
                    not (ASSETS / f / ('%s_Walk.png' % f)).is_file():
                pass
        out.append({'folder': f, 'scale': scale, 'cw': r['cw'], 'ch': r['ch'],
                    'world_h': r['world_h'], 'ref_h': r['ref_h'],
                    'art_h': art_h, 'plan': plan, 'why': why})
    out.sort(key=lambda x: -x['scale'])
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--only', default='')
    ap.add_argument('--json', type=Path,
                    default=Path(tempfile.gettempdir()) / 'pvz_sharpness.json')
    a = ap.parse_args()
    only = {x.strip() for x in a.only.split(',') if x.strip()}
    rows = audit(only)
    bad = [r for r in rows if r['scale'] > TOL]
    print('目录 %d，放大 %d（阈值 %.2f），最大 %.2fx'
          % (len(rows), len(bad), TOL, rows[0]['scale'] if rows else 0))
    print('%-38s %6s %6s %6s %6s %s' % ('folder', 'scale', 'ref_h', 'need', 'cell', '备注'))
    for r in bad:
        need = r['plan']['target_used'] if r['plan'] else 0
        cell = ('%.0fx%.0f' % (r['cw'], r['ch'])) if r['cw'] else '-'
        print('%-38s %6.2f %6.0f %6d %6s %s'
              % (r['folder'], r['scale'], r['ref_h'], need, cell, r['why']))
    ok = [r for r in rows if r['scale'] <= TOL]
    print('\n已经 1:1 或缩小：%d 个（例：%s）'
          % (len(ok), ', '.join(r['folder'] for r in ok[:6])))
    a.json.write_text(json.dumps(rows, ensure_ascii=False, indent=1), encoding='utf-8')
    print('JSON %s' % a.json)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
