"""Bake reviewed rear-body/front-hand layers without changing sprite indexes.

Outputs only to an isolated directory. Existing canvas geometry and every
source frame are preserved. The caller reviews and installs the output.
"""
from pathlib import Path
import argparse,json,sys
from PIL import Image
from pvztool.paths import ROOT,default_pck
from pvztool.animation import anime_extract as a
from pvztool.animation.bake_zombie_sprites import resize_strip
from bake_head_armor_layers import solve_canvas
Image.MAX_IMAGE_PIXELS=None
RECIPES={'ZombieLadder':('Zombie_ladder_1',None),
 'ZombieLadderFB':('Zombie_ladder_1',None),
 'ZombieShieldArmor':('anim_screendoor',{'Zombie_outerarm_screendoor'})}

def dependency_masters(original):
 return [original]+sorted(p for p in original.parent.glob(original.stem+'__armor_*.png') if '__part' not in p.stem)

def build(root,out,pck_path):
 if out.resolve()==(root/'native/assets/game').resolve() or (root/'native/assets/game').resolve() in out.resolve().parents:raise ValueError('Use isolated output')
 pck=a.Pck(str(pck_path));atlas=a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)));man=a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode());report=[]
 for name,(barrier,front_names) in RECIPES.items():
  entry=a.find_char_res(pck,name);props=a.parse_res(pck.read(entry));_,_,rects,pages=man.resolve(props['animeFile']);skip=a.detect_fill_media(atlas,rects,pages)|a.ground_reference_media_ids(props)
  names={str(k).strip('"'):int(v) for k,v in props['layerDictionary']['__dict__'].items()};barrier_id=names[barrier]
  front={names[n] for n in front_names} if front_names else {v for k,v in names.items() if v>barrier_id and ('outerarm' in k.lower() or k=='shoulder1')}
  assert front and all(v>barrier_id for v in front)
  drop,_=a.layer_masks(props,name);drop|=a.visual_default_hidden_layers(props,name)
  if name=='ZombieShieldArmor':drop.add(names['anim_helmet'])
  drop.add(barrier_id);ox,oy,cw,ch=solve_canvas(props,name,rects,pages,skip)
  over={i:Image.new('RGBA',(1,1)) for i in a.visual_default_hidden_media(props)}
  poses=[]
  for clip,(lo,hi) in a.get_clips(props).items():
   original=root/'native/assets/game/zombies'/name/(name+'_'+clip+'.png')
   if not original.exists():continue
   n=hi-lo+1
   with Image.open(original) as ref:assert ref.width%n==0;fw,fh=ref.width//n,ref.height
   for suffix,only,mask in [('shield',None,drop|front),('shield_front',front,set())]:
    images=[a.raster_frame(props,atlas,f,rects,pages,ox,oy,cw,ch,skip,drop_layers=mask,only_layers=only,media_override=over) for f in range(lo,hi+1)]
    strip=resize_strip(a.make_strip(images),n,fw,fh);dest=out/'zombies'/name/(name+'_'+clip+'__'+suffix+'.png');dest.parent.mkdir(parents=True,exist_ok=True);strip.save(dest)
    for start in range(0,n,4):strip.crop((start*fw,0,min(start+4,n)*fw,fh)).save(dest.with_name(dest.stem+'__part%03d.png'%(start//4)))
   # The split armor masters may never have been paged by an older release.
   # Include their dependencies, normalized to the SAME body frame canvas.
   dependencies=dependency_masters(original)
   for dependency in dependencies:
    with Image.open(dependency) as master:
     master=master.convert('RGBA');step=master.width/n;tiles=[]
     for i in range(n):
      tile=master.crop((round(i*step),0,round((i+1)*step),master.height))
      if tile.size!=(fw,fh):tile=tile.convert('RGBa').resize((fw,fh),Image.LANCZOS).convert('RGBA')
      tiles.append(tile)
    dest=out/'zombies'/name/dependency.name
    for start in range(0,n,4):a.make_strip(tiles[start:start+4]).save(dest.with_name(dest.stem+'__part%03d.png'%(start//4)))
   poses.append({'clip':clip,'frames':n,'cell':[fw,fh]})
  report.append({'name':name,'source':entry['path'],'canvas':[ox,oy,cw,ch],'barrier_layer':barrier_id,'front_layers':sorted(front),'clips':poses});print(name,'complete',flush=True)
 (out/'front-hands.json').write_text(json.dumps(report,ensure_ascii=False,indent=2))

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,default=ROOT);p.add_argument('--out',required=True,type=Path);p.add_argument('--pck',default=default_pck());args=p.parse_args();args.out.mkdir(parents=True,exist_ok=True);build(args.root,args.out,args.pck)
if __name__=='__main__':main()
