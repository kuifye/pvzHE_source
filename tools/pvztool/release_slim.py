"""Create an isolated, smaller PSV release from an audited release directory.

Usage: PYTHONPATH=tools OMP_NUM_THREADS=1 python3 -m pvztool.release_slim
       --source vpk/test-release --output vpk/slim-release --jobs 12
Source assets, animation geometry, frame counts and executable stay unchanged.
"""
from pathlib import Path
import argparse,collections,concurrent.futures,hashlib,io,json,os,shutil,struct,subprocess,time,zipfile
os.environ.setdefault('OMP_NUM_THREADS','1')
from PIL import Image,features
import numpy as np

def rgba_error(a,b):
    a=np.asarray(a,dtype=np.int16);b=np.asarray(b,dtype=np.int16)
    if np.any((a[:,:,3]==0)&(b[:,:,3]!=0)):return 999.,999.,255
    mask=a[:,:,3]>0
    if not np.any(mask):return 0.,0.,0
    # Composite against black and white to catch both bright and dark alpha halos.
    aa=a[:,:,3:4].astype(np.float32)/255;ba=b[:,:,3:4].astype(np.float32)/255
    black=a[:,:,:3]*aa-b[:,:,:3]*ba
    white=black-255*(aa-ba)
    err=np.maximum(np.abs(black),np.abs(white))[mask]
    return float(err.mean()),float(np.percentile(err,99)),int(np.abs(a[:,:,3]-b[:,:,3]).max())

