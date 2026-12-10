/* Mode catalogue: 小游戏 58 关 / 解谜（砸罐子 9 + 我是僵尸 10） / 生存 60 关 /
 * 挑战关均已接入战斗（v130/v165/v166/v193）。未实现与未解锁的关卡不画灰卡、
 * 直接隐藏（v173：mode_tab_real_count + mode_tab_visible_index 做可见槽位映射）。 */
#include <stdio.h>
#include <string.h>
#include <vita2d.h>
#include <psp2/kernel/processmgr.h>
#include "app.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "mode_ui.h"
#include "battle_map.h"
#include "orig/td_mode_levels.h"
#include "orig/td_challenge_levels.h"
#include "orig/td_vase_levels.h"   /* v165：解谜页第一组「砸罐子」40 关 */
#include "orig/td_izm_levels.h"    /* v193：解谜页第二组「我是僵尸」40 关 */
#include "orig/td_survival_levels.h" /* v166：生存页 60 关（数据驱动重建） */
#define PAGE_SIZE 18
static int tab,pending,page,focus;
static float toast;
/* v194：生存页检测到断点存档时的「继续 / 重新开始」确认态。
 * ckpt_pending = 待确认关卡的真实下标，<0 表示没有弹窗。 */
static int ckpt_pending=-1,ckpt_wave,ckpt_loop;
/* Current page's thumbnails are prepared over successive update frames. */
static int thumb_prepared_tab=-1,thumb_prepared_page=-1,thumb_prepared_cursor;
/* 未开放提示的第二行。默认「玩法尚未移植」；解谜页第 15 关「幸运罐子」
 * 属于数据表里 unsupported=1 的个别关，换一句更准确的说明。 */
static const char *toast_sub = "玩法尚未移植";
static int pages(void){int n=mode_tab_visible_count(tab);return n<=0?1:(n+17)/18;}
static int visible(void){int n=mode_tab_visible_count(tab)-page*18;if(n<0)n=0;return n>18?18:n;}
static void clamp_page(void){int p=pages();if(page>p-1)page=p-1;if(page<0)page=0;}
static void set_page(int p){if(p<0)p=0;if(p>=pages())p=pages()-1;page=p;focus=0;}
void modes_request_tab(int t){pending=(t>=0&&t<MODE_TAB_COUNT)?t:0;}
void modes_enter(void){
 mode_ui_load();tab=pending;pending=0;page=focus=0;toast=0;ckpt_pending=-1;
 thumb_prepared_tab=-1;thumb_prepared_page=-1;thumb_prepared_cursor=0;
}
static int mini_icon(int index){
 static const int icons[]={0,6,2,3,1,8,5,12,15,4,18,16,14,19};
 const ModeTabInfo *t=&MODE_TABS[0]; int i;
 for(i=0;i<t->group_count && i<14;i++)if(index>=t->groups[i].first && index<t->groups[i].first+t->groups[i].count)return icons[i];
 return -1;
}
/* 生存页缩略图按关卡真实地图取（不再只看名字猜）。
 * 0..10 是原有卡片图，11..22 是 2026-11-14 从 bg_*.png 补的地形图；
 * 未识别地图一律回前院白天，保证不再出现空白卡。 */
static int surv_icon(int index){
 if(index<0 || index>=SURVIVAL_LEVEL_COUNT) return 0;
 switch(battle_map_def_for(SURVIVAL_LEVELS[index].cfg)->kind){
  case MAP_BACKYARD_FULL:        return 11;
  case MAP_BACKYARD_NIGHT_FULL:  return 12;
  case MAP_ROOF_NIGHT:           return 13;
  case MAP_FRONTLAWN_COLD:       return 14;
  case MAP_TREASURE_FRONTLAWN:   return 15;
  case MAP_TREASURE_BACKYARD:    return 16;
  case MAP_UNDEAD_LAWN:          return 17;
  case MAP_UNDEAD_HALFLAWN:      return 18;
  case MAP_CHESS:                return 19;
  case MAP_VAMPIRE:              return 20;
  case MAP_HEAVEN:               return 21;
  case MAP_FRONTLAWN_SUPER_BIG:  return 22;
  case MAP_BACKYARD:             return 2;
  case MAP_BACKYARD_NIGHT:       return 3;
  case MAP_ROOF:                 return 4;
  case MAP_FRONTLAWN_NIGHT:      return 1;
  default:                       return 0;
 }
}
/* 挑战页前 3 格 = 黄金挑战 1 组，本地化真名「向日葵女王 挑战 N」。
 * td_mode_levels.h 是生成物（统一叫「黄金挑战 N」）；真名与可进入的
 * 关卡数都由 td_challenge_levels.h 的 CHALLENGE_LABELS/LEVEL_COUNT 驱动。 */
