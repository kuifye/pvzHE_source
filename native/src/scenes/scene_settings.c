#include "asset_path.h"
#include <stdio.h>
#include <vita2d.h>
#include "app.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "audio_sfx.h"
#include "audio_settings.h"
#include "profile.h"
#include "pvz_nav_button.h"
static vita2d_texture *panel,*slot,*knob,*help;
enum { FOCUS_MUSIC, FOCUS_SFX, FOCUS_DIFFICULTY, FOCUS_SWAP, FOCUS_BACK, FOCUS_COUNT };
static const char *const difficulty_labels[] = {"0", "1", "2", "3"};
static const char *const difficulty_names[] = {"休闲难度", "简单难度", "普通难度", "困难难度"};
#define DIFFICULTY_X 400
#define DIFFICULTY_Y 252
#define DIFFICULTY_STEP 49
#define DIFFICULTY_WIDTH 44
#define DIFFICULTY_HEIGHT 34
static int focus,drag=-1;
static int unmuted[2]={255,180};
static float failed;
/* First-run modal; both front touch and controller use the same button geometry. */
static int setup_focus,setup_error;
/* v370：默认落在第 3 项「普通难度」（索引 2）。 */
void player_setup_reset(void){setup_focus=2;setup_error=0;}
enum { SETUP_DIFFICULTIES = sizeof(difficulty_names)/sizeof(difficulty_names[0]) };
static int setup_x(int n,int i){return (960-(n*120+(n-1)*12))/2+i*132;}
void player_setup_update(void){
 int n=SETUP_DIFFICULTIES,choice=-1;
 int dx=input_repeat(SCE_CTRL_RIGHT)-input_repeat(SCE_CTRL_LEFT);
 if(dx)setup_focus=(setup_focus+n+dx)%n;
 if(inp.pressed&SCE_CTRL_CROSS)choice=setup_focus;
 if(inp.tap)for(int i=0;i<n;i++)
  if(ui_hit_rect(inp.tap_x,inp.tap_y,setup_x(n,i),271,120,48)){choice=i;break;}
 if(choice<0)return;
 if(!profile_save_setup(choice)){setup_error=1;return;}
 audio_sfx_play("ButtonPress");
 if(app.scene==SCENE_PROFILES)app_goto(SCENE_MENU);
}
void player_setup_draw(void){
 int n=SETUP_DIFFICULTIES;
 vita2d_draw_rectangle(0,0,960,544,RGBA8(0,0,0,165));
 ui_panel(171,170,618,200,RGBA8(43,51,35,250),RGBA8(218,201,135,255));
 draw_text_center(480,205,3.4f,RGBA8(255,243,201,255),"请选择游戏难度");
 for(int i=0;i<n;i++)pvz_nav_button(setup_x(n,i),271,120,48,difficulty_names[i],i==setup_focus);
 if(setup_error)draw_text_center(480,333,2,RGBA8(255,200,155,255),"设置未保存，请重试");
}
/* v285：两条音量栏各自独立上移 —— 音乐 184->165(-19)、声效 264->204(-60)，
 * 两栏间距由 80 收到 39。绘制与触摸热区共用这张表，别再写 184+c*80 之类的算式，
 * 否则滑块看得见却点不中。热区上沿仍是 y-12（沿用旧值 172/252 与 184/264 的关系）。 */
