"""Bake supported multi-node plant idle animations into isolated PNG pages.

Output is always a new directory; this command never updates game assets or C
catalogues. Unsupported relationships are reported in pending.json.
"""
import argparse
import json
import math
import os
import re
from pathlib import Path
from PIL import Image
from pvztool.animation import anime_extract as a
from pvztool.animation import plant_char_alias
from pvztool.animation.follow_layer import follow_pose, child_transform
from pvztool.animation.rebake_plant_giants import scene_nodes
from pvztool.animation.component_audit import unpack_dict
from pvztool.formats import godot_res4


def source_time_scales(pck, plant, root_node):
    """读原作动画组件的播放倍率，只写进 catalog 的新字段。

    idle = 场景根节点 timeScale（BodyIdle）
    fire = FireComponentDefinition.fireAnimeTimeScale（HeadFire）

    这两个是「播放指令」，不是植物参数：catalog 的 fps 仍写源帧率，
    由 gen_plant_anim_timing.py 生成的倍率表在运行时换算播放速度。
    读不到时返回 1.0，绝不猜测。
    """
    idle_scale = float(root_node.get("timeScale") or 1.0)
    fire_scale = 1.0
    for entry in pck.entries:
        stem = os.path.basename(entry["path"])
        if not stem.endswith(".res"):
            continue
        if not (stem.startswith(plant) or stem.startswith("TowerDefense" + plant)
                or stem.startswith(plant[5:])):
            continue
        try:
            pr = godot_res4.Parser(pck.read(entry))
            pr.open()
            found = False
            for _, _, props in pr.read_all():
                v = props.get("fireAnimeTimeScale")
                if v is not None:
                    fire_scale = float(v)
                    found = True
                    break
            if found:
                break
        except Exception:
            continue
    return idle_scale, fire_scale


def hidden_layers(props, node):
    layers = props["layerDictionary"]
    layers = layers.get("__dict__", layers)
    layers = {str(k).strip(chr(34)): int(v) for k, v in layers.items()}
    hidden = {layers[k.split("/", 2)[-1]] for k, v in node.items()
              if k.startswith("Animation/LayerVisible/") and not v
              and k.split("/", 2)[-1] in layers}
    hidden.update(i for i,visible in enumerate(node.get("layerVisible",[])) if not visible)
    return hidden


