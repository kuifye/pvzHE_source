#ifndef ZOMBIE_POGO_H
#define ZOMBIE_POGO_H
#include "battle_internal.h"
/* Original ySpeed=-300/-400, gravity=490; positive lift is upward. */
static inline float zombie_pogo_period(const Zombie *z) {
    return (z->pogo>=4 ? 800.0f : 600.0f)/490.0f;
}
static inline float zombie_pogo_lift(const Zombie *z) {
    if(z->dying)return 0;
    if(!z->pogo) {
        if(z->pole_jt<0) { float k=-z->pole_jt/.25f; return z->pogo_t*k*k; }
        return 0;
    }
    float t=z->pole_jt,v=z->pogo>=4?400.0f:300.0f;
    float h=v*t-245.0f*t*t;
    return h>0?h:0;
}
static inline void zombie_pogo_drop(Zombie *z,float ground_speed,int remove_armor) {
    float height=zombie_pogo_lift(z);
    if(remove_armor){z->hp-=z->armor_hp;z->armor_hp=0;z->armor=0;}
    z->pogo=0;z->pogo_t=height;z->pole_jt=height>0?-.25f:0;
    z->speed=ground_speed;z->anim=0;
}
#endif
