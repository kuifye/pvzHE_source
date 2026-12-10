from pathlib import Path
from PIL import Image,ImageDraw
import json
R=Path('/mnt/nas/project/pvzHE_psv');root=R/'native/assets/game/zombies';out=Image.new('RGBA',(940,340),(87,100,90,255));d=ImageDraw.Draw(out)
def frame(stem,n,f):
 page=Image.open(root/(stem+'__part%03d.png'%(f//4))).convert('RGBA');count=min(4,n-(f//4)*4);w=page.width//count;return page.crop(((f%4)*w,0,(f%4+1)*w,page.height))
for i,f in enumerate([0,23,46]):
 layers=[frame('screendoor/Walk1__'+k,47,f) for k in ['shield','armor_screendoor','shield_front']]
 im=layers[0]
 for layer in layers[1:]:im=Image.alpha_composite(im,layer)
 out.alpha_composite(im,(i*200,35));d.text((i*200+5,10),'Door Walk frame '+str(f),fill='white')
im=frame('duckrider/Walk',47,0);out.alpha_composite(im,(650,30));d.text((650,10),'DuckRider: front restored',fill='white')
# Validate every exported cell, page/frame total, all shield layers, plus Sea's Idle size.
for stem,n in [('duckrider/Walk',47),('duckrider/Swim',33),('seashroom/Fire',14)]+[("screendoor/"+c+'__'+k,n) for c,n in [('Walk1',47),('Walk2',47),('Eat',40)] for k in ['shield','armor_screendoor','shield_front']]:
 for f in range(n):
  im=frame(stem,n,f)
  assert im.width*4<=2048 and im.height<=2048
  if stem.startswith('screendoor'):assert im.size==(199,178)
  if stem.startswith('duckrider'):assert im.size==(228,287)
  assert im.getbbox(),(stem,f)
sea=frame('seashroom/Fire',14,0);idle=Image.open(R/'native/assets/game/plants_anim/SeaShroom/Idle__part000.png');assert sea.size==(idle.width//4,idle.height)
path=R/'work/render-regressions-20261121/contact.png';out.save(path)
print('PASS all target frame pages: geometry, frame totals, non-empty layers; Sea Fire matches Idle canvas')