def bake_one(pck, atlas, manifest, plant, scene, output, target_scale=0.0):
    name = plant[5:]
    props = a.parse_res(pck.read(a.find_char_res(pck, plant_char_alias.resolve(name))))
    clips = a.get_clips(props)
    nodes = scene_nodes(pck.read(scene))
    sprites = [(n, d) for n, d in nodes if "flashAnimeData" in d]
    if len(sprites) < 2:
        raise ValueError("not a multi-sprite scene")
    root = sprites[0][1]
    idle_scale, fire_scale = source_time_scales(pck, plant, root)
    root_clip = root.get("Animation/Clip") or root.get("clip") or ("BodyIdle" if "BodyIdle" in clips else "Idle")
    if root_clip not in clips:
        raise ValueError("missing root idle clip")
    lo, hi = clips[root_clip]; count = hi-lo+1
    children = []
    child_counts = {}
    for child_name, node in sprites[1:]:
        if node.get("flashAnimeData") != root.get("flashAnimeData"):
            raise ValueError("child uses another animation resource: " + child_name)
        clip = node.get("Animation/Clip") or node.get("clip") or ("HeadIdle" if "followParentSpriteLayerId" in node else "Idle")
        if clip not in clips:
            # 节点写死了别的片段名（Head1 / HeadRight），但素材里只有
            # HeadIdle / Idle 这类通用待机片段 —— 回退到存在的那个，
            # 而不是直接判 pending（原作运行时也是按默认待机播）。
            for alt in ("HeadIdle", "Idle", "BodyIdle"):
                if alt in clips:
                    clip = alt
                    break
        if clip not in clips:
            raise ValueError("missing child idle clip: " + child_name)
        c0, c1 = clips[clip]
        # v324c：子节点循环长度与根不一致不再整株判 pending。
        # ThreePeaterZ 的 HeadIdle1 是 24 帧、BodyIdle/HeadIdle2/3 是 25 帧，
        # 原作运行时也是各自循环；合成时按**各自**帧数取模即可（见 child_counts）。
        child_counts[c0] = c1 - c0 + 1
        follow = node.get("followParentSpriteLayerId")
        insert = node.get("insertLayerId", -1)
        behind = bool(node.get("show_behind_parent")) or node.get("z_index", 0) < 0
        if follow is None and not behind:
            raise ValueError("unsupported child positioning: " + child_name)
        if follow is not None and (node.get("parentSprite", {}).get("names") != [".."] or insert != follow):
            raise ValueError("unsupported attachment: " + child_name)
        children.append((child_name, node, c0, follow, insert, behind, hidden_layers(props,node)))
    _, _, rects, pages = manifest.resolve(props["animeFile"])
    skip = a.detect_fill_media(atlas,rects,pages)
    root_hidden = hidden_layers(props,root)
    # Generous fixed stage; reject if painted content reaches its edge.
    ox=oy=-256; width=height=512
    # Admit one unambiguous action clip and align it with its first fire event.
    # Multiple independently firing heads require runtime state not yet exposed.
    attack = None
    if len([c for c in children if not c[5]]) <= 1:
        possibilities=[]
        for clip_name, (start, end) in clips.items():
            if "fire" not in clip_name.lower(): continue
            ev=[]
            for f in range(start,end+1):
                if f >= len(props.get("events", [])): continue
                for val in props["events"][f] or []:
                    if str(unpack_dict(val).get("Command","")).lower()=="fire": ev.append(f-start)
            if ev: possibilities.append((clip_name,start,end,ev[0]))
        if len(possibilities)==1: attack=possibilities[0]
    # 原始三线射手 FireComponent 使用一个主头和两个 splice 头。
    # 三条头部片段均为 13 帧；按同一时钟采样，主头第 6 帧发射。
    sync_heads = None
    sync_speed = 2.0
    if name in ("ThreePeater", "ThreePeaterG"):
        sync_heads = {"Head1": "HeadFire1", "Head2": "HeadFire2", "Head3": "HeadFire3"}
        if {c[0] for c in children} != set(sync_heads):
            raise ValueError("unexpected ThreePeaterG head nodes")
        if any(key not in clips or clips[key][1]-clips[key][0]+1 != 13 for key in sync_heads.values()):
            raise ValueError("unexpected ThreePeaterG fire clips")
        start,end=clips["HeadFire1"]
        ev=[f-start for f in range(start,end+1) for value in (props.get("events",[])[f] or [])
            if str(unpack_dict(value).get("Command","")).lower()=="fire"]
        if ev != [6]: raise ValueError("unexpected ThreePeaterG fire event")
        attack=("HeadFire1",start,end,ev[0])
    elif name == "ThreePeaterZ":
        # 僵尸三线射手（Chapter8）：三个头各自一条 HeadFire。主头 HeadFire1
        # 是 14 帧、第 7 帧发弹；HeadFire2/3 是 13 帧、第 6 帧。三条同拍，
        # 以最长的主头当 Fire 条长度，短的两条由 min(start+i,end) 停在末帧。
        sync_heads = {"Head1": "HeadFire1", "Head2": "HeadFire2", "Head3": "HeadFire3"}
        if {c[0] for c in children} != set(sync_heads):
            raise ValueError("unexpected ThreePeaterZ head nodes")
        if any(key not in clips for key in sync_heads.values()):
            raise ValueError("missing ThreePeaterZ fire clips")
        start, end = clips["HeadFire1"]
        ev = [f-start for f in range(start, end+1) for value in (props.get("events", [])[f] or [])
              if str(unpack_dict(value).get("Command", "")).lower() == "fire"]
        if ev != [7]:
            raise ValueError("unexpected ThreePeaterZ fire event: %r" % (ev,))
        attack = ("HeadFire1", start, end, ev[0])
    elif name == "SplitPea":
        # Original FireComponent drives HeadLeft and its HeadRight splice at
        # 2x speed. The two source clips have different lengths (13/25).
        sync_heads = {"HeadLeft": "LeftFire", "HeadRight": "RightFire"}
        if {c[0] for c in children} != set(sync_heads):
            raise ValueError("unexpected SplitPea head nodes")
        if any(key not in clips for key in sync_heads.values()):
            raise ValueError("missing SplitPea fire clips")
        start,end=clips["LeftFire"]
        ev=[f-start for f in range(start,end+1) for value in (props.get("events",[])[f] or [])
            if str(unpack_dict(value).get("Command","")).lower()=="fire"]
        if ev != [8]: raise ValueError("unexpected SplitPea fire event")
        master_end=start+max(clips[key][1]-clips[key][0] for key in sync_heads.values())
        attack=("LeftFire",start,master_end,ev[0])
    elif name in ("FireSnowPea", "FireSnowPeaG"):
        # Source FireComponent runs the right flame head as the master and
        # the left cold head as its synchronized splice.
        cold="ColdHeadFire" if name=="FireSnowPea" else "CodeHeadFire"
        sync_heads={"HeadRight":"FlameHeadFire", "HeadLeft":cold}
        sync_speed=3.0 if name=="FireSnowPea" else 6.0
        if {c[0] for c in children}!=set(sync_heads) or any(x not in clips for x in sync_heads.values()):
            raise ValueError("unexpected fire/snow heads")
        start,end=clips["FlameHeadFire"]
        ev=[f-start for f in range(start,end+1) for value in (props.get("events",[])[f] or [])
            if str(unpack_dict(value).get("Command","")).lower()=="flame_fire"]
        if ev!=([11] if name=="FireSnowPea" else [16]): raise ValueError("unexpected flame event")
        attack=("FlameHeadFire",start,end,ev[0])
    elif name == "Relife" and "Explode" in clips:
        # Relife is a two-sprite composite whose one-shot clip has no
        # explicit Fire event: the source Explode callback runs when the
        # 49-frame clip reaches its end.  Keep both root and Back on the same
        # original clip and expose the end as the runtime visual event.
        start,end=clips["Explode"]
        attack=("Explode",start,end,end-start)
    elif name == "MagnetPumpkin" and "Shooting" in clips:
        # MagnetPumpkin's back shell is a behind-parent node, but both nodes
        # share the same Shooting clip clock.
        start,end=clips["Shooting"]
        attack=("Shooting",start,end,0)
    modes=[("Idle",count,None)]
    if attack: modes.append(("Explode" if name == "Relife" else ("Shooting" if name == "MagnetPumpkin" else "Fire"),attack[2]-attack[1]+1,attack))
    rendered={}
    for mode, mode_count, active in modes:
      frames=[]
      for i in range(mode_count):
        root_active = active and ((root_clip == "Idle" and active[0] in ("Fire", "Shooting")) or
                                  (name == "Relife" and active[0] == "Explode"))
        frame = active[1]+i if root_active else lo+((int(i/sync_speed) if active and sync_heads else i) % count)
        canvas=Image.new("RGBA",(width,height))
        for _,node,c0,follow,insert,behind,hidden in children:
            if not behind: continue
            canvas.alpha_composite(a.raster_frame(props,atlas,(active[1]+i if root_active else c0+(i % child_counts.get(c0,count))),rects,pages,ox,oy,width,height,skip,drop_layers=hidden))
        attached = [c for c in children if not c[5]]
        root_layers = sorted({x[2] for x in a.slice_iter(props,frame,pages,skip,drop_layers=root_hidden)})
        # Child insertion is at its parent layer; preserve layer ordering.
        checkpoints=sorted({c[4] for c in attached})
        previous=None
        for point in checkpoints+[None]:
            selected={x for x in root_layers if (previous is None or x>previous) and (point is None or x<=point)}
            if selected:
                canvas.alpha_composite(a.raster_frame(props,atlas,frame,rects,pages,ox,oy,width,height,skip,drop_layers=root_hidden,only_layers=selected))
            if point is not None:
                for child_name,node,c0,follow,insert,behind,hidden in attached:
                    if insert != point: continue
                    pose=follow_pose(props,frame,follow)
                    if pose is None: raise ValueError("missing follow pose: %s frame %s" % (child_name,frame))
                    transform=child_transform(pose,node.get("scale",[1,1]),node.get("offset",[0,0]),float(node.get("offsetRotate",0)))
                    child_frame = (min(clips[sync_heads[child_name]][0]+i, clips[sync_heads[child_name]][1]) if active and sync_heads else
                                   active[1]+i if active and (not root_active or (name == "Relife" and active[0] == "Explode") or (name == "MagnetPumpkin" and active[0] == "Shooting")) else c0+(i % child_counts.get(c0,count)))
                    canvas.alpha_composite(a.raster_frame(props,atlas,child_frame,rects,pages,ox,oy,width,height,skip,drop_layers=hidden,stage_transform=transform))
            previous=point
        frames.append(canvas)
      rendered[mode]=frames
    boxes=[im.getbbox() for frames in rendered.values() for im in frames if im.getbbox()]
    if not boxes: raise ValueError("empty animation")
    box=(min(b[0] for b in boxes),min(b[1] for b in boxes),max(b[2] for b in boxes),max(b[3] for b in boxes))
    if box[0] == 0 or box[1] == 0 or box[2] == width or box[3] == height:
        raise ValueError("stage too small; possible clipping")
    size0=(box[2]-box[0],box[3]-box[1])
    if target_scale>0:
        # v80: exact on-screen pixel density -> runtime scale == 1.0.
        size=tuple(max(1,round(v*target_scale)) for v in size0)
    else:
        scale=min(1.0,128.0/max(size0))
        size=tuple(max(1,round(v*scale)) for v in size0)
    dest=output/"plants_anim"/name;dest.mkdir(parents=True)
    (output/"preview").mkdir(exist_ok=True)
    for mode, frames in rendered.items():
        frames=[im.crop(box) for im in frames]
        if size0 != size: frames=[im.resize(size,Image.LANCZOS) for im in frames]
        for first in range(0,len(frames),4):
            a.make_strip(frames[first:first+4]).save(dest/("%s__part%03d.png" % (mode,first//4)))
        a.make_strip(frames).save(output/"preview"/(name+"_"+mode+".png"))
    result={"plant":plant,"character":name,"frames":count,"fps":float(props.get("frameRate",12)),"cell":size,"source_bounds":[ox+box[0],oy+box[1],size0[0],size0[1]],"source_clip":root_clip,"children":[c[0] for c in children],"scene":scene["path"],"idle_time_scale":idle_scale}
    if attack: result["fire"]={"clip":attack[0],"frames":attack[2]-attack[1]+1,"event":attack[3],"fps":float(props.get("frameRate",12))*(sync_speed if sync_heads else 1.0),"time_scale":fire_scale}
    return result



def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--pck",default=a.DEFAULT_PCK)
    ap.add_argument("--definitions",type=Path,required=True)
    ap.add_argument("--out",type=Path,required=True)
    ap.add_argument("--plants",help="Comma-separated Plant names; default: all in definitions")
    ap.add_argument("--target-scale",type=float,default=0.0,
                    help="v80: target pixel density = source canvas * this value (0 = legacy 128px cap)")
    args=ap.parse_args()
    args.out.mkdir(parents=True,exist_ok=False)
    types=list(dict.fromkeys(re.findall(r'\{\s*"(Plant[A-Za-z0-9_]+)"\s*,\s*"',args.definitions.read_text(encoding="utf-8"))))
    if args.plants:
        selected=set(args.plants.split(",")); types=[x for x in types if x in selected]
        # A few late-added hybrid plants are present in the PCK and packet
        # tables before the compact td_plant.h export.  Permit an explicitly
        # requested name when its scene exists; do not broaden default scans.
        missing=selected-set(types)
        if missing:
            types.extend(sorted(missing))
    pck=a.Pck(str(args.pck));atlas=a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest=a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode("utf-8","replace"))
    scenes={Path(e["path"]).stem:e for e in pck.entries if "/gameplay/Asset/Anime/Character/Plant/" in e["path"] and e["path"].endswith(".scn")}
    done=[];pending={}
    for plant in types:
        try:
            scene_key=plant[5:]
            if scene_key not in scenes:
                # 卡面名与素材名不一致（Imitater / WallnutBowling）：按别名再找一次。
                scene_key=plant_char_alias.resolve(scene_key)
            if scene_key not in scenes: raise ValueError("scene missing")
            row=bake_one(pck,atlas,manifest,plant,scenes[scene_key],args.out,args.target_scale);done.append(row)
            print("OK",plant,flush=True)
        except Exception as exc:
            pending[plant]=str(exc);print("PENDING",plant,str(exc),flush=True)
    (args.out/"catalog.json").write_text(json.dumps(done,ensure_ascii=False,indent=2),encoding="utf-8")
    (args.out/"pending.json").write_text(json.dumps(pending,ensure_ascii=False,indent=2),encoding="utf-8")
    print("complete",len(done),"pending",len(pending))

if __name__=="__main__": main()
