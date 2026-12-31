/* Direct tests plus differential comparison with the immutable pre-extraction
 * phase. The runner obtains that phase from Git, not a rewritten simulation. */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "battle_projectiles.h"
#include "battle_gloom.h"
#include "battle_geometry.h"
#include "battle_collision.h"
#include "battle_entities.h"

float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;
Game g; /* legacy reference only; production receives its Game explicitly */
void legacy_projectiles_update(float dt);
static Game *active;
typedef struct { int kind, zombie, bullet; float amount; } Effect;
static Effect events[32768], expected[32768];
static size_t count;
static void record(int kind, Zombie *z, Bullet *b, float amount) {
    assert(count < sizeof(events)/sizeof(events[0]));
    Effect *e=&events[count++];
    e->kind=kind;e->zombie=(int)(z-active->zombies);
    e->bullet=b?(int)(b-active->bullets):-1;e->amount=amount;
}
void damage_zombie_body(Zombie *z,float amount) {
    record(3,z,NULL,amount);z->hp-=amount;
    if(z->hp<=0)z->dying=1;
}
void damage_zombie(Zombie *z,float amount) {
    record(2,z,NULL,amount);
    float armor=fminf(z->armor_hp,amount);z->armor_hp-=armor;z->hp-=amount-armor;
    if(z->hp<=0)z->dying=1;
}
void bullet_hit(Bullet *b,Zombie *z) {
    record(1,z,b,b->dmg);b->used=0;z->hp-=b->dmg;
    if(z->hp<=0)z->dying=1;
}
static const BattleProjectileEffects effects={bullet_hit,damage_zombie,damage_zombie_body,0,0,damage_zombie,0};
static Game actual;
static uint32_t state=0x4e56505a;
static uint32_t random_u32(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static float range(float lo,float hi){return lo+(hi-lo)*(random_u32()%10001)/10000.0f;}
static void reset(void){memset(&g,0,sizeof(g));g.rows=5;active=&g;count=0;}
static Zombie *zombie(int slot,int row,float x) {
    Zombie *z=&g.zombies[slot];
    assert(battle_zombie_begin_lifetime(z,&g.zombie_sequence));
    z->row=row;z->x=x;z->hp=100;return z;
}
static Bullet *bullet(int slot,int row,float x) {
    Bullet *b=&g.bullets[slot];b->used=1;b->row=row;b->x=x;
    b->y=cell_shot_y(row);b->dir=1;b->speed=10;b->life=5;
    b->dmg=7;b->hit_radius=15;return b;
}
static void direct_cases(void) {
    reset();Zombie *z=zombie(0,0,100);Bullet *b=bullet(0,0,90);
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),1,&effects);
    assert(!b->used && z->hp==93 && count==1 && events[0].kind==1);
    reset();zombie(0,0,100);zombie(70,0,100);b=bullet(0,0,100);b->pierce=1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(count==2 && g.zombies[0].hp==93 && g.zombies[70].hp==93);
    assert(b->used && b->hitmask[0]==1 && b->hitmask[1]==(1ull<<6));
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);assert(count==2);
    reset();z=zombie(0,1,300);b=bullet(0,1,100);b->track=1;b->speed=400;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),1,&effects);
    assert(!b->used && z->hp==93 && count==1 && fabsf(b->x-285)<0.01f);
    reset();zombie(0,1,200);zombie(1,2,200);zombie(2,3,200);
    b=bullet(0,2,200);b->lob=1;b->aoe=1;b->target_row=2;b->target_y=b->y;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);assert(!b->used && count==3);
    for(size_t i=0;i<count;i++)assert(events[i].kind==2);
}
static void melon_hit(Bullet *b, Zombie *z) {
    z->hp -= b->dmg;
    if (b->frozen) z->slow = 3.0f;
    b->used = 0;
}
static void melon_cases(void) {
    static const BattleProjectileEffects fx = {melon_hit, damage_zombie, damage_zombie_body, 0, 0, damage_zombie, 0, 0};
    for (int icy = 0; icy < 2; ++icy) {
        reset();
        float x = cell_cx(5);
        Zombie *direct = zombie(0, 2, x), *splash = zombie(1, 1, x);
        Zombie *outside = zombie(2, 1, cell_cx(6));
        Bullet *b = bullet(0, 2, x);
        b->ptype = icy ? 34 : 20; b->frozen = icy;
        b->lob = 1; b->target_row = 2; b->target_y = b->y; b->dmg = 80;
        battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&fx);
        assert(direct->hp == 20 && splash->hp == 80 && outside->hp == 100);
        assert(!icy || (direct->slow == 3 && splash->slow == 3));
        reset(); x = cell_cx(5); splash = zombie(0, 1, x);
        b = bullet(0, 2, x); b->ptype = icy ? 34 : 20; b->frozen = icy;
        b->lob = 1; b->target_row = 2; b->target_y = b->y; b->dmg = 80;
        battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&fx);
        assert(splash->hp == 80 && (!icy || splash->slow == 3));
    }
}
static int gloom_count;
static Zombie *gloom_target;
static void capture_gloom(const Bullet *b, Zombie *z) {
    (void)b; ++gloom_count; gloom_target = z;
}
static void catapult_cases(void) {
    static const BattleProjectileEffects fx = {melon_hit, damage_zombie, damage_zombie_body, 0, capture_gloom, damage_zombie, 0, 0};
    reset(); gloom_count = 0; gloom_target = 0;
    Zombie *z = zombie(0, 2, 300);
    Bullet *b = bullet(0, 2, 300);
    b->ptype = 39; b->lob = b->catapult_physics = 1; b->target_row = 2;
    b->target_y = b->y; b->y -= S(101); b->vy = -10; b->has_target = 1;
    b->target_id = battle_zombie_handle(g.zombies, 0);
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies), 0, &fx);
    assert(b->used && gloom_count == 0); /* ascent is never a hit */
    b->vy = 1; b->y = b->target_y - S(99);
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies), 0, &fx);
    assert(!b->used && z->hp == 93 && gloom_count == 1 && gloom_target == z);
    reset(); gloom_count = 0; gloom_target = z = 0;
    z = zombie(0, 2, 400); b = bullet(0, 2, 300);
    b->ptype = 39; b->lob = b->catapult_physics = 1; b->target_row = 2;
    b->target_y = b->y; b->y -= S(1); b->vy = S(100); b->has_target = 1;
    b->target_id = battle_zombie_handle(g.zombies, 0);
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies), 0.02f, &fx);
    assert(!b->used && z->hp == 100 && gloom_count == 1 && !gloom_target);
}
static void gloom_timer_cases(void) {
    reset();
    Zombie *z = zombie(0, 2, cell_cx(5)); z->hp = 200;
    Zombie *near = zombie(1, 1, cell_cx(5)); near->hp = 200;
    Zombie *far = zombie(2, 4, cell_cx(5)); far->hp = 200;
    Bullet *b = bullet(0, 2, z->x); b->target_row = 2; b->target_y = b->y;
    battle_gloom_spawn(&g, b, z);
    battle_gloom_update(&g, 0, damage_zombie);
    assert(z->hp == 180 && near->hp == 180 && far->hp == 200);
    battle_gloom_update(&g, 0.19f, damage_zombie); assert(z->hp == 180);
    z->x += S(150); near->x = z->x;
    battle_gloom_update(&g, 0.02f, damage_zombie); assert(z->hp == 160 && near->hp == 160);
    battle_gloom_update(&g, 0.41f, damage_zombie); assert(z->hp == 120 && near->hp == 120);
    battle_gloom_update(&g, 1.0f, damage_zombie); assert(z->hp == 120);
}
static void rotation_cases(void) {
    reset(); Bullet *b = bullet(0, 2, 300); b->ptype = 20; b->lob = 1; b->target_y = b->y + 1000;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies), 0.1f, &effects);
    assert(fabsf(battle_projectile_visual_angle(b) - 0.5f) < 0.001f);
    reset(); b = bullet(0, 2, 300); b->ptype = 8; b->lob = 1; b->vx = 100; b->vy = -100;
    assert(fabsf(battle_projectile_visual_angle(b) + 0.785398f) < 0.001f);
    reset(); Zombie *z = zombie(0, 3, 400); b = bullet(0, 2, 300); b->ptype = 3;
    b->track = 1; b->speed = 30; b->hit_radius = 1;
    float expected = atan2f(cell_shot_y(z->row) - b->y, z->x - b->x) * 0.5f;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies), 0.1f, &effects);
    assert(fabsf(battle_projectile_visual_angle(b) - expected) < 0.001f);
    reset(); b = bullet(0, 2, 300); b->ptype = 1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies), 0.1f, &effects);
    assert(battle_projectile_visual_angle(b) == 0.0f);
}
static void policy_cases(void) {
    for(int mode=0;mode<5;mode++) {
        reset();Bullet *q=bullet(0,0,100);q->life=-1;q->target_y=1000;
        q->pierce=mode==1;q->angle=mode==2;q->lob=mode==3;q->track=mode==4;
        battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
        assert(q->used && q->life==-1);
        q->lifetime_limited=1;
        battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
        assert(!q->used && count==0);
    }
    reset();Bullet *b=bullet(0,0,100);b->life=-1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(b->used && b->life==-1); /* no default TTL in any mode */
    b->pierce=1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(b->used);
    b->lifetime_limited=1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(!b->used);
    reset();Zombie *z=zombie(0,0,100);z->dying=1;b=bullet(0,0,100);
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(b->used && count==0);
    b->lob=1;b->aoe=1;b->target_row=0;b->target_y=b->y;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(!b->used && count==1 && events[0].kind==2); /* unresolved lob exception */
    reset();b=bullet(0,0,100);float y=b->y;b->track=1;b->vx=10;b->vy=20;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),1,&effects);
    assert(b->x>100 && b->y>y); /* no-target tracking advances both coordinates */
    reset();b=bullet(0,0,100);b->pierce=b->angle=b->lob=b->track=1;b->vy=20;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),1,&effects);
    assert(b->x==110 && b->vy==20 && b->life==5); /* pierce wins; no default timer */
    BattleProjectileBounds bounds=battle_projectile_map_bounds(WORLD_W,WORLD_H);
    assert(bounds.left==W2SX(-100) && bounds.right==W2SX(WORLD_W+100));
    b->x=bounds.right+S(15);b->y=100;
    assert(!battle_projectile_outside_bounds(b,&bounds)); /* touching counts */
    b->x+=1;assert(battle_projectile_outside_bounds(b,&bounds));
    b->x=100;b->y=bounds.top-S(15)-1;
    assert(battle_projectile_outside_bounds(b,&bounds));
    /* Explicit expiry cannot masquerade as a ground impact. */
    reset();zombie(0,0,100);b=bullet(0,0,100);b->lob=1;b->aoe=1;
    b->target_row=0;b->target_y=b->y+100;b->lifetime_limited=1;b->life=0.1f;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.2f,&effects);
    assert(!b->used && count==0);
    /* Flying lob trajectories are allowed above the map before landing. */
    reset();b=bullet(0,0,100);b->lob=1;b->y=-100;b->target_y=100;b->life=-1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(b->used);
    /* Retain a valid tracking target even outside the projectile map rectangle. */
    reset();z=zombie(0,0,bounds.right+100);b=bullet(0,0,bounds.right+50);
    b->track=1;b->has_target=1;b->target_id=battle_zombie_handle(g.zombies,0);
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(b->used && b->has_target);
    z->used=0;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(!b->used); /* no target: use rectangle bounds */
    /* Exhaustive combinations of the currently represented eligibility bits. */
    for(unsigned bits=0;bits<16;bits++)for(int air=0;air<2;air++) {
        Zombie t={0};Bullet shot={0};t.used=bits&1;t.hypno=(bits&2)!=0;
        t.dying=(bits&4)!=0;t.air=(bits&8)!=0;shot.air_hit=air;
        int base=t.used&&!t.hypno&&(!t.air||air);
        assert(battle_projectile_target_allowed(&t,&shot,BATTLE_TARGET_ACQUIRE)==(base&&!t.dying));
        assert(battle_projectile_target_allowed(&t,&shot,BATTLE_TARGET_LOB_COMPAT)==base);
    }
}
static void random_scene(unsigned case_no) {
    reset();
    for(int i=0;i<32;i++) {
        int slot=(i*7)%ZOMBIE_COUNT;Zombie *z=zombie(slot,(int)(random_u32()%ROWS),range(100,650));
        z->hp=range(1,400);z->armor_hp=range(0,100);
        z->hypno=(random_u32()%7)==0;z->air=(random_u32()%5)==0;z->dying=(random_u32()%9)==0;
    }
    for(int i=0;i<32;i++) {
        int row=(int)(random_u32()%ROWS);Bullet *b=bullet(i,row,range(100,650));
        unsigned mode=(case_no+i)%5;b->pierce=mode==1;b->angle=mode==2;b->lob=mode==3;b->track=mode==4;
        if(case_no<16) {
            b->pierce=(case_no&1)!=0;b->angle=(case_no&2)!=0;
            b->lob=(case_no&4)!=0;b->track=(case_no&8)!=0;
        } else if(case_no%7==0)b->pierce=b->angle=b->lob=b->track=1;
        /* Differential oracle covers unchanged modes only. Stable tracking is
         * verified by explicit identity cases below, not forced to match a bug. */
        if(b->track && !b->pierce && !b->angle && !b->lob)b->track=0;
        b->dir=(random_u32()%2)?1:-1;b->speed=range(1,700);b->vx=range(-500,500);b->vy=range(-300,300);
        b->dmg=range(1,50);b->hit_radius=range(1,60);b->air_hit=random_u32()%2;
        b->life=10;b->aoe=(random_u32()%4==0)?(int)(random_u32()%3):0;
        b->target_row=(int)(random_u32()%ROWS);b->target_x=range(100,650);
        b->target_y=cell_shot_y(b->target_row);b->has_target=random_u32()%2;
    }
    actual=g;
}
static void tracking_identity_cases(void) {
    reset();Zombie *near=zombie(0,1,300),*locked=zombie(1,1,310);
    Bullet *b=bullet(0,1,100);b->track=1;b->speed=1;
    b->has_target=1;b->target_row=1;b->target_x=310;
    b->target_id=battle_zombie_handle(g.zombies,1);
    ZombieHandle old=b->target_id;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),1,&effects);
    assert(battle_zombie_resolve(g.zombies,b->target_id)==locked && b->target_x==310);
    assert(count==0 && near->hp==100);
    /* A jump or row transition must not change entity identity. */
    locked->x=420;locked->row=3;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),1,&effects);
    assert(b->target_id.generation==old.generation && b->target_row==3 && b->target_x==420);
    /* Reuse the slot at the old location: old ID must not become the new entity. */
    locked->used=0;assert(!battle_zombie_resolve(g.zombies,old));
    Zombie *replacement=zombie(1,1,310);
    assert(replacement->generation!=old.generation && !battle_zombie_resolve(g.zombies,old));
    near->x=200;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(battle_zombie_resolve(g.zombies,b->target_id)==near);
    /* A valid handle is still rejected when its owner becomes ineligible. */
    near->dying=1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(battle_zombie_resolve(g.zombies,b->target_id)==replacement);
    replacement->hypno=1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(!b->has_target && !b->target_id.generation && !b->target_id.slot_plus_one);
    replacement->hypno=0;replacement->air=1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(!b->has_target);
    b->air_hit=1;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0,&effects);
    assert(battle_zombie_resolve(g.zombies,b->target_id)==replacement);
    assert(!battle_zombie_resolve(g.zombies,(ZombieHandle){0}));
    assert(!battle_zombie_resolve(g.zombies,(ZombieHandle){1,ZOMBIE_COUNT+1}));
    Zombie *last=zombie(ZOMBIE_COUNT-1,0,100);
    ZombieHandle last_id=battle_zombie_handle(g.zombies,ZOMBIE_COUNT-1);
    assert(last_id.slot_plus_one==ZOMBIE_COUNT && battle_zombie_resolve(g.zombies,last_id)==last);
    assert(!battle_zombie_handle(g.zombies,-1).generation);
    assert(!battle_zombie_handle(g.zombies,ZOMBIE_COUNT).generation);
    /* Sequence must survive memset of a reused slot and not wrap at overflow. */
    Zombie free_slot={0};uint64_t sequence=UINT32_MAX;
    assert(battle_zombie_begin_lifetime(&free_slot,&sequence));
    assert(sequence==(uint64_t)UINT32_MAX+1 && free_slot.generation==sequence);
    assert(!battle_zombie_begin_lifetime(&free_slot,&sequence));
    free_slot.used=0;sequence=UINT64_MAX;
    assert(!battle_zombie_begin_lifetime(&free_slot,&sequence) && !free_slot.used);
}
static void collision_cases(void) {
    float t=99;
    assert(battle_segment_circle_contact(0,0,10,0,5,0,1,&t)==BATTLE_CIRCLE_ENTRY);
    assert(fabsf(t-0.4f)<1e-6f);
    t=99;
    assert(battle_segment_circle_contact(0,0,5,0,5,0,1,&t)==BATTLE_CIRCLE_ENDPOINT);
    assert(t==99);
    assert(battle_segment_circle_contact(0,1,10,1,5,0,1,&t)==BATTLE_CIRCLE_ENTRY);
    assert(fabsf(t-0.5f)<1e-6f);
    t=99;
    assert(battle_segment_circle_contact(0,2,10,2,5,0,1,&t)==BATTLE_CIRCLE_NONE);
    assert(t==99);
    assert(battle_segment_circle_contact(0,0,0,0,5,0,1,&t)==BATTLE_CIRCLE_NONE);
    assert(battle_segment_circle_contact(5,0,5,0,5,0,1,NULL)==BATTLE_CIRCLE_ENDPOINT);
    /* Preserve this known legacy limitation instead of silently fixing it. */
    assert(battle_segment_circle_contact(5,0,10,0,5,0,1,NULL)==BATTLE_CIRCLE_NONE);
}
/* Piercing hit records must follow entity lifetime, not the array index.
 * hitmask is a ZOMBIE_COUNT-bit slot bitmap; without invalidation on slot reuse a new
 * zombie inherits the previous occupant's "already hit" bit and is skipped. */
