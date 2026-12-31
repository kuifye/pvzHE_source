#include "asset_path.h"
/* 商品数据沿用原作 WWM 与 PVZ-XPLAT 两份货架；视觉层为夜景戴夫商店
 * （原版 Store_* 素材 + CrazyDave 待机动画半身像）。
 * 卡槽 / 叉子 / 自动收集已接入；杂交版第 2 页之后的 Packet 仍只作展示。
 * v195：杂交版 13 页之后接上原版 4 页货架（△ 一键跳转），
 *       9 张紫卡改为只能在这里买 —— 见 app.c 的 PLANT_SHOP_ONLY[]。
 * v222：植物商品一律画成**完整种子卡**（卡框 + 卡面 + 阳光费用），与选卡界面
 *       scene_pick.c 的 41x57 卡同款。之前只画 45x45 的卡面，看着就是一张裸
 *       立绘，玩家认不出那是卡。
 * v236：原版第 2 页「模仿者」(变身茄子) 的购买状态直接决定选卡界面能不能用
 *       灰卡；商品本身沿用 v195 数据表，未新增第二处购买入口。
 * v254：PREV/NEXT 红色翻页灯贴到车尾两侧尾灯；删顶部「1/5 + △」提示；
 *       主菜单三字放大 20% 加黑描边并左上移 (6,5)；戴夫左移 8px、待机慢 10%；
 *       选中商品时用 1-5 传送带关同款风气泡说出该商品描述，并换成说话动画。
 * v258：删右下角商品名与左下角卡槽数；右上角加「禅境花园」按钮（沿用禅境
 *       花园右下角 navigation_button.png 那套）；购买确认改用游戏自带的
 *       pause_panel.png 墓碑面板 + 同款导航按钮，并浮到最上层。
 * v275：货位级强制隐藏 —— 阳光叉 / 自动收集金币不上架，自动收集阳光要主线
 *       通关后才出现，冰炬魅惑菇交给冒险模式 2-11；数据表与存档 key 不变，
 *       绘制 / 焦点 / 触摸 / 购买四条链路一起摘掉，见 item_hidden()。
 * v260：货架页序改成「原版 4 页在前、杂交版 13 页在后」，page 从此是**显示页**，
 *       杂交数据表一律走 hpage()；售罄商品整格降饱和变灰，价格牌上压一枚
 *       禅境花园同款字体的黑描边红字「售罄」；选中商品不再画黄色横线，改成
 *       同一份绘制再画一遍 + 加法混合灰阶 tint（v260 沿用铲植物 1.5x 口径，v279 调轻）；
 *       车牌「主菜单」改用 pvz_fzjz.ttf；戴夫动画再慢 50%，并对半身像与说话
 *       clip 页开启线性纹理过滤消锯齿。
 * v276：车牌「主菜单」改「返回」；沿用 v260 已接好的 FZJZ 字体（与右上角
 *       「禅境花园」同款），字号 20 再放大 30% => 26，字色改蓝
 *       RGB(98,153,235)；动作不再固定回主菜单，改走 app_shop_back() 通配
 *       回到进入商店前的界面（记账 / 软返回见 app.c）。
 * v279：选中高光调轻 —— SHOP_HI_TINT 由 128 降到 32（叠加 50% -> 12.5%），
 *       商品图不再被冲白；机制仍是「同一份绘制 + 加法混合」，别改回 128。
 * v280：车牌「返回」二字右移 1px、下移 6px（中心 505,469 -> 506,475），
 *       在车牌上垂直居中；车牌底图与触摸热区仍固定 (448,438,126,73) 不动。 */
#include <stdio.h>
#include <string.h>
#include <vita2d.h>
#include <psp2/kernel/processmgr.h>
#include "app.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "shop_rules.h"
#include "shop_icon_atlas.h"
#include "plant_card_art.h"
#include "orig/td_plant.h"       /* v222：植物卡上要画阳光费用 */
#include "texture_retire.h"
#include "texture_memory.h"
#include "shared_texture.h"
#include "dave_clips.h"
#include "dave_sprite.h"
#include "audio_sfx.h"
#include "dave_shop_clips.h"        /* v254：说话动画（与 1-5 教程同款烘好的 clip） */
#include "png_sprite_cache.h"  /* v254：按页取帧 / 气泡贴图 */
#include "shop_dialogue.h"     /* v254：商品描述与原作戴夫台词 */
#include "pvz_nav_button.h"    /* v258：禅境花园右下角同款导航按钮 */
#include "sprite_desaturate.h" /* v260：售罄商品降饱和灰化 */

#define SC 0.75f
#define OY 2.0f
#define CAR_X (425.0f*SC)
#define CAR_Y (183.0f*SC+OY)
/* 戴夫说话和待机共用已配准的分页动画。 */
#define DAVE_X (-8.0f)      /* v254：整体左移 8px */
#define DAVE_Y 85.0f
#define DAVE_FH 546
#define DAVE_FRAMES 21
#define DAVE_FPS 8.64f      /* v260：v254 的 17.28 再慢 50%（19.2*0.9*0.5） */
/* v260：说话 clip 也要慢 50%，但 talk_age 同时还驱动气泡 pop 的时间曲线，
 * 所以只在算帧号 / 循环次数时乘这个系数，talk_age 本身仍按真实时间走。 */
#define DAVE_TALK_SLOW 0.5f
/* v279：选中商品的高光 = 同一份绘制再画一遍 + 加法混合 + 灰阶 tint。
 * 叠加量 = 源色 * tint/255：v260 的 128 约 50%（1.5x 亮度，本是为
 * battle_render.c 铲植物 SHOVEL_HI_LEVEL 128 设计的），用在商店整格会把
 * 浅色卡框与卡面冲到纯白、商品图看不清。这里按用户要求降到 32 约 12.5%
 * （1.125x），只是「稍微亮一点点」。别为对齐铲植物口径改回 128。 */
#define SHOP_HI_TINT RGBA8(32,32,32,255)
#define DAVE_SCALE 1.2f
/* v254：PREV / NEXT 两张红色翻页灯按用户给的左上顶点与宽高贴到车尾两侧尾灯。 */
#define PREV_BTN_X 367.0f
#define PREV_BTN_Y 355.0f
#define PREV_BTN_W 78.0f
#define PREV_BTN_H 60.0f
#define NEXT_BTN_X 645.0f
#define NEXT_BTN_Y 353.0f
#define NEXT_BTN_W 111.0f
#define NEXT_BTN_H 69.0f
/* v255：气泡素材左右镜像，整块（气泡 + 文字）按用户给的增量右下移 (199,62)；
 * v256：再整体上移 35px，盒左上角 (30,2) -> (229,29)。镜像后尾巴在右侧，
 * 字体放大版向左扩宽44px，右边和尾巴尖保持不动。
 * 教程 1-5 仍用 dave_clips.h 的 DAVE_BUBBLE_FILE（未镜像）。 */
#define TALK_BUBBLE_X   30.0f
#define TALK_BUBBLE_Y   2.0f
#define TALK_BUBBLE_DX  155.0f   /* widen leftwards, keeping the tail tip at Dave's head */
#define TALK_BUBBLE_DY  27.0f   /* v256：原 62 - 35，整体上移 35px */
#define TALK_BUBBLE_W   294.0f
#define TALK_BUBBLE_H   112.0f
#define TALK_PAD_X      20.0f
#define TALK_TEXT_PX    1.9f    /* +19%; proportional width keeps UTF-8 wrap capacity */
#define TALK_LINE_H     21.4f   /* four lines still fit the original bubble body */
#define TALK_MAX_LINES  4
#define TALK_POP_TIME   0.5f
#define TALK_LOOPS      2
/* v258：右上角「禅境花园」按钮。与禅境花园右下角「商店 / 主菜单」同一套
 * navigation_button.png + pvz_fzjz.ttf，尺寸也照抄 110x40。招牌占
 * x289..670 / y2..95，金币 HUD 在屏幕底部，右上角这块是空的。 */
