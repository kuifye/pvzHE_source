from pathlib import Path
import subprocess,sys,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','rendering','gameplay','scenes','audio','debug','platform','zen']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'cactus.c').write_text('''#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "battle_plants.c"
const TowerDefenseLevelConfig *g_level;float CAM_X=90.6f;
int main(void){TowerDefenseLevelConfig lv={.map="DaveHighlandDay"};g_level=&lv;Game*w=calloc(1,sizeof(*w));assert(w);
 Zombie*z=&w->zombies[0];z->used=1;z->x=W2SX(DAVE_HIGHLAND_X0+20);
 for(int row=0;row<5;row++){z->row=row;assert(row_has_highland_zombie(w,row)==(row<DAVE_HIGHLAND_ROWS));}
 z->row=0;z->dying=1;assert(!row_has_highland_zombie(w,0));z->dying=0;z->hypno=1;assert(!row_has_highland_zombie(w,0));z->hypno=0;
 lv.map="Frontlawn";assert(!row_has_highland_zombie(w,0));
 assert(CACTUS_HIGHLAND_LIFT==63&&SUN_CACTUS_HIGHLAND_LIFT==77);
 free(w);puts("PASS low rows never receive cactus highland lift; upper highland rows retain 63/77px raised shot; day/plain/friendly/dead checks");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'cactus.c'),'-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections','-lm','-o',str(d/'cactus')],check=True)
 subprocess.run([str(d/'cactus')],check=True)
