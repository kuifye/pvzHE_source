"""Compare source giant walk frames with and without the template head mask."""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw
from pvztool.animation import anime_extract as a


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--pck', required=True)
    parser.add_argument('--out', required=True)
    args = parser.parse_args()
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    p = a.Pck(args.pck)
    atlas = a.Atlas(p.read(p.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(p.read(p.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    characters = sorted({n for n, typ, _ in a.list_chars(p)
                         if typ == 'zombie' and 'Gargantuar' in n})
    overview = Image.new('RGB', (480, 220 * len(characters)), 'white')
    labels = ImageDraw.Draw(overview)
    for row, name in enumerate(characters):
        entry = a.find_char_res(p, name)
        props = a.parse_res(p.read(entry))
        _, _, rects, pages = manifest.resolve(props['animeFile'])
        skip = a.detect_fill_media(atlas, rects, pages)
        clips = a.get_clips(props)
        key = next((k for k in clips if k.lower().startswith('walk')), next(iter(clips)))
        frame = clips[key][0]
        hidden, _ = a.layer_masks(props)
        raw = props.get('layerDictionary', {})
        names = raw.get('__dict__', raw)
        head = next((int(v) for k, v in names.items() if str(k).strip('"') == 'anim_head1'), None)
        labels.text((4, row*220), name, fill='black')
        for col, include in enumerate((False, True)):
            mask = set(hidden)
            if include and head is not None:
                mask.discard(head)
            img = a.raster_frame(props, atlas, frame, rects, pages, -512, -512, 1024, 1024,
                                 skip, drop_layers=mask)
            img.save(out / f'{name}_{"head-on" if include else "head-off"}.png')
            bbox = img.getbbox()
            if bbox:
                img = img.crop(bbox)
                img.thumbnail((220, 180))
                overview.paste(img, (col*240, row*220+24), img)
        print(name, 'head layer', head, 'generic mask', sorted(hidden), flush=True)
    overview.save(out / 'giant-head-comparison.png')
    p.close()


if __name__ == '__main__':
    main()
