from pathlib import Path
import subprocess,tempfile,sys
R=Path(__file__).resolve().parents[2]
# Exercises production index and callback adapters, not a duplicate implementation.
with tempfile.TemporaryDirectory() as td:
 d=Path(td);c=d/'probe.c';c.write_text(r'''#include <assert.h>
#include <stdio.h>
#include "battle_projectiles.c"
#include "battle_projectile_scope.h"
static Zombie pool[ZOMBIE_COUNT];static uint64_t seq=10;
static void hp_only(Zombie *z,float amount){z->hp-=amount;}
static void hit_hp(Bullet*b,Zombie*z){(void)b;z->hp-=1;}
static int calls;
static void impact(const Bullet*b){++calls;if(b->jala_fire)pool[17].row=3;}
static void hit_other(Bullet*b,Zombie*z){(void)b;(void)z;pool[17].row=4;pool[17].air=0;pool[17].boss_classic=1;}
static void surprise_death(Bullet*b,Zombie*z){(void)b;z->dying=1;pool[17].row=3;}
static void check_row(BattleProjectileWorld *w,int row,int slot){
 ProjectileRowCandidateQuery q=projectile_query(w,row,row,0,1);
 assert(projectile_row_candidate_next(&q)==slot);assert(projectile_row_candidate_next(&q)==-1);
}
int main(void){
 BattleProjectileWorld w={0};w.zombies=pool;w.zombie_sequence=&seq;
 BattleProjectileEffects fx={0};fx.damage=hp_only;fx.damage_body=hp_only;fx.damage_ash=hp_only;fx.hit=hit_hp;
 pool[3].used=1;pool[3].row=1;pool[3].hp=10000;
 pool[17].used=1;pool[17].row=2;pool[17].air=1;
 g_projectile_zombies=pool;g_projectile_sequence=&seq;g_projectile_active=1;g_projectile_dirty=1;
 check_row(&w,1,3);assert(g_projectile_stats.rebuilds==1);
 for(int i=0;i<1000;i++)projectile_effect_damage(&fx,&pool[3],0.5f);
 fx.hit_single_survivor=plain_pea_single_hit;fx.impact_visual_only=plain_pea_impact;fx.impact=impact;
 Bullet pea={0};pea.camp=BULLET_CAMP_PLANT;pea.dmg=1;
 for(int i=1;i<TD_PROJECTILE_COUNT;++i)if(!strcmp(TD_PROJECTILES[i].name,"Pea"))pea.ptype=i;
 for(int i=0;i<TD_ZOMBIE_DEF_COUNT;++i)if(!strcmp(TD_ZOMBIE_DEFS[i].name,"ZombieNormal"))pool[3].type=i;
 assert(plain_pea_single_hit(&pea,&pool[3]));
 pea.pow_blast=1;assert(!plain_pea_single_hit(&pea,&pool[3]));pea.pow_blast=0;
 pea.land_cell_all=1;assert(!plain_pea_impact(&pea));pea.land_cell_all=0;
 uint64_t before=g_projectile_stats.membership_checks;
 projectile_effect_impact(&fx,&pea);assert(calls==1&&g_projectile_stats.membership_checks==before);
 projectile_effect_hit(&fx,&pea,&pool[3]);assert(pool[3].hp==9499.0f&&g_projectile_stats.membership_checks==before+1);
 pea.dmg=pool[3].hp;assert(!plain_pea_single_hit(&pea,&pool[3]));
 pea.jala_fire=1;assert(!plain_pea_impact(&pea));
 projectile_effect_impact(&fx,&pea);check_row(&w,3,17);
 assert(calls==2&&g_projectile_stats.membership_checks==before+1+ZOMBIE_COUNT);
 pool[17].row=2;projectile_refresh_member(&pool[17]);
 pea.jala_fire=0;pea.dmg=1;fx.hit=surprise_death;
 projectile_effect_hit(&fx,&pea,&pool[3]);check_row(&w,3,17);
 pool[3].dying=0;pool[17].row=2;projectile_refresh_member(&pool[17]);fx.hit=hit_hp;
 uint64_t changed=g_projectile_stats.membership_updates;
 projectile_effect_hit(&fx,NULL,&pool[3]);check_row(&w,1,3);
 assert(g_projectile_stats.rebuilds==1&&g_projectile_stats.membership_updates==changed);
 fx.hit=hit_other;projectile_effect_hit(&fx,NULL,&pool[3]);
 check_row(&w,2,-1);check_row(&w,4,17);
 assert(g_projectile_stats.rebuilds==1&&g_projectile_stats.membership_updates==changed+1);
 ProjectileRowCandidateQuery air=projectile_air_query(&w,4,1);assert(projectile_row_candidate_next(&air)==-1);
 ProjectileRowCandidateQuery bosses=projectile_query(&w,0,0,1,1);assert(projectile_row_candidate_next(&bosses)==17);
 pool[3].used=0;projectile_refresh_member(&pool[3]);check_row(&w,1,-1);
 pool[31].used=1;pool[31].row=1;++seq;projectile_candidates_changed();
 check_row(&w,1,31);assert(g_projectile_stats.rebuilds==2);
 pool[31].row=-1;projectile_refresh_member(&pool[31]);check_row(&w,1,-1);
 ProjectileRowCandidateQuery all=projectile_pool_query(&w,0);assert(projectile_row_candidate_next(&all)==17);assert(projectile_row_candidate_next(&all)==31);
 puts("PASS HP-only callbacks retain index; changed rows/air/boss/used patch slots; births rebuild; invalid-row global membership preserved");
}
''')
 out=d/'probe';subprocess.run(['cc','-std=gnu11','-O1','-DPVZ_PERF_STATS=1','-ffunction-sections','-fdata-sections','-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections',*['-I'+str(p) for p in [R/'native/pc/perf/platform/include',R/'native/src',R/'native/src/battle',R/'native/src/animation',R/'native/src/gameplay',R/'native/src/rendering',R/'native/generated/animate']],str(c),'-lm','-o',str(out)],check=True);subprocess.run([str(out)],check=True)
