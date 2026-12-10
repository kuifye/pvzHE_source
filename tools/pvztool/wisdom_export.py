"""Export the original Tree of Wisdom animation and localized dialogue.

Run with explicit paths: python -m pvztool.wisdom_export REANIM_DIR STRINGS OUT.
The output directory must be dedicated to these generated resources.
"""
import argparse
import json
import os
import re
import tempfile
from PIL import Image
import zen_reanim_lib as z


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('reanim_dir')
    ap.add_argument('strings')
    ap.add_argument('out')
    ap.add_argument('--header', help='optional destination for the generated C dialogue table')
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    z.REANIM_DIR = args.reanim_dir
    files = os.listdir(args.reanim_dir)
    idx = {z.norm(os.path.splitext(f)[0]): f for f in files
           if f.lower().endswith(('.png', '.jpg')) and not os.path.splitext(f)[0].endswith('_')}
    with tempfile.TemporaryDirectory() as temp:
        cache = {}
        def image_file(name):
            key = z.norm(name.replace('IMAGE_REANIM_', ''))
            if key in cache:
                return cache[key]
            f = idx[key]
            path = os.path.join(args.reanim_dir, f)
            base, ext = os.path.splitext(f)
            alpha = os.path.join(args.reanim_dir, base + '_.png')
            if ext.lower() == '.jpg' and os.path.isfile(alpha):
                img = Image.open(path).convert('RGBA')
                mask = Image.open(alpha).convert('L')
                img.putalpha(mask)
                path = os.path.join(temp, key + '.png')
                img.save(path)
            cache[key] = path
            return path
        z.image_file = image_file
        r = z.load('treeofWisdom')
        def group(t):
            n = t.name.lower()
            return 0 if n.startswith('bg') else 2 if n.startswith('tree') else 3 if n.startswith('grass') else 4
        r['tracks'].sort(key=group)
        for stage in range(1, 52):
            start, count, _ = z.layer_range(r, 'anim_grow%d' % stage)
            for part in range((count + 1) // 2):
                images = [z.render_frame(r, start + i, (800, 600), (0, 0))
                          for i in range(part * 2, min(part * 2 + 2, count))]
                strip = Image.new('RGBA', (800 * len(images), 600))
                for i, image in enumerate(images): strip.alpha_composite(image, (800 * i, 0))
                strip.save(os.path.join(args.out, 'wisdom_grow%02d__part%03d.png' % (stage, part)), compress_level=3)
            print(stage, count, flush=True)
    raw = open(args.strings, 'rb').read()
    strings = raw.decode('gb18030')
    lines = dict((int(k), re.sub(r'[\r\n]+', '', v).strip()) for k, v in
                 re.findall(r'\[TREE_OF_WISDOM_(\d+)\]\s*([^\[]+)', strings))
    with open(os.path.join(args.out, 'wisdom_dialogue.json'), 'w', encoding='utf-8') as f:
        json.dump(lines, f, ensure_ascii=False, indent=2)
    if args.header:
        with open(args.header, 'w', encoding='utf-8', newline='\n') as f:
            f.write('/* 原版杂交版中文 LawnStrings 智慧树台词。 */\n')
            f.write('static const struct { int id; const char *text; } wisdom_dialogue[] = {\n')
            for key, value in sorted(lines.items()):
                f.write('    {%d, %s},\n' % (key, json.dumps(value, ensure_ascii=False)))
            f.write('};\n')

if __name__ == '__main__':
    main()
