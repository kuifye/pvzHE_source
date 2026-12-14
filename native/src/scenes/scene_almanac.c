#include "asset_path.h"
#include "asset_diagnostics.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vita2d.h>
#include "app.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "almanac_progress.h"
#include "almanac_zombie_thumbs.h"
#include "plant_sprite.h"
#include "zombie_sprite.h"
#include "png_sprite_cache.h"
#include "shared_texture.h"
#include "orig/td_plant.h"
#include "orig/td_zombie.h"
#include "orig/td_award_descriptions.h"
#include "gameplay/plant_element.h"
#include "orig/td_plant_intros.h"   /* v145：351 株植物的原作图鉴介绍 */
#include "orig/td_almanac_zombies.h"
#include "almanac_layout.h"   /* v116：植物图鉴右侧版面的四个微调量 */
#include "pvz_nav_button.h"   /* v271：目录页两个入口按钮，复用主菜单商店那套 UI 框 */
#define SX 1.2f
#define SY (544.0f/600.0f)
#define PLANT_PAGE 48
#define ZOMBIE_PAGE 25
/* v271：目录页「查看植物 / 查看僵尸」两个按钮。
 * 框线对齐背景 index_user.png 的两个展示窗（棕框 140..470、蓝框 488..818，
 * 底边 376），按钮居中压在各自窗下：305/653 是窗中心，110x40 是 navigation_button
 * 那套按钮的通行尺寸（pick / 禅境花园 / 商店都是这个）。
 * v273：y 从 388（窗底 +12）再上移 70 到 318，按钮压进展示窗下部；
 * 318..358 与立绘底（植物 294 / 僵尸封面 183）之间仍留得住空隙。 */
#define ALM_IDX_BTN_W 110.0f
#define ALM_IDX_BTN_H 40.0f
#define ALM_IDX_BTN_Y 318.0f
#define ALM_IDX_PLANT_BTN_X 250.0f   /* 305 - 110/2 */
#define ALM_IDX_ZOMBIE_BTN_X 598.0f  /* 653 - 110/2 */
static vita2d_texture *bg[3],*plant_panel,*zombie_panel,*ground,*window,*close_button,*index_button;
/* v272：格子卡框（PacketNormal.png）与卡面图集原先都在「第一次真的画到卡」
 * 那一刻才解码 —— 也就是点进植物图鉴列表的那一帧，玩家看到的就是卡一下。
 * 现在统一挪到 almanac_enter()：贴图提到文件级，图集走 render_plant_card_prewarm()。 */
static vita2d_texture *grid_card,*zombie_thumbs;
_Static_assert(ALM_THUMB_COUNT==TD_ZOMBIE_DEF_COUNT,"stale almanac zombie thumbnails");
static int view,focus,offset,index_focus;
/* v140：僵尸正文分页（原作这一段是 ScrollContainer，本作改成点卡面翻页） */
static int zpage,zpage_focus=-1;
static float elapsed;
static void tex(vita2d_texture *t,float x,float y,float w,float h){if(t)vita2d_draw_texture_scale(t,x,y,w/vita2d_texture_get_width(t),h/vita2d_texture_get_height(t));}
/* v145：植物介绍改用原作文案表（351 株，来自 pck 的 Packet.describe），
 * 之前只有手写的 204 条，其余 150 株点开是空白。 */
static const char *plant_desc(const char *s){
 const char *d=plant_intro_desc(s);
 if(d)return d;
 for(unsigned i=0;i<sizeof(AWARD_DESCRIPTIONS)/sizeof(AWARD_DESCRIPTIONS[0]);i++)if(!strcmp(s,AWARD_DESCRIPTIONS[i].name))return AWARD_DESCRIPTIONS[i].description;
 return NULL;}
/* 卡面底部那条费用：原作图鉴的格子卡和选卡界面一样是 PacketNormal，
 * 底栏（源图 y110~133 / 140）是奶油色数字位，右侧那颗阳光从 x66 开始。
 * 换算到 50x62 的卡：数字顶边 y+49、可用宽度 x+3 ~ x+32。
 * 1500 这种 4 位数按 27px 上限缩字号，别压到阳光图标上。 */