#define ZEN_BTN_X      820.0f
#define ZEN_BTN_Y       24.0f
#define ZEN_BTN_W      110.0f
#define ZEN_BTN_H       40.0f
/* v276：车牌「返回」二字。字体沿用 v260 已经接上的 pvz_fzjz.ttf（与右上角
 * 「禅境花园」按钮同款，基准字号 20），再放大 30% => 26，颜色改蓝。
 * 仍走 draw_fzjz_center_outline()，v260 的八向黑描边在夜色车牌上不能丢。 */
#define SHOP_BACK_FONT_BASE   20
#define SHOP_BACK_FONT_SCALE  1.30f
#define SHOP_BACK_FONT_SIZE   ((unsigned)(SHOP_BACK_FONT_BASE*SHOP_BACK_FONT_SCALE+0.5f)) /* 26 */
#define SHOP_BACK_COLOR       RGBA8(98,153,235,255)
/* v258：购买确认 = 游戏自带墓碑面板（effects/pause/pause_panel.png，329x312）
 * + 同款导航按钮。面板等比放大 380x360 落在 (290,92)；源图深色凹区
 * x44..287 / y100..230 换算到屏幕约 x341..621 / y207..358，文字与按钮
 * v259：标题/商品名在凹区内（229/259），两颗按钮按用户要求下移到 361，
 * 压在凹区下方的厚石台上。热区宏与绘制共用，别改一处忘另一处。 */
#define CONFIRM_PANEL_FILE "app0:assets/game/effects/pause/pause_panel.png"
#define CONFIRM_PANEL_X  290.0f
#define CONFIRM_PANEL_Y   92.0f
#define CONFIRM_PANEL_W  380.0f
#define CONFIRM_PANEL_H  360.0f
#define CONFIRM_BTN_W    110.0f
#define CONFIRM_BTN_H     40.0f
#define CONFIRM_BTN_Y    361.0f   /* v259：+85，压到石框下沿的厚石台上 */
#define CONFIRM_CANCEL_X 360.0f
#define CONFIRM_BUY_X    490.0f
/* Dialogue is resampled into the unchanged 309x546 shop Idle canvas. */
/* v195：原版 4 页货架（数据在 orig/td_shop_original.h）。页号排在杂交版
 * shop_page_count() 页之后，所以这里只需要页数和图集几何；
 * SHOP_ORIG_PAGE_COUNT 必须与 td_shop_original.h 的 SHOP_ORIG_PAGES 一致，
 * check_v195.py 会核对这两个数字。 */
#define SHOP_ORIG_PAGE_COUNT 4
#define ORIG_ICON_COLS 6
#define ORIG_ICON_CELL 48
/* v222：商店里的植物商品按「一张完整种子卡」画，尺寸与选卡界面逐像素同源
 * （scene_pick.c 的 CW=41 / CH=57 / 卡面 37 / 卡面 y 偏移 6 / 费用 y 45）。
 * 卡框用 pick/PacketNormal.png —— 选卡界面那张卡的底图就是它。
 * 注意卡比原来的 45x45 图块高 12px，所以价格标签要下移到 +31，
 * 焦点线相应上移到 -33，否则会压在卡面上。 */
#define SHOP_CARD_W       41.0f
#define SHOP_CARD_H       57.0f
#define SHOP_CARD_ART     37.0f
#define SHOP_CARD_ART_DY   6.0f
#define SHOP_CARD_COST_DY 45.0f
#define SHOP_CARD_TAG_DY  31.0f
#define SHOP_CARD_FRAME_PATH "app0:assets/game/pick/PacketNormal.png"
static vita2d_texture *background,*car,*sign,*tag,*exit_button,*next_button,*prev_button,*atlas,*packet_art,*items[9],*orig_icons;
/* Created on shop_enter, never in the purchase dialog draw callback. */
static vita2d_texture *confirm_panel;
static vita2d_texture *card_frame;   /* v222：种子卡卡框（pick/PacketNormal.png） */
static float dave_time;
static int dave_frame;
static const char *talk_text;  /* v254：当前选中商品的戴夫台词 */
static float talk_age;
static int talk_clip;
static int focus,confirm,page;
static unsigned s_art_next;
static int s_packet_attempted;
static const char *notice;
static void shop_grey_forget_source(vita2d_texture *source);
static void release_packet_art(void) {
    if(!packet_art)return;
    shop_grey_forget_source(packet_art);
    /* Shared with render.c's original plant-card art if already loaded.
     * The last owner alone submits it to the GPU retirement queue. */
    shared_texture_release(&packet_art);
}
static void tex(vita2d_texture *t,float x,float y,float w,float h) {
    if(t)vita2d_draw_texture_scale(t,x,y,w/(float)vita2d_texture_get_width(t),h/(float)vita2d_texture_get_height(t));
}
/* ---- v260：商品绘制的灰化 / 高光两条通道 --------------------------------
 * sprite_desaturate_texture() 只能整张纹理降饱和，而 shop_icons / 卡面图集
 * 是一张图给所有货位共用 —— 整张灰掉会让没售罄的商品一起变灰。所以这里按
 * 「源纹理 + 取样矩形」做小尺寸灰化孪生体：只把那一小块拷出来降饱和成独立
 * 小纹理（图标 48x48 / 卡面 64x64 / 卡框 100x140），同一块一辈子只算一次。
 * s_item_tint 非 0 时改走 tint 绘制，给高光那一遍复用同一份几何。 */
#define GREY_CACHE_MAX 48
typedef struct {
    vita2d_texture *src;
    float sx,sy,w,h;
    vita2d_texture *tex;
} GreyPatch;
static GreyPatch s_grey_patch[GREY_CACHE_MAX];
static int s_grey_count;
static int s_item_grey;
static unsigned int s_item_tint;
/* Draw-only requests are queued; GPU allocation and desaturation run only
 * after shop_update(), before vita2d_start_drawing(). One missing patch may
 * temporarily use color fallback for a frame, never blocking submission. */
static GreyPatch s_grey_pending[GREY_CACHE_MAX];
static int s_grey_pending_count;
static int grey_matches(const GreyPatch *e,vita2d_texture *src,
                         float sx,float sy,float sw,float sh) {
 return e->src==src && e->sx==sx && e->sy==sy && e->w==sw && e->h==sh;
}
static void shop_grey_forget_source(vita2d_texture *source) {
 int found=0;
 for(int i=0;i<s_grey_count;i++)if(s_grey_patch[i].src==source){found=1;break;}
 if(found)vita2d_wait_rendering_done();
 int keep=0;
 for(int i=0;i<s_grey_count;i++) {
  if(s_grey_patch[i].src==source) {
   if(s_grey_patch[i].tex)vita2d_free_texture(s_grey_patch[i].tex);
  } else s_grey_patch[keep++]=s_grey_patch[i];
 }
 s_grey_count=keep;
 keep=0;
 for(int i=0;i<s_grey_pending_count;i++)
  if(s_grey_pending[i].src!=source)
   s_grey_pending[keep++]=s_grey_pending[i];
 s_grey_pending_count=keep;
}
static vita2d_texture *grey_patch(vita2d_texture *src,
                                   float sx,float sy,float w,float h) {
 if(!src)return NULL;
 if(sx<0.0f)sx=0.0f;
 if(sy<0.0f)sy=0.0f;
 int sw=(int)(w+0.5f),sh=(int)(h+0.5f);
 int maxw=(int)vita2d_texture_get_width(src),maxh=(int)vita2d_texture_get_height(src);
 if(sw>maxw-(int)sx)sw=maxw-(int)sx;
 if(sh>maxh-(int)sy)sh=maxh-(int)sy;
 if(sw<1||sh<1)return NULL;
 for(int i=0;i<s_grey_count;i++)
  if(grey_matches(&s_grey_patch[i],src,sx,sy,(float)sw,(float)sh))
   return s_grey_patch[i].tex;
 for(int i=0;i<s_grey_pending_count;i++)
  if(grey_matches(&s_grey_pending[i],src,sx,sy,(float)sw,(float)sh))
   return NULL;
 if(s_grey_count+s_grey_pending_count>=GREY_CACHE_MAX)return NULL;
 s_grey_pending[s_grey_pending_count++]=(GreyPatch){
  .src=src,.sx=sx,.sy=sy,.w=(float)sw,.h=(float)sh,.tex=NULL
 };
 return NULL;
}
static int shop_prepare_art(int speculative);

