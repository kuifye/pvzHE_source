from pathlib import Path
import ast,subprocess,tempfile
R=Path(__file__).resolve().parents[2]
tree=ast.parse((R/'native/pc/test_workset_policy.py').read_text(encoding='utf-8-sig'))
c=next(n.args[0].value for n in ast.walk(tree) if isinstance(n,ast.Call) and isinstance(n.func,ast.Attribute) and n.func.attr=='write_text' and n.args and isinstance(n.args[0],ast.Constant) and '#include <assert.h>' in str(n.args[0].value))
c=c.replace('int main(int argc,char**argv)','int trace_main(int argc,char**argv)')
c+=r'''
#include <stdarg.h>
static char output[131072];static size_t output_at;
static void capture(const char*fmt,...){va_list ap;va_start(ap,fmt);int n=vsnprintf(output+output_at,sizeof(output)-output_at,fmt,ap);va_end(ap);assert(n>=0&&(size_t)n<sizeof(output)-output_at);output_at+=(size_t)n;}
int main(void){png_sprite_cache_init();png_sprite_cache_set_policy(1);png_sprite_cache_workset_logger(capture);png_sprite_cache_workset_group(3,"LevelX","unit-report",12345);
 png_sprite_cache_workset_context("PlantTest",0,1,12);png_sprite_cache_workset_layer("plants_anim/Test/Idle.png",12,4,0);png_sprite_cache_workset_layer("plants_anim/Test/Idle.png",12,8,1);
 for(int i=0;i<4;i++)ws_metadata_prepare(sceKernelGetProcessTimeWide());
 for(int i=0;i<25;i++){char path[160];snprintf(path,sizeof(path),"hist/clip%d__part000.png",i);for(int j=0;j<=i;j++)ws_loaded(path,262144,1);}
 png_sprite_cache_workset_entity("PlantTest",0);png_sprite_cache_workset_entity("PlantTest",0);
 png_sprite_cache_workset_report(1);assert(strstr(output,"theoretical_known_bytes=1572864"));assert(strstr(output,"unknown_pages=0"));assert(strstr(output,"repeats=300 repeat_load_us=300"));assert(strstr(output,"rank=1 path=hist/clip24__part000.png clip=hist/clip24 bytes=262144 repeats=24"));assert(!strstr(output,"rank=21"));assert(strstr(output,"current_pages_mask=2 next_pages_mask=4"));assert(strstr(output,"gray=1"));assert(strstr(output,"type=PlantTest action=0 count=2"));
 output_at=0;output[0]=0;png_sprite_cache_workset_group(10,"-","almanac",0);png_sprite_cache_workset_report(1);char*new_group=strstr(output,"WORKSET group=2");assert(new_group&&strstr(new_group,"scene=10")&&!strstr(new_group,"WS_RELOAD"));
 puts("PASS bounded Top20 path/clip/bytes/repeats/cost, exact observed-cycle union with gray variants, current/next masks, census and scene isolation; mock headers only");}
'''
with tempfile.TemporaryDirectory() as t:
 p=Path(t);(p/'report.c').write_text(c)
 subprocess.run(['gcc','-std=gnu11','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src/animation'),'-I'+str(R/'native/src/rendering'),str(R/'native/pc/perf/platform/pvz_cache_stubs.c'),str(p/'report.c'),'-o',str(p/'report')],check=True)
 subprocess.run([str(p/'report')],check=True)
