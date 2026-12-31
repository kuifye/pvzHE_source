#include "asset_path.h"
/* Player picker styled with the original PvZ stone dialog and skull buttons. */
#include <stdio.h>
#include <string.h>
#include <math.h>   /* v228：floorf —— 按钮拼合要把接缝吸附到整数像素 */
#include <vita2d.h>
#include "app.h"
#include "profile.h"
#include "debug_cheat.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"

#define DX 266.0f
#define DY 40.0f
#define DW 428.0f
#define DH 446.0f
#define DL 107.0f
#define DR 120.0f
#define DT 97.0f
#define DB 148.0f
/* v232：底图石牌面板的真实水平中心是 473（量自 assets-src/menu/profile_dialog_full.png
 * 的不透明像素 bbox 265..681），不是 480。之前整簇内容按 480 居中，相对面板偏右 7px，
 * 玩家名看着不在正中央。统一用 PANEL_CX，选择/编辑两态都对齐到面板真实中心。 */
#define PANEL_CX 473.0f
/* 四个石牌按钮（新建/重命名/确定/取消）的落位：
 * 先整体上移 15，再等比缩小 10%（缩小按各自中心做，左右两列仍关于 PANEL_CX=473 对称）。
 * 原尺寸 147x42，原位置 (322,378)(491,378)(322,429)(491,429)。 */
#define BTN_W 132.3f
#define BTN_H 37.8f
#define BTN_L 322.35f   /* 329.35 - 7，对齐面板中心 473 */
#define BTN_R 491.35f   /* 498.35 - 7 */
/* v228：上排（新建/重命名）下移 4px、下排（确定/取消）上移 9px。
 * 命中框 ui_hit_rect 用的是同一组宏，改这里就会自动跟着动。 */
#define BTN_T 369.1f   /* 365.1 + 4 */
#define BTN_B 407.1f   /* 416.1 - 9 */

/* v228：编辑态软键盘整体缩到 80%。原规格 34x35 的键帽、36x42 的步进、
 * 起点 (302,222)；乘 0.8 后 27.2x28 / 28.8x33.6。只做「左右居中」：
 * 10 列总宽 = 9*28.8 + 27.2 = 286.4，中心对齐 PANEL_CX(473) → 起点 x = 329.8。
 * v230：维护者要求整块键盘再上移 53px（222 → 169），x 保持不动。
 * 绘制和触摸命中框都走 KB_Y，改这一个宏两边一起动。 */
#define KB_CELL_W 27.2f
#define KB_CELL_H 28.0f
#define KB_STEP_X 28.8f
#define KB_STEP_Y 33.6f
#define KB_X      329.8f   /* 336.8 - 7，对齐面板中心 473 */
#define KB_Y      169.0f   /* 222.0 - 53 */
#define KB_FONT   11.2f   /* 14.0 * 0.8 */
#define KB_TEXT_DY 6.4f   /*  8.0 * 0.8 */

/* v228：输入框右侧收 3px（原 340 → 337）。
 * v230：框上移 10px（140 → 130）、高度改成 34（原 52）；文字按框中心
 * 绘制（收 3px 后框中心 471.5，继续画在 PANEL_CX 会偏 1.5px），并在 34px
 * 的新高度里垂直居中。要微调位置就改这四个宏，别动 draw 里的算式。 */
#define NAME_BOX_X 303.0f   /* 310.0 - 7，对齐面板中心 473 */
#define NAME_BOX_Y 130.0f   /* 140.0 - 10 */
#define NAME_BOX_W 337.0f
#define NAME_BOX_H 34.0f    /* 52.0 → 34.0 */
#define NAME_TEXT_PX 17.0f  /* 文字字号：用于垂直居中 */

/* v234：删除玩家 —— 每个用户名右侧一个红色叉，按下先弹二次确认窗口。
 * 名单框 x=316..630、行 y=147+i*20 / 行高 19；红叉放在右侧 602 附近，
 * 名字最长 23 字符约到 x=569，不会压到叉上。命中框比图形略大好按，
 * 且必须排在「整行选中」之前判断，否则点叉只会改焦点。 */