static const char *challenge_label(int index,const char *fallback){
 return (index>=0 && index<CHALLENGE_LEVEL_COUNT)?CHALLENGE_LABELS[index]:fallback;
}
/* v191：砸罐子换成原版 9 关后，卡片名取 VASE_LEVELS[].label，
 * 不再沿用 td_mode_levels.h 里那 40 个杂交版关卡名。 */
static const char *vase_label(int index,const char *fallback){
 return (index>=0 && index<VASE_LEVEL_COUNT)?VASE_LEVELS[index].label:fallback;
}
/* v274：解谜页第 2 组「我是僵尸」原版 9 关 + 无尽。参数仍是**页签真实下标**
 * （从 VASE_LEVEL_COUNT 起），与 mode_tab_visible_index 的返回值同域；
 * 卡片名取 IZM_LEVELS[].label（"我是僵尸 N" / "我是僵尸·无尽"），
 * 不用 td_mode_levels.h 里的展示位。 */
static const char *izm_label(int index,const char *fallback){
 int i=index-VASE_LEVEL_COUNT;
 return (i>=0 && i<IZM_LEVEL_COUNT)?IZM_LEVELS[i].label:fallback;
}
/* 通关记录键：必须与结算时写入 app_mark_level_completed 的 app_level()->name
 * 完全一致，徽章/奖杯才能对上。小游戏用内部关卡名（MiniGames_LevelX_Y），
 * 挑战关用 CHALLENGE_LEVELS[].name，解谜第一段用 VASE_LEVELS[].name、
 * 第二段用 IZM_LEVELS[].level（"IZM_LevelN" = IZM_LEVEL_CONFIGS[].name），
 * 生存用 SURVIVAL_LEVELS[].cfg->name（中文展示名，60 个互不重复，且
 * 与 MODE_LEVELS_TAB2 前 60 项顺序一致，已核对）。四者都已接入战斗。 */
static const char *mode_level_key(int t,int i){
 /* v201：真实关卡的通关记录键统一由 app_mode_level_key() 提供 ——
  * 金向日葵奖章的判定与这里必须同源，否则奖章和卡片徽章会对不上。
  * 未实现占位关没有结算记录，仍回落到 MODE_TABS 的展示名兜底。 */
 const char *k=app_mode_level_key(t,i);
 if(k)return k;
 if(i>=0 && i<MODE_TABS[t].level_count)return MODE_TABS[t].levels[i];
 return "";
}
/* 点了但进不去时的提示。旧杂交版第 15 关「幸运罐子」随 40 关表一并移除，
 * 原版 9 关没有 unsupported 关；下面保留兜底分支以防以后扩展。 */
