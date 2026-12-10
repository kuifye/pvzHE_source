"""Export the original SpikeMagic bitmap without modifying the projectile atlas."""
from pathlib import Path
import sys,re
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'tools'))
from pvztool.formats.pck_tool import Pck
from pvztool.formats.ctex_dump import decode_ctex
pck=Pck(str(R/'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'))
import math
from PIL import Image
import pvztool.animation.anime_extract as a
e=next(e for e in pck.entries if e['path'].endswith('/SpikeMagic/SpikeMagic.res'))
props=a.parse_res(pck.read(e));atlas=a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)));man=a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8','replace'))
_,_,rects,pages=man.resolve(props['animeFile']);skip=a.detect_fill_media(atlas,rects,pages)
n=int(props['frameMax']);bounds=[a.slice_bbox(props,f,rects,pages,skip) for f in range(n)];valid=[b for b in bounds if b[0]<1e17]
ox,oy=math.floor(min(b[0] for b in valid)),math.floor(min(b[1] for b in valid));cw=math.ceil(max(b[2] for b in valid))-ox;ch=math.ceil(max(b[3] for b in valid))-oy
cols=min(n,2048//cw);rows=(n+cols-1)//cols;out=Image.new('RGBA',(cols*cw,rows*ch))
for f in range(n):out.paste(a.raster_frame(props,atlas,f,rects,pages,ox,oy,cw,ch,skip_media=skip),((f%cols)*cw,(f//cols)*ch))
for dest in [R/'assets-src/projectile_spike_magic.png',R/'native/assets/game/projectile_spike_magic.png']:out.save(dest)
(R/'native/src/rendering/spike_magic_art.h').write_text('#ifndef SPIKE_MAGIC_ART_H\n#define SPIKE_MAGIC_ART_H\n#define SPIKE_MAGIC_FRAMES %du\n#define SPIKE_MAGIC_COLS %du\n#define SPIKE_MAGIC_W %du\n#define SPIKE_MAGIC_H %du\n#define SPIKE_MAGIC_FPS %.8ff\n#endif\n'%(n,cols,cw,ch,float(props.get('frameRate',12))))
print('Exported original SpikeMagic',n,'frames',out.size)
