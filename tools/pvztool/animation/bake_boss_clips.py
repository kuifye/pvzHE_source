"""Bake original classic bosses into independently positioned high-res tiles.

Writes only to an explicitly selected output directory.  Scene-defined body,
arm and RV visibility masks stay separate, preserving their independent poses.
"""
import argparse
import json
import math
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.animation.rebake_plant_giants import scene_nodes
from pvztool.animation.follow_layer import child_transform, follow_pose


def bake_driver(p, atlas, manifest, props, clips, node, character, out):
    driver_name = "ZombieBossDriverDave" if character.endswith("Dave") else "ZombieBossDriver"
    source = next(e for e in p.entries if "/adobe_animate/" in e["path"]
                  and e["path"].endswith("/" + driver_name + ".res"))
    driver = a.parse_res(p.read(source))
    _, _, rects, pages = manifest.resolve(driver["animeFile"])
    skip = a.detect_fill_media(atlas, rects, pages) | a.ground_reference_media_ids(driver)
    driver_clips = a.get_clips(driver)
    dest = out / character
    dest.mkdir(parents=True, exist_ok=True)
    rows = []
    for clip, (lo, hi) in clips.items():
        start, end = driver_clips["Death" if clip == "Death" else "Idle"]
        frames, bounds = [], []
        for f in range(lo, hi + 1):
            pose = follow_pose(props, f, node["followParentSpriteLayerId"])
            frame = start + ((f - lo) % (end - start + 1))
            if pose is None:
                frames.append(None)
                continue
            transform = child_transform(pose, node.get("scale", (1, 1)), node["offset"],
                                        node.get("offsetRotate", 0))
            frames.append((frame, transform))
            x0, y0, x1, y1 = a.slice_bbox(driver, frame, rects, pages, skip)
            if x0 > 1e17:
                continue
            sa, sb, sc, sd, sx, sy = transform
            bounds.extend((sa*x + sc*y + sx, sb*x + sd*y + sy)
                          for x in (x0, x1) for y in (y0, y1))
        if not bounds:
            continue
        xs, ys = zip(*bounds)
        x, y = math.floor(min(xs)), math.floor(min(ys))
        w, h = math.ceil(max(xs)) - x, math.ceil(max(ys)) - y
        cols, tile_rows = (w + 511) // 512, (h + 511) // 512
        for first in range(0, len(frames), 4):
            images = [a.raster_frame(driver, atlas, item[0], rects, pages, x, y, w, h,
                                     skip, stage_transform=item[1]) if item else
                      Image.new("RGBA", (w, h)) for item in frames[first:first+4]]
            for ty in range(tile_rows):
                for tx in range(cols):
                    left, top = tx * 512, ty * 512
                    tw, th = min(512, w - left), min(512, h - top)
                    strip = Image.new("RGBA", (tw * len(images), th))
                    for i, frame in enumerate(images):
                        strip.alpha_composite(frame.crop((left, top, left+tw, top+th)), (i*tw, 0))
                    strip.save(dest/f"{clip}_driver_{tx}_{ty}__part{first//4:03d}.png", compress_level=3)
        rows.append(dict(clip=clip, part="driver", frames=len(frames),
                         bounds=[x, y, x+w, y+h], cols=cols, rows=tile_rows))
    return rows


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pck',default=a.DEFAULT_PCK)
    ap.add_argument('--character',required=True,choices=('ZombieBoss','ZombieBossDave'))
    ap.add_argument('--clips',default='',help='comma-separated clip names; empty means all')
    ap.add_argument('--driver-only',action='store_true')
    ap.add_argument('--out',type=Path,required=True)
    args=ap.parse_args()
    p=a.Pck(str(args.pck)); atlas=a.Atlas(p.read(p.find(a.DEFAULT_ATLAS)))
    man=a.GlobalAtlasManifest(p.read(p.find(a.DEFAULT_MANIFEST)).decode('utf8','replace'))
    matches=[e for e in p.entries if '/adobe_animate/Asset/Anime/Character/Zombie/' in e['path']
             and e['path'].endswith('/'+args.character+'.res')]
    scenes=[e for e in p.entries if '/gameplay/Asset/Anime/Character/Zombie/' in e['path']
            and e['path'].endswith('/'+args.character+'.scn')]
    if len(matches)!=1 or len(scenes)!=1: raise ValueError('source or scene is ambiguous')
    props=a.parse_res(p.read(matches[0])); clips=a.get_clips(props)
    names={str(k).strip('"'):int(v) for k,v in props['layerDictionary']['__dict__'].items()}
    nodes = dict(scene_nodes(p.read(scenes[0])))
    if args.driver_only:
        selected = {clip: clips[clip] for clip in args.clips.split(',')} if args.clips else clips
        rows = bake_driver(p, atlas, man, props, selected, nodes['Driver'], args.character, args.out)
        (args.out/(args.character+'.json')).write_text(json.dumps(rows, indent=2), encoding='utf8')
        return
    masks={}
    for node,properties in nodes.items():
        if node not in (args.character,'Arm','RV'): continue
        flags=properties.get('layerVisible')
        if flags is not None:
            active={i for i,v in enumerate(flags) if v}
        else:
            active={names[k.rsplit('/',1)[-1]] for k,v in properties.items()
                    if k.startswith('Animation/LayerVisible/') and v and k.rsplit('/',1)[-1] in names}
        masks['body' if node==args.character else node.lower()]=active
    if set(masks)!={'body','arm','rv'}: raise ValueError('missing scene visibility masks')
    _,_,rects,pages=man.resolve(props['animeFile'])
    skip=a.detect_fill_media(atlas,rects,pages)|a.ground_reference_media_ids(props)
    selected=[x for x in args.clips.split(',') if x] if args.clips else sorted(clips)
    args.out.mkdir(parents=True,exist_ok=True)
    output=[]
    for clip in selected:
        if clip not in clips: raise ValueError('unknown clip '+clip)
        lo,hi=clips[clip]
        for part,active in masks.items():
            boxes=[a.slice_bbox(props,i,rects,pages,skip,only_layers=active) for i in range(lo,hi+1)]
            boxes=[b for b in boxes if b[0]<1e17]
            if not boxes: continue
            x0=math.floor(min(b[0] for b in boxes));y0=math.floor(min(b[1] for b in boxes))
            x1=math.ceil(max(b[2] for b in boxes));y1=math.ceil(max(b[3] for b in boxes))
            w=x1-x0;h=y1-y0
            cols=(w+511)//512;rows=(h+511)//512
            dest=args.out/args.character;dest.mkdir(parents=True,exist_ok=True)
            for first in range(lo,hi+1,4):
                images=[a.raster_frame(props,atlas,i,rects,pages,x0,y0,w,h,skip,only_layers=active)
                        for i in range(first,min(first+4,hi+1))]
                for ty in range(rows):
                    for tx in range(cols):
                        tw=min(512,w-tx*512);th=min(512,h-ty*512)
                        strip=Image.new('RGBA',(tw*len(images),th))
                        for i,img in enumerate(images):
                            strip.alpha_composite(img.crop((tx*512,ty*512,tx*512+tw,ty*512+th)),(i*tw,0))
                        strip.save(dest/('%s_%s_%d_%d__part%03d.png' %
                                         (clip,part,tx,ty,(first-lo)//4)),compress_level=3)
            row={'clip':clip,'part':part,'frames':hi-lo+1,'fps':float(props.get('frameRate',12)),
                 'bounds':[x0,y0,x1,y1],'cols':cols,'rows':rows}
            output.append(row); print(args.character,clip,part,row['bounds'],flush=True)
    (args.out/(args.character+'.json')).write_text(json.dumps(output,ensure_ascii=False,indent=2),encoding='utf8')

if __name__=='__main__': main()
