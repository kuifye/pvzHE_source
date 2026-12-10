"""Compile reviewed plant idle/action strips into aligned PNG-page candidates.

Source previews and their JSON metadata are required. Output is isolated and
never modifies the installed data pack or handwritten source.
"""
import argparse
import json
from pathlib import Path
from PIL import Image
from pvztool.animation.anime_extract import make_strip


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def write_group(out, name, entries):
    # All bounds use the same source stage. Keep a common cell across actions
    # so switching clips does not move the stem or change display scale.
    bounds=(min(e[3][0] for e in entries), min(e[3][1] for e in entries),
            max(e[3][2] for e in entries), max(e[3][3] for e in entries))
    width,height=bounds[2]-bounds[0],bounds[3]-bounds[1]
    scale=min(1.0,128.0/max(width,height))
    target=(max(1,round(width*scale)),max(1,round(height*scale)))
    target_dir=out/'plants_anim'/name;target_dir.mkdir(parents=True,exist_ok=True)
    records=[]
    for clip,path,count,source_bounds,fps in entries:
        with Image.open(path) as img:
            img=img.convert('RGBA')
            sw,sh=source_bounds[2]-source_bounds[0],source_bounds[3]-source_bounds[1]
            if img.size!=(sw*count,sh): raise ValueError(f'Unexpected source dimensions: {path}')
            for first in range(0,count,4):
                frames=[]
                for i in range(first,min(first+4,count)):
                    canvas=Image.new('RGBA',(width,height))
                    frame=img.crop((sw*i,0,sw*(i+1),sh))
                    canvas.alpha_composite(frame,(source_bounds[0]-bounds[0],source_bounds[1]-bounds[1]))
                    if canvas.size!=target: canvas=canvas.resize(target,Image.LANCZOS)
                    frames.append(canvas)
                make_strip(frames).save(target_dir/f'{clip}__part{first//4:03d}.png')
        records.append({'clip':clip,'frames':count,'fps':fps,'cell':target})
    return {'character':name,'source_bounds':bounds,'clips':records}


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pea-idle',type=Path,required=True)
    ap.add_argument('--pea-fire',type=Path,required=True)
    ap.add_argument('--gloompult',type=Path,required=True)
    ap.add_argument('--out',type=Path,required=True)
    args=ap.parse_args()
    if args.out.exists() and any(args.out.iterdir()): raise ValueError('Output must be new or empty')
    args.out.mkdir(parents=True,exist_ok=True)
    idle=read(args.pea_idle/'plant_sample.json');fire=read(args.pea_fire/'说明.json')
    gloom=read(args.gloompult/'说明.json')
    if (idle['frames'],fire['head_frames'],fire['fire_event_relative_frame']) != (25,25,12):
        raise ValueError('Pea clip metadata does not match reviewed source')
    pea=[('Idle',args.pea_idle/'PeaShooterSingle_Idle_review.png',25,idle['bounds'],12),
         ('Fire',args.pea_fire/'PeaShooterSingle_HeadFire.png',25,fire['bounds'],36)]
    clips=[]
    for name in ('Idle','Fire','Attack'):
        item=gloom['clips'][name]
        clips.append((name,args.gloompult/f'Gloompult_{name}.png',item['frames'],gloom['bounds'],
                      gloom['fps']*item['time_scale']))
    result=[write_group(args.out,'PeaShooterSingle',pea),write_group(args.out,'Gloompult',clips)]
    (args.out/'catalog.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    print('Prepared aligned idle and action pages for PeaShooterSingle and Gloompult')

if __name__=='__main__':main()
