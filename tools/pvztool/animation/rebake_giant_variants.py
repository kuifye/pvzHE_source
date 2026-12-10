"""Prepare giant PNGs only where source and existing game cells match."""
import argparse
import json
import re
from pathlib import Path
from PIL import Image
from pvztool.animation.bake_zombie_sprites import resize_strip

Image.MAX_IMAGE_PIXELS = None

GIANTS = ('ZombieBackupGargantuar', 'ZombieDiscoGargantuar',
          'ZombieGargantuarDiamond', 'ZombieGargantuarDigger',
          'ZombieGargantuarGD', 'ZombieGargantuarPaper',
          'ZombieGargantuarZamboni', 'ZombieGargantuarZamboniRedEyes')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--source', type=Path, required=True)
    ap.add_argument('--existing-assets', type=Path, required=True)
    ap.add_argument('--catalog', type=Path, required=True)
    ap.add_argument('--output', type=Path, required=True)
    ap.add_argument('--characters', help='Comma-separated exact character names; defaults to giant repair set')
    ap.add_argument('--clips', help='Comma-separated clip names; defaults to all indexed clips')
    args = ap.parse_args()
    if args.output.resolve() == args.existing_assets.resolve():
        raise ValueError('output must be separate from existing assets')
    text = args.catalog.read_text(encoding='utf-8')
    counts = {name: int(n) for name, n in re.findall(r'\{\s*"(zombies/[^"]+\.png)",\s*(\d+),', text)}
    geometry = {}
    for name, w, h in re.findall(r'\{\s*"([A-Za-z0-9_]+)",\s*([0-9.]+),\s*([0-9.]+),', text):
        geometry.setdefault(name, (float(w), float(h)))
    generated, skipped = [], {}
    characters = tuple(n for n in args.characters.split(',') if n) if args.characters else GIANTS
    for name in characters:
        manifest_path = args.source / name / 'manifest.json'
        if not manifest_path.exists():
            skipped[name] = 'source not extracted'
            continue
        manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
        actual = (float(manifest['cell_w']), float(manifest['cell_h']))
        # The restored Zamboni head extends 10 source pixels above the former
        # 363x285 canvas. Preserve horizontal scale and add top space instead
        # of squeezing the head into the old image.
        expanded_zamboni = (name in ('ZombieGargantuarZamboni', 'ZombieGargantuarZamboniRedEyes')
                            and geometry.get(name) == (363.0, 285.0) and actual == (363.0, 295.0))
        if geometry.get(name) != actual and not expanded_zamboni:
            skipped[name] = f'source geometry {actual}, existing geometry {geometry.get(name)}'
            continue
        total = 0
        for group in ('clips', 'noarm_strips'):
            for clip, data in manifest.get(group, {}).items():
                if args.clips and clip not in args.clips.split(','):
                    continue
                suffix = '__noarm' if group == 'noarm_strips' else ''
                relative = Path(name) / f'{name}_{clip}{suffix}.png'
                reference = args.existing_assets / relative
                key = 'zombies/' + relative.as_posix()
                if key not in counts or not reference.is_file():
                    continue
                frames = int(data['frames'])
                if counts[key] != frames:
                    raise ValueError(f'{key}: different frame counts')
                with Image.open(reference) as old, Image.open(args.source / data['strip']) as source:
                    if old.width % frames or source.width != int(actual[0])*frames:
                        raise ValueError(f'{key}: incompatible frame geometry')
                    output = args.output / relative
                    output.parent.mkdir(parents=True, exist_ok=True)
                    target_height = round(old.height * 295 / 285) if expanded_zamboni else old.height
                    resize_strip(source.convert('RGBA'), frames, old.width // frames, target_height).save(output)
                generated.append(relative.as_posix())
                total += 1
        if not total:
            skipped[name] = 'no clips in current game catalog'
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / 'manifest.json').write_text(json.dumps(generated, ensure_ascii=False, indent=2), encoding='utf-8')
    (args.output / 'skipped.json').write_text(json.dumps(skipped, ensure_ascii=False, indent=2), encoding='utf-8')
    print(f'Prepared {len(generated)} strips; {len(skipped)} variants need follow-up')
    for name, why in skipped.items():
        print(f'{name}: {why}')


if __name__ == '__main__':
    main()
