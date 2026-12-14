import sys
from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);c=d/'page.c';c.write_text(r'''#include <assert.h>
#include "zombie_sprite.c"
static int ready,state,cached_calls,state_calls,queued,noted;
vita2d_texture *png_sprite_page_cached(const char*p,int n,int f,int*l,int*c){assert(!strcmp(p,"zombies/Test/Walk.png")&&n==12&&f==5);++cached_calls;*l=1;*c=4;return ready?(void*)0x1000:NULL;}
int png_sprite_page_state(const char*p,int n,int f){(void)p;(void)n;(void)f;++state_calls;return state;}
void png_sprite_cache_workset_layer(const char*p,int n,int f,int g){(void)p;assert(n==12&&f==5&&!g);++noted;}
vita2d_texture *png_sprite_page_aligned(const char*p,int n,int f,int*l,int*c,int*g,int near){(void)p;(void)n;(void)f;(void)l;(void)c;assert(!g&&!near);++queued;return NULL;}
int main(void){int l,c,ok;ready=1;assert(zvs_page("zombies/Test/Walk.png",12,5,&l,&c,&ok)==(void*)0x1000&&ok&&l==1&&c==4);assert(cached_calls==1&&!state_calls&&!queued&&noted==1);
ready=0;state=PNG_PAGE_PENDING;assert(!zvs_page("zombies/Test/Walk.png",12,5,&l,&c,&ok)&&!ok&&queued==1);state=PNG_PAGE_ABSENT;assert(!zvs_page("zombies/Test/Walk.png",12,5,&l,&c,&ok)&&ok&&queued==1);state=PNG_PAGE_RESIDENT;int before=cached_calls;assert(!zvs_page("zombies/Test/Walk.png",12,5,&l,&c,&ok)&&ok&&cached_calls==before+2);puts("PASS hot page one query; pending exact enqueue, absent and legacy semantics preserved");}
''');out=d/'page';subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections','-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections',*[ '-I'+str(p) for p in [R/'native/pc/perf/platform/include',R/'native/src/animation',R/'native/src',R/'native/generated/animate',R/'native/src/rendering']],str(c),'-lm','-o',str(out)],check=True);subprocess.run([str(out)],check=True)
