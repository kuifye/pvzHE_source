"""Prepare plant-zombie PNG strips while preserving existing game geometry."""
import argparse
import json
import re
from pathlib import Path
from PIL import Image
from pvztool.animation.bake_zombie_sprites import resize_strip

Image.MAX_IMAGE_PIXELS = None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--existing-assets', type=Path, required=True)
    parser.add_argument('--recipes', type=Path, required=True)
    parser.add_argument('--catalog', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    if args.output.resolve() == args.existing_assets.resolve():
        raise ValueError('output must be separate from existing assets')
    recipes = json.loads(args.recipes.read_text(encoding='utf-8'))
    catalog = args.catalog.read_text(encoding='utf-8')
    counts = {name: int(n) for name, n in re.findall(
        r'\{\s*"(zombies/[^"]+\.png)",\s*(\d+),', catalog)}
    geometry = {}
    for name, w, h in re.findall(r'\{\s*"([A-Za-z0-9_]+)",\s*([0-9.]+),\s*([0-9.]+),', catalog):
        geometry.setdefault(name, (float(w), float(h)))
    generated, skipped = [], {}
    for name, recipe in sorted(recipes.items()):
        if recipe.get('kind') != 'plant':
            continue
        path = args.source / name / 'manifest.json'
        if not path.is_file():
            skipped[name] = 'missing composed source'
            continue
        manifest = json.loads(path.read_text(encoding='utf-8'))
        expected = geometry.get(name)
        actual = (float(manifest['cell_w']), float(manifest['cell_h']))
        if expected != actual:
            skipped[name] = f'source geometry {actual}, existing game geometry {expected}'
            continue
        matches = 0
        for clip, data in manifest['clips'].items():
            relative = Path(name) / f'{name}_{clip}.png'
            reference = args.existing_assets / relative
            key = 'zombies/' + relative.as_posix()
            if key not in counts or not reference.is_file():
                continue
            frames = int(data['frames'])
            if counts[key] != frames:
                raise ValueError(f'{key}: source frames {frames}, game frames {counts[key]}')
            with Image.open(reference) as old, Image.open(args.source / data['strip']) as raw:
                if old.width % frames or raw.width != int(actual[0]) * frames:
                    raise ValueError(f'{key}: frame geometry mismatch')
                image = resize_strip(raw.convert('RGBA'), frames, old.width // frames, old.height)
                output = args.output / relative
                output.parent.mkdir(parents=True, exist_ok=True)
                image.save(output)
            generated.append(relative.as_posix())
            matches += 1
        if not matches:
            skipped[name] = 'no clips in current game catalog'
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / 'manifest.json').write_text(json.dumps(generated, ensure_ascii=False, indent=2), encoding='utf-8')
    (args.output / 'skipped.json').write_text(json.dumps(skipped, ensure_ascii=False, indent=2), encoding='utf-8')
    print(f'Prepared {len(generated)} strips; {len(skipped)} variants need follow-up')
    for name, reason in skipped.items():
        print(f'{name}: {reason}')


if __name__ == '__main__':
    main()
