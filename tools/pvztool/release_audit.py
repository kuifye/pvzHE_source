"""Audit a complete external PSV release, before or after PNG page packing.

Read-only against game resources; reports include source references, actual
container payloads, PCM bounds and executable identity. No device claims.
"""
from pathlib import Path
import argparse,collections,fnmatch,hashlib,io,json,re,struct,zipfile,zlib,subprocess
from PIL import Image
from pvztool.paths import ROOT
from pvztool.sprite_pack import MAGIC,ENTRY,path_hash

def audit(root,release,manifest=None,eboot=None):
 root=Path(root);out=Path(release);data=out/'PVZH'
 files={p.relative_to(data).as_posix():p for p in data.rglob('*') if p.is_file()}
 packed={};errors=[];png_errors=[]
 pack=data/'sprite_pages.pak'
 if pack.is_file():
  packed=json.loads((out/'packed-pages.json').read_text())['entries']
  with pack.open('rb') as f:
   magic,count,crc=struct.unpack('<8sII',f.read(16));index=f.read(count*ENTRY.size)
   assert magic==MAGIC and count==len(packed) and zlib.crc32(index)==crc
   rows=[ENTRY.unpack_from(index,i*ENTRY.size) for i in range(count)]
   assert rows==sorted(rows) and len({r[0] for r in rows})==count
   expected={tuple(v) for v in packed.values()};assert set(rows)==expected
   seen=set()
   for name,row in packed.items():
    assert path_hash(name)==row[0]
    payload=tuple(row[1:])
    if payload in seen:continue
    seen.add(payload);f.seek(row[1]);b=f.read(row[2])
    assert len(b)==row[2] and zlib.crc32(b)==row[-1]
    with Image.open(io.BytesIO(b)) as im:
     assert im.size==(row[3],row[4]);im.verify()
 have=set(files)|set(packed)
 with zipfile.ZipFile(out/'pvzhyb.vpk') as vpk:
  assert vpk.testzip() is None
  assert not any(x.filename.startswith('assets/') for x in vpk.infolist())
  assert (out/'pvzhyb.vpk').stat().st_size<50*1024*1024
  if eboot:assert vpk.read('eboot.bin')==Path(eboot).read_bytes()
  vpk_hash=hashlib.sha256(vpk.read('eboot.bin')).hexdigest()
 refs=collections.defaultdict(list);clips={};sfx=set();bgm=set()
 for source in sorted((root/'native/src').rglob('*')):
  if source.suffix not in ('.c','.h'):continue
  s=source.read_text(errors='replace')
  for m in re.finditer(r'"([^"\n]+\.(?:png|anim|mp3|pcm|ttf))"',s):
   p=m.group(1)
   if len(p)>200 or '\\' in p:continue
   for prefix in ['app0:','ux0:data/PVZH/']:
    if p.startswith(prefix):p=p[len(prefix):]
   if not p.startswith(('assets/','generated/')):
    if '/' not in p:continue
    p='assets/game/'+p
   refs[p].append(str(source.relative_to(root))+':'+str(s.count('\n',0,m.start())+1))
  for path,n in re.findall(r'"((?:plants_anim|zombies|npc/dave|effects/ash|fixes)/[^"\n]+\.png)"\s*,\s*(?:PLANT_VISUAL_\w+\s*,\s*)?(\d+)',s):
   if '__part' not in path:clips[path]=max(clips.get(path,0),int(n))
  sfx.update(re.findall(r'audio_sfx_play(?:_carry_vol|_carry|_vol)?\(\s*"([^"\n]+)"',s))
  for base,n in re.findall(r'audio_sfx_play_pick\(\s*"([^"\n]+)"\s*,\s*(\d+)',s):sfx.update(base+str(i) for i in range(int(n)))
  bgm.update(re.findall(r'audio_bgm_play\(\s*"([^"\n]+)"',s))
 aliases={}
 redirects=(root/'native/src/animation/giant_death_jaw.h')
 if redirects.is_file():
  for src,dst in re.findall(r'\{\s*"([^"\n]+\.png)"\s*,\s*"([^"\n]+\.png)"',redirects.read_text()):
   aliases['assets/game/'+src]='assets/game/'+dst
 def available(p):
  if p in aliases:p=aliases[p]
  if p in have:return True
  pattern=re.sub(r'%[-+0-9.*]*[sdu]','*',p);pattern=re.sub(r'\*+','*',pattern)
  if '*' in pattern and fnmatch.filter(have,pattern):return True
  if p.startswith('assets/game/zombies/screendoor/') and p.endswith('.png') and '__' not in Path(p).stem:
   return bool(fnmatch.filter(have,pattern[:-4]+'__shield__part*.png'))
  return p.endswith('.png') and bool(fnmatch.filter(have,pattern[:-4]+'__part*.png'))
 excluded={p:'experimental sliced atlas backend disabled in this build' for p in refs if p.startswith('assets/game/atlas/')}
 missing=[p for p in refs if p not in excluded and not available(p)]
 missing_pages=[]
 for path,n in clips.items():
  base='assets/game/'+path
  for i in range((n+3)//4):
   page=base[:-4]+f'__part{i:03d}.png'
   if base.startswith('assets/game/zombies/screendoor/') and '__' not in Path(base).stem:
    for layer in ['shield','shield_front','armor_screendoor']:
     split=base[:-4]+f'__{layer}__part{i:03d}.png'
     if split not in have:missing_pages.append(split)
   elif page not in have and base not in have:missing_pages.append(page)
 for name,p in files.items():
  if p.suffix.lower()!='.png':continue
  try:
   with Image.open(p) as im:
    w,h=im.size;im.verify()
   # Oversized strip masters are permitted only with paged runtime copies.
   if ('__part' in name and max(w,h)>2048) or (name in refs and max(w,h)>4096 and not fnmatch.filter(have,name[:-4]+'__part*.png')):png_errors.append([name,w,h])
  except Exception as e:png_errors.append([name,str(e)])
 table=(root/'native/src/audio/sfx_pcm_table.h').read_text();names=set(re.findall(r'\{\s*"([^"]+)"',table))
 pcm_size=int(re.search(r'SFX_PCM_BYTES\s+(\d+)',table).group(1));pcm=data/'assets/game/audio/sfx_pcm/sfx.pcm'
 assert pcm.stat().st_size==pcm_size
 for off,n in re.findall(r'\{\s*"[^"]+"\s*,\s*(\d+)u?\s*,\s*(\d+)u?',table):assert (int(off)+int(n))*2<=pcm_size
 missing_sfx=sorted(sfx-names);missing_bgm=[n for n in bgm if 'assets/game/audio/bgm/'+n+'.mp3' not in have]
 manifest_missing=[]
 if manifest:
  required=[line.split('\t',1)[1] for line in Path(manifest).read_text().splitlines()]
  manifest_missing=[p for p in required if not available(p)]
 try:
  commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True,stderr=subprocess.DEVNULL).strip()
  dirty=bool(subprocess.check_output(['git','status','--porcelain','--','native/src','assets-src'],cwd=root,text=True))
 except subprocess.CalledProcessError:commit=None;dirty=None
 report=dict(platform='PSV',real_device_verified=False,source_commit=commit,source_dirty=dirty,
  eboot_sha256=vpk_hash,vpk_bytes=(out/'pvzhyb.vpk').stat().st_size,
  data_bytes=sum(p.stat().st_size for p in files.values()),data_files=len(files),packed_pages=len(packed),
  missing_references=missing,missing_animation_pages=missing_pages,missing_app0_files=manifest_missing,
  png_errors=png_errors,missing_sfx=missing_sfx,missing_bgm=missing_bgm,excluded_references=excluded,
  pcm_bytes=pcm_size,pcm_sha256=hashlib.sha256(pcm.read_bytes()).hexdigest())
 (out/'source-reference-audit.json').write_text(json.dumps(dict(refs=refs,missing=missing,excluded=excluded),ensure_ascii=False,indent=2)+'\n')
 (out/'animation-audio-audit.json').write_text(json.dumps(dict(clips=clips,sfx_names=sorted(names),missing_direct_sfx=missing_sfx,bgm=sorted(bgm),missing_bgm=missing_bgm,pcm_bytes=pcm_size),ensure_ascii=False,indent=2)+'\n')
 (out/'package-audit.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
 return report

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,default=ROOT);p.add_argument('--release',type=Path,required=True);p.add_argument('--manifest',type=Path);p.add_argument('--eboot',type=Path);a=p.parse_args()
 r=audit(a.root,a.release,a.manifest,a.eboot);print(json.dumps(r,ensure_ascii=False,indent=2))
 if any(r[k] for k in ['missing_references','missing_animation_pages','missing_app0_files','png_errors','missing_sfx','missing_bgm']):raise SystemExit(1)
if __name__=='__main__':main()
