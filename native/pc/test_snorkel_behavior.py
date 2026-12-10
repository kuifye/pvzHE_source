from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','rendering','gameplay','scenes','audio','debug','platform','zen']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'snorkel.c').write_text(r'''#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "battle_zombie_aquatic.c"
#include "battle_damage.h"
const TowerDefenseLevelConfig *g_level;
Game g={.rows=5};float GRID_X=248,GRID_Y=75,CELL_W=80,CELL_H=98,CAM_X=90.6f,CAM_Y=0;static int wet;
int battle_grid_cols(void){return 9;}
int battle_map_cell_is_water(const TowerDefenseLevelConfig*l,int r,int c){(void)l;(void)r;(void)c;return wet;}
void audio_sfx_play(const char*n){(void)n;}
const TowerDefenseZombieDef *zdef(const Zombie*z){return &TD_ZOMBIE_DEFS[z->type];}
int zombie_ash_scene_for(int type){(void)type;return 0;}
float zombie_ash_anim_sec(int scene,int noaxe){(void)scene;(void)noaxe;return 1;}
static void part(Zombie*z,int p){(void)z;(void)p;}
static int dieclip(int t,int v,int*f,float*fps){(void)t;(void)v;*f=23;*fps=12;return 1;}
int main(void){Game*w=calloc(1,sizeof(*w));assert(w);TowerDefenseLevelConfig lv={.map="Backyard"};g_level=&lv;BattleDamageEffects fx={.throw_part=part,.death_clip=dieclip};BattleDamageRules rules={200,17};Plant target={.used=1};
 const char *names[]={"ZombieSnorkle","ZombieSnorkleTanglekelp","ZombieSnorkleDoomTanglekelp"};
 for(int n=0;n<3;n++){int type=-1;for(unsigned i=0;i<sizeof(TD_ZOMBIE_DEFS)/sizeof(TD_ZOMBIE_DEFS[0]);i++)if(!strcmp(TD_ZOMBIE_DEFS[i].name,names[n]))type=(int)i;assert(type>=0);Zombie z={.used=1,.hp=200,.type=type,.row=0,.x=cell_cx(4)};
 wet=0;battle_zombie_aquatic_update(w,&lv,&z,.016f);assert(!zombie_snorkel_submerged(&z));battle_damage_normal(&z,10,rules,&fx);assert(z.hp==190);
 wet=1;battle_zombie_aquatic_update(w,&lv,&z,.016f);assert(zombie_snorkel_submerged(&z)&&z.pool_sink>0&&z.dolphin_eat_t<0);for(int i=0;i<12;i++)battle_zombie_aquatic_snorkel_contact(&z,NULL,.1f);assert(z.dolphin_eat_t==0);float hp=z.hp;battle_damage_normal(&z,10,rules,&fx);battle_damage_body(&z,10,rules,&fx);battle_damage_ash(&z,10,rules,&fx);assert(z.hp==hp);
 assert(battle_zombie_aquatic_snorkel_contact(&z,&target,.1f));assert(z.eating&&z.dolphin_eat_t>0&&!zombie_snorkel_submerged(&z));battle_damage_normal(&z,10,rules,&fx);assert(z.hp==hp-10);
 for(int i=0;i<12;i++)battle_zombie_aquatic_snorkel_contact(&z,&target,.1f);assert(!z.dolphin_eat_t&&z.eating&&z.pool_sink==40);
 zombie_sprite_set_pool(1);int frames=0;float fps=0;assert(zombie_sprite_anim(type,ZS_EAT,0,&frames,&fps)&&frames==25);assert(zombie_sprite_anim(type,ZS_EAT_NOARM,0,&frames,&fps)&&frames==25);assert(zombie_sprite_anim(type,ZS_SNORKEL_RISE,0,&frames,&fps)&&frames==12);assert(zombie_sprite_anim(type,ZS_SNORKEL_DIVE,0,&frames,&fps)&&frames==12);assert(fabsf(zombie_sprite_snorkel_rise_sec(type)-1)<.001f);
 assert(zombie_sprite_anim(type,ZS_SNORKEL_SWIM,0,&frames,&fps)&&frames==7&&fps==12);
 float dy=zombie_sprite_snorkel_water_offset(type,160);assert(dy>-20&&dy<10);float expected=(n==0?-15.2f:5.0f)*160/zombie_sprite_ref_h(type);assert(fabsf(dy-expected)<.001f);
 assert(fabsf(zombie_sprite_snorkel_water_offset(type,320)-dy*2)<.001f);
 assert(!battle_zombie_aquatic_snorkel_contact(&z,NULL,.016f)&&zombie_snorkel_submerged(&z));wet=0;battle_zombie_aquatic_update(w,&lv,&z,.016f);assert(!z.in_pool&&!z.pool_sink&&!zombie_snorkel_submerged(&z));battle_damage_body(&z,10,rules,&fx);assert(z.hp==hp-20);wet=1;z.in_pool=1;z.x=LAWN_LEFT_S-1;battle_zombie_aquatic_update(w,&lv,&z,.016f);assert(!z.in_pool&&!zombie_snorkel_submerged(&z));
 }
 free(w);puts("PASS all 3 snorkel types: shore damage, underwater normal/body/ash immunity, rise vulnerable/no early bite, SwimEat and UpToEat metadata, redive and immediate shore exposure");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'snorkel.c'),str(R/'native/src/battle/battle_damage.c'),str(R/'native/src/animation/zombie_sprite.c'),str(R/'native/src/animation/animation_clip.c'),'-Wl,--gc-sections','-lm','-o',str(d/'snorkel')],check=True)
 subprocess.run([str(d/'snorkel')],check=True)