static void notify_closed(int t,int index){
 int unsupported = (t==1 && index>=0 && index<VASE_LEVEL_COUNT &&
                    VASE_LEVELS[index].unsupported);
 toast_sub = unsupported ? "该关暂未支持" : "玩法尚未移植";
 toast=1.8f;
}
void modes_update(float dt){
 int i,n=visible(),hit;
 clamp_page();
 /* v194：续战确认面板独占本帧输入，避免按键 / 触摸穿到下面的关卡网格。 */
 if(ckpt_pending>=0){
  int idx=ckpt_pending,choose=0;
  if(inp.pressed&SCE_CTRL_CROSS)choose=1;                 /* 继续上次 */
  else if(inp.pressed&SCE_CTRL_TRIANGLE)choose=2;          /* 重新开始 */
  else if(inp.pressed&SCE_CTRL_CIRCLE)choose=3;            /* 取消 */
  else if(inp.tap){
   if(ui_hit_rect(inp.tap_x,inp.tap_y,265,300,195,44))choose=1;
   else if(ui_hit_rect(inp.tap_x,inp.tap_y,500,300,195,44))choose=2;
   else choose=3;
  }
  if(choose){
   ckpt_pending=-1;
   if(choose==1){if(app_resume_survival(idx))return;}
   else if(choose==2){if(app_enter_survival(idx))return;}
  }
  return;
 }
 if(toast>0)toast-=dt;
 if(inp.pressed&SCE_CTRL_CIRCLE){app_goto(SCENE_MENU);return;}
 if(inp.tap){
  if(mode_ui_back_hit(inp.tap_x,inp.tap_y)){app_goto(SCENE_MENU);return;}
  hit=mode_ui_page_hit(inp.tap_x,inp.tap_y);if(hit){set_page(page+hit);return;}
  for(i=0;i<n;i++){float x=72+(i%6)*144,y=103+(i/6)*132;if(ui_hit_rect(inp.tap_x,inp.tap_y,x,y,118,120)){
   /* v173：网格只画「可见（已解锁）」关卡，index 需经可见槽位映射还原成真实下标。 */
   int index=mode_tab_visible_index(tab,page*18+i);
   if(index<0) return;
   if(tab==0 && app_enter_minigame(index)) return;
   /* v193：解谜页按真实下标分段 —— 前 VASE_LEVEL_COUNT 关进砸罐子，
    * 其后进「我是僵尸」，两者都不走选卡界面。 */
   if(tab==1 && index<VASE_LEVEL_COUNT && app_enter_vase(index)) return;
   if(tab==1 && index>=VASE_LEVEL_COUNT && app_enter_izm(index-VASE_LEVEL_COUNT)) return;
   if(tab==2){int w=0,l=0;if(app_survival_has_checkpoint(index,&w,&l)){ckpt_pending=index;ckpt_wave=w;ckpt_loop=l;return;}if(app_enter_survival(index))return;}
   if(tab==3 && app_enter_challenge(index)) return;
   focus=i;notify_closed(tab,index);return;}}
 }
 if(inp.pressed&SCE_CTRL_TRIANGLE){tab=(tab+1)%MODE_TAB_COUNT;page=focus=0;return;}
 if(inp.pressed&SCE_CTRL_SQUARE){tab=3;page=focus=0;return;}
 if(input_repeat(SCE_CTRL_LTRIGGER)){set_page(page-1);return;}
 if(input_repeat(SCE_CTRL_RTRIGGER)){set_page(page+1);return;}
 if(input_repeat(SCE_CTRL_LEFT))focus--;
 if(input_repeat(SCE_CTRL_RIGHT))focus++;
 if(input_repeat(SCE_CTRL_UP))focus-=6;
 if(input_repeat(SCE_CTRL_DOWN))focus+=6;
 if(focus<0){if(page>0){page--;focus=visible()-1;}else focus=0;}
 if(focus>=n){if(page+1<pages()){page++;focus=0;}else focus=n-1;}
 if(inp.pressed&SCE_CTRL_CROSS){
  /* v173：同 tap，先还原成真实下标。 */
  int index=mode_tab_visible_index(tab,page*18+focus);
  if(index<0){focus=0;return;}
  if(tab==0 && app_enter_minigame(index)) return;
  /* v193：与 tap 分支同一套分段映射。 */
  if(tab==1 && index<VASE_LEVEL_COUNT && app_enter_vase(index)) return;
  if(tab==1 && index>=VASE_LEVEL_COUNT && app_enter_izm(index-VASE_LEVEL_COUNT)) return;
  if(tab==2){int w=0,l=0;if(app_survival_has_checkpoint(index,&w,&l)){ckpt_pending=index;ckpt_wave=w;ckpt_loop=l;return;}if(app_enter_survival(index))return;}
  if(tab==3 && app_enter_challenge(index)) return;
  notify_closed(tab,index);
 }
}
/* Called after modes_update(), before draw. A maximum of four thumbnails per
 * frame prevents a tab/page switch from decoding the entire catalogue at
 * once. Unknown or not-yet-loaded images have the existing blank fallback. */
