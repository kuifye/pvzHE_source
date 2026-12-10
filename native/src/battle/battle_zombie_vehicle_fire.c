/* T27 vehicle FireComponent. Preserve every launch event and RNG draw.
 * The first-free projectile-slot writer lives in battle_zombie_fire_projectile. */
#include <math.h>
#include <string.h>
#include "battle_zombie_vehicle_fire.h"
#include "battle_zombie_fire_projectile.h"
#include "zombie_imp_flight.h"
#include "zombie_fire_policy.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "plant_behavior.h"
#include "zombie_sprite.h"
#include "audio_sfx.h"

/* Vehicle attacks own movement until the complete throw animation has ended. */
static int zombie_vehicle_target(const BattleZombieVehicleFireContext *ctx,const Zombie *z,float *tx){
    Game *w=ctx->world;
    if(z->hypno)return ctx->ally_row_target(w,z->row,z->x,tx);
    if(z->row<0 || z->row>=ROWS)return 0;
    int all_rows=!strcmp(zdef(z)->name,"ZombieCatapow");
    int r0=all_rows?0:z->row,r1=all_rows?ROWS-1:z->row;
    for(int r=r0;r<=r1;r++)for(int c=0;c<COLS;c++){
        if(cell_cx(c)>=z->x-S(12.0f))continue;
        for(int sl=0;sl<TD_SLOT_COUNT;sl++){
            Plant *p=&w->plants[r][c][sl];
            if(!p->used || p->floating || sl==TD_SLOT_AIR || pb_is_spike(p->type) || !ctx->plant_target(p->type))continue;
            *tx=cell_cx(c);return 1;
        }
    }
    return 0;
}
static void zombie_vehicle_release(const BattleZombieVehicleFireContext *ctx,Zombie *z,const ZombieFireDef *d){
    Game *w=ctx->world;
    if(d->spawn && d->spawn[0]){
        int type=ztype_by_name(d->spawn);
        if(type<=0 || !ctx->effects || !ctx->effects->plants || !ctx->effects->plants->spawn_zombie)return;
        float x0=z->x+(z->hypno?-S(70.0f):S(70.0f));
        int slot=ctx->effects->plants->spawn_zombie(type,z->row,x0);
        if(slot<0 || slot>=ZOMBIE_COUNT)return;
        Zombie *p=&w->zombies[slot];
        if(z->hypno)zombie_hypnotize(p);
        if(!strcmp(d->zombie,"ZombieImppult")){
            float rf=ctx->effects->plants->rndf?ctx->effects->plants->rndf(0.0f,1.0f):0.5f;
            p->imp_fly=1;p->imp_fly_t=0.0f;p->imp_fly_x0=x0;
            p->imp_fly_x1=cell_cx(3)+rf*(cell_cx(5)-cell_cx(3));
            if(z->hypno)p->imp_fly_x1=x0+fabsf(p->imp_fly_x1-x0);
            p->imp_fly_z=GARG_IMP_START_Z;p->imp_fly_hi=GARG_IMP_ARC_Z;
            p->imp_fly_dur=GARG_IMP_ARC_SEC+GARG_IMP_SEC_CELL*fabsf(p->imp_fly_x1-x0)/S(CELL_W);
            p->eating=0;p->attacking=0;p->anim=0.0f;
        }
        return;
    }
    int shots=d->burst>0?d->burst:1;
    for(int i=0;i<shots;i++){
        int row=z->row;float tx=z->vehicle_target;
        /* Catapow chooses four independent basketball targets across rows. */
        if(!strcmp(d->zombie,"ZombieCatapow") && !z->hypno){
            int rows[ROWS*COLS],cols[ROWS*COLS],n=0;
            for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++){
                if(cell_cx(c)>=z->x-S(12.0f))continue;
                for(int sl=0;sl<TD_SLOT_COUNT;sl++){
                    Plant *p=&w->plants[r][c][sl];
                    if(p->used && !p->floating && sl!=TD_SLOT_AIR && !pb_is_spike(p->type) && ctx->plant_target(p->type)){rows[n]=r;cols[n++]=c;break;}
                }
            }
            if(n){float rf=ctx->effects->plants->rndf?ctx->effects->plants->rndf(0.0f,0.99999f):0.5f;int k=(int)(rf*n);if(k>=n)k=n-1;row=rows[k];tx=cell_cx(cols[k]);}
        }
        battle_zombie_fire_bullet(w,z,d,row,z->row,tx,z->hypno);
    }
}
int battle_zombie_vehicle_fire_try(const BattleZombieVehicleFireContext *ctx,Zombie *z,float dt){
    const ZombieFireDef *d=zombie_fire_of(z->fire_id);
    if(!d || d->ammo<=0)return 0;
    z->vehicle_wait=0;
    if(z->dying || z->freeze>0.0f || z->butter || z->seal_t>0.0f || z->rise_t>0.0f)return 0;
    int frames=32,event=17;float fps=12.0f;
    zombie_sprite_vehicle_fire_info(z->type,&frames,&fps,&event);
    float end=frames/fps,release=event/fps;
    z->fire_cd-=dt;
    if(!z->vehicle_firing){
        if(z->fire_ammo<=0)return 0;
        if(!z->hypno && z->x>=cell_cx(COLS-1))return 0;
        float tx;if(!zombie_vehicle_target(ctx,z,&tx))return 0;
        z->vehicle_wait=1;
        z->eating=0;z->attacking=0;
        if(z->fire_cd>0.0f){z->vehicle_t+=dt;return 1;}
        z->vehicle_firing=1;z->vehicle_wait=0;z->vehicle_t=0.0f;z->vehicle_target=tx;
        z->fire_cd=d->interval;
    }
    float prev=z->vehicle_t;z->vehicle_t+=dt;
    z->eating=0;z->attacking=0;
    if(prev<release && z->vehicle_t>=release){
        zombie_vehicle_release(ctx,z,d);z->fire_ammo--;
        audio_sfx_play("Basketball");
    }
    if(z->vehicle_t>=end){z->vehicle_firing=0;z->vehicle_wait=z->fire_ammo>0;z->vehicle_t=0.0f;z->anim=0.0f;}
    return 1;
}