void shop_prepare_draw_resources(void) {
 if (dave_shop_sprite_prepare(0) || shop_prepare_art(0)) return;
 int processed=0;
 unsigned long long started=sceKernelGetProcessTimeWide();
 while(s_grey_pending_count>0&&processed<4&&s_grey_count<GREY_CACHE_MAX) {
  if(processed && sceKernelGetProcessTimeWide()-started>=2000ULL)break;
  GreyPatch request=s_grey_pending[0];
  --s_grey_pending_count;
  if(s_grey_pending_count)
   memmove(&s_grey_pending[0],&s_grey_pending[1],
           (size_t)s_grey_pending_count*sizeof(s_grey_pending[0]));
  ++processed;
  vita2d_texture *src=request.src;
  int sw=(int)request.w,sh=(int)request.h;
  if(!src||sw<1||sh<1)continue;
  vita2d_texture *dst=vita2d_create_empty_texture_format(
      (unsigned)sw,(unsigned)sh,vita2d_texture_get_format(src));
  if(!dst)continue;
  const unsigned char *sp=(const unsigned char *)vita2d_texture_get_datap(src);
  unsigned char *dp=(unsigned char *)vita2d_texture_get_datap(dst);
  if(!sp||!dp){vita2d_free_texture(dst);continue;}
  unsigned ss=vita2d_texture_get_stride(src),ds=vita2d_texture_get_stride(dst);
  unsigned pixel_bytes=4;
#ifdef PVZ_VITA_BUILD
  if(vita2d_texture_get_format(src)==SCE_GXM_TEXTURE_FORMAT_P8_ABGR){
   pixel_bytes=1;
   memcpy(vita2d_texture_get_palette(dst),vita2d_texture_get_palette(src),1024);
  }
#endif
  for(int y=0;y<sh;y++)
   memcpy(dp+(size_t)y*ds,
          sp+(size_t)((int)request.sy+y)*ss+
              (size_t)((int)request.sx)*pixel_bytes,
          (size_t)sw*pixel_bytes);
  sprite_desaturate_texture(dst,SPRITE_DESATURATE_FULL);
  request.tex=dst;
  s_grey_patch[s_grey_count++]=request;
 }
}
/* 商品图块统一走这里：先按 s_item_grey 决定要不要换成灰化孪生体，再按
 * s_item_tint 决定普通绘制还是 tint 绘制。sw/sh 传 0 表示「整张纹理」。 */
static void item_tex(vita2d_texture *t,float x,float y,float sx,float sy,float sw,float sh,
                     float kx,float ky){
    if(!t)return;
    if(sw<=0.0f || sh<=0.0f){
        sx=0.0f;sy=0.0f;
        sw=(float)vita2d_texture_get_width(t);
        sh=(float)vita2d_texture_get_height(t);
    }
    if(s_item_grey){
        vita2d_texture *g=grey_patch(t,sx,sy,sw,sh);
        if(g){
            float gw=(float)vita2d_texture_get_width(g);
            float gh=(float)vita2d_texture_get_height(g);
            if(s_item_tint)
                vita2d_draw_texture_tint_part_scale(g,x,y,0.0f,0.0f,gw,gh,kx,ky,s_item_tint);
            else
                vita2d_draw_texture_part_scale(g,x,y,0.0f,0.0f,gw,gh,kx,ky);
            return;
        }
    }
    if(s_item_tint)
        vita2d_draw_texture_tint_part_scale(t,x,y,sx,sy,sw,sh,kx,ky,s_item_tint);
    else
        vita2d_draw_texture_part_scale(t,x,y,sx,sy,sw,sh,kx,ky);
}
/* ---- v260：页序 = 原版 4 页在前，其后才是杂交版 shop_page_count() 页 ----
 * 从此 page 是**显示页**：0..3 原版货架，4.. 杂交货架。所有以杂交数据表为
 * 下标的调用（shop_stage / shop_packet_index_of / SHOP_ICONS[].page / 存档 key）
 * 一律走 hpage() 换回数据页 —— 数据表、贴图、存档 key 一个都没搬。 */
static int hybrid_pages(void){return shop_page_count();}
static int total_pages(void){return hybrid_pages()+SHOP_ORIG_PAGE_COUNT;}
static int is_orig(void){return page<SHOP_ORIG_PAGE_COUNT;}
static int orig_page(void){return page;}
static int hpage(void){return page-SHOP_ORIG_PAGE_COUNT;}
static int page_items(int p){
    if(p<SHOP_ORIG_PAGE_COUNT) {
        /* 原版第 2 页 slot5 的 FirstAid 与杂交版坚果包扎重复，保留数据索引以兼容
         * 存档；商品本身由 item_hidden() 藏掉，页内可见商品由 visible_slots() 压紧。 */
        return shop_orig_page_items(p);
    }
    return shop_page_items(p-SHOP_ORIG_PAGE_COUNT);
}

/* ---------------- v254：戴夫说话气泡 / 描边字 ---------------- */

/* 主菜单三个字要黑色描边：八个方向各画一遍黑字，再盖回原色。 */
static void draw_text_center_outline(float cx,float y,float px,unsigned int color,const char *s){
    static const float off[8][2]={{-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1}};
    for(int i=0;i<8;++i)
        draw_text_center(cx+off[i][0]*1.6f,y+off[i][1]*1.6f,px,RGBA8(0,0,0,255),s);
    draw_text_center(cx,y,px,color,s);
}

/* v260：禅境花园按钮同款字体（pvz_fzjz.ttf）的居中描边字。
 * baseline 偏移照抄 pvz_nav_button.h：size 20 时 +7 ≈ 0.35*size。 */
static void draw_fzjz_center_outline(float cx,float cy,unsigned size,unsigned int color,const char *s){
    vita2d_font *font=pvz_font_fzjz();
    if(!font){draw_text_center_outline(cx,cy,(float)size/7.0f,color,s);return;}
    static const float off[8][2]={{-2,0},{2,0},{0,-2},{0,2},{-1.5f,-1.5f},{1.5f,-1.5f},{-1.5f,1.5f},{1.5f,1.5f}};
    float tw=vita2d_font_text_width(font,size,s);
    int bx=(int)(cx-tw*0.5f),by=(int)(cy+(float)size*0.35f);
    for(int i=0;i<8;++i)
        vita2d_font_draw_text(font,(int)((float)bx+off[i][0]),(int)((float)by+off[i][1]),
                              RGBA8(0,0,0,255),size,s);
    vita2d_font_draw_text(font,bx,by,color,size,s);
}

/* 台词是 UTF-8 中文，按整字换行，别把一个汉字切成两半。 */
static int utf8_char_len(const char *s){
    unsigned char c=(unsigned char)s[0];
    if(c<0x80)return 1;
    if((c&0xE0)==0xC0)return 2;
    if((c&0xF0)==0xE0)return 3;
    if((c&0xF8)==0xF0)return 4;
    return 1;
}

