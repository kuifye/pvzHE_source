#include "asset_path.h"
/* Original GOTY underground gallery, adapted to a 960x544 viewport. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <vita2d.h>
#include "achievements.h"
#include "app.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "audio_sfx.h"
#define AS 1.2f
#define DEPTH 16225.0f
/* 成就条目（图标 + 名称 + 描述 + 焦点线）整体右移的屏幕像素数。
 * 下面成就的 x/y 已经是屏幕像素（已乘过 AS），这里不要再乘 AS。 */
#define ACH_SHIFT_X 36.0f
static const char *const files[]={"selectorscreen_achievements_bg","acheesements_hole_tile",
 "acheesements_icons","acheesements_more_rock","acheesements_more_button",
 "acheesements_more_button_highlight","acheesements_top_button","acheesements_top_button_highlight",
 "acheesements_back_highlight","acheesements_bookworm","acheesements_bejeweled",
 "acheesements_chuzzle","acheesements_peggle","acheesements_pipe","acheesements_zuma","acheesements_china"};
static vita2d_texture *art[16];
static vita2d_font *font;
static float scroll,target;
static int focus,drag,last_y,press_y,tracking;
static void text(float x,float y,float size,unsigned color,const char *s){
 if(font)vita2d_font_draw_text(font,(int)x,(int)(y+size),color,size,s);
 else draw_text(x,y,size/7,color,s);
}
static void picture(int i,float x,float y){
 if(art[i])vita2d_draw_texture_scale(art[i],x*AS,(y-scroll)*AS,AS,AS);
}
static void clamp(void){float max=DEPTH-544/AS;if(target<0)target=0;if(target>max)target=max;}
static void back(void){audio_sfx_play_carry("ButtonPress");app_goto(SCENE_MENU);}
void achievements_enter(void){
 scroll=target=0;focus=0;drag=0;tracking=0;achievements_sync();
 for(int i=0;i<16;i++)if(!art[i]){char path[192];snprintf(path,sizeof(path),
  "app0:assets/game/achievements/%s.png",files[i]);art[i]=asset_load_png(path);}
 if(!font)font=asset_load_font("app0:assets/pvz_fzjz.ttf");
}
void achievements_texture_stats(AssetMenuTextureStats *out){
 if(!out)return;
 memset(out,0,sizeof(*out));
 for(int i=0;i<16;i++)asset_texture_stats_add(out,art[i]);
}
void achievements_leave(void){
 vita2d_wait_rendering_done();
 for(int i=0;i<16;i++)if(art[i]){vita2d_free_texture(art[i]);art[i]=NULL;}
 /* Font is also used by notifications on other scenes. */
}
static void reveal(void){
 float y=178+(focus/2)*80;
 if(y<target+30)target=y-30;
 if(y+78>target+544/AS)target=y+78-544/AS;
 clamp();
}
void achievements_update_scene(float dt){
 if(inp.pressed&(SCE_CTRL_CIRCLE|SCE_CTRL_START)){back();return;}
 int old=focus;
 if(input_repeat(SCE_CTRL_UP)){if(focus>=2)focus-=2;else target-=180;}
 if(input_repeat(SCE_CTRL_DOWN)){if(scroll<1000&&focus<18)focus+=2;else target+=180;}
 if(input_repeat(SCE_CTRL_LEFT)&&focus%2)focus--;
 if(input_repeat(SCE_CTRL_RIGHT)&&!(focus%2))focus++;
 if(focus!=old)reveal();
 if(inp.pressed&SCE_CTRL_LTRIGGER)target-=400;
 if(inp.pressed&SCE_CTRL_RTRIGGER)target+=400;
 float ay=input_axis_y();if(ay)target+=ay*800*dt;
 if(inp.pressed&SCE_CTRL_SQUARE){achievements_toggle_mustache();audio_sfx_play("ButtonPress");}
 if(inp.pressed&SCE_CTRL_CROSS){
  if(focus==ACH_MUSTACHE)achievements_toggle_mustache();else target=scroll>1000?0:DEPTH;
  audio_sfx_play("ButtonPress");
 }
 if(inp.tap){press_y=last_y=inp.tap_y;drag=0;tracking=1;}
 if(inp.touch_down&&tracking){
  if(abs(inp.touch_y-press_y)>8)drag=1;
  if(drag){target+=(last_y-inp.touch_y)/AS;scroll=target;}
  last_y=inp.touch_y;
 }
 if(inp.tap_released&&tracking&&!drag){
  int x=inp.rel_x,y=inp.rel_y;
  if(x>=585&&x<925&&y>=510&&y<544){achievements_toggle_mustache();audio_sfx_play("ButtonPress");tracking=0;return;}
  int back_hit=scroll>150 ? (x<150&&y<85) :
      (x>=144&&x<=300&&y>=42-scroll*AS&&y<=138-scroll*AS);
  if(back_hit){back();return;}
  if(x>830&&y>390){target=scroll>1000?0:DEPTH;audio_sfx_play("ButtonPress");}
  else {float wy=y/AS+scroll;int row=(int)((wy-178)/80);
   if(wy>=178&&row<10){int col=x>=480+(int)ACH_SHIFT_X;focus=row*2+col;
    if(focus==ACH_MUSTACHE){achievements_toggle_mustache();audio_sfx_play("ButtonPress");}}}
 }
 if(inp.tap_released)tracking=0;
 clamp();float max=DEPTH-544/AS;if(scroll<0)scroll=0;if(scroll>max)scroll=max;
 float d=target-scroll,speed=fabsf(d)*8+400,step=speed*dt;
 scroll+=fabsf(d)<=step?d:(d>0?step:-step);
}
static void wrapped(const char *s,float x,float y,float width){
 char line[256];int n=0,rows=0;
 while(*s&&rows<3){int len=((unsigned char)*s<128)?1:((unsigned char)*s<224?2:3);
  if(*s=='\n'){line[n]=0;text(x,y+rows*14*AS,11*AS,RGBA8(238,226,204,255),line);n=0;s++;rows++;continue;}
  if(n+len>250)break;
  memcpy(line+n,s,len);line[n+len]=0;
  if(n&&font&&vita2d_font_text_width(font,11*AS,line)>width){line[n]=0;
   text(x,y+rows*14*AS,11*AS,RGBA8(238,226,204,255),line);n=0;rows++;if(rows>=3)break;continue;}
  n+=len;s+=len;
 }
 if(n&&rows<3){line[n]=0;text(x,y+rows*14*AS,11*AS,RGBA8(238,226,204,255),line);}
}
void achievements_draw(void){
 vita2d_draw_rectangle(0,0,960,544,RGBA8(49,34,20,255));
 picture(0,0,0);
 int first=(int)(scroll/225);if(first<1)first=1;
 for(int i=first;i<first+4;i++)picture(1,0,i*225);
 const int depths[]={1125,2250,4500,6750,9000,11250};
 for(int i=0;i<6;i++)if(depths[i]+225>=scroll&&depths[i]<scroll+544/AS)picture(9+i,0,depths[i]);
 if(DEPTH-225<scroll+544/AS)picture(15,0,DEPTH-225);
 for(int i=0;i<20;i++){
  float x=(i%2?410:70)*AS+ACH_SHIFT_X,y=(178+(i/2)*80-scroll)*AS;
  if(y+80*AS<0||y>544)continue;
  int earned=achievements_earned(i);
  /* 就地补齐：vita2d（VitaSDK 与 PC shim）只有 _rotate 版本，签名多一个
   * rad 参数；原来写的 part_tint_scale 不存在，增量编译会报隐式声明。
   * 传 0.0f 弧度 = 不旋转，画面与意图完全一致。 */
  if(art[2])vita2d_draw_texture_part_tint_scale_rotate(art[2],x+28*AS,y+28*AS,(i%7)*70,(i/7)*70,70,70,
   0.8f*AS,0.8f*AS,0.0f,earned?0xffffffffu:RGBA8(100,100,100,160));
  text(x+64*AS,y,14*AS,earned?RGBA8(160,227,84,255):RGBA8(181,168,145,255),achievement_names[i]);
  if(i==focus)vita2d_draw_rectangle(x+64*AS,y+19*AS,210*AS,1,RGBA8(218,188,110,220));
  wrapped(achievement_descriptions[i],x+64*AS,y+22*AS,(i%2?220:250)*AS);
 }
 if(art[3])vita2d_draw_texture_scale(art[3],850,400,1,1);
 int hi=inp.pointer_valid&&inp.pointer_x>830&&inp.pointer_y>390;
 int button=scroll>1000?(hi?7:6):(hi?5:4);
 if(art[button])vita2d_draw_texture(art[button],850,400);
 if(art[8]) {
  if(scroll>150)vita2d_draw_texture(art[8],24,24);
  else if(inp.pointer_valid && inp.pointer_x>=144 && inp.pointer_x<=300 &&
          inp.pointer_y>=42-scroll*AS && inp.pointer_y<=138-scroll*AS)
   vita2d_draw_texture_scale(art[8],128*AS,(55-scroll)*AS,AS,AS);
 }
 vita2d_draw_rectangle(0,510,960,34,RGBA8(28,22,16,235));
 char progress[48];snprintf(progress,sizeof(progress),"成就 %d / 20",achievements_count());
 text(24,516,18,RGBA8(235,212,120,255),progress);
 char mode[96];snprintf(mode,sizeof(mode),"胡子装饰：%s  [□ 切换]",achievements_mustache()?"开":"关");
 text(585,516,17,RGBA8(235,212,120,255),mode);
 /* Keep the achievement count and an explicit reversible decoration switch. */
}
extern int achievements_toast(void);
void achievements_draw_toast(void){
 int id=achievements_toast();if(id<0)return;
 if(!font)font=asset_load_font("app0:assets/pvz_fzjz.ttf");
 vita2d_draw_rectangle(270,15,420,62,RGBA8(25,28,18,235));
 text(290,21,15,RGBA8(247,213,111,255),"成就解锁");
 text(290,42,20,RGBA8(240,241,220,255),achievement_names[id]);
}