static void draw_grid_cost(int cost,float x,float y){
 char b[8];float px=1.2f,tw;
 snprintf(b,sizeof(b),"%d",cost);
 tw=text_width(b,px);
 if(tw>27.0f)px*=27.0f/tw;
 draw_text(x+3,y+49.0f+(8.4f-px*7.0f)*0.5f,px,RGBA8(30,25,15,255),b);
}
static void wrapped(const char *s,float x,float y,float width){char line[256];int n=0,row=0;const unsigned char *p=(const unsigned char*)s;if(!p)return;while(*p && row<6){int len=*p<128?1:*p<224?2:*p<240?3:4;if(*p=='\n'){line[n]=0;draw_text(x,y+row++*17,1.7f,RGBA8(40,50,90,255),line);n=0;p++;continue;}if(n+len>240)break;memcpy(line+n,p,len);n+=len;line[n]=0;p+=len;if(text_width(line,1.7f)>width){n-=len;line[n]=0;draw_text(x,y+row++*17,1.7f,RGBA8(40,50,90,255),line);memmove(line,p-len,len);n=len;}}if(n && row<6){line[n]=0;draw_text(x,y+row*17,1.7f,RGBA8(40,50,90,255),line);}}
/* 图鉴正文逐行遍历：'\n' 分段、超宽自动折行。draw=0 只数总行数（算页数用），
 * draw=1 只画 [first, first+count) 这几行。数行和画行共用同一套折行逻辑，
 * 否则「量出来 2 页、画出来 3 页」这种错位修不完。返回**总行数**。
 * 原作正文行长度差很多（「血量：800」到「特点：①②③…」），所以行数由内容决定。 */
/* Cache wrapping per description/book. Measuring every prefix of every line
 * three times each frame was quadratic work in the detail panel. */
typedef struct {const char *text;float width,scale;unsigned stamp;int count,capacity;char (*line)[256];} BlockLayout;
static BlockLayout blocks[2];static unsigned block_stamp;
static int block_append(BlockLayout *layout,const char *line){
 if(layout->count==layout->capacity){
  int capacity=layout->capacity?layout->capacity*2:16;
  void *next=realloc(layout->line,(size_t)capacity*sizeof(*layout->line));
  if(!next){layout->text=NULL;layout->count=0;return 0;}
  layout->line=next;layout->capacity=capacity;
 }
 strcpy(layout->line[layout->count++],line);return 1;
}

static int block_walk(const char *s,float x,float y,float width,int first,int count,float px,float lh,unsigned int color,int draw){
 if(!s)return 0;
 BlockLayout *layout=NULL;
 for(int i=0;i<2;i++)if(blocks[i].text==s&&blocks[i].width==width&&blocks[i].scale==px)layout=&blocks[i];
 if(!layout){
  layout=&blocks[blocks[0].stamp<=blocks[1].stamp?0:1];
  layout->text=s;layout->width=width;layout->scale=px;layout->count=0;
  char line[256];int n=0;const unsigned char *p=(const unsigned char*)s;
  while(*p){
   int len=*p<128?1:*p<224?2:*p<240?3:4;
   if(*p=='\n'){
    if(n){line[n]=0;if(!block_append(layout,line))return 0;}
    n=0;p++;continue;
   }
   if(n+len>250){line[n]=0;if(!block_append(layout,line))return 0;n=0;continue;}
   memcpy(line+n,p,len);n+=len;line[n]=0;p+=len;
   if(text_width(line,px)>width){
    n-=len;line[n]=0;if(!block_append(layout,line))return 0;
    memmove(line,p-len,len);n=len;
   }
  }
  if(n){line[n]=0;if(!block_append(layout,line))return 0;}
 }
 layout->stamp=++block_stamp;
 if(draw)for(int row=first;row<layout->count&&row<first+count;row++)
  if(row>=0)draw_text(x,y+(float)(row-first)*lh,px,color,layout->line[row]);
 return layout->count;
}

static int zcount(void){return (int)(sizeof(ALMANAC_ZOMBIES)/sizeof(ALMANAC_ZOMBIES[0]));}
static int zombie_visible[sizeof(ALMANAC_ZOMBIES) / sizeof(ALMANAC_ZOMBIES[0])];
static int zombie_visible_count;
static int plant_visible[TD_PLANT_COUNT], plant_visible_count;

