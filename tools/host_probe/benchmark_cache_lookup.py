"""Compare real cache lookups with a linear-scan control on synthetic hits.

Host-only: fake PNG decoding and no GPU; this does not measure Vita frame rate.
"""
from pathlib import Path
import os
import subprocess
import tempfile
from pvztool.paths import ROOT

LINEAR = r"""
static vita2d_texture *lookup(const char *rel, int *known) {
    for (int i=0;i<PNG_SPRITE_CACHE_LIMIT;i++) {
        ++g_metrics.lookup_steps;
        if(g_cache[i].valid && !strcmp(g_cache[i].key,rel)) {
            g_cache[i].last=++g_seq; ++g_metrics.hits; *known=1; return g_cache[i].tex;
        }
    }
    *known=0; return NULL;
}
"""
PROBE=r"""
#include <stdio.h>
#include <time.h>
#include "png_sprite_cache.h"
struct vita2d_texture { int id; }; static struct vita2d_texture tex[128]; static int loads;
unsigned long long sceKernelGetProcessTimeWide(void){return 0;}
int animation_data_path(char *p,size_t n,const char *r){(void)r; return snprintf(p,n,"valid.png")<(int)n;}
vita2d_texture *vita2d_load_PNG_file(const char *p){(void)p;return &tex[loads++];}
unsigned vita2d_texture_get_width(vita2d_texture *t){(void)t;return 16;}
unsigned vita2d_texture_get_height(vita2d_texture *t){(void)t;return 8;}
int texture_retire(vita2d_texture *t,unsigned long long b){(void)t;(void)b;return 1;}
unsigned long long texture_retire_pending_bytes(void){return 0;}
void texture_retire_flush(void){}
int main(void){
    char keys[100][48]; png_sprite_cache_init();
    for(int i=0;i<100;i++){snprintf(keys[i],48,"zombies/test/character_%03d_walk__part000.png",i);png_sprite_texture(keys[i],4);png_sprite_cache_prepare();}
    const int counts[5]={10,30,60,100,100};
    for(int c=0;c<5;c++){
        PngSpriteCacheStats before,after; png_sprite_cache_metrics(&before);
        clock_t start=clock(); unsigned hits=0;
        for(int frame=0;frame<10000;frame++) for(int i=0;i<counts[c];i++)
            hits+=png_sprite_texture(keys[(i*17+frame)%100],4)!=0;
        double seconds=(double)(clock()-start)/CLOCKS_PER_SEC; png_sprite_cache_metrics(&after);
        printf("%c n=%d calls=%u steps=%llu cpu_ms=%.3f\n",'A'+c,counts[c],hits,after.lookup_steps-before.lookup_steps,seconds*1000);
    }
    return 0;
}
"""
def main():
    source=(ROOT/'native/src/animation/png_sprite_cache.c').read_text()
    a=source.index('static vita2d_texture *lookup('); b=source.index('static void request(',a)
    with tempfile.TemporaryDirectory() as temp:
        p=Path(temp); (p/'psp2/kernel').mkdir(parents=True)
        (p/'psp2/kernel/processmgr.h').write_text('unsigned long long sceKernelGetProcessTimeWide(void);\n')
        (p/'vita2d.h').write_text('typedef struct vita2d_texture vita2d_texture;\nvita2d_texture *vita2d_load_PNG_file(const char *);\nunsigned vita2d_texture_get_width(vita2d_texture *);\nunsigned vita2d_texture_get_height(vita2d_texture *);\n')
        (p/'valid.png').write_bytes(bytes.fromhex('89504e470d0a1a0a0000000d494844520000001000000008'))
        (p/'probe.c').write_text(PROBE)
        for name,code in [('linear',source[:a]+LINEAR+source[b:]),('hash',source)]:
            (p/'cache.c').write_text(code)
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O2','-I',str(p),'-I',str(ROOT/'native/src/animation'),str(p/'probe.c'),str(p/'cache.c'),'-o',str(p/name)],check=True)
            print(name,flush=True)
            subprocess.run([str(p/name)],cwd=p,check=True)
if __name__=='__main__': main()
