#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "render.h"
#include "battle_render.h"
#include "battle_geometry.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"
void legacy_battle_render_draw(const Game*,const TowerDefenseLevelConfig*);
static Sprite sprites[S_COUNT];static vita2d_texture textures[S_COUNT];
static int scenario;
typedef struct {int kind,n;double values[12];uint64_t text;} Command;
static Command commands[32768],expected[32768];static int count;
static void record(int kind,const double *values,int n,const char *text) {
    assert(count<32768);Command *c=&commands[count++];memset(c,0,sizeof *c);c->kind=kind;c->n=n;
    memcpy(c->values,values,(size_t)n*sizeof(double));c->text=1469598103934665603ULL;
    if(text)for(const unsigned char *p=(const unsigned char*)text;*p;p++)c->text=(c->text^*p)*1099511628211ULL;
}
static int sprite_id(const Sprite *s) {return s?(int)(s-sprites):-1;}
static int texture_id(const vita2d_texture *t) {return t?t->id:-1;}
Sprite* spr(int id) {record(1,(double[]){id},1,0);return &sprites[id];}
void draw_sprite(Sprite *s,float x,float y,float h,int frame) {record(2,(double[]){sprite_id(s),x,y,h,frame},5,0);}
void draw_sprite_center(Sprite *s,float x,float y,float h,int frame) {record(3,(double[]){sprite_id(s),x,y,h,frame},5,0);}
void draw_sprite_tint(Sprite *s,float x,float y,float h,int frame,unsigned int color) {record(4,(double[]){sprite_id(s),x,y,h,frame,color},6,0);}
void draw_plant_at(int ax,int ay,int aw,int ah,float x,float y,float h) {record(5,(double[]){ax,ay,aw,ah,x,y,h},7,0);}
void draw_proj_at(int ax,int ay,int aw,int ah,float x,float y,float h) {record(6,(double[]){ax,ay,aw,ah,x,y,h},7,0);}
void draw_text(float x,float y,float px,unsigned int color,const char *text) {record(7,(double[]){x,y,px,color},4,text);}
void draw_text_right(float x,float y,float px,unsigned int color,const char *text) {record(8,(double[]){x,y,px,color},4,text);}
void draw_text_center(float x,float y,float px,unsigned int color,const char *text) {record(9,(double[]){x,y,px,color},4,text);}
float text_width(const char *text,float px) {record(10,(double[]){px},1,text);return (float)strlen(text)*px*4;}
void vita2d_draw_rectangle(float x,float y,float w,float h,unsigned int color) {record(11,(double[]){x,y,w,h,color},5,0);}
void vita2d_draw_fill_circle(float x,float y,float radius,unsigned int color) {record(12,(double[]){x,y,radius,color},4,0);}
void vita2d_draw_texture_scale(const vita2d_texture *t,float x,float y,float sx,float sy) {record(13,(double[]){texture_id(t),x,y,sx,sy},5,0);}
void vita2d_draw_texture_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy) {record(14,(double[]){texture_id(t),x,y,tx,ty,tw,th,sx,sy},9,0);}
int cheat_show_zombie_name(void) {record(15,(double[]){0},0,0);return scenario%2;}
float zombie_sprite_world_h(int type) {record(16,(double[]){type},1,0);return type%3?166.0f:0;}
int draw_zombie_sprite(int type,float x,float y,float h,int state,int variant,float time,int armor) {record(17,(double[]){type,x,y,h,state,variant,time,armor},8,0);return scenario%3 && type%4;}
int draw_zombie_part(int type,int which,float x,float y,float scale,float rad,int alpha) {record(18,(double[]){type,which,x,y,scale,rad,alpha},7,0);return 1;}
static Game world,snapshot;
int main(void) {
    const char *maps[]={"Frontlawn","FrontlawnEmpty","FrontlawnNight","FrontlawnNightEmpty",0};
    int calls=0;
    for(scenario=0;scenario<240;scenario++) {
        memset(&world,0,sizeof world);world.cursor_row=scenario%ROWS;world.cursor_col=scenario%COLS;
        world.shovel=scenario%2;world.state=scenario%3;world.seed_count=3;world.selected=scenario%3;
        world.sun=50;world.wave_idx=2;world.zombie_alive_count=20;
        for(int id=0;id<S_COUNT;id++) {textures[id].id=id;sprites[id]=(Sprite){scenario%4==0?0:&textures[id],96,64,32};}
        TowerDefenseLevelConfig level={0};level.map=maps[scenario%5];level.lineMask=scenario%3==0?4:scenario%3==1?14:31;level.waveManager.waveCount=5;
        for(int r=0;r<ROWS;r++) {
            world.mower_alive[r]=r%2;world.mower_running[r]=r%3==0;world.mower_x[r]=cell_cx(r);
            for(int c=0;c<3;c++)for(int slot=0;slot<2;slot++) {
                Plant *p=&world.plants[r][c][slot];p->used=1;p->type=(scenario+r+c+slot)%TD_PLANT_COUNT+1;
                p->hp=20;p->max_hp=300;p->shield=scenario%2?p->type:0;p->armed=scenario%2;
            }
        }
        for(int i=0;i<32;i++) {
            Zombie *z=&world.zombies[i];z->used=1;z->type=(scenario+i)%TD_ZOMBIE_DEF_COUNT;z->row=i%ROWS;
            z->x=cell_cx(i%COLS);z->hp=50;z->max_hp=100;z->anim=.35f;z->armor_hp=i%2?50:0;z->air=i%2;
            z->dying=i%9==0;z->arm_off=i%3==0;z->gasp_play=i%8==0;z->attacking=i%7==0;
            z->eating=i%4==0;z->paper_angry=i%5==0;z->zbh=i%6==0?TD_ZBF_POLE:0;z->pole_state=i%3;
            z->launch_t=i%3==0?.5f:0;z->butter_time=i%4==0?2:0;z->slow=i%6==0?1:0;
            z->atk_t=.75f;z->die_t=.2f;z->die_scale=2;z->gasp_t=.4f;
            z->prt_live[0]=i%3;z->prt_t[0]=i%4*.5f;z->prt_scl[0]=1;z->prt_x[0]=z->x;z->prt_y[0]=100;
            Sun *sun=&world.suns[i];sun->used=i%2;sun->x=cell_cx(i%COLS);sun->y=100;sun->life=.1f+(float)(i%3);
        }
        for(int i=0;i<8;i++) {
            Bullet *b=&world.bullets[i];b->used=1;b->ptype=i%TD_PROJECTILE_COUNT;b->lob=i%2;b->x=cell_cx(i);b->target_y=300;b->y=100;
            Packet *pk=&world.packets[i];pk->used=1;pk->plant_type=i+1;pk->x=cell_cx(i);pk->y=200;pk->life=i*.5f;
        }
        for(int i=1;i<=3;i++) {world.seeds[i].plant_type=i;world.seeds[i].cost=i*25;world.seeds[i].cd=i%2;world.seeds[i].cd_max=10;}
        snapshot=world;count=0;legacy_battle_render_draw(&world,&level);int n=count;
        memcpy(expected,commands,(size_t)n*sizeof(Command));assert(!memcmp(&snapshot,&world,sizeof world));
        count=0;battle_render_draw(&world,&level);
        if(n!=count || memcmp(expected,commands,(size_t)n*sizeof(Command))) {
            fprintf(stderr,"render mismatch scenario=%d commands=%d/%d\n",scenario,n,count);return 1;
        }
        assert(!memcmp(&snapshot,&world,sizeof world));calls+=count;
    }
    printf("PASS 240 render scenarios, %d exact ordered command/metadata calls; battle state read-only (host adapters)\n",calls);
    return 0;
}