static void shop_wrap_text(const char *text,char lines[TALK_MAX_LINES][128],int *out_n){
    float maxw=TALK_BUBBLE_W-2.0f*TALK_PAD_X;
    int line=0,len=0;
    const char *p=text;
    lines[0][0]=0;
    while(*p){
        int n=utf8_char_len(p);
        if(len+n>=127)break;
        char probe[128];
        memcpy(probe,lines[line],len);
        memcpy(probe+len,p,n);
        probe[len+n]=0;
        if(len>0 && text_width(probe,TALK_TEXT_PX)>maxw){
            if(line+1>=TALK_MAX_LINES){
                /* Ellipsis also needs room; remove whole UTF-8 codepoints only. */
                while(len>124) {
                    do { --len; } while(len>0 && ((unsigned char)lines[line][len]&0xC0)==0x80);
                }
                while(len>0) {
                    memcpy(probe,lines[line],len);memcpy(probe+len,"...",4);
                    if(text_width(probe,TALK_TEXT_PX)<=maxw)break;
                    do { --len; } while(len>0 && ((unsigned char)lines[line][len]&0xC0)==0x80);
                }
                memcpy(lines[line]+len,"...",4);
                break;
            }
            ++line;len=0;lines[line][0]=0;
        }
        memcpy(lines[line]+len,p,n);
        len+=n;lines[line][len]=0;
        p+=n;
    }
    *out_n=line+1;
}

static float shop_pop_scale(float t){
    if(t<=0.0f)return 0.0f;
    if(t>=1.0f)return 1.0f;
    const float c1=1.70158f,c3=c1+1.0f;
    float u=t-1.0f;
    return 1.0f+c3*u*u*u+c1*u*u;   /* easeOutBack，与 1-5 气泡同一条曲线 */
}

/* 与 battle_tutorial.c::tut_draw_bubble 同一套九宫格，但 v255 用了水平镜像
 * 素材，段序变成 右盖 / 可拉伸主体 / 尾巴段(不拉伸) / 左盖，尾巴尖在右下。
 * 文字只随整块平移，字形不镜像；同样以尾巴尖为支点 easeOutBack 弹出。 */
static void shop_draw_bubble(const char *text,float age){
    float s=shop_pop_scale(age/TALK_POP_TIME);
    if(s<=0.001f)return;
    vita2d_texture *t=png_sprite_texture(DAVE_SHOP_BUBBLE_FILE,1);
    if(!t)return;
    float bx=TALK_BUBBLE_X+TALK_BUBBLE_DX,by=TALK_BUBBLE_Y+TALK_BUBBLE_DY;
    float bw=TALK_BUBBLE_W,bh=TALK_BUBBLE_H;
    float ky=bh/DAVE_BUBBLE_SRC_H;
    float sl=DAVE_BUBBLE_CAP_R*ky,st=DAVE_BUBBLE_TAIL_W*ky,sr=DAVE_BUBBLE_CAP_L*ky;
    float msrc=DAVE_BUBBLE_SRC_W-DAVE_BUBBLE_CAP_L-DAVE_BUBBLE_TAIL_W-DAVE_BUBBLE_CAP_R;
    float mid=bw-sl-st-sr;if(mid<1.0f)mid=1.0f;
    float ax=bx+bw-sr-st*0.5f,ay=by+bh;   /* v255：镜像后的尾巴尖 */
    float dx[4]={bx,bx+sl,bx+sl+mid,bx+bw-sr};
    float dw[4]={sl,mid,st,sr};
    float sx[4]={0.0f,DAVE_BUBBLE_CAP_R,DAVE_BUBBLE_CAP_R+msrc,
                 DAVE_BUBBLE_SRC_W-DAVE_BUBBLE_CAP_L};
    float sw[4]={DAVE_BUBBLE_CAP_R,msrc,DAVE_BUBBLE_TAIL_W,DAVE_BUBBLE_CAP_L};
    float hh=bh*s;
    for(int i=0;i<4;++i){
        float w=dw[i]*s;if(w<0.5f)continue;
        float px=ax+(dx[i]-ax)*s,py=ay+(by-ay)*s;
        vita2d_draw_texture_part_scale(t,px,py,sx[i],0.0f,sw[i],DAVE_BUBBLE_SRC_H,
                                       w/sw[i],hh/DAVE_BUBBLE_SRC_H);
    }
    if(s<=0.25f)return;
    char lines[TALK_MAX_LINES][128];int n=0;
    shop_wrap_text(text,lines,&n);
    float body_h=bh*(110.0f/DAVE_BUBBLE_SRC_H);
    float ty=by+(body_h-(float)n*TALK_LINE_H)*0.5f;
    for(int i=0;i<n;++i){
        float tw=text_width(lines[i],TALK_TEXT_PX);
        float tx=bx+(bw-tw)*0.5f;
        draw_text(ax+(tx-ax)*s,ay+(ty+(float)i*TALK_LINE_H-ay)*s,
                  TALK_TEXT_PX*s,RGBA8(30,24,18,255),lines[i]);
    }
}

/* 说话 clip 用配准仿射贴到商店待机戴夫的位置；页没解码好就返回 0 让调用方
 * 画原来的待机图集，绝不让整只戴夫消失。 */
static int shop_draw_talk_frame(const DaveClip *dc,int frame){
    if(!dc || dc->frames<=0)return 0;
    if(frame<0)frame=0;
    if(frame>=dc->frames)frame=dc->frames-1;
    int local=0,count=0;
    vita2d_texture *t=dave_shop_sprite_page(dc,frame,&local,&count);
    if(!t || count<=0)return 0;
    float fw=vita2d_texture_get_width(t)/(float)count;
    float fh=vita2d_texture_get_height(t);
    if(fw<=0.0f||fh<=0.0f)return 0;
    float k=DAVE_SCALE*((float)DAVE_FH/fh);
    vita2d_draw_texture_part_scale(t,
        DAVE_X,DAVE_Y,
        (float)local*fw,0.0f,fw,fh,k,k);
    return 1;
}

/* 焦点落到某一格时，戴夫说出该商品描述：杂交版取原作 SHOP_NPC_TALK_* 的译文，
 * 原版 4 页取 v195 补的中文说明。按字数挑说话 clip（原作 Short/Long/Extralong
 * 的分档同理），字数多的用更夸张的口型。 */
static void shop_dave_say(void){
    const char *text=0;
    if(is_orig())text=shop_talk_orig(orig_page(),focus);
    else{
        const ShopStage *st=shop_stage(hpage(),focus,0);
        if(st)text=shop_talk_hybrid(st->dialogue);
    }
    if(!text)text="看看这件好东西！";
    talk_text=text;
    talk_age=0.0f;
    int chars=0;
    for(const char *p=text;*p;p+=utf8_char_len(p))++chars;
    talk_clip=chars<14?DAVE_CLIP_SMALL:(chars<30?DAVE_CLIP_MEDIUM:DAVE_CLIP_BLAH);
}
/* 隐藏钻石铲/阳光小推车页和只包含植物装扮的货架页。 */
static int hybrid_page_hidden(int p){return shop_hybrid_page_hidden(p);}
/* ---- v275：货位级强制隐藏 ------------------------------------------------
 * 与 hybrid_page_hidden() 的「整页不翻到」不同，这里是同一页里某几格不上架：
 * 数据表、贴图、存档 key 全部原样保留（不搬下标，旧存档照常读），只把绘制 /
 * 焦点 / 触摸命中 / 购买四条链路一起摘掉，避免出现「看得见却买不到」或
 * 「看不见却还能用方向键选中」的漏口。 */
/* 通关状态在商店里不会变（要去打关卡必然先离开本场景），进店时算一次就够，
 * 免得每帧为每个货位都遍历一遍通关记录。 */
