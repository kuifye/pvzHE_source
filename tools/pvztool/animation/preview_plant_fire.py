"""Render source PeaShooterSingle HeadFire with its independently moving body.

Visual reference only: integer frames, no projectile, cross-fade or state-machine
simulation. Output directory must be new/empty; production assets are untouched.
"""
import argparse
import json
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.animation.follow_layer import follow_pose, child_transform
from pvztool.animation.rebake_plant_giants import scene_nodes


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pck', default=a.DEFAULT_PCK)
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args()
    if args.out.exists() and any(args.out.iterdir()):
        raise ValueError('Output must be a new or empty directory')
    args.out.mkdir(parents=True, exist_ok=True)
    pck = a.Pck(str(args.pck))
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8','replace'))
    props = a.parse_res(pck.read(a.find_char_res(pck, 'PeaShooterSingle')))
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = a.detect_fill_media(atlas, rects, pages)
    clips = a.get_clips(props)
    b0, b1 = clips['BodyIdle']; f0, f1 = clips['HeadFire']
    source_fps = float(props['frameRate'])
    scene = next(e for e in pck.entries if e['path'].endswith('/PeaShooterSingle.scn')
                 and '/Character/Plant/' in e['path'])
    head = next(v for n,v in scene_nodes(pck.read(scene)) if n == 'Head')
    if head.get('followParentSpriteLayerId') != 8 or head.get('insertLayerId') != 8:
        raise ValueError('Unexpected head attachment')
    ox=oy=-160; w=h=320; frames=[]
    # FireComponentDefinition sets fireAnimeTimeScale=3. BodyIdle remains 1x.
    # With default timeScale and no buffs, each three head frames advance body once.
    for i in range(f1-f0+1):
        body_frame = b0 + (i // 3) % (b1-b0+1)
        body = a.raster_frame(props, atlas, body_frame, rects, pages, ox, oy, w, h, skip)
        pose = follow_pose(props, body_frame, 8)
        if pose is None: raise ValueError(f'Missing head attachment at body frame {body_frame}')
        transform = child_transform(pose, head.get('scale',[1,1]), head.get('offset',[0,0]),
                                    float(head.get('offsetRotate',0)))
        child = a.raster_frame(props, atlas, f0+i, rects, pages, ox, oy, w, h, skip,
                               stage_transform=transform)
        body.alpha_composite(child)
        frames.append(body)
    boxes=[frame.getbbox() for frame in frames if frame.getbbox()]
    bounds=(min(b[0] for b in boxes),min(b[1] for b in boxes),
            max(b[2] for b in boxes),max(b[3] for b in boxes))
    frames=[frame.crop(bounds) for frame in frames]
    a.make_strip(frames).save(args.out/'PeaShooterSingle_HeadFire.png')
    # The GIF background is intentionally solid; no checkerboard or dithering.
    rendered=[]
    for frame in frames:
        bg=Image.new('RGBA',frame.size,(76,90,64,255));bg.alpha_composite(frame)
        enlarged=bg.convert('RGB').resize((frame.width*4,frame.height*4),Image.NEAREST)
        rendered.append(enlarged.quantize(colors=256,method=Image.MEDIANCUT,dither=Image.NONE))
    for suffix, duration in [('normal',30),('slow',80)]:
        rendered[0].save(args.out/f'PeaShooterSingle_HeadFire_{suffix}.gif',save_all=True,
                         append_images=rendered[1:],duration=duration,loop=0,optimize=False,disposal=2)
    (args.out/'说明.json').write_text(json.dumps({
        'source':'PeaShooterSingle BodyIdle + HeadFire; head follows body layer 8',
        'source_fps':source_fps,'fire_time_scale':3,'head_frames':len(frames),
        'fire_event_relative_frame':12,'bounds':bounds,
        'limitations':'integer sampling; no projectile, blending, state-machine or device verification'},
        ensure_ascii=False,indent=2),encoding='utf-8')
    print(f'Rendered {len(frames)} firing frames to {args.out}')

if __name__ == '__main__':
    main()
