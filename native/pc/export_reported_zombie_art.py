"""Targeted art exports for reported zombie bugs; no authored table regeneration."""
from pathlib import Path
import sys,math,re,json,shutil
from PIL import Image
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'tools'))
import pvztool.animation.anime_extract as A
import bake_dolphin_clips as D
import compose_plant_zombies as C
from pvztool.formats.pck_tool import Pck
pck=Pck(str(next((R/'resources/hybrid_game').glob('*.pck'))));atlas=A.Atlas(pck.read(pck.find(A.DEFAULT_ATLAS)));man=A.GlobalAtlasManifest(pck.read(pck.find(A.DEFAULT_MANIFEST)).decode('utf-8','replace'))
out=R/'work/reported-zombie-art-20261121';out.mkdir(parents=True,exist_ok=True)
assets=R/'native/assets/game';table=(R/'native/src/animation/zombie_sprites_data.h').read_text()
def cell(name):
 if name=='ZombieNormalScreendoor':name='ZombieNormal'
 m=re.search(r'\{\s*"'+re.escape(name)+r'",\s*([\d.]+),\s*([\d.]+),',table)
 if not m:raise ValueError(name)
 return int(float(m[1])),int(float(m[2]))
def clips(props):return {k.strip('"'):v for k,v in props['clips'].get('__dict__',props['clips']).items()}
def pages(rel,images):
 dest=assets/rel;dest.parent.mkdir(parents=True,exist_ok=True)
 w,h=images[0].size
 for root in [assets,R/'assets-src']:
  target=root/Path(rel).parent
  for old in target.glob(dest.stem+'__part*.png'):
   match=re.search(r'__part(\d+)\.png$',old.name)
   if match and int(match.group(1))>=(len(images)+3)//4:old.unlink()
 for first in range(0,len(images),4):
  group=images[first:first+4];im=Image.new('RGBA',(w*len(group),h))
  for i,f in enumerate(group):im.paste(f,(i*w,0))
  page_name=dest.stem+'__part%03d.png'%(first//4)
  im.save(dest.with_name(page_name))
  canonical=R/'assets-src'/Path(rel).parent/page_name
  canonical.parent.mkdir(parents=True,exist_ok=True);im.save(canonical)
def render(props,rects,pags,skip,drop,bounds,f,shape,only=None):
 ox,oy,cw,ch=bounds
 im=A.raster_frame(props,atlas,f,rects,pags,ox,oy,cw,ch,skip_media=skip,drop_layers=drop,only_layers=only)
 return im if im.size==shape else im.resize(shape,getattr(Image,'Resampling',Image).LANCZOS)
# Vehicle Wheelie is the source's overturn sequence, retained at source FPS.
records=[]
for name in ['ZombieZamboni','ZombieZamboniGatlingPea','ZombieZamboniIceShroom','ZombieZambonipult','ZombieYetiBobsledTeam','ZombieGargantuarZamboni','ZombieGargantuarZamboniRedEyes']:
 source=name if A.find_char_res(pck,name) else ('ZombieZamboni' if 'Zamboni' in name else name)
 props,rects,pags,skip,drop,bounds=D.source_canvas(pck,atlas,man,source);cs=clips(props)
 if 'Wheelie' not in cs:continue
 frames=list(range(int(cs['Wheelie'][0]),int(cs['Wheelie'][1])+1))
 rel='zombies/vehicle_death/'+name+'.png';images=[render(props,rects,pags,skip,drop,bounds,f,cell(name)) for f in frames];pages(rel,images)
 records.append((name,rel,len(images),float(props.get('frameRate',12))))
 print('vehicle',name,len(images),flush=True)
h=['#ifndef REPORTED_VEHICLE_DEATH_H','#define REPORTED_VEHICLE_DEATH_H','typedef struct {const char *folder;struct ZSClip clip;} ReportedVehicleDeath;','static const ReportedVehicleDeath REPORTED_VEHICLE_DEATH[]={']
for name,rel,n,fps in records:h.append('{"%s",{"%s",%d,0,%.8ff,-1}},'%(name,rel,n,fps))
h+=['};','#endif'];(R/'native/src/animation/reported_vehicle_death.h').write_text('\n'.join(h)+'\n')
# Source ladder prop, not a hand-drawn substitute.
e=next(e for e in pck.entries if e['path'].endswith('/Item/Ladder/Ladder.res'));props=A.parse_res(pck.read(e));_,_,rects,pags=man.resolve(props['animeFile']);skip=A.detect_fill_media(atlas,rects,pags);bb=A.slice_bbox(props,0,rects,pags,skip);ox,oy=math.floor(bb[0]),math.floor(bb[1]);cw,ch=math.ceil(bb[2])-ox,math.ceil(bb[3])-oy
im=A.raster_frame(props,atlas,0,rects,pags,ox,oy,cw,ch,skip_media=skip)
for p in [R/'assets-src/placed_ladder.png',assets/'placed_ladder.png']:im.save(p)
print('ladder',im.size,flush=True)
# Door, body and foreground hands are baked from the SAME timeline frames.
props,rects,pags,skip,_,bounds=D.source_canvas(pck,atlas,man,'ZombieNormal');shape=cell('ZombieNormalScreendoor');cs=clips(props)
normal_drop,normal_armor=A.layer_masks(props,'ZombieNormal')
bbox_drop=set(normal_drop)-set(normal_armor.values())
boxes=[A.slice_bbox(props,f,rects,pags,skip,drop_layers=bbox_drop) for f in range(int(props['frameMax']))]
boxes=[b for b in boxes if b[0]<1e17]
ox,oy=math.floor(min(b[0] for b in boxes)),math.floor(min(b[1] for b in boxes))
bounds=(ox,oy,math.ceil(max(b[2] for b in boxes))-ox,math.ceil(max(b[3] for b in boxes))-oy)
assert bounds[2:]==shape,(bounds,shape)

base_drop={1,2,3,4,15,16,21,22,23,24,25,26,27,28,29,30}
for clip in ['Walk1','Walk2','Eat']:
 frames=range(int(cs[clip][0]),int(cs[clip][1])+1)
 for suffix,only,drop in [('shield',None,base_drop),('armor_screendoor',{24},set()),('shield_front',({27,28,30} if clip=='Eat' else {25,26}),set())]:
  pages('zombies/screendoor/'+clip+'__'+suffix+'.png',[render(props,rects,pags,skip,drop,bounds,f,shape,only) for f in frames])
 print('shield',clip,flush=True)
# ThreePeater's BodyIdle contains stems. Composite its three HeadIdle nodes.
anime=out/'anime';anime.mkdir(exist_ok=True)
for name in ['ZombieNormal','ThreePeater']:
 dest=anime/name
 if not dest.exists():
  source=R/'work/anime_out'/name
  if source.exists():shutil.copytree(source,dest)
  else:
   entry=A.find_char_res(pck,name)
   if not entry or not A.export_character(pck,atlas,man,entry,str(anime),False):raise RuntimeError('missing source '+name)
C.ANIME_OUT=str(anime);original_load=C.load_strip
head_sets=[original_load('ThreePeater',C.load_manifest('ThreePeater'),'HeadIdle%d'%i)[0] for i in [1,2,3]]
merged=[]
for f in range(max(map(len,head_sets))):
 im=Image.new('RGBA',head_sets[0][0].size)
 for node in head_sets:im.alpha_composite(node[f%len(node)])
 merged.append(im)
def load_strip(folder,mp,key,sub='clips'):
 if folder=='ThreePeater' and sub=='clips':return merged,{'frames':len(merged)}
 return original_load(folder,mp,key,sub)
C.load_strip=load_strip
if not C.compose_one('ZombieNormalThreePeater',{'kind':'plant','base':'ZombieNormal','plant':'ThreePeater'}):raise RuntimeError('three-head composition failed')
m=json.loads((anime/'ZombieNormalThreePeater/manifest.json').read_text());shape=cell('ZombieNormalThreePeater')
for clip,rec in m['plant_head_strips'].items():
 n=rec['frames'];im=Image.open(anime/rec['strip']).convert('RGBA');w,h=m['cell_w'],m['cell_h']
 images=[im.crop((i*w,0,(i+1)*w,h)).resize(shape,getattr(Image,'Resampling',Image).LANCZOS) for i in range(n)]
 pages('zombies/ZombieNormalThreePeater/ZombieNormalThreePeater_'+clip+'__planthead.png',images)
print('three-head art complete',flush=True)
