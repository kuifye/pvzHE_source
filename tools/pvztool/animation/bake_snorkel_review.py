"""Page original Snorkel clips on their authored canvas; never rewrite indexes."""
from pathlib import Path
import argparse,json,shutil,statistics
from PIL import Image
FAMILIES=("ZombieSnorkle","ZombieSnorkleTanglekelp","ZombieSnorkleDoomTanglekelp")
def build(source,out):
 source=source.resolve();out=out.resolve()
 if out==source or source in out.parents:raise ValueError("Output must be isolated")
 report=[]
 for name in FAMILIES:
  m=json.loads((source/name/"manifest.json").read_text());w,h=m["cell_w"],m["cell_h"]
  target=out/"zombies/snorkel";target.mkdir(parents=True,exist_ok=True)
  bottoms=[]
  for clip,meta in m["clips"].items():
   src=source/Path(meta["strip"].replace("\\","/"));n=meta["frames"]
   with Image.open(src) as im:
    im=im.convert("RGBA")
    if im.size!=(w*n,h):raise ValueError(f"Non-integral authored cells: {src}")
    shutil.copy2(src,target/src.name)
    for start in range(0,n,4):im.crop((start*w,0,min(n,start+4)*w,h)).save(target/(src.stem+f"__part{start//4:03d}.png"))
    if clip=="Swim":
     for i in range(n):
      box=im.crop((i*w,0,(i+1)*w,h)).getbbox()
      if box:bottoms.append(box[3])
  report.append(dict(folder=name,cell=[w,h],surface_y=statistics.median(bottoms),swim=m["clips"]["Swim"]))
 (out/"snorkel-review.json").write_text(json.dumps(report,ensure_ascii=False,indent=2)+"\n")
 return report
if __name__=="__main__":
 p=argparse.ArgumentParser(description=__doc__);p.add_argument("--source",type=Path,required=True);p.add_argument("--output",type=Path,required=True);a=p.parse_args();print(json.dumps(build(a.source,a.output),indent=2))
