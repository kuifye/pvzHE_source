"""Exercise the boot UI cache and actual scene/shutdown paths with tiny GPU stubs."""
from pathlib import Path
import os
import subprocess
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
cache = (src / "animation/png_sprite_cache.c").read_text(encoding="utf-8")


def function(signature):
    i = cache.index(signature)
    return cache[i:cache.index("\n}", i)+2] + "\n"


code = r"""
#include <assert.h>
#include <stdlib.h>
#include <vita2d.h>
#define SCE_GXM_TEXTURE_FORMAT_P8_ABGR 1
void *vita2d_texture_get_palette(const vita2d_texture *t) { (void)t;return NULL; }
#include "decoded_page_cache.c"
#include "ui_shell_cache.c"

struct vita2d_texture { unsigned char px[64]; };
static int disk, live, waits, fail_gpu;
static unsigned user_ram = 128u*1024u*1024u;
SceUInt64 sceKernelGetProcessTimeWide(void){static SceUInt64 t;return ++t;}
int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo *m){m->size_user=user_ram;return 0;}
struct mallinfo mallinfo(void){return (struct mallinfo){0};}
vita2d_texture *vita2d_create_empty_texture_format(unsigned w,unsigned h,SceGxmTextureFormat f){
    assert(w==4 && h==4 && !f);
    if(fail_gpu) return NULL;
    ++live;
    return calloc(1,sizeof(vita2d_texture));
}
void vita2d_free_texture(vita2d_texture *t){assert(t);--live;free(t);}
int vita2d_texture_get_width(const vita2d_texture *t){return 4;}
int vita2d_texture_get_height(const vita2d_texture *t){return 4;}
unsigned vita2d_texture_get_stride(const vita2d_texture *t){return 16;}
void *vita2d_texture_get_datap(const vita2d_texture *t){return (void*)t->px;}
SceGxmTextureFormat vita2d_texture_get_format(const vita2d_texture *t){return 0;}
TextureMemory texture_memory_allocation(const vita2d_texture *t){return (TextureMemory){.total=64};}
vita2d_texture *asset_load_png(const char *path){
    vita2d_texture *t=ui_shell_restore(path);
    if(t)return t;
    t=vita2d_create_empty_texture_format(4,4,0);
    if(t){++disk;memset(t->px,(unsigned char)hash_key(path),64);}
    return t;
}
#define PNG_SPRITE_CACHE_LIMIT 2
static int g_initialized=1,g_drawing,g_shutting_down,g_request_count;
static struct { int valid; } g_cache[2];
static struct { unsigned resident_bytes; } g_metrics;
static int evict_entry(int i){assert(g_shutting_down);g_cache[i].valid=0;return 1;}
static unsigned long long texture_retire_pending_bytes(void){return 0;}
static void texture_retire_flush(void){++waits;}
static void request_index_reset(void){}
static void png_sprite_cache_drop_steady(void){}
static void png_decode_worker_stop(void){}
static void sprite_pack_reset(void){}
"""
code += function("unsigned long long png_sprite_cache_purge_idle(")
code += function("void png_sprite_cache_shutdown(")
code += r"""
int main(void){
    decoded_page_cache_reset();
    decoded_page_cache_budget(1024*1024);
    ui_shell_preload_begin();
    while(ui_shell_preload_step()){}
    const int n=ui_shell_preload_count();
    assert(n>0 && ui_shell_preload_done() && ui_shell_preload_stored()==n);
    assert(disk==n && !live);
    for(int scene=0;scene<6;++scene){
        vita2d_texture *t=vita2d_create_empty_texture_format(4,4,0);
        decoded_page_cache_store("zombies/test__part000.png",t,64,64);
        vita2d_free_texture(t);
        unsigned long long gpu;
        assert(decoded_page_cache_probe("zombies/test__part000.png",&gpu));
        g_cache[0].valid=g_request_count=1;
        g_drawing=1;png_sprite_cache_purge_idle();g_drawing=0;
        assert(g_request_count && g_cache[0].valid);
        png_sprite_cache_purge_idle();
        assert(!g_request_count && !g_cache[0].valid && protected_page==-1);
        assert(!decoded_page_cache_probe("zombies/test__part000.png",&gpu));
        for(int j=0;j<n;++j){
            const char *path=UI_SHELL_MANIFEST[j].path;
            t=asset_load_png(path);assert(t && t->px[0]==(unsigned char)hash_key(path));
            vita2d_free_texture(t);
        }
        assert(disk==n && !live && stats.bytes==64u*n);
    }
    assert(waits==6);
    fail_gpu=1;
    assert(!ui_shell_restore(UI_SHELL_MANIFEST[0].path));
    fail_gpu=0;
    vita2d_free_texture(ui_shell_restore(UI_SHELL_MANIFEST[0].path));
    /* Low headroom may evict UI; without measured gain stop after one victim. */
    user_ram=1;
    png_sprite_cache_purge_idle();
    assert(stats.bytes==64u*(n-1) && stats.evictions==1);
    user_ram=128u*1024u*1024u;
    decoded_page_cache_budget(64);
    assert(stats.bytes==64);
    decoded_page_cache_budget(0);
    assert(!stats.bytes && !ui_shell_restore(UI_SHELL_MANIFEST[0].path));
    vita2d_free_texture(asset_load_png(UI_SHELL_MANIFEST[0].path));
    assert(disk==n+1);
    decoded_page_cache_budget(1024*1024);
    ui_shell_preload_begin();
    while(ui_shell_preload_step()){}
    assert(stats.bytes==64u*n);
    png_sprite_cache_shutdown();
    assert(!stats.bytes && !live && !g_initialized && !ui_shell_restore(UI_SHELL_MANIFEST[0].path));
    printf("PASS %d UI paths x 6 scene purges; GPU/allocation pressure, zero budget, shutdown\n",n);
}
"""

with tempfile.TemporaryDirectory() as tmp:
    d = Path(tmp)
    (d/"psp2/kernel").mkdir(parents=True)
    (d/"psp2/kernel/sysmem.h").write_text(
        "typedef struct {unsigned size,size_user;} SceKernelFreeMemorySizeInfo;\n"
        "int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo*);\n")
    (d/"malloc.h").write_text("struct mallinfo {int fordblks;};struct mallinfo mallinfo(void);\n")
    exe = d/"retention"
    flags = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if os.environ.get("SANITIZE") else []
    dirs = [d, native/"pc/perf/platform/include", src, src/"animation", src/"rendering"]
    subprocess.run([os.getenv("CC","cc"),"-std=gnu11","-O1","-DPVZ_DECODED_PAGE_CACHE=1",
                    "-DPVZ_VITA_BUILD=1",*flags,*["-I"+str(p) for p in dirs],
                    "-x","c","-","-o",exe],input=code,text=True,check=True)
    subprocess.run([exe],cwd=tmp,check=True)
