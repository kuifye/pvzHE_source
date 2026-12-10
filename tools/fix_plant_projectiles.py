# -*- coding: utf-8 -*-
"""fix_plant_projectiles.py —— 按审计结果修正 TD_PLANTS[].projectile

只改每行第 6 个数值字段（projectile），其余字节不动（保留手写注释与格式）。
真实弹种见 tools/audit_plant_projectiles.py 的说明。

用法：
  python tools/fix_plant_projectiles.py            # 预演（打印将改的行）
  python tools/fix_plant_projectiles.py --apply    # 落盘（先备份到 native/backup-projectile-<date>/）
"""
import json
import os
import re
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit_plant_projectiles as A


def main():
    apply = '--apply' in sys.argv
    plants = A.load_json('plant_full.json')
    attrs = A.load_json('plant_attrs.json')
    txt, projs, rows = A.parse_header()
    tr = A.truth_table(projs, plants, attrs, rows)

    edits = []
    for name, cn, rest, start, end in rows:
        d = tr.get(name)
        if not d:
            continue
        want_idx = d['idx'] if d['idx'] is not None else 0
        if want_idx == d['cur']:
            continue
        fields = rest.split(',')
        assert len(fields) >= 6, name
        assert fields[5].strip() == str(d['cur']), (name, fields[5])
        assert rest in txt[start:end], name      # 偏移量必须落在本行内
        fields[5] = ' %d' % want_idx
        new_rest = ','.join(fields)
        edits.append((start, end, txt[start:end], rest, new_rest, name, d))

    print('将修改 %d 行' % len(edits))
    for _s, _e, _old, rest, new_rest, name, d in edits:
        print('  %-32s %-14s %s -> %s (%s)'
              % (name, d['cn'], d['cur'], d['idx'] if d['idx'] is not None else 0,
                 d['want'] or '无弹道'))
    if not apply:
        print('\n（预演，未写盘；加 --apply 落盘）')
        return 0

    out = txt
    for start, end, old, rest, new_rest, _n, _d in reversed(edits):
        assert out[start:end] == old
        out = out[:start] + old.replace(rest, new_rest, 1) + out[end:]

    bak = os.path.join(A.ROOT, 'native', 'backup-projectile-%s' % time.strftime('%Y%m%d'))
    os.makedirs(bak, exist_ok=True)
    shutil.copy2(A.HDR, os.path.join(bak, 'td_plant.h'))
    open(A.HDR, 'w', encoding='utf-8', newline='').write(out)
    print('\n已写入 %s\n备份 -> %s' % (A.HDR, bak))
    return 0


if __name__ == '__main__':
    sys.exit(main())
