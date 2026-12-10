"""Isolated single-character PNG pipeline; never writes production C/assets."""
import argparse
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path
from pvztool.paths import ROOT, default_pck

def main(argv=None):
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('name')
    ap.add_argument('--pck', type=Path, default=default_pck())
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--height', type=int, default=96)
    args=ap.parse_args(argv)
    if not re.fullmatch(r'[A-Za-z0-9_]+',args.name): ap.error('Invalid character name')
    if not 1 <= args.height <= 2048: ap.error('height must be between 1 and 2048')
    if not args.pck.is_file(): ap.error('PCK file not found')
    out=args.out.resolve()
    # Refuse output inside sources or original resources, including aliases.
    protected=[ROOT/'native',ROOT/'tools',ROOT/'archive',ROOT/'research',ROOT/'resources',ROOT/'PVZ_Hybrid']
    if out==ROOT or any(out.is_relative_to(p.resolve()) or p.resolve().is_relative_to(out) for p in protected):
        ap.error('Use a separate output directory (for example work/sample-name)')
    if out.exists() and any(out.iterdir()): ap.error('Output must be new or empty; existing files are preserved')
    out.mkdir(parents=True,exist_ok=True)
    source=out/'extracted';compiled=out/'compiled'
    subprocess.run([sys.executable,str(ROOT/'tools/pvz.py'),'animation','extract','char',args.name,
                    '--pck',str(args.pck),'--out',str(source)],check=True)
    mp_path=source/args.name/'manifest.json'
    mp=json.loads(mp_path.read_text(encoding='utf-8'))
    from . import bake_zombie_sprites as bake
    from .gen_zombie_clip_catalog import generate
    bake.ANIME_OUT=str(source);bake.OUT_ASSETS=str(compiled/'zombies')
    width=max(1,round(mp['cell_w']*args.height/mp['cell_h']))
    rows=[]
    for name,clip in mp['clips'].items():
        row=bake.bake_clip(args.name,name,clip,mp,fw=width,target=args.height)
        if row is None: raise ValueError('Missing source strip: '+name)
        rows.append(row)
    from PIL import Image
    for row in rows:
        with Image.open(compiled/row['file']) as image:
            if image.size != (width*row['frames'],args.height):
                raise ValueError('Invalid compiled dimensions: '+row['file'])
    generate(rows,source=source,out=compiled/'zombie_clip_catalog.h')
    artifacts=[]
    for p in sorted(compiled.rglob('*')):
        if p.is_file(): artifacts.append({'path':p.relative_to(out).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
    info={'schema':1,'backend':'existing-png-bake','character':args.name,'clips':len(rows),
          'command':sys.argv,'pck':{'path':str(args.pck.resolve()),'size':args.pck.stat().st_size,'mtime_ns':args.pck.stat().st_mtime_ns},
          'source_manifest_sha256':hashlib.sha256(mp_path.read_bytes()).hexdigest(),'artifacts':artifacts,
          'scope':'conversion and dimensions only; not original-game or PSV visual approval'}
    (out/'build.json').write_text(json.dumps(info,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('Sample pipeline OK:',out)
    return 0
if __name__=='__main__':raise SystemExit(main())
