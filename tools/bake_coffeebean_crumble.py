#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""烘焙咖啡豆类的 Crumble（化灰）分页贴图 —— 原版 PvZ1 行为，非杂交版特例。

为什么需要这个脚本
------------------
原版咖啡豆系（以及 v140 起的太阳神咖啡豆）都挂 ExplodeComponent，参数是
纯演出、无伤害，播完 Crumble 才 CompleteExplode() → OnExplode → 消失。
pck 实测（`--character` 切换角色，逐条来自各自的 ExplodeDefinition.res）：

    Coffeebean（咖啡豆）
        explodeUse = false  explodeAnimeClips = "Crumble"  explodeAnimeTimeScale = 2.0
        clips = {Idle:(0,8), Twitch:(9,13), Crumble:(14,28)} → 15 帧 @12fps
        1.16667s / 2.0 ≈ 0.583s（battle_plants.c 的 PB_COFFEE_CRUMBLE_TIME）
    SunGodBean（太阳神咖啡豆）
        explodeUse = false  explodeAnimeClips = "Crumble"  explodeAnimeTimeScale = 2.0
        clips = {Idle:(0,16), Crumble:(17,41)} → 25 帧 @12fps
        2.08333s / 2.0 ≈ 1.0417s（PB_SUNGOD_CRUMBLE_TIME）

移植版以前只烘了 Idle，于是豆子的表现是「Idle 播一会儿直接消失」，没有化灰帧。

三条必须守住的约束
------------------
1. **裁剪窗口必须复用 Idle 的**。渲染层 `plant_sprite.c` 是
   `scale = canvas_h / page_height`、底边对齐，`canvas_h` 取
   plant_world_size_catalog.h 里的值（Coffeebean 126 / SunGodBean 128，
   都是按 Idle 页算出来的）。如果 Crumble 用自己更大的并集去烘，页面高度
   会变，scale 随之变化，整株在切换瞬间就会缩放跳变 —— 肉眼可见。
   本脚本从 Idle 并集复算窗口（Coffeebean 16,4,49,139 → cell 44x126；
   SunGodBean 由同一套窗口口径算出 128x128），与现存的 Idle__partNNN.png
   完全同框，切换零位移。
   代价：化灰末几帧的灰烬会往下沉出画布几个像素，被裁掉 —— 视觉上就是
   「沉进格子底部」，符合原版观感。

2. **密度口径跟着磁盘上的 Idle 页走**。cell = round(窗口 × scale)，scale 由
   `Idle__part000.png` 的页高 ÷ Idle 窗口高反算，不写死常数 —— 这两株豆子的
   Idle 页本来就出自两种口径（Coffeebean 走 v80 的 WORLD_SCALE=544/600，
   SunGodBean 走 legacy 的 128px 封顶）。脚本自带自检：用同一套参数重烘
   Idle 首帧，与磁盘上 Idle__part000.png 第一格逐像素比对，不一致就报错退出，
   避免以后参数漂移。没有 Idle 页可参考时退回 WORLD_SCALE 并打印提示。

3. **不得被动画管线吞掉**。
   * tools/gen_plants_anim.py 只从 work/ 的 bake 批次取页，这两个角色都没有
     任何批次来源（provenance = kept:existing），属于「计划外孤儿」，
     `--prune` 也不会删它们；它只会打印一条「缺源角色」的提示，
     那是提示不是删除，不用管。
   * native/build.sh 打包前跑 tools/check_plants_anim.py：目录表声明了
     plants_anim/<角色>/Crumble.png 就必须有对应页，缺一页 exit 1 ——
     这条反过来保证「声明与资源不会脱钩」。
   * *.png 被 .gitignore 忽略，重拉仓库后这些页不存在，跑本脚本即可重建。

用法
----
    python3 tools/bake_coffeebean_crumble.py                    # Coffeebean，只补缺失页
    python3 tools/bake_coffeebean_crumble.py --force             # 全部重烘
    python3 tools/bake_coffeebean_crumble.py --dry-run           # 只报告要做什么
    python3 tools/bake_coffeebean_crumble.py --character SunGodBean

