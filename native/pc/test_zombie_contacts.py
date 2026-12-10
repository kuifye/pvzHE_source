from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','rendering','gameplay','scenes','audio','debug','platform','zen']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'contacts.c').write_text('''#include <assert.h>
#include <stdio.h>
#include "battle_zombies.c"
float GRID_X=248,GRID_Y=75,CELL_W=80,CELL_H=98,CAM_X=90.6f,CAM_Y=0;
Game g={.rows=5};float MOWER_WORLD_X=230;int battle_grid_cols(void){return 9;}
static int sounds,brain_hits,hits;
void audio_sfx_play(const char*n){(void)n;++sounds;}
void izm_on_zombie_house(Game*w,Zombie*z){(void)w;(void)z;++brain_hits;}
float plant_apply_damage(Game*w,Plant*p,float damage,PlantHurtKind kind,const BattlePlantEffects*fx){(void)w;(void)fx;assert(kind==PLANT_HURT_BULLET);assert(damage==100);p->hp-=damage;++hits;return damage;}
const TowerDefenseZombieDef *zdef(const Zombie*z){return &TD_ZOMBIE_DEFS[z->type];}
int main(void){Game*w=calloc(1,sizeof(*w));assert(w);BattlePlantEffects plants={0};BattleZombieEffects fx={.plants=&plants};BattleZombiesContext ctx={.world=w,.effects=&fx};
 Zombie z={.used=1,.row=0,.air=1};z.x=W2SX(MOWER_WORLD_X)-27;w->mower_alive[0]=1;w->end_timer=99;assert(zombie_check_house(&ctx,&z));assert(w->state==ST_LOSE&&w->end_timer==0&&!w->mower_running[0]);
 w->state=ST_PLAY;z.air=0;assert(!zombie_check_house(&ctx,&z));assert(w->mower_running[0]&&w->state==ST_PLAY);
 w->mower_alive[0]=0;assert(zombie_check_house(&ctx,&z)&&w->state==ST_LOSE);
 w->state=ST_PLAY;w->izm_mode=1;z.air=1;assert(zombie_check_house(&ctx,&z)&&brain_hits==1&&w->state==ST_PLAY);w->izm_mode=0;
 for(int i=0;i<(int)(sizeof(TD_ZOMBIE_DEFS)/sizeof(TD_ZOMBIE_DEFS[0]));i++)if(!strcmp(TD_ZOMBIE_DEFS[i].name,"ZombieBalloonBomb"))z.type=i;
 z.used=1;z.air=0;z.x=cell_cx(2);Plant *p=&w->plants[0][2][TD_SLOT_GROUND];*p=(Plant){.used=1,.hp=300};
 Plant *near=&w->plants[1][2][TD_SLOT_GROUND];*near=(Plant){.used=1,.hp=300};Plant *far=&w->plants[3][2][TD_SLOT_GROUND];*far=(Plant){.used=1,.hp=300};
 assert(!zombie_try_contact_gift(&ctx,&z,NULL)&&z.used);int before=sounds;
 assert(zombie_try_contact_gift(&ctx,&z,p));assert(!z.used&&p->hp==200&&near->hp==200&&far->hp==300&&hits==2&&sounds==before+1&&w->impacts[0].kind==13);
 assert(!zombie_try_contact_gift(&ctx,&z,p)&&hits==2);free(w);puts("PASS flying house breach, ground mower, IZM brain, contact gift area 100 damage, explosion and sound once");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'contacts.c'),'-Wl,--gc-sections','-lm','-o',str(d/'contacts')],check=True)
 subprocess.run([str(d/'contacts')],check=True)