static void hitmask_slot_reuse_cases(void) {
    reset();
    Zombie *old = zombie(10, 2, 600);
    Bullet *b = bullet(0, 2, 600);
    b->pierce = 1;
    uint64_t old_generation = old->generation;

    battle_projectiles_update(battle_projectile_world(g.bullets, g.zombies), 0, &effects);
    assert(count == 1 && events[0].zombie == 10 && events[0].kind == 3);
    assert(b->used && (b->hitmask[0] & (1ull << 10)));
    /* Same entity must not be settled twice. */
    battle_projectiles_update(battle_projectile_world(g.bullets, g.zombies), 0, &effects);
    assert(count == 1);

    /* Old zombie dies, the slot is reused by a brand new entity. */
    g.zombies[10].used = 0;
    Zombie *fresh = zombie(10, 2, 600);
    assert(fresh->generation != old_generation);

    /* Stale bit still blocks the new entity: this is the bug being fixed. */
    battle_projectiles_update(battle_projectile_world(g.bullets, g.zombies), 0, &effects);
    assert(count == 1);

    /* Production spawn_zombie invalidates the slot right after begin_lifetime.
     * The probe calls begin_lifetime directly, so it performs that step here. */
    battle_projectiles_forget_zombie(g.bullets, 10);
    battle_projectiles_update(battle_projectile_world(g.bullets, g.zombies), 0, &effects);
    assert(count == 2 && events[1].zombie == 10 && events[1].kind == 3);
    /* The new entity is settled once as well. */
    battle_projectiles_update(battle_projectile_world(g.bullets, g.zombies), 0, &effects);
    assert(count == 2);

    /* Other slots and out-of-range arguments stay untouched. */
    assert(b->hitmask[0] & (1ull << 10));
    battle_projectiles_forget_zombie(g.bullets, 9);
    assert(b->hitmask[0] & (1ull << 10));
    battle_projectiles_forget_zombie(g.bullets, -1);
    battle_projectiles_forget_zombie(g.bullets, ZOMBIE_COUNT);
    battle_projectiles_forget_zombie(NULL, 0);
}

