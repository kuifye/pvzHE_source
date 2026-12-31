#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""从原作 pck 生成植物「动画播放倍率」表。

背景
----
plant_*_catalog.h 里的 fps 是烘焙时的**源帧率**（通常 12），属于植物参数，
不能为了修 bug 去改。原作另有两处「动画组件播放指令」：

  * 场景根节点 timeScale            -> BodyIdle 的播放倍率
  * FireComponent.fireAnimeTimeScale -> HeadFire 的播放倍率

bake_plant_multinode.py 早期没有读这两个字段，只给 ThreePeater /
SplitPea / FireSnowPea 等少数手工特例乘了倍率，其余一律按 1x 生成，
于是这些植物的攻击/待机动画都比原作慢，和玩法节拍对不上。

本生成器只输出一张**独立的倍率头文件**，运行时把「源帧率」换算成
「实际播放帧率」。表内 fps / frames / event、以及玩法事件时刻 event/fps
一个都不变。

安全约束（硬校验，任一条不满足就跳过该植物）
--------------------------------------------
1. 白名单：默认只处理显式列出的植物，绝不扫描全库覆盖手工条目。
2. 参数表里该植物的 idle / action fps 必须仍等于源帧率；不等说明
   已被手工校准（ThreePeater 24fps、FireSnowPea 36/72fps 等），跳过。
3. 视觉动作时长 frames/(fps*scale) 必须仍能覆盖玩法事件帧 event/fps，
   否则倍率会让事件来不及触发，跳过。
4. 只写一张新头文件；不写任何 PNG、不写任何现有 catalog / 参数表。
5. 完整不读取、不调用僵尸烘焙链（bake_zombie_sprites / zombie_handmade）。

用法
----
    python3 tools/pvztool/animation/gen_plant_anim_timing.py --dry-run
    python3 tools/pvztool/animation/gen_plant_anim_timing.py
