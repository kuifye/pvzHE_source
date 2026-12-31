#include "asset_path.h"
/* Award presentation: original AwardScreen backdrop and twice-size seed packet. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <vita2d.h>
#include "app.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "battle.h"
#include "award_video.h"
#include "png_sprite_cache.h"
#include "battle_map.h"
#include "battle_render_assets.h"
#include "plant_sprite.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"
#include "audio.h"
#include "battle_tutorial.h"
#include "audio_sfx.h"
#include "debug_cheat.h"
#include "orig/td_plant.h"
#include "orig/td_award_descriptions.h"
#include "orig/td_plant_intros.h"   /* v145：新植物在奖励页也要有介绍 */
#include "orig/td_story_notes.h"    /* v200：10 章实验记录纸条（剧情顺序） */
#include "animation_data_path.h"    /* v200：ux0 数据包优先 / app0 回退 */
#include "texture_retire.h"         /* v200：换章时安全释放上一张纸条纹理 */
static vita2d_texture *background,*button,*frame,*bag;
static vita2d_texture *car_key;
static vita2d_texture *final_letter;
enum { FINALE_NONE, FINALE_LETTER, FINALE_VIDEO, FINALE_LAWN };
static int finale;
#define FINALE_LAWN_SEC 3.6f
static const char *const finale_zombies[] = {
    "ZombieNormalCone", "ZombieNormal", "ZombieDisco",
    "ZombieNormal", "ZombieNormalBucket", "ZombieNormalCone"
};

static int finale_zombie_type(int i) {
    return (int)(td_zombie_find(finale_zombies[i]) - TD_ZOMBIE_DEFS);
}

static void finale_prepare_cast(void) {
    plant_sprite_prefetch_idle_loop("PlantCatFlower");
    for (unsigned i = 0; i < sizeof(finale_zombies) / sizeof(finale_zombies[0]); ++i)
        zombie_sprite_prefetch_spawn(finale_zombie_type(i), 0, 0, 0);
}
/* v226：非植物奖励。铲子复用战斗里那张 BattleShovel；便条直接用原作的
 * ZOMBIE_NOTE1 整张（黑纸 + 白色手写），那是完整可显示图，不是通道遮罩。
 * 别再去叠 ZombieNote_ 那张白纸 —— 实测会露出一圈撕边、下方多一条白弧。
 * v200：@NOTE1 是原版 PVZ 黑纸便条（1-14）；@PAPER1..10 是杂交版的
 * 黄色实验记录（每章第 9 关），两套素材互不替代，见下面 story_* 一组。
 * v201：场上的 ZombieNoteSmall 掉落物由 battle_render.c 的 VICTORY_NOTE
 * 分支加载，本场景只需要整屏背景和该章纸条大图。 */
static vita2d_texture *shovel_tex,*note_tex;
static vita2d_texture *story_bg,*story_image;
static int story_loaded;            /* 当前已加载的章节号 1..10，0=无 */
static int loaded;
static float elapsed;
/* v286：一关发多张卡时，奖励页按顺序一张张展示 ——「下一关」变成
 * 「下一个植物」，全部看完才恢复成「下一关」。s_idx 是当前展示的下标。 */
static int award_idx;
/* 翻页后的独占冷却（秒）：只挡「一次点击连翻两页」，与进场白闪无关。 */
static float flip_guard;
/* v289：奖励页只有一张卡 —— 多卡靠「下一个植物」一张张翻，这张展示位上
 * 不再画背后的卡边。几何全部由屏幕中线推出来，别再散落魔数：
 * 按钮 188x48 居中、卡面 120x160 居中，文字按实测宽度/行高对齐中心。 */
