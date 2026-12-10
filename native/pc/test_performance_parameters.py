from pathlib import Path
import ast,subprocess,tempfile
R=Path(__file__).resolve().parents[2]
tree=ast.parse((R/'native/pc/test_workset_benchmark.py').read_text(encoding='utf-8-sig'))
c=next(n.args[0].value for n in ast.walk(tree) if isinstance(n,ast.Call) and isinstance(n.func,ast.Attribute) and n.func.attr=='write_text' and n.args and isinstance(n.args[0],ast.Constant))
c=c.replace('int main(void)','int old_main(void)').replace('(void)m;return 0;','return !!(inp.pressed&m);')
c+=r'''
#include <string.h>
static char labels[4096];static int panels;
void ui_background(void){}
void ui_panel(float x,float y,float w,float h,unsigned fill,unsigned border){(void)x;(void)y;(void)w;(void)h;(void)fill;(void)border;++panels;}
void ui_text_center(float x,float y,float size,unsigned color,const char*text){(void)x;(void)y;(void)size;(void)color;assert(strlen(labels)+strlen(text)+2<sizeof(labels));strcat(labels,text);strcat(labels,"\n");}
static void press(unsigned key){inp.pressed=key;inp.tap=0;gallery_update(1.f/60);inp.pressed=0;}
int main(void){gallery_enter();press(SCE_CTRL_LTRIGGER);assert(params_open&&parameters&&!benchmark&&params_case==5);
 gallery_parameters_draw();assert(panels==5&&strstr(labels,"性能测试参数")&&strstr(labels,"缓存策略")&&strstr(labels,"原LRU")&&strstr(labels,"F：200"));
 press(SCE_CTRL_RIGHT);assert(params_policy==1&&cache_policy==0);press(SCE_CTRL_DOWN);press(SCE_CTRL_RIGHT);assert(params_case==6);
 press(SCE_CTRL_START);assert(!params_open&&!parameters&&benchmark&&benchmark_case==6&&cache_policy==1&&capture_frames==3600&&benchmark_tick==0);
 unsigned draws=1;while(!paused){gallery_update(1.f/60);if(!paused)++draws;}assert(draws==3600&&done_frames==3600);
 unsigned before=resets;press(SCE_CTRL_L1);press(SCE_CTRL_LEFT);assert(params_policy==0&&cache_policy==1);press(SCE_CTRL_CIRCLE);assert(!params_open&&paused&&resets==before&&cache_policy==1);
 press(SCE_CTRL_L1);press(SCE_CTRL_LEFT);press(SCE_CTRL_DOWN);press(SCE_CTRL_LEFT);assert(params_case==5&&params_policy==0);
 inp.tap=1;inp.tap_x=400;inp.tap_y=350;gallery_update(1.f/60);inp.tap=0;assert(!params_open&&benchmark_case==5&&cache_policy==0&&resets==before+1);
 for(int i=0;i<5;i++)gallery_update(1.f/60);press(SCE_CTRL_LTRIGGER);before=resets;press(SCE_CTRL_CIRCLE);assert(!params_open&&benchmark_tick==0&&!paused&&resets==before+1);
 puts("PASS actual performance panel labels, single L/L1, draft/cancel, LRU/dynamic applied, A-G selection, touch start, 3600 frames and clean restarted groups");}
'''
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src')]+['-I'+str(R/'native/src'/x) for x in ['animation','rendering','scenes','platform','gameplay','battle','audio','debug']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'parameters.c').write_text(c)
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'parameters.c'),'-Wl,--gc-sections','-lm','-o',str(d/'parameters')],check=True);subprocess.run([str(d/'parameters')],check=True)
