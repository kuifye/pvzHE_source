"""Extract the original shop's static page-one images into a new directory."""
import argparse
from pathlib import Path
from PIL import Image
from ctex_dump import decode_ctex
from pvztool.animation import anime_extract as a
NAMES=('BGshop','BGshopCar','StoreSign','StoreHatchbackOpen','StorePriceTag','StoreMainMenuButton','StoreNextButton','StorePrevButton','PacketSlot','NutBandaging','PotReplacement','Pitchfork','PitchforkSun','SunCollect','CoinCollect','ShovelDiamond','MowerSun')
def main():
 p=argparse.ArgumentParser();p.add_argument('--pck',default=a.DEFAULT_PCK);p.add_argument('--out',type=Path,required=True);x=p.parse_args();x.out.mkdir(parents=True,exist_ok=False);pack=a.Pck(x.pck)
 for name in NAMES:
  found=[e for e in pack.entries if e['path'].split('/')[-1].startswith(name+'.png-') and e['path'].endswith('.ctex')]
  if len(found)!=1:raise ValueError('missing/ambiguous original: '+name)
  im,_=decode_ctex(pack.read(found[0]));im=im.convert('RGBA')
  # Same proportional downscale as 1280x720 -> PSV; cap extra VRAM.
  im=im.resize((max(1,round(im.width*.75)),max(1,round(im.height*.75))),Image.LANCZOS)
  im.save(x.out/(name+'.png'));print(name,im.size)
if __name__=='__main__':main()
