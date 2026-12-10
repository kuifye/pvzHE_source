"""Extract CherryBombExplosion textures into a new isolated directory."""
import argparse,json
from pathlib import Path
from pvztool.animation import anime_extract as a
from pvztool.formats.ctex_dump import decode_ctex

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pck",default=a.DEFAULT_PCK)
    parser.add_argument("--out",type=Path,required=True)
    args=parser.parse_args();args.out.mkdir(parents=True,exist_ok=False)
    pck=a.Pck(str(args.pck));rows=[]
    for name in ("ExplosionCloud","ExplosionPowie","ExplosionPowiePea","SunBoomExplosionPowie","ImitaterClouds","ImitaterPuffs",
                 "DoomShroomExplosionBase","DoomShroomExplosionStem","DoomShroomExplosionTop","Doom",
                 "DoomShroomF_Explosion_Base","DoomShroomF_Explosion_Stem","DoomShroomF_Explosion_Top",
                 "DoomShroomGaExplosionBase","DoomShroomGaExplosionStem","DoomShroomGaExplosionTop",
                 "HypnoDoomShroom_Explosion_Base","HypnoDoomShroom_Explosion_Stem","HypnoDoomShroom_Explosion_Top","HypnoDoom",
                 "TabooDoomShroomExplosionBase","TabooDoomShroomExplosionStem","TabooDoomShroomExplosionTop"):
        found=[e for e in pck.entries if ("/"+name+".png-") in e["path"] and e["path"].endswith(".ctex")]
        if len(found)!=1: raise ValueError(name+": expected exactly one texture")
        im,meta=decode_ctex(pck.read(found[0]));im.convert("RGBA").save(args.out/(name+".png"))
        rows.append({"name":name,"source":found[0]["path"],"size":list(im.size)})
    (args.out/"manifest.json").write_text(json.dumps(rows,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
if __name__=="__main__":main()
