#!/usr/bin/env python3
"""解出 pck 里的配置类资源（不含贴图/音频），供 Godot 读取或直接用。

用法（在 3.10 上跑更快）:
  python3 tools/extract_configs.py [--all]
"""
import sys, os, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PCK = os.path.join(ROOT, 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
OUT = os.path.join(ROOT, 'work/pck_extract')
KEEP = ('.res', '.tres', '.json', '.import', '.remap', '.cfg', '.binary', '.dat', '.gdc', '.scn', '.tscn', '.gde')


def main():
    p = Pck(PCK)
    os.makedirs(OUT, exist_ok=True)
    t = time.time()
    n = 0
    for e in p.entries:
        if not e['path'].endswith(KEEP):
            continue
        rel = e['path'].replace('res://', '').lstrip('/')
        dst = os.path.join(OUT, rel)
        d = os.path.dirname(dst)
        if d and not os.path.isdir(d):
            os.makedirs(d, exist_ok=True)
        with open(dst, 'wb') as f:
            f.write(p.read(e))
        n += 1
        if n % 2000 == 0:
            print('  ...', n, '%.1fs' % (time.time() - t), flush=True)
    print('extracted', n, 'files in %.1fs' % (time.time() - t))
    p.close()


if __name__ == '__main__':
    main()
