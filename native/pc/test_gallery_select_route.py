from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src')]+['-I'+str(R/'native/src'/x) for x in ['debug','platform','animation','rendering','scenes','gameplay','battle','audio']]
with tempfile.TemporaryDirectory() as t:
 p=Path(t);(p/'route.c').write_text(r'''#include <assert.h>
#include <stdio.h>
#include "debug_cheat.c"
App app;InputState inp;static int admin=1;
int profile_is_admin(void){return admin;}
void audio_sfx_play_carry(const char*n){(void)n;}
int main(void){debug_cheat_init();app.scene=SCENE_GALLERY;inp.pressed=SCE_CTRL_SELECT;
 assert(!debug_cheat_update()&&!g_cheat.visible);
 inp.pressed=SCE_CTRL_LTRIGGER;assert(!debug_cheat_update()&&!g_cheat.visible);
 inp.pressed=SCE_CTRL_L1;assert(!debug_cheat_update()&&!g_cheat.visible);
 g_cheat.visible=1;inp.pressed=SCE_CTRL_SELECT;assert(debug_cheat_update()&&!g_cheat.visible);
 app.scene=SCENE_MENU;assert(debug_cheat_update()&&g_cheat.visible);assert(debug_cheat_update()&&!g_cheat.visible);
 app.scene=SCENE_PICK;assert(!debug_cheat_update());inp.held=SCE_CTRL_LTRIGGER;assert(debug_cheat_update()&&g_cheat.visible);
 admin=0;assert(!debug_cheat_update()&&!g_cheat.visible);
 puts("PASS gallery L/L1 and SELECT reach performance UI, old admin panel cannot intercept; other scene/admin gates preserved");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(p/'route.c'),'-Wl,--gc-sections','-lm','-o',str(p/'route')],check=True);subprocess.run([str(p/'route')],check=True)
