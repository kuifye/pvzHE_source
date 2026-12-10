/* Adventure level selection, sharing the challenge-page presentation.
 *
 * v269：全部主线关卡**拍平成一列分页**（每页 18 关），不再有「章」这一层
 * 导航。原来页首写着「第 N 章  L / R 换章」、下面又单独给一个 <1/n> 分页器，
 * 两套翻页逻辑并存：L/R 换章时页码会重置，用分页器又翻不出本章以外的关。
 * 现在只有一套：<1/n> 翻整条主线，L/R 也复用成「上一页 / 下一页」。
 *
 * 「章」只当**编号来源**保留：卡片标题仍是 1-3 / 7-2 这种原版编号，
 * 页首那行改成当前页覆盖的章范围（第 3 章 / 第 3 - 4 章），不再是操作提示。
 *
 * 未解锁的关卡依旧不画（与挑战 / 小游戏 / 生存页一致）——所以这列的长度
 * 是「已解锁的连续前缀」，通关后自动往后长，分页数随之增加。
 */
#include <stdio.h>
#include <string.h>
#include <vita2d.h>
#include "app.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "battle.h"
#include "battle_map.h"
#include "debug_cheat.h"
#include "mode_ui.h"
typedef struct {const char *level,*method;const char *const *cards;int count;} LevelSeedBankMeta;
#include "orig/td_level_seedbank.h"
#define PAGE_SIZE 18
static int page,focus;
/* 已解锁的连续前缀长度（跨章连续）：下标 0..total()-1 都能进。
 * app.max_unlocked 本身就是全局下标，所以拍平之后不需要再按章裁剪。 */
static int total(void){
 int n;
 if(cheat_all_levels())return app_level_count();
 n=app.max_unlocked+1;
 if(n<0)n=0;
 if(n>app_level_count())n=app_level_count();
 return n;
}
/* 某个全局下标属于第几个章（0 起）。章是连续区间，扫一遍即可。 */
static int chapter_of(int idx){
 int i;
 for(i=0;i<app_chapter_count();i++){
  int f=app_chapter_first(i);
  if(idx>=f && idx<f+app_chapter_len(i))return i;
 }
 return 0;
}
static const char *subtitle(const TowerDefenseLevelConfig *lv){
 if(lv && lv->name && !strncmp(lv->name,"Dave6_",6)){
  if(lv->map && !strcmp(lv->map,"FogBackyardNight"))return "泳池·夜晚浓雾";
  return (lv->map && !strcmp(lv->map,"DaveHighlandSnow")) ? "戴夫后院·深夜雪雾" : "泳池·深夜浓雾";
 }
 if(lv && lv->name && !strncmp(lv->name,"Dave3_",6)) return battle_map_def_for(lv)->label;
 for(unsigned i=0;i<sizeof(LEVEL_SEEDBANK_META)/sizeof(LEVEL_SEEDBANK_META[0]);i++)if(!strcmp(lv->name,LEVEL_SEEDBANK_META[i].level)){
  const char *m=LEVEL_SEEDBANK_META[i].method;
  if(!strcmp(m,"Rain"))return "种子雨";
  if(!strcmp(m,"Conveyor"))return "传送带";
  if(!strcmp(m,"Preset"))return "固定卡组";
  /* Rain / Conveyor / Preset 之外一律退化到地图名。以前这里对未登记的
   * 模式值（"Unknown"，Level10_15 / Level10_20）直接印「模式未识别」，
   * 那两关实际都是自选卡组，已改标 "Choose"；保留退化路径是为了以后
   * 再加新模式时卡面也有可读内容。 */
  return battle_map_def_for(lv)->label;
 }
 return lv ? battle_map_def_for(lv)->label : "模式未识别";
}
static int pages(void){int n=total();return n>0?(n+PAGE_SIZE-1)/PAGE_SIZE:1;}
static int visible(void){int n=total()-page*PAGE_SIZE;if(n<0)n=0;return n>PAGE_SIZE?PAGE_SIZE:n;}
static void set_page(int p){if(p<0)p=0;if(p>=pages())p=pages()-1;page=p;focus=0;}
/* v238：显示编号按「章内位置 + 1」算，不再解析关卡名字符串。
 * 关卡名从此只当内部 ID —— 删关 / 插关 / 重排后编号自动跟着走，
 * 不会出现「第 11 张卡印着 1-13」这种错位。 */
