from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','rendering','gameplay','scenes','audio','debug','platform','zen']]
with tempfile.TemporaryDirectory() as t:
 d=Path(t);(d/'sea.c').write_text(r'''#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "gameplay/plant_behavior.h"
#include "animation/plant_visual_action.h"
static int find(const char*n){for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(TD_PLANTS[i].saveName,n))return i+1;return 0;}
int main(void){int sea=find("PlantSeaShroom"),puff=find("PlantPuffShroom");assert(sea&&puff);PbShot a,b;assert(pb_shot(sea,&a)&&pb_shot(puff,&b));const TowerDefensePlantRow*s=pb_row_of(sea),*p=pb_row_of(puff);assert(s->fireNum==p->fireNum&&s->projectile==p->projectile&&s->projectileDamage==p->projectileDamage);assert(pb_fire_interval(sea,s->fireInterval)==pb_fire_interval(puff,p->fireInterval));PlantVisualAction v={0};plant_visual_prepare(&v,s->saveName,PLANT_VISUAL_FIRE,.5f);assert(v.kind==PLANT_VISUAL_FIRE);assert(strstr(plant_visual_profile(s->saveName,v.kind)->path,"plants_anim/seashroom/"));float idle=0;plant_visual_advance(&v,s->saveName,.1f,&idle);assert(v.kind==PLANT_VISUAL_FIRE&&v.elapsed>0);puts("PASS production Sea-shroom shot enabled, Puff-equivalent damage/cadence/projectile, Fire action starts and advances");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,'-I'+str(R/'native/src'),'-I'+str(R/'native/src/gameplay'),'-I'+str(R/'native/src/animation'),str(d/'sea.c'),str(R/'native/src/gameplay/plant_behavior.c'),str(R/'native/src/animation/plant_visual_action.c'),'-Wl,--gc-sections','-lm','-o',str(d/'sea')],check=True)
 subprocess.run([str(d/'sea')],check=True)
