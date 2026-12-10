/* 低负载展示：分页浏览全部僵尸定义，不创建战斗对象、不移动、不存档。 */
#include <stdio.h>
#include <psp2/io/stat.h>
#include <vita2d.h>
#include "app.h"
#include "battle_perf.h"
#include "scene.h"
#include "input.h"
#include "ui.h"
#include "zombie_sprite.h"
#include "png_sprite_cache.h"
#include "orig/td_zombie.h"

#define GALLERY_PAGE_SIZE 2
#ifndef SCE_CTRL_L1
#define SCE_CTRL_L1 0x00000400u
#endif
void pvz_render_benchmark_set_frames(unsigned frames);
void pvz_render_benchmark_parameters(int open);
static int params_open,params_focus,params_policy,params_case,params_lookahead,params_was_paused;
static const int counts[]={10,30,60,100,100,200,300};
void pvz_log_render_benchmark(int scenario);
unsigned pvz_render_benchmark_frames(void);
void pvz_render_benchmark_done(unsigned ticks);
static int page, state, armor=1, paused, benchmark, benchmark_case;
/* v137：分层外观预览。0 普通 / 1 厌恶脸 / 2 胡子 / 3 水面 / 4 全开。
 * 只有烘了分层素材的 folder 会生效，其余僵尸自动走整帧路径。 */
static int visual_mode;
static const unsigned visual_flags[] = {
    0,
    ZVIS_GROSSOUT,
    ZVIS_MUSTACHE,
    ZVIS_WATER,
    ZVIS_GROSSOUT | ZVIS_MUSTACHE | ZVIS_WATER,
};
static const char *visual_names[] = {
    "NORMAL", "GROSSOUT", "MUSTACHE", "WATER", "ALL",
};
static unsigned benchmark_tick;
static float elapsed;
static const int states[]={ZS_WALK,ZS_EAT,ZS_ATTACK,ZS_DEATH};
static const char *state_names[]={"WALK","EAT","ATTACK","DEATH"};
static void gallery_benchmark_reset(void){png_sprite_cache_init();zombie_sprite_reset_history();benchmark_tick=0;paused=0;pvz_log_render_benchmark(benchmark_case);}
void gallery_enter(void) { params_open=0;pvz_render_benchmark_parameters(0);pvz_log_render_benchmark(-1);page=0; state=0; armor=1; paused=0; elapsed=0; benchmark=benchmark_case=0; benchmark_tick=0; visual_mode=0; zombie_sprite_set_visual(0); }
static void gallery_parameters_toggle(void){
 if(params_open){params_open=0;pvz_render_benchmark_parameters(0);if(benchmark&&!params_was_paused)gallery_benchmark_reset();return;}
 params_open=1;params_focus=0;params_policy=png_sprite_cache_policy();params_case=benchmark?benchmark_case:5;
 params_lookahead=png_sprite_cache_lookahead();params_was_paused=paused;pvz_render_benchmark_parameters(1);
}
static void gallery_parameters_start(void){
 png_sprite_cache_set_policy(params_policy);png_sprite_cache_set_lookahead(params_lookahead);
 pvz_render_benchmark_set_frames(3600);params_open=0;pvz_render_benchmark_parameters(0);
 benchmark=1;benchmark_case=params_case;zombie_sprite_set_visual(0);gallery_benchmark_reset();
}
static void gallery_parameters_real_start(void){
 png_sprite_cache_set_policy(params_policy);png_sprite_cache_set_lookahead(params_lookahead);
 battle_perf_start();
}
static void gallery_parameters_change(int dir){
 if(params_focus==0)params_policy=!params_policy;
 else if(params_focus==1)params_case=(params_case+dir+7)%7;
 else if(params_focus==2)params_lookahead=!params_lookahead;
}
void gallery_update(float dt) {
    if(battle_perf_active()){battle_perf_update();return;}
#ifndef PVZ_NO_DIAGNOSTIC_FILES
    if(inp.pressed&(SCE_CTRL_LTRIGGER|SCE_CTRL_L1)){gallery_parameters_toggle();return;}
#endif
    if(params_open){
        if(inp.pressed&SCE_CTRL_CIRCLE){gallery_parameters_toggle();return;}
        if(input_repeat(SCE_CTRL_UP))params_focus=(params_focus+4)%5;
        if(input_repeat(SCE_CTRL_DOWN))params_focus=(params_focus+1)%5;
        if(input_repeat(SCE_CTRL_LEFT))gallery_parameters_change(-1);
        if(input_repeat(SCE_CTRL_RIGHT))gallery_parameters_change(1);
        if(inp.pressed&SCE_CTRL_START){if(params_focus==4)gallery_parameters_real_start();else gallery_parameters_start();return;}
        if(inp.pressed&SCE_CTRL_CROSS){if(params_focus==4)gallery_parameters_real_start();else if(params_focus==3)gallery_parameters_start();else gallery_parameters_change(1);return;}
        if(inp.tap)for(int row=0;row<5;row++)if(ui_hit_rect(inp.tap_x,inp.tap_y,210,168+55*row,540,44)){
            params_focus=row;if(row==4)gallery_parameters_real_start();else if(row==3)gallery_parameters_start();else gallery_parameters_change(1);return;
        }
        return;
    }
    int pages=(TD_ZOMBIE_DEF_COUNT+GALLERY_PAGE_SIZE-1)/GALLERY_PAGE_SIZE;
    if(inp.pressed&SCE_CTRL_SELECT) {benchmark=!benchmark; benchmark_tick=0; paused=0; if(benchmark)gallery_benchmark_reset();else pvz_log_render_benchmark(-1); return;}
    if(benchmark) {
        /* v157：7 档（A..G），F=200 / G=300 只极限档。 */
        if(input_repeat(SCE_CTRL_RIGHT) || (inp.pressed&SCE_CTRL_RTRIGGER)) {benchmark_case=(benchmark_case+1)%7;gallery_benchmark_reset();return;}
        if(input_repeat(SCE_CTRL_LEFT)) {benchmark_case=(benchmark_case+6)%7;gallery_benchmark_reset();return;}
        if(inp.pressed&SCE_CTRL_START) {gallery_benchmark_reset();return;}
        if(inp.pressed&SCE_CTRL_SQUARE) paused=!paused;
        if(inp.pressed&SCE_CTRL_CIRCLE) {app_goto(SCENE_MENU);return;}
        unsigned capture=pvz_render_benchmark_frames();
        if(!paused && capture && benchmark_tick+1>=capture){
            paused=1;png_sprite_cache_workset_report(1);pvz_render_benchmark_done(benchmark_tick+1);return;
        }
        if(!paused) ++benchmark_tick;
        return;
    }
    if(input_repeat(SCE_CTRL_RIGHT) || (inp.pressed&SCE_CTRL_RTRIGGER)) {page=(page+1)%pages;elapsed=0;}
    if(input_repeat(SCE_CTRL_LEFT)) {page=(page+pages-1)%pages;elapsed=0;}
    if(input_repeat(SCE_CTRL_DOWN)) {page=(page+10)%pages;elapsed=0;}
    if(input_repeat(SCE_CTRL_UP)) {page=(page+pages-10%pages)%pages;elapsed=0;}
    if(inp.pressed&SCE_CTRL_START) {
        /* START 先定位到普通僵尸页（原功能），再按就循环分层外观变体。 */
        const TowerDefenseZombieDef *normal=td_zombie_find("ZombieNormal");
        int target = normal ? (int)(normal-TD_ZOMBIE_DEFS)/GALLERY_PAGE_SIZE : 0;
        if (page != target) { page=target; visual_mode=0; }
        else visual_mode=(visual_mode+1)%(int)(sizeof(visual_flags)/sizeof(visual_flags[0]));
        elapsed=0;
    }
    if(inp.pressed&SCE_CTRL_TRIANGLE) {state=(state+1)%4;elapsed=0;}
    if(inp.pressed&SCE_CTRL_CROSS) armor=!armor;
    if(inp.pressed&SCE_CTRL_SQUARE) paused=!paused;
    if(inp.pressed&SCE_CTRL_CIRCLE) {app_goto(SCENE_MENU);return;}
    if(!paused) elapsed+=dt;
}
/* Fixed inputs and simulation step make runs comparable. This exercises only
 * rendering, not battle AI or collision; it never allocates game entities. */