static const AlmanacZombieInfo *zombie_at(int index) {
    return index >= 0 && index < zombie_visible_count ? &ALMANAC_ZOMBIES[zombie_visible[index]] : NULL;
}
static int zdef(int index) {
    const AlmanacZombieInfo *z = zombie_at(index);
    return z ? (int)(td_zombie_find(z->name) - TD_ZOMBIE_DEFS) : -1;
}
/* v152：图鉴详情立绘高 = min(142, 素材原生像素高)。
 *
 * 142 是版面上限（窗口 155.7 的 91%），但小鬼 / 方块 / 摇旗这批素材本体只有
 * 76~105px，硬按 142 画就是 1.3~1.7 倍插值 —— 用户报的「图鉴里小鬼统一糊」
 * 就是这个。取 min 之后这些行按原生像素画，像素 1:1，一点都不放大的代价是
 * 比原来小一圈；ref_h 已经被 1.2 倍余量重烘到 >=142 的行完全不受影响。 */
static float alm_zombie_art_h(int zd){float r=zombie_sprite_ref_h(zd);if(r<=0.0f||r>ALM_ZOMBIE_ART_HEIGHT)return ALM_ZOMBIE_ART_HEIGHT;return r;}
static int total(void){return view==1?plant_visible_count:zombie_visible_count;}
static int size(void){return view==1?PLANT_PAGE:ZOMBIE_PAGE;}
static int columns(void){return view==1?8:5;}
/* v217：植物页按「关卡获得顺序」排列，紫卡（戴夫商店 9 张升级植物）压到最末。
 * 之前直接吃 TD_PLANTS 的数据表原序 —— 那是生成器的顺序，和玩家实际
 * 拿到卡的先后没关系。rank 只查静态奖励表、与存档进度无关，排一次缓存即可。
 *
 * v272：原来插入排序在**每次比较**里各调一次 app_plant_unlock_rank()，而那个
 * 函数内部是「168 个主线关 × 整张奖励表」的双层 strcmp 扫描 —— 一次调用就是
 * 上万次字符串比较。351 株按最坏情况排下来要几十万次 rank 调用，等于进图鉴
 * 时（以及第一次 plant_at）白烧几百毫秒，正是「进植物图鉴卡一下」的一大半。
 * 改成先把 351 个 rank 算一遍缓存起来，排序里只比整数：结果逐项不变，
 * 开销从 O(n²) 次查表降到 n 次。 */
static int alm_order[TD_PLANT_COUNT];
static int alm_rank[TD_PLANT_COUNT];
static int alm_order_ready;
static void ensure_alm_order(void){
 int i,j;
 if(alm_order_ready)return;
 alm_order_ready=1;
 for(i=0;i<TD_PLANT_COUNT;i++){
  alm_order[i]=i;
  alm_rank[i]=app_plant_unlock_rank(TD_PLANTS[i].saveName);
 }
 for(i=1;i<TD_PLANT_COUNT;i++){
  int key=alm_order[i];
  int kr=alm_rank[key];
  for(j=i-1;j>=0 && alm_rank[alm_order[j]]>kr;--j)
   alm_order[j+1]=alm_order[j];
  alm_order[j+1]=key;
 }
}
static const TowerDefensePlantRow *plant_at(int index) {
    return &TD_PLANTS[plant_visible[index]];
}

static int known(int index) {
    return index >= 0 && index < total();
}

static void set_view(int v) {
    view = v;
    offset = focus = 0;
    zpage = 0;
    zpage_focus = -1;
    if (v == 1) {
        ensure_alm_order();
        plant_visible_count = 0;
        for (int i = 0; i < TD_PLANT_COUNT; ++i) {
            int index = alm_order[i];
            if (app_plant_unlocked(TD_PLANTS[index].saveName))
                plant_visible[plant_visible_count++] = index;
        }
    } else if (v == 2) {
        zombie_visible_count = 0;
        for (int i = 0; i < zcount(); ++i)
            if (almanac_zombie_seen(ALMANAC_ZOMBIES[i].name))
                zombie_visible[zombie_visible_count++] = i;
    }
}
/* Synchronous UI resources have terminal per-visit states. NULL after a
 * failed load must not turn into a new read/decode attempt every frame. */
