#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""export_zombie_layer_order.py — 僵尸组件编号 / 绘制层次 / 变体开关的权威导出。

背景
----
僵尸的每一个可切换部件在 .res 的 layerDictionary 里都有一个编号（layer id）。
raster_frame() 按 (layer_id, draw_order) 升序绘制，升序 = 从后往前；这套顺序
此前已由人工逐帧校对过，工程里不能再靠猜。但"哪些层属于哪只手、哪个层该
在某个变体里关掉"一直只散落在注释和反编译代码里，改一次渲染就要重新查一遍。

本脚本只读 PCK，一次性导出三样东西：

  1. docs/僵尸组件渲染层次.json —— 机器可读的编号表、每帧绘制序列、
     drawOrder 值域、语义分组、各变体（含预留组合）的 hidden 集合、
     运行时合成顺序、护甲破损全阶段表与接入清单。
  2. docs/僵尸组件渲染层次.md   —— 同一份信息的人读版本（永久化）。
  3. 系统临时目录的「组件图鉴」PNG —— 每个手臂层单独渲染一栏，用来肉眼
     确认哪个是举起来的手、哪个是垂下来的手、哪个是拿门的手。

用法
----
  python tools/export_zombie_layer_order.py                # 出 JSON + MD + 图鉴
  python tools/export_zombie_layer_order.py --no-doc       # 只出图鉴，不写 docs
