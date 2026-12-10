"""Extract single-node plant attack clips and aligned idle pages to an isolated directory.

Clip membership uses original fire/attack event frames; component timing and
multinode compositing require separate review before runtime integration.
"""
import argparse
import json
import math
from pathlib import Path
from pvztool.animation import anime_extract as a
from pvztool.animation.rebake_plant_giants import scene_nodes
from pvztool.animation.component_audit import unpack_dict


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pck', default=a.DEFAULT_PCK)
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--limit', type=int, default=0)
    ap.add_argument('--only', default='',
                    help='comma-separated character names; bake only these')
    ap.add_argument('--clip-names', default='',
                    help='comma-separated clip names to bake verbatim instead of '
                         'selecting clips by fire/attack events (e.g. Explode). '
                         'Idle is still baked first so both share one canvas.')
    ap.add_argument('--target-scale', type=float, default=0.0,
                    help='bake each frame at source_canvas * this factor. '
                         '0 = legacy 128px cap. Use WORLD_SCALE (544/600) for '
                         'pixel-perfect 1:1 runtime drawing.')
    args = ap.parse_args()
    only = {s.strip() for s in args.only.split(',') if s.strip()}
    if args.out.exists() and any(args.out.iterdir()):
        raise ValueError('Output must be new or empty')
    args.out.mkdir(parents=True, exist_ok=True)
    pck = a.Pck(str(args.pck))
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf8', 'replace'))
    animations = [e for e in pck.entries if '/adobe_animate/Asset/Anime/Character/Plant/' in e['path'] and e['path'].endswith('.res')]
    done, pending = [], []
    for entry in animations[:args.limit or None]:
        name = Path(entry['path']).stem
        if only and name not in only:
            continue
        try:
            props = a.parse_res(pck.read(entry)); clips = a.get_clips(props)
            events = []
            for frame, values in enumerate(props.get('events', [])):
                for value in values or []:
                    cmd = str(unpack_dict(value).get('Command', '')).lower()
                    if cmd in ('fire', 'attack'):
                        events.append((frame, cmd))
            explicit = [s.strip() for s in (args.clip_names or '').split(',') if s.strip()]
            if explicit:
                absent = [w for w in explicit if w not in clips]
                if absent:
                    raise ValueError('missing clips: %s' % ','.join(absent))
                selected = [(w, *clips[w]) for w in explicit]
                if not events:
                    events = [(clips[explicit[0]][0], 'explode')]
            elif not events:
                pending.append({'name': name, 'reason': 'no fire/attack frame event'}); continue
            scenes = [e for e in pck.entries if '/gameplay/Asset/Anime/Character/Plant/' in e['path'] and e['path'].endswith('/'+name+'.scn')]
            if len(scenes) != 1: raise ValueError('scene matches: %d' % len(scenes))
            nodes = scene_nodes(pck.read(scenes[0]))
            if len(nodes) != 1: raise ValueError('multinode scene: %d' % len(nodes))
            if not explicit:
                selected = [(n, lo, hi) for n, (lo, hi) in clips.items()
                            if any(lo <= f <= hi for f, _ in events)]
            idle = next((n for n in ('Idle', 'Idle1') if n in clips), None)
            if not selected or not idle: raise ValueError('missing event clip or idle')
            selected = [(idle, *clips[idle])] + [x for x in selected if x[0] != idle]
            if len(selected) == 1: raise ValueError('event only in idle clip')
            _, _, rects, pages = manifest.resolve(props['animeFile'])
            skip = a.detect_fill_media(atlas, rects, pages)
            layers = {str(k).strip('"'): int(v) for k,v in unpack_dict(props.get('layerDictionary')).items()}
            hidden = {layers[k.split('/',2)[-1]] for k,v in nodes[0][1].items() if k.startswith('Animation/LayerVisible/') and not v and k.split('/',2)[-1] in layers}
            # PackedScene layerVisible includes mutually exclusive cosmetic skins.
            hidden.update(i for i,visible in enumerate(nodes[0][1].get("layerVisible",[])) if not visible)
            boxes = [a.slice_bbox(props, f, rects, pages, skip, drop_layers=hidden) for _,lo,hi in selected for f in range(lo, hi+1)]
            boxes = [b for b in boxes if b[0] < 1e17]
            if not boxes: raise ValueError('empty frames')
            ox = math.floor(min(b[0] for b in boxes))-1; oy = math.floor(min(b[1] for b in boxes))-1
            w = math.ceil(max(b[2] for b in boxes))-ox+1; h = math.ceil(max(b[3] for b in boxes))-oy+1
            if w > 1024 or h > 1024: raise ValueError('oversized canvas')
            if args.target_scale > 0:
                # v80: bake at the exact on-screen pixel density so the runtime
                # can draw with scale == 1.0 and integer coordinates. The old
                # 128px cap downsampled tall canvases (PeaCannon 325 -> 128)
                # and the GPU had to blow them back up 2.3x, which is where
                # most of the blurriness came from.
                s = args.target_scale
                target = (max(1, round(w * s)), max(1, round(h * s)))
            else:
                scale = min(1.0, 128.0/max(w,h))
                target = (max(1,round(w*scale)), max(1,round(h*scale)))
            from PIL import Image
            dest = args.out/'plants_anim'/name; dest.mkdir(parents=True, exist_ok=True)
            rows = []
            for clip, lo, hi in selected:
                if not clip.replace('_','').isalnum(): raise ValueError('unsafe clip name')
                for first in range(lo, hi+1, 4):
                    frames = []
                    for frame in range(first, min(first+4, hi+1)):
                        img = a.raster_frame(props,atlas,frame,rects,pages,ox,oy,w,h,skip,drop_layers=hidden)
                        if img.size != target: img = img.resize(target, Image.LANCZOS)
                        frames.append(img)
                    a.make_strip(frames).save(dest/('%s__part%03d.png' % (clip,(first-lo)//4)))
                rows.append({'clip':clip, 'frames':hi-lo+1, 'fps':float(props.get('frameRate',12)), 'events':[{'frame':f-lo,'command':c} for f,c in events if lo <= f <= hi]})
            done.append({'name':name,'source':entry['path'],'scene':scenes[0]['path'],'canvas':[ox,oy,w,h],'cell':target,'clips':rows})
            print('OK', name, flush=True)
        except Exception as exc:
            pending.append({'name':name,'source':entry['path'],'reason':str(exc)})
            print('PENDING', name, str(exc), flush=True)
    (args.out/'catalog.json').write_text(json.dumps(done,ensure_ascii=False,indent=2),encoding='utf8')
    (args.out/'pending.json').write_text(json.dumps(pending,ensure_ascii=False,indent=2),encoding='utf8')
    print('Completed:',len(done),'pending:',len(pending),flush=True)

if __name__ == '__main__': main()
