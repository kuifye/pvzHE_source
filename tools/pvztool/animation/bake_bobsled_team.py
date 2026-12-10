"""Bake the missing normal bobsled team from its original scene composition.
No sprite index table is generated or rewritten; output remains isolated.
"""
from pathlib import Path
import argparse,json,math
from PIL import Image
from pvztool.paths import ROOT,default_pck
from pvztool.animation import anime_extract as a
from pvztool.animation.rebake_plant_giants import scene_nodes

def build(root,out,pck_path):
 if out.resolve()==(root/'native/assets/game').resolve() or (root/'native/assets/game').resolve() in out.resolve().parents:raise ValueError('Use isolated output')
 p=a.Pck(str(pck_path));atlas=a.Atlas(p.read(p.find(a.DEFAULT_ATLAS)));man=a.GlobalAtlasManifest(p.read(p.find(a.DEFAULT_MANIFEST)).decode())
 def source(name):
  props=a.parse_res(p.read(a.find_char_res(p,name)));_,_,rects,pages=man.resolve(props['animeFile']);skip=a.detect_fill_media(atlas,rects,pages)|a.ground_reference_media_ids(props);return props,rects,pages,skip
 vehicle=source('ZombieBobsledVehicle');member=source('ZombieBobsledMember')
 scene=next(e for e in p.entries if '/gameplay/' in e['path'] and e['path'].endswith('/ZombieBobsledTeam.scn'));nodes=scene_nodes(p.read(scene))
 crew=sorted([(int(d.get('z_index',0)),d['position']) for key,d in nodes if key.startswith('PushCrew')])
 assert len(crew)==4
 clips=a.get_clips(member[0]);lo,hi=clips['Push'];n=hi-lo+1;mlayers={str(k).strip('"'):int(v) for k,v in member[0]['layerDictionary']['__dict__'].items()}
 hidden={v for key,v in mlayers.items() if key.startswith('_') or key.endswith('handeating') or key.endswith('lowereating')}
 parts=[(vehicle,0,(-158,-104),set())]+[(member,lo,(pos[0]-40,pos[1]-80),hidden) for z,pos in crew]
 boxes=[]
 for src,frame,(dx,dy),drop in parts:
  for f in range(lo,hi+1) if src is member else [0,3]:
   b=a.slice_bbox(src[0],f,src[1],src[2],src[3],drop_layers=drop);boxes.append((b[0]+dx,b[1]+dy,b[2]+dx,b[3]+dy))
 ox=math.floor(min(b[0] for b in boxes));oy=math.floor(min(b[1] for b in boxes));w=math.ceil(max(b[2] for b in boxes))-ox;h=math.ceil(max(b[3] for b in boxes))-oy
 assert 0<w<=512 and 0<h<=512,(w,h)
 def render(src,frame,offset,drop):return a.raster_frame(src[0],atlas,frame,src[1],src[2],ox,oy,w,h,src[3],drop_layers=drop,stage_transform=(1,0,0,1,*offset))
 def pose(i,broken=False):
  im=Image.new('RGBA',(w,h))
  if not broken:
   for z,pos in crew:
    if z<0:im.alpha_composite(render(member,lo+i%n,(pos[0]-40,pos[1]-80),hidden))
  im.alpha_composite(render(vehicle,3 if broken else 0,(-158,-104),set()))
  if not broken:
   for z,pos in crew:
    if z>=0:im.alpha_composite(render(member,lo+i%n,(pos[0]-40,pos[1]-80),hidden))
  return im
 dest=out/'zombies/bobsledteam';dest.mkdir(parents=True,exist_ok=True)
 for name,ims in [('Drive',[pose(i) for i in range(n)]),('Broken',[pose(0,True)])]:
  a.make_strip(ims).save(dest/(name+'.png'))
  for start in range(0,len(ims),4):a.make_strip(ims[start:start+4]).save(dest/(name+'__part%03d.png'%(start//4)))
 report={'source_scene':scene['path'],'crew':crew,'canvas':[ox,oy,w,h],'frames':n,'ref_cx':-ox,'foot_y':-oy,'world_h':140,'ref_h':h,'fps':float(member[0].get('frameRate',12))};(out/'bobsledteam.json').write_text(json.dumps(report,indent=2));print(report,flush=True)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,default=ROOT);p.add_argument('--out',required=True,type=Path);p.add_argument('--pck',default=default_pck());v=p.parse_args();v.out.mkdir(parents=True,exist_ok=True);build(v.root,v.out,v.pck)
if __name__=='__main__':main()
