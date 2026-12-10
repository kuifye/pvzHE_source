"""Verify candidate PNG sheets match the pages of an isolated data pack."""
import argparse
import json
import re
from pathlib import Path
from PIL import Image


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--candidate', type=Path, required=True)
    ap.add_argument('--pack', type=Path, required=True)
    ap.add_argument('--catalog', type=Path, required=True)
    ap.add_argument('--extra-catalog', type=Path)
    args = ap.parse_args()
    text = args.catalog.read_text(encoding='utf-8')
    if args.extra_catalog:
        text += args.extra_catalog.read_text(encoding='utf-8')
    counts = {path: int(count) for path, count in
              re.findall(r'\{\s*"(zombies/[^"]+\.png)",\s*(\d+),', text)}
    files = json.loads((args.candidate / 'manifest.json').read_text(encoding='utf-8'))
    pages = 0
    for name in files:
        rel = Path(name)
        base = re.sub(r'__(?:armor_[^/]+|shield(?:_front)?|noimp)(?=\.png$)', '', 'zombies/' + name)
        frames = counts[base]
        with Image.open(args.candidate / rel) as image:
            image = image.convert('RGBA')
            if image.width % frames:
                raise ValueError(f'{name}: invalid width')
            width = image.width // frames
            for first in range(0, frames, 4):
                page = args.pack / 'assets/game/zombies' / rel.parent / (rel.stem + f'__part{first//4:03d}.png')
                with Image.open(page) as actual:
                    expected = image.crop((first*width, 0, min(first+4, frames)*width, image.height))
                    if actual.convert('RGBA').tobytes() != expected.tobytes():
                        raise ValueError(f'page differs: {page}')
                pages += 1
    print(f'Verified {len(files)} candidate sheets and {pages} PNG pages')


if __name__ == '__main__':
    main()
