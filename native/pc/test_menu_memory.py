from pathlib import Path
import tempfile,subprocess
R=Path(__file__).resolve().parents[2]
s=(R/'native/src/rendering/asset_path.c').read_text();body=s[s.index('static unsigned long long menu_user_bytes;'):]
with tempfile.TemporaryDirectory() as name:
 d=Path(name)
 stub=r'''
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
typedef int SceKernelMemBlockType;
#define SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE 8
typedef struct {unsigned size,size_user;} SceKernelFreeMemorySizeInfo;
typedef struct {int type;} vita2d_texture;
typedef struct {unsigned long long total,cdram,other;int estimated;} TextureMemory;
static int allocation_type=42,fail_user;static unsigned free_user=128u*1024*1024,calls,frees;static unsigned long long payload=8192;
int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo *m){m->size_user=free_user;return 0;}
int vita2d_texture_get_alloc_memblock_type(void){return allocation_type;}
void vita2d_texture_set_alloc_memblock_type(int type){allocation_type=type;}
vita2d_texture *asset_load_png(const char *path){(void)path;++calls;if(allocation_type==8&&fail_user)return NULL;vita2d_texture *t=malloc(sizeof(*t));t->type=allocation_type;return t;}
void vita2d_free_texture(vita2d_texture *t){++frees;free(t);}
TextureMemory texture_memory_allocation(const vita2d_texture *t){return (TextureMemory){payload,t->type==8?0:payload,t->type==8?payload:0,0};}
'''
 main=r'''
int main(void){vita2d_texture *t=asset_load_png_menu("menu.png");assert(t&&t->type==8&&allocation_type==42);vita2d_free_texture(t);unsigned long long bytes;unsigned textures,fallbacks;asset_menu_memory_stats(&bytes,&textures,&fallbacks);assert(bytes==8192&&textures==1&&!fallbacks);
 fail_user=1;unsigned before=calls;t=asset_load_png_menu("failed.png");assert(t&&t->type==42&&allocation_type==42&&calls==before+2);vita2d_free_texture(t);fail_user=0;
 free_user=32u*1024*1024;before=calls;t=asset_load_png_menu("reserve.png");assert(t&&t->type==42&&calls==before+1&&allocation_type==42);vita2d_free_texture(t);free_user=128u*1024*1024;
 payload=17u*1024*1024;before=calls;t=asset_load_png_menu("over-budget.png");assert(t&&t->type==42&&calls==before+2&&allocation_type==42);vita2d_free_texture(t);asset_menu_memory_stats(&bytes,&textures,&fallbacks);assert(bytes==8192&&textures==1&&fallbacks==3);
 puts("PASS scoped menu allocator: restore on success/failure, memory reserve, admission cap, fallback and counters");}
'''
 (d/'test.c').write_text(stub+body+main)
 subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-DPVZ_VITA_BUILD=1',str(d/'test.c'),'-o',str(d/'test')],check=True)
 subprocess.run([str(d/'test')],cwd=d,check=True)
