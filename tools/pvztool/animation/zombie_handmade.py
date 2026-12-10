#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""僵尸「手工素材层」的抽取、校验与回放。

背景
----
`native/assets/game/zombies/` 与 `native/src/animation/zombie_sprites_data.h`
并不是纯生成物：v76/v77 前后把矿工钻地/出土、撑杆跳、植物头僵尸、换色变体等
一批**无法由当前主烘焙器产出**的素材手工合并进了正式源。主烘焙器若全量重跑，
会重建索引（ZSCLIP 785 -> 905、ZS_COUNT 199 -> 196），而 `ZSPR[type]` 又是
按僵尸类型 ID 直接下标、与 `TD_ZOMBIE_DEFS[]` 逐位耦合，重建即全盘错位；
`zombie_sprite.c` 还有 `_Static_assert(ZSCLIP 条数 == ZOMBIE_CLIP_COUNT)`。
所以 v88 只做了增量密度升级，不敢整体替换（见 PVZ-PSV-02 §8.5）。

本模块把这一层**单独拿出来**，放在 `handle_bake/zombie_handmade/`
（22:2x 按维护者要求迁入 handle_bake 保护区；旧位置 assets-src/ 仍兼容）：

  sprites/  67 个不可由主烘焙重建的变体目录（PNG 原样副本）
  headers/  手写补充 clip 表 / 护甲可视规则
  index/    已合并索引的字节快照 + 手工独有行的结构化记录
  MANIFEST.json / HANDMADE_DIRS.json / README.md

命令
----
  # 首次抽取（需要 work/zombies-v80 作为「主烘焙能产出什么」的参照）
  PYTHONPATH=tools python3 -m pvztool.animation.zombie_handmade extract

  # 每次构建前校验（build.sh 已接入，纯标准库、无 Pillow 依赖）
  PYTHONPATH=tools python3 -m pvztool.animation.zombie_handmade check

  # 全量重烘焙之后，把手工层放回正式源；默认 dry-run
  PYTHONPATH=tools python3 -m pvztool.animation.zombie_handmade restore
  PYTHONPATH=tools python3 -m pvztool.animation.zombie_handmade restore --apply

判定口径
--------
「手工素材」= 正式源 `native/assets/game/zombies/` 中存在、但 `--rebake-dir`
（默认 `work/zombies-v80`，即最近一次全量重烘焙输出）里没有同名目录的整目录。
该集合只在首次 `extract` 时计算一次，随后冻结进 `HANDMADE_DIRS.json`，
之后不再依赖 `work/`（work/ 是暂存区，随时可能清理）。

注意：本模块**不做自动 merge**。重烘焙索引与手工索引的行序是位置耦合的，
自动拼接会静默改错类型 ID。`restore` 的语义是「恢复已知可用的合并索引」，
详见 handle_bake/zombie_handmade/README.md 的回放流程；手写补充表全文见根目录 手写补充表.md。
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]          # tools/pvztool/animation/ -> 工程根
# 2026-11-05 22:3x：手工层由维护者从 assets-src/ 迁到工程根 handle_bake/
# （见 handle_bake/README.md 与 assets-src/zombie_handmade/README.md 的迁移说明）。
# 两个位置都接受、优先新位置：迁移过渡期 build.sh 的前置校验不能断链，
# 同时也兼容仍在用旧路径的其它实例。判据用 MANIFEST.json 是否真实存在，
# 避免目录存在但内容被清空时误判。
_LAYER_NEW = ROOT / 'handle_bake' / 'zombie_handmade'
_LAYER_OLD = ROOT / 'assets-src' / 'zombie_handmade'
LAYER = _LAYER_NEW if (_LAYER_NEW / 'MANIFEST.json').exists() else _LAYER_OLD
ZOMBIE_SRC = ROOT / 'native' / 'assets' / 'game' / 'zombies'
ANIM_SRC = ROOT / 'native' / 'src' / 'animation'

# 手写补充表：bake_zombie_sprites.py 不会产出，必须整份保留
HAND_HEADERS = (
    'zombie_digger_extra.h',     # v76 矿工/雪人矿工钻地四段
    'zombie_disco_extra.h',      # 舞王/伴舞指人三动作
    'zombie_armor_visual.h',     # 护甲破损三阶段阈值
)
# 已被手工合并改写过的生成头：保存字节快照，但 check 只校验结构，不要求逐字节相同
INDEX_HEADERS = (
    'zombie_sprites_data.h',     # ZSCLIP 785 / ZSPR 199（含 NULL 哨兵）
    'zombie_clip_catalog.h',     # ZOMBIE_CLIP_COUNT 785 + 动画事件
)
CATALOG_HEADERS = (
    'zombie_sprites_data.h', 'zombie_disco_extra.h', 'zombie_digger_extra.h',
)