/* 射程（原作 FireComponent.fireLength -> checkDistance）：
 * 飞满射程就销毁；这条判据对「有目标的追踪弹」同样生效
 * （BulletField.ProcessTrackData:3053 位于 if/else 之外）。 */
static void shot_range_cases(void) {
    /* 直线弹：累计位移超过 travel_limit 才销毁，之前必须存活。 */
    reset();Bullet *b=bullet(0,0,100);b->speed=400;b->travel_limit=50;b->ox=b->x;b->oy=b->y;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(b->used && fabsf(b->x-140)<0.01f);
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(!b->used && count==0); /* 80 > 50：静默销毁，不伪造命中 */
    /* travel_limit = 0 表示不限（绝大多数植物）。 */
    reset();b=bullet(0,0,100);b->speed=400;
    for(int i=0;i<20;i++)
        battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(b->used && count==0);
    /* 有目标且已在边界外：不按边界销毁，但射程到点必须销毁。 */
    reset();
    BattleProjectileBounds bounds=battle_projectile_map_bounds(WORLD_W,WORLD_H);
    Zombie *z=zombie(0,0,bounds.right+500);
    b=bullet(0,0,bounds.right+100);b->track=1;b->speed=400;
    b->has_target=1;b->target_id=battle_zombie_handle(g.zombies,0);
    b->travel_limit=100;b->ox=b->x;b->oy=b->y;
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(b->used && count==0); /* 出界但有目标 -> 存活（对齐原作） */
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(b->used);             /* 累计 80 < 100 */
    battle_projectiles_update(battle_projectile_world(g.bullets,g.zombies),0.1f,&effects);
    assert(!b->used && count==0);/* 累计 120 > 100 -> 射程销毁 */
    assert(z->hp==100);
    /* 判据本身：0/负值一律视为不限，且 NULL 安全、严格大于。 */
    Bullet probe={0};
    assert(!battle_projectile_travel_exceeded(&probe));
    probe.travel_limit=-5;probe.x=1e6f;
    assert(!battle_projectile_travel_exceeded(&probe));
    probe.travel_limit=10;probe.ox=0;probe.oy=0;probe.x=11;probe.y=0;
    assert(battle_projectile_travel_exceeded(&probe));
    probe.x=10;probe.y=0;
    assert(!battle_projectile_travel_exceeded(&probe)); /* 严格大于 */
    assert(!battle_projectile_travel_exceeded(NULL));
}

