#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""import_baked_variants.py — 把重烘产物批量并进正式僵尸资源（可回滚）。

口径
----
1. 只覆盖**已存在**的文件，绝不新增 ZSCLIP / ZSPR 行（索引零漂移）；
2. 覆盖前把受影响的角色目录整体备份到 `--backup`，并写一份清单；
3. 逐张校验：像素尺寸必须和旧文件完全一致（几何不变是前提），
   不一致直接中止，不留半套资源；
4. 幂等：同一批重复跑结果相同。

用法
  # 预演（只报告，不写）
  python3 tools/import_baked_variants.py --stage C:/Temp/pvz_variants

  # 真正导入（自动备份到 work/backup-variants-<时间戳>）
  python3 tools/import_baked_variants.py --stage C:/Temp/pvz_variants --write
"""
import argparse
import json
import os
import shutil
import sys
import time
from pathlib import Path

from PIL import Image  # noqa: E402
Image.MAX_IMAGE_PIXELS = None

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / 'native/assets/game/zombies'


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--stage', type=Path, required=True, help='重烘产物目录')
    ap.add_argument('--assets', type=Path, default=ASSETS)
    ap.add_argument('--backup', type=Path, default=None,
                    help='备份目录（默认 work/backup-variants-<时间戳>）')
    ap.add_argument('--write', action='store_true', help='真正写入（否则只预演）')
    a = ap.parse_args()

    if not a.stage.is_dir():
        sys.exit('stage 目录不存在：%s' % a.stage)

    pngs = sorted(p for p in a.stage.rglob('*.png'))
    if not pngs:
        sys.exit('stage 里没有 PNG')

    plan, missing, mismatch, created = [], [], [], []
    for p in pngs:
        rel = p.relative_to(a.stage)
        dst = a.assets / rel
        if not dst.is_file():
            # 分层条（__nohead / __planthead / __armor_* 等）本来就是新增文件：
            # 只要同名的「基础 body 条」存在就允许创建 —— 运行时按
            # <body>__<layer>.png 找层，几何/帧序都随 body，不需要改表。
            stem = rel.name
            if '__' in stem:
                base_path = dst.with_name(stem.split('__')[0] + '.png')
                if base_path.is_file():
                    created.append((p, dst, rel))
                    continue
            missing.append(str(rel))
            continue
        with Image.open(p) as n, Image.open(dst) as o:
            if n.size != o.size:
                mismatch.append('%s %s != %s' % (rel, n.size, o.size))
                continue
        plan.append((p, dst, rel))

    dirs = sorted({rel.parts[0] for _s, _d, rel in plan})
    new_dirs = sorted({rel.parts[0] for _s, _d, rel in created})
    print('[import] 覆盖 %d 张 / 新增层条 %d 张 / %d 个角色目录'
          % (len(plan), len(created), len(set(dirs) | set(new_dirs))))
    if missing:
        print('[import] 正式资源里没有（跳过，不会新建）：%d 张' % len(missing))
        for m in missing[:8]:
            print('    ', m)
    if mismatch:
        print('[import] 尺寸不一致（中止）：%d 张' % len(mismatch))
        for m in mismatch[:8]:
            print('    ', m)
        return 3
    if not plan and not created:
        return 0

    for d in dirs:
        n = sum(1 for _s, _x, rel in plan if rel.parts[0] == d)
        print('   %-34s 覆盖 %3d 张' % (d, n))
    for d in new_dirs:
        n = sum(1 for _s, _x, rel in created if rel.parts[0] == d)
        print('   %-34s 新增 %3d 层条' % (d, n))

    if not a.write:
        print('[import] 预演结束，未写入。加 --write 执行导入。')
        return 0

    stamp = time.strftime('%Y%m%d-%H%M%S')
    backup = a.backup or (ROOT / 'work' / ('backup-variants-%s' % stamp))
    backup.mkdir(parents=True, exist_ok=True)
    manifest = []
    for d in sorted(set(dirs) | set(new_dirs)):
        src_dir = a.assets / d
        dst_dir = backup / d
        if dst_dir.exists():
            shutil.rmtree(dst_dir)
        shutil.copytree(src_dir, dst_dir)
    for src, dst, rel in plan + created:
        shutil.copy2(src, dst)
        manifest.append(str(rel))
    (backup / 'manifest.json').write_text(
        json.dumps({'imported': manifest, 'count': len(manifest)},
                   ensure_ascii=False, indent=1), encoding='utf-8')
    print('[import] 已写入 %d 张，备份在 %s' % (len(manifest), backup))
    return 0


if __name__ == '__main__':
    sys.exit(main())
