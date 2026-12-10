"""把一批植物烘焙结果并进正式源 + 目录表（批量、幂等、可回滚）。

为什么要有这个工具
------------------
v123 之前每并一批植物都要临时写一段脚本：有的批次只补 idle，有的要补
Fire，换页/不换页全凭手感，尺寸行靠手抄。批次一多就没人说得清「这株的页
是哪一批烘的、帧数从哪来」。这里把流程固定成一条：

  1. 页面：以烘焙输出为准，覆盖同名剪辑的页；烘焙没提供的剪辑（例如旧目录
     里的 Attack / Bite / HeadFire）原样保留 —— 任何情况下都不删页；
  2. `plant_idle_catalog.h`：补 idle 行，fps = 源帧率 × 场景根 timeScale；
  3. `plant_action_catalog.h`：带 Fire 剪辑的补 Fire 行，
     fps = 源帧率 × fireAnimeTimeScale，事件帧取第一条 `fire` 命令；
  4. 被覆盖的角色目录先整体备份，报告里记录每个角色的 backing / clips /
     帧数来源，便于回滚与追溯。

帧数不靠猜：分页几何 `(页数-1)*4 + 末页宽/单帧宽` 与烘焙出的
`catalog.json` 帧数必须逐值相等，不等就直接失败。

幂等：同一批重复跑不会产生重复行（先按角色名删旧行再插入）。
"""
import argparse
import json
import re
import shutil
from pathlib import Path

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[3]

ENTRY_IDLE = re.compile(r'\{"(?P<plant>Plant\w+)",\s*"plants_anim/(?P<dir>[^/"]+)/Idle\d*\.png",\s*'
                        r'(?P<frames>\d+),\s*(?P<fps>[\d.]+)f\}')
ENTRY_ACTION = re.compile(r'\{"(?P<plant>Plant\w+)",\s*"plants_anim/(?P<dir>[^/"]+)/(?P<clip>\w+)\.png",\s*'
                          r'(?P<kind>PLANT_VISUAL_\w+),\s*(?P<frames>\d+),\s*(?P<event>\d+),\s*(?P<fps>[\d.]+)f\}')


def clip_of(page_name):
    return page_name.split('__part')[0]


def frames_from_pages(pages):
    """分页几何给出精确帧数：(页数-1)*4 + 末页宽/单帧宽。"""
    if not pages:
        return 0
    w, h = Image.open(pages[0]).size
    cell_w = w // 4
    if cell_w <= 0:
        return 0
    last_w = Image.open(pages[-1]).size[0]
    return (len(pages) - 1) * 4 + max(1, round(last_w / cell_w))


def load_idle_catalog(bake):
    """bake_plant_batch 的 catalog.json -> {character: entry}"""
    path = bake / 'catalog.json'
    rows = json.loads(path.read_text(encoding='utf-8'))
    return {e['character']: e for e in rows if e.get('character')}


def load_attack_catalog(bake):
    """bake_plant_attacks 的 catalog.json -> {character: entry}"""
    path = bake / 'catalog.json'
    rows = json.loads(path.read_text(encoding='utf-8'))
    return {e['name']: e for e in rows if e.get('name')}


def timing_scales(plants, pck_path=None):
    """从原作 PCK 读 idle / fire 播放倍率；读不到时按 1.0 处理并记录。"""
    scales, notes = {}, {}
    try:
        import sys
        sys.path.insert(0, str(ROOT / 'tools'))
        from pvztool.animation import anime_extract as a
        from pvztool.animation.gen_plant_anim_timing import action_scale, idle_scale
        pck = a.Pck(str(pck_path or a.DEFAULT_PCK))
    except Exception as exc:                      # 没 PCK 也能并表，只是倍率按 1.0
        for plant in plants:
            scales[plant] = (1.0, 1.0)
            notes[plant] = 'no-pck:%s' % type(exc).__name__
        return scales, notes
    for plant in plants:
        try:
            i, i_src = idle_scale(pck, plant)
        except Exception:
            i, i_src = 1.0, 'idle_scale-error'
        try:
            f, f_src = action_scale(pck, plant)
        except Exception:
            f, f_src = 1.0, 'action_scale-error'
        scales[plant] = (i, f)
        notes[plant] = '%s / %s' % (i_src, f_src)
    return scales, notes


def same_pixels(a, b):
    """逐字节不同但像素完全一致时也视为「无需替换」——重复编码只会让包变大。"""
    if a.read_bytes() == b.read_bytes():
        return True
    try:
        ia = Image.open(a).convert('RGBA')
        ib = Image.open(b).convert('RGBA')
        return ia.size == ib.size and ImageChops.difference(ia, ib).getbbox() is None
    except Exception:
        return False


