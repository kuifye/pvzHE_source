"""Build the canonical plants_anim tree from reproducible bake outputs.

为什么需要这个脚本
------------------
植物分页动画曾在两处手工整理：
  * work/release-current/plants_anim        —— 早期 Idle 暂存（只有 15 页攻击）
  * vpk/PVZH-plant-action-test/.../plants_anim —— 手工把攻击页并进来的测试树
两处都不是正式源，且互相覆盖过，导致打包时静默丢页 —— 攻击动画直接消失。

现在把「正式源」定在 native/assets/game/plants_anim，并由本脚本生成：
  1. 只保留目录表真正引用的角色目录（避免把 60 多个基础版植物也塞进包）；
  2. 同一角色只取一棵树，保证 Idle 与 Fire 画布一致（否则攻击瞬间会缩放跳变）；
  3. 每个角色的来源写进 plants_anim_provenance.json，能回答「哪些可丢、哪些必须留」。

数据来源
--------
来源登记在 `tools/plants_anim_sources.json`（唯一权威），本脚本不再内置路径
与角色白名单。登记项分 attack-bake / idle-bake / multinode-bake / manual 四类，
有动作剪辑需求的角色先试 attack-bake，无需求的先试 idle-bake。

不丢素材的三条不变量（2026-11-07 04:0x 起）
-------------------------------------------
旧版是「先 rmtree 整个正式源、再按 plan 重建」，而 plan 只覆盖 179 个角色、
正式源有 338 个目录 —— 剩下 159 个角色的页只存在于正式源里（没有任何 work
来源），一跑就把它们删掉，那些植物随即退回灰块。现在：
  1. **计划外目录永不隐式删除**。只有在来源登记里 `prunable=true` 的角色
     （即确实能从某个烘焙批次重建）才允许被 `--prune` 删掉；其余进
     `orphans`，只报告。
  2. **内容不同默认保留正式源**。148 个角色与源逐字节一致、另有 31 个页名
     相同但像素不同（v88 高清页 / 手工修正），源反而是旧的，覆盖等于静默
     降级 —— 要覆盖必须显式 `--force`。
  3. **锁文件对账**。跑完把「目录 → 页数 / 逐页 sha256」写进输出目录旁边的
     `plants_anim.lock.json`；下次运行结束时比对，锁里有、盘上没了的角色
     如果没有出现在本次显式删除列表里，直接 exit 2。`--verify` 可单独校验。
`--dry-run` 只打印计划，不动磁盘。
"""
import argparse
import hashlib
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / 'tools') not in sys.path:
    sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import sources as registry  # noqa: E402


def read_catalog_refs():
    """返回 (idle_dirs, action_dirs): 角色目录名集合 / 角色 -> 需要的剪辑。"""
    idle = set()
    for line in (ROOT / 'native/src/animation/plant_idle_catalog.h').read_text(encoding='utf-8').splitlines():
        m = re.search(r'"plants_anim/([^/]+)/Idle\d*\.png"', line)
        if m:
            idle.add(m.group(1))
    action = {}
    for rel in ('native/src/animation/plant_action_catalog.h',
                'native/src/animation/plant_multinode_actions.h',
                'native/src/animation/plant_extra_actions.h',
                'native/src/animation/plant_visual_action.c'):
        path = ROOT / rel
        if not path.is_file():
            continue
        for line in path.read_text(encoding='utf-8').splitlines():
            m = re.search(r'"plants_anim/([^/]+)/(\w+)\.png",\s*PLANT_VISUAL_(\w+)', line)
            if m:
                action.setdefault(m.group(1), set()).add(m.group(2))
    return idle, action


def scan(base):
    """目录名 -> 该目录内全部 png 文件名列表。"""
    if not base or not base.is_dir():
        return {}
    result = {}
    for child in sorted(base.iterdir()):
        if child.is_dir():
            pages = sorted(p.name for p in child.glob('*.png'))
            if pages:
                result[child.name] = pages
    return result


def clip_of(page_name):
    return page_name.split('__part')[0]


def digest(base, names):
    """目录摘要：逐页 sha256 后再按文件名排序汇总，用于判断内容是否真的不同。"""
    h = hashlib.sha256()
    for n in sorted(names):
        p = base / n
        h.update(n.encode('utf-8'))
        h.update(b'\0')
        h.update(hashlib.sha256(p.read_bytes()).hexdigest().encode('ascii') if p.is_file() else b'-')
        h.update(b'\n')
    return h.hexdigest()


def load_lock(path):
    if not path.is_file():
        return {}
    try:
        return json.loads(path.read_text(encoding='utf-8')).get('characters', {})
    except json.JSONDecodeError:
        print('WARN 锁文件损坏，忽略：%s' % path)
        return {}


