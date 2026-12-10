"""Export only the original dropped duck tube; never regenerate authored tables."""
from pathlib import Path
import sys,json
from PIL import Image
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'tools'))
from pvztool.formats.pck_tool import Pck
from pvztool.animation.anime_extract import Atlas,GlobalAtlasManifest,find_char_res,export_character,DEFAULT_ATLAS,DEFAULT_MANIFEST
pck=Pck(str(R/'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'))
atlas=Atlas(pck.read(pck.find(DEFAULT_ATLAS)));manifest=GlobalAtlasManifest(pck.read(pck.find(DEFAULT_MANIFEST)).decode('utf-8','replace'))
out=R/'work/duck-ring-original';out.mkdir(parents=True,exist_ok=True)
import math
import pvztool.animation.anime_extract as a
props=a.parse_res(pck.read(find_char_res(pck,'ZombieDuckytube')))
_,_,rects,pages=manifest.resolve(props['animeFile'])
skip=a.detect_fill_media(atlas,rects,pages)
# Generic zombie baking removes waterline layers; this standalone prop IS
# those layers, so intentionally retain both original duck-tube layers.
bounds=a.slice_bbox(props,0,rects,pages,skip)
ox,oy=math.floor(bounds[0]),math.floor(bounds[1]);cw,ch=math.ceil(bounds[2])-ox,math.ceil(bounds[3])-oy
im=a.raster_frame(props,atlas,0,rects,pages,ox,oy,cw,ch,skip_media=skip)
box=im.getbbox()
if not box:raise RuntimeError('empty original tube')
im=im.crop(box)
for dest in [R/'assets-src/duckytube.png',R/'native/assets/game/duckytube.png']:
 dest.parent.mkdir(parents=True,exist_ok=True);im.save(dest)
print('Exported original duck tube:',im.size)
