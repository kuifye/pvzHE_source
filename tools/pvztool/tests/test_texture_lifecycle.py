"""Exercise the real cache and retirement queue together with a fake GPU."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT

PROBE=r"""
#include <assert.h>
#include <stdio.h>
#include "png_sprite_cache.h"
#include "texture_retire.h"
struct vita2d_texture { int live; };
static struct vita2d_texture textures[512]; static int loads,freed,waits,may_free;
unsigned long long sceKernelGetProcessTimeWide(void){return 1;}
int animation_data_path(char *p,size_t n,const char *r){(void)r;return snprintf(p,n,"valid.png")<(int)n;}
vita2d_texture *vita2d_load_PNG_file(const char *p){(void)p;assert(loads<512); textures[loads].live=1;return &textures[loads++];}
unsigned vita2d_texture_get_width(vita2d_texture *t){(void)t;return 16;}
unsigned vita2d_texture_get_height(vita2d_texture *t){(void)t;return 8;}
void vita2d_wait_rendering_done(void){waits++;may_free=1;}
void vita2d_free_texture(vita2d_texture *t){assert(may_free && t->live);t->live=0;freed++;}
int main(void){
    png_sprite_cache_init();
    for(int i=0;i<200;i++) {
        char name[48]; snprintf(name,sizeof(name),"zombies/test/%d.png",i);
        assert(!png_sprite_texture(name,1)); png_sprite_cache_prepare();
        assert(png_sprite_texture(name,1));
        may_free=0; texture_retire_finish_frame();
    }
    assert(loads==200 && freed<loads);
    may_free=0; png_sprite_cache_shutdown();
    assert(freed==loads && waits>0 && texture_retire_pending_bytes()==0);
    png_sprite_cache_shutdown(); assert(freed==loads);
    return 0;
}
"""
class TextureLifecycle(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_eviction_and_shutdown_wait_before_free(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/'psp2/kernel').mkdir(parents=True)
            (p/'psp2/kernel/processmgr.h').write_text('unsigned long long sceKernelGetProcessTimeWide(void);\n')
            (p/'vita2d.h').write_text('typedef struct vita2d_texture vita2d_texture;\nvita2d_texture *vita2d_load_PNG_file(const char *);\nunsigned vita2d_texture_get_width(vita2d_texture *);\nunsigned vita2d_texture_get_height(vita2d_texture *);\nvoid vita2d_wait_rendering_done(void);\nvoid vita2d_free_texture(vita2d_texture *);\n')
            (p/'valid.png').write_bytes(bytes.fromhex('89504e470d0a1a0a0000000d494844520000001000000008'))
            (p/'probe.c').write_text(PROBE)
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Werror','-DPNG_SPRITE_BUDGET_BYTES=4096','-I',str(p),'-I',str(ROOT/'native/src/animation'),str(p/'probe.c'),str(ROOT/'native/src/animation/png_sprite_cache.c'),str(ROOT/'native/src/animation/texture_retire.c'),'-o',str(p/'probe')],check=True)
            subprocess.run([str(p/'probe')],check=True,cwd=p)