static void label(int idx,char *out,int n){
 int ch=chapter_of(idx);
 snprintf(out,n,"%d-%d",app_chapter_no(ch),idx-app_chapter_first(ch)+1);
}
void select_enter(void){
 int unlocked;mode_ui_load();
 unlocked=total();
 focus=app.level_index;
 if(focus<0)focus=0;
 if(focus>=unlocked)focus=unlocked-1;
 if(focus<0)focus=0;
 page=focus/PAGE_SIZE;focus%=PAGE_SIZE;
}
void select_update(float dt){
 int i,n,hit,confirm=0,idx;const TowerDefenseLevelConfig *lv;(void)dt;
 if(page>=pages())set_page(pages()-1);
 n=visible();
 if(focus>=n)focus=n>0?n-1:0;
 if(inp.pressed&SCE_CTRL_CIRCLE){app_goto(SCENE_MENU);return;}
 if(inp.tap){
  if(mode_ui_back_hit(inp.tap_x,inp.tap_y)){app_goto(SCENE_MENU);return;}
  hit=mode_ui_page_hit(inp.tap_x,inp.tap_y);if(hit){set_page(page+hit);return;}
  for(i=0;i<n;i++){float x=72+(i%6)*144,y=103+(i/6)*132;if(ui_hit_rect(inp.tap_x,inp.tap_y,x,y,118,120)){focus=i;confirm=1;break;}}
 }
 /* L/R 现在是「上一页 / 下一页」，与页脚的 < > 同一套逻辑。 */
 if(input_repeat(SCE_CTRL_LTRIGGER)){set_page(page-1);return;}
 if(input_repeat(SCE_CTRL_RTRIGGER)){set_page(page+1);return;}
 if(input_repeat(SCE_CTRL_LEFT))focus--;
 if(input_repeat(SCE_CTRL_RIGHT))focus++;
 if(input_repeat(SCE_CTRL_UP))focus-=6;
 if(input_repeat(SCE_CTRL_DOWN))focus+=6;
 if(focus<0){if(page>0){page--;focus=visible()-1;}else focus=0;}
 if(focus>=n){if(page+1<pages()){page++;focus=0;}else focus=n-1;}
 if(inp.pressed&SCE_CTRL_CROSS)confirm=1;
 if(!confirm||n<=0)return;
 idx=page*PAGE_SIZE+focus;lv=app_level_at(idx);
 if((idx<=app.max_unlocked||cheat_all_levels()) && battle_map_supported(lv)){app.level_index=idx;app.picked_count=0;app_goto(SCENE_PICK);}
}
void select_prepare_resources(void){
 mode_ui_prepare_adventure_page(page*PAGE_SIZE,visible());
}
void select_draw(void){
 int i,n=visible(),first=page*PAGE_SIZE,done=0;char b[96];
 mode_ui_background(4);
 for(i=0;i<total();i++)if(app_level_completed(app_level_at(i)->name))done++;
 mode_ui_trophy(done,total()-done);
 for(i=0;i<n;i++){
  int idx=first+i;const TowerDefenseLevelConfig *lv=app_level_at(idx);
  int locked=(idx>app.max_unlocked&&!cheat_all_levels())||!battle_map_supported(lv);
  label(idx,b,sizeof(b));mode_ui_adventure_card(i,b,subtitle(lv),idx,i==focus,app_level_completed(lv->name),locked);
 }
 /* 页首只描述这一页覆盖了哪几章（第 3 章 / 第 3 - 4 章），不再提示换章。 */
 if(n>0){
  int ch0=app_chapter_no(chapter_of(first));
  int ch1=app_chapter_no(chapter_of(first+n-1));
  if(ch0==ch1)snprintf(b,sizeof(b),"第 %d 章",ch0);
  else snprintf(b,sizeof(b),"第 %d - %d 章",ch0,ch1);
  draw_text_center(480,77,1.6f,RGBA8(75,48,28,255),b);
 }
 mode_ui_footer(page,pages());
}
