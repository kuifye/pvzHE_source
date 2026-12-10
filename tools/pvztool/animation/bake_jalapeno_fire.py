"""Bake the original Flame|Done effect clips to paged PSV textures."""
import argparse,json,math
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a

SOURCES={"Fire":"Asset/Anime/Effect/Fire/Base/Fire.res",
         "IceFire":"Asset/Anime/Effect/Fire/Ice/IceFire.res",
         "PurifyFire":"Asset/Anime/Effect/Fire/Purify/PurifyFire.res"}

def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument("--pck",default=a.DEFAULT_PCK)
 parser.add_argument("--out",type=Path,required=True)
 parser.add_argument("--scale",type=float,default=544.0/600.0)
 args=parser.parse_args();args.out.mkdir(parents=True,exist_ok=False)
 pck=a.Pck(str(args.pck));atlas=a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
 manifest=a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode("utf-8","replace"));catalog=[]
 for name,path in SOURCES.items():
  e=next(e for e in pck.entries if e["path"].endswith(path));props=a.parse_res(pck.read(e))
  clips=a.get_clips(props);frames=[i for clip in ("Flame","Done") for i in range(clips[clip][0],clips[clip][1]+1)]
  _,_,rects,pages=manifest.resolve(props["animeFile"]);skip=a.detect_fill_media(atlas,rects,pages)
  boxes=[a.slice_bbox(props,f,rects,pages,skip) for f in frames];boxes=[b for b in boxes if b[0]<1e17]
  ox=math.floor(min(b[0] for b in boxes))-1;oy=math.floor(min(b[1] for b in boxes))-1
  width=math.ceil(max(b[2] for b in boxes))-ox+1;height=math.ceil(max(b[3] for b in boxes))-oy+1
  cell=(max(1,round(width*args.scale)),max(1,round(height*args.scale)))
  if cell[0]*4>2048 or cell[1]>2048:raise ValueError("page exceeds PSV texture limit")
  dest=args.out/name;dest.mkdir()
  for first in range(0,len(frames),4):
   group=[]
   for f in frames[first:first+4]:
    im=a.raster_frame(props,atlas,f,rects,pages,ox,oy,width,height,skip)
    if im.size!=cell:im=im.resize(cell,Image.Resampling.LANCZOS)
    group.append(im)
   a.make_strip(group).save(dest/(name+"__part%03d.png"%(first//4)))
  catalog.append({"name":name,"source":path,"source_bounds":[ox,oy,width,height],"cell":list(cell),"frames":len(frames),"fps":props["frameRate"],"clips":["Flame","Done"]})
  print(name,len(frames),cell,flush=True)
 (args.out/"manifest.json").write_text(json.dumps(catalog,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
if __name__=="__main__":main()
