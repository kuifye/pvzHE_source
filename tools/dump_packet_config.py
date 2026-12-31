#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""探查：读 Packet .res 里 characterConfig 外链的完整内容（cost 在那里）。

Packet .res 只存 `characterConfig = {"__external_index__": 3}`，真正的
cost / hitpoints / fireInterval 等字段在这个外链资源里。
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from pvztool.formats import godot_res4 as G  # noqa: E402
import extract_original_packet_cfg as E  # noqa: E402

KEYS = ('cost', 'hitpoints', 'packetCooldown', 'fireInterval', 'fireNum',
        'projectileName', 'produceInterval', 'sunNum', 'name', 'cls')


def main():
    names = sys.argv[1:] or ['Cornpult', 'Blover', 'Cabbagepult', 'Caltrop',
                             'MagnetsShroom', 'Umbrellaleaf', 'Lmitater',
                             'PeaShooter']
    for key in names:
        path = E.find_packet_res(key)
        if not path:
            print('=== %s === no Packet res' % key)
            continue
        print('=== %s === %s' % (key, os.path.relpath(path, ROOT)))
        pr = G.load_file(path)
        for pth, rtype, props in pr.read_all():
            for k, v in props.items():
                if k in ('script', 'metadata/_custom_type_script'):
                    continue
                print('   %-22s %s' % (k, str(v)[:140]))


if __name__ == '__main__':
    main()