#define DEL_X_X      602.0f
#define DEL_X_S       14.0f
#define DEL_HIT_X    596.0f
#define DEL_HIT_W     26.0f
#define DEL_PANEL_X  300.0f
#define DEL_PANEL_Y  205.0f
#define DEL_PANEL_W  360.0f
#define DEL_PANEL_H  155.0f
#define DEL_BTN_Y    305.0f
#define DEL_BTN_W    132.3f
#define DEL_BTN_H     37.8f
#define DEL_BTN_NO   330.0f
#define DEL_BTN_YES  498.0f

static int focus,editing,creating,key,lowercase;
static int delete_pending=-1;  /* v234：<0 无弹窗；>=0 = 待确认删除的下标 */
static char name[PROFILE_NAME_SIZE];
static const char keys[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
static const char *message;
static float message_t;
/* v230：整块石牌底图（960x544，含半透明压暗遮罩 + 骷髅头），由维护者
 * 从预览图里抹掉动态层后直接给定。运行时一张贴图整屏贴上去，彻底不再
 * 九宫格拼接；stone[9]/header 只在新图没同步进数据包时作为兜底加载。 */
static vita2d_texture *dialog_full,*stone[9],*header,*button[3];
static int assets_loaded;

/* v231：特殊键（36..41 = _ SP DEL OK 退出 a/A）不再走默认 i%10/i/10 网格，
 * 而是排到右下角：OK 在第3行第9列（整块键盘最右），退出在第4行第8列、
 * a/A 在第4行第9列 —— a/A 正好在 OK 正下方且靠右对齐。字母数字键 0..35
 * 仍按默认十列网格。draw 与触摸命中两处共用此映射，防止两边错位。 */
static void kb_rc(int i,int *r,int *c){
    if(i<36){*c=i%10;*r=i/10;return;}
    static const int sc[6]={6,7,8,9,8,9};
    static const int sr[6]={3,3,3,3,4,4};
    int j=i-36;*c=sc[j];*r=sr[j];
}

static void keyboard_move(int dx, int dy) {
    int row, col;
    kb_rc(key, &row, &col);
    for (int step = 1; step < (dy ? 5 : 10); ++step) {
        int target_row = (row + dy * step + 5) % 5;
        int target_col = (col + dx * step + 10) % 10;
        int closest = -1, distance = 10;
        for (int i = 0; i < 42; ++i) {
            int r, c;
            kb_rc(i, &r, &c);
            if (r != target_row || (!dy && c != target_col)) continue;
            int delta = c > target_col ? c - target_col : target_col - c;
            if (delta < distance) { closest = i; distance = delta; }
        }
        if (closest >= 0) { key = closest; return; }
    }
}

static void load_assets(void) {
    static const char *const files[9]={
        "profile_dialog_topleft.png","profile_dialog_topmiddle.png","profile_dialog_topright.png",
        "profile_dialog_centerleft.png","profile_dialog_centermiddle.png","profile_dialog_centerright.png",
        "profile_dialog_bottomleft.png","profile_dialog_bottommiddle.png","profile_dialog_bottomright.png"};
    static const char *const buttons[3]={"profile_dialog_button_left.png","profile_dialog_button_middle.png","profile_dialog_button_right.png"};
    char path[160];int i;if(assets_loaded)return;assets_loaded=1;
    dialog_full=asset_load_png("app0:assets/game/menu/profile_dialog_full.png");
    if(!dialog_full){
        for(i=0;i<9;i++){snprintf(path,sizeof(path),"app0:assets/game/menu/%s",files[i]);stone[i]=asset_load_png(path);}
        header=asset_load_png("app0:assets/game/menu/profile_dialog_header.png");
    }
    for(i=0;i<3;i++){snprintf(path,sizeof(path),"app0:assets/game/menu/%s",buttons[i]);button[i]=asset_load_png(path);}
}
static void draw_piece(int i,float x,float y,float w,float h) {
    vita2d_texture *t=stone[i];if(!t)return;
    vita2d_draw_texture_scale(t,x,y,w/(float)vita2d_texture_get_width(t),h/(float)vita2d_texture_get_height(t));
}
static void draw_dialog(void) {
    if(dialog_full){vita2d_draw_texture(dialog_full,0.0f,0.0f);return;}
    /* 兜底：整图缺失（例如 PC 用 --no-sync 且数据包还没带新图）时，
     * 仍压暗背景并画旧九宫格，至少不让玩家面板变成空白。 */
    float cw=DW-DL-DR,ch=DH-DT-DB;
    vita2d_draw_rectangle(0,0,960,544,RGBA8(0,0,0,155));
    draw_piece(0,DX,DY,DL,DT);draw_piece(1,DX+DL,DY,cw,DT);draw_piece(2,DX+DW-DR,DY,DR,DT);
    draw_piece(3,DX,DY+DT,DL,ch);draw_piece(4,DX+DL,DY+DT,cw,ch);draw_piece(5,DX+DW-DR,DY+DT,DR,ch);
    draw_piece(6,DX,DY+DH-DB,DL,DB);draw_piece(7,DX+DL,DY+DH-DB,cw,DB);draw_piece(8,DX+DW-DR,DY+DH-DB,DR,DB);
    if(header)vita2d_draw_texture(header,DX+(DW-vita2d_texture_get_width(header))*0.5f,DY-17.0f);
}
/* v228：按钮内部尺寸（左右端块 36/35、文字 17）按 w 相对基准宽 147 等比
 * 缩放，这样缩小按钮时石牌端块和标签文字一起缩，不会文字比牌大。
 *
 * 拼合缝的根因：三张贴图（36x46 / 46x46 / 35x46）左右边缘 alpha 都是
 * 255/253，本身没有透明留边；缝来自「浮点边界 + GL_LINEAR」。原写法把
 * 接缝放在 x+left / x+w-right 这种亚像素坐标上（329.35 → 361.75 → 430.15），
 * GPU 光栅化按 top-left 规则各画一半，边界那一列采样又被线性过滤混出半透明，
 * 于是中间那条 1px 的细缝一直消不掉。
 * 修法两条一起上：① 三条边界全部 floorf 吸附到整数像素，让相邻 quad 严格
 * 互补；② 后画的块各向左压 1px 重叠，把左端块 alpha=253 的半透明右缘和
 * 过滤边一起盖实。右块右边界仍是 x3，按钮整体宽度不变。 */
static void draw_button_piece(vita2d_texture *t,float x,float y,float w,float h) {
    if(!t||w<=0.0f)return;
    vita2d_draw_texture_scale(t,x,y,
        w/(float)vita2d_texture_get_width(t),h/(float)vita2d_texture_get_height(t));
}
static void draw_stone_button(float x,float y,float w,float h,const char *label,int focused,int disabled) {
    float k=w/147.0f,left=36.0f*k,right=35.0f*k;
    float x0=floorf(x+0.5f),x1=floorf(x+left+0.5f);
    float x2=floorf(x+w-right+0.5f),x3=floorf(x+w+0.5f);
    const float ov=1.0f;   /* 接缝重叠量 */
    unsigned int col=disabled?RGBA8(145,145,145,255):RGBA8(255,241,188,255);
    draw_button_piece(button[0],x0,y,x1-x0,h);
    draw_button_piece(button[1],x1-ov,y,(x2-x1)+2.0f*ov,h);
    draw_button_piece(button[2],x2-ov,y,(x3-x2)+ov,h);
    if(focused)vita2d_draw_rectangle(x0+7*k,y+5*k,w-14*k,2,RGBA8(255,226,90,220));
    draw_text_center((x0+x3)*0.5f,y+(h-17.0f*k)*0.5f,17.0f*k/7.0f,col,label);
}
static void warn(const char *s){message=s;message_t=2.5f;}
/* v234：确认后才真正删除。稳定的物理档案槽位不会因删除而移动，
 * 必须 app_reload_profile() 重新读盘，并把焦点夹回有效范围。 */
static void confirm_delete(void){
 int idx=delete_pending;
 delete_pending=-1;
 if(idx<0||idx>=profile_count())return;
 if(profile_count()<=1){warn("至少保留一个玩家");return;}
 if(!app_flush_pending_progress()){warn("存档未提交，暂不能删除玩家");return;}
 if(!profile_delete(idx)){warn("删除失败");return;}
 app_reload_profile();
 focus=profile_active();
 if(focus>=profile_count())focus=profile_count()-1;
 if(focus<0)focus=0;
}
/* v229：进编辑态就弹 PSV 原生系统键盘（SceImeDialog）。PC 上 ime_open()
 * 恒失败，于是自动退回物理键盘 + 缩小版自绘软键盘；Vita 上若 sysmodule
 * 加载失败也是同样的降级路径，不会卡死在「没有输入手段」的编辑态。 */
static void edit_start(int create){
    creating=create;editing=1;key=0;lowercase=0;name[0]=0;
    if(!create)snprintf(name,sizeof(name),"%s",profile_name(focus));
    if (inp.tap) ime_open(creating?"新建玩家":"重命名玩家",create?NULL:name,(int)sizeof(name));
}
static void edit_finish(void){int ok;if(!name[0]){warn("Enter a name");return;}if(creating){if(!app_flush_pending_progress()){warn("存档未提交，暂不能创建玩家");return;}ok=profile_create(name);if(ok)app_reload_profile();}else{ok=profile_rename(focus,name);if(ok&&focus==profile_active())debug_cheat_init();}if(!ok){warn("Name exists or save failed");return;}focus=profile_active();editing=0;}
/* v378：确认当前焦点对应的玩家（手柄 CROSS / 触摸点行 / 触摸「确定」共用）。
 * 触摸点名单行时先把 focus 指到该行再调本函数，一次点击即可切换玩家，
 * 不再需要「第一下只选中、再点确定」两下。 */
static void confirm_focus(void){
 int count=profile_count();
 if(focus==count&&count<PROFILE_MAX){edit_start(1);return;}
 if(app_flush_pending_progress()&&profile_select(focus)){app_reload_profile();app_goto(SCENE_MENU);}
 else warn("切换玩家失败");
}
static void key_action(int k){size_t n=strlen(name);if(k<36){if(n+1<sizeof(name)){char c=keys[k];if(lowercase && c>='A' && c<='Z')c=(char)(c-'A'+'a');name[n]=c;name[n+1]=0;}}else if(k==36||k==37){if(n+1<sizeof(name)){name[n]=k==36?'_':' ';name[n+1]=0;}}else if(k==38){if(n)name[n-1]=0;}else if(k==39)edit_finish();else if(k==40)editing=0;else if(k==41)lowercase=!lowercase;}
void profiles_texture_stats(AssetMenuTextureStats *out){
 if(!out)return;
 memset(out,0,sizeof(*out));
 asset_texture_stats_add(out,dialog_full);
 for(int i=0;i<9;i++)asset_texture_stats_add(out,stone[i]);
 for(int i=0;i<3;i++)asset_texture_stats_add(out,button[i]);
 asset_texture_stats_add(out,header);
}
void profiles_leave(void){
 if(!assets_loaded)return;
 vita2d_wait_rendering_done();
 if(dialog_full){vita2d_free_texture(dialog_full);dialog_full=NULL;}
 for(int i=0;i<9;i++)if(stone[i]){vita2d_free_texture(stone[i]);stone[i]=NULL;}
 for(int i=0;i<3;i++)if(button[i]){vita2d_free_texture(button[i]);button[i]=NULL;}
 if(header){vita2d_free_texture(header);header=NULL;}
 assets_loaded=0;
}
void profiles_enter(void){load_assets();focus=profile_active();editing=0;message_t=0;ime_abort();delete_pending=-1;}
void profiles_update(float dt){int i;if(message_t>0)message_t-=dt;
    /* v234：确认弹窗独占本帧输入，必须排在编辑态之前，
     * 防止按键 / 触摸穿透到下面的名单与按钮（仿 scene_shop.c 购买确认）。 */
    if(delete_pending>=0){
        if(inp.pressed&SCE_CTRL_CIRCLE){delete_pending=-1;return;}
        if(inp.pressed&SCE_CTRL_CROSS){confirm_delete();return;}
        if(inp.tap){
            if(ui_hit_rect(inp.tap_x,inp.tap_y,DEL_BTN_NO,DEL_BTN_Y,DEL_BTN_W,DEL_BTN_H)){delete_pending=-1;return;}
            if(ui_hit_rect(inp.tap_x,inp.tap_y,DEL_BTN_YES,DEL_BTN_Y,DEL_BTN_W,DEL_BTN_H)){confirm_delete();return;}
        }
        return;
    }
    /* v229：已经退出编辑态却还挂着系统键盘 → 收尾（例如从编辑态被强制切场景）。 */
    if(!editing && ime_active()){ime_abort();}
    if(editing){
        /* v229：Vita 原生系统键盘优先。ime_poll() 返回 0 = 键盘还开着（本帧
         * 输入已被 input.c 全屏蔽，直接 return）；1 = 确定（name 已回填）；
         * -1 = 取消；-2 = 本平台没有 IME（PC）→ 落到下面的双通道。
         * 系统键盘弹开时下半屏由系统绘制，自绘软键盘不占用输入。 */
        {
            int r=ime_poll(name,(int)sizeof(name));
            if(r==1){edit_finish();return;}
            if(r==-1){editing=0;return;}
            if(r==0)return;
        }
        /* v228：物理键盘直输通道优先（PC 的 SDL_TEXTINPUT / Backspace /
         * Enter / Esc）。本帧有文本事件就直接改 name 并 return，顺带把手柄
         * 映射挡掉 —— 否则 PC 上敲 z/x/a 会被 kb_mask 映射成
         * CROSS/CIRCLE/TRIANGLE，在软键盘上误触发「插入光标键 / 退出编辑」。
         * Vita 侧 input.c 每帧把这些字段清空，完全走下面的手柄 + 触摸软键盘。 */
        if(inp.text_len||inp.key_backspace||inp.key_submit||inp.key_cancel){
            if(inp.key_cancel){editing=0;return;}
            if(inp.key_submit){edit_finish();return;}
            if(inp.key_backspace){size_t n=strlen(name);if(n)name[n-1]=0;}
            for(i=0;i<inp.text_len;i++){
                size_t n=strlen(name);
                if(n+1<sizeof(name)){name[n]=inp.text[i];name[n+1]=0;}
            }
            return;
        }
        if(input_repeat(SCE_CTRL_LEFT))keyboard_move(-1, 0);
        if(input_repeat(SCE_CTRL_RIGHT))keyboard_move(1, 0);
        if(input_repeat(SCE_CTRL_UP))keyboard_move(0, -1);
        if(input_repeat(SCE_CTRL_DOWN))keyboard_move(0, 1);
        if(inp.pressed&SCE_CTRL_CIRCLE){editing=0;return;}
        if(inp.pressed&SCE_CTRL_START){edit_finish();return;}
        if(inp.pressed&SCE_CTRL_CROSS){key_action(key);return;}
        if(inp.tap)for(i=0;i<42;i++){
            int kc,kr;kb_rc(i,&kr,&kc);
            float x=KB_X+kc*KB_STEP_X,y=KB_Y+kr*KB_STEP_Y;
            if(ui_hit_rect(inp.tap_x,inp.tap_y,x,y,KB_CELL_W,KB_CELL_H)){key=i;key_action(i);return;}
        }
        return;
    }
    int count = profile_count();
    int rows = count + (count < PROFILE_MAX);
    if (inp.pressed & SCE_CTRL_CIRCLE) { app_goto(SCENE_MENU); return; }
    if (input_repeat(SCE_CTRL_UP)) focus = (focus + rows - 1) % rows;
    if (input_repeat(SCE_CTRL_DOWN)) focus = (focus + 1) % rows;
    if ((inp.pressed & SCE_CTRL_TRIANGLE) && focus < count) { edit_start(0); return; }
    if (inp.pressed & SCE_CTRL_SQUARE) {
        if (count < PROFILE_MAX) edit_start(1);
        else warn("玩家名额已满");
        return;
    }
    if (inp.pressed & SCE_CTRL_CROSS) { confirm_focus(); return; }
    if(inp.tap){
        if (count < PROFILE_MAX && ui_hit_rect(inp.tap_x,inp.tap_y,319,147+count*20,308,19)) {
            edit_start(1);
            return;
        }
        /* v234：红叉优先于整行选中 —— 两者命中框是重叠的。 */
        for(i=0;i<profile_count();i++){
            float y=147+i*20;
            if(ui_hit_rect(inp.tap_x,inp.tap_y,DEL_HIT_X,y,DEL_HIT_W,19)){
                if(profile_count()<=1){warn("至少保留一个玩家");return;}
                delete_pending=i;focus=i;return;
            }
        }
        for(i=0;i<profile_count();i++){
            float y=147+i*20;
            /* v378：触摸直接选中并确认，与手柄先焦点再 × 区分。 */
            if(ui_tap_hit(319,y,308,19)){focus=i;confirm_focus();return;}
        }
        if(ui_hit_rect(inp.tap_x,inp.tap_y,BTN_L,BTN_T,BTN_W,BTN_H)){
            if(profile_count()<PROFILE_MAX)edit_start(1);else warn("玩家数量已满");return;
        }
        if(ui_hit_rect(inp.tap_x,inp.tap_y,BTN_R,BTN_T,BTN_W,BTN_H)){edit_start(0);return;}
        if(ui_tap_hit(BTN_L,BTN_B,BTN_W,BTN_H)){confirm_focus();return;}
        if(ui_hit_rect(inp.tap_x,inp.tap_y,BTN_R,BTN_B,BTN_W,BTN_H)){app_goto(SCENE_MENU);return;}
    }
}
void profiles_draw(void){int i;char b[80];menu_draw();draw_dialog();draw_text_center(PANEL_CX,96,22.0f/7.0f,RGBA8(239,211,137,255),editing?(creating?"新建玩家":"重命名玩家"):"选择玩家");
    if(editing){
        /* v230：框上移 10px / 高 34，名字按【框中心】绘制并垂直居中。
         * 收 3px 之后框中心是 471.5，继续写死 480 会偏 1.5px；v232 改用 PANEL_CX。 */
        vita2d_draw_rectangle(NAME_BOX_X,NAME_BOX_Y,NAME_BOX_W,NAME_BOX_H,RGBA8(35,39,31,220));
        draw_text_center(NAME_BOX_X+NAME_BOX_W*0.5f,
                         NAME_BOX_Y+(NAME_BOX_H-NAME_TEXT_PX)*0.5f,
                         NAME_TEXT_PX/7.0f,RGBA8(255,246,201,255),name[0]?name:"_");
        for(i=0;i<42;i++){
            int kx_,ky_;kb_rc(i,&ky_,&kx_);
            float x=KB_X+kx_*KB_STEP_X,y=KB_Y+ky_*KB_STEP_Y;
            char c[2];const char *label;
            c[0]=i<36?keys[i]:' ';
            if(lowercase&&c[0]>='A'&&c[0]<='Z')c[0]=(char)(c[0]-'A'+'a');
            c[1]=0;
            label=i<36?c:(i==36?"_":i==37?"SP":i==38?"DEL":i==39?"OK":i==40?"退出":"a/A");
            vita2d_draw_rectangle(x,y,KB_CELL_W,KB_CELL_H,i==key?RGBA8(101,115,61,245):RGBA8(53,58,45,235));
            draw_text_center(x+KB_CELL_W*0.5f,y+KB_TEXT_DY,KB_FONT/7.0f,i==key?RGBA8(255,241,188,255):RGBA8(220,215,190,255),label);
        }
    }
    else{
        vita2d_draw_rectangle(312,137,322,192,RGBA8(10,12,19,255));
        vita2d_draw_rectangle(316,141,314,184,RGBA8(22,23,33,255));
        for(i=0;i<profile_count();i++){
            float y=147+i*20;
            if(i==focus)vita2d_draw_rectangle(319,y,308,19,RGBA8(78,91,43,255));
            snprintf(b,sizeof(b),"%s",profile_name(i));
            draw_text_center(PANEL_CX,y+2,15.0f/7.0f,RGBA8(255,246,201,255),b);
            /* v234：暗红底 + 亮红叉。项目字库已在商店「普通叉 ×3」用过 ×，
             * 比手拼斜线更省 drawcall 且跨平台一致。 */
            vita2d_draw_rectangle(DEL_X_X-3.0f,y+1.0f,DEL_X_S+6.0f,17.0f,RGBA8(86,24,22,235));
            draw_text_center(DEL_X_X+DEL_X_S*0.5f,y+1.5f,17.0f/7.0f,RGBA8(255,96,86,255),"×");
        }
        if(profile_count()<PROFILE_MAX && focus==profile_count())
            vita2d_draw_rectangle(319,147+focus*20,308,19,RGBA8(78,91,43,255));
        if(profile_count()<PROFILE_MAX)draw_text_center(PANEL_CX,147+profile_count()*20+4,14.0f/7.0f,RGBA8(185,198,145,255),"（新建玩家）");
        draw_stone_button(BTN_L,BTN_T,BTN_W,BTN_H,"新建",0,profile_count()>=PROFILE_MAX);
        draw_stone_button(BTN_R,BTN_T,BTN_W,BTN_H,"重命名",0,0);
        draw_stone_button(BTN_L,BTN_B,BTN_W,BTN_H,"确定",0,0);
        draw_stone_button(BTN_R,BTN_B,BTN_W,BTN_H,"取消",0,0);
    }
    if(message_t>0){vita2d_draw_rectangle(333,116,280,31,RGBA8(48,27,19,240));draw_text_center(PANEL_CX,122,15.0f/7.0f,RGBA8(255,229,184,255),message);}
    /* v234：二次确认窗口画在最上层，连 toast 也盖住。 */
    if(delete_pending>=0){
        char q[96];
        vita2d_draw_rectangle(0,0,960,544,RGBA8(0,0,0,120));
        ui_panel(DEL_PANEL_X,DEL_PANEL_Y,DEL_PANEL_W,DEL_PANEL_H,
                 RGBA8(42,46,32,248),RGBA8(220,200,125,255));
        draw_text_center(480,DEL_PANEL_Y+16,20.0f/7.0f,RGBA8(255,235,180,255),"删除玩家？");
        snprintf(q,sizeof(q),"将删除「%s」及其全部存档",profile_name(delete_pending));
        draw_text_center(480,DEL_PANEL_Y+52,16.0f/7.0f,RGBA8(255,150,140,255),q);
        draw_text_center(480,DEL_PANEL_Y+80,14.0f/7.0f,RGBA8(200,205,180,255),"此操作无法撤销");
        draw_stone_button(DEL_BTN_NO,DEL_BTN_Y,DEL_BTN_W,DEL_BTN_H,"取消",0,0);
        draw_stone_button(DEL_BTN_YES,DEL_BTN_Y,DEL_BTN_W,DEL_BTN_H,"确认删除",0,0);
        vita2d_draw_rectangle(DEL_BTN_YES+10.0f,DEL_BTN_Y+DEL_BTN_H-5.0f,
                              DEL_BTN_W-20.0f,3.0f,RGBA8(220,70,60,255));
    }
}
