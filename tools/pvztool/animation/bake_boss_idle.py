"""Bake a boss idle at source resolution, split into four-frame texture tiles.

This does not overwrite the existing zombie catalog or sprite pages.
"""
import argparse
import json
import math
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pck',default=a.DEFAULT_PCK)
    ap.add_argument('--character',required=True,choices=('ZombieBoss','ZombieBossDave'))
    ap.add_argument('--out',type=Path,required=True)
    args=ap.parse_args()
    p=a.Pck(str(args.pck)); atlas=a.Atlas(p.read(p.find(a.DEFAULT_ATLAS)))
    manifest=a.GlobalAtlasManifest(p.read(p.find(a.DEFAULT_MANIFEST)).decode('utf-8','replace'))
    matches=[e for e in p.entries if '/adobe_animate/Asset/Anime/Character/Zombie/' in e['path']
             and e['path'].endswith('/'+args.character+'.res')]
    if len(matches)!=1: raise ValueError('expected exactly one source animation')
    props=a.parse_res(p.read(matches[0])); clips=a.get_clips(props)
    _,_,rects,pages=manifest.resolve(props['animeFile'])
    skip=a.detect_fill_media(atlas,rects,pages)|a.ground_reference_media_ids(props)
    drop,_=a.layer_masks(props,args.character)
    drop|=a.visual_default_hidden_layers(props,args.character)
    lo,hi=clips['Idle']
    boxes=[a.slice_bbox(props,i,rects,pages,skip,drop_layers=drop) for i in range(lo,hi+1)]
    boxes=[b for b in boxes if b[0]<1e17]
    x0=math.floor(min(b[0] for b in boxes)); y0=math.floor(min(b[1] for b in boxes))
    x1=math.ceil(max(b[2] for b in boxes)); y1=math.ceil(max(b[3] for b in boxes))
    w=x1-x0; h=y1-y0
    if w>512: raise ValueError('idle width needs horizontal tiling: %d' % w)
    args.out.mkdir(parents=True,exist_ok=True)
    for first in range(lo,hi+1,4):
        images=[a.raster_frame(props,atlas,i,rects,pages,x0,y0,w,h,skip,drop_layers=drop)
                for i in range(first,min(first+4,hi+1))]
        for tile,y in enumerate(range(0,h,512)):
            th=min(512,h-y)
            strip=Image.new('RGBA',(w*len(images),th))
            for i,img in enumerate(images): strip.alpha_composite(img.crop((0,y,w,y+th)),(i*w,0))
            strip.save(args.out/('Idle_t%d__part%03d.png' % (tile,(first-lo)//4)),compress_level=3)
    meta={'name':args.character,'frames':hi-lo+1,'fps':float(props.get('frameRate',12)),
          'bounds':[x0,y0,x1,y1],'tiles':(h+511)//512,'source':matches[0]['path']}
    (args.out/'manifest.json').write_text(json.dumps(meta,indent=2),encoding='utf8')
    print(json.dumps(meta),flush=True)

if __name__=='__main__': main()
