#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "animation_clip.h"
#include "zombie_clip_catalog.h"

static const AnimEvent events[]={{0,"entry","a"},{2,"smash","b"},{2,"sound","c"},{9,"smash","d"}};
static const AnimClip loop={"test",10,1,10.0,events,4};
static int calls;
static int ordered(const AnimEvent *e,uint64_t cycle,void *user){
    (void)user;
    static double previous=-1;
    double at=cycle+e->frame/10.0;
    assert(at>=previous);previous=at;++calls;return 1;
}
static int stop(const AnimEvent *e,uint64_t c,void *u){(void)e;(void)c;(void)u;return 0;}
int main(void){
    int relative=-1;
    assert(anim_event_clip_relative_frame(10,10,13,0,&relative) && relative==0);
    assert(anim_event_clip_relative_frame(12,10,13,0,&relative) && relative==2);
    assert(!anim_event_clip_relative_frame(13,10,13,0,&relative));
    assert(anim_event_clip_relative_frame(13,10,13,1,&relative) && relative==3);
    assert(!anim_event_clip_relative_frame(9,10,13,1,&relative));
    AnimPlayer p={0};anim_player_play(&p,&loop,1);
    AnimStep s=anim_player_advance(&p,0);
    assert(anim_step_events(&s,NULL,NULL,NULL)==1);
    s=anim_player_advance(&p,0);assert(anim_step_events(&s,NULL,NULL,NULL)==0);
    s=anim_player_advance(&p,0.2);assert(anim_step_events(&s,"smash",NULL,NULL)==1);
    s=anim_player_advance(&p,0);assert(anim_step_events(&s,"smash",NULL,NULL)==0);
    s=anim_player_advance(&p,2.8); /* crosses three loop boundaries */
    assert(anim_step_events(&s,"smash",NULL,NULL)==5);
    assert(anim_step_events(&s,"entry",NULL,NULL)==3);
    assert(anim_clip_frame(&loop,3.0)==0);
    assert(anim_clip_frame(&loop,-1)==0);
    assert(anim_clip_frame(&loop,INFINITY)==0);
    anim_player_play(&p,&loop,0);assert(p.time==3.0);
    AnimClip once=loop;once.loop=0;
    anim_player_play(&p,&once,0);assert(p.time==0);
    s=anim_player_advance(&p,10);assert(s.completed&&p.time==1);
    assert(anim_clip_frame(&once,p.time)==9);
    assert(anim_step_events(&s,"smash",NULL,NULL)==2);
    s=anim_player_advance(&p,10);assert(anim_step_events(&s,NULL,NULL,NULL)==0);
    double before=p.time;s=anim_player_advance(&p,-1);assert(!s.clip&&p.time==before);
    s=anim_player_advance(&p,NAN);assert(!s.clip&&p.time==before);
    anim_player_play(&p,&loop,1);s=anim_player_advance(&p,2.1);
    anim_step_events(&s,NULL,ordered,NULL);assert(calls==9);
    assert(anim_step_events(&s,NULL,stop,NULL)==1);
    /* Snapshot remains tied to the old action after a transition. */
    anim_player_play(&p,&once,1);assert(s.clip==&loop);
    assert(anim_step_events(&s,"smash",NULL,NULL)==4);
    /* Whole-step and partitioned stepping produce identical event totals. */
    AnimStep whole={&loop,0,100,1,0};uint64_t expected=anim_step_events(&whole,NULL,NULL,NULL),actual=0;
    for(int i=0;i<10000;i++){
        AnimStep part={&loop,i/100.0,(i+1)/100.0,i==0,0};
        actual+=anim_step_events(&part,NULL,NULL,NULL);
    }
    assert(actual==expected);
    /* Validate every generated event list, including stable ordering. */
    unsigned total=0;
    for(size_t i=0;i<ZOMBIE_CLIP_COUNT;i++){
        const AnimClip *c=&ZOMBIE_CLIPS[i];assert(c->frames>0&&c->fps>0);
        for(size_t j=0;j<c->event_count;j++){
            assert(c->events[j].frame>=0&&c->events[j].frame<c->frames);
            if(j)assert(c->events[j].frame>=c->events[j-1].frame);
        }
        AnimStep first={c,0,anim_clip_duration(c),1,0};
        uint64_t n=anim_step_events(&first,NULL,NULL,NULL);
        unsigned boundary=0;
        if(c->loop)for(size_t j=0;j<c->event_count;j++)boundary+=c->events[j].frame==0;
        assert(n==c->event_count+boundary);total+=c->event_count;
    }
    printf("PASS animation timing, transitions, partition invariance; %d clips, %u events\n",ZOMBIE_CLIP_COUNT,total);
    return 0;
}
