from pathlib import Path
import ctypes,subprocess,tempfile,sys
from PIL import Image
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'tools'))
from pvztool.sprite_pack import pack
with tempfile.TemporaryDirectory() as t:
 d=Path(t);root=d/'PVZH';root.mkdir()
 samples=[('Tiny','P',(64,32),262144),('Indexed','P',(1024,512),786432),('RGBA','RGBA',(1024,512),2097152),('Padded','RGBA',(65,1000),524288),('NormalPage','P',(796,178),524288),('RiderPage','P',(912,287),524288),('EqualCost','P',(512,256),524288)]
 for name,mode,size,want in samples:
  p=root/'assets/game/plants_anim'/name/'Idle__part000.png';p.parent.mkdir(parents=True);Image.new(mode,size).save(p)
 pack(root,True)
 (d/'guard.c').write_text(r"""#include <assert.h>
#include <stdio.h>
int pack_io_forbidden;
FILE *__real_fopen(const char*,const char*);
size_t __real_fread(void*,size_t,size_t,FILE*);
int __real_fseek(FILE*,long,int);
FILE *__wrap_fopen(const char*p,const char*m){assert(!pack_io_forbidden);return __real_fopen(p,m);}
size_t __wrap_fread(void*p,size_t s,size_t n,FILE*f){assert(!pack_io_forbidden);return __real_fread(p,s,n,f);}
int __wrap_fseek(FILE*f,long o,int w){assert(!pack_io_forbidden);return __real_fseek(f,o,w);}
""")
 so=d/'vita-pack.so'
 subprocess.run(['gcc','-shared','-fPIC','-O2','-std=c11','-DPVZ_VITA_BUILD','-DPVZ_COMPACT_PALETTE=1','-DSPRITE_PACK_PATH="'+str(root/'sprite_pages.pak')+'"','-I'+str(R/'native/pc/perf/platform/include'),str(R/'native/src/animation/sprite_pack.c'),str(d/'guard.c'),'-Wl,--wrap=fopen','-Wl,--wrap=fread','-Wl,--wrap=fseek','-lz','-o',str(so)],check=True)
 lib=ctypes.CDLL(str(so));lib.sprite_pack_probe.argtypes=[ctypes.c_char_p,ctypes.POINTER(ctypes.c_ulonglong)]
 lib.sprite_pack_probe_cached.argtypes=lib.sprite_pack_probe.argtypes
 lib.sprite_pack_resident_model_cached.argtypes=lib.sprite_pack_probe.argtypes
 forbidden=ctypes.c_int.in_dll(lib,'pack_io_forbidden');forbidden.value=1
 name=b'assets/game/plants_anim/Tiny/Idle__part000.png';got=ctypes.c_ulonglong()
 assert lib.sprite_pack_probe_cached(name,ctypes.byref(got))==-1
 forbidden.value=0;assert lib.sprite_pack_probe(name,ctypes.byref(got))==1
 forbidden.value=1
 assert lib.sprite_pack_probe_cached(name,ctypes.byref(got))==1 and got.value==262144
 assert lib.sprite_pack_probe_cached(b'assets/game/plants_anim/Indexed/Idle__part000.png',ctypes.byref(got))==-1
 assert lib.sprite_pack_probe_cached(b'missing',ctypes.byref(got))==0
 forbidden.value=0
 for _ in range(2):
  for name,mode,size,want in samples:
   got=ctypes.c_ulonglong();assert lib.sprite_pack_probe(('assets/game/plants_anim/'+name+'/Idle__part000.png').encode(),ctypes.byref(got))==1
   assert got.value==want,(name,got.value,want)
   resident=ctypes.c_ulonglong();forbidden.value=1
   assert lib.sprite_pack_resident_model_cached(('assets/game/plants_anim/'+name+'/Idle__part000.png').encode(),ctypes.byref(resident))==1
   w,h=size;pixels=((w+7)//8*8)*h;rgba=((pixels*4+262143)//262144)*262144;indexed=((pixels+262143)//262144)*262144+262144
   expected=((pixels+262143)//262144)*262144+4096 if mode=='P' and indexed-262144+4096<rgba else rgba
   assert resident.value==expected,(name,resident.value,expected)
   forbidden.value=0
 lib.sprite_pack_reset()
 print('PASS Vita allocation model: P8 pixels + palette, medium-page P8 saving, small-page RGBA fallback, compact-palette equal-cost indexed selection, RGBA stride padding, cached pack headers, cached-only metadata forbids fopen/fread/fseek; no GPU emulation')
