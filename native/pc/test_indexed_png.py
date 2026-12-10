from pathlib import Path
import subprocess,tempfile,ctypes,io
from PIL import Image
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as td:
 d=Path(td)
 for name in ['png.h','pngconf.h','pnglibconf.h']:
  (d/name).write_bytes((Path('/home/x99/misc/env/vitasdk/arm-vita-eabi/include')/name).read_bytes())
 (d/'vita2d.h').write_text('''#pragma once
#include <stdint.h>
#define SCE_GXM_TEXTURE_FORMAT_P8_ABGR 9
#define SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR 10
typedef struct {unsigned w,h,stride,format;unsigned char *data,*palette;} vita2d_texture;
vita2d_texture *vita2d_create_empty_texture_format(unsigned,unsigned,unsigned);
void vita2d_free_texture(vita2d_texture*);
void *vita2d_texture_get_datap(const vita2d_texture*);
void *vita2d_texture_get_palette(const vita2d_texture*);
unsigned vita2d_texture_get_stride(const vita2d_texture*);
unsigned vita2d_texture_get_width(const vita2d_texture*);
unsigned vita2d_texture_get_height(const vita2d_texture*);
unsigned vita2d_texture_get_format(const vita2d_texture*);
vita2d_texture *vita2d_load_PNG_buffer(const void*);
''')
 (d/'mock.c').write_text('''#include <stdlib.h>
#include <string.h>
#include "vita2d.h"
vita2d_texture *vita2d_create_empty_texture_format(unsigned w,unsigned h,unsigned f){vita2d_texture *t=calloc(1,sizeof(*t));t->w=w;t->h=h;t->format=f;t->stride=(w+7)&~7;t->data=calloc(t->stride,h);t->palette=calloc(256,4);return t;}
void vita2d_free_texture(vita2d_texture*t){free(t->data);free(t->palette);free(t);}
void *vita2d_texture_get_datap(const vita2d_texture*t){return t->data;}
void *vita2d_texture_get_palette(const vita2d_texture*t){return t->palette;}
unsigned vita2d_texture_get_stride(const vita2d_texture*t){return t->stride;}
unsigned vita2d_texture_get_width(const vita2d_texture*t){return t->w;}
unsigned vita2d_texture_get_height(const vita2d_texture*t){return t->h;}
unsigned vita2d_texture_get_format(const vita2d_texture*t){return t->format;}
vita2d_texture *vita2d_load_PNG_buffer(const void*p){(void)p;return NULL;}
uint32_t sample(const vita2d_texture*t,unsigned x,unsigned y){uint32_t c;memcpy(&c,t->palette+t->data[y*t->stride+x]*4,4);return c;}
''')
 subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror','-DPVZ_VITA_BUILD=1','-I'+str(d),'-I'+str(R/'native/src/rendering'),str(R/'native/src/rendering/indexed_png.c'),str(R/'native/src/rendering/sprite_desaturate.c'),str(d/'mock.c'),'-l:libpng16.so.16','-lz','-o',str(d/'indexed.so')],check=True)
 lib=ctypes.CDLL(str(d/'indexed.so'));lib.sprite_load_png_buffer.argtypes=[ctypes.c_void_p,ctypes.c_size_t];lib.sprite_load_png_buffer.restype=ctypes.c_void_p
 lib.sample.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_uint];lib.sample.restype=ctypes.c_uint32
 lib.vita2d_free_texture.argtypes=[ctypes.c_void_p];lib.sprite_desaturate_texture.argtypes=[ctypes.c_void_p,ctypes.c_int]
 for bits in [1,2,4,8]:
  colors=1<<bits;im=Image.new('P',(513,513));palette=[]
  for i in range(256):palette.extend((i,(i*3)%256,(i*7)%256))
  im.putpalette(palette);im.putdata([(x+y)%colors for y in range(513) for x in range(513)]);im.info['transparency']=bytes([0,128]+[255]*(colors-2))
  stream=io.BytesIO();im.save(stream,format='PNG',bits=bits);raw=stream.getvalue();data=ctypes.create_string_buffer(raw);t=lib.sprite_load_png_buffer(data,len(raw));assert t
  expected=im.convert('RGBA')
  for y in range(0,513,29):
   for x in range(0,513,17):
    rgba=expected.getpixel((x,y));rgba=rgba if rgba[3] else (0,0,0,0)
    assert lib.sample(t,x,y)==int.from_bytes(bytes(rgba),'little')
  lib.sprite_desaturate_texture(t,256)
  for y in range(0,513,29):
   for x in range(0,513,17):
    rgba=expected.getpixel((x,y));v=lib.sample(t,x,y).to_bytes(4,'little');assert v[0]==v[1]==v[2] and v[3]==rgba[3]
  lib.vita2d_free_texture(t)
  assert not lib.sprite_load_png_buffer(data,len(raw)-10)
 print('PASS P8 indexed 1/2/4/8-bit PNGs, odd strides, partial/zero alpha, palette grayscale, truncated data rejection')
