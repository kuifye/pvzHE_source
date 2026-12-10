from pathlib import Path
import ctypes,subprocess,tempfile
R=Path(__file__).resolve().parents[2];PC=R.parent/'pvzpsv-pc'
stub=r'''
#include <vita2d.h>
#include <psp2/io/stat.h>
#include <stdlib.h>
#include <string.h>
int sprite_clear_png_palette(void *p,size_t n){(void)p;(void)n;return 0;}
unsigned int sprite_clear_transparent_texture(vita2d_texture *t){(void)t;return 0;}
static int data_present=1,pack_present=0,kind;
static char last[512],key[512];
void configure(int d,int p){data_present=d;pack_present=p;kind=0;last[0]=key[0]=0;}
const char *last_path(void){return last;}const char *last_key(void){return key;}int last_kind(void){return kind;}
int sceIoGetstat(const char *p,SceIoStat *s){(void)s;return data_present && !strncmp(p,"ux0:data/PVZH/",14)?0:-1;}
int sprite_pack_probe(const char *p,unsigned long long *n){(void)n;strncpy(key,p,511);return pack_present;}
void *sprite_pack_read(const char *p,size_t *n){(void)p;*n=1;return malloc(1);}
vita2d_texture *vita2d_load_PNG_file(const char *p){strncpy(last,p,511);kind=1;return (vita2d_texture*)1;}
vita2d_texture *vita2d_load_PNG_buffer(const void *p){(void)p;kind=2;return (vita2d_texture*)2;}
vita2d_font *vita2d_load_font_file(const char *p){strncpy(last,p,511);kind=3;return (vita2d_font*)3;}
'''
with tempfile.TemporaryDirectory() as t:
 d=Path(t);(d/'stub.c').write_text(stub)
 subprocess.run(['gcc','-shared','-fPIC','-std=c11','-I'+str(PC/'include'),'-I'+str(R/'native/src/rendering'),'-I'+str(R/'native/src/animation'),str(R/'native/src/rendering/asset_path.c'),str(R/'native/src/animation/animation_data_path.c'),str(d/'stub.c'),'-o',str(d/'asset.so')],check=True)
 lib=ctypes.CDLL(str(d/'asset.so'))
 for fn in ['last_path','last_key']:getattr(lib,fn).restype=ctypes.c_char_p
 for fn in ['asset_load_png','asset_load_font']:getattr(lib,fn).argtypes=[ctypes.c_char_p];getattr(lib,fn).restype=ctypes.c_void_p
 for old,new in [(b'app0:assets/game/menu/options.png',b'ux0:data/PVZH/assets/game/menu/options.png'),(b'assets/game/pick/card.png',b'ux0:data/PVZH/assets/game/pick/card.png'),(b'ux0:data/PVZH/assets/game/menu/options.png',b'ux0:data/PVZH/assets/game/menu/options.png')]:
  lib.configure(1,0);assert lib.asset_load_png(old)==1;assert lib.last_path()==new
 lib.configure(0,0);lib.asset_load_png(b'app0:assets/game/menu/options.png');assert lib.last_path()==b'app0:assets/game/menu/options.png'
 lib.configure(1,0);lib.asset_load_font(b'app0:assets/pvz_fzjz.ttf');assert lib.last_path()==b'ux0:data/PVZH/assets/pvz_fzjz.ttf'
 lib.configure(1,1);assert lib.asset_load_png(b'app0:assets/game/npc/dave/Idle__part000.png')==2;assert lib.last_key()==b'assets/game/npc/dave/Idle__part000.png'
 lib.configure(1,0);lib.asset_load_png(b'custom/file.png');assert lib.last_path()==b'custom/file.png'
 assert not lib.asset_load_png(None) and not lib.asset_load_font(None)
 print('PASS external PNG/font routing, packed direct loads, legacy fallback and null paths')