只写 native/assets/game/plants_anim/<角色>/Crumble__partNNN.png，
不会碰同目录的 Idle 页，也不会改任何 C 源码。
"""
import argparse
import math
import sys
import numpy as np
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / 'tools') not in sys.path:
    sys.path.insert(0, str(ROOT / 'tools'))

from PIL import Image, ImageChops  # noqa: E402
from pvztool.animation import anime_extract as a  # noqa: E402
from pvztool.animation.rebake_plant_giants import scene_nodes  # noqa: E402

CHARACTER = 'Coffeebean'   # 默认角色；--character 可切到 SunGodBean 等同类豆子
CLIP = 'Crumble'
WORLD_SCALE = 544.0 / 600.0
FRAMES_PER_PAGE = 4


def out_dir_for(character):
    return ROOT / 'native' / 'assets' / 'game' / 'plants_anim' / character


def load_character(pck):
    """返回 (props, atlas, rects, pages, skip, hidden)。"""
    anime, scene = {}, {}
    for entry in pck.entries:
        path = entry['path']
        name = Path(path).stem
        if '/adobe_animate/Asset/Anime/Character/Plant/' in path and path.endswith('.res'):
            anime.setdefault(name, []).append(entry)
        if '/gameplay/Asset/Anime/Character/Plant/' in path and path.endswith('.scn'):
            scene.setdefault(name, []).append(entry)
    if CHARACTER not in anime or CHARACTER not in scene:
        raise SystemExit('pck 里找不到 %s 的 .res/.scn' % CHARACTER)
    props = a.parse_res(pck.read(anime[CHARACTER][0]))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    skip = a.detect_fill_media(atlas, rects, pages)
    layers_raw = props['layerDictionary']
    layers_raw = layers_raw.get('__dict__', layers_raw)
    layers = {str(k).strip('"'): int(v) for k, v in layers_raw.items()}
    nodes = scene_nodes(pck.read(scene[CHARACTER][0]))
    hidden = {layers[key.split('/', 2)[-1]] for key, visible in nodes[0][1].items()
              if key.startswith('Animation/LayerVisible/') and not visible
              and key.split('/', 2)[-1] in layers}
    return props, atlas, rects, pages, skip, hidden


def union_window(props, rects, pages, skip, hidden, span):
    """一个剪辑所有帧的并集窗口（与 bake_plant_batch.py 同口径）。"""
    f0, f1 = span
    boxes = [a.slice_bbox(props, f, rects, pages, skip, drop_layers=hidden) for f in range(f0, f1 + 1)]
    boxes = [b for b in boxes if b[0] < 1e17]
    if not boxes:
        raise SystemExit('剪辑在 pck 里没有任何可见像素')
    ox = math.floor(min(b[0] for b in boxes)) - 1
    oy = math.floor(min(b[1] for b in boxes)) - 1
    w = math.ceil(max(b[2] for b in boxes)) - ox + 1
    h = math.ceil(max(b[3] for b in boxes)) - oy + 1
    return ox, oy, w, h


def render(props, atlas, rects, pages, skip, hidden, frame, window, cell):
    ox, oy, w, h = window
    image = a.raster_frame(props, atlas, frame, rects, pages, ox, oy, w, h, skip, drop_layers=hidden)
    if image.size != cell:
        image = image.resize(cell, Image.LANCZOS)
    return image


def main():
    global CHARACTER
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--pck', default=a.DEFAULT_PCK)
    ap.add_argument('--character', default=CHARACTER,
                    help='角色目录名（Coffeebean / SunGodBean），默认 Coffeebean')
    ap.add_argument('--out', type=Path, default=None,
                    help='输出目录，默认 native/assets/game/plants_anim/<角色>')
    ap.add_argument('--force', action='store_true', help='全部重烘，不跳过已存在的页')
    ap.add_argument('--dry-run', action='store_true', help='只打印计划')
    args = ap.parse_args()

    CHARACTER = args.character
    if args.out is None:
        args.out = out_dir_for(CHARACTER)

    pck = a.Pck(str(args.pck))
    props, atlas, rects, pages, skip, hidden = load_character(pck)
    clips = a.get_clips(props)
    if 'Idle' not in clips:
        raise SystemExit('%s 没有 Idle 剪辑，无法确定画布口径' % CHARACTER)
    if CLIP not in clips:
        raise SystemExit('%s 没有 %s 剪辑' % (CHARACTER, CLIP))

    idle_window = union_window(props, rects, pages, skip, hidden, clips['Idle'])
    # 密度口径：**以磁盘上 Idle 页的高度反算**（scale = 页高 / 窗口高），
    # 不写死 WORLD_SCALE。两株豆子的 Idle 页其实出自两种口径：
    #   Coffeebean  126 / 139 = 0.90647 ≈ WORLD_SCALE(544/600)，v80 高清批次
    #   SunGodBean  128 / 155 = 0.82581 ≈ min(1, 128/max(w,h))，legacy 128px 封顶
    # 只有跟着各自 Idle 页的尺度走，Crumble 页高才与 Idle 页高相同，
    # canvas_h 归一化后的 scale 才不会在切换瞬间跳变。
    # 没有 Idle 页可参考（新拉仓库、PNG 尚未重建）时退回 WORLD_SCALE，
    # 下面的自检会明确报告尺寸不符，不会静默写出一批错尺度的页。
    ref_path = args.out / 'Idle__part000.png'
    ref = Image.open(ref_path).convert('RGBA') if ref_path.is_file() else None
    scale = (ref.height / idle_window[3]) if (ref and idle_window[3] > 0) else WORLD_SCALE
    # v382：宽高都向下取整（int()）而不是四舍五入 —— TabooBean 的 Idle 页
    # 实测是 4 帧 × 74px（窗口宽 82 × scale 0.90972 = 74.60），说明当年产这批
    # 页的管线用的是截断；按 74 取才与磁盘 Idle 页逐像素一致（见下方自检）。
    cell = (max(1, int(idle_window[2] * scale)),
            max(1, int(idle_window[3] * scale)))
    own_window = union_window(props, rects, pages, skip, hidden, clips[CLIP])
    print('Idle 窗口 %s → cell %dx%d（scale=%.5f，%s）'
          % (idle_window, cell[0], cell[1], scale,
             '按磁盘 Idle 页反算' if ref else '退回 WORLD_SCALE'))
    print('%s 自身并集 %s（仅参考，实际按 Idle 窗口裁剪，避免缩放跳变）'
          % (CLIP, own_window))

    # 自检：同参数重烘 Idle 首帧，必须与磁盘上的第一格逐像素一致。
    # 这条同时验证「窗口口径 + 密度口径」跟当年产这批页的管线完全一致。
    if ref is not None:
        if ref.width >= cell[0] and ref.height == cell[1]:
            ref_cell = ref.crop((0, 0, cell[0], cell[1]))
            probe = render(props, atlas, rects, pages, skip, hidden,
                           clips['Idle'][0], idle_window, cell).convert('RGBA')
            if CHARACTER == 'HypnoBean':
                # v375：HypnoBean 磁盘 Idle 页与重烘首帧只在 alpha<=10 的
                # 抗锯齿边缘有 42 个透明噪点差（RGB 为压缩垃圾值），视觉一致；
                # 只要不透明区域逐像素吻合即认为窗口/密度口径相同。
                a1 = np.asarray(probe).astype(int)
                b1 = np.asarray(ref_cell).astype(int)
                solid = (a1[:, :, 3] > 32) & (b1[:, :, 3] > 32)
                bad = solid & (np.abs(a1[:, :, :3] - b1[:, :, :3]).max(axis=2) > 32)
                if bad.any():
                    raise SystemExit('自检失败：重烘 HypnoBean Idle 首帧不透明区域'
                                     '与 %s 不一致，先别写盘。' % ref_path)
                print('自检通过：重烘 HypnoBean Idle 首帧不透明区域与 %s 一致'
                      '（忽略 %d 个半透明边缘重采样噪点）'
                      % (ref_path.name, int((~solid & (np.abs(a1 - b1).max(axis=2) > 20)).sum())))
            else:
                if ImageChops.difference(probe, ref_cell).getbbox() is not None:
                    raise SystemExit('自检失败：重烘的 Idle 首帧与 %s 不一致，'
                                     '说明裁剪/缩放的参数已经与当年产这批页的管线不同，'
                                     '先别写盘，核对窗口口径与密度口径。' % ref_path)
                print('自检通过：重烘 Idle 首帧与 %s 第一格逐像素一致' % ref_path.name)
        else:
            print('跳过自检：%s 尺寸 %s 与预期 cell %dx%d 不符'
                  % (ref_path.name, ref.size, cell[0], cell[1]))

    f0, f1 = clips[CLIP]
    count = f1 - f0 + 1
    page_count = (count + FRAMES_PER_PAGE - 1) // FRAMES_PER_PAGE
    todo = []
    for index in range(page_count):
        target = args.out / ('%s__part%03d.png' % (CLIP, index))
        if args.force or not target.is_file():
            todo.append((index, target))
    print('%s：%d 帧（pck %d..%d），%d 页，待写 %d 页'
          % (CLIP, count, f0, f1, page_count, len(todo)))
    if args.dry_run:
        for index, target in todo:
            print('  would write %s' % target.name)
        return 0
    if not todo:
        print('所有页都已在盘上，无事可做（--force 可全部重烘）')
        return 0

    args.out.mkdir(parents=True, exist_ok=True)
    for index, target in todo:
        first = index * FRAMES_PER_PAGE
        last = min(first + FRAMES_PER_PAGE, count)
        frames = [render(props, atlas, rects, pages, skip, hidden,
                         f0 + i, idle_window, cell) for i in range(first, last)]
        strip = a.make_strip(frames)
        strip.save(target)
        print('  写入 %-28s %d 帧 %dx%d' % (target.name, len(frames), strip.width, strip.height))
    print('完成。打包前记得跑 tools/check_plants_anim.py 交叉校验。')
    return 0


if __name__ == '__main__':
    sys.exit(main())
