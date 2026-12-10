#include "asset_path.h"
#include <stdio.h>
#include <string.h>
#include <vita2d.h>
#include "render.h"
#include "ui.h"
#include "mode_ui.h"
#include "app.h"
#include "battle_map.h"
#include "orig/td_challenge_thumbs.h"
#include "orig/td_izm_art.h"   /* v195：解谜页「我是僵尸」40 关原作插图图集 */
static vita2d_texture *bg[5], *frame, *mini[22], *surv[23], *badge, *trophy, *back, *adventure_atlas;
/* 挑战页每关一张插图，图集由 tools/extract_challenge_thumbs.py 从 pck 烘出来 */
static vita2d_texture *chal_atlas;
/* v195 解谜页「我是僵尸」每关一张原作插图，tools/export_izm_art.py 从 pck 烘出来 */
static vita2d_texture *izm_atlas;
static int loaded,active_tab=-1;
static unsigned char bg_tried[5],mini_tried[22],surv_tried[23],dave_tried[3],atlas_tried[3];
static vita2d_texture *dave_thumbs[3];
/* Resource tiers: shared card shell stays until exit; a single active tab
 * owns its background/large atlas and only the thumbnails requested by the
 * visible page. Loading is driven from update, never draw callbacks. */
void mode_ui_load(void) {
 if(loaded)return;
 loaded=1;
 frame=asset_load_png("app0:assets/game/mode_ui/frame.png");
 badge=asset_load_png("app0:assets/game/mode_ui/badge.png");
 trophy=asset_load_png("app0:assets/game/mode_ui/trophy.png");
 back=asset_load_png("app0:assets/game/mode_ui/back.png");
}
static void mode_ui_free_texture(vita2d_texture **slot) {
 if(*slot){vita2d_free_texture(*slot);*slot=NULL;}
}
void mode_ui_prepare_tab(int tab) {
 if(tab<0||tab>4)return;
 if(!loaded)mode_ui_load();
 if(active_tab!=tab) {
  /* The previous tab's thumbnails may still be in the last GPU command
   * buffer. Wait once on actual tab change, never once per icon. */
  vita2d_wait_rendering_done();
  for(int i=0;i<5;i++)mode_ui_free_texture(&bg[i]);
  for(int i=0;i<22;i++)mode_ui_free_texture(&mini[i]);
  for(int i=0;i<23;i++)mode_ui_free_texture(&surv[i]);
  for(int i=0;i<3;i++)mode_ui_free_texture(&dave_thumbs[i]);
  mode_ui_free_texture(&adventure_atlas);
  mode_ui_free_texture(&chal_atlas);
  mode_ui_free_texture(&izm_atlas);
  memset(bg_tried,0,sizeof(bg_tried));
  memset(mini_tried,0,sizeof(mini_tried));
  memset(surv_tried,0,sizeof(surv_tried));
  memset(dave_tried,0,sizeof(dave_tried));
  memset(atlas_tried,0,sizeof(atlas_tried));
  active_tab=tab;
 }
 if(!bg_tried[tab]) {
  bg_tried[tab]=1;
  char path[128];snprintf(path,sizeof(path),"app0:assets/game/mode_ui/bg%d.png",tab);
  bg[tab]=asset_load_png(path);
 }
 if(tab==4&&!atlas_tried[0]) {
  atlas_tried[0]=1;
  adventure_atlas=asset_load_png("app0:assets/game/mode_ui/adventure_atlas.png");
 }
 if(tab==3&&!atlas_tried[1]) {
  atlas_tried[1]=1;
  chal_atlas=asset_load_png("app0:assets/game/mode_ui/chal_atlas.png");
 }
 if(tab==1&&!atlas_tried[2]) {
  atlas_tried[2]=1;
  izm_atlas=asset_load_png(IZM_ART_ATLAS_PATH);
 }
}
void mode_ui_prepare_thumb(int index,int survival) {
 char path[128];
 if(survival) {
  if(index<0||index>=23||surv_tried[index])return;
  surv_tried[index]=1;
  snprintf(path,sizeof(path),"app0:assets/game/mode_ui/surv%02d.png",index);
  surv[index]=asset_load_png(path);
 }else{
  if(index<0||index>=22||mini_tried[index])return;
  mini_tried[index]=1;
  snprintf(path,sizeof(path),"app0:assets/game/mode_ui/mini%02d.png",index);
  mini[index]=asset_load_png(path);
 }
}
void mode_ui_background(int kind){if(kind>=0 && kind<5 && bg[kind]) vita2d_draw_texture(bg[kind],0,0);}
/* 卡框 / 遮罩 / 完成徽章 / 焦点框 —— 所有卡片共用的外壳。
 * 缩略图与文字由各入口自己先画/后画，保证叠放顺序不变。 */
