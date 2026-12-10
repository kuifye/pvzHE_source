from pathlib import Path
import tempfile,subprocess
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as name:
 d=Path(name);(d/'psp2/kernel').mkdir(parents=True)
 (d/'vita2d.h').write_text('''#ifndef VITA_STUB
#define VITA_STUB
#define SCE_GXM_TEXTURE_FORMAT_P8_ABGR 1
#define SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW 7
typedef struct {unsigned stride,height,format;char pixels[32],palette[32];} vita2d_texture;
unsigned vita2d_texture_get_stride(const vita2d_texture*);
unsigned vita2d_texture_get_height(const vita2d_texture*);
unsigned vita2d_texture_get_format(const vita2d_texture*);
void *vita2d_texture_get_datap(const vita2d_texture*);
void *vita2d_texture_get_palette(const vita2d_texture*);
#endif
''')
 (d/'psp2/kernel/sysmem.h').write_text('typedef struct {unsigned size;void *mappedBase;unsigned mappedSize,type;} SceKernelMemBlockInfo;\nint sceKernelGetMemBlockInfoByAddr(void*,SceKernelMemBlockInfo*);')
 (d/'psp2/kernel/processmgr.h').write_text('unsigned long long sceKernelGetProcessTimeWide(void);')
 (d/'test.c').write_text(r'''
#include <assert.h>
#include <stdio.h>
#include "texture_memory.c"
static vita2d_texture texture={64,3,1,{0},{0}};
static int fail,shared;static unsigned data_size=262144,palette_size=262144,data_type=7,palette_type=7;
unsigned vita2d_texture_get_stride(const vita2d_texture*t){return t->stride;}
unsigned vita2d_texture_get_height(const vita2d_texture*t){return t->height;}
unsigned vita2d_texture_get_format(const vita2d_texture*t){return t->format;}
void *vita2d_texture_get_datap(const vita2d_texture*t){return (void*)t->pixels;}
void *vita2d_texture_get_palette(const vita2d_texture*t){return (void*)t->palette;}
int sceKernelGetMemBlockInfoByAddr(void *p,SceKernelMemBlockInfo *out){if(fail)return -1;int palette=p==texture.palette;out->mappedBase=shared?(void*)&texture:p;out->mappedSize=palette?palette_size:data_size;out->type=palette?palette_type:data_type;return 0;}
int main(void){TextureMemory m=texture_memory_allocation(&texture);assert(!m.estimated&&m.total==524288&&m.cdram==524288&&!m.other);
 palette_size=4096;palette_type=8;m=texture_memory_allocation(&texture);assert(!m.estimated&&m.total==266240&&m.cdram==262144&&m.other==4096);
 data_size=4096;data_type=8;m=texture_memory_allocation(&texture);assert(m.total==8192&&!m.cdram&&m.other==8192);
 shared=1;m=texture_memory_allocation(&texture);assert(m.total==4096&&m.other==4096);shared=0;
 fail=1;m=texture_memory_allocation(&texture);assert(m.estimated&&m.total==524288&&m.cdram==524288);
 texture.format=2;m=texture_memory_allocation(&texture);assert(m.total==262144);m=texture_memory_allocation(NULL);assert(!m.total);
 puts("PASS actual GPU allocations: CDRAM/USER/mixed palette, shared block deduplication, conservative fallback");}
''')
 subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-DPVZ_VITA_BUILD=1','-I'+str(d),'-I'+str(R/'native/src/rendering'),str(d/'test.c'),'-o',str(d/'test')],check=True)
 subprocess.run([str(d/'test')],check=True)