int main(void) {
    collision_cases();
    direct_cases();
    melon_cases();
    catapult_cases();
    gloom_timer_cases();
    rotation_cases();
    policy_cases();
    tracking_identity_cases();
    hitmask_slot_reuse_cases();
    shot_range_cases();
    const float steps[]={0,1.0f/60,0.01f};
    for(unsigned test=0;test<3000;test++) {
        random_scene(test);
        for(size_t step=0;step<sizeof(steps)/sizeof(steps[0]);step++) {
            count=0;memset(events,0,sizeof(events));active=&g;
            legacy_projectiles_update(steps[step]);size_t n=count;
            memcpy(expected,events,n*sizeof(Effect));
            count=0;memset(events,0,sizeof(events));active=&actual;
            battle_projectiles_update(battle_projectile_world(actual.bullets,actual.zombies),steps[step],&effects);
            Game old_snapshot=g,new_snapshot=actual;
            for(int i=0;i<BULLET_COUNT;i++) {
                old_snapshot.bullets[i].life=new_snapshot.bullets[i].life=0;
                old_snapshot.bullets[i].visual_rotation=new_snapshot.bullets[i].visual_rotation=0;
            }
            if(count!=n || memcmp(expected,events,n*sizeof(Effect)) || memcmp(&old_snapshot,&new_snapshot,sizeof(Game))) {
                fprintf(stderr,"Difference case=%u step=%zu effects=%zu/%zu\n",test,step,count,n);return 1;
            }
        }
    }
    puts("PASS lifecycle/bounds/filter/identity/shot-range cases; 9000 compatible-subset differential steps (TTL bookkeeping excluded)");
    return 0;
}