static void card_shell(float x,float y,int focused,int completed,int locked){
 if(frame)vita2d_draw_texture(frame,x,y);
 if(locked)vita2d_draw_rectangle(x+19,y+5,80,65,RGBA8(0,0,0,130));
 if(completed && badge)vita2d_draw_texture(badge,x,y);
 if(focused){vita2d_draw_rectangle(x-2,y-2,122,2,RGBA8(255,225,80,255));vita2d_draw_rectangle(x-2,y+120,122,2,RGBA8(255,225,80,255));vita2d_draw_rectangle(x-2,y,2,120,RGBA8(255,225,80,255));vita2d_draw_rectangle(x+118,y,2,120,RGBA8(255,225,80,255));}
}
/* 卡片底部的名字：超出 110px 就逐档缩字号 */
static void card_name(float x,float y,const char *name){
 float px=1.85f;
 while(px>1.0f && text_width(name,px)>110)px-=0.05f;
 draw_text_center(x+59,y+84,px,RGBA8(30,35,67,255),name);
}
void mode_ui_card(int slot,const char *name,int thumb,int survival,int focused,int completed,int locked){
 float x=72+(slot%6)*144, y=103+(slot/6)*132;
 vita2d_texture *t=0;
 if(survival && thumb>=0 && thumb<23)t=surv[thumb];
 if(!survival && thumb>=0 && thumb<22)t=mini[thumb];
 if(t)vita2d_draw_texture(t,x+19,y+5);
 card_shell(x,y,focused,completed,locked);
 card_name(x,y,name);
}
/* 挑战页：每关一张插图，格子序号来自 CHALLENGE_LEVEL_THUMB[level_index]（-1 = 该关无图） */
void mode_ui_challenge_card(int slot,const char *name,int level_index,int focused,int completed,int locked){
 float x=72+(slot%6)*144, y=103+(slot/6)*132;
 int cell=(level_index>=0 && level_index<CHALLENGE_LEVEL_COUNT)?CHALLENGE_LEVEL_THUMB[level_index]:-1;
 if(chal_atlas && cell>=0)
  vita2d_draw_texture_part(chal_atlas,x+19,y+5,
   (float)(cell%CHALLENGE_THUMB_COLS)*CHALLENGE_THUMB_W,
   (float)(cell/CHALLENGE_THUMB_COLS)*CHALLENGE_THUMB_H,
   CHALLENGE_THUMB_W,CHALLENGE_THUMB_H);
 card_shell(x,y,focused,completed,locked);
 card_name(x,y,name);
}
/* v195 解谜页「我是僵尸」：40 关各有原作专属插图
 * （Asset/Texture/GUI/TowerDefense/Level/IZM/YiZhiGame_LEVEL_izNNN.png）。
 * cell 就是 IZM 关序号（0 起），与 IZM_LEVELS[] / IZM_LEVEL_CONFIGS[] 同序，
 * 不再借用通用小游戏图标。缺图时退回 mode_ui_card 的空缩略图。 */
