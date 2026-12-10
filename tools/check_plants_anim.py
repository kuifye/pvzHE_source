"""Fail the build when a plant animation catalogue entry has no PNG pages.

背景：2026-11-05 数据包曾把 plants_anim 从一份只含 15 页攻击动画的临时目录打包，
37 条攻击动画目录全部找不到对应贴图，运行时静默回退到待机帧 —— 表现为「所有植物
都不攻击」。打包脚本不报错，因为页数检查只覆盖它自己遍历到的文件。

本脚本反向检查：目录表声明了什么，数据源就必须有什么。缺一页即退出码 1。
"""
import argparse
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# 待机表：{"PlantX", "plants_anim/X/Idle.png", 33, 12.000000f}
#           路径后紧跟帧数
# 动作表：{"PlantX", "plants_anim/X/Fire.png", PLANT_VISUAL_FIRE, 25, 12, 12.0f}
#           路径后先跟动作类型，再跟帧数
ENTRY = re.compile(
    r'\{"(?P<plant>Plant\w+)",\s*"plants_anim/(?P<dir>[^/"]+)/(?P<clip>\w+)\.png",\s*'
    r'(?:(?P<kind>PLANT_VISUAL_\w+),\s*)?(?P<frames>\d+)'
)

# 受伤分阶表（v284）多一个状态号在名字与路径之间：
#   {"PlantWallnut", 8, "plants_anim/Wallnut/Damage1.png", 17, 12.000000f, 1}
# 单独一条正则，别把上面的 ENTRY 改复杂（那张表的结构不同，混用会互相误匹配）。
DAMAGE_ENTRY = re.compile(
    r'\{"(?P<plant>Plant\w+)",\s*(?P<state>\d+),\s*'
    r'"plants_anim/(?P<dir>[^/"]+)/(?P<clip>\w+)\.png",\s*(?P<frames>\d+)'
)


def collect():
    """(catalog_file, plant, dir, clip, frames or None)"""
    items = []
    for rel in ('native/src/animation/plant_idle_catalog.h',
                'native/src/animation/plant_action_catalog.h',
                'native/src/animation/plant_multinode_actions.h',
                'native/src/animation/plant_extra_actions.h',
                'native/src/animation/plant_visual_action.c',
                'native/src/animation/plant_damage_catalog.h',
                'native/src/animation/plant_block_catalog.h'):
        path = ROOT / rel
        if not path.is_file():
            continue
        for line in path.read_text(encoding='utf-8').splitlines():
            m = ENTRY.search(line)
            if m:
                frames = int(m.group('frames')) if m.group('frames') else None
                items.append((rel, m.group('plant'), m.group('dir'), m.group('clip'), frames))
                continue
            d = DAMAGE_ENTRY.search(line)
            if d:
                items.append((rel, d.group('plant'), d.group('dir'), d.group('clip'),
                              int(d.group('frames'))))
    return items


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--plants-dir', type=Path, default=ROOT / 'native/assets/game/plants_anim')
    args = ap.parse_args()

    base = args.plants_dir
    if not base.is_dir():
        print('ERROR: 植物动画源不存在: %s' % base, file=sys.stderr)
        return 1

    items = collect()
    problems = []
    for rel, plant, char, clip, frames in items:
        char_dir = base / char
        if not char_dir.is_dir():
            problems.append('%s: 缺角色目录 %s（%s）' % (plant, char, clip))
            continue
        pages = sorted(char_dir.glob(clip + '__part*.png'))
        if not pages:
            problems.append('%s: 缺 %s/%s 贴图（%s）' % (plant, char, clip, rel))
            continue
        if frames:
            need = math.ceil(frames / 4)
            if len(pages) != need:
                problems.append('%s: %s/%s 页数 %d，目录表要求 %d（%d 帧）'
                                % (plant, char, clip, len(pages), need, frames))

    # Split pumpkin layers must have matching pages for every registered clip.
    split_names = {'PlantPumpkin', 'PlantPumpkinFort', 'PlantPumpkinFire',
                   'PlantPumpkinFireIce', 'PlantPumpkinSun', 'PlantCatPumpkin'}
    for rel, plant, char, clip, frames in items:
        if plant not in split_names or not frames:
            continue
        for i in range(math.ceil(frames / 4)):
            back = base / char / ('%sBack__part%03d.png' % (clip, i))
            if not back.is_file():
                problems.append('%s: 缺前后分层页面 %s' % (plant, back))

    print('检查 %d 条目录项，角色目录 %d 个，问题 %d 处'
          % (len(items), len([p for p in base.iterdir() if p.is_dir()]), len(problems)))
    for item in problems:
        print('  [缺] ' + item, file=sys.stderr)
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