def optimize(task):
    source,destinations=task;src=Path(source).read_bytes();data=src;kind='original';mean=p99=alpha=0
    if '__part' in Path(source).name:
        with Image.open(io.BytesIO(src)) as im:
            original=im.convert('RGBA')
            q=original.quantize(colors=256,method=3,dither=0)
            # Keep every originally clear pixel clear. Palette remapping can
            # otherwise assign a few edge-padding pixels a small nonzero alpha.
            transparent=np.asarray(original)[:,:,3]==0
            if np.any(transparent):
                palette=list(q.palette.palette);assert q.palette.mode=='RGBA'
                clear=[i for i in range(len(palette)//4) if palette[i*4+3]==0]
                if clear:
                    indices=np.array(q);indices[transparent]=clear[0]
                    q.frombytes(indices.tobytes())
            # Error is assessed after compositing on both black and white;
            # this also bounds visible alpha changes on the actual silhouette.
            mean,p99,alpha=rgba_error(original,q.convert('RGBA'))
            if mean<=3.5 and p99<=20:
                buf=io.BytesIO();q.save(buf,format='PNG',compress_level=9);candidate=buf.getvalue()
                if len(candidate)<len(data):data=candidate;kind='palette'
            with Image.open(io.BytesIO(data)) as verify:
                assert verify.size==original.size
                verify.load()
    for name in destinations:
        p=Path(name);p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
    return {'input':len(src),'output':len(data),'copies':len(destinations),'kind':kind,
            'mean':mean,'p99':p99,'alpha':alpha,'file':str(source)}

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--source',type=Path,required=True);ap.add_argument('--output',type=Path,required=True)
    ap.add_argument('--jobs',type=int,default=12)
    ap.add_argument('--eboot',type=Path,help='Updated executable compiled with the sprite pack reader')
    ap.add_argument('--pack-pages',action='store_true',help='Merge pages to avoid memory-card cluster waste; requires --eboot')
    ap.add_argument('--pack-tool',type=Path,default=Path('/home/x99/misc/env/vitasdk/bin/vita-pack-vpk'))
    args=ap.parse_args();source=args.source.resolve();out=args.output.resolve()
    if args.pack_pages and args.eboot is None:ap.error('--pack-pages requires an executable compiled with sprite_pack.c')
    if args.eboot is not None and not args.eboot.is_file():ap.error('Updated eboot does not exist')
    if out.exists():ap.error('Output must be a new directory; existing releases are never overwritten')
    if source==out or source in out.parents or out in source.parents:ap.error('Source/output must be separate release directories')
    if not features.check_feature('libimagequant'):ap.error('Pillow requires libimagequant support')
    audit=json.loads((source/'package-audit.json').read_text())
    for key in ('missing_references','missing_animation_pages','missing_app0_files','png_errors','missing_sfx','missing_bgm'):
        if audit[key]:ap.error('Source release did not pass resource audit: '+key)
    refs=json.loads((source/'source-reference-audit.json').read_text())['refs']
    out.mkdir(parents=True);app=out/'.app0';app.mkdir();data=out/'PVZH';data.mkdir()
    z=zipfile.ZipFile(source/'pvzhyb.vpk');assert z.testzip() is None
    for i in z.infolist():
        target=app/i.filename
        if app not in target.resolve().parents:raise ValueError('Invalid VPK path')
        if i.is_dir():target.mkdir(parents=True,exist_ok=True);continue
        target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(i))
    entries=[];removed=[]
    for p in sorted((source/'PVZH').rglob('*')):
        if not p.is_file():continue
        rel=p.relative_to(source/'PVZH').as_posix();reason=None
        if rel.startswith('generated/animate/') and rel!='generated/animate/ZombieNormal.anim':reason='retired sliced-animation backend'
        elif rel.startswith('assets/game/audio/sfx/') and p.suffix=='.mp3':reason='PCM player does not load SFX MP3'
        elif p.suffix=='.png' and '__part' not in p.name and rel not in refs:
            with p.open('rb') as f:header=f.read(24)
            w,h=struct.unpack('>II',header[16:24])
            if max(w,h)>2048:reason='unreferenced oversized source strip'
        if reason is None and (app/rel).is_file() and p.read_bytes()==(app/rel).read_bytes():reason='identical app0 fallback already embedded in VPK'
        if reason:removed.append({'path':rel,'bytes':p.stat().st_size,'reason':reason});continue
        entries.append((p,data/rel))
    # Optimize shared pages only once. Replicas keep their runtime paths unchanged.
    entries += [(p,p) for p in app.rglob('*') if p.is_file()]
    groups=collections.defaultdict(list);plain=0
    for src,dst in entries:
        if src.suffix=='.png':groups[hashlib.sha256(src.read_bytes()).digest()].append((src,dst))
        elif src!=dst:dst.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dst);plain+=src.stat().st_size
    tasks=[(str(g[0][0]),[str(x[1]) for x in g]) for g in groups.values()]
    stats=[];start=time.monotonic()
    print('PLAN',len(entries),'files;',len(tasks),'unique PNGs;',len(removed),'removed;',sum(x['bytes'] for x in removed),'bytes removed',flush=True)
    with concurrent.futures.ProcessPoolExecutor(max_workers=args.jobs) as pool:
        futures=[pool.submit(optimize,t) for t in tasks]
        for f in concurrent.futures.as_completed(futures):
            stats.append(f.result())
            if len(stats)%250==0:print('PNG',len(stats),'/',len(tasks),'elapsed',round(time.monotonic()-start),'s',flush=True)
    if args.eboot is not None:shutil.copyfile(args.eboot,app/'eboot.bin')
    if args.pack_pages:
        from pvztool.sprite_pack import pack
        pack(data,True)
    sfo=out/'.param.sfo';(app/'sce_sys/param.sfo').rename(sfo)
    command=[str(args.pack_tool),'-s',str(sfo),'-b',str(app/'eboot.bin')]
    for p in sorted(app.iterdir()):
        if p.name!='eboot.bin':command+=['-a',str(p)+'='+p.name]
    command.append(str(out/'pvzhyb.vpk'))
    subprocess.run(command,check=True,stdout=subprocess.DEVNULL)
    with zipfile.ZipFile(out/'pvzhyb.vpk') as packed:
        assert packed.testzip() is None
        expected=args.eboot.read_bytes() if args.eboot is not None else z.read('eboot.bin')
        assert packed.read('eboot.bin')==expected
        installed_bytes=sum(i.file_size for i in packed.infolist())
    sfo.unlink()
    palette=[r for r in stats if r['kind']=='palette']
    report={'source':str(source),'removed_files':removed,'png_results':stats,
            'removed_bytes':sum(x['bytes'] for x in removed),
            'png_saved_bytes':sum((r['input']-r['output'])*r['copies'] for r in stats),
            'palette_unique_pages':len(palette),'retained_original_unique_pngs':len(stats)-len(palette),
            'accepted_max_mean_error':max((r['mean'] for r in palette),default=0),
            'accepted_max_p99_error':max((r['p99'] for r in palette),default=0),
            'data_bytes':sum(p.stat().st_size for p in data.rglob('*') if p.is_file()),
            'vpk_bytes':(out/'pvzhyb.vpk').stat().st_size,
            'installed_app_bytes':installed_bytes,
            'packed_pages_enabled':bool(args.pack_pages),
            'elapsed_seconds':round(time.monotonic()-start,1)}
    (out/'slim-report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2))
    for name in ('animation-audio-audit.json','source-reference-audit.json'):
        shutil.copyfile(source/name,out/name)
    print('DONE',json.dumps({k:v for k,v in report.items() if k not in ('removed_files','png_results')},ensure_ascii=False),flush=True)
if __name__=='__main__':main()
