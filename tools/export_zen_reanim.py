#!/usr/bin/env python3
"""从原版 PvZ reanim 导出禅境花园素材（供 native zen 模块用）。

【已弃用 · v185】被 tools/export_zen_reanim_v2.py 取代：本脚本不处理 kx/ky 旋转、
按中心枢轴合成、浇水取整条 34 帧（普通壶+金壶混在一起）、幼苗待机少一帧且缺
无花版本。保留仅作对照，不要再跑它覆盖 native/assets/game/zen_v2。

数据源：pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/Resources/{reanim,images}
输出：native/assets/game/zen/
  tools/<tool>__partNNN.png   4 帧一页横条带（png_sprite_page 的加载约定）
  pot__partNNN.png            花盆
  sprout__partNNN.png         发芽动画（reanim 帧 0..9）
  sprout_idle__partNNN.png    发芽待机（reanim 帧 18..38，带花瓣）
  bg/{greenhouse,mushroom_garden,aquarium}.png
  icons/*.png                 工具图标 / 需求气泡（原版 images 直取）
  frames.json                 各条带帧数/fps（C 侧硬编码常量与此对照，脚本内断言）

reanim 的 <t> 帧记录字段：x/y 位移、sx/sy 缩放、a 透明度、f 图像索引(-1=隐藏)、i 图像覆盖名。
按「track 的可见帧序列」把引用的 cel 按帧合成到统一画布（简单叠放，不做旋转矩阵——
v1 工具动画够用；浇水壶的水流用 can+water 两条 track 合成）。
"""
import os, re, json, sys, shutil
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
XPLAT = os.path.join(ROOT, 'pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/Resources')
REANIM = os.path.join(XPLAT, 'reanim')
IMAGES = os.path.join(XPLAT, 'images')
OUT = os.path.join(ROOT, 'native/assets/game/zen')

def parse_reanim(path):
    raw = open(path, encoding='utf-8').read()
    fps = int(re.search(r'<fps>(\d+)</fps>', raw).group(1))
    tracks = []
    for m in re.finditer(r'<track>\s*<name>([^<]+)</name>(.*?)</track>', raw, re.S):
        name, body = m.group(1), m.group(2)
        frames = []
        for t in re.finditer(r'<t>(.*?)</t>', body, re.S):
            f = t.group(1)
            d = {}
            for tag in ('x','y','sx','sy','a','f','r'):
                mm = re.search(r'<%s>(-?[\d.]+)</%s>' % (tag, tag), f)
                if mm: d[tag] = float(mm.group(1))
            mm = re.search(r'<i>([^<]+)</i>', f)
            if mm: d['i'] = mm.group(1)
            frames.append(d)
        tracks.append((name, frames))
    return fps, tracks

REANIM_FILES = [f for f in os.listdir(REANIM) if f.lower().endswith('.png')]

def find_image(name):
    """IMAGE_REANIM_X_Y 或裸名 -> reanim 目录里的 PNG 文件名（去下划线/连字符精确匹配）。
    不做子串兜底——实测 'can'/'bag'/'water' 这类短 track 名会被子串抓到无关图。"""
    key = name.replace('IMAGE_REANIM_', '').replace('_', '').replace('-', '').lower()
    for fname in REANIM_FILES:
        fkey = fname[:-4].replace('_', '').replace('-', '').lower()
        if fkey == key:
            return fname
    return None

def render_frames(tool, wanted, canvas, frame_range):
    fps, tracks = parse_reanim(os.path.join(REANIM, tool + '.reanim'))
    tracks = [(n, fr) for n, fr in tracks if n in wanted]
    if not tracks:
        raise RuntimeError(f'{tool}: no matching tracks {wanted}')
    total = max(len(fr) for _, fr in tracks)
    lo, hi = frame_range if frame_range else (0, total)
    out = []
    for fi in range(lo, hi):
        sheet = Image.new('RGBA', canvas, (0, 0, 0, 0))
        for tname, frames in tracks:
            # 重放到第 fi 帧：track 名若对应同名 PNG 则为基础图（Pot_bottom 等）；
            # 否则初始为空，等 <i> 切换（can/water/bag 等抽象 track）。<f>-1 隐藏。
            current = find_image(tname)
            for d in frames[:fi + 1]:
                if 'i' in d:
                    current = find_image(d['i'])
                elif d.get('f', None) == -1:
                    current = None
            d = frames[fi]
            if d.get('f', None) == -1 or current is None:
                continue
            im = Image.open(os.path.join(REANIM, current)).convert('RGBA')
            sx, sy = d.get('sx', 1.0), d.get('sy', 1.0)
            if sx != 1.0 or sy != 1.0:
                im = im.resize((max(1, int(im.width * sx)), max(1, int(im.height * sy))))
            a = d.get('a', 1.0)
            if a < 1.0:
                alpha = im.getchannel('A').point(lambda v: int(v * a))
                im.putalpha(alpha)
            cx = canvas[0] // 2 + int(d.get('x', 0)) - im.width // 2
            cy = canvas[1] // 2 + int(d.get('y', 0)) - im.height // 2
            sheet.alpha_composite(im, (cx, cy))
        out.append(sheet)
    return fps, out

