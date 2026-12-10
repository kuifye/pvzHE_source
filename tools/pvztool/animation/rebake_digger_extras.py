"""Prepare miner Dig, Drill, Land and Dizzy strips for three variants."""
import argparse
import json
import re
from pathlib import Path
from PIL import Image
from pvztool.animation.bake_zombie_sprites import resize_strip

Image.MAX_IMAGE_PIXELS = None


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--source', type=Path, required=True)
    ap.add_argument('--existing-assets', type=Path, required=True)
    ap.add_argument('--catalog', type=Path, required=True)
    ap.add_argument('--extra-catalog', type=Path, required=True)
    ap.add_argument('--output', type=Path, required=True)
    args = ap.parse_args()
    if args.output.resolve() == args.existing_assets.resolve():
        raise ValueError('output must be separate from existing assets')
    catalog = args.catalog.read_text(encoding='utf-8')
    entries = re.findall(r'\{\s*"(zombies/ZombieDigger[^"]+\.png)",\s*(\d+),',
                         args.extra_catalog.read_text(encoding='utf-8'))
    if len(entries) != 12:
        raise ValueError('expected four clips for each of three digger variants')
    results = []
    for rel, count in entries:
        name = Path(rel).parent.name
        file = Path(rel).name
        clip = file.removeprefix(name + '_').removesuffix('.png')
        manifest = json.loads((args.source / name / 'manifest.json').read_text(encoding='utf-8'))
        match = re.search(r'\{\s*"' + re.escape(name) + r'",\s*([0-9.]+),\s*([0-9.]+),', catalog)
        if not match or (float(match[1]), float(match[2])) != (manifest['cell_w'], manifest['cell_h']):
            raise ValueError(f'{name}: source canvas differs from game canvas')
        frames = int(count)
        data = manifest['clips'][clip]
        if data['frames'] != frames:
            raise ValueError(f'{name}/{clip}: incorrect source frame count')
        walk = args.existing_assets / name / f'{name}_Walk.png'
        with Image.open(walk) as image:
            if image.width % 37:
                raise ValueError(f'{name}: existing Walk frame width invalid')
            width, height = image.width // 37, image.height
        with Image.open(args.source / data['strip']) as source:
            output = args.output / name / file
            output.parent.mkdir(parents=True, exist_ok=True)
            resize_strip(source.convert('RGBA'), frames, width, height).save(output)
        results.append(f'{name}/{file}')
    (args.output / 'manifest.json').write_text(json.dumps(results, indent=2), encoding='utf-8')
    print(f'Prepared {len(results)} digger animation strips')


if __name__ == '__main__':
    main()
