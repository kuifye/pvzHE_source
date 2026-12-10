"""Bake the original selector hand into four-frame texture pages.

Run with PYTHONPATH=tools python -m pvztool.menu_hand_export REANIM_DIR OUT_DIR.
"""
import argparse
import os
from PIL import Image
import zen_reanim_lib as z


def main():
    p = argparse.ArgumentParser()
    p.add_argument('reanim_dir')
    p.add_argument('out_dir')
    args = p.parse_args()
    z.REANIM_DIR = args.reanim_dir
    r = z.load('Zombie_hand')
    hand = dict(r, tracks=[t for t in r['tracks'] if not t.name.lower().startswith('rock')])
    rocks = dict(r, tracks=[t for t in r['tracks'] if t.name.lower().startswith('rock')])
    frames, bounds = [], None
    for i in range(r['total']):
        body = z.render_frame(hand, i, (800, 640), (-70, 10))
        body.paste((0, 0, 0, 0), (0, 560, 800, 640))
        body.alpha_composite(z.render_frame(rocks, i, (800, 640), (-70, 10)))
        frames.append(body)
        b = body.getbbox()
        if b:
            bounds = b if bounds is None else (min(bounds[0], b[0]), min(bounds[1], b[1]),
                                                max(bounds[2], b[2]), max(bounds[3], b[3]))
    os.makedirs(args.out_dir, exist_ok=True)
    w, h = bounds[2] - bounds[0], bounds[3] - bounds[1]
    for first in range(0, len(frames), 4):
        chunk = frames[first:first + 4]
        sheet = Image.new('RGBA', (w * len(chunk), h))
        for i, frame in enumerate(chunk):
            sheet.alpha_composite(frame.crop(bounds), (i * w, 0))
        sheet.save(os.path.join(args.out_dir, 'selector_hand__part%03d.png' % (first // 4)))
    print('frames=%d fps=%d bounds=%s' % (len(frames), r['fps'], bounds))

if __name__ == '__main__':
    main()