static const float k_volume_y[2] = {165.0f, 204.0f};
static void text(float x,float y,float size,const char *s,unsigned color){
 vita2d_font *f=pvz_font_fzjz();
 if(f)vita2d_font_draw_text(f,(int)x,(int)(y+size),color,size,s);
 else draw_text(x,y,size/7,color,s);
}
static void back(void){
 if(app.scene==SCENE_OPTIONS&&!audio_settings_save()){failed=3;return;}
 audio_sfx_play_carry("ButtonPress");app_goto(SCENE_MENU);
}
void options_enter(void){
 focus=0;drag=-1;failed=0;
 for(int i=0;i<2;i++)if(audio_settings_volume(i)>0)unmuted[i]=audio_settings_volume(i);
 if(!panel)panel=asset_load_png("app0:assets/game/settings/options_panel.png");
 if(!slot)slot=asset_load_png("app0:assets/game/settings/options_sliderslot.png");
 if(!knob)knob=asset_load_png("app0:assets/game/settings/options_sliderknob2.png");
}
static void set(int c,int v){
 audio_settings_set(c,v);if(audio_settings_volume(c)>0)unmuted[c]=audio_settings_volume(c);
}
static void choose_difficulty(int tier){
 if(tier<0 || tier>3 || tier==audio_settings_difficulty())return;
 if(profile_setup_tier()>=0){
  if(!profile_save_setup(tier))failed=3;
  else audio_sfx_play("ButtonPress");
  return;
 }
 audio_settings_set_difficulty(tier);
 audio_sfx_play("ButtonPress");
 if(!audio_settings_save())failed=3;
}
static void touch_volume(int x){int v=(x-400)*255/180;set(drag,v);}
/* v376：交换 A、B 键。开关本身在输入层统一生效；立即落盘。 */
static void toggle_face_swap(void){
 audio_settings_set_face_swap(!audio_settings_face_swap());
 audio_sfx_play("ButtonPress");
 if(!audio_settings_save())failed=3;
}
void options_update(float dt){
 if(failed>0)failed-=dt;
 if(inp.pressed&(SCE_CTRL_CIRCLE|SCE_CTRL_START)){back();return;}
 if(input_repeat(SCE_CTRL_UP))focus=(focus+FOCUS_COUNT-1)%FOCUS_COUNT;
 if(input_repeat(SCE_CTRL_DOWN))focus=(focus+1)%FOCUS_COUNT;
 int dx=input_repeat(SCE_CTRL_RIGHT)-input_repeat(SCE_CTRL_LEFT);
 if(focus==FOCUS_DIFFICULTY && dx)choose_difficulty(audio_settings_difficulty()+dx);
 if(focus==FOCUS_SWAP && dx)toggle_face_swap();
 if(focus<FOCUS_DIFFICULTY){
  if(dx){set(focus,audio_settings_volume(focus)+dx*13);if(focus==1)audio_sfx_play("ButtonPress");}
 }
 if(inp.pressed&SCE_CTRL_CROSS){
  if(focus==FOCUS_BACK){back();return;}
  if(focus==FOCUS_SWAP)toggle_face_swap();
  else if(focus==FOCUS_DIFFICULTY)choose_difficulty((audio_settings_difficulty()+1)%4);
  else {
   int v=audio_settings_volume(focus);
   set(focus,v?0:unmuted[focus]);
   audio_sfx_play("ButtonPress");
  }
 }
 if(inp.tap){
  if(ui_hit_rect(inp.tap_x,inp.tap_y,380,416,200,52)){back();return;}
  if(ui_hit_rect(inp.tap_x,inp.tap_y,324,312,300,24)){focus=FOCUS_SWAP;toggle_face_swap();return;}
  for(int tier=0;tier<4;tier++){
   int x=DIFFICULTY_X+tier*DIFFICULTY_STEP;
   if(!ui_hit_rect(inp.tap_x,inp.tap_y,x,DIFFICULTY_Y,DIFFICULTY_WIDTH,DIFFICULTY_HEIGHT))continue;
   focus=FOCUS_DIFFICULTY;
   choose_difficulty(tier);
   break;
  }
  for(int c=0;c<2;c++)if(ui_hit_rect(inp.tap_x,inp.tap_y,390,k_volume_y[c]-12,205,42)){
   focus=drag=c;touch_volume(inp.tap_x);break;}
 }
 if(drag>=0&&inp.touch_down)touch_volume(inp.touch_x);
 if(inp.tap_released&&drag>=0){
  touch_volume(inp.rel_x);if(drag==1)audio_sfx_play("ButtonPress");drag=-1;
  if(!audio_settings_save())failed=3;
 }
 /* Persist controller adjustments once the key is released. */
 if(inp.released&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT|SCE_CTRL_CROSS))
  if(!audio_settings_save())failed=3;
}
void options_draw(void){
 menu_draw();vita2d_draw_rectangle(0,0,960,544,RGBA8(0,0,0,155));
 if(panel)vita2d_draw_texture(panel,268,12);
 for(int c=0;c<2;c++){
  float y=k_volume_y[c];unsigned color=focus==c?RGBA8(255,231,139,255):RGBA8(224,224,224,255);
  text(331,y-9,22,c?"声效":"音乐",color);
  if(slot)vita2d_draw_texture_scale(slot,400,y,180.0f/vita2d_texture_get_width(slot),1);
  int v=audio_settings_volume(c);float x=400+180*v/255.0f;
  if(knob)vita2d_draw_texture(knob,x-11,y-9);
  char b[20];snprintf(b,sizeof(b),"%d%%",(v*100+127)/255);text(600,y-6,16,b,color);
 }
 int tier=audio_settings_difficulty();
 unsigned difficulty_color=focus==FOCUS_DIFFICULTY?RGBA8(255,231,139,255):RGBA8(224,224,224,255);
 text(331,DIFFICULTY_Y+2,22,"难度",difficulty_color);
 for(int i=0;i<4;i++)
  pvz_nav_button(DIFFICULTY_X+i*DIFFICULTY_STEP,DIFFICULTY_Y,DIFFICULTY_WIDTH,
                 DIFFICULTY_HEIGHT,difficulty_labels[i],i==tier);
 text(430,294,17,difficulty_names[tier],difficulty_color);
 /* v376：难度描述占 294..311，交换行排 313..331，下方各行相应顺延。 */
 unsigned swap_color=focus==FOCUS_SWAP?RGBA8(255,231,139,255):RGBA8(224,224,224,255);
 text(331,313,18,"交换 A、B 键",swap_color);
 text(480,314,15,audio_settings_face_swap()?"○确认 ×取消":"×确认 ○取消",swap_color);
 text(385,340,15,audio_settings_face_swap()?"↑↓选择   ←→调节   ○切换":"↑↓选择   ←→调节   ×切换",RGBA8(220,220,220,255));
 text(434,364,15,"设置自动保存",RGBA8(190,190,195,255));
 if(failed>0)text(395,388,16,"保存失败，请重试",RGBA8(255,160,130,255));
 pvz_nav_button(380,416,200,52,"返回主菜单",focus==FOCUS_BACK);
}
void help_enter(void){if(!help)help=asset_load_png("app0:assets/game/settings/help.png");}
void help_update(float dt){
 (void)dt;if(inp.pressed&(SCE_CTRL_CIRCLE|SCE_CTRL_CROSS|SCE_CTRL_START)){back();return;}
 if(inp.tap&&ui_hit_rect(inp.tap_x,inp.tap_y,780,472,160,50))back();
}
void help_draw(void){
 if(help)vita2d_draw_texture_scale(help,0,0,960.0f/vita2d_texture_get_width(help),544.0f/vita2d_texture_get_height(help));
 pvz_nav_button(780,472,160,50,"返回主菜单",1);
}
void settings_texture_stats(AssetMenuTextureStats *out){
    const vita2d_texture *owned[]={panel,slot,knob,help};
    for(unsigned i=0;i<sizeof(owned)/sizeof(owned[0]);i++)
        asset_texture_stats_add(out,owned[i]);
}
void settings_scene_leave(void){
 vita2d_wait_rendering_done();
 vita2d_texture **all[]={&panel,&slot,&knob,&help};
 for(int i=0;i<4;i++)if(*all[i]){vita2d_free_texture(*all[i]);*all[i]=NULL;}
 drag=-1;
}
