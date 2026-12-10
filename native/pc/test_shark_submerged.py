from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','rendering','gameplay','scenes','audio','debug','platform','zen']]
with tempfile.TemporaryDirectory() as temp:
 d=Path(temp);c=d/'test.c';c.write_text(r'''
#include <assert.h>
#include <stdio.h>
#include "battle_damage.c"
float GRID_X=248,CELL_W=80,CAM_X=90.6f;int zombie_sprite_has_balloon_flight(int type){(void)type;return 0;}
const TowerDefenseZombieDef *zdef(const Zombie*z){return &TD_ZOMBIE_DEFS[z->type];}
void audio_sfx_play(const char*n){(void)n;}
float zombie_sprite_balloon_pop_sec(int type){(void)type;return 1;}
int main(void){Zombie z={.used=1,.hp=1400,.max_hp=1400};z.type=(int)(td_zombie_find("ZombieShark")-TD_ZOMBIE_DEFS);BattleDamageRules rules={200,17};BattleDamageEffects fx={0};
assert(!zombie_aquatic_untargetable(&z));battle_damage_normal(&z,10,rules,&fx);assert(z.hp==1390);
z.in_pool=1;assert(zombie_aquatic_untargetable(&z));battle_damage_normal(&z,10,rules,&fx);battle_damage_body(&z,10,rules,&fx);battle_damage_ash(&z,10,rules,&fx);assert(z.hp==1390);
z.ability_t=15;assert(!zombie_aquatic_untargetable(&z));battle_damage_normal(&z,10,rules,&fx);assert(z.hp==1380);z.ability_t=.01f;assert(!zombie_shark_submerged(&z));z.ability_t=0;assert(zombie_shark_submerged(&z));z.in_pool=0;assert(!zombie_shark_submerged(&z));battle_damage_body(&z,10,rules,&fx);assert(z.hp==1370);
z.in_pool=1;z.type=(int)(td_zombie_find("ZombieNormal")-TD_ZOMBIE_DEFS);assert(!zombie_shark_submerged(&z));puts("PASS Shark land damage, submerged target/damage gates, exposed chew interval, resubmerge and other-type isolation");}
''');out=d/'test';subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(c),'-Wl,--gc-sections','-lm','-o',str(out)],check=True);subprocess.run([str(out)],check=True)