def replace_pages(src_dir, dest_dir, backup_root):
    """用烘焙页覆盖同名剪辑；烘焙没有的剪辑保留原页。返回报告。"""
    new_pages = sorted(src_dir.glob('*.png'))
    new_clips = {clip_of(p.name) for p in new_pages}
    old_pages = sorted(dest_dir.glob('*.png')) if dest_dir.is_dir() else []
    kept = [p for p in old_pages if clip_of(p.name) not in new_clips]
    # 同名剪辑里新批次没有的旧页（帧数变少）必须清掉，否则帧号与像素格错位
    stale = [p for p in old_pages
             if clip_of(p.name) in new_clips and p.name not in {q.name for q in new_pages}]

    to_write = [p for p in new_pages
                if not (dest_dir / p.name).is_file()
                or not same_pixels(dest_dir / p.name, p)]
    backed_up = False
    if (to_write or stale) and old_pages:
        shutil.copytree(dest_dir, backup_root / dest_dir.name, dirs_exist_ok=True)
        backed_up = True
    dest_dir.mkdir(parents=True, exist_ok=True)
    for page in to_write:
        (dest_dir / page.name).write_bytes(page.read_bytes())
    for page in stale:
        page.unlink()
    return {
        'clips_written': sorted(new_clips),
        'clips_kept': sorted({clip_of(p.name) for p in kept}),
        'pages_written': len(to_write),
        'pages_total': len(new_pages),
        'pages_removed': len(stale),
        'backed_up': backed_up,
    }


def rewrite_idle_header(path, rows, comment=None):
    """把行追加到数组末尾；本批角色若已有同名行先删（幂等）。

    只增删「本批角色」的条目行，其它行（含批次注释、手工行）逐字节保留 ——
    早先的重建式写法按角色名重排整个数组，会把 /* v89 增量 */ 这类注释和
    重复条目一起抹掉，属于静默丢信息。
    """
    text = path.read_text(encoding='utf-8')
    lines = text.splitlines()
    keep = []
    for line in lines:
        m = ENTRY_IDLE.search(line)
        if m and m.group('plant') in rows:
            continue
        keep.append(line)
    end = max(i for i, l in enumerate(keep) if l.strip() == '};')
    block = ([comment] if comment else []) + [rows[p] for p in sorted(rows)]
    out = keep[:end] + block + keep[end:]
    result = '\n'.join(out) + '\n'
    assert result.rstrip().endswith('};'), 'idle 表结构被破坏'
    path.write_bytes(result.encode('utf-8'))