#define AWARD_BTN_W 188.0f
#define AWARD_BTN_H 48.0f
#define AWARD_BTN_X ((960.0f - AWARD_BTN_W) * 0.5f)
#define AWARD_BTN_Y 454.0f
#define AWARD_CARD_W 120.0f
#define AWARD_CARD_H 160.0f
#define AWARD_CARD_X ((960.0f - AWARD_CARD_W) * 0.5f)
#define AWARD_CARD_Y 103.0f
static int award_count(void){
    int n=app.award_plant_count;
    if(n<0)n=0;
    if(n>APP_MAX_AWARD_PLANTS)n=APP_MAX_AWARD_PLANTS;
    if(n==0 && app.award_plant[0])n=1;
    return n;
}
/* 把 app.award_plant 指到第 i 张（scenes 里所有绘制都读这个字段）。 */
static void award_show(int i){
    int n=award_count();
    if(n<=0)return;
    if(i<0)i=0;
    if(i>=n)i=n-1;
    award_idx=i;
    /* 列表可能没填（老存档 / 老调用只写了 award_plant 单值），保持原样。 */
    if(app.award_plants[i][0])
        snprintf(app.award_plant,sizeof(app.award_plant),"%s",app.award_plants[i]);
}
static void texture(vita2d_texture *t,float x,float y,float w,float h){if(t)vita2d_draw_texture_scale(t,x,y,w/vita2d_texture_get_width(t),h/vita2d_texture_get_height(t));}
static const TowerDefensePlantRow *plant(void){for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(TD_PLANTS[i].saveName,app.award_plant))return &TD_PLANTS[i];return NULL;}
/* v145：先前只查手写的 204 条，其余植物通关奖励页上是空白。 */
static const char *description(void){if(!strcmp(app_level()->name,"Dave3_09")&&!strcmp(app.award_plant,"PlantSunFlower"))return "你解锁了原版植物包。紫卡可在戴夫商店购买。";const char *d=plant_intro_desc(app.award_plant);if(d)return d;for(unsigned i=0;i<sizeof(AWARD_DESCRIPTIONS)/sizeof(AWARD_DESCRIPTIONS[0]);i++)if(!strcmp(AWARD_DESCRIPTIONS[i].name,app.award_plant))return AWARD_DESCRIPTIONS[i].description;return NULL;}
static void draw_wrapped(const char *s,float cx,float y){
 char line[256];int len=0,rows=0;const unsigned char *p=(const unsigned char*)s;
 if(!p)return;
 while(*p && rows<4){int n=(*p<0x80)?1:(*p<0xe0)?2:(*p<0xf0)?3:4;if(*p=='\n'){line[len]=0;draw_text_center(cx,y+rows*17,1.8f,RGBA8(40,50,90,255),line);len=0;rows++;p++;continue;}if(len+n>240)break;memcpy(line+len,p,n);len+=n;line[len]=0;p+=n;if(text_width(line,1.8f)>270){len-=n;line[len]=0;draw_text_center(cx,y+rows*17,1.8f,RGBA8(40,50,90,255),line);rows++;memmove(line,p-n,n);len=n;}}
 if(len && rows<4){line[len]=0;draw_text_center(cx,y+rows*17,1.8f,RGBA8(40,50,90,255),line);}
}

/* v200：@PAPERn -> 章节索引 0..9；其它奖励（含 @NOTE1）返回 -1。 */
static int story_index(void){
 const char *s=app.award_plant;
 if(strncmp(s,"@PAPER",6))return -1;
 int n=atoi(s+6);
 return (n>=1 && n<=STORY_NOTE_COUNT)?n-1:-1;
}
static vita2d_texture *load_story_png(const char *file){
 char rel[160],path[256];
 int n=snprintf(rel,sizeof(rel),"%s%s",STORY_NOTE_DIR,file);
 if(n<0||(size_t)n>=sizeof(rel))return NULL;
 if(!animation_data_path(path,sizeof(path),rel))return NULL;
 return asset_load_png(path);
}

/* v269（用户 2026-11-14）：模式关卡通关后回「进关前那层」模式页的关卡列表，
 * 保持页签 —— 挑战 3 / 解谜 1 / 生存 2 / 小游戏默认 0（不请求即默认）。
 * app_goto 里嵌套跳转是项目既有写法（砸罐子关在 SCENE_PICK 里直接转
 * SCENE_BATTLE），这里复用同一套，不另起状态机。 */
static void back_to_mode_select(void){
 if(app_level_is_challenge()) modes_request_tab(3);
 else if(app_level_is_vase()||app_level_is_izm()) modes_request_tab(1);
 else if(app_level_is_survival()) modes_request_tab(2);
 app_goto(SCENE_MODES);
}