static int s_adventure_done;
/* v384：原版第 2 页 FirstAid 与杂交版坚果包扎重复，数据保留但不上架；
 * 商品在页内按可见顺序压紧排列（见 item_pos / visible_slots）。 */
static int item_hidden(int p,int i){
 if(p<SHOP_ORIG_PAGE_COUNT) return p==1 && i==5;
 return shop_hybrid_item_hidden(p-SHOP_ORIG_PAGE_COUNT,i,s_adventure_done);
}
/* v384（用户）：货架按可见商品顺序紧凑排成 4 列网格，每行居中，不留空位。 */
static int visible_slots(int p,int out[8]){
    int count=page_items(p);if(count>8)count=8;
    int n=0;
    for(int i=0;i<count;++i)if(!item_hidden(p,i))out[n++]=i;
    return n;
}
static void item_pos(int vis_idx,int vis_n,float *ox,float *oy){
    const float cx=382.5f, pitch=75.0f;
    int row, col, row_n;
    if(vis_n<=4){ row=0; col=vis_idx; row_n=vis_n; }
    else {
        row=vis_idx/4; col=vis_idx%4;
        row_n=(row==(vis_n+3)/4-1)?(vis_n-row*4):4;
    }
    float x=cx+((float)col-(float)(row_n-1)*0.5f)*pitch;
    float y=row==0?120.0f:233.0f;
    if(ox)*ox=CAR_X+x*SC;
    if(oy)*oy=CAR_Y+y*SC;
}
static int first_visible(int p){
    int vis[8],n=visible_slots(p,vis);
    return n>0?vis[0]:0;
}
/* 左右：环形找下一个未隐藏货位；绕一圈都没有就留在原地。 */
static int step_focus(int p,int cur,int delta){
    int vis[8],n=visible_slots(p,vis);
    if(n<1)return cur;
    int pos=0;
    for(int k=0;k<n;++k)if(vis[k]==cur){pos=k;break;}
    return vis[(pos+delta+n)%n];
}
/* 上下：在可见商品里按 4 列跨行（±4 位）。 */
static int step_row(int p,int cur,int delta){
    int vis[8],n=visible_slots(p,vis);
    int pos=0;
    for(int k=0;k<n;++k)if(vis[k]==cur){pos=k;break;}
    int next=pos+delta;
    return next>=0&&next<n?vis[next]:cur;
}
static const PlantCardArt *plant_card(const char *name) {
    if(!name || !name[0])return NULL;
    /* v195：货架上还剩几条 Packet 走卡面，原版 4 页的紫卡也走这里。 */
    for(unsigned k=0;k<sizeof(PLANT_CARD_ART)/sizeof(PLANT_CARD_ART[0]);++k)
        if(!strcmp(PLANT_CARD_ART[k].name,name))return &PLANT_CARD_ART[k];
    return NULL;
}
static unsigned feature_bit(int i){return hpage()==0?(i==1?SHOP_NUT_BANDAGE:i==2?SHOP_POT_REPLACEMENT:i==5?SHOP_SUN_COLLECT:i==6?SHOP_COIN_COLLECT:0):0;}
static int owned(int i){
    unsigned bit=feature_bit(i);
    if(bit && (app.shop_features&bit))return 1;
    if(hpage()==0 && (i==3 || i==4) && app.rake_stock[i-3]>0)return 1;
    /* v221：杂交版 Packet 货架（第 9 页起的植物卡）是买断制，买过即售罄。 */
    int pi=shop_packet_index_of(hpage(),i);
    return pi>=0 && app_shop_packet_owned(pi);
}
/* v260：售罄判定（灰化 + 红字都靠它）。原版走原版售罄，杂交走买断/能力已拥有。 */
static int item_sold_out(int i){
    if(is_orig())return app_shop_orig_sold_out(orig_page(),i)?1:0;
    return owned(i)?1:0;
}
static const ShopStage *selected_stage(int i){return hpage()==0 && i==0?shop_next_slot_stage(app.seed_slot_capacity):shop_stage(hpage(),i,0);}
static int purchase(void){
    /* v221：Packet 货位不是「能力开关」也不是「卡槽阶梯」，走买断接口。 */
    int pi=shop_packet_index_of(hpage(),focus);
    if(pi>=0)return app_purchase_shop_packet(pi);
    return focus==0?app_purchase_next_slot():(focus==3 || focus==4)?app_purchase_rake(focus):app_purchase_shop_feature(focus);
}
static int buy_current(void){return is_orig()?app_purchase_shop_orig(orig_page(),focus):purchase();}
static void page_changed(void) {
    /* v260：页序换成原版在前之后，原来的 page>=9 再也盖不住原版 4 页了 ——
     * 原版货架同样有植物卡，要按 is_orig() 一起放行，否则卡面全变成「?」占位。 */
    if (!is_orig() && hpage() < 9) {
        release_packet_art();
        s_packet_attempted = 0;
    }
}

#define SHOP_ART_BUDGET (28ULL * 1024 * 1024)
#define SHOP_ART_PATH "app0:assets/game/shop/"
typedef struct { vita2d_texture **slot; const char *path; unsigned estimated_kib; } ShopArt;
static const ShopArt shop_art[] = {
    {&background, SHOP_ART_PATH "DaveShopBG.png", 2048},
    {&car, SHOP_ART_PATH "DaveShopCar.png", 2048},
    {&packet_art, "app0:assets/game/pick/plant_cards_original.png", 6144},
    {&orig_icons, SHOP_ART_PATH "orig_icons.png", 256},
    {&card_frame, SHOP_CARD_FRAME_PATH, 256},
    {&sign, SHOP_ART_PATH "DaveShopSign.png", 256},
    {&tag, SHOP_ART_PATH "DaveShopPriceTag.png", 256},
    {&exit_button, SHOP_ART_PATH "DaveShopMenuButton.png", 256},
    {&next_button, SHOP_ART_PATH "DaveShopNextButton.png", 256},
    {&prev_button, SHOP_ART_PATH "DaveShopPrevButton.png", 256},
    {&confirm_panel, CONFIRM_PANEL_FILE, 512},
    {&atlas, SHOP_ART_PATH "shop_icons.png", 768},
    {&items[0], SHOP_ART_PATH "PacketSlot.png", 256},
    {&items[1], SHOP_ART_PATH "NutBandaging.png", 256},
    {&items[2], SHOP_ART_PATH "PotReplacement.png", 256},
    {&items[3], SHOP_ART_PATH "Pitchfork.png", 256},
    {&items[4], SHOP_ART_PATH "PitchforkSun.png", 256},
    {&items[5], SHOP_ART_PATH "SunCollect.png", 256},
    {&items[6], SHOP_ART_PATH "CoinCollect.png", 256},
    {&items[7], SHOP_ART_PATH "ShovelDiamond.png", 256},
    {&items[8], SHOP_ART_PATH "MowerSun.png", 256},
};

static void shop_load_art(const ShopArt *art) {
    if (art->slot == &packet_art || art->slot == &card_frame) {
        if (art->slot == &packet_art) s_packet_attempted = 1;
        *art->slot = shared_texture_acquire(art->path, SHARED_TEXTURE_COLOR);
    } else {
        *art->slot = asset_load_png(art->path);
    }
}

static int shop_prepare_art(int speculative) {
    const unsigned count = sizeof(shop_art) / sizeof(shop_art[0]);
    while (s_art_next < count) {
        const ShopArt *art = &shop_art[s_art_next];
        if (art->slot == &packet_art && !speculative && !is_orig() && hpage() < 9) {
            ++s_art_next;
            continue;
        }
        if (speculative) {
            AssetMenuTextureStats loaded;
            shop_texture_stats(&loaded);
            unsigned long long bytes = art->estimated_kib * 1024ULL;
            if (loaded.total_bytes + bytes > SHOP_ART_BUDGET || !texture_memory_can_preload(bytes, NULL))
                return 0;
        }
        ++s_art_next;
        shop_load_art(art);
        return 1;
    }
    if (!speculative && (is_orig() || hpage() >= 9) && !packet_art && !s_packet_attempted) {
        shop_load_art(&shop_art[2]);
        return 1;
    }
    return 0;
}