"""
from __future__ import annotations

import argparse
import collections
import json
import os
import re
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from PIL import Image, ImageChops, ImageDraw, ImageFont

from pvztool.animation import anime_extract as ae
from pvztool.paths import ROOT, default_pck
from pvztool.formats.pck_tool import Pck

Image.MAX_IMAGE_PIXELS = None

# 语义分组。依据：
#   - PVZ_Hybrid/.../TowerDefenseZombieDivineMage.cs 的 RaisedArms / LoweredArms
#   - PVZ_Hybrid/.../TowerDefenseZombieFlag.cs 的 SetFliters 状态机
#   - docs/僵尸外观与图层.md 的 layerDictionary 逐条核对
COMPONENT_GROUPS = {
    'arm_lowered': {
        'desc': '垂下/前伸的普通手臂组（原作 LoweredArms 同名集合）',
        'layers': ['anim_innerarm1', 'anim_innerarm2', 'anim_innerarm3',
                   'Zombie_outerarm_upper', 'Zombie_outerarm_hand',
                   'Zombie_outerarm_lower'],
        'source': 'TowerDefenseZombieDivineMage.cs LoweredArms(前4项) + 同组外侧手/下臂',
    },
    'arm_raised': {
        'desc': '抬起来握持物件的手臂组（原作 RaisedArms 同名集合，铁门/摇旗共用）',
        'layers': ['Zombie_innerarm_screendoor',
                   'Zombie_innerarm_screendoor_hand',
                   'Zombie_outerarm_screendoor'],
        'source': 'TowerDefenseZombieDivineMage.cs RaisedArms',
    },
    'flag_hand': {
        'desc': '摇旗专用握旗杆的手（掉头时被 SetFliters(open:false) 关掉）',
        'layers': ['Zombie_flaghand'],
        'source': 'TowerDefenseZombieFlag.cs DamagePointReach("Head")',
    },
    'arm_outer_front': {
        'desc': 'v139 前景外侧右手：编号都大于泳圈 15/16，必须画在 water 之后',
        'layers': ['Zombie_outerarm_hand', 'Zombie_outerarm_upper',
                   'Zombie_outerarm_lower'],
        'source': 'drawOrder 恒等于 layer id；bake_zombie_layers.py LAYER_GROUPS[arm_front]',
    },
    'hand_left_door': {
        'desc': ('v140 拿铁门的左臂：棕色袖子(5) + 小绿手(25)，位于门板左上；'
                 '摇旗 + 铁门时必须整组关闭，只关手会残留一截袖子'),
        'layers': ['Zombie_innerarm_screendoor',
                   'Zombie_innerarm_screendoor_hand'],
        'source': ('组件图鉴逐层栅格化 + Walk1 frame2 alpha bbox：'
                   '5=(57,53)-(85,72)，25=(53,53)-(64,69)'),
    },
    'hand_right_door': {
        'desc': ('v140 拿铁门的右手(26)：横在门板右缘；必须在门板之后画，'
                 '摇旗 + 铁门只保留这一只'),
        'layers': ['Zombie_outerarm_screendoor'],
        'source': 'Walk1 frame2 alpha bbox = (77,50)-(106,82)',
    },
    'door': {
        'desc': '铁门本体，必须画在拿门的手之前（手在最前面）',
        'layers': ['anim_screendoor'],
        'source': 'CharacterArmorData fliterAllDictionary Screendoor',
    },
    'water': {
        'desc': '水面泳圈/水花，必须画在铁门本体之后被门挡住',
        'layers': ['Zombie_duckytube', 'Zombie_whitewater', 'Zombie_whitewater2'],
        'source': 'TowerDefenseZombieFlag.cs ConfigureWaterLineVisualLayers',
    },
    'head': {
        'desc': '头部（掉头/换绿脸版本都替换这一组）',
        'layers': ['anim_head1', 'anim_head2', 'anim_tongue', 'anim_hair'],
        'source': 'DamagePoint 配置 Head',
    },
    'mustache': {
        'desc': '胡子彩蛋，编号 23（不是 25；25 是铁门内侧手）',
        'layers': ['Zombie_mustache'],
        'source': 'docs/僵尸外观与图层.md',
    },
    'armor': {
        'desc': '护甲外观层，按护甲列表打开',
        'layers': ['anim_cone', 'anim_bucket'],
        'source': 'CharacterArmorData fliterAllDictionary',
    },
}

# 运行时分层合成顺序（从后往前）。这是 draw_zombie_layered() 的 push 顺序，
# 也是所有离线样张必须遵守的顺序。铁门三段层序是本次修正的重点。
COMPOSE_ORDER = [
    'ZombieFlagpole overlay（旗面/旗杆：背景子节点，最先画；低于脑袋与护具）',
    'nohead / __shield（底图；铁门变体用 __shield 这条身体替换条）',
    'head / head_grossout（头部版本）',
    'mustache（胡子彩蛋，编号 23）',
    'water / Zombie_duckytube（泳圈 + 水花，编号 15/16/29）',
    'arm_front（外侧右手 27/28/30，必须在 water 之后 = 手压在鸭子泳圈上）',
    '__armor_cone / __armor_bucket / __armor_screendoor（护甲与铁门本体，编号 21/22/24；含 stage0/1/2 破损）',
    '__shield_front（拿门的手：普通铁门 25/26，摇旗铁门仅 26；必须在铁门之后 = 画面最前）',
]

VARIANTS = ('ZombieNormal', 'ZombieFlag', 'ZombieNormalScreendoor',
            'ZombieFlagScreendoor')
REP_CLIPS = ('Walk1', 'Eat', 'Death1', 'Swim')


def font(size):
    for p in ('C:/Windows/Fonts/msyh.ttc', 'C:/Windows/Fonts/simsun.ttc'):
        if os.path.isfile(p):
            try:
                return ImageFont.truetype(p, size)
            except OSError:
                pass
    return ImageFont.load_default()


def norm_dict(value):
    v = value.get('__dict__', value) if isinstance(value, dict) else (value or {})
    return {str(k).strip('"'): int(x) for k, x in v.items()}


def armor_stage_report():
    """只读扫描正式 PNG，把破损阶段的命名/覆盖/逐像素差异固化进权威表。"""
    base = os.path.join(ROOT, 'native', 'assets', 'game', 'zombies')
    fw, frame = 140, 2

    def cell(path):
        im = Image.open(path).convert('RGBA')
        return im.crop((frame * fw, 0, (frame + 1) * fw, im.height))

    def diff_px(d):
        # 统计「RGBA 任一通道不同」的像素数（与 6.4 节既有口径一致）：
        # 四通道取 lighter 再二值化，避免 Pillow 14 之后 getdata() 的弃用告警。
        r, g, b, al = d.split()
        nz = ImageChops.lighter(
            ImageChops.lighter(ImageChops.lighter(r, g), b), al).point(
                lambda v: 255 if v else 0)
        return nz.histogram()[255]

    folders = {}
    clips = set()
    for folder in ('ZombieNormal', 'ZombieFlag'):
        root = os.path.join(base, folder)
        if not os.path.isdir(root):
            continue
        pat = re.compile(r'^%s_(.+?)__armor_(?:cone|bucket)_stage\d\.png$'
                         % re.escape(folder))
        for fn in os.listdir(root):
            m = pat.match(fn)
            if m:
                clips.add(m.group(1))
        kinds = {}
        for kind in ('cone', 'bucket'):
            intact = os.path.join(root, '%s_Walk1__armor_%s.png' % (folder, kind))
            if not os.path.isfile(intact):
                continue
            a = cell(intact)
            states = []
            for stage in range(3):
                fn = '%s_Walk1__armor_%s_stage%d.png' % (folder, kind, stage)
                p = os.path.join(root, fn)
                item = {'stage': stage, 'file': fn, 'exists': os.path.isfile(p)}
                if item['exists']:
                    raw = ImageChops.difference(a, cell(p))
                    d = raw.convert('RGB')
                    item['diff_px_vs_intact'] = diff_px(raw)
                    box = d.getbbox()
                    item['diff_bbox'] = list(box) if box else None
                else:
                    item['diff_px_vs_intact'] = 0
                    item['diff_bbox'] = None
                states.append(item)
            kinds[kind] = states
        folders[folder] = kinds
    return {
        'rule_source': 'native/src/animation/zombie_armor_visual.h',
        'thresholds': [
            {'stage': 0, 'ratio': 'ratio > 0.666', 'suffix': '_stage0'},
            {'stage': 1, 'ratio': '0.333 < ratio <= 0.666', 'suffix': '_stage1'},
            {'stage': 2, 'ratio': 'ratio <= 0.333', 'suffix': '_stage2'},
        ],
        'intact_fallback': ('无后缀 __armor_<kind>.png 只在 stage == -1（screendoor）'
                            '或 stage 条带缺失时回退使用，不是满血显示的那一帧'),
        'file_pattern': '<folder>_<clip>__armor_<kind>[_stage<N>].png',
        'clips_with_stages': sorted(clips),
        'sample_frame': frame,
        'folders': folders,
    }


def build_doc(report, variants):
    L = []
    A = L.append
    A('# 僵尸组件渲染层次（权威表）')
    A('')
    A('> 本文件由 `tools/export_zombie_layer_order.py` 从 PCK 内的 `.res` 自动导出，')
    A('> **请勿手工编辑**；改规则请改脚本再重新生成。机器可读版本见同目录 `僵尸组件渲染层次.json`。')
    A('')
    A('## 1. 编号与绘制顺序')
    A('')
    A('- 每个组件是 `layerDictionary` 里的一个编号（layer id），**只在所属角色资源内有效**，不是全局 ID。')
    A('- 绘制排序键是 `(layer_id, draw_order)` **升序 = 从后往前**（先画的被后画的盖住）。')
    A('  见 `anime_extract.py::raster_frame` 的 `items.sort(key=lambda z: (z[0], z[1]))`。')
    A('- 纹理图集页号 `page` **不是**层级，早期拿它排序导致橄榄球僵尸的头被球衣盖住。')
    A('- `sliceFlags` 运行时不读取，不能当可见性开关。')
    A('- 这套顺序此前已逐帧人工校对过，表现基本正确；本次只记录并修「组件开关」，不重排顺序。')
    A('- **实测本资源里每一层的 `draw_order` 恒等于它的 `layer_id`**（见下表值域），')
    A('  所以「组件编号」本身就是前后顺序：编号小的先画 = 在后面，编号大的后画 = 在前面。')
    A('  这解释了门板(24) 会盖住 24 之前的层、而前景手(25/26) 天然该压在门上；')
    A('  一旦把它们拆成独立 PNG 条带叠加，就必须按编号顺序还原，不能按资源文件名或')
    A('  烘焙脚本的输出顺序来排。')
    A('')
    A('| ID | 组件名 | drawOrder 范围 | 出现帧数 | 语义分组 |')
    A('|---:|---|---|---|---|')
    by_id = report['layers_by_id']
    for lid in sorted(by_id, key=int):
        row = by_id[lid]
        st = report['layer_stats'].get(lid, {})
        rng = '%s~%s' % (st.get('min', '-'), st.get('max', '-')) if st else '-'
        groups = ','.join(row['groups']) or '-'
        A('| %s | `%s` | %s | %s | %s |' %
          (lid, row['name'], rng, st.get('frames', '-'), groups))
    A('')
    A('## 2. 手部组件（重点）')
    A('')
    A('原作把普通僵尸的手分成两组，`TowerDefenseZombieDivineMage.cs` 里直接叫：')
    A('')
    A('```csharp')
    A('RaisedArms  = { Zombie_innerarm_screendoor,')
    A('               Zombie_innerarm_screendoor_hand,')
    A('               Zombie_outerarm_screendoor };')
    A('LoweredArms = { anim_innerarm1, anim_innerarm2,')
    A('               anim_innerarm3, Zombie_outerarm_upper };')
    A('```')
    A('')
    A('注意 `screendoor` 这组虽然名字带铁门，**并不是铁门专属**：它是「抬起来握东西的手」，')
    A('铁门僵尸、摇旗僵尸、神谕法师共用。名字只反映最早做这套部件时的用途。')
    A('')
    for g in ('arm_lowered', 'arm_raised', 'flag_hand', 'arm_outer_front',
              'hand_left_door', 'hand_right_door', 'door'):
        info = COMPONENT_GROUPS[g]
        ids = ', '.join('%s(%s)' % (n, report['layers'][n]) for n in info['layers'])
        A('- **%s** — %s：%s' % (g, info['desc'], ids))
    A('')
    A('### 摇旗状态机（`TowerDefenseZombieFlag.cs`）')
    A('')
    A('> 「初始行走」不是源码里直接写的一条 `SetFliters`，而是由下面几个事件')
    A('> 反向推出、再经逐帧画面对照确认后固化进 `visual_default_hidden_layers()` 的。')
    A('')
    A('| 事件 | 打开 | 关闭 |')
    A('|---|---|---|')
    A('| 初始行走 | `Zombie_flaghand`(4) + RaisedArms(5/25/26) + 旗杆子动画 | LoweredArms(1/2/3/27/28/30) |')
    A('| `AttackEntered`（有盾） | `Zombie_outerarm_upper`，未半血再加 `Zombie_outerarm_hand` / `_lower` | — |')
    A('| `AttackExited` | — | 上述三层 |')
    A('| `DamagePointReach("Head")` | `anim_innerarm1/2/3`（切回普通臂） | `Zombie_flaghand`、`Zombie_innerarm_screendoor`，旗杆隐藏 |')
    A('| `DamagePointReach("Arm")` | `Zombie_outerarm_upper` | 旗杆换成破损图 |')
    A('| `ArmorDamagePointReach` | `Zombie_innerarm_screendoor`（举臂组） | `anim_innerarm1/2/3`（垂手组） |')
    A('')
    A('## 3. 变体默认隐藏层（`visual_default_hidden_layers`）')
    A('')
    A('| 变体 | 隐藏的编号 | 隐藏的组件名 |')
    A('|---|---|---|')
    for v in VARIANTS:
        ids = sorted(variants[v]['hidden'])
        names = ', '.join('`%s`' % by_id[str(i)]['name'] for i in ids if str(i) in by_id)
        A('| `%s` | %s | %s |' % (v, ', '.join(map(str, ids)), names))
    A('')
    A('## 4. 运行时合成顺序（从后往前）')
    A('')
    for i, step in enumerate(COMPOSE_ORDER, 1):
        A('%d. %s' % (i, step))
    A('')
    A('**鸭子 / 铁门**：`water` 必须先画，`shield` 后画，鸭子才会被门挡住。')
    A('**拿门的手**：`shield_front`（编号 25 / 26）必须最后画，才会压在门板上。')
    A('**旗帜 / 脑袋 / 护具**：`ZombieFlagpole` 是背景子精灵，最先画；头在 body 里、')
    A('护甲是叠在 body 之后的独立条带，两者自然都盖住旗帜。')
    A('**泳圈 / 右手**：外侧右手 27/28/30 的 drawOrder 大于泳圈 15/16，同帧栅格化时')
    A('手压在泳圈上；把 water 整组抽成条带后必须在 water 之后补 `arm_front`，')
    A('否则鸭子会反过来盖住右手。')
    A('**摇旗 + 铁门**：不是「不画手」。左臂 5/25 关闭，右手 26 仍要在门板之后')
    A('画回来（详见第 7 节）。v139 曾简单粗暴地把整个 `shield_front` 关掉，门上光秃秃。')
    A('')
    A('## 5. v138 修正的两个渲染错误')
    A('')
    A('### 5.1 摇旗僵尸左手：垂手与举手同时出现')
    A('')
    A('- 现象：摇旗僵尸身上同时出现「握旗杆的手」和「垂到腹部下方的手」。')
    A('- 根因：`visual_default_hidden_layers(props, "ZombieFlag")` 以前隐藏的是')
    A('  **RaisedArms(5/25/26)**，却把 **LoweredArms(1/2/3/27/28/30)** 全留着，')
    A('  正好配反了。相对普通僵尸只多开了一个 `Zombie_flaghand`(4)，没有关掉任何垂手。')
    A('- 修正：`ZombieFlag` 改为隐藏 LoweredArms + 胡子(23)，保留 `Zombie_flaghand`')
    A('  与整个 RaisedArms。所有摇旗类变体共用这份 `ZombieFlag` body，一处改全覆盖。')
    A('')
    A('### 5.2 铁门僵尸右手：拿门的手被门板盖住 / 直接缺失')
    A('')
    A('- 现象：铁门僵尸看不到压在门板上的那只手；鸭子泳圈画在门前面。')
    A('- 根因一（资源）：`export_character()` 只有 `variant == "ZombieNormalScreendoor"`')
    A('  时才会拆出 `__shield_front`，`ZombieFlag` 等变体只有 `__armor_screendoor`。')
    A('  门板是独立条带、叠在 body 之后，于是把 body 里的手整个盖住。')
    A('- 根因二（运行时）：`zombie_sprite.c` 的 `shield_variant` 被硬编码成')
    A('  `!strcmp(name, "ZombieNormalScreendoor")`，其它铁门类型根本不会画前景手；')
    A('  而 `__shield` 缺失时还会把 `shield_variant` 一并清零。')
    A('- 修正（v138）：`shield_variant` 改按 `ZSPR[type].armor == "screendoor"`')
    A('  判定；`__shield` 缺失时不再清零，保证前景手仍会绘制。')
    A('- 撤回（v139）：v138 曾让 `ZombieFlag` 也产出 `__shield_front`，但摇旗 + 铁门时')
    A('  左手已经在举旗杆，再补前景手就是第三只手（见 6.2）。现在只有')
    A('  `ZombieNormalScreendoor` 产这条前景条带；按护甲名命中的运行时也只有非摇旗铁门。')
    A('')
    A('### 5.3 样张层序')
    A('')
    A('旧样张把 `water` 叠在整套组合**之后**，所以鸭子盖住了铁门。正确构图是')
    A('`body -> water -> 门 -> 前景手`，重出的样张一律按此顺序。')
    A('')
    A('## 6. v139 三条组件规则修正 + 铁桶破损预览')
    A('')
    A('### 6.1 泳圈僵尸：右手优先于鸭子')
    A('')
    A('- 现象：入水形态里黄色泳圈盖住了绿色前伸的右手。')
    A('- 根因：`auto_drop = {15,16,21,22,24,29}` 把水层整组从 body 抽走，')
    A('  运行时又作为一条独立条带叠在 `nohead` 之后。按编号，泳圈 15/16 应先画、')
    A('  外侧右手 27/28/30 后画；整条带叠加把这个交错抹平了。')
    A('- 修正：新增 `arm_front` 层（27/28/30），在 `water` 之后、护甲之前绘制。')
    A('  `bake_zombie_layers.py` 的 `LAYER_GROUPS` 与 `package_data.py` 切页白名单同步；')
    A('  `zombie_sprite.c::draw_zombie_layered()` 用共同 resident 帧单独画，')
    A('  旧数据包缺这条资源时自然跳过，不会让整只僵尸消失。')
    A('- 取舍（如实记录）：原作里 29 号半透明水花排在 27/28 之后、30 之前；')
    A('  条带方案让 27/28/30 整组都在水花之上，差异仅限半透明水花与手臂交界，')
    A('  逐帧放大对比肉眼不可辨。若要逐像素一致，可改成「入水整帧替换」——')
    A('  把 water 层与 body 同帧栅格化成 `__water_body`，`ZVIS_WATER` 时替换 `nohead`。')
    A('')
    A('### 6.2 摇旗 + 铁门：拿铁门的左手不绘制')
    A('')
    A('- 现象：这个组合里，举旗杆的手之外还多出一只横在门板上的手。')
    A('- 事实：工程里**没有**「摇旗铁门」正式类型 —— `zombie_sprites_data.h` 的')
    A('  `screendoor` 只有 `ZombieNormal`，摇旗只有 `ZombieFlag` / `ZombieFlagCone`')
    A('  （`td_zombie.h` 手工补条目）。')
    A('- v139 的临时做法是「组合时不补 `shield_front`」，门上光秃秃。')
    A('- **v140 已改成完整的组合规则**（见第 7 节）：关闭拿门的左臂 5/25，')
    A('  保留并在门后补画拿门的右手 26。原作没有归没有，渲染不能留坑。')
    A('')
    A('### 6.3 旗帜层次低于脑袋与防具')
    A('')
    A('- 规则：旗面与旗杆是挂在身体**后面**的子节点，不能压在头、路障、铁桶前。')
    A('- 根因：`export_character()` 两处 overlay 合成都是 `img.alpha_composite(oimg)`，')
    A('  把旗帜叠在 body 之后（画面最前）。')
    A('- 修正：改为 `oimg.alpha_composite(img)` 后再赋回，即先旗帜后身体；')
    A('  主条带与 `__noarm` 破损旗两处同步。握旗杆的手（层 4）在 body 里，')
    A('  仍压在旗杆上；护甲条带叠在 body 之后，自然盖住旗帜。')
    A('- 影响面：Walk1 逐帧实测差异 263~431 px / 17500 px，集中在旗杆与身体、')
    A('  手的交叠处；旗面本来就在头侧、不与护甲重叠，所以不是大幅改画面，')
    A('  但层级语义必须与原作一致。')
    A('')
    A('### 6.4 铁桶破损表现')
    A('')
    A('- 资源与运行时都在：`ZombieNormal_Walk1__armor_bucket_stage0/1/2.png` 与完整桶')
    A('  逐像素差异 955 / 1043 / 1134 px，破损区在 (58,14)-(98,54)，stage2 明显压扁开裂；')
    A('  `zombie_armor_visual.h` 的 0.666 / 0.333 阈值对 `cone` 和 `bucket` 同时生效。')
    A('- 缺的是**预览**：旧总览只出了「路障 破损」列。现在护具总览与摇旗总览')
    A('  都补上「铁桶 破损」「摇旗 铁桶破损」两列（用正式 `__armor_bucket_stage2` 条带）。')
    A('- v140：破损**分三个阶段**（stage0/1/2），只展示 stage2 不够。全阶段表见第 8 节，')
    A('  `pvz_armor_stages.png` / `pvz_armor_stage_detail.png` 展示四态递进形变。')
    A('')
    A('## 7. v140：摇旗 + 铁门组合的完整渲染规则')
    A('')
    A('用户明确要求：「原作里没有归没有，渲染还是不要出问题，也许之后我会想加上呢」。')
    A('所以不能靠「反正没有这个类型，干脆不画手」糊过去，规则必须自洽、随时可接入。')
    A('')
    A('### 7.1 两只手的身份（逐层单独栅格化实测，Walk1 frame 2）')
    A('')
    A('| 编号 | 组件 | alpha bbox | 画面身份 |')
    A('|---:|---|---|---|')
    A('| 4 | `Zombie_flaghand` | (50,51)-(66,67) | 握旗杆的手，组合态保留 |')
    A('| 5 | `Zombie_innerarm_screendoor` | (57,53)-(85,72) | 棕色袖子，门板左上 |')
    A('| 25 | `Zombie_innerarm_screendoor_hand` | (53,53)-(64,69) | 小绿手，与 5 组成**拿门的左臂** |')
    A('| 26 | `Zombie_outerarm_screendoor` | (77,50)-(106,82) | **拿门的右手**，门板右缘 |')
    A('')
    A('5 + 25 必须**整组关闭**：只关 25 会在门板左上残留一截棕色袖子。')
    A('')
    A('### 7.2 三代方案')
    A('')
    A('| 版本 | body 里的手 | 门之后补画 | 结果 |')
    A('|---|---|---|---|')
    A('| v138 | 4 + 5 + 25 + 26 | 25 + 26 | 多出拿门的左手（三只手） |')
    A('| v139 | 4 + 5 + 25 + 26 | 无 | 26 被门板挡掉大半，门上光秃秃 |')
    A('| **v140** | **仅 4** | **仅 26** | 握旗杆 + 握门右手，无多余手臂 |')
    A('')
    A('v139 → v140 在同一个 cell 上有 13894 个 4 倍样张像素不同（约 870 个原始像素），')
    A('差异集中在门板左上的左臂与门板右缘的右手，不是「改了看不出来」。')
    A('')
    A('### 7.3 预留变体契约')
    A('')
    A('| 项 | 值 |')
    A('|---|---|')
    A('| 变体名 | `ZombieFlagScreendoor`（`VARIANTS` / `visual_default_hidden_layers` 已登记） |')
    A('| 资源配方 | `ZombieNormal.res` + `ZombieFlagpole(Idle)` overlay（`extract_overlay_variants.py` 已登记） |')
    A('| body 隐藏层 | 见第 3 节表；= 摇旗隐藏集 ∪ {5, 25, 26} |')
    A('| 前景条带 | `<folder>_<clip>__shield_front.png`，`only_layers = {26}` |')
    A('| 合成顺序 | `ZombieFlagpole -> body -> mustache -> water -> arm_front -> 门板(24) -> 26` |')
    A('| 运行时 | `shield_variant` 按 `ZSPR[type].armor == "screendoor"` 命中；通用分支在门后画 `__shield_front`。`ZombieFlagScreendoor` folder 跳过 `__shield` 身体替换条，因为它是专用 body。 |')
    A('')
    A('**日后真正接入游戏需要补齐**（本次按用户约束没有做，也没有写入 NAS 游戏资源）：')
    A('')
    A('1. `native/src/animation/zombie_sprites_data.h` 加 `ZSCLIP` / `ZSPR` 行，`folder = "ZombieFlagScreendoor"`、`armor = "screendoor"`。')
    A('2. `native/src/orig/td_zombie.h` 加类型定义与血量/护甲数据。')
    A('3. 跑 `extract_overlay_variants.py --only ZombieFlagScreendoor`，再用 `rebake_normal_variants.py` 缩放到正式 cell 规格（该脚本已支持用 `ZombieNormal` body 作几何基准）。')
    A('4. `package_data.py` 的切页白名单已含 `__shield_front`，但目录清单需加入新 folder 的 body clip。')
    A('5. 若日后要给它做分层变体（绿脸/胡子/入水），补 `__nohead` 等条带即可；`draw_zombie_layered()` 已对该 folder 放行。')
    A('')
    A('## 8. 护甲破损阶段表（cone / bucket）')
    A('')
    A('- 阈值来源：`native/src/animation/zombie_armor_visual.h`，')
    A('  `ratio > 0.666 -> stage0`、`0.333 < ratio <= 0.666 -> stage1`、`ratio <= 0.333 -> stage2`。')
    A('- 命名：`zs_armor_path()` 生成 `<folder>_<clip>__armor_<kind>_stage<N>.png`；')
    A('  `stage == -1`（screendoor）或 stage 资源缺失时才回退到无后缀 `__armor_<kind>.png`。')
    A('  也就是说**无后缀的「完整」条带是回退图，不是满血时显示的那一帧**。')
    A('- 覆盖：`ZombieNormal` 与 `ZombieFlag` 各 18 条 stage 条带 = 2 种护甲 × 3 阶段 × `Walk1/Walk2/Eat`；')
    A('  `Death1/Death2` 没有 stage 条带（护甲在死亡演出里已不在）。')
    A('')
    A('| folder | 护甲 | 完整→stage0 | 完整→stage1 | 完整→stage2 |')
    A('|---|---|---:|---:|---:|')
    for folder, kinds in report['armor_stages']['folders'].items():
        for kind, states in kinds.items():
            nums = [s['diff_px_vs_intact'] for s in states]
            A('| `%s` | `%s` | %s | %s | %s |' %
              (folder, kind, nums[0], nums[1], nums[2]))
    A('')
    A('（差异像素数为 Walk1 frame 2 单帧、相对无后缀完整条带的逐像素统计。）')
    A('路障从完好 → 顶部缺口 → 弯折 → 完全压扁；铁桶从完好 → 轻微凹痕 → 侧面裂口 → 压扁开裂，')
    A('四态递进。`preview_zombie_layers.py::build_stage_sheets()` 直接读这批正式 PNG 出图，')
    A('不是离线重渲染，所以预览与游戏内表现同源。')
    A('')
    A('## 9. 代表帧绘制序列（从后往前）')
    A('')
    for clip, info in report['representative_frames'].items():
        A('### %s  frame=%d' % (clip, info['frame']))
        A('')
        A('```')
        A(' -> '.join('%d:%s@%d' % (x['layer_id'], x['layer'], x['draw_order'])
                      for x in info['sequence']))
        A('```')
        A('')
    A('## 10. 数据来源')
    A('')
    A('- `.res`：%s' % report['source_path'])
    A('- 排序实现：`tools/pvztool/animation/anime_extract.py` `slice_iter` / `raster_frame`')
    A('- 反编译依据：`PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefenseZombieFlag.cs`、')
    A('  `TowerDefenseZombieDivineMage.cs`、`docs/僵尸外观与图层.md`')
    A('')
    return '\n'.join(L) + '\n'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--char', default='ZombieNormal')
    ap.add_argument('--pck', default=default_pck())
    ap.add_argument('--out', default=os.path.join(tempfile.gettempdir(),
                                                  'pvz_zombie_layer_order'))
    ap.add_argument('--docs', default=os.path.join(ROOT, 'docs'))
    ap.add_argument('--no-doc', action='store_true')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)

    pck = Pck(a.pck)
    mraw = pck.read(pck.find(ae.DEFAULT_MANIFEST)).decode('utf-8', 'replace')
    manifest = ae.GlobalAtlasManifest(mraw)
    res = ae.find_char_res(pck, a.char)
    if not res:
        print('NOT FOUND:', a.char)
        return 2
    props = ae.parse_res(pck.read(res))
    clips = ae.get_clips(props)
    start, count, rects, pages = manifest.resolve(props.get('animeFile'))
    atlas = ae.Atlas(pck.read(pck.find(ae.DEFAULT_ATLAS)))
    skip_media = ae.detect_fill_media(atlas, rects, pages)

    ldict = norm_dict(props.get('layerDictionary'))
    mdict = norm_dict(props.get('mediaDictionary'))
    by_name = {v: k for k, v in ldict.items()}
    media_by_id = {v: k for k, v in mdict.items()}
    group_of = collections.defaultdict(list)
    for g, info in COMPONENT_GROUPS.items():
        for n in info['layers']:
            group_of[n].append(g)

    # 全帧统计：每层的 drawOrder 值域 / 出现帧数
    stats = collections.defaultdict(lambda: {'min': 1 << 30, 'max': -1, 'frames': 0})
    for f in range(int(props['frameMax'])):
        seen = {}
        for mid, page, lid, order, t, alpha in ae.slice_iter(props, f, pages, skip_media):
            seen.setdefault(lid, set()).add(order)
        for lid, orders in seen.items():
            s = stats[lid]
            s['min'] = min(s['min'], min(orders))
            s['max'] = max(s['max'], max(orders))
            s['frames'] += 1

    # 代表帧：完整绘制序列（含 media 名，便于核对）
    import math
    auto_drop, armor_map = ae.layer_masks(props, a.char)
    hidden_layers = ae.visual_default_hidden_layers(props, a.char)
    drop = set(auto_drop) | set(hidden_layers)
    bbox_drop = drop - set(armor_map.values())
    minx = miny = 1e18
    maxx = maxy = -1e18
    for f in range(int(props['frameMax'])):
        b = ae.slice_bbox(props, f, rects, pages, skip_media, drop_layers=bbox_drop)
        if b[0] >= 1e17:
            continue
        minx, maxx = min(minx, b[0]), max(maxx, b[2])
        miny, maxy = min(miny, b[1]), max(maxy, b[3])
    ox, oy = math.floor(minx), math.floor(miny)
    cw, ch = int(math.ceil(maxx) - ox), int(math.ceil(maxy) - oy)

    rep_frames = {}
    for clip in REP_CLIPS:
        if clip not in clips:
            continue
        f0, f1 = clips[clip]
        f = f0 + min(2, f1 - f0)
        seq = []
        for mid, page, lid, order, t, alpha in ae.slice_iter(props, f, pages, skip_media):
            seq.append({'layer_id': lid, 'layer': by_name.get(lid, '?'),
                        'draw_order': order, 'media_id': mid,
                        'media': media_by_id.get(mid, '?')})
        seq.sort(key=lambda x: (x['layer_id'], x['draw_order']))
        rep_frames[clip] = {'frame': f, 'sequence': seq}

    variants = {}
    for v in VARIANTS:
        h = ae.visual_default_hidden_layers(props, v)
        variants[v] = {'hidden': sorted(h),
                       'hidden_names': [by_name.get(i, '?') for i in sorted(h)]}

    armor_stages = armor_stage_report()
    composite_hidden = sorted(ae.visual_default_hidden_layers(
        props, 'ZombieFlagScreendoor'))
    composite_variants = {
        'ZombieFlagScreendoor': {
            'exists_in_game': False,
            'reason': '原作与工程 ZSPR 均无此类型；用户要求渲染规则完整、日后可加',
            'recipe': 'ZombieNormal.res + ZombieFlagpole(Idle) overlay',
            'recipe_source': 'tools/extract_overlay_variants.py RECIPES',
            'hidden_layers': composite_hidden,
            'hidden_names': [by_name.get(i, '?') for i in composite_hidden],
            'front_layers': sorted(ldict[n] for n in
                                   ('Zombie_outerarm_screendoor',) if n in ldict),
            'front_layer_names': ['Zombie_outerarm_screendoor'],
            'front_strip': '__shield_front',
            'body_replacement_strip': None,
            'compose_order': [
                'ZombieFlagpole overlay', 'body', 'mustache', 'water',
                'arm_front', '__armor_screendoor (24)', '__shield_front (26)',
            ],
            'runtime': ('shield_variant 按 ZSPR[type].armor == "screendoor" 命中；'
                        'draw_zombie_legacy() 通用分支在门后画 __shield_front；'
                        'flag_door_composite 跳过共享 body 的 __shield 替换条'),
            'activation_checklist': [
                'zombie_sprites_data.h 增加 ZSCLIP / ZSPR 行（folder=ZombieFlagScreendoor, armor=screendoor）',
                'td_zombie.h 增加类型定义与血量/护甲数据',
                'extract_overlay_variants.py --only ZombieFlagScreendoor 烘焙',
                'rebake_normal_variants.py 用 ZombieNormal body 作几何基准缩放到正式 cell',
                'package_data.py 目录清单加入新 folder 的 body clip',
            ],
        },
    }

    report = {
        'character': a.char,
        'source_path': res['path'],
        'draw_sort': ['layer_id', 'draw_order'],
        'draw_sort_note': '升序 = 从后往前；texture atlas page 不是层级；sliceFlags 不是可见性',
        'canvas': {'origin': [ox, oy], 'size': [cw, ch]},
        'layers': ldict,
        'layers_by_id': {str(lid): {'name': name,
                                    'groups': group_of.get(name, [])}
                         for name, lid in ldict.items()},
        'layer_stats': {str(k): v for k, v in stats.items()},
        'component_groups': COMPONENT_GROUPS,
        'compose_order': COMPOSE_ORDER,
        'variants': variants,
        'composite_variants': composite_variants,
        'armor_stages': armor_stages,
        'representative_frames': rep_frames,
        'clips': {k: list(v) for k, v in clips.items()},
    }

    # ---- 组件图鉴：每个手臂/门/水层单独渲染 -------------------------------
    focus = []
    for g in ('arm_lowered', 'arm_raised', 'flag_hand', 'door', 'water', 'mustache'):
        for n in COMPONENT_GROUPS[g]['layers']:
            if n in ldict:
                focus.append((ldict[n], n, g))
    focus.sort()
    frame = rep_frames['Walk1']['frame']
    body = ae.raster_frame(props, atlas, frame, rects, pages, ox, oy, cw, ch,
                           skip_media=skip_media, drop_layers=drop)
    fnt = font(13)
    fnt_s = font(11)
    scale = 2
    cellw, cellh = cw * scale, ch * scale + 44
    cols = 6
    rows = (len(focus) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * cellw, rows * cellh + 30), (248, 248, 248))
    dr = ImageDraw.Draw(sheet)
    dr.text((8, 6), '%s  组件图鉴（frame %d）：淡灰=身体轮廓，彩色=该组件单独渲染' %
            (a.char, frame), fill=(20, 20, 20), font=fnt)
    for i, (lid, name, group) in enumerate(focus):
        cx, cy = (i % cols) * cellw, 30 + (i // cols) * cellh
        only = ae.raster_frame(props, atlas, frame, rects, pages, ox, oy, cw, ch,
                               skip_media=skip_media, only_layers={lid})
        panel = Image.new('RGBA', (cw, ch), (255, 255, 255, 255))
        if body:
            ghost = body.copy()
            r, g, b, al = ghost.split()
            al = al.point(lambda v: int(v * 0.18))
            panel.alpha_composite(Image.merge('RGBA', (r, g, b, al)))
        if only:
            panel.alpha_composite(only)
        panel = panel.resize((cellw, ch * scale), Image.LANCZOS).convert('RGB')
        sheet.paste(panel, (cx, cy + 44))
        dr.rectangle((cx, cy + 44, cx + cellw - 1, cy + 44 + ch * scale - 1),
                     outline=(210, 210, 210))
        dr.text((cx + 4, cy + 2), '%d  %s' % (lid, name), fill=(15, 15, 15), font=fnt)
        st = stats.get(lid, {})
        dr.text((cx + 4, cy + 20),
                '%s | order %s~%s | %d frames' %
                (group, st.get('min', '-'), st.get('max', '-'), st.get('frames', 0)),
                fill=(110, 110, 110), font=fnt_s)
    atlas_png = os.path.join(a.out, 'pvz_component_atlas.png')
    sheet.save(atlas_png)
    print('[atlas] %s  (%d components)' % (atlas_png, len(focus)))

    # ---- 组合对比：现状 vs 修正 --------------------------------------------
    # 现状：ZombieFlag 关掉 5/25/26（举臂组），保留垂手组 -> 两只手同时出现
    # 修正：关掉垂手组 + 普通外侧手，保留举臂组 + flaghand
    lowered = {ldict[n] for n in COMPONENT_GROUPS['arm_lowered']['layers'] if n in ldict}
    raised = {ldict[n] for n in COMPONENT_GROUPS['arm_raised']['layers'] if n in ldict}
    door = {ldict[n] for n in COMPONENT_GROUPS['door']['layers'] if n in ldict}
    water = {ldict[n] for n in COMPONENT_GROUPS['water']['layers'] if n in ldict}
    flaghand = {ldict[n] for n in COMPONENT_GROUPS['flag_hand']['layers'] if n in ldict}
    base_hidden = set(ae.visual_default_hidden_layers(props, 'ZombieNormal'))

    combos = [
        ('普通基准', base_hidden),
        ('摇旗 现状', set(ae.visual_default_hidden_layers(props, 'ZombieFlag'))),
        ('摇旗 修正(关垂手/开举手)', (base_hidden | lowered) - raised - flaghand),
        ('铁门 现状', set(ae.visual_default_hidden_layers(props, 'ZombieNormalScreendoor'))),
        ('铁门 修正(手在最前)', (base_hidden | lowered) - raised),
    ]
    cw2, ch2 = cw * scale, ch * scale
    sheet2 = Image.new('RGB', (len(combos) * cw2, ch2 + 50), (248, 248, 248))
    dr2 = ImageDraw.Draw(sheet2)
    for i, (label, hidden) in enumerate(combos):
        d = set(drop) | hidden
        img = ae.raster_frame(props, atlas, frame, rects, pages, ox, oy, cw, ch,
                              skip_media=skip_media, drop_layers=d)
        # 铁门组合：先画门，再画拿门的手（前景）
        if '铁门' in label:
            door_img = ae.raster_frame(props, atlas, frame, rects, pages,
                                       ox, oy, cw, ch, skip_media=skip_media,
                                       only_layers=door)
            hand_img = ae.raster_frame(props, atlas, frame, rects, pages,
                                       ox, oy, cw, ch, skip_media=skip_media,
                                       only_layers=raised)
            if door_img:
                img.alpha_composite(door_img)
            if hand_img:
                img.alpha_composite(hand_img)
        if 'water' in label.lower():
            pass
        panel = Image.new('RGBA', (cw, ch), (255, 255, 255, 255))
        panel.alpha_composite(img)
        sheet2.paste(panel.resize((cw2, ch2), Image.LANCZOS).convert('RGB'),
                     (i * cw2, 50))
        dr2.text((i * cw2 + 5, 6), label, fill=(20, 20, 20), font=fnt)
        dr2.text((i * cw2 + 5, 26), 'hidden=%s' % sorted(hidden),
                 fill=(120, 120, 120), font=fnt_s)
    combo_png = os.path.join(a.out, 'pvz_hand_combo_compare.png')
    sheet2.save(combo_png)
    print('[combo] %s' % combo_png)

    if not a.no_doc:
        jp = os.path.join(a.docs, '僵尸组件渲染层次.json')
        with open(jp, 'w', encoding='utf-8') as fp:
            json.dump(report, fp, ensure_ascii=False, indent=1)
        mp = os.path.join(a.docs, '僵尸组件渲染层次.md')
        with open(mp, 'w', encoding='utf-8') as fp:
            fp.write(build_doc(report, variants))
        print('[doc] %s' % jp)
        print('[doc] %s' % mp)
    return 0


if __name__ == '__main__':
    sys.exit(main())
