#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""extract_all_zombies.py — 枚举 pck 里的角色动画 .res 并导出精灵条。

anime_extract.py 的 list_chars 用 `parent == base` 过滤，会漏掉
「父目录是章节名、资源名是 ZombieXxx」的僵尸（如
.../Zombie/Chapter1/Normal/ZombieNormal.res）。本脚本直接扫描
`Anime/Character/{Zombie,Plant}/.../*.res`，排除 Config/Packet/Scene/Armor/
DamagePoint/StateMachine/ComponentSet/Animation 等附属资源，
对其余逐个调用 export_character（它会自行跳过无 clips 的纯配置）。

支持分片并行：--of M --chunk N 只处理 hash(base)%M == N 的那些，
可启动 M 个进程并发跑（各处理互不重叠，文件夹按 base 命名不冲突）。
支持断点续抽：--resume 跳过已经产出 manifest.json 的角色。

用法：
  python3 tools/extract_all_zombies.py                        # 全部僵尸
  python3 tools/extract_all_zombies.py --type plant --resume   # 植物（续抽）
  python3 tools/extract_all_zombies.py --only ZombieNormal,ZombieImp
  python3 tools/extract_all_zombies.py --of 8 --chunk 0        # 分片并发
"""
import os
import sys
import time
import json
import hashlib
import argparse

# 工程根从脚本自身位置推导：脚本在 <root>/tools/ 下。
_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/')
HERE = _ROOT + '/tools'
sys.path.insert(0, HERE)
from anime_extract import Pck, Atlas, GlobalAtlasManifest, export_character
from pvztool.paths import default_pck

ATLAS = ('.godot/imported/AdobeAnimateVisualTextureArray.png-'
         '8715e364d35f68768e479fefe3c2387b.s3tc.ctexarray')
MANIFEST = 'addons/AdobeAnimateEditor/GeneratedAtlas/AdobeAnimateGlobalAtlasManifest.tres'
OUT = _ROOT + '/work/anime_out'

EXCLUDE = ('/Config/', '/Packet/', '/Scene/', '/Armor/', '/DamagePoint/',
           'StateMachine', 'ComponentSet', 'Animation')

# Boss 类是多部件特殊实体（单条 Death 达 33MB、cell 1891×1247），
# 不走通用 draw_zombie_sprite，且栅格化极慢（单角色数百秒）会阻塞后续普通僵尸。
# 提取时直接跳过，避免 chunk 卡死在 Boss 上。
BOSS_NAMES = ('ZombieBoss', 'ZombieBossDave', 'ZombieBossEdgarII',
              'ZombieBossDriver', 'ZombieBossDriverDave')

KINDS = {'zombie': '/Character/Zombie/', 'plant': '/Character/Plant/'}


def is_char_res(p, kinds):
    if not p.endswith('.res') or 'Asset/Anime/Character/' not in p:
        return False
    if not any(k in p for k in kinds):
        return False
    for x in EXCLUDE:
        if x in p:
            return False
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--of', type=int, default=1)
    ap.add_argument('--chunk', type=int, default=0)
    ap.add_argument('--type', default='zombie', choices=('zombie', 'plant', 'all'))
    ap.add_argument('--only', default='')
    ap.add_argument('--out', default=OUT)
    ap.add_argument('--pck', default=str(default_pck()))
    ap.add_argument('--resume', action='store_true',
                    help='跳过已产出 manifest.json 的角色')
    ap.add_argument('--report', default='',
                    help='把每个角色的耗时/体积写成 json（默认 <out>/_extract_report.json）')
    a = ap.parse_args()

    kinds = tuple(KINDS.values()) if a.type == 'all' else (KINDS[a.type],)
    only = {x.strip() for x in a.only.split(',') if x.strip()}

    t0 = time.time()
    if not os.path.isfile(a.pck):
        sys.exit('pck not found: %s' % a.pck)
    pck = Pck(a.pck)
    print('[pck] %d entries (%.1fs) %s' % (len(pck.entries), time.time() - t0,
                                           os.path.basename(a.pck)))
    atlas = Atlas(pck.read(pck.find(ATLAS)))
    manifest_obj = GlobalAtlasManifest(
        pck.read(pck.find(MANIFEST)).decode('utf-8', 'replace'))
    print('[ready] %.1fs  type=%s  out=%s' % (time.time() - t0, a.type, a.out))

    # 收集角色（同名 base 只取第一次出现的路径）
    jobs = []
    seen = set()
    for e in pck.entries:
        p = e['path']
        if not is_char_res(p, kinds):
            continue
        base = os.path.basename(p)[:-4]
        if base in BOSS_NAMES or base in seen:
            continue
        if only and base not in only:
            continue
        seen.add(base)
        if a.of > 1:
            h = int(hashlib.md5(base.encode()).hexdigest(), 16)
            if h % a.of != a.chunk:
                continue
        jobs.append((base, e))

    print('[jobs] %d 个角色' % len(jobs))
    os.makedirs(a.out, exist_ok=True)

    done = skip = resume = err = 0
    slow = []
    rows = []
    for base, e in jobs:
        mpath = os.path.join(a.out, base, 'manifest.json')
        if a.resume and os.path.isfile(mpath):
            resume += 1
            continue
        t1 = time.time()
        try:
            m = export_character(pck, atlas, manifest_obj, e, a.out)
        except Exception as ex:
            err += 1
            print('[err] %s: %s' % (base, ex))
            continue
        dt = time.time() - t1
        if not m:
            skip += 1
            print('[skip] %s（无 clips / 不在 manifest）' % base)
            continue
        done += 1
        slow.append((dt, base))
        rows.append({'name': base, 'sec': round(dt, 2),
                     'clips': len(m.get('clips') or {}),
                     'cell_w': m.get('cell_w'), 'cell_h': m.get('cell_h')})
        elapsed = time.time() - t0
        avg = elapsed / max(1, done + err)
        eta = avg * (len(jobs) - done - skip - err - resume)
        if done % 5 == 0 or dt > 25:
            print('[%3d/%3d] %-28s %5.1fs  avg %.1fs  eta %.0fs  atlas=%d'
                  % (done, len(jobs), base, dt, avg, eta, atlas.loaded()))

    print('[done] exported=%d skip=%d resume=%d err=%d (%.1fs)'
          % (done, skip, resume, err, time.time() - t0))
    if slow:
        slow.sort(reverse=True)
        print('[slowest] ' + ', '.join('%s %.1fs' % (n, d) for d, n in slow[:6]))

    rp = a.report or os.path.join(a.out, '_extract_report.json')
    try:
        old = []
        if os.path.isfile(rp):
            old = json.load(open(rp, encoding='utf-8')).get('rows') or []
        merged = {r['name']: r for r in old}
        for r in rows:
            merged[r['name']] = r
        json.dump({'rows': sorted(merged.values(), key=lambda r: r['name'])},
                  open(rp, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('[report] %s（%d 条）' % (rp, len(merged)))
    except Exception as ex:
        print('[report] 写入失败：%s' % ex)


if __name__ == '__main__':
    main()