/* v367：主循环不再调用它 —— 商店货架美术已在启动阶段解进 RAM
 * （ui_shell_cache.c 的 SHOP 组），进场景只是上传。保留本函数是为了
 * 「清单装不下、临时退回轮转预热」这条后路。 */
int shop_prewarm(void) {
    if (shop_prepare_art(1)) return 1;
    if (s_art_next == sizeof(shop_art) / sizeof(shop_art[0]))
        return dave_shop_sprite_prepare(1);
    return 0;
}

static int s_greeting_pending;

void shop_enter(void) {
    s_greeting_pending = 1;
    s_adventure_done=app_silver_sunflower()?1:0;
    page=0;focus=first_visible(page);confirm=0;notice=0;
    talk_age=0.0f;
    shop_dave_say();
    page_changed();
    dave_shop_sprite_request_idle();
}
/* Release shop-only art before gameplay. Leave progress, purchased
 * items and Dave's saved dialogue state untouched. Every gray patch references
 * a source texture, so gray patch textures MUST be freed before source art. */
void shop_texture_stats(AssetMenuTextureStats *out) {
 if(!out)return;
 memset(out,0,sizeof(*out));
 for(unsigned i=0;i<sizeof(shop_art)/sizeof(shop_art[0]);i++)
  asset_texture_stats_add(out,*shop_art[i].slot);
 for(int i=0;i<s_grey_count;i++)
  asset_texture_stats_add(out,s_grey_patch[i].tex);
}
void shop_clear_grey_art(void) {
 for(int i=0;i<s_grey_count;i++)texture_retire_owned(&s_grey_patch[i].tex);
 memset(s_grey_patch,0,sizeof(s_grey_patch));
 memset(s_grey_pending,0,sizeof(s_grey_pending));
 s_grey_count=0;s_grey_pending_count=0;
}
void shop_leave(void) {
 shop_clear_grey_art();
 if(packet_art)shared_texture_release(&packet_art);
 if(card_frame)shared_texture_release(&card_frame);
 dave_shop_sprite_release();
 for(unsigned i=0;i<sizeof(shop_art)/sizeof(shop_art[0]);i++)
  texture_retire_owned(shop_art[i].slot);
 s_art_next=0;s_packet_attempted=0;confirm=0;notice=NULL;
}
static void activate_orig(void) {
    int p=orig_page();
    if(shop_orig_index(p,focus)<0){notice="空货位";return;}
    if(app_shop_orig_sold_out(p,focus)){
        /* 售罄提示按原因分开说：卡槽到头 / 金盏花（今天买过 或 温室满）/ 其它买断货。 */
        if(shop_orig_is_slot(p,focus))notice="卡槽已达上限";
        else if(shop_orig_is_origslot(p,focus))notice="原版卡槽已买满";
        else if(shop_orig_is_baseslot(p,focus))notice="底座卡槽已买满";
        else if(shop_orig_is_potted_marigold(p,focus))
            notice=app_zen_garden_full()?"温室已满":"今天已经买过";
        else notice="已经购买";
        return;
    }
    if(app.coins<app_shop_orig_cost_now(p,focus)){notice="金币不足";return;}
    confirm=1;notice=0;
}
static void activate(void) {
    if(item_hidden(page,focus))return;   /* v275：隐藏货位一律不给买（防呆） */
    if(is_orig()){activate_orig();return;}
    /* v221：杂交版 Packet 货架（植物卡）—— 买断制，只有「已拥有 / 钱不够」两种拒绝。 */
    int pi=shop_packet_index_of(hpage(),focus);
    if(pi>=0){
        if(app_shop_packet_owned(pi)){notice="已经购买";return;}
        if(app.coins<shop_packet_cost_at(pi)){notice="金币不足";return;}
        confirm=1;notice=0;return;
    }
    if(hpage()!=0 || (focus!=0 && focus!=3 && focus!=4 && !feature_bit(focus))){notice="该商品尚未接入";return;}
    if(owned(focus)){notice="已经购买";return;}
    const ShopStage *s=selected_stage(focus);
    if(!s){notice="卡槽已达上限";return;}
    if(app.coins<s->cost){notice="金币不足";return;}
    confirm=1;notice=0;
}
static void turn_page(int direction) {
    int n=total_pages();if(n<1)return;
    /* 跳过隐藏货架，不改变底层商品 ID。 */
    do { page=(page+direction+n)%n; } while(page>=SHOP_ORIG_PAGE_COUNT && hybrid_page_hidden(hpage()));
    focus=first_visible(page);notice=0;shop_dave_say();   /* v275 */
    /* Packet products use a dynamic plant preview in the original. Reuse
     * original card art as a static preview until that renderer is ported. */
    page_changed();
}
void shop_update(float dt) {
    if (s_greeting_pending) {
        s_greeting_pending = 0;
        audio_sfx_play("CrazyDaveShort1");
    }
    /* 待机动画按真实时间推进，购买确认弹窗期间也继续呼吸。 */
    dave_time+=dt;
    talk_age+=dt;   /* v254：说话动画与气泡都按真实时间推进 */
    dave_frame=(int)(dave_time*DAVE_FPS)%DAVE_FRAMES;
    if(dave_frame<0)dave_frame=0;
    if(confirm){
        if(inp.pressed&SCE_CTRL_CIRCLE){confirm=0;return;}
        if(inp.pressed&SCE_CTRL_CROSS){notice=buy_current()?"购买成功":"购买失败";confirm=0;return;}
        if(inp.tap){
            /* v258：热区跟着石碑面板里的两颗导航按钮走。 */
            if(ui_hit_rect(inp.tap_x,inp.tap_y,CONFIRM_BUY_X,CONFIRM_BTN_Y,CONFIRM_BTN_W,CONFIRM_BTN_H)){notice=buy_current()?"购买成功":"购买失败";confirm=0;return;}
            if(ui_hit_rect(inp.tap_x,inp.tap_y,CONFIRM_CANCEL_X,CONFIRM_BTN_Y,CONFIRM_BTN_W,CONFIRM_BTN_H)){confirm=0;return;}
        }
        return;
    }
    /* v276：○ 与车牌「返回」同义 —— 回到进入商店前的界面，不是固定主菜单。 */
    if(inp.pressed&SCE_CTRL_CIRCLE){app_shop_back();return;}
    /* v195：△ 在「杂交版货架」和「原版货架」之间直跳，不用连按十几次 R1。 */
    /* v260：△ 在原版货架（0..3）与杂交货架（4..）两块之间直跳。 */
    if(inp.pressed&SCE_CTRL_TRIANGLE){page=is_orig()?SHOP_ORIG_PAGE_COUNT:0;focus=first_visible(page);notice=0;page_changed();shop_dave_say();return;}
    if(input_repeat(SCE_CTRL_LTRIGGER))turn_page(-1);
    if(input_repeat(SCE_CTRL_RTRIGGER))turn_page(1);
    int count=page_items(page);if(count<1)return;
    if(count>8)count=8;
    int old_focus=focus;
    /* v275：方向键只在未隐藏货位之间跳，否则隐藏格后面的商品永远选不到。 */
    if(input_repeat(SCE_CTRL_LEFT))focus=step_focus(page,focus,-1);
    if(input_repeat(SCE_CTRL_RIGHT))focus=step_focus(page,focus,1);
    if(input_repeat(SCE_CTRL_DOWN))focus=step_row(page,focus,4);
    if(input_repeat(SCE_CTRL_UP))focus=step_row(page,focus,-4);
    if(focus!=old_focus)shop_dave_say();
    if(inp.pressed&SCE_CTRL_CROSS){activate();return;}
    if(inp.tap){
        if(ui_hit_rect(inp.tap_x,inp.tap_y,448,438,126,73)){app_shop_back();return;}
        /* v258：右上角「禅境花园」—— 禅境花园右下角的「商店」按钮会回到这里，形成往返。 */
        if(ui_hit_rect(inp.tap_x,inp.tap_y,ZEN_BTN_X,ZEN_BTN_Y,ZEN_BTN_W,ZEN_BTN_H)){app_goto(SCENE_ZEN);return;}
        if(ui_hit_rect(inp.tap_x,inp.tap_y,PREV_BTN_X,PREV_BTN_Y,PREV_BTN_W,PREV_BTN_H)){turn_page(-1);return;}
        if(ui_hit_rect(inp.tap_x,inp.tap_y,NEXT_BTN_X,NEXT_BTN_Y,NEXT_BTN_W,NEXT_BTN_H)){turn_page(1);return;}
        /* v222：热区从 52x52 改成 52x62，盖住变高的整张种子卡。
         * v275：隐藏货位连热区一起撤掉，商品与价格牌都不画。 */
        { int vis[8],vn=visible_slots(page,vis);
          for(int vi=0;vi<vn;++vi){
            float vx,vy;item_pos(vi,vn,&vx,&vy);
            if(ui_hit_rect(inp.tap_x,inp.tap_y,vx-26,vy-31,52,62)){
                focus=vis[vi];shop_dave_say();activate();return;
            }
          }
        }
    }
}
static void draw_placeholder(float x,float y) {
    vita2d_draw_rectangle(x-22,y-22,44,44,RGBA8(70,65,48,230));
    draw_text_center(x,y-6,1.2f,RGBA8(245,235,195,255),"?"); 
}
/* v222：这个货位卖的是哪株植物（返回 TD_PLANTS 的 saveName），不是植物返回 NULL。
 * 杂交版：只有 kind=="Packet" 的货位是植物卡，key 直接就是植物名。
 * 原版 4 页：只有 kind==SHOP_ORIG_PLANT 才有 plant 字段。 */
