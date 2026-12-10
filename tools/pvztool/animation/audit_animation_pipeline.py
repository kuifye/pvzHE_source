"""Read-only inventory of source clips vs current baked strips; no game writes."""
import argparse, json, re
from pathlib import Path
from PIL import Image
from pvztool.animation import bake_zombie_sprites as bake

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out',default=str(Path(bake.HERE)/'work/animation_audit'))
    ap.add_argument('--source', default=bake.ANIME_OUT)
    ap.add_argument('--index', default=bake.DATA_H)
    ap.add_argument('--recipes', default=bake.RECIPES)
    ap.add_argument('--definitions', default=bake.TD_ZOMBIE_H)
    args=ap.parse_args()
    bake.ANIME_OUT, bake.DATA_H = args.source, args.index
    bake.RECIPES, bake.TD_ZOMBIE_H = args.recipes, args.definitions
    root=Path(bake.HERE); out=Path(args.out); out.mkdir(parents=True,exist_ok=True)
    folders=bake.scan_folders(); recipes=json.loads(Path(bake.RECIPES).read_text(encoding='utf-8'))
    header=Path(bake.DATA_H).read_text(encoding='utf-8')
    selected=set(re.findall(r'"(zombies/[^"\n]+\.png)"',header))
    records=[]; errors=[]
    for name,phys,behavior in bake.read_zombie_defs():
        recipe=recipes.get(name,{})
        folder=bake.find_folder(name,folders,recipe)
        rec={'name':name,'folder':folder,'recipe':recipe,'clips':[]}
        if folder:
            manifest=json.loads((Path(bake.ANIME_OUT)/folder/'manifest.json').read_text(encoding='utf-8'))
            rec['source_manifest']=str(Path(bake.ANIME_OUT)/folder/'manifest.json')
            rec['damage_points']=manifest.get('damage_points')
            rec['alignment']={k:manifest.get(k) for k in ('cell_w','cell_h','pivot','stand')}
            for clip,c in manifest.get('clips',{}).items():
                # Windows-written manifests contain backslashes even on Linux.
                source=Path(bake.ANIME_OUT)/c['strip'].replace('\\','/')
                runtime='zombies/'+folder+'/'+source.name
                item={'name':clip,'frames':c.get('frames'),'fps':c.get('fps',manifest.get('fps')),
                      'loop':c.get('loop'),'events':c.get('events',[]),
                      'source_strip':str(source),'runtime_strip':runtime,
                      'selected_in_c_index':runtime in selected}
                try:
                    with Image.open(source) as im:
                        item['size']=list(im.size)
                        expected=(manifest['cell_w']*c['frames'],manifest['cell_h'])
                        if im.size!=expected: errors.append({'name':name,'clip':clip,'error':'source_dimensions','actual':list(im.size),'expected':list(expected)})
                except Exception as ex: errors.append({'name':name,'clip':clip,'error':str(ex)})
                rec['clips'].append(item)
        records.append(rec)
    result={'schema':1,'scope':'static resource/index audit; no visual or game-behavior approval',
            'counts':{'zombies':len(records),'source_clips':sum(len(r['clips']) for r in records),
                      'unselected_clip_references':sum(not c['selected_in_c_index'] for r in records for c in r['clips']),
                      'errors':len(errors)},'errors':errors,'zombies':records}
    path=out/'catalog.json'; path.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps(result['counts'])); print(path)
    return bool(errors)
if __name__=='__main__': raise SystemExit(main())
