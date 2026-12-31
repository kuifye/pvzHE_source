#!/usr/bin/env python3
"""Compile the actual ledger section with fake mapped textures, no Vita SDK.

This checks C bookkeeping only, not real GPU allocations or linker wrappers.
Run from any directory: python3 tools/test_texture_ledger_host.py
"""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
render = ROOT / "native/src/rendering"
header = (render / "texture_memory.h").read_text(encoding="utf-8")
source = (render / "texture_memory.c").read_text(encoding="utf-8")
declarations = header[header.index("enum { TEX_LEDGER_FACTORY"):header.rindex("#endif")]
implementation = source[source.index("/* T39: bounded observational registry."):]
preamble = r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define PVZ_VITA_BUILD 1
typedef struct {unsigned id;} vita2d_texture;
typedef struct {unsigned id;} vita2d_font;
typedef struct {unsigned long long total,cdram,other;int estimated;} TextureMemory;
static TextureMemory texture_memory_allocation(const vita2d_texture *p) {
    if(p->id==4095)return (TextureMemory){8192,8192,0,1};
    return p->id%2?(TextureMemory){4096,0,4096,0}:(TextureMemory){262144,262144,0,0};
}
"""
harness = r"""
void __real_vita2d_free_texture(vita2d_texture *p){(void)p;}
void __real_vita2d_free_font(vita2d_font *p){(void)p;}
static vita2d_texture textures[4096];
static unsigned char live[4096];
int main(void){
 TextureLedgerSnapshot s;
 for(unsigned i=0;i<4096;i++)textures[i].id=i;
 texture_ledger_observe(&textures[1],TEX_LEDGER_FACTORY);
 texture_ledger_observe(&textures[1],TEX_LEDGER_ASSET);
 texture_ledger_observe(&textures[1],TEX_LEDGER_SHARED);
 texture_ledger_observe(&textures[1],TEX_LEDGER_GLOBAL);
 texture_ledger_snapshot(&s);
 assert(s.total.textures==1&&s.kind[TEX_LEDGER_SHARED].textures==1&&s.total.user_gpu==4096);
 texture_ledger_observe(&textures[1],TEX_LEDGER_RETIRING);
 texture_ledger_snapshot(&s);
 assert(s.kind[TEX_LEDGER_RETIRING].textures==1&&!s.kind[TEX_LEDGER_SHARED].textures);
 __wrap_vita2d_free_texture(&textures[1]);
 texture_ledger_scene_scope(2);
 texture_ledger_scene_observe(&textures[0]);texture_ledger_scene_scope(-1);
 texture_ledger_snapshot(&s);assert(s.scene[2].textures==1&&s.total.cdram==262144);
 __wrap_vita2d_free_texture(&textures[0]);
 texture_ledger_observe(&textures[4095],TEX_LEDGER_ASSET);
 texture_ledger_snapshot(&s);assert(s.total.estimated_bytes==8192&&!s.total.cdram&&!s.total.user_gpu);
 __wrap_vita2d_free_texture(&textures[4095]);
 vita2d_font font={1};texture_ledger_font_observe(&font);texture_ledger_font_observe(&font);
 texture_ledger_snapshot(&s);assert(s.fonts==1);
 __wrap_vita2d_free_font(&font);texture_ledger_snapshot(&s);assert(!s.fonts);
 unsigned count=0,seed=941u;
 for(unsigned step=0;step<100000;step++){
    seed=1664525u*seed+1013904223u;unsigned i=(seed>>8)%4096;
    if(live[i]){__wrap_vita2d_free_texture(&textures[i]);live[i]=0;count--;}
    else if(count<2048){texture_ledger_observe(&textures[i],TEX_LEDGER_ANIMATION);live[i]=1;count++;}
    if(step%101==0){
       unsigned n=0;unsigned long long c=0,u=0,est=0;
       for(unsigned j=0;j<4096;j++){
          LedgerEntry *e=ledger_find(&textures[j],0);
          assert((e!=NULL)==(live[j]!=0));
          if(live[j]){n++;if(j==4095)est+=8192;else if(j%2)u+=4096;else c+=262144;}
       }
       texture_ledger_snapshot(&s);
       assert(n==count&&s.total.textures==count&&s.total.cdram==c&&s.total.user_gpu==u&&s.total.estimated_bytes==est);
    }
 }
 for(unsigned i=0;i<4096;i++)if(live[i])__wrap_vita2d_free_texture(&textures[i]);
 texture_ledger_snapshot(&s);assert(!s.total.textures&&!s.overflow&&!s.unobserved_frees);
 for(unsigned i=0;i<2048;i++)texture_ledger_observe(&textures[i],TEX_LEDGER_ANIMATION);
 for(unsigned i=0;i<2048;i++){__wrap_vita2d_free_texture(&textures[i]);assert(!ledger_find(&textures[i],0));}
 texture_ledger_snapshot(&s);assert(!s.total.textures);
 puts("PASS: ownership, retirement, estimates, fonts, 100000 churn operations, full table deletion");
 return 0;
}
"""
with tempfile.TemporaryDirectory(prefix="pvz-ledger-") as td:
    c = Path(td) / "ledger.c"
    exe = Path(td) / "ledger"
    c.write_text(preamble + declarations + implementation + harness, encoding="utf-8")
    subprocess.run([os.environ.get("CC", "cc"), "-O2", "-Wall", "-Wextra", "-Werror", str(c), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True, timeout=30)
