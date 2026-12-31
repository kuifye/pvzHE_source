/* Production damage rules versus the immutable legacy functions. */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "battle_damage.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"
void legacy_damage_zombie(Zombie*,float);
void legacy_damage_zombie_body(Zombie*,float);
void legacy_zombie_start_death(Zombie*);
void legacy_zombie_land(Zombie*);
int legacy_update_death(Zombie*,float);
void legacy_bullet_hit(Bullet*,Zombie*);
typedef struct { int kind,a,b,used; float x,hp,armor; } Event;
static Event events[64],expected[64];static size_t count;
static Zombie *active;static int frames,clip_ok,part_mask,spawn_fail;static float fps;
static void event(int kind,int a,int b,float x) {
    assert(count<64);Event *e=&events[count++];e->kind=kind;e->a=a;e->b=b;e->x=x;
    e->used=active->used;e->hp=active->hp;e->armor=active->armor_hp;
}
void zombie_throw_part(Zombie *z,int which) {
    assert(which==0||which==1);event(1,which,z->arm_off,0);z->prt_live[which]=0;
    if(part_mask&(1<<which)) {z->prt_live[which]=1;z->prt_x[which]=z->x+which;z->prt_t[which]=0;}
}
int zombie_sprite_anim(int type,int state,int variant,int *out_frames,float *out_fps) {
    event(2,state,variant,(float)type);*out_frames=frames;*out_fps=fps;return clip_ok;
}
int spawn_zombie(int type,int row,float x) {event(3,type,row,x);return spawn_fail?-1:0;}
void zombie_update_parts(Zombie *z,float dt) {event(4,0,0,dt);z->prt_t[0]+=dt;}
/* v158：桩同步三参数签名；忽略 hypno 以保持 legacy 差分序列一致。 */
static void spawn_imp(int row,float x,int hypno) {(void)hypno;spawn_zombie((int)(td_zombie_find("ZombieImp")-TD_ZOMBIE_DEFS),row,x);}
static int death_clip(int type,int variant,int *f,float *rate) {return zombie_sprite_anim(type,ZS_DEATH,variant,f,rate);}
static const BattleDamageEffects effects={zombie_throw_part,death_clip,spawn_imp};
static BattleDamageRules rules(const Zombie *z) {
    const TowerDefenseZombieDef *d=(z->type<0||z->type>=TD_ZOMBIE_DEF_COUNT)?td_zombie_find("ZombieNormal"):&TD_ZOMBIE_DEFS[z->type];
    return (BattleDamageRules){d->hp,S(td_zombie_find("ZombieNormal")->speed)};
}
static void projectile_damage(Zombie *z,float amount) {battle_damage_normal(z,amount,rules(z),&effects);}
static Zombie normal(void) {
    Zombie z={0};z.used=1;z.type=(int)(td_zombie_find("ZombieNormal")-TD_ZOMBIE_DEFS);
    z.generation=456;z.hp=z.max_hp=rules(&z).body_hp;z.x=W2SX(GRID_X+7*CELL_W);z.row=2;return z;
}
static void clear(Zombie *z) {active=z;count=0;memset(events,0,sizeof(events));}
static void direct(void) {
    frames=120;fps=12;clip_ok=1;part_mask=3;spawn_fail=0;
    Zombie z=normal();clear(&z);float base=rules(&z).body_hp;
    z.hp=base+100;z.armor_hp=100;z.armor=1;z.air=1;z.pogo=1;z.zbh=TD_ZBF_POGO|TD_ZBF_PAPER;
    battle_damage_normal(&z,100,rules(&z),&effects);
    assert(z.hp==base&&!z.armor_hp&&!z.armor&&!z.air&&!z.pogo&&z.popped);
    assert(z.speed==rules(&z).ground_speed&&z.gasp_play&&!z.paper_angry&&count==0);
    z=normal();clear(&z);z.armor_hp=100;z.hp=base+100;z.zbh=TD_ZBF_IMPTHROW;
    battle_damage_body(&z,base,rules(&z),&effects);
    assert(z.hp==100&&z.armor_hp==100&&z.dying&&!z.imp_thrown);
    assert(count==3&&events[0].a==ZS_PART_ARM&&events[1].a==ZS_PART_HEAD&&events[2].kind==2);
    assert(z.die_dur==1.6f&&fabsf(z.die_scale-6.25f)<1e-6f);
    size_t n=count;battle_damage_start_death(&z,&effects);assert(count==n);
    assert(battle_damage_update_death(&z,2,zombie_update_parts)&&!z.used&&z.generation==456);
    assert(events[count-1].kind==4&&events[count-1].used); /* update parts before recycle */
    z=normal();clear(&z);z.zbh=TD_ZBF_IMPTHROW;spawn_fail=1;
    battle_damage_normal(&z,base*0.5f,rules(&z),&effects);
    assert(z.imp_thrown&&z.arm_off&&count==2&&events[0].kind==3&&events[1].a==ZS_PART_ARM);
    battle_damage_normal(&z,1,rules(&z),&effects);assert(count==2); /* once, including failed spawn */
    z=normal();clear(&z);clip_ok=0;
    battle_damage_start_death(&z,&effects);assert(z.die_dur==0.25f&&z.die_scale==1);
    z=normal();clear(&z);battle_damage_normal(&z,0,rules(&z),&effects);assert(!count&&z.hp==base);
}
static uint32_t rng=0x44414d47;
static uint32_t next(void) {rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static float value(float lo,float hi){return lo+(hi-lo)*(next()%10001)/10000.0f;}
int main(void) {
    direct();
    for(unsigned test=0;test<3000;test++) {
        Zombie a={0};a.used=next()%5!=0;a.type=(int)(next()%(TD_ZOMBIE_DEF_COUNT+2))-1;
        a.hp=value(-20,2000);a.max_hp=a.hp;a.armor_hp=value(0,500);a.armor=1;
        a.air=next()%2;a.pogo=next()%2;a.zbh=(next()%2?TD_ZBF_POGO:0)|(next()%2?TD_ZBF_PAPER:0)|(next()%2?TD_ZBF_IMPTHROW:0);
        a.arm_off=next()%2;a.dying=next()%5==0;a.imp_thrown=next()%3==0;
        a.paper_angry=next()%3==0;a.gasp_play=next()%3==0;a.row=next()%ROWS;
        a.x=value(W2SX(GRID_X),W2SX(GRID_X+9*CELL_W));a.speed=value(0,100);a.zvar=next()%3;
        a.die_t=value(0,1);a.die_dur=value(0,2);a.attacking=a.eating=a.atk_started=1;
        a.atk_t=0.2;a.smash_timer=0.3f;Zombie b=a;
        for(unsigned step=0;step<8;step++) {
            unsigned mode=next()%6;float damage=step%6==0?-1:value(0,600),dt=value(0,2);
            frames=(int)(next()%150)-1;fps=next()%3?12.0f:0;clip_ok=next()%2;
            part_mask=next()%4;spawn_fail=next()%2;
            Bullet ba={0};ba.used=1;ba.dmg=damage;ba.frozen=next()%2;ba.butter=next()%2;Bullet bb=ba;
            clear(&a);int old_result=0,new_result=0;
            if(mode==0)legacy_damage_zombie(&a,damage);
            else if(mode==1)legacy_damage_zombie_body(&a,damage);
            else if(mode==2)legacy_zombie_start_death(&a);
            else if(mode==3)old_result=legacy_update_death(&a,dt);
            else if(mode==4)legacy_zombie_land(&a);
            else legacy_bullet_hit(&ba,&a);
            size_t n=count;memcpy(expected,events,n*sizeof(Event));
            clear(&b);
            if(mode==0)battle_damage_normal(&b,damage,rules(&b),&effects);
            else if(mode==1)battle_damage_body(&b,damage,rules(&b),&effects);
            else if(mode==2)battle_damage_start_death(&b,&effects);
            else if(mode==3)new_result=battle_damage_update_death(&b,dt,zombie_update_parts);
            else if(mode==4)battle_damage_land(&b,rules(&b).ground_speed);
            else battle_damage_projectile_hit(&bb,&b,projectile_damage);
            if(memcmp(&ba,&bb,sizeof ba)||old_result!=new_result||n!=count||memcmp(expected,events,n*sizeof(Event))||memcmp(&a,&b,sizeof(a))) {
                fprintf(stderr,"Damage mismatch case=%u step=%u mode=%u effects=%zu/%zu\n",test,step,mode,count,n);return 1;
            }
        }
    }
    puts("PASS direct armor/body/death cases; 24000 differential state and effect-order steps");return 0;
}
