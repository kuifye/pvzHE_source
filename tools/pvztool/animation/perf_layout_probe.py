"""Isolated, pixel-verified layout experiment; never changes production assets or C tables."""
from pathlib import Path
import argparse,io,json,struct,zlib,hashlib
from PIL import Image
from pvztool.sprite_pack import MAGIC,ENTRY,path_hash
SAMPLES={
 'normal_walk':'assets/game/zombies/ZombieNormal/ZombieNormal_Walk1__part000.png',
 'cone_walk_stage0':'assets/game/zombies/ZombieNormal/ZombieNormal_Walk1__armor_cone_stage0__part000.png',
 'sunpea_idle':'assets/game/plants_anim/SunPeashooter/Idle__part000.png',
 'sunpea_fire':'assets/game/plants_anim/SunPeashooter/Fire__part000.png',
}
def aligned(n):return (n+262143)//262144*262144
def gpu_bytes(w,h,indexed):
 pixels=((w+7)&~7)*h
 return aligned(pixels)+262144 if indexed else aligned(pixels*4)
def normalized(im):
 im=im.convert('RGBA');raw=bytearray(im.tobytes())
 for i in range(0,len(raw),4):
  if not raw[i+3]:raw[i:i+3]=b'\0\0\0'
 return Image.frombytes('RGBA',im.size,bytes(raw))
def experiment(pack,out):
 pack=Path(pack).resolve();out=Path(out).resolve()
 if out.exists() and any(out.iterdir()):raise FileExistsError('Output must be new or empty: '+str(out))
 out.mkdir(parents=True,exist_ok=True)
 with pack.open('rb') as f:
  magic,n,crc=struct.unpack('<8sII',f.read(16));assert magic==MAGIC
  table=f.read(n*ENTRY.size);assert zlib.crc32(table)==crc
  entries={r[0]:r for r in ENTRY.iter_unpack(table)};report={}
  for label,path in SAMPLES.items():
   row=entries[path_hash(path)];f.seek(row[1]);data=f.read(row[2]);assert zlib.crc32(data)==row[-1]
   image=Image.open(io.BytesIO(data));image.load();assert image.width%4==0
   original=normalized(image);fw=original.width//4;fh=original.height;frames=[]
   for frame in range(4):
    full=original.crop((frame*fw,0,(frame+1)*fw,fh));box=full.getbbox() or (0,0,1,1)
    frames.append((full.crop(box),box,full))
   # Ordered shelf packing with 2px transparent gutters. No layer reordering.
   best=None
   for width in [64,128,256,512,1024,2048]:
    if any(im.width+4>width for im,_,_ in frames):continue
    x=y=rh=0;positions=[]
    for im,_,_ in frames:
     if x+im.width+4>width:x=0;y+=rh;rh=0
     positions.append((x+2,y+2));x+=im.width+4;rh=max(rh,im.height+4)
    height=y+rh
    if height>2048:continue
    candidate=(gpu_bytes(width,height,False),width*height,width,height,positions)
    if best is None or candidate[:2]<best[:2]:best=candidate
   assert best is not None
   _,_,w,h,positions=best;atlas=Image.new('RGBA',(w,h));metadata=[]
   for frame,((cropped,box,full),(x,y)) in enumerate(zip(frames,positions)):
    atlas.paste(cropped,(x,y));restored=Image.new('RGBA',(fw,fh));restored.paste(cropped,box[:2]);assert restored.tobytes()==full.tobytes()
    metadata.append({'frame':frame,'rect':[x,y,cropped.width,cropped.height],'original_offset':list(box[:2]),'original_size':[fw,fh]})
   target=out/(label+'-cropped.png');atlas.save(target)
   p8=image.mode=='P' and image.width*image.height>=262144
   report[label]={'source':path,'source_sha256':hashlib.sha256(data).hexdigest(),'frames':metadata,
    'A_current_png':{'size':list(original.size),'png_bytes':len(data),'rgba_cdram_estimate':gpu_bytes(*original.size,False)},
    'B_cropped_atlas':{'size':list(atlas.size),'png_bytes':target.stat().st_size,'rgba_cdram_estimate':gpu_bytes(w,h,False),'pixels_verified':True},
    'C_existing_P8_policy':{'p8_selected':p8,'cdram_estimate':gpu_bytes(*original.size,p8)},
    'notes':'Cone layer shares the normal body; do not duplicate body. Allocation estimates include 256KiB blocks and separate palette; no device timing measured.'}
 report={'runtime_changed':False,'device_verified':False,'samples':report}
 (out/'layout-report.json').write_text(json.dumps(report,indent=2))
 return report

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--pack',type=Path,required=True);p.add_argument('--output',type=Path,required=True);args=p.parse_args()
 result=experiment(args.pack,args.output)
 for name,r in result['samples'].items():print(name,'A_RGBA',r['A_current_png']['rgba_cdram_estimate'],'B_crop_RGBA',r['B_cropped_atlas']['rgba_cdram_estimate'],'C_existing',r['C_existing_P8_policy']['cdram_estimate'])
if __name__=='__main__':main()
