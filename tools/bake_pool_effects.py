"""烘 pool 水效素材：僵尸水线（whitewater）+ 入水水花（Splash）。

数据源（pck 内，均为 Adobe Animate 导出）：
  .godot/exported/adobe_animate/Asset/Anime/Character/Zombie/WaterLine/ZombieWaterLine.res
      Idle 4 帧：mediaIds [0,1,2,1]（whitewater1/2/3 循环），单层，无 frameRate
      → 默认 30fps（AdobeAnimateData.frameRate 的默认值），4 帧 ≈0.133s 循环
  .godot/exported/adobe_animate/Asset/Anime/Effect/Splash/Splash.res
      Idle 40 帧，5 个图层（splash_1..4 + splash_ring/ring2），frameRate=54
      → 整段 40/54 ≈ 0.74s，播一次（原作 Prefab 挂 EffectSpriteOnce）

切片几何（mediaRects / MediaAtlasPages）必须取**全局图集 manifest**，不能用 .res
里的同名数组 —— 运行时 AdobeAnimateDefinitionCache 也是这么覆盖的，原因见
tools/README.md「三种动画格式」一节。

输出：native/assets/game/effects/pool/
  <key>__partNNN.png   4 帧一页（运行时按 png_sprite_page 的约定）
  spec.json            画布 / 原点 / 帧数 / fps / 舞台 bbox，C 侧常量与它一一对应

    python tools/bake_pool_effects.py            # 只报告（不写盘）
    python tools/bake_pool_effects.py --write    # 落盘
    python tools/bake_pool_effects.py --verify   # 只校验 C 侧常量与磁盘素材是否对得上
"""
import os
import sys
import json
import importlib.util

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'pvztool', 'animation'))

from pvztool.formats.pck_tool import Pck
from pvztool.formats import godot_res4
from pvztool.paths import default_pck

_spec = importlib.util.spec_from_file_location(
    'anime_extract', os.path.join(ROOT, 'tools', 'pvztool', 'animation', 'anime_extract.py'))
ae = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(ae)

OUT = os.path.join(ROOT, 'native', 'assets', 'game', 'effects', 'pool')
ATLAS_PATH = '.godot/imported/AdobeAnimateVisualTextureArray.png-8715e364d35f68768e479fefe3c2387b.s3tc.ctexarray'
MANIFEST_PATH = 'addons/AdobeAnimateEditor/GeneratedAtlas/AdobeAnimateGlobalAtlasManifest.tres'

# key -> (.res 路径, .dat 源键, 期望帧数, fps)
JOBS = {
    'waterline': ('.godot/exported/adobe_animate/Asset/Anime/Character/Zombie/WaterLine/ZombieWaterLine.res',
                  'res://Asset/Anime/Character/Zombie/WaterLine/ZombieWaterLine.dat', 4, 30.0),
    'splash': ('.godot/exported/adobe_animate/Asset/Anime/Effect/Splash/Splash.res',
               'res://Asset/Anime/Effect/Splash/Splash.dat', 40, 54.0),
}
MARGIN = 1
FRAMES_PER_PAGE = 4


def load_res(pck, path):
    pr = godot_res4.Parser(pck.read(pck.find(path)))
    pr.open()
    _, main = pr.read_main()
    return {k.strip('"'): v
            for k, v in (main.get('_bundled', {}).get('__dict__')
                         or main.get('__dict__') or main).items()}