typedef enum {ALM_UNREQUESTED,ALM_LOADED,ALM_FAILED} AlmanacLoadState;
typedef struct {vita2d_texture **texture;const char *path;AlmanacLoadState state;} AlmanacResource;
enum {ALM_INDEX_BG,ALM_PLANT_BG,ALM_ZOMBIE_BG,ALM_PLANT_PANEL,ALM_ZOMBIE_PANEL,ALM_GROUND,ALM_WINDOW,ALM_CLOSE,ALM_INDEX_BUTTON,ALM_GRID_CARD,ALM_ZOMBIE_THUMBS,ALM_RESOURCE_COUNT};
static AlmanacResource alm_resources[ALM_RESOURCE_COUNT]={
 {&bg[0],"app0:assets/game/almanac/index_user.png",ALM_UNREQUESTED},
 {&bg[1],"app0:assets/game/almanac/plants_user.png",ALM_UNREQUESTED},
 {&bg[2],"app0:assets/game/almanac/zombies_user.png",ALM_UNREQUESTED},
 {&plant_panel,"app0:assets/game/almanac/plant_card.png",ALM_UNREQUESTED},
 {&zombie_panel,"app0:assets/game/almanac/zombie_card.png",ALM_UNREQUESTED},
 {&ground,"app0:assets/game/almanac/ground.png",ALM_UNREQUESTED},
 {&window,"app0:assets/game/almanac/zombie_window.png",ALM_UNREQUESTED},
 {&close_button,"app0:assets/game/almanac/close_button.png",ALM_UNREQUESTED},
 {&index_button,"app0:assets/game/almanac/index_button.png",ALM_UNREQUESTED},
 {&grid_card,"app0:assets/game/pick/PacketNormal.png",ALM_UNREQUESTED},
 {&zombie_thumbs,"app0:assets/game/almanac/zombie_thumbs.png",ALM_UNREQUESTED}
};
static int cards_ready;
static int almanac_load_once(int resource){
 AlmanacResource *r=&alm_resources[resource];
 if(r->state!=ALM_UNREQUESTED)return 0;
 *r->texture = resource == ALM_GRID_CARD
     ? shared_texture_acquire(r->path, SHARED_TEXTURE_COLOR) : asset_load_png(r->path);
 r->state=*r->texture?ALM_LOADED:ALM_FAILED;
 return 1;
}
/* One synchronous attempt per update is scheduling, not a frame-time bound. */
static void almanac_load_next(void){
 if(almanac_load_once(view))return;
 if(almanac_load_once(ALM_CLOSE))return;
 if(!view)return;
 if(almanac_load_once(ALM_INDEX_BUTTON))return;
 /* Both detail pages draw this grass; direct zombie entry must load it. */
 if(almanac_load_once(ALM_GROUND))return;
 if(view==1){
  if(almanac_load_once(ALM_PLANT_PANEL))return;
  if(almanac_load_once(ALM_GRID_CARD))return;
  if(!cards_ready){render_plant_card_prewarm();cards_ready=1;return;}
 }else{
  if(almanac_load_once(ALM_ZOMBIE_PANEL))return;
  if(almanac_load_once(ALM_WINDOW))return;
  if(almanac_load_once(ALM_ZOMBIE_THUMBS))return;
 }
}
/* v367：主循环不再调用它 —— 图鉴壳已在启动阶段解进 RAM
 * （ui_shell_cache.c 的 ALMANAC 组）。保留它是「清单装不下」时的退路。 */
int almanac_prewarm_shell(void) {
    static const int order[] = {ALM_INDEX_BG, ALM_CLOSE, ALM_PLANT_BG, ALM_ZOMBIE_BG,
        ALM_INDEX_BUTTON, ALM_GROUND, ALM_PLANT_PANEL, ALM_ZOMBIE_PANEL, ALM_WINDOW,
        ALM_GRID_CARD};
    for (unsigned i = 0; i < sizeof(order) / sizeof(order[0]); ++i)
        if (almanac_load_once(order[i])) return 1;
    return 0;
}

void almanac_enter(void) {
    asset_diag_almanac(1);
    elapsed = 0;
    index_focus = 0;
    set_view(0);
    /* Retry failed menu preloads when the player opens the book. */
    for (int i = 0; i < ALM_ZOMBIE_THUMBS; ++i)
        if (alm_resources[i].state == ALM_FAILED) alm_resources[i].state = ALM_UNREQUESTED;
    almanac_load_next();
}
void almanac_texture_stats(AssetMenuTextureStats *out){
 if(!out)return;
 memset(out,0,sizeof(*out));
 for(int i=0;i<ALM_RESOURCE_COUNT;i++)
  asset_texture_stats_add(out,*alm_resources[i].texture);
}
void almanac_release_shell(void) {
    int waited = 0;
    for (int i = 0; i < ALM_ZOMBIE_THUMBS; ++i) {
        AlmanacResource *r = &alm_resources[i];
        if (*r->texture) {
            if (!waited) {
                vita2d_wait_rendering_done();
                waited = 1;
            }
            if (i == ALM_GRID_CARD) shared_texture_release(r->texture);
            else {
                vita2d_free_texture(*r->texture);
                *r->texture = NULL;
            }
        }
        r->state = ALM_UNREQUESTED;
    }
}

