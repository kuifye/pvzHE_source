#!/usr/bin/env python3
"""Export the original SpikeShroom discharge as four-frame PNG pages.

Example: PYTHONPATH=tools python3 tools/pvztool/animation/bake_spikeshroom_effect.py --out native/assets/game/effects/spikeshroom
Existing pages are not overwritten unless --force is supplied.
"""
import argparse
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as A
from pvztool.paths import default_pck


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pck', type=Path, default=default_pck())
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--force', action='store_true')
    args = parser.parse_args()
    paths = [args.out / ('spike_attack__part%03d.png' % i) for i in range(4)]
    if not args.force and any(p.exists() for p in paths):
        parser.error('output pages already exist; use --force to overwrite')
    pck = A.Pck(str(args.pck))
    atlas = A.Atlas(pck.read(pck.find(A.DEFAULT_ATLAS)))
    manifest = A.GlobalAtlasManifest(pck.read(pck.find(A.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    entry = next(e for e in pck.entries if e['path'].endswith('/SpikeShroomAttackEffect.res'))
    props = A.parse_res(pck.read(entry))
    assert A.get_clips(props)['Idle'] == (0, 14)
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = A.detect_fill_media(atlas, rects, pages)
    frames = [A.raster_frame(props, atlas, i, rects, pages, -400, -400, 2400, 800, skip) for i in range(15)]
    boxes = [frame.getbbox() for frame in frames if frame.getbbox()]
    bbox = (min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes))
    if bbox != (545, 446, 2303, 477):
        raise ValueError('source animation bounds changed: %r; update render anchor before rebaking' % (bbox,))
    args.out.mkdir(parents=True, exist_ok=True)
    for first in range(0, 15, 4):
        group = frames[first:first+4]
        out = Image.new('RGBA', (440*len(group), 8))
        for index, frame in enumerate(group):
            out.paste(frame.crop(bbox).resize((440, 8), Image.LANCZOS), (index*440, 0))
        out.save(paths[first//4], format='PNG')
        print(paths[first//4])
    pck.close()


if __name__ == '__main__':
    main()
