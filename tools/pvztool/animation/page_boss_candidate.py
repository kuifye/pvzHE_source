"""Page an isolated boss extraction without changing source or sprite indexes."""
import argparse
import json
from pathlib import Path
from PIL import Image


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--source', type=Path, required=True)
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args()
    manifest = json.loads((args.source / 'manifest.json').read_text(encoding='utf8'))
    name = manifest['name']
    args.out.mkdir(parents=True, exist_ok=True)
    for clip, meta in manifest['clips'].items():
        count = int(meta['frames'])
        path = args.source / (name + '_' + clip + '.png')
        if not path.exists():
            raise FileNotFoundError(path)
        with Image.open(path) as image:
            w, h = image.size
            if w % count or w // count * 4 > 2048 or h > 2048:
                raise ValueError('clip exceeds four-frame texture limit: ' + clip)
            cell = w // count
            for start in range(0, count, 4):
                page = image.crop((start * cell, 0, min(start + 4, count) * cell, h))
                page.save(args.out / ('%s__part%03d.png' % (clip, start // 4)), compress_level=3)
        print(clip, count, flush=True)


if __name__ == '__main__':
    main()