def snapshot(base):
    tree = scan(base)
    return {name: {'pages': len(pages), 'sha256': digest(base / name, pages)} for name, pages in tree.items()}


def verify(base, lock_path):
    """锁文件 vs 盘上内容：缺目录 / 页数变 / 内容变都算失败。"""
    lock = load_lock(lock_path)
    if not lock:
        print('没有锁文件可校验：%s' % lock_path)
        return 1
    now = snapshot(base) if base.is_dir() else {}
    missing = sorted(set(lock) - set(now))
    changed = sorted(n for n in lock if n in now and lock[n].get('sha256') != now[n]['sha256'])
    added = sorted(set(now) - set(lock))
    for name in missing:
        print('[丢] %s（锁里 %d 页）' % (name, lock[name].get('pages', 0)))
    for name in changed:
        print('[变] %s（%d → %d 页）' % (name, lock[name].get('pages', 0), now[name]['pages']))
    for name in added:
        print('[新] %s（%d 页）' % (name, now[name]['pages']))
    print('校验 %d 个角色：丢 %d / 变 %d / 新 %d'
          % (len(lock), len(missing), len(changed), len(added)))
    return 1 if (missing or changed) else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--registry', type=Path, default=registry.REGISTRY,
                    help='来源登记表（默认 tools/plants_anim_sources.json）')
    ap.add_argument('--extra', type=Path, action='append', default=None,
                    help='额外来源（kind=manual，按给定顺序排在登记表之后）')
    ap.add_argument('--out', type=Path, default=ROOT / 'native/assets/game/plants_anim')
    ap.add_argument('--report', type=Path, default=ROOT / 'native/assets/game/plants_anim_provenance.json')
    ap.add_argument('--lock', type=Path, default=None,
                    help='锁文件路径（默认写在输出目录旁边 plants_anim.lock.json）')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--prune', action='store_true',
                    help='删除计划外但「来源可重建」的角色目录；没有来源的孤儿目录一律不动')
    ap.add_argument('--force', action='store_true',
                    help='即使源与正式源内容不同也覆盖（会降级那 31 个较新的角色）')
    ap.add_argument('--verify', action='store_true',
                    help='只校验锁文件与盘上内容，不写任何东西')
    args = ap.parse_args()

    lock_path = args.lock or (args.out.parent / 'plants_anim.lock.json')
    if args.verify:
        return verify(args.out, lock_path)

    entries = registry.load()
    if args.registry != registry.REGISTRY:
        # 允许用另一份登记表做实验，但仍要经过同一套排序/可重建判定。
        import json as _json
        data = _json.loads(args.registry.read_text(encoding='utf-8'))
        entries = []
        for item in data.get('sources', []):
            entry = dict(item)
            entry['base'] = ROOT / item['path']
            entry['catalog_path'] = (ROOT / item['catalog']) if item.get('catalog') else None
            entry['exists'] = entry['base'].is_dir()
            entries.append(entry)
    for path in (args.extra or []):
        entries.append({'path': str(path), 'kind': 'manual', 'priority': 950,
                        'base': path, 'catalog_path': None,
                        'exists': path.is_dir(), 'prunable': False})
    missing_source = [e['path'] for e in entries if not e['exists']]
    if missing_source:
        print('来源目录不存在，已跳过：%s' % ', '.join(missing_source))

    idle_dirs, action_dirs = read_catalog_refs()
    wanted = sorted(idle_dirs | set(action_dirs))
    print('目录表引用角色: idle=%d action=%d 合计=%d' % (len(idle_dirs), len(action_dirs), len(wanted)))

    trees = {}
    def tree_of(entry):
        key = entry['path']
        if key not in trees:
            trees[key] = scan(entry['base'])
        return trees[key]

    prefer = registry.preferred(entries)
    plan, missing = [], []
    for name in wanted:
        need = action_dirs.get(name, set())
        order = registry.order_for(need, entries)
        first = prefer.get(name)
        if first is not None:
            order = [first] + [e for e in order if e is not first]
        for entry in order:
            pages = tree_of(entry).get(name)
            if not pages:
                continue
            have = {clip_of(p) for p in pages}
            if need and not need <= have:
                continue  # 缺这个角色的攻击页，换下一个来源
            plan.append((name, entry['path'], entry['base'] / name, pages, sorted(need)))
            break
        else:
            missing.append({'character': name, 'needed_clips': sorted(need)})

    total = sum(len(x[3]) for x in plan)
    print('计划写入 %d 个角色 / %d 页' % (len(plan), total))
    tally = {}
    for _, label, _, pages, _ in plan:
        tally[label] = tally.get(label, 0) + len(pages)
    for label, count in sorted(tally.items()):
        print('   %-46s %4d 页' % (label, count))
    if missing:
        print('缺源角色 %d 个:' % len(missing))
        for item in missing:
            print('   %-24s 需要 %s' % (item['character'], ','.join(item['needed_clips']) or 'Idle'))

    planned = {name for name, *_ in plan}
    existing = scan(args.out) if args.out.is_dir() else {}
    kept = sorted(n for n in existing if n not in planned)
    prunable = registry.prunable_characters(entries)

    conflicts, identical = [], []
    for name, _, src, pages, _ in plan:
        d = args.out / name
        if not d.is_dir():
            continue
        have = sorted(p.name for p in d.glob('*.png'))
        if sorted(pages) == have and digest(d, have) == digest(src, pages):
            identical.append(name)
        else:
            conflicts.append(name)

    deletions = [n for n in kept if args.prune and n in prunable]
    orphans = [n for n in kept if n not in prunable]
    print('计划外角色 %d 个：%s' % (len(kept),
          ('可重建 %d 删除 / 无来源孤儿 %d 保留' % (len(deletions), len(orphans))) if args.prune
          else '保留（--prune 只删来源可重建的）'))
    print('计划内角色 %d：与正式源一致 %d / 不一致 %d' % (len(plan), len(identical), len(conflicts)))
    if conflicts:
        print('   不一致的角色默认保留正式源（--force 才覆盖），避免把 v88 高清页等降级')

    if args.dry_run:
        if kept:
            print('   保留样例：' + ', '.join(kept[:8]) + (' ...' if len(kept) > 8 else ''))
        return 0

    args.out.mkdir(parents=True, exist_ok=True)
    for name in deletions:
        shutil.rmtree(args.out / name)
    written = []
    for name, _, src, pages, _ in plan:
        dest = args.out / name
        if name in identical:
            continue                      # 逐字节一致，不动 mtime
        if dest.is_dir() and not args.force:
            continue                      # 内容不同且未授权：保留正式源
        # 整目录替换：页数或单帧宽度变过时，残留旧页会让 count 与像素格错位。
        if dest.exists():
            shutil.rmtree(dest)
        dest.mkdir()
        for page in pages:
            shutil.copy2(src / page, dest / page)
        written.append(name)

    # 不变量：本次运行只允许删掉「来源可重建」且被显式 --prune 的角色。
    after = scan(args.out)
    lost = set(existing) - set(after)
    illegal = sorted(lost - set(deletions))
    if illegal:
        print('FATAL 运行中丢了 %d 个角色目录且不是显式删除：%s' % (len(illegal), ', '.join(illegal[:8])),
              file=sys.stderr)
        return 2
    locked = load_lock(lock_path)
    lost_from_lock = sorted(set(locked) - set(after))
    if lost_from_lock:
        print('WARN 锁文件里有 %d 个角色在盘上已不存在：%s'
              % (len(lost_from_lock), ', '.join(lost_from_lock[:8])), file=sys.stderr)

    report = {
        'generated_by': 'tools/gen_plants_anim.py',
        'note': 'attack-bake 的角色 Idle/Fire 共用画布；idle-bake 仅用于无攻击动画的角色；'
                'kept 是计划外、只存在于正式源的角色（没有任何 work 来源，默认保留）；'
                'orphans 是其中连来源登记都没有的角色（永不自动删除）；'
                'conflicts 是源与正式源内容不同、为避免降级而默认保留的角色',
        'registry': str(args.registry.relative_to(ROOT)) if args.registry.is_relative_to(ROOT) else str(args.registry),
        'total_characters': len(plan) + len(kept),
        'total_pages': total + sum(len(existing[n]) for n in kept),
        'generated_characters': len(plan),
        'written_characters': len(written),
        'kept_characters': len(kept),
        'orphan_characters': len(orphans),
        'characters': {name: {'source': label,
                              'pages': len(pages),
                              'clips': sorted({clip_of(p) for p in pages})}
                       for name, label, _, pages, _ in plan},
    }
    for name in kept:
        report['characters'].setdefault(name, {'source': 'kept:existing',
                                               'pages': len(existing[name]),
                                               'clips': sorted({clip_of(p) for p in existing[name]})})
    if conflicts:
        report['conflicts'] = [{'character': n,
                                'action': 'overwritten' if n in written else 'kept'}
                               for n in conflicts]
    if orphans:
        report['orphans'] = orphans
    if missing:
        report['missing'] = missing
    args.report.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    lock_path.write_text(json.dumps({'generated_by': 'tools/gen_plants_anim.py',
                                     'characters': snapshot(args.out)},
                                    ensure_ascii=False, indent=1), encoding='utf-8')
    print('写入 %s（重建 %d / 保留计划外 %d / 冲突保留 %d）'
          % (args.out, len(written), len(kept),
             sum(1 for n in conflicts if n not in written)))
    print('来源清单 %s' % args.report)
    print('锁文件 %s（%d 个角色）' % (lock_path, len(after)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
