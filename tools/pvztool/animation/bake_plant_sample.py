"""Bake the original single-pea idle animation as four-frame PNG pages.

Outputs an isolated, reproducible sample. The game chooses this optional asset
only for PlantPeaShooterSingle; missing pages retain the static atlas fallback.
"""
import argparse
import json
import math
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.animation.follow_layer import follow_pose, child_transform
from pvztool.animation.rebake_plant_giants import scene_nodes


def bake(pck_path, output):
    pck = a.Pck(str(pck_path))
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    entry = a.find_char_res(pck, 'PeaShooterSingle')
    props = a.parse_res(pck.read(entry))
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = a.detect_fill_media(atlas, rects, pages)
    clips = a.get_clips(props)
    b0,b1 = clips['BodyIdle']; h0,h1 = clips['HeadIdle']
    count = b1-b0+1
    if count != 25 or h1-h0+1 != count or float(props['frameRate']) != 12.0:
        raise ValueError('PeaShooterSingle clip metadata differs from runtime profile')
    scene = next(e for e in pck.entries if e['path'].endswith('/PeaShooterSingle.scn')
                 and '/Character/Plant/' in e['path'])
    nodes = scene_nodes(pck.read(scene))
    head = next(v for n,v in nodes if n == 'Head')
    if head.get('followParentSpriteLayerId') != 8 or head.get('insertLayerId') != 8:
        raise ValueError('Unexpected original plant head attachment')
    # A generous temporary canvas prevents head transforms from being clipped.
    ox=oy=-160; cw=ch=320
    frames=[]
    for i in range(count):
        body = a.raster_frame(props, atlas, b0+i, rects, pages, ox, oy, cw, ch, skip)
        pose = follow_pose(props, b0+i, 8)
        if pose is None:
            raise ValueError(f'Missing head attachment pose at frame {i}')
        transform = child_transform(pose, head.get('scale',[1,1]), head.get('offset',[0,0]),
                                    float(head.get('offsetRotate',0)))
        child = a.raster_frame(props, atlas, h0+i, rects, pages, ox, oy, cw, ch, skip,
                               stage_transform=transform)
        body.alpha_composite(child)
        frames.append(body)
    boxes=[im.getbbox() for im in frames if im.getbbox()]
    bounds=(min(b[0] for b in boxes),min(b[1] for b in boxes),
            max(b[2] for b in boxes),max(b[3] for b in boxes))
    frames=[im.crop(bounds) for im in frames]
    target=output/'plants_anim'/'PeaShooterSingle'
    target.mkdir(parents=True,exist_ok=True)
    for first in range(0,count,4):
        strip=a.make_strip(frames[first:first+4])
        strip.save(target/f'Idle__part{first//4:03d}.png')
    a.make_strip(frames).save(output/'PeaShooterSingle_Idle_review.png')
    (output/'plant_sample.json').write_text(json.dumps({
        'source':'PeaShooterSingle BodyIdle + HeadIdle; Head follows layer 8',
        'frames':count,'fps':12,'cell':frames[0].size,'bounds':bounds,
        'pages':(count+3)//4},ensure_ascii=False,indent=2),encoding='utf-8')
    print(f'Prepared {count} frames, {frames[0].size}, {(count+3)//4} pages in {target}')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pck',default=a.DEFAULT_PCK)
    parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args()
    if args.out.exists() and any(args.out.iterdir()):
        raise ValueError('Output must be a new or empty directory')
    args.out.mkdir(parents=True,exist_ok=True)
    bake(args.pck,args.out)

if __name__=='__main__':
    main()
