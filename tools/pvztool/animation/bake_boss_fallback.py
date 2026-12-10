"""Create a resident high-resolution boss fallback from reviewed idle tiles."""
import argparse,re
from pathlib import Path
from PIL import Image
from pvztool.paths import ROOT

def main():
 p=argparse.ArgumentParser();p.add_argument('--source',type=Path,default=ROOT/'native/assets/game/zombies/BossHD');p.add_argument('--catalog',type=Path,default=ROOT/'native/src/battle/boss_hd_catalog.h');a=p.parse_args()
 for variant,x,y,w,h in re.findall(r'\{([01]),"Idle","body",\d+,(-?\d+),(-?\d+),(\d+),(\d+),',a.catalog.read_text()):
  name=['ZombieBoss','ZombieBossDave'][int(variant)];w=int(w);h=int(h);im=Image.new('RGBA',(w,h))
  for ty in range((h+511)//512):
   for tx in range((w+511)//512):
    tw=min(512,w-tx*512);th=min(512,h-ty*512)
    with Image.open(a.source/name/f'Idle_body_{tx}_{ty}__part000.png') as page:im.paste(page.crop((0,0,tw,th)),(tx*512,ty*512))
  im.save(a.source/name/'Fallback.png',optimize=True);print(name,im.size)
if __name__=='__main__':main()