EXPECTED = {
    'zs_count': 199,
    'zsclip_rows': 785,
    'zombie_clip_count': 785,
}


# --------------------------------------------------------------------------- 工具

def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def rel(path: Path) -> str:
    return path.relative_to(ROOT).as_posix()


def load_json(path: Path, default=None):
    if not path.exists():
        return default
    return json.loads(path.read_text(encoding='utf-8'))


def write_json(path: Path, data) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def clip_rows(header_text: str) -> list[str]:
    """取出 ZSCLIP[] 数组里的行文本。"""
    i = header_text.find('static const struct ZSClip ZSCLIP[]')
    if i < 0:
        return []
    j = header_text.find('};', i)
    return [l.strip() for l in header_text[i:j].splitlines() if l.strip().startswith('{')]


def clip_keys(header_text: str) -> list[str]:
    out = []
    for line in clip_rows(header_text):
        m = re.search(r'"(zombies/[^"]+)"', line)
        if m:
            out.append(m.group(1))
    return out


def zspr_rows(header_text: str) -> list[str]:
    i = header_text.find('static const struct ZSpr ZSPR[ZS_COUNT]')
    if i < 0:
        return []
    return [l.strip() for l in header_text[i:].splitlines()
            if re.match(r'^\s*\{\s*"(Zombie[^"]+)"\s*,', l)]


def read(path: Path) -> str:
    return path.read_text(encoding='utf-8', errors='replace')


def macro_int(text: str, name: str):
    m = re.search(r'#define\s+' + re.escape(name) + r'\s+(\d+)', text)
    return int(m.group(1)) if m else None


# --------------------------------------------------------------------------- 目录集合

def compute_handmade_dirs(rebake_dir: Path) -> list[str]:
    if not rebake_dir.is_dir():
        raise SystemExit(f'参照重烘焙目录不存在：{rebake_dir}\n'
                         f'请用 --rebake-dir 指定，或改用已有的 HANDMADE_DIRS.json。')
    official = {d.name for d in ZOMBIE_SRC.iterdir() if d.is_dir()}
    rebaked = {d.name for d in rebake_dir.iterdir() if d.is_dir()}
    return sorted(official - rebaked)


def handmade_dirs(args) -> list[str]:
    frozen = load_json(LAYER / 'HANDMADE_DIRS.json')
    if args.from_rebake or frozen is None:
        return compute_handmade_dirs(args.rebake_dir)
    return sorted(frozen['directories'])


# --------------------------------------------------------------------------- extract

def copy_file(src: Path, dst: Path) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dst)


def build_handmade_rows(rebake_header: Path) -> dict:
    """记录手工独有行，供将来重建索引链时参考（当前不用于自动 merge）。"""
    cur = read(ANIM_SRC / 'zombie_sprites_data.h')
    cur_clips = clip_rows(cur)
    cur_keys = clip_keys(cur)
    rebake_keys = set(clip_keys(read(rebake_header))) if rebake_header.exists() else set()
    hand_clip_rows = []
    for idx, line in enumerate(cur_clips):
        m = re.search(r'"(zombies/[^"]+)"', line)
        if m and rebake_keys and m.group(1) not in rebake_keys:
            hand_clip_rows.append({'index': idx, 'key': m.group(1), 'line': line})
    hand_zspr = []
    if rebake_header.exists():
        rebake_folders = set()
        for line in zspr_rows(read(rebake_header)):
            m = re.search(r'"(Zombie[^"]+)"', line)
            if m:
                rebake_folders.add(m.group(1))
        for idx, line in enumerate(zspr_rows(cur)):
            m = re.search(r'"(Zombie[^"]+)"', line)
            if m and m.group(1) not in rebake_folders:
                hand_zspr.append({'index': idx, 'folder': m.group(1), 'line': line})
    return {
        'note': '手工独有行按当前 zombie_sprites_data.h 的行序记录；'
                'ZSPR 下标与 TD_ZOMBIE_DEFS[type] 位置耦合，禁止直接追加或重排。',
        'reference_rebake_header': rel(rebake_header),
        'reference_available': rebake_header.exists(),
        'zsclip_total': len(cur_keys),
        'zsclip_handmade': len(hand_clip_rows),
        'zspr_handmade': len(hand_zspr),
        'handmade_clip_rows': hand_clip_rows,
        'handmade_zspr_rows': hand_zspr,
    }


