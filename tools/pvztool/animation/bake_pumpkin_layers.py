"""Bake original pumpkin front/back layers to an isolated output directory."""
import argparse, json, math
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.animation.rebake_plant_giants import scene_nodes

NAMES=("Pumpkin", "PumpkinFort", "PumpkinFire", "PumpkinFireIce", "PumpkinSun", "CatPumpkin")
# 默认只有 CatPumpkin 带 Fire 片段；其它壳（如 v123 的 PumpkinPea）用 --fire 追加。
FIRE_DEFAULT=("CatPumpkin",)

def hidden(props, node):
    layers=props["layerDictionary"]; layers=layers.get("__dict__",layers)
    layers={str(k).strip(chr(34)):int(v) for k,v in layers.items()}
    result={layers[k.split("/",2)[-1]] for k,v in node.items()
            if k.startswith("Animation/LayerVisible/") and not v and k.split("/",2)[-1] in layers}
    result.update(i for i,visible in enumerate(node.get("layerVisible",[])) if not visible)
    return result

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pck",default=a.DEFAULT_PCK)
    parser.add_argument("--out",type=Path,required=True)
    parser.add_argument("--scale",type=float,default=544.0/600.0)
    parser.add_argument("--names",default=",".join(NAMES),
                        help="要烘焙的角色名，逗号分隔（默认全部 6 个壳）")
    parser.add_argument("--fire",default=",".join(FIRE_DEFAULT),
                        help="额外烘 Fire 前后层的角色，逗号分隔（默认只有 CatPumpkin）")
    args=parser.parse_args(); args.out.mkdir(parents=True,exist_ok=False)
    names=[x.strip() for x in args.names.split(",") if x.strip()]
    fire_names={x.strip() for x in args.fire.split(",") if x.strip()}
    pck=a.Pck(str(args.pck)); atlas=a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest=a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode("utf-8","replace"))
    catalog=[]
    for name in names:
        scene=next(e for e in pck.entries if "/gameplay/Asset/Anime/Character/Plant/" in e["path"] and e["path"].endswith("/"+name+".scn"))
        props=a.parse_res(pck.read(a.find_char_res(pck,name))); clips=a.get_clips(props)
        sprites=[(n,d) for n,d in scene_nodes(pck.read(scene)) if "flashAnimeData" in d]
        root=next(d for n,d in sprites if n==name); back=next(d for n,d in sprites if n=="Back")
        if root["flashAnimeData"]!=back["flashAnimeData"]: raise ValueError(name+": unrelated back resource")
        masks=(hidden(props,back),hidden(props,root))
        selected=[("Idle",*clips["Idle"])]
        if name in fire_names and "Fire" in clips: selected.append(("Fire",*clips["Fire"]))
        _,_,rects,pages=manifest.resolve(props["animeFile"]); skip=a.detect_fill_media(atlas,rects,pages)
        boxes=[a.slice_bbox(props,f,rects,pages,skip,drop_layers=mask)
               for _,lo,hi in selected for f in range(lo,hi+1) for mask in masks]
        boxes=[b for b in boxes if b[0]<1e17]
        if not boxes: raise ValueError(name+": empty")
        ox=math.floor(min(b[0] for b in boxes))-1; oy=math.floor(min(b[1] for b in boxes))-1
        w=math.ceil(max(b[2] for b in boxes))-ox+1; h=math.ceil(max(b[3] for b in boxes))-oy+1
        cell=(max(1,round(w*args.scale)),max(1,round(h*args.scale)))
        dst=args.out/"plants_anim"/name;dst.mkdir(parents=True)
        for clip,lo,hi in selected:
            for suffix,mask in (("Back",masks[0]),("",masks[1])):
                for first in range(lo,hi+1,4):
                    frames=[]
                    for f in range(first,min(first+4,hi+1)):
                        im=a.raster_frame(props,atlas,f,rects,pages,ox,oy,w,h,skip,drop_layers=mask)
                        if im.size!=cell: im=im.resize(cell,Image.Resampling.LANCZOS)
                        frames.append(im)
                    a.make_strip(frames).save(dst/(clip+suffix+"__part%03d.png"%((first-lo)//4)))
        catalog.append({"character":name,"source_bounds":[ox,oy,w,h],"cell":list(cell),
                        "clips":[{"clip":c,"frames":hi-lo+1} for c,lo,hi in selected],
                        "scene":scene["path"]})
        print(name,cell,flush=True)
    (args.out/"catalog.json").write_text(json.dumps(catalog,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
if __name__=="__main__":main()