static const char *item_plant_name(int i) {
    if(is_orig()){
        const char *plant=shop_orig_plant(orig_page(),i);
        return (plant && plant[0])?plant:NULL;
    }
    const ShopStage *stage=shop_stage(hpage(),i,0);
    if(stage && stage->kind && !strcmp(stage->kind,"Packet"))return stage->key;
    return NULL;
}
static int plant_sun_cost(const char *plant) {
    if(!plant || !plant[0])return -1;
    for(int i=0;i<TD_PLANT_COUNT;++i)
        if(!strcmp(TD_PLANTS[i].saveName,plant))return TD_PLANTS[i].cost;
    return -1;
}
/* 画一张完整种子卡：卡框 + 卡面 + 左下角阳光费用，布局与选卡界面完全一致。
 * (x,y) 是**卡中心**，与货位坐标一致，所以调用方不用改坐标。 */
static void draw_plant_card_item(const char *plant,float x,float y) {
    const PlantCardArt *art=plant_card(plant);
    if(!packet_art || !art){draw_placeholder(x,y);return;}
    float cx=x-SHOP_CARD_W*0.5f,cy=y-SHOP_CARD_H*0.5f;
    /* 卡框缺失时先垫一层深色底，别让卡面浮在夜色里。 */
    if(card_frame)
        item_tex(card_frame,cx,cy,0.0f,0.0f,0.0f,0.0f,
                 SHOP_CARD_W/(float)vita2d_texture_get_width(card_frame),
                 SHOP_CARD_H/(float)vita2d_texture_get_height(card_frame));
    else vita2d_draw_rectangle(cx,cy,SHOP_CARD_W,SHOP_CARD_H,RGBA8(64,58,40,235));
    item_tex(packet_art,
        cx+(SHOP_CARD_W-SHOP_CARD_ART)*0.5f,cy+SHOP_CARD_ART_DY,
        art->x,art->y,64.0f,64.0f,SHOP_CARD_ART/64.0f,SHOP_CARD_ART/64.0f);
    /* 高光那一遍不重画阳光费用，否则同一行深色字被叠两遍会发脏。 */
    int cost=s_item_tint?-1:plant_sun_cost(plant);
    if(cost>=0){
        char buf[16];snprintf(buf,sizeof(buf),"%d",cost);
        draw_text(cx+3.0f,cy+SHOP_CARD_COST_DY,1.2f,RGBA8(30,25,15,255),buf);
    }
}
static void draw_item_hybrid(int i,float x,float y) {
    /* v222：Packet 货架（第 9-12 页）是植物卡，必须先于 SHOP_ICONS 判定。 */
    const char *plant=item_plant_name(i);
    if(plant){draw_plant_card_item(plant,x,y);return;}
    vita2d_texture *item=hpage()==0?items[i]:hpage()==1 && i<2?items[7+i]:NULL;
    if(item)item_tex(item,x-22.5f,y-22.5f,0.0f,0.0f,0.0f,0.0f,45.0f/(float)vita2d_texture_get_width(item),45.0f/(float)vita2d_texture_get_height(item));
    else {
        const ShopIcon *icon=NULL;
        for(unsigned k=0;k<sizeof(SHOP_ICONS)/sizeof(SHOP_ICONS[0]);++k)
            if(SHOP_ICONS[k].page==hpage() && SHOP_ICONS[k].item==i){icon=&SHOP_ICONS[k];break;}
        if(atlas && icon)item_tex(atlas,x-22.5f,y-22.5f,icon->x,icon->y,48.0f,48.0f,45.0f/48.0f,45.0f/48.0f);
        /* v222：植物卡已在函数开头画成完整卡，这里只剩真正的未知货位。 */
        else draw_placeholder(x,y);
    }
}
/* 原版 4 页：植物用完整种子卡，其余用 orig_icons.png 的 48px 格子。 */
static void draw_item_orig(int i,float x,float y) {
    int p=orig_page();
    int icon=shop_orig_icon(p,i);
    if(icon>=0){
        if(orig_icons)
            item_tex(orig_icons,x-22.5f,y-22.5f,
                (float)((icon%ORIG_ICON_COLS)*ORIG_ICON_CELL),(float)((icon/ORIG_ICON_COLS)*ORIG_ICON_CELL),
                (float)ORIG_ICON_CELL,(float)ORIG_ICON_CELL,45.0f/ORIG_ICON_CELL,45.0f/ORIG_ICON_CELL);
        else draw_placeholder(x,y);
        return;
    }
    /* v222：植物改成完整种子卡（卡框 + 卡面 + 阳光费用）。 */
    const char *plant=shop_orig_plant(p,i);
    if(plant && plant[0])draw_plant_card_item(plant,x,y);
    else draw_placeholder(x,y);
}
static void confirm_prompt(char *out,size_t n) {
    if(is_orig()) {
        snprintf(out,n,"%s：%d 金币",shop_orig_name(orig_page(),focus),app_shop_orig_cost_now(orig_page(),focus));
        return;
    }
    int pi=shop_packet_index_of(hpage(),focus);
    if(pi>=0){
        const char *key=shop_packet_plant_at(pi);
        const char *cn=app_plant_cn(key);
        snprintf(out,n,"%s：%d 金币",cn[0]?cn:key,shop_packet_cost_at(pi));
        return;
    }
    const ShopStage *stage=selected_stage(focus);
    if(focus==0)snprintf(out,n,"购买第 %d 格：%d 金币",app.seed_slot_capacity+1,stage?stage->cost:0);
    else snprintf(out,n,"%s：%d 金币",focus==1?"坚果修补":focus==2?"花盆替换":focus==3?"普通叉 ×3":focus==4?"阳光叉 ×3":focus==5?"自动收集阳光":"自动收集金币",stage?stage->cost:0);
}
/* v258：游戏自带的墓碑面板 + 禅境花园同款导航按钮。原先 ui_panel 纯色矩形
 * 画在戴夫之前会被半身像压住，所以这个函数只在 shop_draw() 最末尾调用。 */
