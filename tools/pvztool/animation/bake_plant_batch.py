"""Bake single-node plant Idle clips into an isolated PSV PNG-page batch.

Multi-node scenes and scenes without a named Idle are explicitly reported as
pending. This tool does not infer or bake behavior clips or edit C sources.
"""
import argparse
import json
import math
import re
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.animation import plant_char_alias
from pvztool.animation.rebake_plant_giants import scene_nodes


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pck',default=a.DEFAULT_PCK)
    ap.add_argument('--definitions',type=Path,required=True)
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--limit',type=int,default=0,help='Debug limit; 0 means all')
    ap.add_argument('--only',default='',help='comma-separated PlantXxx names; bake only these')
    ap.add_argument('--target-scale',type=float,default=0.0,
                    help='bake at source_canvas * factor. 0 = legacy 128px cap; '
                         'WORLD_SCALE (544/600) gives pixel-perfect 1:1 drawing.')
    args=ap.parse_args()
    only={s.strip() for s in args.only.split(',') if s.strip()}
    if args.out.exists() and any(args.out.iterdir()):
        raise ValueError('Output must be new or empty')
    args.out.mkdir(parents=True,exist_ok=True)
    types=list(dict.fromkeys(re.findall(r'\{\s*"(Plant[A-Za-z0-9_]+)"\s*,\s*"',
                                    args.definitions.read_text(encoding='utf-8'))))
    if not types: raise ValueError('No plant definitions found')
    pck=a.Pck(str(args.pck));atlas=a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest=a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8','replace'))
    anime={};scene={}
    for entry in pck.entries:
        path=entry['path'];name=Path(path).stem
        if '/adobe_animate/Asset/Anime/Character/Plant/' in path and path.endswith('.res'):
            anime.setdefault(name,[]).append(entry)
        if '/gameplay/Asset/Anime/Character/Plant/' in path and path.endswith('.scn'):
            scene.setdefault(name,[]).append(entry)
    done=[];pending={}
    for plant in types[:args.limit or None]:
        if only and plant not in only:
            continue
        name=plant[5:];aes=anime.get(name,[]);ses=scene.get(name,[])
        if (not aes or not ses) and name!=plant_char_alias.resolve(name):
            # 卡面名与素材名不一致（Imitater / WallnutBowling）：按别名再找一次。
            alt=plant_char_alias.resolve(name)
            aes=anime.get(alt,[]);ses=scene.get(alt,[])
        if len(aes)!=1 or len(ses)!=1:
            pending[plant]=f'animation resources={len(aes)}, scenes={len(ses)}';continue
        try:
            nodes=scene_nodes(pck.read(ses[0]))
            if len(nodes)!=1:
                pending[plant]=f'multi-node scene ({len(nodes)} nodes)';continue
            props=a.parse_res(pck.read(aes[0]));clips=a.get_clips(props)
            clip=next((n for n in ('Idle','Idle1') if n in clips),None)
            if not clip:
                pending[plant]='no Idle or Idle1 clip';continue
            _,_,rects,pages=manifest.resolve(props['animeFile'])
            skip=a.detect_fill_media(atlas,rects,pages)
            ld=props['layerDictionary'];ld=ld.get('__dict__',ld)
            layers={str(k).strip('"'):int(v) for k,v in ld.items()}
            hidden={layers[k.split('/',2)[-1]] for k,v in nodes[0][1].items()
                    if k.startswith('Animation/LayerVisible/') and not v and k.split('/',2)[-1] in layers}
            # PackedScene layerVisible includes mutually exclusive cosmetic skins.
            hidden.update(i for i,visible in enumerate(nodes[0][1].get("layerVisible",[])) if not visible)
            f0,f1=clips[clip]
            boxes=[a.slice_bbox(props,f,rects,pages,skip,drop_layers=hidden) for f in range(f0,f1+1)]
            boxes=[b for b in boxes if b[0]<1e17]
            if not boxes: raise ValueError('empty animation')
            ox=math.floor(min(b[0] for b in boxes))-1;oy=math.floor(min(b[1] for b in boxes))-1
            width=math.ceil(max(b[2] for b in boxes))-ox+1;height=math.ceil(max(b[3] for b in boxes))-oy+1
            if width>1024 or height>1024: raise ValueError(f'oversized source cell {width}x{height}')
            if args.target_scale>0:
                # v80: exact on-screen pixel density -> runtime scale == 1.0.
                s=args.target_scale
                target=(max(1,round(width*s)),max(1,round(height*s)))
            else:
                scale=min(1.0,128.0/max(width,height))
                target=(max(1,round(width*scale)),max(1,round(height*scale)))
            target_dir=args.out/'plants_anim'/name;target_dir.mkdir(parents=True,exist_ok=True)
            count=f1-f0+1;fps=float(props.get('frameRate',12))
            for first in range(0,count,4):
                frames=[]
                for f in range(f0+first,min(f0+first+4,f1+1)):
                    image=a.raster_frame(props,atlas,f,rects,pages,ox,oy,width,height,skip,drop_layers=hidden)
                    if image.size!=target:image=image.resize(target,Image.LANCZOS)
                    frames.append(image)
                a.make_strip(frames).save(target_dir/f'Idle__part{first//4:03d}.png')
            done.append({'plant':plant,'character':name,'clip':clip,'frames':count,'fps':fps,
                         'source_bounds':[ox,oy,width,height],'cell':target,
                         'hidden_layers':sorted(hidden),'source':aes[0]['path'],'scene':ses[0]['path']})
            print(f'{len(done)} {plant}: {count} frames',flush=True)
        except Exception as exc:
            pending[plant]=f'{type(exc).__name__}: {exc}'
            print(f'PENDING {plant}: {exc}',flush=True)
    (args.out/'catalog.json').write_text(json.dumps(done,ensure_ascii=False,indent=2),encoding='utf-8')
    (args.out/'pending.json').write_text(json.dumps(pending,ensure_ascii=False,indent=2),encoding='utf-8')
    lines=['/* Generated by pvztool.animation.bake_plant_batch; source: original PCK. */',
           'static const PlantIdleProfile PLANT_IDLE_PROFILES[] = {']
    for row in done:
        lines.append('    {"%s", "plants_anim/%s/Idle.png", %d, %.6ff},' %
                     (row['plant'],row['character'],row['frames'],row['fps']))
    lines.append('};')
    (args.out/'plant_idle_catalog.h').write_text('\n'.join(lines)+'\n',encoding='utf-8')
    print(f'Finished: {len(done)} idle animations, {len(pending)} pending',flush=True)

if __name__=='__main__':main()