static void award_prepare_story(void) {
 int si=story_index();
 if(si<0)return;
 if(!story_bg)story_bg=load_story_png(STORY_NOTE_BG);
 if(story_loaded!=si+1){
  texture_retire_owned(&story_image);
  story_loaded=si+1;
  story_image=load_story_png(STORY_NOTES[si].image);
 }
}

void award_enter(void){
 /* v391：白屏排查打点 —— 奖励页进场（app_goto 已有 entering/entered
  * 夹住本函数全程；这里再报奖励内容与 finale 分支，配合每条强制
  * flush 的 WIN_FLOW，白屏时 boot.log 能区分「挂死在进场加载」与
  * 「奖励页已就位但主循环停摆」。 */
 { extern void pvz_log_flow(const char *fmt,...);
   pvz_log_flow("award_enter plant=%s count=%d",app.award_plant,award_count()); }
 /* v269：非冒险模式关卡的金币奖励（app.award_plant 为空 = 只发金币，没有
  * 植物卡 / 道具）不弹这个「金币获得界面」—— 战斗里点掉掉落钱袋、白屏
  * 之后直接回模式页关卡列表，与冒险模式「钱袋奖励跳过奖励页」一致，底部
  * 那个「下一关」按钮也就不再出现。金币入账在 app/battle 层照常进行，
  * 这里只改结算去向；有卡牌 / 道具奖励时 award_plant 非空，奖励页照常弹。 */
 if(!app.award_plant[0] && (app_level_is_minigame()||app_level_is_survival())){
  back_to_mode_select();
  return;
 }
 elapsed=0;
 /* v286：每次进奖励页都从第一张开始展示。 */
 award_idx=0;
 flip_guard=0.0f;
 if(award_count()>0)award_show(0);
 finale = !strcmp(app.award_plant, "@SILVER_SUNFLOWER") ? FINALE_LETTER : FINALE_NONE;
 if (finale == FINALE_LETTER) {
  char letter_path[256];
  if (animation_data_path(letter_path, sizeof(letter_path), "assets/game/mode_ui/Credits_ZombieNote.png"))
   final_letter=asset_load_png(letter_path);
  background=asset_load_png("app0:assets/game/mode_ui/award_background.png");
  button=asset_load_png("app0:assets/game/mode_ui/award_button.png");
  loaded=1;
  render_prewarm_background(S_BG_DAY);
  battle_render_assets_prewarm_one(BART_REWARD_SILVER_SUNFLOWER);
  finale_prepare_cast();
  return;
 }
 if(!loaded){
  loaded=1;
  background=asset_load_png("app0:assets/game/mode_ui/award_background.png");
  button=asset_load_png("app0:assets/game/mode_ui/award_button.png");
  frame=asset_load_png("app0:assets/game/pick/PacketNormal.png");
  bag=asset_load_png("app0:assets/game/menu/victory_moneybag.png");
  car_key=asset_load_png("app0:assets/game/menu/CarKeys.png");
  shovel_tex=asset_load_png("app0:assets/game/pick/BattleShovel.png");
  note_tex=asset_load_png("app0:assets/game/mode_ui/ZombieNote1.png");
 }
 award_prepare_story();
 /* v391：进场资源全部就位（白屏排查：与 entering/entered 夹闭配合，
 * 若缺资源在调试期即可从纹理是否为空看出来）。 */
 { extern void pvz_log_flow(const char *fmt,...);
   pvz_log_flow("award_enter done bg=%d btn=%d frame=%d finale=%d",
                !!background,!!button,!!frame,finale); }
}
/* Reward images exist only while SCENE_AWARD is active. The gameplay reward
 * transaction is already committed by app; releasing art must not touch it. */
