"""Bake candidate giant plant heads using original follow-layer attachments.

This tool intentionally emits candidate strips only; it does not replace game
assets. Normal and post-throw appearances are generated separately.
"""
import argparse
import json
import math
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.animation.follow_layer import follow_pose_or_previous, child_transform
from pvztool.animation.bake_zombie_sprites import resize_strip
from media_replace import _bundled

Image.MAX_IMAGE_PIXELS = None
VARIANTS = {
    'ZombieGargantuarGloompult': ('PuffShroom', 'Gloompult'),
    'ZombieGargantuarPresentBox': ('PresentBox', 'PresentBox'),
    'ZombieGargantuarWallnutZ': ('PeashooterZ', 'WallnutZ'),
}

# v152：scn 里的「大头」子节点可以按需求换资源（同名不同皮肤）。
# 忧郁菇这只场景挂的是 `Gloompult`（忧郁菇**投手**：带雪帽 + 一颗弹药蘑菇），
# 但用户要的是 `GloomShroom`（纯紫蘑菇球，本体）。两者 clip 都是 Idle，
# 直接换资源即可，挂点/位姿沿用 scn。
HEAD_RES_OVERRIDE = {
    'ZombieGargantuarGloompult': 'GloomShroom',
}


def scene_nodes(blob):
    """Decode Godot PackedScene node property pairs, retaining source values."""
    b = _bundled(a.parse_res, blob)
    names, variants, packed = b['names'], b['variants'], b['nodes']
    pos, result = 0, []
    for _ in range(b['node_count']):
        parent, owner, typ, name, instance, count = packed[pos:pos + 6]
        pos += 6
        props = {}
        for _ in range(count):
            key, val = packed[pos:pos + 2]
            pos += 2
            props[names[key & 0x3fffffff]] = variants[val]
        groups = packed[pos]
        pos += groups + 1
        # PackedScene can store node flags in the high bits of the name.
        result.append((names[name & 0xffff], props))
    return result


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pck', default=a.DEFAULT_PCK)
    ap.add_argument('--existing-assets', type=Path, required=True)
    ap.add_argument('--output', type=Path, required=True)
    ap.add_argument('--clips', default='Walk,Smash')
    ap.add_argument('--cell', default=None,
                    help='落盘格子 WxH（不给则按 existing-assets 里同名条的尺寸）')
    ap.add_argument('--without-imp', action='store_true',
                    help='Bake appearance after the carried imp was thrown')
    args = ap.parse_args()
    if args.cell:
        w, h = args.cell.lower().split('x')
        args.cell = (int(w), int(h))
    if args.output.resolve() == args.existing_assets.resolve():
        raise ValueError('candidate output must differ from existing assets')
    pck = a.Pck(args.pck)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    entry = a.find_char_res(pck, 'ZombieGargantuar')
    body = a.parse_res(pck.read(entry))
    _, _, rects, pages = manifest.resolve(body['animeFile'])
    skip = a.detect_fill_media(atlas, rects, pages)
    drop, _armor = a.layer_masks(body, 'ZombieGargantuar')
    # Match the existing game's source cell, including the head (hidden only in
    # the composed variant) so that the current foot anchor remains valid.
    bounds = [a.slice_bbox(body, f, rects, pages, skip, drop_layers=drop)
              for f in range(int(body['frameMax']))]
    valid = [b for b in bounds if b[0] < 1e17]
    ox = math.floor(min(b[0] for b in valid)); oy = math.floor(min(b[1] for b in valid))
    cw = math.ceil(max(b[2] for b in valid)) - ox
    ch = math.ceil(max(b[3] for b in valid)) - oy
    if (cw, ch) != (377, 391):
        raise ValueError(f'Unexpected giant source geometry {(cw, ch)}')
    body_layers = {int(v) for v in body['layerDictionary']['__dict__'].values()}
    generated = []
    base_scene = next(e for e in pck.entries
                      if e['path'].endswith('/TowerDefenseZombieGargantuarBase.scn'))
    base_properties = scene_nodes(pck.read(base_scene))[0][1]
    imp_filter = set(base_properties['impFilter'].split('&'))
    for name, child_resources in VARIANTS.items():
        child_resources = list(child_resources)
        if name in HEAD_RES_OVERRIDE:
            print('[override] %s 大头 %s -> %s' %
                  (name, child_resources[1], HEAD_RES_OVERRIDE[name]), flush=True)
            child_resources[1] = HEAD_RES_OVERRIDE[name]
        scene = next(e for e in pck.entries if e['path'].endswith('/' + name + '.scn')
                     and '/Sprite/' in e['path'])
        nodes = scene_nodes(pck.read(scene))
        root = nodes[0][1]
        layers = {str(k).strip('"'): int(v) for k, v in body['layerDictionary']['__dict__'].items()}
        hidden = {layers[k.split('/', 2)[-1]] for k, v in root.items()
                  if k.startswith('Animation/LayerVisible/') and not v
                  and k.split('/', 2)[-1] in layers}
        if args.without_imp:
            hidden.update(layers[layer] for layer in imp_filter if layer in layers)
        children = []
        for (_, node), resource in zip(nodes[1:3], child_resources):
            ov = a.load_overlay(pck, atlas, manifest, resource, node.get('Animation/Clip'))
            if not ov:
                raise ValueError(f'Missing child data {resource}')
            ld = ov['props']['layerDictionary']['__dict__']
            child_layers = {str(k).strip('"'): int(v) for k, v in ld.items()}
            child_hidden = {child_layers[k.split('/', 2)[-1]] for k, v in node.items()
                            if k.startswith('Animation/LayerVisible/') and not v
                            and k.split('/', 2)[-1] in child_layers}
            children.append((int(node['insertLayerId']), int(node['followParentSpriteLayerId']),
                             node.get('scale', [1.0, 1.0]), node.get('offset', [0.0, 0.0]),
                             float(node.get('offsetRotate', 0.0)), ov, child_hidden))
        children.sort(key=lambda c: c[0])
        node_follow_visibility = {int(node['followParentSpriteLayerId']):
                                  bool(node.get('useFollowVisible', False))
                                  for _, node in nodes[1:3]}
        # v152：「小鬼头」子精灵跟的是身体里的 Zombie_imp_head 图层。小鬼被抛出去
        # 之后（Fire 第 131 帧 / Death 第 145 帧起）这条轨道的位姿就没了，
        # 而 UpdateChild 的默认语义是「沿用上一次变换」—— 结果那个小植物头
        # 会冻在半空，跟着尸体飘一路。所以对小鬼图层强制按可见性判定：
        # 父图层没位姿 = 小鬼不在背上 = 子精灵不画。
        name_by_layer = {v: k for k, v in layers.items()}
        follow_strict = {}
        for ins, follow, _sc, _of, _rt, _ov, _ch in children:
            fname = name_by_layer.get(follow, '')
            follow_strict[follow] = node_follow_visibility[follow] or \
                fname.startswith('Zombie_imp')
        for clip in args.clips.split(','):
            f0, f1 = a.get_clips(body)[clip]
            count = f1 - f0 + 1
            if args.cell:
                # v152：Fire（投掷）不在 ZSPR 的 12 个状态槽里，assets 里那条是
                # 很久以前按别的密度烘的（149x155），拿它当参照会把整只烘成小矮人。
                # 显式给 --cell 就按身体条的真实格子来。
                target_w, target_h = args.cell
            else:
                reference = args.existing_assets / name / f'{name}_{clip}.png'
                with Image.open(reference) as old:
                    if old.width % count:
                        raise ValueError(f'Frame mismatch: {reference}')
                    target_w, target_h = old.width // count, old.height
            frames = []
            # UpdateChild leaves a direct child at its last valid pose when the
            # track disappears and useFollowVisible is false (the scene default).
            # 但「小鬼头」例外，见 follow_strict。
            last_pose = {}
            for frame in range(f0, f1 + 1):
                canvas = Image.new('RGBA', (cw, ch))
                previous = -1
                for layer, follow, scale, offset, rotate, ov, child_hidden in children:
                    selection = {v for v in body_layers if previous < v <= layer} - hidden - drop
                    canvas.alpha_composite(a.raster_frame(body, atlas, frame, rects, pages,
                                           ox, oy, cw, ch, skip, only_layers=selection))
                    pose = follow_pose_or_previous(body, frame, follow, last_pose.get(follow),
                                                   follow_strict[follow])
                    if pose is not None:
                        last_pose[follow] = pose
                    # Gloompult.DieEntered explicitly hides only the imp head.
                    hide_imp_head = (follow == 21 and (args.without_imp or
                        (name == 'ZombieGargantuarGloompult' and clip in ('Death', 'WaterDeath'))))
                    if pose is not None and not hide_imp_head:
                        child_frame = ov['frame0'] + a.overlay_frame_at(ov, frame-f0, float(body.get('frameRate', 12)))
                        transform = child_transform(pose, scale, offset, rotate)
                        canvas.alpha_composite(a.raster_frame(ov['props'], atlas, child_frame,
                            ov['rects'], ov['pages'], ox, oy, cw, ch, ov['skip'],
                            drop_layers=child_hidden, stage_transform=transform))
                    previous = layer
                selection = {v for v in body_layers if v > previous} - hidden - drop
                canvas.alpha_composite(a.raster_frame(body, atlas, frame, rects, pages,
                                       ox, oy, cw, ch, skip, only_layers=selection))
                frames.append(canvas)
            suffix = '__noimp' if args.without_imp else ''
            output = args.output / name / f'{name}_{clip}{suffix}.png'
            output.parent.mkdir(parents=True, exist_ok=True)
            resize_strip(a.make_strip(frames), count, target_w, target_h).save(output)
            generated.append(output.relative_to(args.output).as_posix())
            print('Prepared', output, flush=True)
    (args.output / 'manifest.json').write_text(json.dumps(generated, indent=2), encoding='utf-8')

if __name__ == '__main__':
    main()
