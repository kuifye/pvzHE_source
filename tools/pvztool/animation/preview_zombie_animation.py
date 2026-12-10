"""Build a standalone browser inspector for existing baked animation assets.
No state transitions or combat are simulated; all source events remain visible.
"""
import base64,json,re
from pathlib import Path
from PIL import Image
from pvztool.paths import ROOT

def main():
    import argparse
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--source',type=Path,default=ROOT/'work/anime_out')
    ap.add_argument('--index',type=Path,default=ROOT/'native/src/animation/zombie_sprites_data.h')
    ap.add_argument('--assets',type=Path,default=ROOT/'native/assets/game')
    ap.add_argument('--out',type=Path,default=ROOT/'work/animation_audit/preview.html')
    args=ap.parse_args()
    header=args.index.read_text(encoding='utf-8')
    rows=re.findall(r'\{\s*"([^"\n]+\.png)",\s*(\d+),\s*(\d+),\s*([\d.]+)f?,\s*(-?\d+)\s*\}',header)
    indexed={p:(int(n),int(loop),float(fps),int(ev)) for p,n,loop,fps,ev in rows}
    records=[]
    for name,folder,armor in [('ZombieNormal','ZombieNormal',''),('ZombieNormalBucket','ZombieNormal','bucket'),('ZombieGargantuarPaper','ZombieGargantuarPaper','')]:
        mp=json.loads((args.source/folder/'manifest.json').read_text(encoding='utf-8'))
        for clip,c in mp['clips'].items():
            path='zombies/'+folder+'/'+Path(c['strip'].replace('\\','/')).name
            if path not in indexed: continue
            n,loop,fps,ev=indexed[path]
            p=args.assets/path
            with Image.open(p) as im: w,h=im.size
            def uri(p): return 'data:image/png;base64,'+base64.b64encode(p.read_bytes()).decode('ascii')
            overlay=p.with_name(p.stem+'__armor_'+armor+'.png') if armor else None
            records.append(dict(label=name+' / '+clip,frames=n,loop=bool(loop),fps=fps,
                image=uri(p),width=w//n,height=h,events=c.get('events',[]),runtimeEvent=ev,
                armor=uri(overlay) if overlay and overlay.exists() else None))
    if not records: raise RuntimeError('No clips parsed from C index')
    template='''<!doctype html><meta charset="utf-8"><title>Animation audit</title>
<style>body{font:16px system-ui;background:#222;color:#eee;margin:24px}canvas{display:block;background:repeating-conic-gradient(#aaa 0% 25%,#ccc 0% 50%) 0/24px 24px;margin:20px 0}button,select,input{font:inherit;margin:6px}pre{white-space:pre-wrap}</style>
<h1>动画素材检查器</h1><p>读取当前 C 索引中的烘焙素材；不模拟游戏逻辑。原作对照、状态转移、碎片抛出仍需另行验证。</p>
<select id="clip"></select><button id="play">播放 / 暂停</button><label><input id="armor" type="checkbox" checked>护甲层</label>
<label><input id="loop" type="checkbox">循环</label><br><input id="frame" type="range" min="0" value="0"><span id="status"></span>
<canvas id="screen" width="720" height="420"></canvas><pre id="events"></pre>
<script>const records=__DATA__;const sel=document.querySelector('#clip'),slider=document.querySelector('#frame'),cv=document.querySelector('canvas'),ctx=cv.getContext('2d');
let body=new Image(),armor=new Image(),playing=false,frame=0,last=0,clock=0,version=0;
records.forEach((r,i)=>sel.add(new Option(r.label,i)));
function draw(){const r=records[sel.value];ctx.clearRect(0,0,cv.width,cv.height);if(!body.complete||!body.naturalWidth)return;const scale=Math.min(3,640/r.width,360/r.height),w=r.width*scale,h=r.height*scale,x=(720-w)/2,y=420-h;ctx.imageSmoothingEnabled=false;ctx.drawImage(body,frame*r.width,0,r.width,r.height,x,y,w,h);if(document.querySelector('#armor').checked&&r.armor&&armor.complete&&armor.naturalWidth)ctx.drawImage(armor,frame*r.width,0,r.width,r.height,x,y,w,h);slider.value=frame;document.querySelector('#status').textContent=`${frame} / ${r.frames-1} @ ${r.fps} fps`;}
function load(){version++;body=new Image();armor=new Image();body.onload=draw;armor.onload=draw;const r=records[sel.value];frame=0;clock=0;slider.max=r.frames-1;document.querySelector('#loop').checked=r.loop;document.querySelector('#events').textContent=JSON.stringify({sourceEvents:r.events,retainedRuntimeEvent:r.runtimeEvent},null,2);body.src=r.image;if(r.armor)armor.src=r.armor;draw();}
sel.onchange=load;slider.oninput=()=>{frame=Number(slider.value);clock=0;draw()};document.querySelector('#play').onclick=()=>{playing=!playing;clock=0};document.querySelector('#armor').onchange=draw;
function tick(t){const dt=last?(t-last)/1000:0;last=t;if(playing){const r=records[sel.value];clock+=dt;const step=Math.floor(clock*r.fps);if(step){clock-=step/r.fps;frame+=step;if(frame>=r.frames){if(document.querySelector('#loop').checked)frame%=r.frames;else{frame=r.frames-1;playing=false}}draw()}}requestAnimationFrame(tick)}load();requestAnimationFrame(tick);</script>'''
    out=args.out;out.parent.mkdir(parents=True,exist_ok=True)
    out.write_text(template.replace('__DATA__',json.dumps(records,ensure_ascii=True)),encoding='utf-8')
    print(f'{len(records)} sample clip entries -> {out} ({out.stat().st_size} bytes)')
if __name__=='__main__':main()