void almanac_leave(void) {
    if (zombie_thumbs) {
        vita2d_wait_rendering_done();
        vita2d_free_texture(zombie_thumbs);
        zombie_thumbs = NULL;
    }
    alm_resources[ALM_ZOMBIE_THUMBS].state = ALM_UNREQUESTED;
    cards_ready = 0;
    asset_diag_almanac(0);
}
static void page_move(int delta){int n=total(),step=size();if(n<=0)return;int next=offset+delta*step;if(next<0)next=0;if(next>=n)next=((n-1)/step)*step;offset=next;focus=offset;}
void almanac_update(float dt){almanac_load_next();elapsed+=dt;if(inp.pressed&SCE_CTRL_CIRCLE){if(view)set_view(0);else app_goto(SCENE_MENU);return;}
 if(inp.tap && ui_hit_rect(inp.tap_x,inp.tap_y,810,505,125,35)){app_goto(SCENE_MENU);return;}
 if(!view){if(input_repeat(SCE_CTRL_LEFT)||input_repeat(SCE_CTRL_RIGHT))index_focus=!index_focus;if(inp.pressed&SCE_CTRL_CROSS){set_view(index_focus?2:1);return;}
  /* v271：两个入口按钮自己的热区（v273 起按钮在 318..358，落在旧「点图框
   * 任意处」判定的 y<390 之内，但按钮必须先判，否则点按钮会被图框抢走）。 */
  if(inp.tap){
   if(ui_hit_rect(inp.tap_x,inp.tap_y,ALM_IDX_PLANT_BTN_X,ALM_IDX_BTN_Y,ALM_IDX_BTN_W,ALM_IDX_BTN_H)){set_view(1);return;}
   if(ui_hit_rect(inp.tap_x,inp.tap_y,ALM_IDX_ZOMBIE_BTN_X,ALM_IDX_BTN_Y,ALM_IDX_BTN_W,ALM_IDX_BTN_H)){set_view(2);return;}
  }
  if(inp.tap && inp.tap_y>=155 && inp.tap_y<390){if(inp.tap_x>=28 && inp.tap_x<474)set_view(1);else if(inp.tap_x>=486 && inp.tap_x<935)set_view(2);}return;}
 if(inp.tap && ui_hit_rect(inp.tap_x,inp.tap_y,25,505,210,35)){set_view(0);return;}
 /* v140：僵尸正文超出卡面时翻页（原作这段是可滚动的 ScrollContainer）。
  * 只认右侧卡片区 y>=300 的点击，免得和左上的格子/底下的翻页条打架。 */
 if(view==2 && total()>0 && inp.tap && inp.tap_x>=551 && inp.tap_y>=ALM_ZOMBIE_TAP_TOP && inp.tap_y<500){zpage++;return;}
 if(input_repeat(SCE_CTRL_LTRIGGER)){page_move(-1);return;}if(input_repeat(SCE_CTRL_RTRIGGER)){page_move(1);return;}
 int col=columns(),n=total(),relative=focus-offset;if(!n)return;if(input_repeat(SCE_CTRL_LEFT))relative--;if(input_repeat(SCE_CTRL_RIGHT))relative++;if(input_repeat(SCE_CTRL_UP))relative-=col;if(input_repeat(SCE_CTRL_DOWN))relative+=col;if(relative<0)relative=0;if(relative>=size())relative=size()-1;if(offset+relative>=n)relative=n-offset-1;focus=offset+relative;
 if(inp.tap){float gx=32,gy=83,dx=view==1?62.4f:102.0f,dy=view==1?70.7f:72.5f;for(int i=0;i<size() && offset+i<n;i++){float x=gx+(i%col)*dx,y=gy+(i/col)*dy;if(ui_hit_rect(inp.tap_x,inp.tap_y,x,y,view==1?56:91,view==1?63:67)){focus=offset+i;return;}}if(ui_hit_rect(inp.tap_x,inp.tap_y,300,505,70,35)){page_move(-1);return;}if(ui_hit_rect(inp.tap_x,inp.tap_y,460,505,70,35)){page_move(1);return;}}
}
void almanac_draw(void){int n=total(),step=size(),col=columns();char buf[80];asset_diag_focus(view,view==2?zdef(focus):-1);tex(bg[view],0,0,960,544);
 if(!view){
  draw_text_center(480,29,3.3f,RGBA8(220,220,220,255),"植物大战僵尸图鉴");
  plant_sprite_draw("PlantSunFlower",307,294,69,elapsed,0,0);
  /* v273：僵尸封面（右侧蓝窗里的那只领带僵尸）单独上移 15（198 → 183）。 */
  const TowerDefenseZombieDef *z=td_zombie_find("ZombieNormal");if(z){zombie_sprite_set_preview(0,ZVS_TAG_ALMANAC_COVER);draw_zombie_sprite((int)(z-TD_ZOMBIE_DEFS),655,183,125,ZS_WALK,0,elapsed,1,1,0,0,0);zombie_sprite_set_entity(NULL,-1,0);}
  /* v271：原来这里是一条 330x3 的黄色选中下划线（index_focus 指示），现已去掉；
   * 入口改成两幅图下面的按钮，选中态由按钮自身的明暗表示（focused）。 */
  pvz_nav_button(ALM_IDX_PLANT_BTN_X,ALM_IDX_BTN_Y,ALM_IDX_BTN_W,ALM_IDX_BTN_H,"查看植物",index_focus==0);
  pvz_nav_button(ALM_IDX_ZOMBIE_BTN_X,ALM_IDX_BTN_Y,ALM_IDX_BTN_W,ALM_IDX_BTN_H,"查看僵尸",index_focus==1);
 }else{
  draw_text_center(480,27,3.0f,view==1?RGBA8(213,159,43,255):RGBA8(0,196,0,255),view==1?"植物图鉴":"僵尸图鉴");
  for(int i=0;i<step && offset+i<n;i++){int j=offset+i;float x=32+(i%col)*(view==1?62.4f:102.0f),y=83+(i/col)*(view==1?70.7f:72.5f);if(view==1){if(cards_ready && known(j)){tex(grid_card,x,y,50,62);draw_original_plant_card_rect(plant_at(j)->saveName,x+3,y+5,44,44);draw_grid_cost(plant_at(j)->cost,x,y);}}else{tex(window,x,y,89,68);int zd=zdef(j);if(zd>=0){if(zombie_thumbs && zd<ALM_THUMB_COUNT)vita2d_draw_texture_part(zombie_thumbs,x+4,y+2,(zd%ALM_THUMB_COLS)*ALM_THUMB_W,(zd/ALM_THUMB_COLS)*ALM_THUMB_H,ALM_THUMB_W,ALM_THUMB_H);}}if(j==focus)vita2d_draw_rectangle(x,y,view==1?50:89,2,RGBA8(255,226,90,255));}
  /* v116：草地只在植物图鉴里上移 15（僵尸图鉴保持 98）；右侧植物待机立绘
   * 上移 50 并缩小 20%，让它完整落进 plant_card.png 的透明展示窗口。
   * 僵尸立绘是另一套几何（顶边 100、高 170），不动。详见 almanac_layout.h。 */
  tex(ground,625,view==1?ALM_PLANT_GROUND_Y:98.0f,240,182);
  if(known(focus)){if(view==1)plant_sprite_draw(plant_at(focus)->saveName,745,ALM_PLANT_ART_BOTTOM,ALM_PLANT_ART_HEIGHT,elapsed,0,0);else{int zd=zdef(focus);if(zd>=0){float ah=alm_zombie_art_h(zd);zombie_sprite_set_preview(0,ZVS_TAG_ALMANAC_DETAIL);draw_zombie_sprite(zd,ALM_ZOMBIE_ART_CX,ALM_ZOMBIE_ART_BOTTOM-ah,ah,ZS_WALK,0,elapsed,1,1,0,0,0);zombie_sprite_set_entity(NULL,-1,0);}}}
  tex(view==1?plant_panel:zombie_panel,551,70,389,view==1?439:450);
  if(known(focus)){
   if(view==1){
    const TowerDefensePlantRow *p=plant_at(focus);
    draw_text_center(740,ALM_PLANT_NAME_Y,2.4f,RGBA8(255,220,100,255),p->cnName);
    wrapped(plant_desc(p->saveName),582,282,306);
    int fire=plant_is_fire_element(p->saveName);
    int ice=plant_is_ice_element(p->saveName);
    if(fire)draw_text(582,405,1.7f,RGBA8(126,42,23,255),"火焰类  免疫寒雾结冰与莲叶灼烧");
    if(ice)draw_text(582,fire?427:405,1.7f,RGBA8(32,66,132,255),"寒冰类  免疫寒雾结冰");
    snprintf(buf,sizeof(buf),"阳光：%d   冷却：%.1f 秒",p->cost,p->packetCooldown);
    draw_text(582,470,1.7f,RGBA8(40,50,90,255),buf);
   }
   else{
    /* v140：僵尸条目 = 名字 + 一句话简介 + 原作图鉴正文（血量/佩戴/类型/
     * 速度/特点/弱点…）。名字放到原作 NameLabel 的位置（卡面中段的平板色块），
     * 简介与正文都进羊皮纸；正文放不下就翻页，页码画在名字右侧。
     * 版面数值的来历见 almanac_layout.h（InformationPanelZombie.tscn）。 */
    const AlmanacZombieInfo *info=zombie_at(focus);
    if(zpage_focus!=focus){zpage_focus=focus;zpage=0;}
    draw_text_center(740,ALM_ZOMBIE_NAME_Y,2.4f,RGBA8(255,220,100,255),info->title);
    int drows=block_walk(info->description,0,0,ALM_ZOMBIE_TEXT_W,0,0,
                         ALM_ZOMBIE_DESC_SCALE,ALM_ZOMBIE_DESC_LH,0,0);
    if(drows>ALM_ZOMBIE_DESC_ROWS)drows=ALM_ZOMBIE_DESC_ROWS;
    if(drows<1)drows=1;
    float by=ALM_ZOMBIE_DESC_Y+(float)drows*ALM_ZOMBIE_DESC_LH;
    if(by<ALM_ZOMBIE_BOOK_FIRST)by=ALM_ZOMBIE_BOOK_FIRST;
    /* 末行字形高度也算进去，否则最后一行会探到纸外的木框上 */
    int maxr=(int)((ALM_ZOMBIE_BOOK_BOTTOM-ALM_ZOMBIE_BOOK_SCALE*7.0f-by)/ALM_ZOMBIE_BOOK_LH)+1;
    if(maxr<1)maxr=1;
    block_walk(info->description,ALM_ZOMBIE_TEXT_X,ALM_ZOMBIE_DESC_Y,ALM_ZOMBIE_TEXT_W,
               0,ALM_ZOMBIE_DESC_ROWS,ALM_ZOMBIE_DESC_SCALE,ALM_ZOMBIE_DESC_LH,
               RGBA8(40,50,90,255),1);
    int total=block_walk(info->handbook,0,0,ALM_ZOMBIE_TEXT_W,0,0,
                         ALM_ZOMBIE_BOOK_SCALE,ALM_ZOMBIE_BOOK_LH,0,0);
    int pages=(total+maxr-1)/maxr;if(pages<1)pages=1;
    if(zpage>=pages)zpage=0;
    block_walk(info->handbook,ALM_ZOMBIE_TEXT_X,by,ALM_ZOMBIE_TEXT_W,zpage*maxr,maxr,
               ALM_ZOMBIE_BOOK_SCALE,ALM_ZOMBIE_BOOK_LH,RGBA8(143,67,27,255),1);
    if(pages>1){snprintf(buf,sizeof(buf),"%d/%d",zpage+1,pages);
     draw_text_right(ALM_ZOMBIE_TEXT_X+ALM_ZOMBIE_TEXT_W,ALM_ZOMBIE_PAGE_Y,1.4f,
                     RGBA8(205,205,232,255),buf);}
   }
  }else draw_text_center(740,285,2.2f,RGBA8(40,50,90,255),view==1?"尚未解锁":"尚未发现");
  tex(index_button,32,510,197,24);draw_text_center(130,514,1.7f,RGBA8(42,42,90,255),"返回目录");snprintf(buf,sizeof(buf),"%d / %d",n?offset/step+1:0,(n+step-1)/step);draw_text_center(415,514,1.7f,RGBA8(42,42,90,255),buf);draw_text_center(330,514,1.7f,RGBA8(42,42,90,255),"< L");draw_text_center(495,514,1.7f,RGBA8(42,42,90,255),"R >");
 }
 tex(close_button,811,510,107,24);draw_text_center(860,514,1.7f,RGBA8(42,42,90,255),"关闭");
}
