from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2];PC=R.parent/'pvzpsv-pc'
with tempfile.TemporaryDirectory() as t:
 d=Path(t);(d/'psp2').mkdir();(d/'psp2/gxm.h').write_text('''#include <stddef.h>
typedef void SceGxmShaderPatcher;typedef int SceGxmShaderPatcherId;typedef int SceGxmOutputRegisterFormat;typedef int SceGxmMultisampleMode;typedef void SceGxmProgram;typedef void SceGxmFragmentProgram;
typedef struct {int colorFunc,alphaFunc,colorSrc,colorDst,alphaSrc,alphaDst,colorMask;} SceGxmBlendInfo;
#define SCE_GXM_BLEND_FUNC_ADD 1
#define SCE_GXM_BLEND_FACTOR_ONE 1
#define SCE_GXM_BLEND_FACTOR_SRC_ALPHA 2
#define SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA 3
''')
 (d/'blend.c').write_text('''#include <assert.h>
#include <stdio.h>
#define PVZ_VITA_BUILD 1
#include "additive_blend.c"
static SceGxmBlendInfo result;
int __real_sceGxmShaderPatcherCreateFragmentProgram(SceGxmShaderPatcher *p,SceGxmShaderPatcherId id,SceGxmOutputRegisterFormat f,SceGxmMultisampleMode m,const SceGxmBlendInfo *b,const SceGxmProgram *v,SceGxmFragmentProgram **o){(void)p;(void)id;(void)f;(void)m;(void)v;(void)o;result=*b;return 7;}
int main(void){
 SceGxmBlendInfo a={1,1,1,1,1,1,15};assert(__wrap_sceGxmShaderPatcherCreateFragmentProgram(0,0,0,0,&a,0,0)==7);
 assert(result.colorSrc==2&&result.colorDst==1&&result.alphaSrc==1&&a.colorSrc==1);
 a.colorSrc=2;a.colorDst=3;__wrap_sceGxmShaderPatcherCreateFragmentProgram(0,0,0,0,&a,0,0);assert(result.colorSrc==2&&result.colorDst==3);
 a.colorSrc=1;a.colorDst=1;a.colorFunc=9;__wrap_sceGxmShaderPatcherCreateFragmentProgram(0,0,0,0,&a,0,0);assert(result.colorSrc==1);
 puts("PASS straight-alpha additive policy; normal/other blend states unchanged");}
''')
 subprocess.run(['gcc','-I'+str(d),'-I'+str(R/'native/src/rendering'),str(d/'blend.c'),'-o',str(d/'blend')],check=True);subprocess.run([str(d/'blend')],check=True)
 (d/'backgrounds.c').write_text('''#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include "render.c"
typedef struct {int background;} FakeTexture;
static int live_backgrounds,loaded_backgrounds;
vita2d_font *asset_load_font(const char *p){(void)p;return NULL;}
vita2d_texture *asset_load_png(const char *p){if(!p)return NULL;FakeTexture *t=malloc(sizeof(*t));t->background=strstr(p,"assets/game/bg_")!=NULL;if(t->background){live_backgrounds++;loaded_backgrounds++;}return (vita2d_texture*)t;}
int vita2d_texture_get_width(const vita2d_texture *t){(void)t;return 100;}
int vita2d_texture_get_height(const vita2d_texture *t){(void)t;return 100;}
void vita2d_wait_rendering_done(void){}
void vita2d_free_texture(vita2d_texture *p){FakeTexture *t=(FakeTexture*)p;if(t->background)live_backgrounds--;free(t);}
int main(void){
 render_init();assert(!loaded_backgrounds);
 int ids[]={S_BG_DAY,S_BG_NIGHT,S_BG_BACKYARD,S_BG_ROOF,S_BG_MAGIC_POOL,S_BG_CHESS};
 for(unsigned i=0;i<sizeof(ids)/sizeof(ids[0]);i++){assert(spr(ids[i])->tex);assert(live_backgrounds<=3);}
 int n=loaded_backgrounds;assert(spr(S_BG_CHESS)->tex);assert(n==loaded_backgrounds);
 for(int i=0;i<S_COUNT;i++)if(g_spr[i].tex)vita2d_free_texture(g_spr[i].tex);
 assert(!live_backgrounds);puts("PASS backgrounds deferred at boot, bounded to three maps and reused");}
''')
 subprocess.run(['gcc','-O2','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-I'+str(PC/'include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/src/rendering'),'-I'+str(R/'native/src/gameplay'),str(d/'backgrounds.c'),'-lm','-o',str(d/'backgrounds')],check=True)
 subprocess.run([str(d/'backgrounds')],check=True)