void modes_prepare_resources(void) {
 mode_ui_prepare_tab(tab);
 if(thumb_prepared_tab!=tab||thumb_prepared_page!=page){
  thumb_prepared_tab=tab;thumb_prepared_page=page;thumb_prepared_cursor=0;
 }
 int n=visible(),loaded_this_frame=0;
 unsigned long long started=sceKernelGetProcessTimeWide();
 while(thumb_prepared_cursor<n&&loaded_this_frame<4) {
  if(loaded_this_frame && sceKernelGetProcessTimeWide()-started>=2000ULL)break;
  int index=mode_tab_visible_index(tab,page*18+thumb_prepared_cursor++);
  if(index<0)continue;
  if(tab==0)mode_ui_prepare_thumb(mini_icon(index),0);
  else if(tab==1 && index<VASE_LEVEL_COUNT)mode_ui_prepare_thumb(10,0);
  else if(tab==2)mode_ui_prepare_thumb(surv_icon(index),1);
  /* tab 1 IZM and tab 3 Challenge use one shared atlas per active tab. */
  ++loaded_this_frame;
 }
}
void modes_draw(void){
 int i,n=visible();char b[96];mode_ui_background(tab);
 clamp_page();
 /* v288：奖杯分母只算「真能进」的关 —— app_mode_level_key() 返回 NULL 的
  * （挑战页隐藏关 / 未实现占位 / 砸罐子 unsupported）不计入，与金向日葵
  * 同一口径，否则隐藏一关后会出现「永远差 1 关」的 146/147。 */
 {int done=0,total=0;for(i=0;i<mode_tab_real_count(tab);i++){const char *k=app_mode_level_key(tab,i);if(!k)continue;++total;if(app_level_completed(k))++done;}mode_ui_trophy(done,total-done);}
 /* v173：只画「可见（已解锁）」关卡，未解锁的（及未实现占位）根本不出现。
  * index 由可见槽位映射还原；所有被画的关都已解锁，locked 恒为 0。 */
 for(i=0;i<n;i++){
  int index=mode_tab_visible_index(tab,page*18+i);
  if(index<0) continue;
  int icon=-1,survival=tab==2,completed=app_level_completed(mode_level_key(tab,index));
  if(tab==0) icon=mini_icon(index);
  /* v195：解谜页砸罐子段用罐子图标；「我是僵尸」段改走原作关卡插图卡片，
   * 不再借用 mini11 这类通用小游戏图标。 */
  else if(tab==1) icon=10;
  else if(tab==2) icon=surv_icon(index);
  if(tab==3) mode_ui_challenge_card(i,challenge_label(index,MODE_TABS[tab].levels[index]),index,i==focus,completed,0);
  else if(tab==1 && index>=VASE_LEVEL_COUNT) {
   int iz=index-VASE_LEVEL_COUNT;
   const char *name=izm_label(index,MODE_TABS[tab].levels[index]);
   mode_ui_izm_card(i,name,iz,i==focus,completed,0);
  } else {
   const char *name=MODE_TABS[tab].levels[index];
   /* v191：砸罐子用 VASE_LEVELS[].label，不用 td_mode_levels.h 的占位名。 */
   if(tab==1) name=vase_label(index,name);
   mode_ui_card(i,name,icon,survival,i==focus,completed,0);
  }
 }
 mode_ui_footer(page,pages());
 if(toast>0){ui_panel(270,196,420,128,RGBA8(18,26,16,248),RGBA8(255,226,90,255));ui_text_center(480,220,3,RGBA8(255,226,90,255),"暂未开放");snprintf(b,sizeof(b),"%s",toast_sub);ui_text_center(480,270,2,RGBA8(240,240,218,255),b);}
 /* v194：断点续玩确认面板，画在页脚与 toast 之上，保证是最上层。 */
 if(ckpt_pending>=0){
  ui_panel(240,168,480,208,RGBA8(18,26,16,250),RGBA8(255,226,90,255));
  ui_text_center(480,194,3,RGBA8(255,226,90,255),"发现上次生存进度");
  snprintf(b,sizeof(b),"第 %d 波 · 第 %d 轮",ckpt_wave,ckpt_loop+1);
  ui_text_center(480,238,2,RGBA8(240,240,218,255),b);
  ui_text_center(480,268,2,RGBA8(188,188,166,255),"继续会保留上次的阵形、阳光和波次");
  ui_panel(265,300,195,44,RGBA8(46,78,36,255),RGBA8(140,200,110,255));
  ui_text_center(362,311,2,RGBA8(240,255,220,255),"X  继续上次");
  ui_panel(500,300,195,44,RGBA8(70,52,30,255),RGBA8(210,170,100,255));
  ui_text_center(597,311,2,RGBA8(255,238,205,255),"△  重新开始");
  ui_text_center(480,352,2,RGBA8(170,170,150,255),"O / 点空白处取消");
 }
}
