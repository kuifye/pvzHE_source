"""Render selected source frames for reviewing normal-body visual masks."""
import argparse
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--pck', required=True)
    parser.add_argument('--out', required=True)
    args = parser.parse_args()
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    pck = a.Pck(args.pck)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    entry = a.find_char_res(pck, 'ZombieNormal')
    props = a.parse_res(pck.read(entry))
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = a.detect_fill_media(atlas, rects, pages)
    defaults, _ = a.layer_masks(props)
    clips = a.get_clips(props)
    overlay = a.load_overlay(pck, atlas, manifest, 'ZombieFlagpole', 'Idle')
    if not overlay:
        raise RuntimeError('Flagpole overlay could not be loaded')
    # Shared canvas makes comparisons independent of each variant's bounds.
    ox, oy, width, height = -256, -256, 512, 512
    for variant in ('ZombieNormal', 'ZombieFlag', 'ZombieNormalScreendoor'):
        mask = defaults | a.visual_default_hidden_layers(props, variant)
        if variant == 'ZombieNormalScreendoor':
            # Draw door and its hands together in source layer order: layer 24
            # is behind the foreground hands (layers 25 and 26).
            mask.discard(24)
        for clip in ('Walk1', 'Eat', 'Death1'):
            if clip not in clips:
                raise RuntimeError(f'Missing clip: {clip}')
            start, end = clips[clip]
            for label, frame in (('first', start), ('middle', (start + end) // 2), ('last', end)):
                img = a.raster_frame(props, atlas, frame, rects, pages, ox, oy,
                                     width, height, skip, drop_layers=mask)
                if variant == 'ZombieFlag':
                    pos = a.overlay_frame_at(overlay, frame-start, float(props.get('frameRate', 12)))
                    flag = a.raster_frame(overlay['props'], atlas, overlay['frame0']+pos,
                                          overlay['rects'], overlay['pages'], ox, oy,
                                          width, height, overlay['skip'])
                    img.alpha_composite(flag)
                img.save(out / f'{variant}_{clip}_{label}.png')
        print(variant, 'hidden layers:', sorted(mask), flush=True)
    pck.close()


if __name__ == '__main__':
    main()
