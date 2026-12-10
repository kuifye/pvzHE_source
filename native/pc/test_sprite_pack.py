from pathlib import Path
import ctypes,io,json,subprocess,tempfile,sys,zlib,struct
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'tools'))
from pvztool.sprite_pack import pack
from PIL import Image
libc=ctypes.CDLL(None);libc.free.argtypes=[ctypes.c_void_p]
def load(path,so):
 subprocess.run(['gcc','-shared','-fPIC','-O2','-std=c11','-DSPRITE_PACK_PATH="'+str(path)+'"','-I'+str(R/'native/src/animation'),str(R/'native/src/animation/sprite_pack.c'),'-lz','-o',str(so)],check=True)
 lib=ctypes.CDLL(str(so));lib.sprite_pack_probe.argtypes=[ctypes.c_char_p,ctypes.POINTER(ctypes.c_ulonglong)];lib.sprite_pack_read.argtypes=[ctypes.c_char_p,ctypes.POINTER(ctypes.c_size_t)];lib.sprite_pack_read.restype=ctypes.c_void_p
 return lib
def read(lib,name):
 n=ctypes.c_size_t();p=lib.sprite_pack_read(name.encode(),ctypes.byref(n))
 if not p:return None
 b=ctypes.string_at(p,n.value);libc.free(p);return b
with tempfile.TemporaryDirectory() as t:
 d=Path(t);data=d/'PVZH';data.mkdir()
 for name,color in [('First',(0,220,0,255)),('Copy',(0,220,0,255)),('Other',(255,20,0,120))]:
  p=data/'assets/game/plants_anim'/name/'Idle__part000.png';p.parent.mkdir(parents=True);Image.new('RGBA',(64,32),color).save(p)
 report=pack(data,True);assert report['unique_payloads']==2 and report['pages']==3
 lib=load(data/'sprite_pages.pak',d/'test.so');gpu=ctypes.c_ulonglong()
 for name in report['entries']:
  assert lib.sprite_pack_probe(name.encode(),ctypes.byref(gpu))==1 and gpu.value==64*32*4
  assert Image.open(io.BytesIO(read(lib,name))).size==(64,32)
 assert lib.sprite_pack_probe(b'missing',ctypes.byref(gpu))==0 and read(lib,'missing') is None
 name=next(iter(report['entries']));row=report['entries'][name];lib.sprite_pack_reset()
 p=data/'sprite_pages.pak';good=p.read_bytes();bad=bytearray(good);bad[row[1]+40]^=1;p.write_bytes(bad)
 assert lib.sprite_pack_probe(name.encode(),ctypes.byref(gpu))==1 and read(lib,name) is None
 lib.sprite_pack_reset();bad=bytearray(good);bad[12]^=1;p.write_bytes(bad)
 assert lib.sprite_pack_probe(name.encode(),ctypes.byref(gpu))<0
 lib.sprite_pack_reset();print('PASS native index, PNG buffer, dedup, absent path, corrupt payload and corrupt index')
 # Optionally verify an actual release: python test_sprite_pack.py /path/to/release
 if len(sys.argv)>1:
  O=Path(sys.argv[1]);lib=load(O/'PVZH/sprite_pages.pak',d/'real.so');m=json.loads((O/'packed-pages.json').read_text())['entries']
  for name,row in m.items():
   assert lib.sprite_pack_probe(name.encode(),ctypes.byref(gpu))==1
   b=read(lib,name);assert b is not None and len(b)==row[2] and zlib.crc32(b)==row[-1]
  lib.sprite_pack_reset();print('PASS native reader verified',len(m),'real packed pages')
