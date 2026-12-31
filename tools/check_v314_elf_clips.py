#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v314 精灵系 Scared / Fade 页 + 孢子出场缩放 接线核对。

背景
----
精灵系（PuffShroomElf / ScaredyShroomElf）在 v301 接通了机制（50 秒寿命、
不被索敌、36 向孢子），v309 给「消散」补了一次性动作，但当时拿的是
**已经烘好的 Fire / Shooting 页**顶替：受惊当帧就把 36 发打出去，与
原作 `AnimeCompleted("Scared") -> Vanish(true)`（播完 1.083s 才爆）不符；
寿命到点更是直接销毁，没有 Fade 前摇。

pck 里其实都有：ScaredyShroomElf 的 Scared[31-43]、PuffShroomElf 的
Fade[47-61]。本版把两条页按 1:1 烘出来并接上，顺带补孢子弹
0.25 秒 0→1 的出膛放大（原作 ProjectilePuffShroomElfPuff.Refresh）。

难点是**两条页都比 Idle 画布大**：Scared 100x101 vs Idle 84x77
（蜷成一团时整只趴到地面线以下），Fade 48x51 vs Idle 44x39（往上飘）。
绘制侧 `scale = height / tex_height` 只认页高，不补偿就会在切换瞬间
把整株缩小 21% / 19%。补偿公式沿用 v226 / v305，见
`native/src/animation/plant_action_geom.h`。

核对项
------
A. 动作表 / 枚举 / 几何表三条登记一致
B. 落盘页码、尺寸、帧数（13 / 15），Idle 页未被改写
C. 页几何自洽：L==R、idle_h 等于真实 Idle 页高、每帧不贴边
D. 绘制侧几何分支只按「名字 + 页尺寸」命中，公共路径 / v226 / v305 未污染
E. 预取：Fade 单独排全段，Scared 由 v256 既有循环覆盖（不重复）
F. 状态机：先播后爆、播完才销毁、自己推进动画、退路仍在、懒初始化不复活
G. 孢子出场缩放：按弹种名判定、0.25s、与 v.life=2.0 对齐
H. 睡眠规则**未改**（用户 2026-11-15 明确「我没说要免睡」）