static void shop_draw_confirm(void) {
    vita2d_texture *panel=confirm_panel;
    /* 与战斗暂停界面同一口径：整屏压暗，弹窗才看得清。 */
    vita2d_draw_rectangle(0,0,960,544,RGBA8(0,0,0,150));
    if(panel)vita2d_draw_texture_scale(panel,CONFIRM_PANEL_X,CONFIRM_PANEL_Y,
        CONFIRM_PANEL_W/(float)vita2d_texture_get_width(panel),
        CONFIRM_PANEL_H/(float)vita2d_texture_get_height(panel));
    draw_text_center_outline(480.0f,229.0f,2.0f,RGBA8(255,235,160,255),"确认购买");
    char prompt[96];confirm_prompt(prompt,sizeof(prompt));
    draw_text_center(480.0f,259.0f,1.7f,RGBA8(240,238,225,255),prompt);
    pvz_nav_button(CONFIRM_CANCEL_X,CONFIRM_BTN_Y,CONFIRM_BTN_W,CONFIRM_BTN_H,"取消",0);
    pvz_nav_button(CONFIRM_BUY_X,CONFIRM_BTN_Y,CONFIRM_BTN_W,CONFIRM_BTN_H,"购买",1);
}
void shop_draw(void) {
    if(background)tex(background,0,OY,960,540);
    /* 车按整屏 1:1 绘制：后备箱两层货架；商品位置由 item_pos() 紧凑居中排。 */
    tex(car,0,OY,960,540);
    tex(sign,(960-508*SC)/2,OY,508*SC,124*SC);
    /* v276：车牌仍是原热区 (448,438,126,73)，文字由「主菜单」改「返回」。
     * 字体沿用 v260 的 FZJZ（右上角「禅境花园」同款），字号 20*1.3=26、
     * 蓝色 RGB(98,153,235)，八向黑描边保留。热区与车牌底图一律不动。
     * v280：仅文字右移 1px、下移 6px（中心 505,469 -> 506,475），抵消 v254
     * 的「左上移 6,5」让字在车牌上垂直居中（车牌中心 511,474.5）；
     * draw_fzjz_center_outline 的 (cx,cy) 是中心点，不是 baseline。 */
    tex(exit_button,448,438,126,73);
    draw_fzjz_center_outline(506.0f,475.0f,SHOP_BACK_FONT_SIZE,SHOP_BACK_COLOR,"返回");
    int vis[8],vn=visible_slots(page,vis);
    for(int vi=0;vi<vn;++vi){
        int i=vis[vi];   /* v384：按可见顺序压紧排布，不再留空洞 */
        float x,y;item_pos(vi,vn,&x,&y);
        int sold=item_sold_out(i);
        /* v260：售罄整格走灰化孪生体（只灰这一格，同图集里的普通商品不受影响）。 */
        s_item_grey=sold;s_item_tint=0;
        if(is_orig())draw_item_orig(i,x,y);else draw_item_hybrid(i,x,y);
        /* v260：选中不再画黄色横线 —— 同一份绘制再来一遍 + 加法混合灰阶 tint，
         * 就是铲掉植物前植物身上那层高光。 */
        if(i==focus){
            s_item_tint=SHOP_HI_TINT;
            vita2d_set_blend_mode_add(1);
            if(is_orig())draw_item_orig(i,x,y);else draw_item_hybrid(i,x,y);
            vita2d_set_blend_mode_add(0);
            s_item_tint=0;
        }
        s_item_grey=0;
        /* v222：植物卡比 45x45 图块高，标签要下移；非植物保持原位。 */
        float tag_dy=item_plant_name(i)?SHOP_CARD_TAG_DY:23.0f;
        tex(tag,x-21,y+tag_dy,42,13);
        if(sold){
            /* v260：售罄 = 禅境花园同款字体 + 黑描边的红字，直接压在灰掉的商品
             * 身上（价格牌留空，照抄原作售罄不标价）。字号 16 时两个字约 32px，
             * 正好落在 45px 图块 / 41px 种子卡里。 */
            draw_fzjz_center_outline(x,y,16,RGBA8(226,42,36,255),"售罄");
        } else {
            char price[32];
            if(is_orig())snprintf(price,sizeof(price),"%d",app_shop_orig_cost_now(orig_page(),i));
            else {
                const ShopStage *stage=selected_stage(i);
                snprintf(price,sizeof(price),"%d",stage?stage->cost:0);
            }
            draw_text_center(x,y+tag_dy,1.25f,RGBA8(30,25,15,255),price);
        }
    }
    /* v254：两张红色翻页灯按车尾尾灯左上顶点与宽高 1:1 对位；
     * 顶部「1/5 + △」提示整块删除，位置让给戴夫的风气泡。 */
    tex(prev_button,PREV_BTN_X,PREV_BTN_Y,PREV_BTN_W,PREV_BTN_H);
    tex(next_button,NEXT_BTN_X,NEXT_BTN_Y,NEXT_BTN_W,NEXT_BTN_H);
    /* v258：右上角「禅境花园」—— 与禅境花园右下角商店/主菜单按钮同图同字体。 */
    pvz_nav_button(ZEN_BTN_X,ZEN_BTN_Y,ZEN_BTN_W,ZEN_BTN_H,"禅境花园",1);
    /* v258：右下角商品名（含模仿者状态行）与左下角「卡槽 n」两处文字整块删除；
     * 商品介绍由戴夫气泡承担，金币余额由钱袋 HUD 承担。 */
    /* v260：「购买成功 / 金币不足 …」整体右下移 (196,62)，从招牌正下方挪到
     * 车尾右侧的空白处，不再压在车轮与价签上。 */
    if(notice)draw_text_center(480.0f+196.0f,455.0f+62.0f,2.0f,RGBA8(255,225,150,255),notice);
    /* v255：气泡压在戴夫后面一层 —— 戴夫仍是全场最上层，气泡次之。 */
    if(talk_text)shop_draw_bubble(talk_text,talk_age);
    /* v254：戴夫放大立在左侧。选中商品后的头两轮改播说话 clip（表情会变），
     * clip 页还没解码好就退回原待机图集，绝不让戴夫整只消失；
     * 之后照常播放慢 10% 的 Idle。气泡常驻，方便慢慢读商品描述。 */
    int talking=0;
    if(talk_text){
        const DaveClip *dc=&DAVE_SHOP_CLIPS[talk_clip];
        float dur=(dc->fps>0.0f)?(float)dc->frames/dc->fps:0.0f;
        /* v260：clip 播放速度乘 0.5，循环轮数翻倍保持总时长不变（见 DAVE_TALK_SLOW）。 */
        if(dur>0.0f && talk_age<dur*TALK_LOOPS/DAVE_TALK_SLOW){
            int f=(int)(talk_age*dc->fps*DAVE_TALK_SLOW);
            if(dc->frames>0)f%=dc->frames;
            talking=shop_draw_talk_frame(dc,f);
        }
    }
    if(!talking)shop_draw_talk_frame(&DAVE_SHOP_CLIPS[DAVE_CLIP_IDLE],dave_frame);
    /* v258：确认框必须最后画，否则戴夫半身像会压住石碑面板左侧。 */
    if(confirm)shop_draw_confirm();
}
