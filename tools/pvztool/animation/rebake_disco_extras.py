"""Prepare original Disco PointUp, PointDown and ArmRise PNG strips."""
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
    name = 'ZombieDisco'
    manifest = json.loads((args.source / name / 'manifest.json').read_text(encoding='utf-8'))
    text = args.catalog.read_text(encoding='utf-8')
    match = re.search(r'\{\s*"ZombieDisco",\s*([0-9.]+),\s*([0-9.]+),', text)
    if not match or (float(match[1]), float(match[2])) != (manifest['cell_w'], manifest['cell_h']):
        raise ValueError('Disco source canvas differs from current game canvas')
    entries = re.findall(r'\{\s*"(zombies/(?:ZombieDisco|ZombieBackup)/[^"]+\.png)",\s*(\d+),',
                         args.extra_catalog.read_text(encoding='utf-8'))
    if len(entries) != 4:
        raise ValueError('expected three Disco clips and one Backup clip')
    output_files = []
    for rel, count in entries:
        name = Path(rel).parent.name
        manifest = json.loads((args.source / name / 'manifest.json').read_text(encoding='utf-8'))
        match = re.search(r'\{\s*"' + re.escape(name) + r'",\s*([0-9.]+),\s*([0-9.]+),', text)
        if not match or (float(match[1]), float(match[2])) != (manifest['cell_w'], manifest['cell_h']):
            raise ValueError(f'{name}: source canvas differs from current game canvas')
        with Image.open(args.existing_assets / name / f'{name}_Walk.png') as walk:
            if walk.width % 21:
                raise ValueError(f'{name}: existing Walk frame geometry invalid')
            width, height = walk.width // 21, walk.height
        file = Path(rel).name
        clip = file.removeprefix(name + '_').removesuffix('.png')
        data = manifest['clips'][clip]
        frames = int(count)
        if data['frames'] != frames:
            raise ValueError(f'{clip}: unexpected frame count')
        with Image.open(args.source / data['strip']) as image:
            output = args.output / name / file
            output.parent.mkdir(parents=True, exist_ok=True)
            resize_strip(image.convert('RGBA'), frames, width, height).save(output)
        output_files.append(f'{name}/{file}')
    (args.output / 'manifest.json').write_text(json.dumps(output_files, indent=2), encoding='utf-8')
    print(f'Prepared {len(output_files)} Disco animation strips')


if __name__ == '__main__':
    main()
