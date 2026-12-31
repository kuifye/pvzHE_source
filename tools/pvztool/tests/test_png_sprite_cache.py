"""Exercise the real cache with fake Vita I/O; no GPU is involved."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT

PROBE = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "png_sprite_cache.h"
struct vita2d_texture { int id; };
static struct vita2d_texture textures[512];
static int loads, retired, fail_next;
static char last_request[160];
static unsigned long long pending;
unsigned long long sceKernelGetProcessTimeWide(void) { static unsigned long long n; return ++n; }
int animation_data_path(char *out, size_t size, const char *rel) { snprintf(last_request,sizeof(last_request),"%s",rel); return snprintf(out,size,"%s",strstr(rel,"absent__part") ? "missing.png" : "valid.png") < (int)size; }
vita2d_texture *vita2d_load_PNG_file(const char *path) {
    ++loads;
    (void)path;
    if (fail_next) { fail_next=0; return NULL; }
    return &textures[loads];
}
unsigned vita2d_texture_get_width(vita2d_texture *t) { (void)t; return 16; }
unsigned vita2d_texture_get_height(vita2d_texture *t) { (void)t; return 8; }
int texture_retire(vita2d_texture *t, unsigned long long bytes) { assert(t && bytes); ++retired; pending+=bytes; return 1; }
unsigned long long texture_retire_pending_bytes(void) { return pending; }
void texture_retire_flush(void) { pending=0; }
int main(void) {
    int local, count;
    png_sprite_cache_init();
    assert(!png_sprite_texture("ordinary.png",1));
    assert(!png_sprite_texture_urgent("urgent1.png",1));
    assert(!png_sprite_texture_urgent("urgent2.png",1));
    assert(!png_sprite_texture_urgent("urgent3.png",1));
    png_sprite_cache_prepare(); assert(strstr(last_request,"urgent1.png"));
    (void)png_sprite_texture("ordinary.png",1);
    (void)png_sprite_texture_urgent("urgent2.png",1);
    (void)png_sprite_texture_urgent("urgent3.png",1);
    png_sprite_cache_prepare(); assert(strstr(last_request,"urgent2.png"));
    (void)png_sprite_texture("ordinary.png",1);
    (void)png_sprite_texture_urgent("urgent3.png",1);
    png_sprite_cache_prepare(); assert(strstr(last_request,"ordinary.png"));
    png_sprite_cache_init(); loads=0;
    assert(!png_sprite_texture("first.png",1));
    assert(!png_sprite_texture("stale.png",1));
    png_sprite_cache_prepare(); assert(strstr(last_request,"first.png"));
    assert(!png_sprite_texture("current.png",1));
    png_sprite_cache_prepare(); assert(strstr(last_request,"current.png"));
    loads=0; png_sprite_cache_init();
    assert(!png_sprite_page("zombies/a.png", 8, 5, &local, &count));
    assert(!png_sprite_page("zombies/a.png", 8, 5, &local, &count));
    assert(loads == 0); /* Drawing must not decode; duplicate requests coalesce. */
    png_sprite_cache_begin_draw();
    png_sprite_cache_prepare(); assert(loads == 0);
    png_sprite_cache_end_draw();
    png_sprite_cache_prepare(); assert(loads == 1);
    assert(png_sprite_page("zombies/a.png", 8, 5, &local, &count));
    assert(local == 1 && count == 4);
    png_sprite_cache_prepare(); assert(loads == 1);
    assert(!png_sprite_page("zombies/absent.png", 2, 0, &local, &count));
    png_sprite_cache_prepare(); assert(loads == 1);
    assert(!png_sprite_page("zombies/absent.png", 2, 0, &local, &count));
    png_sprite_cache_prepare(); assert(loads == 2);
    assert(png_sprite_page("zombies/absent.png", 2, 0, &local, &count));
    assert(count == 2); /* Missing page falls back only after it is confirmed absent. */
    fail_next=1;
    assert(!png_sprite_texture("transient.png",1)); png_sprite_cache_prepare();
    for(int i=0;i<30;i++) {
        assert(!png_sprite_texture("transient.png",1)); png_sprite_cache_prepare();
    }
    assert(loads==3); /* Failed decode is not retried every frame. */
    assert(!png_sprite_texture("transient.png",1)); png_sprite_cache_prepare();
    assert(png_sprite_texture("transient.png",1)); /* Retry after cooldown. */
#if PNG_SPRITE_BUDGET_BYTES == 4096
    for (int i=0;i<270;i++) {
        char key[40]; snprintf(key,sizeof(key),"other/%d.png",i);
        assert(!png_sprite_texture(key,1)); png_sprite_cache_prepare();
        assert(png_sprite_texture(key,1));
    }
    assert(retired > 0);
    PngSpriteCacheStats stats; png_sprite_cache_metrics(&stats);
    assert(stats.loads == 273 && stats.failures == 2 && stats.evictions > 0);
    assert(stats.header_reads==275 && stats.decode_attempts==274);
    assert(stats.resident_bytes + pending <= 4096ULL);
#else
    PngSpriteCacheStats stats;
#endif
    png_sprite_cache_init(); loads=0;
    assert(!png_sprite_page("zombies/near.png",8,0,&local,&count));
    png_sprite_cache_prepare(); assert(loads==1);
    int shown=-1;
    assert(!png_sprite_page_aligned("zombies/near.png",8,5,&local,&count,&shown,0));
    assert(png_sprite_page_aligned("zombies/near.png",8,5,&local,&count,&shown,1));
    assert(shown==3);
    assert(local==3 && count==4 && loads==1); /* Prior page while pending. */
    assert(!png_sprite_page_cached("zombies/near.png",8,5,&local,&count));
    assert(png_sprite_page_cached("zombies/near.png",8,3,&local,&count));
    assert(local==3 && count==4);
    png_sprite_cache_prepare(); assert(loads==2);
    assert(png_sprite_page("zombies/near.png",8,5,&local,&count));
    assert(local==1 && count==4);
    assert(!png_sprite_page("zombies/unrelated.png",8,0,&local,&count));
#if PNG_SPRITE_BUDGET_BYTES > 4096
    /* Deliberate hash-bucket collision: both keys remain independently found. */
    png_sprite_cache_init(); loads=0; pending=0;
    char keys[512][32]; int seen[512];
    for(int i=0;i<512;i++) seen[i]=-1;
    int first=-1,second=-1;
    for(int i=0;i<512 && second<0;i++) {
        snprintf(keys[i],sizeof(keys[i]),"collision/%d",i);
        uint32_t h=2166136261u;
        for(const char *p=keys[i];*p;p++) { h^=(unsigned char)*p; h*=16777619u; }
        int bucket=h%512;
        if(seen[bucket]>=0) {first=seen[bucket];second=i;} else seen[bucket]=i;
    }
    assert(first>=0 && second>=0);
    assert(!png_sprite_texture(keys[first],1)); png_sprite_cache_prepare();
    vita2d_texture *one=png_sprite_texture(keys[first],1); assert(one);
    assert(!png_sprite_texture(keys[second],1)); png_sprite_cache_prepare();
    vita2d_texture *two=png_sprite_texture(keys[second],1); assert(two && two!=one);
    assert(png_sprite_texture(keys[first],1)==one);
    /* 100 visible zombies share 40 pages. Every requested page should load
     * once despite repeated lookups and a one-page-per-frame service rate. */
    png_sprite_cache_init(); loads=0; pending=0;
    for(int tick=0;tick<45;tick++) {
        png_sprite_cache_prepare();
        for(int entity=0;entity<100;entity++) {
            char path[48]; snprintf(path,sizeof(path),"crowd/%d.png",entity%40);
            (void)png_sprite_texture(path,1);
        }
    }
    assert(loads==40);
    png_sprite_cache_metrics(&stats);
    assert(stats.loads==40 && stats.evictions==0 && stats.hits>2000 && stats.lookup_steps<6000);
#endif
    return 0;
}
"""
class CacheTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_deferred_loading_and_fallback(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)
            (p/'psp2/kernel').mkdir(parents=True)
            (p/'psp2/kernel/processmgr.h').write_text('unsigned long long sceKernelGetProcessTimeWide(void);\n')
            (p/'vita2d.h').write_text('typedef struct vita2d_texture vita2d_texture;\nvita2d_texture *vita2d_load_PNG_file(const char *);\nunsigned vita2d_texture_get_width(vita2d_texture *);\nunsigned vita2d_texture_get_height(vita2d_texture *);\n')
            (p/'probe.c').write_text(PROBE)
            (p/'valid.png').write_bytes(bytes.fromhex('89504e470d0a1a0a0000000d494844520000001000000008'))
            for budget in (4096,262144):
                subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Werror',f'-DPNG_SPRITE_BUDGET_BYTES={budget}','-I',str(p),'-I',str(ROOT/'native/src/animation'),str(p/'probe.c'),str(ROOT/'native/src/animation/png_sprite_cache.c'),'-o',str(p/'probe')],check=True)
                subprocess.run([str(p/'probe')],check=True,cwd=p)
