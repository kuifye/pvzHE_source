from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/s) for s in ['animation','rendering','gameplay']]
stub=(R/'native/pc/plant_continuity_test.c').read_text();stub=stub[:stub.index('static int draw(')].replace('#include "plant_sprite.c"','#include PLANT_SOURCE')
stub=stub.replace('++gpu_calls;last_frame=t->page*4+(int)(u/128);last_action=t->action;last_back=t->back;','printf("Q %d %d %d %a %a %a %a %a %a %a %a %u\\n",t->page,t->action,t->back,(double)x,(double)y,(double)u,(double)v,(double)w,(double)h,(double)sx,(double)sy,c);++gpu_calls;last_frame=t->page*4+(int)(u/128);last_action=t->action;last_back=t->back;')
stub=stub.replace('(void)k;(void)v;(void)n;(void)c;++gpu_calls;last_frame=t->page*4;', 'printf("M %d %d %d %d %zu %u",t->page,t->action,t->back,k,n,c);for(size_t i=0;i<n;i++)printf(" %a %a %a %a",(double)v[i].x,(double)v[i].y,(double)v[i].u,(double)v[i].v);puts("");++gpu_calls;last_frame=t->page*4;')
stub+='''vita2d_texture *png_sprite_page_cached_ex(const char*p,int f,int n,int*l,int*c,int g){return png_sprite_page_exact_ex(p,f,n,l,c,g);}
int main(void){const char *names[]={"PlantSunFlower","PlantSunPeashooter","PlantPumpkin","PlantWaterPot",PUFF_CLUSTER_NAME,"PlantTallnut"};
for(int n=0;n<6;n++)for(int f=0;f<120;f++)for(int flip=0;flip<2;flip++){
 double t=f/60.0;int action=n==1?PLANT_VISUAL_FIRE:0;int state=n==5?PLANT_STATE_DAMAGE1:0;
 plant_sprite_draw_ex_facing_state(names[n],100,200,128,t,action,t,0,flip,~0u,state,(float)t);
 if(n==2)plant_sprite_draw_split_facing(names[n],100,200,128,t,0,0,0,0,flip,~0u);
}return 0;}
'''
# Use the literal cluster name defined by production header, without assuming its macro spelling.
header=(R/'native/src/gameplay/puff_cluster.h').read_text();import re
cluster=re.search(r'strcmp\(name,\s*"([^"]+)"',header)
if cluster:stub=stub.replace('PUFF_CLUSTER_NAME','"'+cluster.group(1)+'"')
else:stub=stub.replace('PUFF_CLUSTER_NAME','"PlantPuffShroomCluster"')
with tempfile.TemporaryDirectory() as td:
 d=Path(td);old=d/'plant-before.c';old.write_bytes(subprocess.check_output(['git','show','6f4b03f:native/src/animation/plant_sprite.c'],cwd=R));(d/'capture.c').write_text(stub)
 results=[]
 for label,source in [('before',old),('after',R/'native/src/animation/plant_sprite.c')]:
  out=d/label;subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections','-iquote'+str(R/'native/src/animation'),'-DPLANT_SOURCE="'+str(source)+'"',*incs,str(d/'capture.c'),str(R/'native/src/animation/plant_visual_action.c'),str(R/'native/src/animation/animation_clip.c'),'-Wl,--gc-sections','-lm','-o',str(out)],check=True)
  results.append(subprocess.check_output([str(out)]))
 if results[0]!=results[1]:
  a,b=[x.splitlines() for x in results];print('counts',len(a),len(b));print(next(((i,x,y) for i,(x,y) in enumerate(zip(a,b)) if x!=y),None))
 assert results[0]==results[1],'Fully resident draw commands changed'
 print('PASS fully resident GPU commands identical before/after for idle, fire, pumpkin halves, water pot, puff cluster, damage state and mirrored facing;',len(results[0].splitlines()),'commands')
