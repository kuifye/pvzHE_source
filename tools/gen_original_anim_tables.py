#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把「原版」植物增量接入动画目录表 + 正式资源源。

数据来源
--------
* work/gen-orig-fire/catalog.json      攻击烘焙（Idle + Fire/Attack/Bite… 全套 clip）
* work/gen-orig-single2/catalog.json   单节点 Idle 烘焙
* work/gen-orig-multi*/catalog.json    多节点 Idle 烘焙

为什么要三份合看
----------------
攻击烘焙只覆盖「有 Fire/Attack 动画」的 19 株，但它带的是**全套 clip**
（含 Idle），画布尺寸也最准；单节点 / 多节点烘焙覆盖其余 40 株的 Idle。
所以：优先用攻击烘焙的 Idle（画布更准），缺失的用单节点/多节点补。

两张目录表都是「生成物」，但仓库里没有能安全重跑全表的入口（重跑会丢掉
v74/v76 手工并入的条目），所以这里做**增量追加**：只在数组末尾加行，
已有条目与顺序一律不动。

用法
----
    python3 tools/gen_original_anim_tables.py [--dry-run] [--no-assemble]
"""
import argparse
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

IDLE_CAT = os.path.join(ROOT, 'native/src/animation/plant_idle_catalog.h')
ACTION_CAT = os.path.join(ROOT, 'native/src/animation/plant_action_catalog.h')

MARK = '/* v89 原版植物增量 */'

# 攻击 clip -> 视觉动作枚举
# 运行时只有 IDLE / FIRE / ATTACK 三种状态：
#   Fire    = 发射类（射手、投手、加农炮）
#   Attack  = 近战/接触类（大嘴花 Bite、地刺 Attack、窝瓜压扁）
#   UpFire  = 向上发射（仙人掌），语义上仍是 FIRE
CLIP_TO_VISUAL = {
    'Fire': 'PLANT_VISUAL_FIRE',
    'UpFire': 'PLANT_VISUAL_FIRE',
    'Attack': 'PLANT_VISUAL_ATTACK',
    'Bite': 'PLANT_VISUAL_ATTACK',
}


# 素材已烘焙成 Fire、但不在 work/gen-orig-fire/catalog.json 里的株，需显式补登。
# (saveName, 素材名, clip, 触发帧)；触发帧取同族已注册条目
# （GatlingPeaZ=10 / PeaShooterSingle=12 / Cactus 18 帧=10 -> 三叶仙人掌按比例 20）。
EXTRA_ACTION = [
    ('PlantGatlingPea',  'GatlingPea',  'Fire', 10),
    ('PlantPeaShooter',  'PeaShooter',  'Fire', 12),
    ('PlantSnowPea',     'SnowPea',     'Fire', 12),
    ('PlantThreeCactus', 'ThreeCactus', 'Fire', 20),
]


def png_width(path):
    import struct
    with open(path, 'rb') as f:
        f.read(16)
        w, _ = struct.unpack('>II', f.read(8))
        return w


def frames_from_pages(role, clip):
    """按烘焙页宽度推算真实帧数：页内每帧等宽，最后一页可不满 4 帧。"""
    d = os.path.join(ROOT, 'native/assets/game/plants_anim', role)
    if not os.path.isdir(d):
        return 0
    pages = sorted(f for f in os.listdir(d)
                   if f.startswith(clip + '__') and f.endswith('.png'))
    if not pages:
        return 0
    frame_w = png_width(os.path.join(d, pages[0])) // 4
    if frame_w <= 0:
        return 0
    tail = max(1, min(4, int(round(png_width(os.path.join(d, pages[-1])) / float(frame_w)))))
    return 4 * (len(pages) - 1) + tail


def load_attack_catalog():
    """攻击烘焙 catalog -> name -> 条目。"""
    p = os.path.join(ROOT, 'work/gen-orig-fire/catalog.json')
    if not os.path.isfile(p):
        return {}
    out = {}
    for e in json.load(open(p, encoding='utf-8')):
        n = e.get('name')
        if n:
            out[n] = e
    return out


def load_idle_catalogs():
    """单节点 + 多节点 Idle 烘焙 -> plant -> 条目。"""
    out = {}
    for base in ('work/gen-orig-single2', 'work/gen-orig-multi', 'work/gen-orig-multi2'):
        p = os.path.join(ROOT, base, 'catalog.json')
        if not os.path.isfile(p):
            continue
        for e in json.load(open(p, encoding='utf-8')):
            plant = e.get('plant')
            if plant:
                out[plant] = e
    return out


def clip_of(page):
    """Fire__part000.png -> Fire"""
    return page.split('__', 1)[0]


def append_idle(attack, idles):
    raw = open(IDLE_CAT, 'rb').read()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    text = raw.decode('utf-8')
    if MARK in text:
        i = text.index(MARK)
        j = text.index('};', i)
        text = text[:i] + text[j:]
    have = set(re.findall(r'\{"(Plant\w+)",', text))

    block = [MARK]
    n = 0
    # 1) 攻击烘焙里的 Idle（画布最准）
    for name, e in sorted(attack.items()):
        if name in have:
            continue
        ch = e.get('name')
        idle = next((c for c in e.get('clips', []) if c.get('clip') == 'Idle'), None)
        if not ch or not idle:
            continue
        block.append('    {"Plant%s", "plants_anim/%s/Idle.png", %d, %.6ff},'
                     % (ch, ch, idle['frames'], idle.get('fps', 12.0)))
        n += 1
    # 2) 其余株的 Idle
    for name, e in sorted(idles.items()):
        if name in have or name in attack:
            continue
        ch = e.get('character')
        if not ch or not e.get('frames'):
            continue
        block.append('    {"%s", "plants_anim/%s/Idle.png", %d, %.6ff},'
                     % (name, ch, e['frames'], e.get('fps', 12.0)))
        n += 1
    if not n:
        return 0
    idx = text.rindex('};')
    text = text[:idx] + nl.join(block) + nl + text[idx:]
    open(IDLE_CAT, 'w', encoding='utf-8', newline='').write(text)
    return n


def append_action(attack):
    """追加 PLANT_VISUAL_FIRE / PLANT_VISUAL_ATTACK 行。

    行格式（对齐现有表）：
        {"Plant", "plants_anim/<Ch>/<Clip>.png", PLANT_VISUAL_XXX, frames, trigger, fps}
    trigger 取该 clip 的第一个事件帧（发射/攻击触发点），没有事件则取 1。

    注意：本文件是**裸行片段**（被 #include 进数组里），自身没有
    "};" 结束标记，所以只能在文件末尾追加。
    """
    raw = open(ACTION_CAT, 'rb').read()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    text = raw.decode('utf-8')
    if MARK in text:
        i = text.index(MARK)
        text = text[:i].rstrip() + nl

    have = set(re.findall(r'\{"(Plant\w+)",', text))

    block = [MARK]
    n = 0
    for name, e in sorted(attack.items()):
        ch = e.get('name')
        if not ch:
            continue
        # 注册键必须等于 TD_PLANTS 的 saveName（带 Plant 前缀）。
        # catalog 里的 name 是 pck 素材名，直接当键会让 plant_visual_profile()
        # 的 strcmp 永远失配，攻击动画静默失效。
        save = ch if ch.startswith('Plant') else 'Plant%s' % ch
        if save in have:
            continue
        for c in e.get('clips', []):
            clip = c.get('clip')
            visual = CLIP_TO_VISUAL.get(clip)
            if not visual:
                continue
            frames = int(c.get('frames') or 0)
            if frames <= 0:
                continue
            evs = c.get('events') or []
            trig = int(evs[0].get('frame', 1)) if evs else 1
            block.append('    {"%s", "plants_anim/%s/%s.png", %s, %d, %d, %.6ff},'
                         % (save, ch, clip, visual, frames, trig,
                            c.get('fps', 12.0)))
            n += 1
    for save, ch, clip, trig in EXTRA_ACTION:
        if save in have:
            continue
        frames = frames_from_pages(ch, clip)
        if frames <= 0:
            print('  ! 跳过 %s：素材 %s/%s 不存在' % (save, ch, clip))
            continue
        block.append('    {"%s", "plants_anim/%s/%s.png", %s, %d, %d, %.6ff},'
                     % (save, ch, clip, CLIP_TO_VISUAL[clip], frames, trig, 12.0))
        n += 1
    if not n:
        return 0
    text = text.rstrip() + nl + nl.join(block) + nl
    open(ACTION_CAT, 'w', encoding='utf-8', newline='').write(text)
    return n


def run_assemble():
    """组装正式源。

    原版植物的烘焙产出在 work/gen-orig-*/plants_anim，不在默认的
    work/gen-idle / work/gen-fire 里，所以要作为 --extra 传进去。
    攻击烘焙目录必须排在前面（有攻击动画的株整目录取同一棵树，画布一致）。
    """
    # 注意：--extra 是**替换**默认 extras 列表，不是追加。所以必须把
    # 仓库自带的 assets-src/plants_anim_extras 也一起传进去，否则
    # PeaShooterSingle / SplitPea / Snowwood 等手工素材会被整体丢掉。
    extras = [
        os.path.join(ROOT, 'assets-src/plants_anim_extras'),
        os.path.join(ROOT, 'work/gen-orig-fire/plants_anim'),
        os.path.join(ROOT, 'work/gen-orig-all/plants_anim'),
    ]
    cmd = [sys.executable, os.path.join(ROOT, 'tools/gen_plants_anim.py')]
    for e in extras:
        if os.path.isdir(e):
            cmd += ['--extra', e]
    print('$', ' '.join(cmd[1:]))
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    print(r.stdout[-3500:])
    if r.returncode != 0:
        print(r.stderr[-2500:])
        raise SystemExit('组装失败')

    cmd2 = [sys.executable, os.path.join(ROOT, 'tools/gen_plant_world_size.py')]
    print('$', script_name(cmd2))
    r2 = subprocess.run(cmd2, cwd=ROOT, capture_output=True, text=True)
    print(r2.stdout[-2500:])
    if r2.returncode != 0:
        print(r2.stderr[-2500:])
        raise SystemExit('尺寸表生成失败')


def script_name(cmd):
    return os.path.relpath(cmd[-1], ROOT)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--no-assemble', action='store_true')
    args = ap.parse_args()

    attack = load_attack_catalog()
    idles = load_idle_catalogs()
    print('攻击烘焙 %d 株；Idle 烘焙 %d 株' % (len(attack), len(idles)))
    if args.dry_run:
        for name, e in sorted(attack.items()):
            clips = [(c.get('clip'), c.get('frames')) for c in e.get('clips', [])]
            print('  %-26s %-20s %s' % (name, e.get('name'), clips))
        return
    n1 = append_idle(attack, idles)
    n2 = append_action(attack)
    print('idle 目录表 +%d 行；action 目录表 +%d 行' % (n1, n2))
    if not args.no_assemble:
        run_assemble()


if __name__ == '__main__':
    main()
