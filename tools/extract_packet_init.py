#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""从 pck 的 TowerDefensePacketInit.json 读原作种子卡表（费用 / 解锁关卡）。

这份 JSON 是原作的**权威卡表**：每株植物的 cost（阳光价）、冷却、卡池、
以及解锁它所在的关卡。移植版主表缺的 7 株 cost 就该从这里取。
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from pvztool.animation import anime_extract as a  # noqa: E402

OUT = os.path.join(ROOT, 'work', 'packet_init.json')


def main():
    pck = a.Pck(str(a.DEFAULT_PCK))
    ent = pck.find('Asset/Config/Save/TowerDefensePacketInit.json')
    if not ent:
        raise SystemExit('TowerDefensePacketInit.json 不在 pck 内')
    raw = pck.read(ent)
    print('bytes', len(raw), 'head', raw[:60])
    open(os.path.join(ROOT, 'work', 'packet_init_raw.bin'), 'wb').write(raw)
    try:
        d = json.loads(raw.decode('utf-8'))
        json.dump(d, open(OUT, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('解析成功 -> %s' % OUT)
        print('type', type(d).__name__, 'len', len(d))
        if isinstance(d, dict):
            ks = list(d)[:6]
            for k in ks:
                print(' ', k, str(d[k])[:220])
        else:
            print(json.dumps(d[0], ensure_ascii=False)[:600])
    except Exception as e:
        print('JSON 解析失败：%s: %s' % (type(e).__name__, e))


if __name__ == '__main__':
    main()
