from pathlib import Path
import subprocess,tempfile,ctypes,io
from PIL import Image
R=Path(__file__).resolve().parents[2];PC=R.parent/'pvzpsv-pc'
with tempfile.TemporaryDirectory() as t:
 d=Path(t);(d/'stubs.c').write_text('''#include <vita2d.h>
void *vita2d_texture_get_datap(const vita2d_texture *t){(void)t;return 0;}
int vita2d_texture_get_width(const vita2d_texture *t){(void)t;return 0;}
int vita2d_texture_get_height(const vita2d_texture *t){(void)t;return 0;}
unsigned int vita2d_texture_get_stride(const vita2d_texture *t){(void)t;return 0;}
SceGxmTextureFormat vita2d_texture_get_format(const vita2d_texture *t){(void)t;return SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR;}
''')
 subprocess.run(['gcc','-shared','-fPIC','-I'+str(PC/'include'),'-I'+str(R/'native/src/rendering'),str(R/'native/src/rendering/sprite_desaturate.c'),str(d/'stubs.c'),'-lz','-o',str(d/'pixels.so')],check=True)
 lib=ctypes.CDLL(str(d/'pixels.so'));lib.sprite_clear_transparent_rgba.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint];lib.sprite_clear_png_palette.argtypes=[ctypes.c_void_p,ctypes.c_size_t]
 raw=bytearray([220,70,130,0,10,20,30,1,40,50,60,255]+[99]*20)
 b=(ctypes.c_ubyte*len(raw)).from_buffer(raw);lib.sprite_clear_transparent_rgba(b,3,1,32)
 assert raw[:4]==bytes([0,0,0,0]);assert raw[4:12]==bytes([10,20,30,1,40,50,60,255]);assert raw[12:]==bytes([99]*20)
 im=Image.new('P',(3,1));im.putpalette([220,70,130,10,20,30,40,50,60]+[0]*759);im.putdata([0,1,2]);im.info['transparency']=bytes([0,1,255]);o=io.BytesIO();im.save(o,format='PNG');data=bytearray(o.getvalue());b=(ctypes.c_ubyte*len(data)).from_buffer(data)
 assert lib.sprite_clear_png_palette(b,len(data))==1
 with Image.open(io.BytesIO(data)) as check:
  rgba=list(check.convert('RGBA').getdata());assert rgba==[(0,0,0,0),(10,20,30,1),(40,50,60,255)]
 print('PASS transparent RGB/palette cleanup; alpha, visible colors, stride padding and PNG CRC preserved')
 # Include the actual audio thread and model an asynchronously consumed buffer.
 (d/'audio_test.c').write_text('''#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "audio.c"
static const int16_t *previous;static int16_t snapshot[AUDIO_GRAIN*2];static int outputs;
void audio_bgm_render(int16_t *p,int frames){for(int i=0;i<frames*2;i++)p[i]=(int16_t)(outputs+1);}
void audio_sfx_mix(int16_t *p,int frames){(void)p;(void)frames;}
int sceAudioOutOutput(SceUID port,const void *p){(void)port;
 if(previous){assert(previous!=p);assert(!memcmp(previous,snapshot,sizeof(snapshot)));}
 memcpy(snapshot,p,sizeof(snapshot));previous=p;if(++outputs==16)g_quit=1;return 0;}
int sceKernelLockMutex(SceUID a,int b,void *c){(void)a;(void)b;(void)c;return 0;}
int sceKernelUnlockMutex(SceUID a,int b){(void)a;(void)b;return 0;}
void sceKernelDelayThread(unsigned int t){(void)t;}
int main(void){g_quit=0;audio_thread(0,0);assert(outputs==16);puts("PASS submitted audio buffers remain intact until consumed");}
''')
 subprocess.run(['gcc','-O2','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-I'+str(PC/'include'),'-I'+str(R/'native/src/audio'),str(d/'audio_test.c'),'-o',str(d/'audio_test')],check=True)
 subprocess.run([str(d/'audio_test')],check=True)