"""
import argparse
import json
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as a           # noqa: E402
from pvztool.animation.rebake_plant_giants import scene_nodes  # noqa: E402
from pvztool.formats import godot_res4                    # noqa: E402

IDLE_CAT = ROOT / 'native/src/animation/plant_idle_catalog.h'
ACTION_CATS = [ROOT / 'native/src/animation/plant_action_catalog.h',
               ROOT / 'native/src/animation/plant_multinode_actions.h']
OUT = ROOT / 'native/src/animation/plant_anim_timing.h'

# 「先以这株植物为准」。新增植物必须人工确认没有手工校准过再加进来。
# v375b 用户问「寒冰投射手/狂野机枪射手动画正常吗」：两者 pck 的
# FireComponentDefinition.fireAnimeTimeScale 都是 3.0，但倍率表没登记，
# 运行时按源 12fps 播放 = 攻击动画慢 3 倍（狂野机枪 3.25s > 2s 间隔，
# 永不被下一次开火打断）。加入白名单由生成器从 pck 读取，勿手填。
DEFAULT_TARGETS = ('PlantSunflowerPea', 'PlantSnowCornpult', 'PlantWildPea')

IDLE_ROW = re.compile(r'\{\s*"(Plant\w+)",\s*"plants_anim/[^"]+",\s*(\d+),\s*([\d.]+)f')
ACTION_ROW = re.compile(r'\{\s*"(Plant\w+)",\s*"plants_anim/[^"]+",\s*'
                        r'(PLANT_VISUAL_\w+),\s*(\d+),\s*(\d+),\s*([\d.]+)f')


def read_tables():
    """只读取，不修改。返回 {name: fps} 与 {name: (kind, frames, event, fps)}。"""
    idle = {}
    for line in IDLE_CAT.read_text(encoding='utf-8').splitlines():
        m = IDLE_ROW.search(line)
        if m:
            idle.setdefault(m.group(1), float(m.group(3)))
    action = {}
    for cat in ACTION_CATS:
        for line in cat.read_text(encoding='utf-8').splitlines():
            m = ACTION_ROW.search(line)
            if m:
                action.setdefault((m.group(1), m.group(2)),
                                  (int(m.group(3)), int(m.group(4)), float(m.group(5))))
    return idle, action


def source_fps(pck, name):
    props = a.parse_res(pck.read(a.find_char_res(pck, name[5:])))
    return float(props.get('frameRate', 12.0)), props


def idle_scale(pck, name):
    """场景根节点 timeScale（BodyIdle）。缺省 1.0。"""
    entry = next((e for e in pck.entries
                  if e['path'].endswith('/' + name[5:] + '.scn')
                  and '/Character/Plant/' in e['path']), None)
    if not entry:
        return 1.0, 'scene missing -> 1.0'
    for node_name, node in scene_nodes(pck.read(entry)):
        if node.get('clip') and node_name == name[5:]:
            return float(node.get('timeScale') or 1.0), 'scn %s.timeScale' % node_name
    return 1.0, 'no root timeScale'


def action_scale(pck, name):
    """FireComponentDefinition.fireAnimeTimeScale（HeadFire）。缺省 1.0。"""
    for entry in pck.entries:
        path = entry['path']
        stem = os.path.basename(path)
        # 有些植物把 FireDefinition 放在 ComponentSet.res，有些放在单独的
        # Definition.res；按文件名前缀精确限定到本植物，避免误匹配同族名。
        if not stem.endswith('.res'):
            continue
        if not (stem.startswith(name) or stem.startswith('TowerDefense' + name)
                or stem.startswith(name[5:])):
            continue
        try:
            pr = godot_res4.Parser(pck.read(entry))
            pr.open()
            for _, _, props in pr.read_all():
                v = props.get('fireAnimeTimeScale')
                if v is not None:
                    return float(v), 'FireDefinition.fireAnimeTimeScale'
        except Exception:
            continue
    return 1.0, 'no fireAnimeTimeScale -> 1.0'


def collect(targets):
    pck = a.Pck(str(a.DEFAULT_PCK))
    idle_table, action_table = read_tables()
    rows, skipped = [], []
    for name in targets:
        try:
            fps, props = source_fps(pck, name)
        except Exception as exc:
            skipped.append((name, '角色 .res 读取失败: %s' % exc))
            continue
        i_scale, i_src = idle_scale(pck, name)
        f_scale, f_src = action_scale(pck, name)

        # 约束 2：参数表若已手工校准（fps != 源帧率），一律不叠加倍率
        if name in idle_table and abs(idle_table[name] - fps) > 1e-6:
            i_scale, i_src = 1.0, 'idle 表已手工校准 (%.1ffps)' % idle_table[name]
        key = (name, 'PLANT_VISUAL_FIRE')
        act = action_table.get(key)
        if act and abs(act[2] - fps) > 1e-6:
            f_scale, f_src = 1.0, 'action 表已手工校准 (%.1ffps)' % act[2]

        # 约束 3：视觉动作时长必须覆盖玩法事件帧，否则会让事件来不及触发
        if act and f_scale > 1.0:
            frames, event, act_fps = act
            visual_duration = frames / (act_fps * f_scale)
            gameplay_event_t = event / act_fps
            if gameplay_event_t >= visual_duration:
                f_scale, f_src = 1.0, ('事件帧 %.3fs 超出视觉时长 %.3fs'
                                       % (gameplay_event_t, visual_duration))

        if i_scale == 1.0 and f_scale == 1.0:
            skipped.append((name, '无需倍率: idle=%s, fire=%s' % (i_src, f_src)))
            continue
        rows.append((name, i_scale, f_scale, i_src, f_src, fps))
    return rows, skipped


HEADER = '''/* 由 tools/pvztool/animation/gen_plant_anim_timing.py 从 pck 原作资源生成，勿手改。
 *
 * 这里只描述「动画组件播放倍率」，不是植物参数：
 *   plant_*_catalog.h 里的 fps / frames / event 一律保持原样，
 *   玩法事件时刻 event/fps 也保持原样，不参与倍率换算。
 * 运行时只用倍率换算画面帧号与动作视觉时长。
 *
 * 只列入「参数表仍为源帧率、且未被手工校准」的植物；手工校准过的条目
 * （ThreePeater / SplitPea / FireSnowPea / 爆炸系等）一律不出现在这里。
 * 新增植物请先确认没有手工调整，再跑生成器，不要手填。
 */
#ifndef PLANT_ANIM_TIMING_H
#define PLANT_ANIM_TIMING_H

typedef struct {
    const char *name;
    float idle_scale;
    float action_scale;
} PlantAnimTiming;

static const PlantAnimTiming PLANT_ANIM_TIMINGS[] = {
'''

FOOTER = '''};
#define PLANT_ANIM_TIMING_COUNT ((int)(sizeof(PLANT_ANIM_TIMINGS) / sizeof(PLANT_ANIM_TIMINGS[0])))

#endif
'''


def render(rows):
    body = ''.join('    {"%s", %.6ff, %.6ff},\n' % (n, i, f) for n, i, f, *_ in rows)
    return HEADER + body + FOOTER


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--dry-run', action='store_true', help='只打印，不写任何文件')
    ap.add_argument('--plants', help='逗号分隔追加植物名；默认只处理白名单')
    ap.add_argument('--out', type=Path, default=OUT)
    args = ap.parse_args()

    targets = list(DEFAULT_TARGETS)
    if args.plants:
        targets += [x.strip() for x in args.plants.split(',') if x.strip()]
    targets = list(dict.fromkeys(targets))

    rows, skipped = collect(targets)
    print('源帧率 / 参数表均未改动；只生成独立倍率表。')
    for n, i, f, i_src, f_src, fps in rows:
        print('  %-24s idle x%.2f (%s)  fire x%.2f (%s)  源 %.1ffps'
              % (n, i, i_src, f, f_src, fps))
    for n, why in skipped:
        print('  跳过 %-22s %s' % (n, why))
    print('将写入: %s' % args.out)
    if args.dry_run:
        print('--- dry-run，以下内容不落盘 ---')
        print(render(rows))
        return
    if not rows:
        print('没有需要生成的倍率行，不写文件。')
        return
    args.out.write_text(render(rows), encoding='utf-8', newline='\n')
    print('已写入 %d 行，其它文件零改动。' % len(rows))


if __name__ == '__main__':
    main()