def bake_one(pck, atlas, man, key, res_path, dat_key, want_frames, fps):
    props = load_res(pck, res_path)
    n = int(props['frameMax'])
    if n != want_frames:
        raise SystemExit('%s: 帧数 %d != 期望 %d（素材换了？先看清楚再改常量）'
                         % (key, n, want_frames))
    resolved = man.resolve(dat_key)
    if not resolved:
        raise SystemExit('%s: %s 不在全局图集清单里' % (key, dat_key))
    _, _, rects, pages = resolved

    # 并集包围盒（舞台坐标）—— 所有帧共用一个画布，帧间不会抖
    box = None
    for f in range(n):
        b = ae.slice_bbox(props, f, rects, pages)
        box = b if box is None else (min(box[0], b[0]), min(box[1], b[1]),
                                     max(box[2], b[2]), max(box[3], b[3]))
    x0 = int(min(box[0], 0.0)) - MARGIN        # 保证舞台原点 (0,0) 落在画布内
    y0 = int(min(box[1], 0.0)) - MARGIN
    x1 = int(max(box[2], 0.0)) + MARGIN + 1
    y1 = int(max(box[3], 0.0)) + MARGIN + 1
    cw, ch = x1 - x0, y1 - y0

    cells = []
    for f in range(n):
        img = ae.raster_frame(props, atlas, f, rects, pages, -x0, -y0, cw, ch)
        cells.append(img)

    sheets = []
    for first in range(0, n, FRAMES_PER_PAGE):
        chunk = cells[first:first + FRAMES_PER_PAGE]
        strip = Image.new('RGBA', (cw * len(chunk), ch), (0, 0, 0, 0))
        for i, c in enumerate(chunk):
            strip.alpha_composite(c, (i * cw, 0))
        sheets.append(('%s__part%03d.png' % (key, first // FRAMES_PER_PAGE), strip))

    info = {
        'frames': n,
        'parts': len(sheets),
        'fps': fps,
        'canvas': [cw, ch],
        'origin': [-x0, -y0],                 # 舞台原点在画布里的位置（美术像素）
        'stage_bbox': [round(v, 2) for v in box],
    }
    return info, sheets


HEADER = os.path.join(ROOT, 'native', 'src', 'battle', 'battle_internal.h')


def c_const(name):
    """从 battle_internal.h 抓一个 #define 的数值（只认纯数字，算式返回 None）。"""
    with open(HEADER, encoding='utf-8') as f:
        for line in f:
            if not line.lstrip().startswith('#define'):
                continue
            parts = line.split()
            if len(parts) >= 3 and parts[1] == name:
                raw = parts[2].rstrip('fFlLuU')      # C 的 107.0f / 40u 后缀
                try:
                    return float(raw)
                except ValueError:
                    return None
    return None


def verify(spec):
    """素材 ↔ C 常量一致性。改素材忘了改常量（或反过来）时立刻暴露：
    表现是水线/水花位置整段偏掉，但不会报错。"""
    bad = []
    wl, sp = spec['strips']['waterline'], spec['strips']['splash']
    pairs = [
        ('WATERLINE_FRAMES', wl['frames'], '水线帧数'),
        ('WATERLINE_W', wl['canvas'][0], '水线画布宽'),
        ('WATERLINE_H', wl['canvas'][1], '水线画布高'),
        ('WATER_SPLASH_FRAMES', sp['frames'], '水花帧数'),
        ('WATER_SPLASH_W', sp['canvas'][0], '水花画布宽'),
        ('WATER_SPLASH_H', sp['canvas'][1], '水花画布高'),
    ]
    for name, want, desc in pairs:
        got = c_const(name)
        if got is None:
            bad.append('%s 在 battle_internal.h 里找不到（或不是纯数字）' % name)
        elif abs(got - float(want)) > 0.01:
            bad.append('%s = %g，素材 %s = %g' % (name, got, desc, want))
    # 磁盘上的页数也要够：少一页 = 后半段动画静止
    for key, info in (('waterline', wl), ('splash', sp)):
        have = len([f for f in os.listdir(OUT) if f.startswith(key + '__part')])
        if have != info['parts']:
            bad.append('%s 磁盘页数 %d != 应有 %d' % (key, have, info['parts']))
    if bad:
        print('FAIL:')
        for b in bad:
            print('  -', b)
        return 1
    print('OK  %d 条常量一致；waterline %d 页 / splash %d 页'
          % (len(pairs), wl['parts'], sp['parts']))
    return 0


def main():
    write = '--write' in sys.argv
    only_verify = '--verify' in sys.argv
    pck = Pck(str(default_pck()))
    man = ae.GlobalAtlasManifest(pck.read(pck.find(MANIFEST_PATH)).decode('utf-8', 'replace'))
    atlas = ae.Atlas(pck.read(pck.find(ATLAS_PATH)))
    if not os.path.isdir(OUT) and write:
        os.makedirs(OUT)

    spec = {'_note': '由 tools/bake_pool_effects.py 生成；改素材请重跑脚本，不要手改。',
            'strips': {}}
    for key, (res_path, dat_key, n, fps) in JOBS.items():
        info, sheets = bake_one(pck, atlas, man, key, res_path, dat_key, n, fps)
        for name, img in sheets:
            if write:
                img.save(os.path.join(OUT, name), compress_level=3)
            print('  %-28s %s' % (name, img.size))
        spec['strips'][key] = info
        print('%-10s frames=%d parts=%d canvas=%dx%d origin=%s bbox=%s'
              % (key, info['frames'], info['parts'], info['canvas'][0],
                 info['canvas'][1], info['origin'], info['stage_bbox']))

    if write:
        with open(os.path.join(OUT, 'spec.json'), 'w', encoding='utf-8') as f:
            json.dump(spec, f, ensure_ascii=False, indent=1)
        print('written ->', OUT)
    if only_verify:
        sys.exit(verify(spec))
    if not write:
        print('(dry run; add --write to save)')


if __name__ == '__main__':
    main()