def cmd_extract(args) -> int:
    dirs = handmade_dirs(args)
    if not dirs:
        raise SystemExit('手工目录集合为空，拒绝抽取。')
    LAYER.mkdir(parents=True, exist_ok=True)

    write_json(LAYER / 'HANDMADE_DIRS.json', {
        'schema': 1,
        'definition': '正式源 zombies/ 有、而主全量重烘焙输出里没有同名目录的整目录；'
                      '该名单已冻结，后续不再依赖 work/。',
        'reference_rebake_dir': rel(args.rebake_dir),
        'generated_at': datetime.datetime.now().isoformat(timespec='seconds'),
        'count': len(dirs),
        'directories': dirs,
    })

    files = []
    # 1) 变体贴图
    for d in dirs:
        srcdir = ZOMBIE_SRC / d
        if not srcdir.is_dir():
            print(f'  WARN 正式源缺目录，跳过: {d}', file=sys.stderr)
            continue
        for p in sorted(srcdir.rglob('*.png')):
            target_abs = p
            layer_rel = (Path('sprites') / d / p.relative_to(srcdir)).as_posix()
            copy_file(p, LAYER / layer_rel)
            files.append({'layer_path': layer_rel, 'target': rel(target_abs),
                          'kind': 'sprite', 'sha256': sha256(LAYER / layer_rel),
                          'size': p.stat().st_size})
    # 2) 手写补充表
    for name in HAND_HEADERS:
        src = ANIM_SRC / name
        layer_rel = (Path('headers') / name).as_posix()
        copy_file(src, LAYER / layer_rel)
        files.append({'layer_path': layer_rel, 'target': rel(src),
                      'kind': 'header', 'sha256': sha256(LAYER / layer_rel),
                      'size': src.stat().st_size})
    # 3) 已合并索引快照
    for name in INDEX_HEADERS:
        src = ANIM_SRC / name
        layer_rel = (Path('index') / (src.stem + '.merged.h')).as_posix()
        copy_file(src, LAYER / layer_rel)
        files.append({'layer_path': layer_rel, 'target': rel(src),
                      'kind': 'index_snapshot', 'sha256': sha256(LAYER / layer_rel),
                      'size': src.stat().st_size})
    # 4) 结构化手工行
    rows_path = LAYER / 'index' / 'handmade_rows.json'
    write_json(rows_path, build_handmade_rows(args.rebake_header))
    files.append({'layer_path': rows_path.relative_to(LAYER).as_posix(), 'target': None,
                  'kind': 'record', 'sha256': sha256(rows_path),
                  'size': rows_path.stat().st_size})

    cur = read(ANIM_SRC / 'zombie_sprites_data.h')
    catalog = read(ANIM_SRC / 'zombie_clip_catalog.h')
    manifest = {
        'schema': 1,
        'generated_at': datetime.datetime.now().isoformat(timespec='seconds'),
        'purpose': 'v76/v77 手工合并素材的独立副本 + 索引快照；全量重烘焙后用 restore 回放。',
        'strict_kinds': ['sprite', 'header', 'record'],
        'note': 'index_snapshot 只做结构校验，不要求与工作副本逐字节相同（密度升级会改 ref_h）。',
        'counts': {
            'handmade_directories': len(dirs),
            'files': len(files),
            'sprites': sum(1 for f in files if f['kind'] == 'sprite'),
            'bytes': sum(f['size'] for f in files),
        },
        'index_contract': {
            'zs_count': macro_int(cur, 'ZS_COUNT'),
            'zsclip_rows': len(clip_rows(cur)),
            'zombie_clip_count': macro_int(catalog, 'ZOMBIE_CLIP_COUNT'),
            'handmade_directories': len(dirs),
        },
        'files': files,
    }
    write_json(LAYER / 'MANIFEST.json', manifest)
    print(f'extract OK: {len(dirs)} 个手工目录 / '
          f'{manifest["counts"]["sprites"]} 张 PNG / '
          f'{manifest["counts"]["bytes"] / 1024 / 1024:.1f} MiB -> {rel(LAYER)}')
    print(f'索引契约: {manifest["index_contract"]}')
    return 0


# --------------------------------------------------------------------------- check

