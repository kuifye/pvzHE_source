"""Render selected source plant clips with their scene's default layer visibility.

Standalone integer-frame visual review; no projectile, effects, transitions or
runtime state-machine simulation. The output directory must be new or empty.
"""
import argparse
import json
from PIL import Image
from pathlib import Path
from pvztool.animation import anime_extract as a
from pvztool.animation.rebake_plant_giants import scene_nodes


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('character')
    ap.add_argument('--clips', required=True, help='Comma-separated clip names')
    ap.add_argument('--speeds', default='', help='Comma-separated clip=timeScale pairs')
    ap.add_argument('--pck', default=a.DEFAULT_PCK)
    ap.add_argument('--out', type=Path, required=True)
    args=ap.parse_args()
    if args.out.exists() and any(args.out.iterdir()):
        raise ValueError('Output must be a new or empty directory')
    args.out.mkdir(parents=True, exist_ok=True)
    speeds={}
    for pair in filter(None,args.speeds.split(',')):
        name,value=pair.split('=',1);speeds[name]=float(value)
        if speeds[name]<=0: raise ValueError('Animation speeds must be positive')
    pck=a.Pck(str(args.pck))
    atlas=a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest=a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8','replace'))
    props=a.parse_res(pck.read(a.find_char_res(pck,args.character)))
    _,_,rects,pages=manifest.resolve(props['animeFile'])
    skip=a.detect_fill_media(atlas,rects,pages)
    clip_ranges=a.get_clips(props)
    scene=next(e for e in pck.entries if e['path'].endswith('/'+args.character+'.scn')
               and '/Character/Plant/' in e['path'])
    nodes=scene_nodes(pck.read(scene))
    if len(nodes)!=1:
        raise ValueError('This preview supports only single-node plant scenes')
    layers={str(k).strip('"'):int(v) for k,v in props['layerDictionary']['__dict__'].items()}
    hidden={layers[k.split('/',2)[-1]] for k,v in nodes[0][1].items()
            if k.startswith('Animation/LayerVisible/') and not v and k.split('/',2)[-1] in layers}
    ox=oy=-256; width=height=512
    result={}
    for name in args.clips.split(','):
        f0,f1=clip_ranges[name]
        frames=[a.raster_frame(props,atlas,f,rects,pages,ox,oy,width,height,skip,drop_layers=hidden)
                for f in range(f0,f1+1)]
        result[name]=frames
    boxes=[im.getbbox() for frames in result.values() for im in frames if im.getbbox()]
    if not boxes: raise ValueError('All output frames are transparent')
    bounds=(min(b[0] for b in boxes),min(b[1] for b in boxes),
            max(b[2] for b in boxes),max(b[3] for b in boxes))
    fps=float(props.get('frameRate',12))
    metadata={'character':args.character,'fps':fps,'bounds':bounds,
              'hidden_layers':sorted(hidden),'clips':{},
              'limitations':'integer frames only; no projectile, effects, transitions or device validation'}
    for name,frames in result.items():
        frames=[frame.crop(bounds) for frame in frames]
        a.make_strip(frames).save(args.out/f'{args.character}_{name}.png')
        gif=[]
        for frame in frames:
            bg=Image.new('RGBA',frame.size,(76,90,64,255));bg.alpha_composite(frame)
            img=bg.convert('RGB').resize((frame.width*3,frame.height*3),Image.NEAREST)
            gif.append(img.quantize(colors=256,method=Image.MEDIANCUT,dither=Image.NONE))
        rate=speeds.get(name,1.0)
        delay=max(10,int(round(100.0/(fps*rate)))*10)
        gif[0].save(args.out/f'{args.character}_{name}.gif',save_all=True,append_images=gif[1:],
                    duration=delay,loop=0,optimize=False,disposal=2)
        metadata['clips'][name]={'frames':len(frames),'source_frames':list(clip_ranges[name]),
                                'time_scale':rate,'gif_frame_ms':delay}
        print(f'{name}: {len(frames)} frames, GIF {delay} ms/frame',flush=True)
    (args.out/'说明.json').write_text(json.dumps(metadata,ensure_ascii=False,indent=2),encoding='utf-8')

if __name__=='__main__':
    main()