static void gallery_benchmark_draw(void) {
    /* v157：E(100 混合 4 类型) / F(200) / G(300) 构成 100/200/300 三档。
     * 必须与 main.c: pvz_log_render_benchmark 的 counts 同步。 */

    static const char *names[]={"ZombieNormal","ZombieNormalBucket","ZombieNormalCone","ZombieGargantuar"};
    const TowerDefenseZombieDef *types[4];
    for(int i=0;i<4;++i) types[i]=td_zombie_find(names[i]);
    char text[128];
    snprintf(text,sizeof(text),"RENDER BENCH %c  N=%d  %s  TICK=%u%s",'A'+benchmark_case,counts[benchmark_case],png_sprite_cache_policy()?"DYNAMIC":"LRU",benchmark_tick,paused?" PAUSE":"");
    ui_text_center(480,35,2.2f,RGBA8(230,235,210,255),text);
    /* Keep every stress sprite on screen. The old 75px row stride put most
     * of F/G below the viewport, so submission count overstated GPU load. */
    int bench_rows=(counts[benchmark_case]+19)/20;
    float row_step=bench_rows>1?385.0f/(float)(bench_rows-1):75.0f;
    if(row_step>75.0f)row_step=75.0f;
    for(int i=0;i<counts[benchmark_case];++i) {
        /* F/G 也按 4 种类型混合，更接近无尽同屏的多类型页工作集。 */
        int type_index=(benchmark_case==4 || benchmark_case>=5) ? i%4 : 0;
        if(!types[type_index]) continue;
        int type=(int)(types[type_index]-TD_ZOMBIE_DEFS);
        int anim_state=ZS_WALK;
        if(benchmark_case>=2) {
            int variants=benchmark_case==2 ? 2 : 3;
            anim_state=states[i%variants];
        }
        png_sprite_cache_workset_entity(TD_ZOMBIE_DEFS[type].name,anim_state);
        float x=55.0f+(float)(i%20)*44.0f;
        float bottom=135.0f+(float)(i/20)*row_step;
        float height=type_index==3 ? 105.0f : 75.0f;
        float t=(float)benchmark_tick/60.0f+(float)(i%7)/12.0f;
        /* v161：压测同样要「缺页停在上一个完整画面」，否则 200/300 档
         * 换页风暴时整排僵尸会周期性消失。i 就是稳定绘制位。 */
        zombie_sprite_set_preview(i, ZVS_TAG_GALLERY_BENCH);
        draw_zombie_sprite(type,x,bottom-height,height,anim_state,0,t,1,1.0f,0,0,0);
    }
    zombie_sprite_set_entity(NULL, -1, 0);
    ui_text_center(480,520,1.8f,RGBA8(155,175,150,255),"SELECT返回展示  L参数  左右选择 A-G  START重置  □暂停  ○退出");
}
static void gallery_parameters_draw(void){
 ui_panel(180,95,600,400,RGBA8(30,34,40,250),RGBA8(150,145,120,255));
 ui_text_center(480,112,3.0f,RGBA8(255,235,160,255),"性能测试参数");
 ui_text_center(480,145,2.0f,RGBA8(205,205,190,255),"上下选择  左右调整  START开始  L或○返回");
 const char *labels[]={"缓存策略","绘制测试档","下一页预取","开始绘制测试","真实草坪一键测试"};
 for(int row=0;row<5;row++){
  float y=168.0f+55.0f*row;
  ui_panel(210,y,540,44,row==params_focus?RGBA8(85,80,45,255):RGBA8(43,47,50,255),row==params_focus?RGBA8(255,225,105,255):RGBA8(95,100,90,255));
  ui_text_center(row>=3?480:310,y+10,2.3f,RGBA8(245,235,210,255),labels[row]);
  char value[128];value[0]=0;
  if(row==0)snprintf(value,sizeof(value),"%s",params_policy?"动态策略":"原LRU");
  if(row==1)snprintf(value,sizeof(value),"%c：%d只僵尸",'A'+params_case,counts[params_case]);
  if(row==2)snprintf(value,sizeof(value),"%s",params_lookahead?"开启":"关闭（对照建议）");
  if(row<3)ui_text_center(590,y+10,2.3f,RGBA8(255,240,170,255),value);
 }
 ui_text_center(480,458,2.0f,RGBA8(210,210,195,255),"绘制3600帧；草坪16组；纹理64/96MiB＋备份48MiB");
}
void gallery_draw(void) {
    if(battle_perf_active()){battle_perf_draw();return;}
    if(params_open){gallery_parameters_draw();return;}
    if(benchmark) {gallery_benchmark_draw();return;}
    ui_header("僵尸动画展示", "左右/R翻页  L性能参数  上下快翻  START普通");
    char text[128];
    int pages=(TD_ZOMBIE_DEF_COUNT+GALLERY_PAGE_SIZE-1)/GALLERY_PAGE_SIZE;
    snprintf(text,sizeof(text),"%d / %d   %s   armor:%s   layer:%s   PNG%s",page+1,pages,
             state_names[state],armor?"on":"off",visual_names[visual_mode],paused?"   PAUSE":"");
    ui_text_center(480,110,3.0f,RGBA8(230,235,210,255),text);
    SceIoStat st;
    if(sceIoGetstat("ux0:data/PVZH/generated/animate/ZombieNormal.anim",&st)<0)
        ui_text_center(480,150,2.5f,RGBA8(255,150,100,255),"数据包未安装：请解压到 ux0:data/PVZH");
    for(int i=0;i<GALLERY_PAGE_SIZE;i++) {
        int type=page*GALLERY_PAGE_SIZE+i;
        if(type>=TD_ZOMBIE_DEF_COUNT) break;
        float cx=250.0f+i*460.0f;
        ui_text_center(cx,200,2.4f,RGBA8(220,235,195,255),TD_ZOMBIE_DEFS[type].name);
        zombie_sprite_set_visual(visual_flags[visual_mode]);
        zombie_sprite_set_preview(i, ZVS_TAG_GALLERY_DETAIL);
        int drawn = draw_zombie_sprite(type,cx,245,175,states[state],0,elapsed,armor,1.0f,0,0,0);
        zombie_sprite_set_entity(NULL, -1, 0);
        zombie_sprite_set_visual(0);
        if(!drawn)
            ui_text_center(cx,330,2.3f,RGBA8(255,150,100,255),"动画不可用");
    }
    ui_text_center(480,490,2.0f,RGBA8(155,175,150,255),
                   "△动作  X护甲  START普通/分层变体  □暂停  SELECT性能  L参数  ○返回");
}