def catalog_absent() -> list[str]:
    cat = ''.join(read(ANIM_SRC / n) for n in CATALOG_HEADERS)
    clips = set(re.findall(r'"(zombies/[^"]+\.png)"', cat))
    have, norm = set(), set()
    for p in ZOMBIE_SRC.rglob('*.png'):
        r = 'zombies/' + p.relative_to(ZOMBIE_SRC).as_posix()
        have.add(r)
        norm.add(re.sub(r'__(?:armor_[^/]+|shield(?:_front)?|noimp)(?=\.png$)', '', r))
    return sorted(c for c in clips if c not in have and c not in norm)


def validate_production_variants(manifest, overlay):
    """Bind explicitly captured HD production hashes to immutable originals.

    This does not approve arbitrary files: check() still hashes both the
    original master and exact production file; unknown/mutated files fail.
    """
    if overlay is None:
        return {}
    if overlay.get('schema') != 1 or not overlay.get('reason'):
        raise ValueError('Invalid production derivative manifest')
    originals = {x['target']: x for x in manifest['files'] if x['kind'] == 'sprite'}
    result = {}
    for row in overlay['entries']:
        target = row['target']
        if target in result or target not in originals:
            raise ValueError('Unknown/duplicate derivative: ' + target)
        if row['original_sha256'] != originals[target]['sha256']:
            raise ValueError('Derivative original hash mismatch: ' + target)
        if not re.fullmatch(r'[0-9a-f]{64}', row['sha256']):
            raise ValueError('Invalid derivative hash: ' + target)
        old, new = row['original_size'], row['size']
        if len(old)!=2 or len(new)!=2 or any(o<=0 or n<o for o,n in zip(old,new)):
            raise ValueError('Derivative cannot reduce original dimensions: ' + target)
        result[target] = row['sha256']
    return result


def cmd_check(args) -> int:
    manifest = load_json(LAYER / 'MANIFEST.json')
    if manifest is None:
        print('ERROR: 缺少 handle_bake/zombie_handmade/MANIFEST.json，请先跑 extract', file=sys.stderr)
        return 1
    errors: list[str] = []
    strict = set(manifest.get('strict_kinds', ['sprite', 'header', 'record']))
    try:
        derivatives = validate_production_variants(manifest, load_json(LAYER / 'PRODUCTION_DERIVATIVES.json'))
    except (ValueError, KeyError, TypeError) as error:
        print('ERROR: ' + str(error), file=sys.stderr)
        return 1
    checked = 0
    for item in manifest['files']:
        layer_file = LAYER / item['layer_path']
        if not layer_file.exists():
            errors.append(f'手工层自身缺文件: {item["layer_path"]}')
            continue
        if sha256(layer_file) != item['sha256']:
            errors.append(f'手工层副本被改动: {item["layer_path"]}')
        if item['kind'] not in strict or not item['target']:
            continue
        target = ROOT / item['target']
        if not target.exists():
            errors.append(f'正式源缺失手工素材: {item["target"]}')
            continue
        checked += 1
        expected = derivatives.get(item['target'], item['sha256'])
        if sha256(target) != expected:
            errors.append(f'正式源与手工层不一致: {item["target"]}')

    # 索引结构契约（不要求逐字节相同）
    cur = read(ANIM_SRC / 'zombie_sprites_data.h') if (ANIM_SRC / 'zombie_sprites_data.h').exists() else ''
    clipcat = read(ANIM_SRC / 'zombie_clip_catalog.h') if (ANIM_SRC / 'zombie_clip_catalog.h').exists() else ''
    contract = manifest.get('index_contract', {})
    actual = {
        'zs_count': macro_int(cur, 'ZS_COUNT'),
        'zsclip_rows': len(clip_rows(cur)),
        'zombie_clip_count': macro_int(clipcat, 'ZOMBIE_CLIP_COUNT'),
    }
    for k, want in contract.items():
        if k == 'handmade_directories':
            continue
        if actual.get(k) != want:
            errors.append(f'索引契约被破坏: {k} 期望 {want}，实测 {actual.get(k)} '
                          f'（多半是全量重烘焙重建了索引，请跑 restore --apply）')

    # 手工目录是否还在
    frozen = load_json(LAYER / 'HANDMADE_DIRS.json', {})
    missing_dirs = [d for d in frozen.get('directories', [])
                    if not (ZOMBIE_SRC / d).is_dir()]
    errors += [f'手工变体目录被删: {d}' for d in missing_dirs]

    # catalog 引用的 clip 是否都有源图（顺带堵住 §3.3 的静默缺页）
    absent = catalog_absent()
    errors += [f'catalog 引用缺源图: {c}' for c in absent[:20]]
    if len(absent) > 20:
        errors.append(f'... 另有 {len(absent) - 20} 条缺源图')

    print(f'check: 严格校验 {checked} 文件 / 手工目录 '
          f'{len(frozen.get("directories", [])) - len(missing_dirs)}/'
          f'{len(frozen.get("directories", []))} / '
          f'ZSCLIP {actual["zsclip_rows"]} / ZS_COUNT {actual["zs_count"]} / '
          f'catalog 缺源 {len(absent)} / 问题 {len(errors)}')
    for e in errors:
        print('  ' + e, file=sys.stderr)
    return 1 if errors else 0


