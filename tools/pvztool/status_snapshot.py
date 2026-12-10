#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""自动采集工程现状数值，生成 docs/现状数据-自动采集.md。

目的：过去各份 md 里的「22,440 行 / 38 .c」「135 个 .py」「62 OK」等数字
都是某个时点手抄的，很快就过期且互相矛盾。本脚本用同一套口径重新量一遍，
让所有状态文档引用同一份可重跑的数据。

用法（工程根目录）：
    PYTHONPATH=tools python3 -m pvztool.status_snapshot
    PYTHONPATH=tools python3 -m pvztool.status_snapshot --output docs/自定义.md

纯标准库；不依赖 Pillow，Windows 本机与构建机都能跑。
"""
from __future__ import annotations

import argparse
import datetime
import json
import re
import struct
import subprocess
import zipfile
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_OUT = ROOT / 'docs' / '现状数据-自动采集.md'


def count_lines(paths) -> int:
    total = 0
    for p in paths:
        total += len(p.read_text(encoding='utf-8', errors='replace').splitlines())
    return total


def macro_int(text: str, name: str):
    m = re.search(r'#define\s+' + re.escape(name) + r'\s+(\d+)', text)
    return int(m.group(1)) if m else None


def sfo_fields(vpk: Path) -> dict:
    try:
        with zipfile.ZipFile(vpk) as z:
            d = z.read('sce_sys/param.sfo')
    except Exception as exc:
        return {'error': f'{type(exc).__name__}: {exc}'}
    key_base, val_base, n = struct.unpack_from('<III', d, 8)
    out = {}
    for i in range(n):
        ko, _align, ktype, vlen, _total, vo = struct.unpack_from('<HBBIII', d, 20 + 16 * i)
        key = d[key_base + ko:].split(b'\0')[0].decode(errors='replace')
        if ktype == 2:
            out[key] = d[val_base + vo:val_base + vo + vlen].rstrip(b'\0').decode(errors='replace')
    return out


def git(*args) -> str:
    try:
        return subprocess.run(
            ['git', '-C', str(ROOT), '-c', 'safe.directory=*', *args],
            capture_output=True, text=True, timeout=30, check=False,
        ).stdout.strip()
    except Exception as exc:
        return f'({type(exc).__name__}: {exc})'


def collect(release_dir=None) -> dict:
    src = ROOT / 'native' / 'src'
    cfiles = sorted(src.rglob('*.c'))
    hfiles = sorted(src.rglob('*.h'))
    per_dir = Counter(str(p.parent.relative_to(src)).replace('\\', '/') for p in cfiles + hfiles)

    tools = ROOT / 'tools'
    pyfiles = sorted(tools.rglob('*.py'))
    tests = sorted((tools / 'pvztool' / 'tests').glob('test_*.py'))

    zombies = ROOT / 'native' / 'assets' / 'game' / 'zombies'
    plants = ROOT / 'native' / 'assets' / 'game' / 'plants_anim'
    pack_z = ROOT / 'vpk' / 'PVZH' / 'assets' / 'game' / 'zombies'
    pack_p = ROOT / 'vpk' / 'PVZH' / 'assets' / 'game' / 'plants_anim'
    gen = ROOT / 'native' / 'generated' / 'animate'

    def stat(d: Path):
        if not d.is_dir():
            return {'dirs': 0, 'png': 0, 'anim': 0, 'json': 0}
        return {
            'dirs': len([x for x in d.iterdir() if x.is_dir()]),
            'png': len(list(d.rglob('*.png'))),
            'anim': len(list(d.rglob('*.anim'))),
            'json': len(list(d.rglob('*.json'))),
        }

    anim = ROOT / 'native' / 'src' / 'animation'
    zs = (anim / 'zombie_sprites_data.h').read_text(encoding='utf-8', errors='replace')
    clipcat = (anim / 'zombie_clip_catalog.h').read_text(encoding='utf-8', errors='replace')
    i = zs.find('static const struct ZSClip ZSCLIP[]')
    j = zs.find('};', i)
    zsclip_rows = sum(1 for l in zs[i:j].splitlines() if l.strip().startswith('{'))

    catalog = ''.join((anim / n).read_text(encoding='utf-8', errors='replace')
                      for n in ('zombie_sprites_data.h', 'zombie_disco_extra.h', 'zombie_digger_extra.h'))
    clip_refs = set(re.findall(r'"(zombies/[^"]+\.png)"', catalog))
    have = {'zombies/' + p.relative_to(zombies).as_posix() for p in zombies.rglob('*.png')}
    norm = {re.sub(r'__(?:armor_[^/]+|shield(?:_front)?|noimp)(?=\.png$)', '', r) for r in have}
    absent = sorted(c for c in clip_refs if c not in have and c not in norm)

    def table_lines(name):
        p = ROOT / 'native' / 'src' / 'orig' / name
        return len(p.read_text(encoding='utf-8', errors='replace').splitlines()) if p.exists() else 0

    vpks = []
    for p in sorted((ROOT / 'vpk').glob('*.vpk'), key=lambda x: -x.stat().st_mtime)[:6]:
        vpks.append({
            'name': p.name, 'size': p.stat().st_size,
            'mtime': datetime.datetime.fromtimestamp(p.stat().st_mtime).strftime('%Y-%m-%d %H:%M'),
            'sfo': sfo_fields(p),
        })

    manifest_path = ROOT / 'handle_bake' / 'zombie_handmade' / 'MANIFEST.json'
    if not manifest_path.exists():  # 迁移过渡期兼容
        manifest_path = ROOT / 'assets-src' / 'zombie_handmade' / 'MANIFEST.json'
    manifest = json.loads(manifest_path.read_text(encoding='utf-8')) if manifest_path.exists() else {}

    status = git('status', '--short').splitlines()
    release = Path(release_dir) if release_dir else None
    release_audit = json.loads((release / 'package-audit.json').read_text()) if release and (release / 'package-audit.json').is_file() else None
    return {
        'release_dir': str(release) if release else None, 'release_audit': release_audit,
        'now': datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
        'code': {
            'c': len(cfiles), 'h': len(hfiles), 'lines': count_lines(cfiles + hfiles),
            'per_dir': dict(sorted(per_dir.items())),
        },
        'tools': {
            'py': len(pyfiles),
            'root_py': len(list(tools.glob('*.py'))),
            'pvztool_py': len(list((tools / 'pvztool').rglob('*.py'))),
            'tests': len(tests),
            'root_py_today': sum(1 for p in tools.glob('*.py')
                                 if datetime.datetime.fromtimestamp(p.stat().st_mtime).date()
                                 == datetime.date.today()),
            'catalog_json': (tools / 'catalog.json').stat().st_mtime
                            if (tools / 'catalog.json').exists() else None,
        },
        'assets': {
            'zombies': stat(zombies), 'plants': stat(plants),
            'pack_zombies': stat(pack_z), 'pack_plants': stat(pack_p), 'generated': stat(gen),
        },
        'index': {
            'zs_count': macro_int(zs, 'ZS_COUNT'),
            'zsclip_rows': zsclip_rows,
            'zombie_clip_count': macro_int(clipcat, 'ZOMBIE_CLIP_COUNT'),
            'catalog_clip_refs': len(clip_refs), 'catalog_absent': len(absent),
        },
        'tables': {n: table_lines(n) for n in (
            'td_plant.h', 'td_zombie.h', 'td_packet.h', 'td_levels_data.h',
            'td_plant_unlocks.h', 'td_mode_levels.h', 'td_conveyor_config.h')},
        'vpks': vpks,
        'handmade': manifest.get('counts', {}),
        'git': {
            'last': git('log', '-1', '--format=%h %ai %s'),
            'status_lines': len(status),
            'modified': sum(1 for l in status if l.startswith(' M') or l.startswith('M')),
            'untracked': sum(1 for l in status if l.startswith('??')),
        },
    }


def render(d: dict) -> str:
    L = []
    a = L.append
    a('# 现状数据（自动采集）')
    a('')
    a(f'> 采集时间：**{d["now"]}**；由 `tools/pvztool/status_snapshot.py` 生成。')
    a('> **本文件是所有状态文档的唯一数值口径。** 重跑一条命令即可刷新：')
    a('> `PYTHONPATH=tools python3 -m pvztool.status_snapshot`')
    a('> 定性判断（哪些功能做到哪一步）见 [功能实现状态矩阵.md](功能实现状态矩阵.md)；')
    a('> 背景、版本沿革与决策见 [../PVZ-PSV-02-当前情况.md](../PVZ-PSV-02-当前情况.md)。')
    a('')
    a('> 工程处于**持续推进中**，多实例并行改动，数字随时会变。任何 md 里与本文件不一致')
    a('> 的手抄数值以本文件为准；本文件过期时先重跑脚本，不要在别的文档里手工改数。')
    a('')
    if d.get('release_audit'):
        r=d['release_audit']
        a('## 本次指定交付（由 package-audit.json 读取）')
        a('')
        a(f'- 目录：`{d["release_dir"]}`')
        a(f'- VPK：{r["vpk_bytes"]:,} bytes；数据包安装文件：{r["data_bytes"]:,} bytes')
        a(f'- 容器内动画页：{r["packed_pages"]:,}；本次新改动真机验证：{r["real_device_verified"]}')
        a('- 下方默认 `vpk/PVZH` 是工作目录统计，不代表本次指定交付目录。')
        a('')
    a('## 1. 源码规模')
    a('')
    c = d['code']
    a(f'- **{c["c"]} 个 `.c` + {c["h"]} 个 `.h` / {c["lines"]:,} 行**（`native/src/` 全递归）')
    a('')
    a('| 目录 | 文件数 |')
    a('|---|---|')
    for k, v in c['per_dir'].items():
        a(f'| `native/src/{k}` | {v} |')
    a('')
    a('## 2. 工具链规模')
    a('')
    t = d['tools']
    a(f'- `tools/` 共 **{t["py"]} 个 `.py`**：根目录 {t["root_py"]}、`pvztool/` {t["pvztool_py"]}，其余在子目录')
    a(f'- `tools/pvztool/tests/test_*.py`：**{t["tests"]} 个**回归测试文件')
    a(f'- 今天新增/改动的根目录脚本：**{t["root_py_today"]} 个**（`tools/AGENTS.md` 要求实现进 `pvztool/`，此项为治理观察值）')
    if t['catalog_json']:
        stamp = datetime.datetime.fromtimestamp(t['catalog_json']).strftime('%Y-%m-%d %H:%M')
        a(f'- `tools/catalog.json` 最后生成：**{stamp}**（改动工具入口后需按 AGENTS.md 重生成）')
    a('')
    a('## 3. 美术资产规模')
    a('')
    s = d['assets']
    rows = [
        ('僵尸正式源 `native/assets/game/zombies`', s['zombies']),
        ('植物分页正式源 `native/assets/game/plants_anim`', s['plants']),
        ('`native/generated/animate`', s['generated']),
        ('数据包 `vpk/PVZH/assets/game/zombies`', s['pack_zombies']),
        ('数据包 `vpk/PVZH/assets/game/plants_anim`', s['pack_plants']),
    ]
    a('| 位置 | 目录 | PNG | .anim | .json |')
    a('|---|---|---|---|---|')
    for name, v in rows:
        a(f'| {name} | {v["dirs"]} | {v["png"]} | {v["anim"]} | {v["json"]} |')
    a('')
    idx = d['index']
    a(f'- 索引契约：`ZS_COUNT={idx["zs_count"]}` / `ZSCLIP {idx["zsclip_rows"]} 行` / '
      f'`ZOMBIE_CLIP_COUNT={idx["zombie_clip_count"]}`；catalog 引用 {idx["catalog_clip_refs"]} 条，'
      f'缺源 **{idx["catalog_absent"]} 条**')
    hm = d['handmade']
    if hm:
        a(f'- 僵尸手工素材层 `handle_bake/zombie_handmade/`：**{hm.get("handmade_directories", 0)} 目录 / '
          f'{hm.get("sprites", 0)} PNG / {hm.get("bytes", 0)/1024/1024:.1f} MiB**（不可重建，必须入库）')
    a('')
    a('## 4. 数据表（`native/src/orig/`，行数）')
    a('')
    a('| 表 | 行数 |')
    a('|---|---|')
    for k, v in d['tables'].items():
        a(f'| `{k}` | {v} |')
    a('')
    a('## 5. 交付包（最近 6 个 VPK）')
    a('')
    a('| 文件 | 大小 | 时间 | TITLE_ID | APP_VER | VERSION | CONTENT_ID |')
    a('|---|---|---|---|---|---|---|')
    for v in d['vpks']:
        sfo = v['sfo']
        if 'error' in sfo:
            a(f'| `{v["name"]}` | {v["size"]:,} | {v["mtime"]} | 读取失败：{sfo["error"]} | | | |')
            continue
        a(f'| `{v["name"]}` | {v["size"]:,} | {v["mtime"]} | '
          f'{sfo.get("TITLE_ID", "")} | {sfo.get("APP_VER", "")} | '
          f'{sfo.get("VERSION", "")} | {sfo.get("CONTENT_ID", "")} |')
    a('')
    a('> 红线以 [../PVZ-PSV-01-目标.md](../PVZ-PSV-01-目标.md) §4 为准：'
      '`APP_VER/VERSION=0.01`、`CONTENT_ID=HB0001-PVZHYB010_-0000000000000000`。'
      '若上表与红线不一致，属**待确认偏差**，不要照抄进其它文档当作既定规范。')
    a('')
    a('## 6. 版本控制')
    a('')
    g = d['git']
    a(f'- 最近提交：`{g["last"]}`')
    a(f'- 工作区：**{g["modified"]} 个已修改 + {g["untracked"]} 个未跟踪**（共 {g["status_lines"]} 条）')
    a('')
    a('## 7. 复现命令')
    a('')
    a('```sh')
    a('cd /mnt/misc/pvzHE_psv   # 或 Q:\\pvzHE_psv')
    a('PYTHONPATH=tools python3 -m pvztool.status_snapshot')
    a('PYTHONPATH=tools python3 -m pvztool.animation.zombie_handmade check')
    a('python3 tools/check_plants_anim.py --plants-dir native/assets/game/plants_anim')
    a('```')
    a('')
    return '\n'.join(L) + '\n'


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output', type=Path, default=DEFAULT_OUT)
    p.add_argument('--release-dir', type=Path, help='Optional audited Alpha release; does not replace source/work-directory counts')
    args = p.parse_args()
    data = collect(args.release_dir)
    out = args.output if args.output.is_absolute() else ROOT / args.output
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(render(data), encoding='utf-8')
    print(f'status snapshot -> {out.relative_to(ROOT).as_posix()}')
    print(f'  源码 {data["code"]["c"]}c+{data["code"]["h"]}h / {data["code"]["lines"]} 行, '
          f'工具 {data["tools"]["py"]} py, catalog 缺源 {data["index"]["catalog_absent"]}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