void award_texture_stats(AssetMenuTextureStats *out) {
 if(!out)return;
 memset(out,0,sizeof(*out));
 const vita2d_texture *owned[]={
  background,button,frame,bag,car_key,shovel_tex,note_tex,
  story_bg,story_image,final_letter
 };
 for(unsigned i=0;i<sizeof(owned)/sizeof(owned[0]);i++)
  asset_texture_stats_add(out,owned[i]);
}
void award_leave(void) {
 award_video_close();
 if(!loaded&&!story_bg&&!story_image)return;
 vita2d_wait_rendering_done();
 vita2d_texture **owned[]={
  &background,&button,&frame,&bag,&car_key,&shovel_tex,&note_tex,
  &story_bg,&story_image,&final_letter
 };
 for(unsigned i=0;i<sizeof(owned)/sizeof(owned[0]);i++)if(*owned[i]) {
  vita2d_free_texture(*owned[i]);*owned[i]=NULL;
 }
 story_loaded=0;
 finale=FINALE_NONE;
 loaded=0;
}
static void next_level(void){
 /* v269：模式关卡的奖励页不走冒险的「下一关」。app_goto_next_level() 的
  * 兜底会拿 app.level_index+1 把玩家送进冒险模式下一关的选卡界面，
  * 对挑战 / 解谜 / 小游戏都是错的；统一送回进关前那层模式页。 */
 if(app_level_is_minigame()||app_level_is_survival()){ back_to_mode_select(); return; }
 app_goto_next_level();
}
static void finale_start_lawn(void) {
    finale = FINALE_LAWN;
    elapsed = 0.0f;
    finale_prepare_cast();
    audio_bgm_play("Win", 0);
}

void award_update(float dt){
 elapsed+=dt;
 if (finale == FINALE_VIDEO) {
  int status = award_video_update(dt);
  if (status == AWARD_VIDEO_FINISHED ||
      (elapsed >= 0.65f && (inp.pressed & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START) || inp.tap))) {
   app_goto(SCENE_MENU);
  } else if (status == AWARD_VIDEO_FAILED) {
   award_video_close();
   finale_start_lawn();
  }
  return;
 }
 /* v201：所有奖励统一 0.5s 防误触。纸条不再另设 1.0s guard ——
  * 动画时间轴完全复用普通通关奖励（场上掉落 -> 点击 -> 放大 -> 白屏 -> 淡入）。 */
 if(flip_guard>0.0f)flip_guard-=dt;
 if(elapsed<0.5f||flip_guard>0.0f)return;
 if((inp.pressed&SCE_CTRL_CROSS)||(inp.tap&&ui_hit_rect(inp.tap_x,inp.tap_y,
     AWARD_BTN_X,AWARD_BTN_Y,AWARD_BTN_W,AWARD_BTN_H))){
  if (finale == FINALE_LETTER) {
   /* The movie owns its own frame buffers. Retire unused battle pages first. */
   (void)png_sprite_cache_purge_idle();
   audio_bgm_stop_now();
   if (award_video_open()) {
    finale = FINALE_VIDEO;
    elapsed = 0.0f;
   } else finale_start_lawn();
   return;
  }
  if (finale == FINALE_LAWN) {
   if (elapsed >= FINALE_LAWN_SEC) app_goto(SCENE_MENU);
   return;
  }
  /* v286：还有没展示完的卡就翻到下一张，全部看完才走「下一关」。
   * 翻页只加 0.25s 的独占冷却，不动 elapsed —— 那 1.8s 是进场白闪的
   * 时间轴，重置它会让每翻一页都重闪一次。 */
  if(award_idx+1<award_count()){
   award_show(award_idx+1);
   award_prepare_story();
   flip_guard=0.25f;
   return;
  }
  next_level();
 }
}
static float finale_rise(float t) {
    float u = fminf(1.0f, fmaxf(0.0f, t));
    return u * u * (3.0f - 2.0f * u);
}

static void finale_button(const char *label) {
    texture(button, AWARD_BTN_X, AWARD_BTN_Y, AWARD_BTN_W, AWARD_BTN_H);
    draw_text_center(480.0f, 468.0f, 2.3f, RGBA8(213,159,43,255), label);
}

