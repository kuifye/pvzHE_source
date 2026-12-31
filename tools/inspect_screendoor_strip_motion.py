#!/usr/bin/env python3
"""Inspect baked screendoor/body/foreground-hand STRIPS for frame drift.

Run against the actual VPK-expanded PNG resources, not the C source.
This does not change assets or guess a "good" offset. It reports motion
and alpha geometry so the artist/maintainer can compare it with Vita.
Requires Pillow. Run with --help for explicit file paths.
"""
from argparse import ArgumentParser
from pathlib import Path
from PIL import Image

p = ArgumentParser(description=__doc__)
p.add_argument("--body", type=Path, required=True,
               help="ZombieNormal_Walk1__shield.png (body without the door)")
p.add_argument("--door", type=Path, required=True,
               help="ZombieNormal_Walk1__armor_screendoor_stage0.png")
p.add_argument("--hands", type=Path, default=None,
               help="ZombieNormal_Walk1__shield_front.png")
p.add_argument("--frames", type=int, required=True,
               help="Actual clip frame count from zombie_sprites_data.h")
args = p.parse_args()
assert args.frames > 0

def inspect(name, filename):
    im = Image.open(filename).convert("RGBA")
    if im.width % args.frames:
        raise ValueError(f"{name}: strip width {im.width} not divisible by frames {args.frames}")
    fw = im.width // args.frames
    result=[]
    for i in range(args.frames):
        alpha=im.crop((i*fw,0,(i+1)*fw,im.height)).getchannel("A")
        bbox=alpha.getbbox()
        if bbox is None:
            result.append(None)
            continue
        # Alpha-weighted centroid, in shared cell pixel coordinates.
        px=alpha.load()
        xx=yy=weight=0
        for y in range(bbox[1],bbox[3]):
            for x in range(bbox[0],bbox[2]):
                a=px[x,y]
                weight+=a
                xx+=a*x
                yy+=a*y
        result.append((xx/weight,yy/weight,bbox))
    return fw,im.height,result

records=[("body",args.body),("door",args.door)]
if args.hands: records.append(("hands",args.hands))
data={name:inspect(name,path) for name,path in records}
cells={(fw,fh) for fw,fh,_ in data.values()}
print("Baked cell sizes:",{name:(fw,fh) for name,(fw,fh,_) in data.items()})
if len(cells)>1: print("WARNING: unequal cell geometry; C renderer assumes shared anchors")
for i in range(args.frames):
    fields=[]
    for name,(_,_,parts) in data.items():
        one=parts[i]
        if one:
            x,y,box=one
            fields.append(f"{name}:({x:.1f},{y:.1f}),bbox={box}")
        else:
            fields.append(f"{name}:transparent")
    print(f"frame {i:03d} "+" | ".join(fields))

for name,(_,_,parts) in data.items():
    points=[v for v in parts if v]
    if not points:
        print(f"WARNING: {name} has no visible frames")
        continue
    dx=max(x for x,_,_ in points)-min(x for x,_,_ in points)
    dy=max(y for _,y,_ in points)-min(y for _,y,_ in points)
    print(f"{name}: visible={len(points)}/{args.frames},"
          f" centroid_span_x={dx:.2f}, span_y={dy:.2f}")
print("Interpretation: inspect centroid/bbox trajectories across the SAME"
      " frame index. A stationary door with animated hands/body is suspicious;"
      " review matching image frames and Vita behavior before rebaking.")
