from pathlib import Path
import tempfile,subprocess
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','rendering','gameplay','scenes','audio','debug','platform','zen']]
with tempfile.TemporaryDirectory() as temp:
 d=Path(temp);c=d/'test.c';c.write_text(r'''
#include <assert.h>
#include <stdio.h>
#include "battle_plants.c"
Game g;const TowerDefenseLevelConfig *g_level;float GRID_X=248,GRID_Y=75,CELL_W=80,CELL_H=98,CAM_X=90.6f,CAM_Y=0;static int sounds;
static const TowerDefensePlantRow plant={.saveName="PlantChomperBlow"};
static const TowerDefensePlantRow classic={.saveName="PlantChomper"};
const TowerDefensePlantRow *pdef(int type){return type==1?&classic:&plant;}
static void hurt(Zombie *z,float dmg){assert(dmg==40);z->hp-=dmg;}
int pb_is_chomper(int type){(void)type;return 1;}
void audio_sfx_play(const char*n){assert(!strcmp(n,"BigChomp"));++sounds;}
int main(void){Game *world=calloc(1,sizeof(*world));assert(world);BattlePlantsContext ctx={.world=world};Plant p={.used=1,.type=0,.bite_pending=1};Zombie*z=&world->zombies[0];
uint64_t generation=0;assert(battle_zombie_begin_lifetime(z,&generation));z->hp=3000;z->row=0;z->x=cell_cx(4);z->type=(int)(td_zombie_find("ZombieGargantuar")-TD_ZOMBIE_DEFS);p.bite_target=battle_zombie_handle(world->zombies,0);
const PlantActionProfile*profile=plant_visual_profile(plant.saveName,PLANT_VISUAL_ATTACK);assert(profile&&profile->fps>0);float event=profile->event/profile->fps;
p.bite_pending=0;p.melee_timer=1.5f;assert(comp_chomper_try(&ctx,&p,0,2,&plant,0)==1);assert(!p.bite_pending);p.bite_pending=1;float x=z->x;chomper_pull_target(&ctx,&p,0,2,&plant,.5f);assert(z->x==x);
plant_update_bite_pending(&ctx,&p,0,2,&plant,event-.05f,.1f);assert(z->used&&z->hp==3000&&!p.bite_pending&&!p.chew_timer&&!sounds);
for(int i=0;i<TD_ZOMBIE_DEF_COUNT;i++){z->type=i;if(TD_ZOMBIE_DEFS[i].physique==TD_ZP_HUGE)assert(!chomp_can_swallow(z));}
z->type=(int)(td_zombie_find("ZombieNormal")-TD_ZOMBIE_DEFS);z->x=x;p.bite_pending=0;p.melee_timer=1.5f;assert(comp_chomper_try(&ctx,&p,0,2,&plant,0)==1&&p.bite_pending);chomper_pull_target(&ctx,&p,0,2,&plant,.5f);assert(z->x<x);
plant_update_bite_pending(&ctx,&p,0,2,&plant,event-.05f,.1f);assert(!z->used&&p.chew_timer==14&&sounds==1);
BattlePlantEffects fx={.damage_zombie=hurt};ctx.effects=&fx;
p=(Plant){.used=1,.type=1,.bite_pending=1};
z->used=1;z->type=(int)(td_zombie_find("ZombieGargantuar")-TD_ZOMBIE_DEFS);
z->x=cell_cx(2)+10;z->hp=3000;
profile=plant_visual_profile(classic.saveName,PLANT_VISUAL_ATTACK);
assert(profile&&profile->fps>0);event=profile->event/profile->fps;
plant_update_bite_pending(&ctx,&p,0,2,&classic,event-.05f,.1f);
assert(z->used&&z->hp==2960&&!p.chew_timer&&!p.bite_pending);
z->type=(int)(td_zombie_find("ZombieNormal")-TD_ZOMBIE_DEFS);
z->zbh=TD_ZBF_POLE;z->pole_state=2;p.bite_pending=1;
plant_update_bite_pending(&ctx,&p,0,2,&classic,event-.05f,.1f);
assert(z->used&&!p.chew_timer&&!p.bite_pending);
z->freeze=1;p.bite_pending=1;
plant_update_bite_pending(&ctx,&p,0,2,&classic,event-.05f,.1f);
assert(!z->used&&p.chew_timer==14&&!p.bite_pending);
free(world);puts("PASS pull excludes giants; classic bites giant, misses active vault and swallows immobilized target");}
''')
 out=d/'test';subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(c),str(R/'native/src/battle/battle_entities.c'),str(R/'native/src/animation/plant_visual_action.c'),'-Wl,--gc-sections','-lm','-o',str(out)],check=True);subprocess.run([str(out)],check=True)