static void finale_draw(void) {
    if (finale == FINALE_LETTER) {
        if (background) texture(background, 0, 0, 960, 544);
        draw_text_center(480, 44, 3.0f, RGBA8(245,202,93,255), "僵尸来信");
        if (final_letter) texture(final_letter, 211.5f, 87.0f, 537.0f, 359.0f);
        else draw_text_center(480, 224, 2.0f, RGBA8(255,225,170,255), "好吧，你赢了。我们只想和你拍个音乐短片。");
        finale_button("继续");
    } else {
        Sprite *lawn = spr(S_BG_DAY);
        float reveal = finale_rise(elapsed / 1.5f);
        if (lawn && lawn->tex) {
            float w = (float)vita2d_texture_get_width(lawn->tex);
            float h = (float)vita2d_texture_get_height(lawn->tex);
            float scale = fmaxf(960.0f / w, 544.0f / h);
            texture(lawn->tex, -(w * scale - 960.0f) * (0.62f - 0.18f * reveal),
                    0.0f, w * scale, h * scale);
        }
        static const float positions[] = {132, 235, 338, 622, 725, 828};
        float beat = 12.6f * elapsed;
        for (unsigned i = 0; i < sizeof(finale_zombies) / sizeof(finale_zombies[0]); ++i) {
            float phase = elapsed * 1.75f + i * 1.16f;
            float x = positions[i] + sinf(phase) * 22.0f;
            float h = 127.0f;
            float foot = 399.0f - (float)(i % 2) * 15.0f - 4.0f * fabsf(sinf(beat * 0.5f + i));
            zombie_sprite_set_preview(i, 0xA1610009ULL);
            draw_zombie_sprite(finale_zombie_type(i), x, foot - h, h, ZS_WALK, 0,
                               elapsed + i * 0.13f, 1, 1.0f, 0, cosf(phase) > 0.0f, 0);
        }
        zombie_sprite_set_entity(NULL, -1, 0);
        float pulse = sinf(beat);
        plant_sprite_draw_squashed("PlantCatFlower", 480.0f, 407.0f, 137.0f,
                                   elapsed, 0, 0.0f, 0, 0, 0, 0.0f,
                                   1.0f - 0.035f * pulse, 1.0f + 0.065f * pulse, 0xffffffffu);
        float medal = 1.0f - finale_rise((elapsed - 0.65f) / 2.2f);
        vita2d_texture *t = battle_render_assets_get(BART_REWARD_SILVER_SUNFLOWER);
        if (t && medal > 0.0f) {
            float tw = (float)vita2d_texture_get_width(t);
            float th = (float)vita2d_texture_get_height(t);
            if (tw > 0.0f && th > 0.0f) {
                float scale = 128.0f / tw;
                vita2d_draw_texture_tint_scale(t, 416.0f, 167.0f - 0.5f * th * scale,
                                               scale, scale, RGBA8(255,255,255,(int)(255 * medal)));
            }
        }
        if (elapsed >= FINALE_LAWN_SEC) finale_button("返回主菜单");
    }
    float fade = 1.0f - finale_rise(elapsed / 0.65f);
    if (fade > 0.0f)
        vita2d_draw_rectangle(0, 0, 960, 544, RGBA8(255,255,255,(int)(fade*255)));
}

