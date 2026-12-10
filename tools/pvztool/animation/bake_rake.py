"""Bake original rake Idle clips for a future ground-item runtime."""
import argparse
import json
import math
from pathlib import Path

from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.animation.rebake_plant_giants import scene_nodes


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--pck', default=a.DEFAULT_PCK)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=False)
    pck = a.Pck(args.pck)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    results = []
    for name in ('Rake', 'RakeSun'):
        root = '/Item/' + name + '/'
        entries = [e for e in pck.entries if e['path'].endswith(root + name + '.res')]
        scenes = [e for e in pck.entries if e['path'].endswith(root + name + '.scn')]
        if len(entries) != 1 or len(scenes) != 1:
            raise ValueError(f'{name}: expected one source animation and scene')
        props = a.parse_res(pck.read(entries[0]))
        nodes = scene_nodes(pck.read(scenes[0]))
        if len(nodes) != 1:
            raise ValueError(f'{name}: multi-node animation requires explicit composition')
        layer_dict = props['layerDictionary']
        layer_dict = layer_dict.get('__dict__', layer_dict)
        layers = {str(k).strip('"'): int(v) for k, v in layer_dict.items()}
        hidden = {layers[k.split('/', 2)[-1]] for k, v in nodes[0][1].items()
                  if k.startswith('Animation/LayerVisible/') and not v and k.split('/', 2)[-1] in layers}
        start, end = a.get_clips(props)['Idle']
        _, _, rects, pages = manifest.resolve(props['animeFile'])
        skip = a.detect_fill_media(atlas, rects, pages)
        boxes = [a.slice_bbox(props, f, rects, pages, skip, drop_layers=hidden)
                 for f in range(start, end + 1)]
        boxes = [b for b in boxes if b[0] < 1e17]
        if not boxes:
            raise ValueError(f'{name}: no visible slices')
        x = math.floor(min(b[0] for b in boxes)) - 1
        y = math.floor(min(b[1] for b in boxes)) - 1
        width = math.ceil(max(b[2] for b in boxes)) - x + 1
        height = math.ceil(max(b[3] for b in boxes)) - y + 1
        if width > 1024 or height > 1024:
            raise ValueError(f'{name}: source bounds too large')
        scale = min(1.0, 128.0 / max(width, height))
        target = (max(1, round(width * scale)), max(1, round(height * scale)))
        frames = []
        for frame in range(start, end + 1):
            image = a.raster_frame(props, atlas, frame, rects, pages, x, y, width, height, skip, drop_layers=hidden)
            if image.size != target:
                image = image.resize(target, Image.LANCZOS)
            frames.append(image)
        a.make_strip(frames).save(args.out / (name + '.png'))
        results.append({'name': name, 'frames': len(frames), 'fps': props.get('frameRate'),
                        'bounds': [x, y, width, height], 'cell': list(target),
                        'hidden_layers': sorted(hidden), 'source': entries[0]['path'],
                        'scene': scenes[0]['path']})
    (args.out / 'manifest.json').write_text(json.dumps(results, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps(results, ensure_ascii=False))


if __name__ == '__main__':
    main()