def write_parts(frames, path_no_ext):
    """4 帧一页横条带，命名 <name>__partNNN.png（png_sprite_page 约定）。"""
    n, parts = len(frames), 0
    for first in range(0, n, 4):
        chunk = frames[first:first + 4]
        w = sum(f.width for f in chunk)
        strip = Image.new('RGBA', (w, chunk[0].height), (0, 0, 0, 0))
        x = 0
        for f in chunk:
            strip.alpha_composite(f, (x, 0))
            x += f.width
        strip.save(f'{path_no_ext}__part{parts:03d}.png', compress_level=3)
        parts += 1
    return n, parts

# 与 scene_zen.c 的硬编码帧数对照，不一致直接失败
EXPECTED = {
    'wateringcan': 34, 'fertilizer': 31, 'bugspray': 26, 'phonograph': 37,
    'pot': 39, 'sprout': 10, 'sprout_idle': 20,
}

if __name__ == '__main__':
    if os.path.isdir(OUT):
        shutil.rmtree(OUT)
    os.makedirs(os.path.join(OUT, 'tools'), exist_ok=True)
    os.makedirs(os.path.join(OUT, 'bg'), exist_ok=True)
    os.makedirs(os.path.join(OUT, 'icons'), exist_ok=True)
    manifest = {'fps': 12, 'strips': {}}

    jobs = [
        ('ZenGarden_wateringcan', ['can', 'water'], (160, 120), None, 'tools/wateringcan', 'wateringcan'),
        ('ZenGarden_fertilizer',  ['bag', 'seed'],  (160, 120), None, 'tools/fertilizer', 'fertilizer'),
        ('ZenGarden_bugspray',    ['bottle', 'trigger', 'spray'], (160, 120), None, 'tools/bugspray', 'bugspray'),
        ('ZenGarden_phonograph',  ['base', 'record', 'needle', 'shaft1', 'shaft2'], (160, 120), None, 'tools/phonograph', 'phonograph'),
        ('Pot', ['Pot_bottom', 'Pot_stem', 'Pot_leaf1', 'Pot_leaf2', 'Pot_top'], (120, 120), None, 'pot', 'pot'),
        ('ZenGarden_sprout', ['rock', 'sprout', 'Layer 26', 'Layer 27', 'sprout_petal'], (120, 120), (0, 10), 'sprout', 'sprout'),
        ('ZenGarden_sprout', ['rock', 'sprout', 'Layer 26', 'Layer 27', 'sprout_petal'], (120, 120), (18, 38), 'sprout_idle', 'sprout_idle'),
    ]
    for tool, wanted, canvas, frange, out_rel, key in jobs:
        fps, frames = render_frames(tool, wanted, canvas, frange)
        n, parts = write_parts(frames, os.path.join(OUT, out_rel))
        if n != EXPECTED[key]:
            sys.exit(f'{key}: exported {n} frames but scene_zen.c expects {EXPECTED[key]}')
        manifest['strips'][key] = {'frames': n, 'parts': parts, 'fps': fps, 'canvas': canvas}
        print(f'{key}: {n} frames / {parts} parts (fps {fps})')

    # 背景：原版 jpg -> png
    for src, dst in [('Background_Greenhouse.jpg', 'bg/greenhouse.png'),
                     ('Background_MushroomGarden.jpg', 'bg/mushroom_garden.png'),
                     ('aquarium1.jpg', 'bg/aquarium.png')]:
        Image.open(os.path.join(IMAGES, src)).convert('RGBA').save(os.path.join(OUT, dst), compress_level=3)
        print(f'bg: {src} -> {dst}')

    # 图标与气泡：原版 PNG 直取
    for name in ['WateringCan.png', 'Fertilizer.png', 'bug_spray.png', 'Phonograph.png',
                 'chocolate.png', 'Zen_MoneySign.png', 'Zen_GardenGlove.png', 'Zen_WheelBarrow.png',
                 'plantspeechbubble.png', 'waterdrop.png', 'zen_need_icons.png']:
        shutil.copyfile(os.path.join(IMAGES, name), os.path.join(OUT, 'icons', name))
    print('icons: 11 copied')

    json.dump(manifest, open(os.path.join(OUT, 'frames.json'), 'w'), ensure_ascii=False, indent=1)
    print('done ->', OUT)