void mode_ui_izm_card(int slot,const char *name,int level_index,int focused,int completed,int locked){
 float x=72+(slot%6)*144, y=103+(slot/6)*132;
 int cell=(level_index>=0 && level_index<IZM_ART_LEVELS)?level_index:-1;
 if(izm_atlas && cell>=0)
  vita2d_draw_texture_part(izm_atlas,x+19,y+5,
   (float)(cell%IZM_ART_ATLAS_COLS)*IZM_ART_CELL_W,
   (float)(cell/IZM_ART_ATLAS_COLS)*IZM_ART_CELL_H,
   IZM_ART_CELL_W,IZM_ART_CELL_H);
 card_shell(x,y,focused,completed,locked);
 card_name(x,y,name);
}
void mode_ui_prepare_adventure_page(int first,int count) {
 mode_ui_prepare_tab(4);
 static const char *const paths[]={
  "app0:assets/game/mode_ui/dave_day.png",
  "app0:assets/game/mode_ui/dave_night.png",
  "app0:assets/game/mode_ui/dave_snow.png"
 };
 if(first<0||count<=0)return;
 for(int i=0;i<count;i++) {
  int index=first+i;
  if(index>=app_level_count())break;
  int highland=battle_map_dave_highland(app_level_at(index));
  if(highland>=1&&highland<=3&&!dave_tried[highland-1]) {
   dave_tried[highland-1]=1;
   dave_thumbs[highland-1]=asset_load_png(paths[highland-1]);
  }
 }
}
void mode_ui_adventure_card(int slot,const char *name,const char *subtitle,int level_index,int focused,int completed,int unavailable){
 float x=72+(slot%6)*144,y=103+(slot/6)*132,px=1.6f;
 int highland=level_index>=0 && level_index<app_level_count()?battle_map_dave_highland(app_level_at(level_index)):0;
 int atlas_index=app_level_thumbnail_index(level_index);
 if(highland>=1 && highland<=3){
  /* Loaded during update; renderer only consumes an existing texture. */
  if(dave_thumbs[highland-1])vita2d_draw_texture(dave_thumbs[highland-1],x+19,y+5);
 }
 else if(adventure_atlas && atlas_index>=0 && atlas_index<170)
  vita2d_draw_texture_part_scale(adventure_atlas,x+19,y+5,(atlas_index%10)*80+13.3333f,(atlas_index/10)*65+10.8333f,53.3333f,43.3333f,1.5f,1.5f);
 card_shell(x,y,focused,completed,unavailable);
 draw_text_center(x+59,y+76,1.7f,RGBA8(30,35,67,255),name);
 while(px>1.0f && text_width(subtitle,px)>110)px-=0.05f;
 draw_text_center(x+59,y+92,px,RGBA8(30,35,67,255),subtitle);
}
void mode_ui_trophy(int done,int remaining){
 char b[32]; if(trophy)vita2d_draw_texture(trophy,779,22);
 if(done<0)snprintf(b,sizeof(b),"--/--");else snprintf(b,sizeof(b),"%d/%d",done,done+remaining);
 draw_impact_number(848,33,22,RGBA8(111,61,4,180),b,0);
 draw_impact_number(847,32,22,RGBA8(255,214,30,255),b,0);
}
void mode_ui_footer(int page,int pages){
 char b[32]; int h=back?(int)vita2d_texture_get_height(back):22; float y=544-13-h;
 vita2d_draw_rectangle(25,y+h,100,3,RGBA8(45,28,10,50));
 if(back)vita2d_draw_texture(back,23,y);
 /* v269：页码整串一次居中，尖括号贴着数字画，写成 "<1/3>"。
  * 原来数字串是 "1 / 3"（斜杠两边各带一个空格），而 < 和 > 各自钉死在
  * 452 / 508 上 —— 数字短的时候（1/1）两边就空出一截，看着像 "<1/1 >"，
  * 右边那个空档尤其明显。现在按实际字宽把尖括号排到数字两侧，间距固定
  * 4px，左右对称，数字再长也不会顶到括号上。 */
 snprintf(b,sizeof(b),"%d/%d",page+1,pages);
 {
  float w=text_width(b,1.85f);
  draw_text_center(480,510,1.85f,RGBA8(75,48,28,255),b);
  draw_text_right(480-w*0.5f-4.0f,510,1.85f,RGBA8(75,48,28,255),"<");
  draw_text(480+w*0.5f+4.0f,510,1.85f,RGBA8(75,48,28,255),">");
 }
}
int mode_ui_back_hit(int x,int y){int h=back?(int)vita2d_texture_get_height(back):22;return ui_hit_rect(x,y,23,544-13-h,104,h);}
int mode_ui_page_hit(int x,int y){if(ui_hit_rect(x,y,430,499,40,40))return -1;if(ui_hit_rect(x,y,490,499,40,40))return 1;return 0;}

void mode_ui_texture_stats(AssetMenuTextureStats *out){
 if(!out)return;
 memset(out,0,sizeof(*out));
 for(int i=0;i<5;i++)asset_texture_stats_add(out,bg[i]);
 for(int i=0;i<22;i++)asset_texture_stats_add(out,mini[i]);
 for(int i=0;i<23;i++)asset_texture_stats_add(out,surv[i]);
 for(int i=0;i<3;i++)asset_texture_stats_add(out,dave_thumbs[i]);
 const vita2d_texture *owned[]={
  frame,badge,trophy,back,adventure_atlas,chal_atlas,izm_atlas
 };
 for(unsigned i=0;i<sizeof(owned)/sizeof(owned[0]);i++)
  asset_texture_stats_add(out,owned[i]);
}
void mode_ui_unload(void){
 if(!loaded)return;
 vita2d_wait_rendering_done();
 for(int i=0;i<5;i++)if(bg[i]){vita2d_free_texture(bg[i]);bg[i]=NULL;}
 for(int i=0;i<22;i++)if(mini[i]){vita2d_free_texture(mini[i]);mini[i]=NULL;}
 for(int i=0;i<23;i++)if(surv[i]){vita2d_free_texture(surv[i]);surv[i]=NULL;}
 for(int i=0;i<3;i++)if(dave_thumbs[i]){vita2d_free_texture(dave_thumbs[i]);dave_thumbs[i]=NULL;}
 vita2d_texture **all[]={&frame,&badge,&trophy,&back,&adventure_atlas,&chal_atlas,&izm_atlas};
 for(unsigned i=0;i<sizeof(all)/sizeof(all[0]);i++)if(*all[i]){vita2d_free_texture(*all[i]);*all[i]=NULL;}
 loaded=0;
 active_tab=-1;
 memset(bg_tried,0,sizeof(bg_tried));
 memset(mini_tried,0,sizeof(mini_tried));
 memset(surv_tried,0,sizeof(surv_tried));
 memset(dave_tried,0,sizeof(dave_tried));
 memset(atlas_tried,0,sizeof(atlas_tried));
}
