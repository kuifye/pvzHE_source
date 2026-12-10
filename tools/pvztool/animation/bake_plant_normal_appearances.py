"""Bake only the four requested normal plant appearances into an isolated directory.

Existing canvas geometry, frame counts and runtime catalog/timing remain unchanged.
"""
import argparse,json,hashlib
from pathlib import Path
from PIL import Image
from pvztool.paths import ROOT,default_pck
from pvztool.animation import anime_extract as a
from pvztool.animation.rebake_plant_giants import scene_nodes
from pvztool.animation.bake_plant_multinode import hidden_layers
from pvztool.animation.follow_layer import follow_pose,child_transform
# Retain reviewed legacy canvas windows, including padding shared by all poses.
RECIPES={'SpringFumeShroom':([-1,2,95,95],{'Idle':'Idle'}),
 'ReCactus':([1,-18,95,97],{'Idle':'HeadIdle','Fire':'HeadFire'}),
 'PeaWell':([-57,-67,187,222],{'Idle':'Idle'}),
 'FumeShroomC':([-26,-18,146,98],{'Idle':'Idle','Fire':'Fire'})}

def main():
 p=argparse.ArgumentParser();p.add_argument('--pck',default=default_pck());p.add_argument('--out',type=Path,required=True);p.add_argument('--existing-assets',type=Path,default=ROOT/'native/assets/game/plants_anim');args=p.parse_args()
 if args.out.exists() and any(args.out.iterdir()):raise ValueError('Use an empty isolated output directory')
 args.out.mkdir(parents=True,exist_ok=True)
 pck=a.Pck(str(args.pck));atlas=a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)));man=a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode());report=[]
 for name,(canvas,states) in RECIPES.items():
  entry=a.find_char_res(pck,name);props=a.parse_res(pck.read(entry));clips=a.get_clips(props);_,_,rects,pages=man.resolve(props['animeFile']);skip=a.detect_fill_media(atlas,rects,pages)
  scene=next(e for e in pck.entries if '/gameplay/Asset/Anime/Character/Plant/' in e['path'] and e['path'].endswith('/'+name+'.scn'));nodes=scene_nodes(pck.read(scene));root=nodes[0][1]
  layers={str(k).strip('"'):int(v) for k,v in props['layerDictionary']['__dict__'].items()};skin={v for k,v in layers.items() if k.lower().startswith('skin')};hidden=hidden_layers(props,root)|skin
  media={int(v):str(k).strip('"') for k,v in props['mediaDictionary']['__dict__'].items()}
  ox,oy,w,h=canvas;dest=args.out/name;dest.mkdir();poses=[]
  for out,clip in states.items():
   lo,hi=clips[clip];n=hi-lo+1
   old=Image.open(args.existing_assets/name/(out+'__part000.png'));target=(old.width//4,old.height);frames=[]
   for i,f in enumerate(range(lo,hi+1)):
    active=[(f,hidden)]
    if name=='ReCactus':
     body=clips['BodyIdle'][0]+i;head=next(d for node,d in nodes if node=='Head');hh=hidden_layers(props,head)|skin;active=[(body,hidden),(f,hh)]
     point=head['followParentSpriteLayerId'];pose=follow_pose(props,body,point);assert pose is not None
     transform=child_transform(pose,head.get('scale',[1,1]),head.get('offset',[0,0]),float(head.get('offsetRotate',0)))
     ids={v[2] for v in a.slice_iter(props,body,pages,skip,drop_layers=hidden)}
     im=a.raster_frame(props,atlas,body,rects,pages,ox,oy,w,h,skip,drop_layers=hidden,only_layers={v for v in ids if v<=point})
     im.alpha_composite(a.raster_frame(props,atlas,f,rects,pages,ox,oy,w,h,skip,drop_layers=hh,stage_transform=transform))
     im.alpha_composite(a.raster_frame(props,atlas,body,rects,pages,ox,oy,w,h,skip,drop_layers=hidden,only_layers={v for v in ids if v>point}))
    else:im=a.raster_frame(props,atlas,f,rects,pages,ox,oy,w,h,skip,drop_layers=hidden)
    for sf,mask in active:
     assert all('_skin' not in media[mid].lower() for mid,*_ in a.slice_iter(props,sf,pages,skip,drop_layers=mask))
    if im.size!=target:im=im.convert('RGBa').resize(target,Image.LANCZOS).convert('RGBA')
    assert im.getbbox();frames.append(im)
   for first in range(0,n,4):a.make_strip(frames[first:first+4]).save(dest/(out+'__part%03d.png'%(first//4)),optimize=True)
   poses.append({'clip':out,'source_clip':clip,'frames':n,'cell':target})
  report.append({'character':name,'source':entry['path'],'scene':scene['path'],'canvas':canvas,'hidden_skin_layers':sorted(skin),'poses':poses})
  print('Normal appearance prepared:',name,flush=True)
 (args.out/'manifest.json').write_text(json.dumps(report,ensure_ascii=False,indent=2))
if __name__=='__main__':main()