def rewrite_action_header(path, rows):
    """动作表是 include 片段（无 `};`）：去掉同名旧行后按角色名排序追加。"""
    text = path.read_text(encoding='utf-8')
    assert not text.rstrip().endswith('};'), '动作表不该自带 `};`（它是 include 片段）'
    kept = []
    for line in text.splitlines():
        m = ENTRY_ACTION.search(line)
        if not m:
            kept.append(line)
            continue
        if m.group('plant') in rows:
            continue                       # 本批次的角色：重新生成
        kept.append(line)
    added = []
    for plant in sorted(rows):
        added.extend(rows[plant])
    result = '\n'.join(kept + added) + '\n'
    path.write_bytes(result.encode('utf-8'))


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--idle-bake', type=Path, required=True, help='bake_plant_batch 输出目录')
    ap.add_argument('--attack-bake', type=Path, default=None, help='bake_plant_attacks 输出目录')
    ap.add_argument('--assets', type=Path, default=ROOT / 'native/assets/game/plants_anim')
    ap.add_argument('--idle-header', type=Path,
                    default=ROOT / 'native/src/animation/plant_idle_catalog.h')
    ap.add_argument('--action-header', type=Path,
                    default=ROOT / 'native/src/animation/plant_action_catalog.h')
    ap.add_argument('--backup', type=Path, default=None, help='被覆盖目录的备份位置')
    ap.add_argument('--only', default=None, help='只处理这些角色（逗号分隔）')
    ap.add_argument('--skip-pages', action='store_true', help='只补表，不动贴图')
    ap.add_argument('--report', type=Path, default=None)
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()
    args.idle_bake = args.idle_bake.resolve()
    args.attack_bake = args.attack_bake.resolve() if args.attack_bake else None
    args.assets = args.assets.resolve()
    args.idle_header = args.idle_header.resolve()
    args.action_header = args.action_header.resolve()
    args.backup = args.backup.resolve() if args.backup else None

    idle = load_idle_catalog(args.idle_bake)
    attack = load_attack_catalog(args.attack_bake) if args.attack_bake else {}
    chars = sorted(set(idle) | set(attack))
    if args.only:
        wanted = {x.strip() for x in args.only.split(',') if x.strip()}
        chars = [c for c in chars if c in wanted or ('Plant' + c) in wanted]
    if not chars:
        print('没有可处理的角色')
        return 1
    backup = args.backup or (ROOT / 'work' / ('backup-%s-assets' % args.idle_bake.name))

    plants = ['Plant' + c for c in chars]
    scales, scale_notes = timing_scales(plants)
    print('角色 %d 个（带 Fire %d）；idle 倍率 !=1: %s；fire 倍率 !=1: %s'
          % (len(chars), sum(1 for c in chars if c in attack),
             [p for p in plants if abs(scales[p][0] - 1.0) > 1e-6],
             [p for p in plants if c_has_fire(attack, p) and abs(scales[p][1] - 1.0) > 1e-6]))

    idle_rows, action_rows, detail, problems = {}, {}, {}, []
    baked = {}
    for ch in chars:
        plant = 'Plant' + ch
        entry = attack.get(ch)
        bake_dir = (args.attack_bake / 'plants_anim' / ch) if (args.attack_bake and entry) \
            else (args.idle_bake / 'plants_anim' / ch)
        pages = sorted(bake_dir.glob('Idle__part*.png'))
        if not pages:
            problems.append('%s: 烘焙输出没有 Idle 页' % ch)
            continue
        geom = frames_from_pages(pages)
        idle_clip = next((c for c in (entry or {}).get('clips', []) if c['clip'] == 'Idle'), None)
        want = idle_clip['frames'] if idle_clip else idle[ch]['frames']
        if geom != want:
            problems.append('%s: 页面几何 %d 帧 != catalog %d 帧' % (ch, geom, want))
            continue
        src_fps = idle_clip['fps'] if idle_clip else idle[ch]['fps']
        i_scale, f_scale = scales[plant]
        idle_fps = round(src_fps * i_scale, 6)
        idle_rows[plant] = ('    {"%s", "plants_anim/%s/Idle.png", %d, %.6ff},'
                            % (plant, ch, want, idle_fps))
        detail[ch] = {'idle_frames': want, 'idle_fps': idle_fps,
                      'idle_scale': i_scale, 'scale_source': scale_notes.get(plant, ''),
                      'source': bake_dir.relative_to(ROOT).as_posix()}

        if entry:
            fire = next((c for c in entry['clips'] if c['clip'] == 'Fire'), None)
            if fire:
                events = [e['frame'] for e in fire['events'] if e['command'] == 'fire']
                if not events:
                    problems.append('%s: Fire 剪辑没有 fire 事件' % ch)
                else:
                    action_fps = round(fire['fps'] * f_scale, 6)
                    action_rows.setdefault(plant, []).append(
                        '    {"%s", "plants_anim/%s/Fire.png", PLANT_VISUAL_FIRE, %d, %d, %.6ff},'
                        % (plant, ch, fire['frames'], events[0], action_fps))
                    detail[ch].update({'fire_frames': fire['frames'], 'fire_event': events[0],
                                       'fire_fps': action_fps, 'fire_scale': f_scale,
                                       'fire_events_all': events})

        if not args.skip_pages:
            baked[ch] = bake_dir

    print('待补 idle 行 %d / action 行 %d' % (len(idle_rows), sum(len(v) for v in action_rows.values())))
    for item in problems:
        print('  [问题] ' + item)
    if problems:
        print('有 %d 个问题，未写入任何文件' % len(problems))
        return 1
    if args.dry_run:
        for ch in chars:
            d = detail[ch]
            print('  %-22s idle %2d 帧 @%.1ffps%s' % (ch, d['idle_frames'], d['idle_fps'],
                  ('  fire %d 帧 事件 %d @%.1ffps' % (d['fire_frames'], d['fire_event'], d['fire_fps']))
                  if 'fire_frames' in d else ''))
        return 0

    written = 0
    for ch, src in baked.items():
        info = replace_pages(src, args.assets / ch, backup)
        detail[ch].update(info)
        written += info['pages_written']

    comment = ('    /* ---- 批量并表 %s：%d 株（帧数由分页几何与烘焙 catalog 双向校验） ---- */'
               % (args.idle_bake.name, len(idle_rows)))
    rewrite_idle_header(args.idle_header, idle_rows, comment)
    if action_rows:
        rewrite_action_header(args.action_header, action_rows)
    print('贴图写入 %d 页（备份 %s）' % (written, backup))

    report = {'generated_by': 'tools/pvztool/animation/apply_plant_batch.py',
              'idle_bake': args.idle_bake.relative_to(ROOT).as_posix(),
              'attack_bake': args.attack_bake.relative_to(ROOT).as_posix() if args.attack_bake else None,
              'backup': backup.relative_to(ROOT).as_posix() if backup.is_relative_to(ROOT) else str(backup),
              'characters': detail}
    if args.report:
        args.report.write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')
        print('报告 %s' % args.report)
    print('写入 %s / %s' % (args.idle_header.name, args.action_header.name))
    return 0


def c_has_fire(attack, plant):
    entry = attack.get(plant[5:])
    return bool(entry) and any(c['clip'] == 'Fire' for c in entry['clips'])


if __name__ == '__main__':
    raise SystemExit(main())