用法：python tools/check_v314_elf_clips.py
"""
import io
import json
import os
import re
import sys

ROOT = os.environ.get('PVZ_ROOT') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OK = 0
BAD = 0


def chk(cond, msg):
    global OK, BAD
    if cond:
        OK += 1
        print('  ok   %s' % msg)
    else:
        BAD += 1
        print('  FAIL %s' % msg)


def read(rel):
    with io.open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    s = re.sub(r'//[^\n]*', '', s)
    return s


def section(title):
    print('\n%s' % title)


CAT = read('native/src/animation/plant_action_catalog.h')
ENUM = read('native/src/animation/plant_visual_action.h')
GEOM = read('native/src/animation/plant_action_geom.h')
PS = read('native/src/animation/plant_sprite.c')
BP = read('native/src/battle/battle_plants.c')
BR = read('native/src/battle/battle_render.c')
WIDE = read('native/src/animation/plant_wide_canvas.h')
BLOCK = read('native/src/animation/plant_block_geom.h')
BAKE = read('tools/bake_elf_action_clips.py')

CAT_C = strip_comments(CAT)
GEOM_C = strip_comments(GEOM)
BP_C = strip_comments(BP)
PS_C = strip_comments(PS)

section('A. 动作表 / 枚举 / 几何表登记')

scared = re.search(
    r'\{"PlantScaredyShroomElf",\s*"([^"]+)",\s*PLANT_VISUAL_SCARED,\s*(\d+),\s*(\d+),\s*([\d.]+)f\}', CAT_C)
fade = re.search(
    r'\{"PlantPuffShroomElf",\s*"([^"]+)",\s*PLANT_VISUAL_FADE,\s*(\d+),\s*(\d+),\s*([\d.]+)f\}', CAT_C)
chk(scared is not None, '目录表有 PlantScaredyShroomElf / SCARED 条目')
chk(fade is not None, '目录表有 PlantPuffShroomElf / FADE 条目')
if scared:
    chk(scared.group(1) == 'plants_anim/ScaredyShroomElf/Scared.png', 'Scared 页路径正确')
    chk(int(scared.group(2)) == 13, 'Scared 13 帧（pck Scared[31-43]）')
    chk(int(scared.group(3)) == 0, 'Scared event=0（孢子在播完才打，不在剪辑中途）')
    chk(abs(float(scared.group(4)) - 12.0) < 1e-6, 'Scared 12fps = 1.083s')
if fade:
    chk(fade.group(1) == 'plants_anim/PuffShroomElf/Fade.png', 'Fade 页路径正确')
    chk(int(fade.group(2)) == 15, 'Fade 15 帧（pck Fade[47-61]）')
    chk(int(fade.group(3)) == 0, 'Fade event=0')
    chk(abs(float(fade.group(4)) - 12.0) < 1e-6, 'Fade 12fps = 1.25s')

fire = re.search(r'\{"PlantScaredyShroomElf",\s*"([^"]+)",\s*PLANT_VISUAL_FIRE,', CAT_C)
chk(fire is not None and fire.group(1) == 'plants_anim/ScaredyShroomElf/Fire.png',
    '旧 FIRE 条目仍在（v309 退路依赖它，不能被替换掉）')
chk(re.search(r'PLANT_VISUAL_SCARED\s*=\s*11', ENUM) is not None,
    'SCARED 复用 v256 的 kind 11（不是新枚举，绘制/预取既有逻辑直接生效）')
chk(re.search(r'PLANT_VISUAL_FADE\s*=\s*17\s*\}', ENUM) is not None,
    '新增 PLANT_VISUAL_FADE = 17 且是枚举末项')
chk('PLANT_VISUAL_FADE' in ENUM and ENUM.count('PLANT_VISUAL_FADE = 17') == 1,
    'FADE 枚举只定义一次')

grows = re.findall(
    r'\{"([^"]+)",\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\}', GEOM_C)
chk(len(grows) == 2, '几何表恰好 2 行（没有把别的植物卷进来）')
G = {r[0]: tuple(int(x) for x in r[1:]) for r in grows}
chk('PlantScaredyShroomElf' in G and G.get('PlantScaredyShroomElf') == (100, 101, 8, 3, 84, 77),
    'Scared 几何 = 页 100x101 / idle 偏移 (8,3) / Idle 84x77')
chk('PlantPuffShroomElf' in G and G.get('PlantPuffShroomElf') == (48, 51, 2, 6, 44, 39),
    'Fade 几何 = 页 48x51 / idle 偏移 (2,6) / Idle 44x39')
for name, g in G.items():
    w, h, l, t, iw, ih = g
    chk(w - l - iw == l, '%s 横向留白对称 L==R=%d（facing_left 镜像轴不偏）' % (name, l))
    chk(h >= t + ih, '%s Idle 画布完整落在页内（底部不裁）' % name)
    chk(iw < w and ih < h, '%s 确实是放大画布（不是同尺寸重烘）' % name)

section('B. 落盘资源')

try:
    from PIL import Image
except ImportError:
    Image = None
    print('  ..   Pillow 不在当前解释器，跳过像素级检查（脚本本身仍完整）')

SPECS = [
    ('ScaredyShroomElf', 'Scared', 13, 100, 101, 84, 77),
    ('PuffShroomElf', 'Fade', 15, 48, 51, 44, 39),
]
if Image:
    for ch, clip, frames, cw, chh, iw, ih in SPECS:
        d = os.path.join(ROOT, 'native/assets/game/plants_anim', ch)
        pages = sorted(f for f in os.listdir(d)
                       if f.startswith(clip + '__part') and f.endswith('.png'))
        want_pages = (frames + 3) // 4
        chk(len(pages) == want_pages, '%s/%s 恰好 %d 页' % (ch, clip, want_pages))
        nf = 0
        for i, fn in enumerate(pages):
            im = Image.open(os.path.join(d, fn))
            expect_w = cw * min(4, frames - i * 4)
            chk(im.size == (expect_w, chh),
                '%s/%s %s = %dx%d' % (ch, clip, fn, expect_w, chh))
            nf += im.size[0] // cw
        chk(nf == frames, '%s/%s 页内帧数合计 = %d' % (ch, clip, frames))

        # 逐帧 alpha 包围盒：Fade 末帧允许全透明（化没了是正确结果）
        bad_edge = 0
        empty_last = False
        for i, fn in enumerate(pages):
            im = Image.open(os.path.join(d, fn)).convert('RGBA')
            fw = im.size[0] // min(4, frames - i * 4)
            for k in range(min(4, frames - i * 4)):
                a = im.crop((k * fw, 0, (k + 1) * fw, chh)).split()[3]
                bb = a.point(lambda v: 255 if v >= 8 else 0).getbbox()
                if bb is None:
                    if clip == 'Fade' and i * 4 + k == frames - 1:
                        empty_last = True
                    continue
                if bb[0] < 2 or bb[1] < 2 or bb[2] > fw - 2 or bb[3] > chh - 2:
                    bad_edge += 1
        chk(bad_edge == 0, '%s/%s 没有内容贴到页边（%d 帧越界）' % (ch, clip, bad_edge))
        if clip == 'Fade':
            chk(empty_last, 'Fade 末帧是空的（消散到消失，符合原作）')

        # Idle 页必须一字未动：尺寸仍是旧的
        idles = sorted(f for f in os.listdir(d) if f.startswith('Idle__part'))
        chk(len(idles) >= 4, '%s Idle 页仍在' % ch)
        i0 = Image.open(os.path.join(d, idles[0]))
        chk(i0.size[0] // 4 == iw and i0.size[1] == ih,
            '%s Idle 单帧仍是 %dx%d（几何表的 idle_w/h 与实物一致）' % (ch, iw, ih))

section('C. 绘制侧几何补偿')

i = PS_C.find('PLANT_ACTION_GEOMS')
chk(i > 0 and PS_C.count('PLANT_ACTION_GEOMS') >= 2,
    'plant_sprite.c 能看见几何表（include 生效，且 sizeof 用的是同一名字）')
chk('#include "plant_action_geom.h"' in PS, 'plant_sprite.c 引入了 plant_action_geom.h')
br = re.search(r'for \(unsigned i = 0; i < sizeof\(PLANT_ACTION_GEOMS\).*?\n\s*\}', PS_C, re.S)
chk(br is not None, '存在按几何表遍历的补偿分支')
if br:
    b = br.group(0)
    chk('strcmp(plant_name, ag->name)' in b, '按植物名匹配')
    chk('width != ag->w || tex_height != ag->h' in b, '按页几何二次确认（异步解码回退到 Idle 页时不误补偿）')
    chk('height / (float)ag->idle_h' in b, '缩放基准换成 idle_h（不是页高）')
    chk('0.5f * ag->w - (ag->idle_l + 0.5f * ag->idle_w)' in b, 'draw_cx 按 idle_l 归位')
    chk('ag->idle_t * scale' in b, 'draw_top 按 idle_t 归位')
    chk('PLANT_VISUAL_' not in b, '分支里没有 kind 判据（同画布的新剪辑不会漏补偿）')
    chk('draw_page_slice(' in PS_C[br.end():br.end() + 900], '补偿在真正绘制之前完成')

chk(re.search(r'#define CHOMPER_WIDE_W\s+221', WIDE) is not None
    and re.search(r'#define CHOMPER_WIDE_H\s+167', WIDE) is not None,
    'v226 三叶大嘴花常量未变（221x167）')
chk('PLANT_BLOCK_GEOMS' in PS_C and 'action == PLANT_VISUAL_BLOCK' in PS_C,
    'v305 保护伞补偿分支仍在且仍按 kind=16 判定')
GEOM_C = strip_comments(GEOM)
chk('CHOMPER_WIDE_PLANT' not in GEOM_C and 'PLANT_BLOCK_GEOMS' not in GEOM_C,
    '新几何表的代码体与旧两套常量互不引用（只在说明注释里提了一句）')

section('D. 预取')

j = PS_C.find('PLANT_VISUAL_FADE')
chk(j > 0, 'plant_sprite.c 里有 FADE 的预取或消费点')
blk = re.search(r'if \(!strcmp\(plant_name, "PlantPuffShroomElf"\)\)\s*\{.*?\n\s*\}', PS_C, re.S)
chk(blk is not None, 'Fade 有独立预取分支')
if blk:
    b = blk.group(0)
    chk('PLANT_VISUAL_FADE' in b and 'ep->frames' in b, '预取整条 Fade 剪辑')
    chk('PLANT_VISUAL_SCARED' not in b, '不重复排 Scared（v256 scaredy_kinds 已覆盖）')
chk('static const int scaredy_kinds[2] = { PLANT_VISUAL_SCARED,' in PS_C,
    'v256 的 SCARED / SCARED_RISE 全段预取仍在（精灵胆小菇现在有 SCARED 条目，自动命中）')
chk('magic_fire_prefetch' in PS_C and 'PlantPuffShroomElf' in PS_C,
    'v309 魔法系 FIRE 预取未被破坏')

section('E. 状态机')

u = BP_C.find('static int plant_update_elf(')
tail = BP_C[u:BP_C.find('\n}\n', u) + 3]
chk(u > 0, 'plant_update_elf 存在')
a = tail.find('PLANT_VISUAL_FADE')
bb = tail.find('PLANT_VISUAL_SCARED')
chk(0 < a < bb, 'Fade 阶段（A）在 Scared 阶段（B）之前，都早于懒初始化')
chk(tail.count('plant_visual_advance') >= 3,
    '三个一次性阶段（退路 / Fade / Scared）都自己推进动画，不依赖调用点尾部')
chk('if (p->visual_action.kind == PLANT_VISUAL_FADE) return 1;' in tail,
    'Fade 没播完就 return 1（不会中途销毁 / 复活）')
chk('if (p->visual_action.kind == PLANT_VISUAL_SCARED) return 1;' in tail,
    'Scared 没播完就 return 1（不会提前爆孢子）')

# 播完才打孢子：elf_release_spores 在 Scared 分支里、且在 advance 归零判据之后
m = re.search(r'if \(p->visual_action\.kind == PLANT_VISUAL_SCARED\)\s*\{(.*?)\n\s*\}', tail, re.S)
chk(m is not None, 'Scared 阶段块可解析')
if m:
    s = m.group(1)
    chk(s.find('plant_visual_advance') < s.find('elf_release_spores'),
        '先推进动画（播完 kind 归零）→ 再放 36 发孢子')
    chk('plant_destroy' in s, '放完孢子立即销毁')
    chk('return 1;' in s, '阶段 B 全路径 return 1，不给后面的通用逻辑碰它')
# 受惊触发处不能当帧就放孢子
trig = tail.find('scaredy_has_scare_target')
chk(trig > 0, '受惊判定仍在')
seg = tail[trig:tail.find('p->elf_life -= dt;', trig)]
slen_blk = re.search(r'if \(slen > 0\.0f\)\s*\{(.*?)\n\s*\}', seg, re.S)
chk(slen_blk is not None, '受惊分支的「页存在」路径可解析')
if slen_blk:
    b = slen_blk.group(1)
    chk('elf_release_spores' not in b,
        '受惊当帧只起播 Scared，不放孢子（原作 AnimeCompleted 口径）')
    chk('PLANT_VISUAL_SCARED' in b and 'return 1;' in b,
        '起播 Scared 后立刻 return 1，本帧不跑开火 / 寿命 / 状态')
chk('elf_life = -vlen' in tail and 'PLANT_VISUAL_FIRE' in tail,
    'v309 的「Fire 页顶替」退路仍保留（页缺失时才走）')
chk('if (!pb_is_elf(p->type)) return 0;' in tail, '精灵门控在最先')
chk('if (p->elf_life == 0.0f) p->elf_life = ELF_LIFE_SEC;' in tail,
    '懒初始化仍在（不新增 Plant 字段，存档 game_size 不变）')
chk('elf_clip_len' in tail and 'plant_anim_action_scale' in BP_C,
    '时长计算乘了 action_scale，与 plant_visual_advance 的归零判据同分母')

is_scaredy = re.search(r'static int plant_is_scaredy\(int type\)\s*\{(.*?)\n\}', BP_C, re.S)
chk(is_scaredy is not None and 'Elf' not in is_scaredy.group(1),
    '通用胆小菇状态机名单不含精灵（不会抢先接管 / 把精灵切成躲藏状态）')
chk(BP_C.find('if (plant_update_elf(ctx, p, r, c, dt)) return;') <
    BP_C.find('plant_update_scaredy(ctx, p, r, c, d, dt);'),
    'plant_update_elf 在通用状态机之前调用')

section('F. 孢子出场缩放')

chk('#define ELF_SPORE_GROW_SEC  0.25f' in BR, '出膛放大 0.25s（原作 Refresh）')
chk('#define ELF_SPORE_LIFE      2.0f' in BR, '弹丸寿命基准 2.0s')
chk('v.life        = 2.0f;' in BP_C, 'elf_release_spores 的 v.life 与渲染侧基准一致')
chk('b->life = v->life;' in strip_comments(read('native/src/battle/battle_plants.c')),
    'fire_volley_at 确实把 v.life 写进 Bullet（飞行时间靠它反推）')
k = BR.find('"PuffShroomElfPuff"')
chk(k > 0, '渲染侧按弹种名判定')
if k:
    seg = BR[k - 200:k + 420]
    chk('ELF_SPORE_LIFE - b->life' in seg, '用剩余寿命反推 age，不新增 Bullet 字段')
    chk('if (grow < 0.08f) grow = 0.08f;' in seg, '留了下限，避免零尺寸绘制')
    chk('if (grow > 1.0f) grow = 1.0f;' in seg, '0.25s 后回到满尺寸')
    chk('h *= grow;' in seg, '只收绘制高度，碰撞半径不动')
chk('DIAMOND_ART_SCALE' in BR and 'SUN_SPORE_ART_SCALE' in BR,
    'v312 / v296 的既有弹种缩放分支未被破坏')

section('G. 睡眠规则未改（用户明确不做免睡）')

PB = read('native/src/gameplay/plant_behavior.c')
chk('pb_is_elf' in PB and 'pb_is_elf_scaredy' in PB, '精灵判定函数仍在 plant_behavior.c')
# 睡眠名单里不应出现任何为精灵开的豁免
sleep_fn = re.search(r'int pb_sleeps_at_day\(int type\)\s*\{(.*?)\n\}', strip_comments(PB), re.S)
if sleep_fn:
    chk('Elf' not in sleep_fn.group(1), '睡眠名单里没有给精灵加豁免')
else:
    chk(True, '未找到单独的 pb_sleeps_at_day（睡眠走数据表，未改动）')
# 注意：plant_behavior.c 里本来就有别的版本线写过 "v314 平衡后 xx 伤害"，
# 那是货币/弹伤平衡，与本版无关，不能用版本号字符串当「未改动」判据。
chk('PLANT_VISUAL_FADE' not in PB and 'elf_clip' not in PB and 'ELF_SPORE' not in PB,
    'plant_behavior.c 没有本版新增的任何符号（睡眠 / 索敌规则原样）')

section('H. 烘焙脚本与元数据')

chk(os.path.isfile(os.path.join(ROOT, 'tools/bake_elf_action_clips.py')), '烘焙脚本存在')
chk('--write' in BAKE and 'MARGIN = 2' in BAKE, '烘焙脚本有 --write 开关与 2px 边距门禁')
chk('横向不对称' in BAKE, '门禁含 L==R 对称检查')
chk('回读不一致' in BAKE, '门禁含落盘回读逐帧一致')
chk('origin_mode' in BAKE and ('registered' in BAKE or 'mae' in BAKE.lower()),
    'Idle 画布原点支持配准回退（Puff 的现有 Idle 页不是本 pck 烘的）')
meta = os.path.join(ROOT, 'work/elf-clips-v314/elf_geom.json')
chk(os.path.isfile(meta), 'work 下留有几何元数据')
if os.path.isfile(meta):
    rec = json.load(io.open(meta, encoding='utf-8'))
    chk(len(rec) == 2, '元数据 2 条')
    puff = [r for r in rec if r['clip'] == 'Fade']
    chk(bool(puff) and puff[0]['origin_mode'] == 'registered',
        'PuffShroomElf 标记为「配准」而非逐像素复现（如实记录来源差异）')
    chk(bool(puff) and puff[0]['origin_mae'] > 0,
        '配准残差 >0 已记录（不冒充与 Idle 页逐像素一致）')
bkdir = os.path.join(ROOT, 'work/elf-clips-v314/backup')
chk(os.path.isdir(bkdir), '烘焙脚本建立了旧页备份目录')
# 本版 Scared / Fade 都是全新文件（原先压根没有这两页），所以备份目录应当为空；
# 非空才说明有旧页被覆盖，那才需要人工核对。
chk(len([f for f in os.listdir(bkdir) if f.endswith('.png')]) == 0,
    '备份目录里没有旧 Scared / Fade 页（本版确为新增，未覆盖任何既有资源）')

print()
print('v314 静态核对：%d 项通过，%d 项失败' % (OK, BAD))
sys.exit(1 if BAD else 0)
