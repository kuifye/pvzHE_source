"""Pack baked four-frame PNG pages into trimmed 2D atlas pages, offline.

Experimental output is isolated: this does not change the game data pack or
runtime. Coordinates preserve each original frame's canvas and crop offset.
"""
import argparse
import json
import struct
import zlib
from pathlib import Path
from PIL import Image, ImageChops
from pvztool.animation.audit_paged_assets import entries

MAX_SIDE=2048
DEFAULT_SIDE=1024
GUTTER=1

def pack_clip(assets, path, count, output, size=DEFAULT_SIDE):
    if not (1 <= size <= MAX_SIDE): raise ValueError('invalid atlas size')
    if output.exists(): raise FileExistsError(output)
    source=assets/path
    pages=[]
    records=[]
    atlas=None
    x=y=row_h=0
    cell=None
    source_images=[]
    def new_page():
        nonlocal atlas,x,y,row_h
        atlas=Image.new('RGBA',(size,size),(0,0,0,0))
        pages.append(atlas)
        x=y=row_h=0
    for first in range(0,count,4):
        page=source.with_name(source.stem+f'__part{first//4:03}.png')
        with Image.open(page) as img:
            img=img.convert('RGBA')
            n=min(4,count-first)
            if img.width%n: raise ValueError(f'{page}: invalid width')
            fw=img.width//n
            if cell is None: cell=(fw,img.height)
            if cell!=(fw,img.height): raise ValueError(f'{page}: frame canvas changed')
            for local in range(n): source_images.append(img.crop((local*fw,0,(local+1)*fw,img.height)))
    for frame in source_images:
        bbox=frame.getchannel('A').getbbox()
        if bbox is None:
            records.append({'atlas':-1,'x':0,'y':0,'w':0,'h':0,'offset_x':0,'offset_y':0})
            continue
        left,top,right,bottom=bbox
        w,h=right-left,bottom-top
        if w+2*GUTTER>size or h+2*GUTTER>size: raise ValueError(f'{path}: frame exceeds atlas size')
        if atlas is None: new_page()
        if x+w+2*GUTTER>size: x=0; y+=row_h; row_h=0
        if y+h+2*GUTTER>size: new_page()
        px,py=x+GUTTER,y+GUTTER
        # Preserve source pixels immediately outside the crop in the gutter.
        # Bilinear sampling at a crop edge may read them, including the RGB
        # channels of transparent pixels. Clamp only at the original canvas edge.
        expanded=Image.new('RGBA',(w+2,h+2))
        expanded.paste(frame.crop(bbox),(1,1))
        sx0=max(left-1,0); sx1=min(right,frame.width-1)
        sy0=max(top-1,0); sy1=min(bottom,frame.height-1)
        expanded.paste(frame.crop((left,sy0,right,sy0+1)),(1,0))
        expanded.paste(frame.crop((left,sy1,right,sy1+1)),(1,h+1))
        expanded.paste(frame.crop((sx0,top,sx0+1,bottom)),(0,1))
        expanded.paste(frame.crop((sx1,top,sx1+1,bottom)),(w+1,1))
        for dx,sx in ((0,sx0),(w+1,sx1)):
            for dy,sy in ((0,sy0),(h+1,sy1)):
                expanded.putpixel((dx,dy),frame.getpixel((sx,sy)))
        atlas.paste(expanded,(px-GUTTER,py-GUTTER))
        records.append({'atlas':len(pages)-1,'x':px,'y':py,'w':w,'h':h,'offset_x':left,'offset_y':top})
        x+=w+2*GUTTER
        row_h=max(row_h,h+2*GUTTER)
    # Compare the visible result on transparent black, including every alpha.
    for original, item in zip(source_images,records):
        reconstructed=Image.new('RGBA',cell,(0,0,0,0))
        if item['atlas']>=0:
            rect=(item['x'],item['y'],item['x']+item['w'],item['y']+item['h'])
            reconstructed.paste(pages[item['atlas']].crop(rect),(item['offset_x'],item['offset_y']))
        if ImageChops.difference(original.getchannel('A'),reconstructed.getchannel('A')).getbbox():
            raise ValueError(f'{path}: alpha verification failed')
        for background in ((0,0,0,255),(255,255,255,255)):
            a=Image.alpha_composite(Image.new('RGBA',cell,background),original)
            b=Image.alpha_composite(Image.new('RGBA',cell,background),reconstructed)
            if ImageChops.difference(a.convert('RGB'),b.convert('RGB')).getbbox(): raise ValueError(f'{path}: pixel verification failed')
    output.mkdir(parents=True,exist_ok=False)
    for i,page in enumerate(pages): page.save(output/f'atlas_{i:03}.png',compress_level=3)
    metadata={'source':path,'frame_canvas':list(cell),'atlas_size':size,'frames':records}
    (output/'frames.json').write_text(json.dumps(metadata,indent=2),encoding='utf-8')
    binary=bytearray(struct.pack('<4sHHHHH',b'PVA2',len(records),cell[0],cell[1],size,len(pages)))
    for i in range(len(pages)):
        binary.extend(struct.pack('<I',zlib.crc32((output/f'atlas_{i:03}.png').read_bytes())))
    for item in records:
        binary.extend(struct.pack('<hhhhhhh',*(item[k] for k in ('atlas','x','y','w','h','offset_x','offset_y'))))
    (output/'frames.bin').write_bytes(binary)
    return len(pages),len(records)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--assets',type=Path,required=True)
    p.add_argument('--clip',required=True,help='Catalog path such as zombies/ZombieNormal/ZombieNormal_Walk1.png')
    p.add_argument('--out',type=Path,required=True,help='New output directory')
    p.add_argument('--size',type=int,default=DEFAULT_SIDE)
    args=p.parse_args()
    catalog=entries()
    if args.clip not in catalog: p.error('clip is not in the current catalog')
    if args.out.resolve()==args.assets.resolve() or args.assets.resolve() in args.out.resolve().parents:
        p.error('output must be outside source assets')
    pages,frames=pack_clip(args.assets,args.clip,catalog[args.clip],args.out,args.size)
    print(f'{frames} frames -> {pages} atlases; {args.out}')

if __name__=='__main__': main()