# --------------------------------------------------------------------------- restore

def cmd_restore(args) -> int:
    manifest = load_json(LAYER / 'MANIFEST.json')
    if manifest is None:
        print('ERROR: 缺少 MANIFEST.json', file=sys.stderr)
        return 1
    kinds = set(args.only.split(',')) if args.only else None
    plan = []
    for item in manifest['files']:
        if not item['target']:
            continue
        if kinds and item['kind'] not in kinds:
            continue
        src = LAYER / item['layer_path']
        dst = ROOT / item['target']
        if not src.exists():
            plan.append(('MISSING', item['target'], '手工层缺副本'))
            continue
        same = dst.exists() and sha256(dst) == item['sha256']
        plan.append(('SKIP', item['target'], '已一致') if same
                    else ('WRITE', item['target'], f'{src.stat().st_size} B'))
    n_write = sum(1 for s, _, _ in plan if s == 'WRITE')
    print(f'restore plan: {n_write} 个文件待写 / {len(plan)} 个目标'
          + (' (dry-run，未写盘)' if not args.apply else ' (执行写入)'))
    for s, target, note in plan[:15]:
        print(f'  {s:7s} {target}  {note}')
    if len(plan) > 15:
        print(f'  ... 其余 {len(plan) - 15} 项')
    if not args.apply:
        print('确认无误后加 --apply 执行；会先把被覆盖的文件备份到 work/。')
        return 0

    stamp = datetime.datetime.now().strftime('%Y%m%d-%H%M%S')
    backup_root = ROOT / 'work' / f'backup-zombie-handmade-{stamp}'
    written = 0
    for item in manifest['files']:
        if not item['target'] or (kinds and item['kind'] not in kinds):
            continue
        src, dst = LAYER / item['layer_path'], ROOT / item['target']
        if not src.exists():
            continue
        if dst.exists() and sha256(dst) == item['sha256']:
            continue
        if dst.exists():
            bak = backup_root / item['target']
            bak.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(dst, bak)
        copy_file(src, dst)
        written += 1
    print(f'restore OK: 写入 {written} 文件；备份 {rel(backup_root)}'
          if (backup_root).exists() else f'restore OK: 写入 {written} 文件')
    print('提示：索引快照已恢复为合并版；若想同时获得重烘焙的高分辨率条带，'
          '再跑 tools/upgrade_zombie_sprite_density.py 做增量升级（它不动索引）。')
    return 0


# --------------------------------------------------------------------------- CLI

def main() -> int:
    p = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='cmd', required=True)
    for name in ('extract', 'check', 'restore'):
        s = sub.add_parser(name)
        s.add_argument('--rebake-dir', type=Path,
                       default=ROOT / 'work' / 'zombies-v80',
                       help='最近一次全量重烘焙的输出目录（判定「主烘焙能产出什么」）')
        s.add_argument('--rebake-header', type=Path,
                       default=ROOT / 'work' / 'zombie_sprites_data_v80.h',
                       help='最近一次全量重烘焙生成的索引头（记录手工独有行）')
        s.add_argument('--from-rebake', action='store_true',
                       help='忽略已冻结名单，重新按 --rebake-dir 计算手工目录')
        if name == 'restore':
            s.add_argument('--apply', action='store_true', help='真正写盘（默认 dry-run）')
            s.add_argument('--only', help='只回放指定 kind，逗号分隔：sprite,header,index_snapshot')
    args = p.parse_args()
    return {'extract': cmd_extract, 'check': cmd_check, 'restore': cmd_restore}[args.cmd](args)


if __name__ == '__main__':
    sys.exit(main())