void award_draw(void){
 if (finale == FINALE_VIDEO) { award_video_draw(); return; }
 if (finale != FINALE_NONE) { finale_draw(); return; }
 const TowerDefensePlantRow *p=plant();char cost[32];
 int si=story_index();
 /* v226：'@' 前缀 = 道具奖励（1-4 铲子 / 1-14 便条），不是植物卡。 */
 int item=(app.award_plant[0]=='@')?1:0;

 /* v201：纸条奖励**完全复用**同一条绘制链与动画时间轴，只换两张贴图：
  *   ① 整屏「卡的背景」 award_background.png -> ExperimentalLogBackground.png
  *   ② 中央那张「卡」   PacketNormal + 植物卡面 -> ExperimentalLogNoteNN.png
  * 标题位 / 中央展示位 / 按钮位 / 「下一关」/ 1.8s 白闪淡入 / 0.5s guard
  * 一律沿用，不再另开一套 0.45s 小纸条放大 + 0.4s 白闪 + 展开的独立演出。 */
 vita2d_texture *bg=(si>=0&&story_bg)?story_bg:background;
 if(bg)texture(bg,0,0,960,544);

 static char story_title[64];
 const char *title;
 if(si>=0){
  /* 标题位不变，只把文字换成该章实验记录编号（末张无编号）。 */
  if(STORY_NOTES[si].log_no[0])
   snprintf(story_title,sizeof(story_title),"实验记录 %s",STORY_NOTES[si].log_no);
  else snprintf(story_title,sizeof(story_title),"%s","获得新道具");
  title=story_title;
 }else title=p?"获得新植物":(item?"获得新道具":"关卡奖励");
 draw_text_center(480,30,3.2f,RGBA8(213,159,43,255),title);

 if(si>=0){
  /* 中央展示位改成该章纸条大图。纸条本身印着全文，原「描述位」不再
   * 另画文字（这也是原作 AwardSettlement.InitCollectable 的行为）。 */
  if(story_image)texture(story_image,200,64,560,366);
  else draw_text_center(480,238,2.0f,RGBA8(255,220,120,255),"缺少纸条资源，请更新数据包");
 }else if(p){
  /* v289：展示位只有当前这一张（v286 的「背后露卡边」已撤掉 —— 玩家反馈
   * 卡槽栏里一次露多张容易误读成本关只发一张，多卡一律走按钮翻页）。
   * 场上掉落卡的堆叠保留在 battle_render.c，那里才是「一摞卡」的场合。 */
  texture(frame,AWARD_CARD_X,AWARD_CARD_Y,AWARD_CARD_W,AWARD_CARD_H);
  draw_original_plant_card_rect(p->saveName,AWARD_CARD_X+6,AWARD_CARD_Y+16,108,108);
  snprintf(cost,sizeof(cost),"%d",p->cost);draw_text(AWARD_CARD_X+10,AWARD_CARD_Y+128,2.2f,RGBA8(30,25,15,255),cost);
  draw_text_center(480,285,2.8f,RGBA8(255,218,97,255),p->cnName);
  draw_wrapped(description(),480,332);
 }else if(!strcmp(app.award_plant,"@CARKEY")){
  if(car_key){float w=(float)vita2d_texture_get_width(car_key),h=(float)vita2d_texture_get_height(car_key);if(w>0 && h>0){float k=150.0f/w;texture(car_key,405,140,150,h*k);}}
  draw_text_center(480,285,2.8f,RGBA8(255,218,97,255),"戴夫的车钥匙");
 }else if(!strcmp(app.award_plant,"@NOTE1")){
  /* 原版 PVZ 那张便条（黑纸白字 537x344），等比放到 480 宽居中。 */
  texture(note_tex,240,80,480,307);
 }else if(!strcmp(app.award_plant,"@SHOVEL")){
  texture(shovel_tex,400,120,160,61);
  draw_text_center(480,285,2.8f,RGBA8(255,218,97,255),"铲子");
  draw_wrapped("点右上角的铲子，再点一下草坪上的植物，就能把它挖掉。",480,332);
 }else{
  texture(bag,424,118,112,150);draw_text_center(480,285,2.8f,RGBA8(255,218,97,255),"金币袋");
 }
 {
  texture(button,AWARD_BTN_X,AWARD_BTN_Y,AWARD_BTN_W,AWARD_BTN_H);
 /* v269：模式关卡不参与冒险的 level_index+1 判定，绝不印「下一关」。
  * v286：本关还没展示完的卡先翻页，按钮写「下一个植物」。
  * v289：文本按实测宽度缩进按钮内框，并按行高把上下留白平分 —— 之前
  * 只给了固定的 y=466，五行字缩小后整块偏上，看着没和按钮对齐。 */
 const char *label;
 if(award_idx+1<award_count())label=!strncmp(app.award_plants[award_idx+1],"@PAPER",6)?"查看实验记录":"下一个植物";
 else label=app_level_is_challenge()?"返回挑战":
  (app_level_is_minigame()||app_level_is_survival())?"返回选关":
  (app.level_index+1<app_level_count()?"下一关":"返回选关");
 /* 5 个字比 4 个字宽，按实际宽度回缩，别顶出按钮框。 */
 float ls=2.5f;
 if(text_width(label,ls)>176.0f)ls=176.0f/text_width(label,1.0f);
 draw_text_center(480.0f,AWARD_BTN_Y+(AWARD_BTN_H-ls*7.0f)*0.5f,ls,
                  RGBA8(213,159,43,255),label);
 }
 if(elapsed<1.8f){float a=1.0f-elapsed/1.8f;vita2d_draw_rectangle(0,0,960,544,RGBA8(255,255,255,(int)(a*255)));}
}
