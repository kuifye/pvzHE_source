from pathlib import Path
import tempfile,subprocess
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as name:
 d=Path(name);(d/'psp2/kernel').mkdir(parents=True)
 (d/'vita2d.h').write_text('''#include <stddef.h>
#ifndef VITA_STUB
#define VITA_STUB
typedef unsigned SceGxmTextureFormat;
#define SCE_GXM_TEXTURE_FORMAT_P8_ABGR 1
#define SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR 2
typedef struct {unsigned w,h,stride,format;unsigned char *pixels,palette[1024];} vita2d_texture;
vita2d_texture *vita2d_create_empty_texture_format(unsigned,unsigned,unsigned);
void vita2d_free_texture(vita2d_texture*);
void *vita2d_texture_get_datap(const vita2d_texture*);
void *vita2d_texture_get_palette(const vita2d_texture*);
unsigned vita2d_texture_get_width(const vita2d_texture*);
unsigned vita2d_texture_get_height(const vita2d_texture*);
unsigned vita2d_texture_get_stride(const vita2d_texture*);
unsigned vita2d_texture_get_format(const vita2d_texture*);
#endif
''')
 (d/'psp2/kernel/processmgr.h').write_text('unsigned long long sceKernelGetProcessTimeWide(void);')
 (d/'psp2/kernel/sysmem.h').write_text('typedef struct {unsigned size,size_user,size_cdram,size_phycont;} SceKernelFreeMemorySizeInfo;\nint sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo*);')
 (d/'malloc.h').write_text('struct mallinfo {int fordblks;};\nstruct mallinfo mallinfo(void);')
 (d/'test.c').write_text(r'''
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "decoded_page_cache.c"
static int free_heap;
struct mallinfo mallinfo(void){struct mallinfo m={free_heap};return m;}
static unsigned free_user=128u*1024*1024;static int fail_gpu,bad_stride,missing_palette,loop_active;
static int priority(const char *key){return loop_active&&!strcmp(key,"hot-loop")?1:0;}
unsigned long long sceKernelGetProcessTimeWide(void){static unsigned long long now;return ++now;}
int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo *m){m->size_user=free_user;return 0;}
vita2d_texture *vita2d_create_empty_texture_format(unsigned w,unsigned h,unsigned format){if(fail_gpu)return NULL;vita2d_texture *t=calloc(1,sizeof(*t));t->w=w;t->h=h;t->format=format;t->stride=((w+7)&~7)*(format==1?1:4);t->pixels=calloc(h,t->stride);return t;}
void vita2d_free_texture(vita2d_texture*t){free(t->pixels);free(t);}
void *vita2d_texture_get_datap(const vita2d_texture*t){return t->pixels;}
void *vita2d_texture_get_palette(const vita2d_texture*t){return missing_palette ? NULL : (void*)t->palette;}
unsigned vita2d_texture_get_width(const vita2d_texture*t){return t->w;}
unsigned vita2d_texture_get_height(const vita2d_texture*t){return t->h;}
unsigned vita2d_texture_get_stride(const vita2d_texture*t){return t->stride + bad_stride;}
unsigned vita2d_texture_get_format(const vita2d_texture*t){return t->format;}
static void equal(vita2d_texture*a,vita2d_texture*b){assert(b);assert(a->w==b->w&&a->h==b->h&&a->stride==b->stride&&a->format==b->format);assert(!memcmp(a->pixels,b->pixels,a->stride*a->h));if(a->format==1)assert(!memcmp(a->palette,b->palette,1024));}
int main(void){decoded_page_cache_reset();decoded_page_cache_budget(4096);unsigned long long gpu;
 vita2d_texture *rgba=vita2d_create_empty_texture_format(9,3,2);for(unsigned i=0;i<rgba->stride*rgba->h;i++)rgba->pixels[i]=(unsigned char)(i*29);
 decoded_page_cache_store("body/Walk__part000.png",rgba,262144,262144);vita2d_texture *copy=decoded_page_cache_restore("body/Walk__part000.png");equal(rgba,copy);vita2d_free_texture(copy);
 assert(!decoded_page_cache_probe("body/Walk__part000.png@gray",&gpu));decoded_page_cache_store("body/Walk__part000.png@gray",rgba,262144,262144);assert(decoded_page_cache_probe("body/Walk__part000.png@gray",&gpu)&&gpu==262144);
 vita2d_texture *indexed=vita2d_create_empty_texture_format(17,5,1);for(unsigned i=0;i<indexed->stride*indexed->h;i++)indexed->pixels[i]=(unsigned char)i;for(unsigned i=0;i<1024;i++)indexed->palette[i]=(unsigned char)(i*13);
 decoded_page_cache_store("armor/Walk__part001.png",indexed,524288,266240);copy=decoded_page_cache_restore("armor/Walk__part001.png");equal(indexed,copy);vita2d_free_texture(copy);
 decoded_page_cache_store("armor/Walk__part001.png",indexed,524288,266240);
 fail_gpu=1;assert(!decoded_page_cache_restore("armor/Walk__part001.png"));fail_gpu=0;
 assert(decoded_page_cache_probe("armor/Walk__part001.png",&gpu));
 bad_stride=1;assert(!decoded_page_cache_restore("armor/Walk__part001.png"));bad_stride=0;
 assert(protected_page==-1);
 assert(decoded_page_cache_probe("armor/Walk__part001.png",&gpu));
 missing_palette=1;assert(!decoded_page_cache_restore("armor/Walk__part001.png"));missing_palette=0;
 assert(protected_page==-1);
 assert(decoded_page_cache_probe("armor/Walk__part001.png",&gpu));
 decoded_page_cache_budget(1300);DecodedPageStats m;decoded_page_cache_stats(&m);assert(m.bytes<=1300);assert(m.evictions>0);assert(decoded_page_cache_probe("armor/Walk__part001.png",&gpu));
 decoded_page_cache_budget(0);decoded_page_cache_stats(&m);assert(m.bytes==0);assert(!decoded_page_cache_restore("armor/Walk__part001.png"));
 decoded_page_cache_budget(4096);free_user=1;decoded_page_cache_store("no-room",rgba,262144,262144);assert(!decoded_page_cache_probe("no-room",&gpu));free_user=128u*1024*1024;
 decoded_page_cache_store("preserved1",rgba,262144,262144);decoded_page_cache_store("preserved2",rgba,262144,262144);
 free_user=1;free_heap=64*1024*1024;decoded_page_cache_store("heap-room",rgba,262144,262144);assert(find("heap-room",hash_key("heap-room"))>=0);
 free_heap=0;decoded_page_cache_store("no-gain",rgba,262144,262144);assert(find("no-gain",hash_key("no-gain"))<0);assert(find("heap-room",hash_key("heap-room"))>=0);assert(find("preserved2",hash_key("preserved2"))>=0);
 free_user=128u*1024*1024;
 decoded_page_cache_store("scene",rgba,262144,262144);decoded_page_cache_reset();assert(!decoded_page_cache_probe("scene",&gpu));assert(decoded_page_cache_get_budget()==4096);
 decoded_page_cache_reset();decoded_page_cache_budget(384);decoded_page_cache_set_priority(priority);loop_active=1;
 decoded_page_cache_store("hot-loop",rgba,262144,262144);decoded_page_cache_store("cold-action",rgba,262144,262144);decoded_page_cache_store("new-action",rgba,262144,262144);
 assert(find("hot-loop",hash_key("hot-loop"))>=0&&find("cold-action",hash_key("cold-action"))<0);
 loop_active=0;decoded_page_cache_store("another-action",rgba,262144,262144);assert(find("hot-loop",hash_key("hot-loop"))<0);decoded_page_cache_set_priority(NULL);decoded_page_cache_reset();
 decoded_page_cache_budget(4096);
 decoded_page_cache_store("reused",rgba,262144,262144);
 for(int i=0;i<16;i++){
    copy=decoded_page_cache_restore("reused");equal(rgba,copy);
    decoded_page_cache_mark_resident("reused");
    decoded_page_cache_store("reused",copy,262144,262144);
    vita2d_free_texture(copy);
 }
 decoded_page_cache_stats(&m);
 assert(m.stores==1 && m.hits==16 && m.reused_stores==16);
 assert(m.bytes==rgba->stride*rgba->h);
 decoded_page_cache_store("cpu-only",rgba,262144,262144);
 copy=decoded_page_cache_restore("reused");equal(rgba,copy);
 decoded_page_cache_mark_resident("reused");
 decoded_page_cache_budget(rgba->stride*rgba->h);
 assert(!decoded_page_cache_probe("reused",&gpu));
 assert(decoded_page_cache_probe("cpu-only",&gpu));
 vita2d_free_texture(copy);
 decoded_page_cache_reset();decoded_page_cache_budget(rgba->stride*rgba->h);
 decoded_page_cache_store("full-tier",rgba,262144,262144);
 vita2d_free_texture(decoded_page_cache_restore("full-tier"));
 decoded_page_cache_mark_resident("full-tier");
 assert(!decoded_page_cache_probe("full-tier",&gpu));
 puts("PASS reuse across 16 GPU reloads, CPU-only backup priority, original behavior when near capacity");
 vita2d_free_texture(rgba);vita2d_free_texture(indexed);puts("PASS decoded RAM tier: exact RGBA/P8/palette/stride, gray identity, allocation failure, LRU budget, low-memory reserve and scene reset");}
''')
 subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-DPVZ_DECODED_PAGE_CACHE=1','-DPVZ_VITA_BUILD=1','-I'+str(d),'-I'+str(R/'native/src/animation'),str(d/'test.c'),'-o',str(d/'test')],check=True)
 subprocess.run([str(d/'test')],check=True)
