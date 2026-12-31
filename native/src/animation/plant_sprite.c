#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <vita2d.h>
#include "animation_clip.h"
#include "png_sprite_cache.h"
#include "sprite_draw_stats.h"
#include "pixel_align.h"
#include "plant_sprite.h"
#include "plant_visual_action.h"
#include "plant_wide_canvas.h"   /* v226：三叶大嘴花宽画布动作页几何补偿 */
#include "../gameplay/puff_cluster.h" /* v246：小喷菇丛一格三株 */
/* v305：保护伞的 Block 动作页（伞盖张开 3 倍，宽画布）。 */
#include "plant_block_geom.h"
/* v314：精灵系一次性动作页（Scared / Fade）的宽/高画布几何。
 * 生成者 tools/bake_elf_action_clips.py。 */
#include "plant_action_geom.h"

/* Generated from original single-node scenes; each entry has its own clip
 * length and FPS. Multi-node scenes use explicit profiles below. */
typedef struct { const char *name, *path; int frames; float fps; } PlantIdleProfile;
#include "plant_idle_catalog.h"
/* V162D：状态替代页（大炮空膛/上膛、土豆雷土里/出土）。
 * 生成者 tools/bake_plant_state_clips.py；每页与 Idle 同画布同尺寸。 */
#include "plant_state_catalog.h"
/* v284：坚果受伤分阶页（Damage1/Damage2）。同样与 Idle 页共用画布，
 * 由 tools/bake_plant_damage_clips.py 按原作 DamagePoint 换媒体贴图烘出来。 */
#include "plant_damage_catalog.h"

static const PlantStateClip *state_clip_of(const char *name, int state) {
#if !PLANT_STATE_ENABLE
    /* 总开关关闭：所有状态查表按「没有该状态」处理。绘制、时序、预取、
     * 0.72 回退全都由这一处 NULL 自动走回 V162C 分支，不复制第二份代码。 */
    (void)name; (void)state;
    return NULL;
#else
    if (!name || state == PLANT_STATE_IDLE) return NULL;
    for (int i = 0; i < PLANT_STATE_CLIP_COUNT; ++i)
        if (PLANT_STATE_CLIPS[i].state == state &&
            !strcmp(PLANT_STATE_CLIPS[i].name, name)) return &PLANT_STATE_CLIPS[i];
    /* v284：受伤页单独一张表（生成者不同，别把两张表混进同一个循环，
     * 否则重跑 bake_plant_state_clips.py 会连受伤页一起覆写掉）。 */
    for (int i = 0; i < PLANT_DAMAGE_CLIP_COUNT; ++i)
        if (PLANT_DAMAGE_CLIPS[i].state == state &&
            !strcmp(PLANT_DAMAGE_CLIPS[i].name, name)) return &PLANT_DAMAGE_CLIPS[i];
    return NULL;
#endif
}

int plant_damage_state(const char *plant_name, float hp_ratio) {
#if !PLANT_STATE_ENABLE
    (void)plant_name; (void)hp_ratio;
    return 0;
#else
    if (!plant_name) return 0;
    for (int i = 0; i < PLANT_DAMAGE_THRESHOLD_COUNT; ++i) {
        const PlantDamageThreshold *t = &PLANT_DAMAGE_THRESHOLDS[i];
        if (strcmp(t->name, plant_name)) continue;
        /* 阈值是「跌破就切」：从最重的一阶往轻的试，先命中重的。
         * 阈值 0 = 这株没有这一阶（原作只配了 Damage1 的坚果）。 */
        if (t->damage2 > 0.0f && hp_ratio <= t->damage2) return PLANT_STATE_DAMAGE2;
        if (t->damage1 > 0.0f && hp_ratio <= t->damage1) return PLANT_STATE_DAMAGE1;
        return 0;
    }
    return 0;
#endif
}

float plant_state_duration(const char *name, int state) {
    /* 开关闭时 state_clip_of() 恒 NULL，本函数因此恒返回 0 —— 战场拿它
     * 同时判定「是否套用 0.72 近似」和「Charge/Rise 窗口是否存在」。 */
    const PlantStateClip *s = state_clip_of(name, state);
    return (s && s->fps > 0.0f) ? (float)s->frames / s->fps : 0.0f;
}

/* 原生尺寸表（tools/gen_plant_world_size.py 生成）：每株植物在原始动画
 * 舞台里占多少世界单位。1 美术像素 = 1 世界单位，和僵尸烘焙同口径。 */
#include "plant_world_size_catalog.h"

/* 尺寸和待机页都用 saveName，但表序不同且可能重名。首次在渲染线程
 * 建一次只读索引：只记原表行号 + 1（0 为缺项），不持有调用者的字符串、
 * 临时尺寸缓冲、动画时钟或贴图。换场景/清理贴图缓存不影响这些常量。 */
typedef struct { uint16_t size_id, idle_id; } PlantCatalogSlot;
enum {
    PLANT_CATALOG_CAP = 1024,
    PLANT_IDLE_ROWS = sizeof(PLANT_IDLE_PROFILES) / sizeof(PLANT_IDLE_PROFILES[0])
};
_Static_assert((PLANT_CATALOG_CAP & (PLANT_CATALOG_CAP - 1)) == 0 &&
               PLANT_WORLD_SIZE_COUNT + PLANT_IDLE_ROWS < PLANT_CATALOG_CAP &&
               PLANT_CATALOG_CAP <= UINT16_MAX, "grow plant catalog (power of two)");
static PlantCatalogSlot s_catalog[PLANT_CATALOG_CAP];

/* 至少有一个空位；散列只用来定位，重名/碰撞仍按完整内容比较。 */
static PlantCatalogSlot *plant_catalog_slot(const char *name) {
    uint32_t hash = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
        hash = (hash ^ *p) * 16777619u;
    for (unsigned i = hash & (PLANT_CATALOG_CAP - 1); ; i = (i + 1) & (PLANT_CATALOG_CAP - 1)) {
        PlantCatalogSlot *slot = &s_catalog[i];
        if (!slot->size_id && !slot->idle_id) return slot;
        const char *key = slot->size_id ? PLANT_WORLD_SIZES[slot->size_id - 1].name
                                       : PLANT_IDLE_PROFILES[slot->idle_id - 1].name;
        if (!strcmp(key, name)) return slot;
    }
}

static const PlantCatalogSlot *plant_catalog_lookup(const char *name) {
    static int ready;
    if (!ready) {
        for (int i = 0; i < PLANT_WORLD_SIZE_COUNT; ++i) {
            PlantCatalogSlot *slot = plant_catalog_slot(PLANT_WORLD_SIZES[i].name);
            if (!slot->size_id) slot->size_id = (uint16_t)(i + 1);
        }
        for (int i = 0; i < PLANT_IDLE_ROWS; ++i) {
            PlantCatalogSlot *slot = plant_catalog_slot(PLANT_IDLE_PROFILES[i].name);
            if (!slot->idle_id) slot->idle_id = (uint16_t)(i + 1);
        }
        ready = 1;
    }
    return plant_catalog_slot(name);
}

static PlantVisualSize s_vs;

const PlantVisualSize *plant_visual_size(const char *plant_name) {
    if (!plant_name) return NULL;
    /* v253：小喷菇丛的页面全部别名复用 PlantPuffShroom，本名在**自动生成**的
     * plant_world_size_catalog.h 里没有条目（tool: gen_plant_world_size.py，
     * 不手改）。不加这一行，下面查不到就直接 return NULL，调用方
     * plant_visual_pose() 会退回缺省 world_h / canvas_h = 70 世界单位：
     *   · 绘制的 height 变成 S(70) 而不是 S(41) → 整丛被放大 70/41 = 1.71 倍，
     *     三株横跨 73px，顶满并溢出 72.5px 的格子（用户反馈「绘制出框了」）；
     *   · 血条顶端用 S(vh) 定位，飘到两倍高；
     *   · pad / dx 取 0 而不是 2.0 / -0.5，脚底与水平锚点也比本体偏。
     * 别名到本体后，战场 / 图鉴 / 禅境花园 / 种植虚影的尺寸一次性对齐
     * PuffShroom 自己的画布，不再靠乘系数去凑。 */
    if (puff_cluster_is(plant_name)) plant_name = PUFF_CLUSTER_BASE;
    /* v316：辣椒小喷菇是母本小喷菇的色相变体（同一份烘焙页、同一画布），
     * 而 plant_world_size_catalog.h 是 gen_plant_world_size.py 自动生成的，
     * 表里没有这一行。不加这一步会退回缺省 world_h/canvas_h=70，整株被
     * 放大 70/41 = 1.71 倍、血条也跟着飘高（与小喷菇丛同一个坑）。 */
    if (!strcmp(plant_name, "PlantJalaPuffShroom")) plant_name = "PlantPuffShroom";
    /* v267：盛水陶盆没有烘焙页，原生尺寸直接取素材（92x73，底边就是盆底，
     * 无 pad / 无水平修正）。不加这条会退回缺省 world_h/canvas_h=70，
     * 整只盆缩 4%，血条顶端也跟着低 3px。 */
    if (!strcmp(plant_name, PLANT_WATER_POT_NAME)) {
        s_vs.world_h  = PLANT_WATER_POT_H;
        s_vs.canvas_h = PLANT_WATER_POT_H;
        s_vs.pad      = 0.0f;
        s_vs.dx       = 0.0f;
        return &s_vs;
    }
    unsigned id = plant_catalog_lookup(plant_name)->size_id;
    if (!id) return NULL;
    const PlantWorldSize *size = &PLANT_WORLD_SIZES[id - 1];
    s_vs.world_h  = size->world_h;
    s_vs.canvas_h = size->canvas_h;
    s_vs.pad      = size->pad;
    s_vs.dx       = size->dx;
    return &s_vs;
}

/* 待机档案查表。原先有 4 处各写一遍同样的 for/strcmp 循环（分体绘制、
 * 预取、整体绘制、保龄球旋转），改表结构时要一处一处跟着改；收到这里。 */
static const PlantIdleProfile *idle_profile_of(const char *name) {
    if (!name) return NULL;
    unsigned id = plant_catalog_lookup(name)->idle_id;
    return id ? &PLANT_IDLE_PROFILES[id - 1] : NULL;
}

/* Source: PeaShooterSingle BodyIdle and its layer-8 HeadIdle child.
 * The baked sample is a single 25-frame, 12 fps loop; gameplay events and
 * independent shooting animation remain the responsibility of the plant. */
static const AnimClip pea_idle = {"PeaShooterSingle/Idle",25,1,12.0,0,0};

/* v135：灰层不再走 plants_anim_gray/ 预烘焙页。
 * 同一个 idle/action 路径照常取，只把 gray 作为「缓存变体 + 运行时滤镜」
 * 传给 png_sprite_page_ex()。战场与选卡共用 sprite_desaturate 的同一套数学。 */

int plant_sprite_is_split(const char *name) {
    /* V162D：pck 里 12 株 SURROUND 壳的 .scn 全都有名为 `Back` 的第二个
     * sprite 节点。 bake_pumpkin_layers.py 原先只烘了前 6 株，后 6 株被
     * 当普通单株合成成一页 —— 后层盖住宿主，「护盾把植物包在里面」失效。
     * 补烘页由 tools/bake_plant_state_clips.py --group shell 产出。
     *
     * 注意：这份名单**不**受 PLANT_STATE_ENABLE 控制。新装的 Idle 页已经是
     * 「只有前半」、后半单独放 IdleBack；只把名单退回 6 株而不还原资源，
     * 这 6 株会直接丢掉半个壳。完整回退顺序见手册 §15.6：先还原
     * work/plant-state-v6/backup/ 的 60 页旧资源，再删掉下面多出的 6 个名字。 */
    static const char *const names[]={"PlantPumpkin", "PlantPumpkinFort", "PlantPumpkinFire",
        "PlantPumpkinFireIce", "PlantPumpkinSun", "PlantCatPumpkin",
        "PlantMagnetPumpkin", "PlantPumpkinBig", "PlantPumpkinNut",
        "PlantPumpkinPea", "PlantPumpkinPult", "PlantPumpkinRobot"};
    if (!name) return 0;
    for (unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i)
        if (!strcmp(name,names[i])) return 1;
    return 0;
}

/* CPU-only preflight: request every needed page before submitting any layer. */
static int s_probe,s_probe_count,s_probe_pending;
static void plant_record(vita2d_texture *t,int plant){
 if(s_probe){if(t)++s_probe_count;}else sprite_draw_stats_record(t,plant);
}
static vita2d_texture *plant_exact_page(const char *path,int frames,int frame,int *local,int *count,int gray){
 png_sprite_cache_workset_layer(path,frames,frame,gray);
 vita2d_texture *t=png_sprite_page_exact_ex(path,frames,frame,local,count,gray);
 if(!t)s_probe_pending=1;
 return t;
}
static int split_page(const char *path, int frames, int frame,
                      vita2d_texture **front, vita2d_texture **back,
                      int *local, int *count, int desaturate) {
    const char *dot=strrchr(path,'.');
    char rear[160];
    if (!dot || snprintf(rear,sizeof(rear),"%.*sBack%s",(int)(dot-path),path,dot)>=(int)sizeof(rear)) return 0;
    png_sprite_cache_workset_layer(path,frames,frame,desaturate);
    png_sprite_cache_workset_layer(rear,frames,frame,desaturate);
    int fl=0,fc=0,bl=0,bc=0;
    vita2d_texture *ft=png_sprite_page_exact_ex(path,frames,frame,&fl,&fc,desaturate);
    vita2d_texture *bt=png_sprite_page_exact_ex(rear,frames,frame,&bl,&bc,desaturate);
    if(ft && bt && fl==bl && fc==bc &&
       vita2d_texture_get_width(ft)==vita2d_texture_get_width(bt) &&
       vita2d_texture_get_height(ft)==vita2d_texture_get_height(bt)){
        *front=ft;*back=bt;*local=fl;*count=fc;return 1;
    }
    s_probe_pending=1;return 0;
}

/* ---- v313：压扁残影的全局倍率 -----------------------------------------
 * plant_sprite_draw_squashed() 在调用绘制实现前置位、返回后复位。用两个
 * 文件静态而不是给 draw_page_slice / 三条绘制分支各加两个参数：压扁是
 * 「整株一次性」的效果（同一帧、所有图层一起吃），扫一遍调用链改签名
 * 反而更容易漏掉某条分支（水盆 / 分体壳）。渲染是单线程顺序调用，
 * 不存在两株同时压扁的并发窗口。
 * 默认 1/1 = 与压扁前逐像素一致，普通绘制路径完全不受影响。 */
static float s_squash_sx = 1.0f;
static float s_squash_sy = 1.0f;

/* 纵向压扁时把落脚点钉在地上：底边不动，只塌上面。content_h 是未压扁时
 * 这一帧画出来的高度（tex_h * scale），压扁后高度变成 content_h * sy，
 * 所以顶边要下移 content_h * (1 - sy)。 */
static float squash_top(float top, float content_h) {
    if (s_squash_sy == 1.0f) return top;
    return top + content_h * (1.0f - s_squash_sy);
}

/* v163：水平镜像绘制 ----------------------------------------------
 * 烘焙页只有朝右一套，朝左就整幅镜像（原作 flip_h）。这里不走
 * vita2d_draw_texture_*_part_scale 的负缩放：负缩放要靠后端「关剔除」才成立，
 * 而 PC 垫片会把目标矩形算成负宽度直接不画 —— 同一份代码在两边表现不一致。
 * 改成 4 顶点纹理画（u 轴对调），和 zombie_sprite.c::draw_part_mirrored
 * 是同一套做法，真机与 PC 都能画。
 * 顶点池分配失败时退回负缩放（真机 vita2d 关剔除，这条路本来就能画）。 */
static void draw_page_slice(vita2d_texture *tex, float cx, float top,
                            float u, float v, float w, float h,
                            float sx, float sy, unsigned int tint, int facing_left) {
    if(s_probe)return;
    if (!tex || w <= 0.0f || h <= 0.0f) return;
    if (!facing_left) {
        vita2d_draw_texture_tint_part_scale(tex, px_snap(cx - 0.5f * w * sx), px_snap(top),
                                            u, v, w, h, sx, sy, tint);
        return;
    }
    float tw = (float)vita2d_texture_get_width(tex);
    float th = (float)vita2d_texture_get_height(tex);
    if (tw <= 0.0f || th <= 0.0f) return;
    float right = px_snap(cx + 0.5f * w * sx);
    vita2d_texture_vertex *vt = (vita2d_texture_vertex *)vita2d_pool_memalign(
        4 * sizeof(vita2d_texture_vertex), sizeof(vita2d_texture_vertex));
    if (!vt) {
        vita2d_draw_texture_tint_part_scale(tex, right, px_snap(top), u, v, w, h,
                                            -sx, sy, tint);
        return;
    }
    float tu0 = u / tw, tu1 = (u + w) / tw;
    float tv0 = v / th, tv1 = (v + h) / th;
    float dw = w * sx, dh = h * sy;
    float x0 = right - dw, x1 = right, y0 = px_snap(top), y1 = y0 + dh;
    vt[0].x = x0; vt[0].y = y0; vt[0].z = 0.5f; vt[0].u = tu1; vt[0].v = tv0;
    vt[1].x = x1; vt[1].y = y0; vt[1].z = 0.5f; vt[1].u = tu0; vt[1].v = tv0;
    vt[2].x = x0; vt[2].y = y1; vt[2].z = 0.5f; vt[2].u = tu1; vt[2].v = tv1;
    vt[3].x = x1; vt[3].y = y1; vt[3].z = 0.5f; vt[3].u = tu0; vt[3].v = tv1;
    vita2d_draw_array_textured(tex, SCE_GXM_PRIMITIVE_TRIANGLE_STRIP, vt, 4, tint);
}

/* v140：tint 版是唯一实现，下面的无 tint 接口只是薄包装。
 * v163：facing_left 也收进同一条实现 —— 镜像和 tint 不能各写一遍，
 * 否则「半透明虚影 + 朝左」这种组合就会分叉成两种画法。 */
static int plant_sprite_draw_split_impl(const char *name, float cx, float bottom, float height,
                            double animation_time, int action, double action_time,
                            int gray, int foreground, int facing_left, unsigned int tint) {
    if (!plant_sprite_is_split(name) || height<=0) return 0;
    const PlantIdleProfile *idle = idle_profile_of(name);
    if (!idle) return 0;
    vita2d_texture *front=NULL,*back=NULL; int local=0,count=0,ready=0;
    const PlantActionProfile *active=plant_visual_profile(name,action);
    if (active) {
        AnimClip clip={active->name,active->frames,0,active->fps*plant_anim_action_scale(name),0,0};
        const char *path=active->path;
        png_sprite_cache_workset_context(name,1024+action,0,(float)clip.fps);
        png_sprite_cache_workset_layer(path,active->frames,anim_clip_frame(&clip,action_time),gray);
        ready=split_page(path,active->frames,anim_clip_frame(&clip,action_time),
                         &front,&back,&local,&count,gray);
    }
    if (!ready && !active) {
        AnimClip clip={idle->name,idle->frames,1,idle->fps*plant_anim_idle_scale(name),0,0};
        const char *path=idle->path;
        png_sprite_cache_workset_context(name,0,1,(float)clip.fps);
        png_sprite_cache_workset_layer(path,idle->frames,anim_clip_frame(&clip,animation_time),gray);
        ready=split_page(path,idle->frames,anim_clip_frame(&clip,animation_time),
                         &front,&back,&local,&count,gray);
    }
    if (!ready || count<=0) return 1;
    vita2d_texture *texture=foreground ? front : back;
    int width=vita2d_texture_get_width(texture)/count, th=vita2d_texture_get_height(texture);
    if(width<=0 || th<=0) return 1;
    float scale=height/(float)th;
    plant_record(texture,1);
    /* v313：压扁残影走这里时，两半（后/前）吃同一组倍率，壳也是整张饼。 */
    draw_page_slice(texture, cx, squash_top(bottom - height, height), (float)(local*width), 0.0f,
                    (float)width, (float)th, scale * s_squash_sx, scale * s_squash_sy,
                    tint, facing_left);
    return 1;
}

int plant_sprite_draw_split_tint(const char *name, float cx, float bottom, float height,
                                 double animation_time, int action, double action_time,
                                 int gray, int foreground, unsigned int tint) {
    return plant_sprite_draw_split_facing(name, cx, bottom, height, animation_time,
                                          action, action_time, gray, foreground, 0, tint);
}

int plant_sprite_draw_split(const char *name, float cx, float bottom, float height,
                            double animation_time, int action, double action_time,
                            int gray, int foreground) {
    return plant_sprite_draw_split_tint(name, cx, bottom, height, animation_time,
                                        action, action_time, gray, foreground,
                                        0xFFFFFFFFu);
}

void plant_sprite_prefetch_idle_loop(const char *plant_name) {
    const PlantIdleProfile *idle = idle_profile_of(plant_name);
    if (!idle) return;
    for (int frame = 0; frame < idle->frames; frame += 4)
        png_sprite_page_request_ex(idle->path, idle->frames, frame, 0);
}

void plant_sprite_prefetch(const char *plant_name, int gray) {
    if (!plant_name) return;
    const PlantIdleProfile *idle = idle_profile_of(plant_name);
    const char *path = idle ? idle->path : NULL;
    int frames = idle ? idle->frames : 0;
    if (!path && !strcmp(plant_name,"PlantPeaShooterSingle")) {
        path="plants_anim/PeaShooterSingle/Idle.png"; frames=25;
    }
    if (path) {
        int local=0,count=0;
        if (plant_sprite_is_split(plant_name)) {
            vita2d_texture *front=NULL,*back=NULL;
            (void)split_page(path,frames,0,&front,&back,&local,&count,gray);
        } else (void)png_sprite_page_ex(path,frames,0,&local,&count,gray);
    }
    /* v252：小喷菇丛的素材全部是 PlantPuffShroom 的别名，本名在 idle /
     * action 两张生成表里都没有条目，上面那段 path 分支拿不到东西
     * （idle_profile_of 返回 NULL）。而它一轮开火要在 1.08s 里连翻 Fire 的
     * 4 个分页（三株轮流，见上面的轮转分支），漏页那一拍会退回待机帧闪
     * 一下。选卡当帧把待机首页 + Fire 全部分页一起排进异步加载队列；
     * png_sprite_page_request_ex() 内部按页号去重，逐帧请求不会重复排队。 */
    if (puff_cluster_is(plant_name)) {
        const PlantIdleProfile *bi = idle_profile_of(PUFF_CLUSTER_BASE);
        const PlantActionProfile *bf =
            plant_visual_profile(PUFF_CLUSTER_BASE, PLANT_VISUAL_FIRE);
        if (bi) {
            int bl = 0, bc = 0;
            (void)png_sprite_page_ex(bi->path, bi->frames, 0, &bl, &bc, gray);
        }
        if (bf && bf->frames > 0)
            for (int f = 0; f < bf->frames; ++f)
                png_sprite_page_request_ex(bf->path, bf->frames, f, gray);
    }
    if (!strcmp(plant_name,"PlantSeaShroom")) {
        const PlantActionProfile *fire=plant_visual_profile(plant_name,PLANT_VISUAL_FIRE);
        if(fire)for(int f=0;f<fire->frames;f+=4)
            png_sprite_page_request_ex(fire->path,fire->frames,f,gray);
    }
    /* v139 咖啡豆：种下 0.583s 就要切化灰演出，而分页 PNG 是异步加载的 ——
     * 第一次化灰时若首页还没到，plant_sprite_draw_ex 会退回待机帧，
     * 看起来就是「先变回咖啡豆、再化灰」。选卡时就把它排进加载队列。
     * 帧数 15 必须与 plant_visual_action.c 里的 Crumble 条目一致。 */
    if (!strcmp(plant_name, "PlantCoffeebean")) {
        int coffee_local=0, coffee_count=0;
        (void)png_sprite_page_ex("plants_anim/Coffeebean/Crumble.png", 15, 0,
                                 &coffee_local, &coffee_count, gray);
    }
    /* v140 太阳神咖啡豆：种下 1.0417s 后要切化灰演出，
     * 同样不能让分页 PNG 的异步加载落后。
     * 帧数 25 必须与 plant_visual_action.c 里的 Crumble 条目一致。 */
    if (!strcmp(plant_name, "PlantSunGodBean")) {
        int god_local=0, god_count=0;
        (void)png_sprite_page_ex("plants_anim/SunGodBean/Crumble.png", 25, 0,
                                 &god_local, &god_count, gray);
    }
    /* v375 魅惑咖啡豆：化灰 0.625s，同样预加载避免首帧回退待机。
     * 帧数 15 与 plant_visual_action.c 的 Crumble 条目一致。 */
    if (!strcmp(plant_name, "PlantHypnoBean")) {
        int hypno_local=0, hypno_count=0;
        (void)png_sprite_page_ex("plants_anim/HypnoBean/Crumble.png", 15, 0,
                                 &hypno_local, &hypno_count, gray);
    }
    /* v158：长高版开火页（仙人掌族 UpFire / ShootingHigh）也排进加载队列。
     * 分页 PNG 是异步解码的，气球僵尸可能随时飘进来；若第一次对空开火时
     * 首页还没到，plant_sprite_draw_ex 会退回矮版待机帧，看起来就是
     * 「先矮一下再突然长高」。表外植物查不到 FIRE_UP profile，零开销。 */
    const PlantActionProfile *up = plant_visual_profile(plant_name, PLANT_VISUAL_FIRE_UP);
    if (up) {
        int up_local=0, up_count=0;
        (void)png_sprite_page_ex(up->path, up->frames, 0, &up_local, &up_count, gray);
    }
    /* v256：胆小菇的 Scared(13 帧，4 页) / Grow(10 帧，3 页) 是「僵尸走近的
     * 那一瞬间」才起的动作，分页 PNG 若还没解码完，第一拍会退回 Idle 帧
     * ——看起来就是先站直一下再趴下。和上面 FIRE_UP 同一套做法：选卡时把
     * 两条剪辑的所有分页一起排进异步队列（request 内部按页号去重）。
     * 状态页 ScaredIdle 的首页由下面 PLANT_STATE_CLIPS 的循环覆盖。 */
    {
        static const int scaredy_kinds[2] = { PLANT_VISUAL_SCARED,
                                              PLANT_VISUAL_SCARED_RISE };
        for (int k = 0; k < 2; ++k) {
            const PlantActionProfile *sc = plant_visual_profile(plant_name, scaredy_kinds[k]);
            if (!sc || sc->frames <= 0) continue;
            for (int f = 0; f < sc->frames; ++f)
                png_sprite_page_request_ex(sc->path, sc->frames, f, gray);
        }
    }
    /* v304：全息激光坚果的 Down / DownIdle / Up 是「挨了致命一击那一瞬间」
     * 才起的动作（玩家没有任何预兆），和上面胆小菇同一类问题：分页 PNG 若还没
     * 解码完，第一拍会退回 Idle 帧 —— 看起来就是先立着闪一下再塌。选卡时把
     * 三条剪辑的全部 21 页排进异步队列（request 内部按页号去重）。 */
    {
        static const int holo_kinds[3] = { PLANT_VISUAL_DOWN,
                                          PLANT_VISUAL_DOWN_IDLE,
                                          PLANT_VISUAL_UP };
        for (int k = 0; k < 3; ++k) {
            const PlantActionProfile *hd = plant_visual_profile(plant_name, holo_kinds[k]);
            if (!hd || hd->frames <= 0) continue;
            for (int f = 0; f < hd->frames; ++f)
                png_sprite_page_request_ex(hd->path, hd->frames, f, gray);
        }
    }
    /* v309：魔法系（第 10 章）的开火页都来自 plant_extra_actions.h。
     * 这张表是后补的生成表，不像主表 plant_action_catalog.h 那样在别处
     * 被整体排进预取队列 —— 第一次出手时 Shooting 页还在异步解码，
     * 会先闪一帧待机再跳过去。这几株要么由组件直接触发（坚果护卫长枪、
     * 荧光魅惑菇共鸣、魔法海蘑菇封印弹），要么首发极早（精灵小喷菇
     * 7.5s CD），把整条 FIRE 剪辑的页一次排进去最省事。
     * request 内部按 (path,page) 去重，逐株重复调用无副作用。 */
    {
        static const char *const magic_fire_prefetch[] = {
            "PlantGuardNut", "PlantHypnoShroomLight", "PlantSeaShroomMagic",
            "PlantPuffShroomElf", "PlantScaredyShroomElf",
        };
        for (unsigned i = 0; i < sizeof(magic_fire_prefetch)/sizeof(magic_fire_prefetch[0]); ++i) {
            if (strcmp(plant_name, magic_fire_prefetch[i])) continue;
            const PlantActionProfile *mf = plant_visual_profile(plant_name, PLANT_VISUAL_FIRE);
            if (!mf || mf->frames <= 0) break;
            for (int f = 0; f < mf->frames; ++f)
                png_sprite_page_request_ex(mf->path, mf->frames, f, gray);
            break;
        }
    }
    /* v314：精灵系的临终演出页（Scared / Fade）触发时刻不可预测
     * （受惊看僵尸、消散到 50 秒），首页没到就等于「什么都没播」。
     * Scared 已经由上面 v256 的 scaredy_kinds 循环覆盖（这株现在有
     * PLANT_VISUAL_SCARED 条目了），这里只补 Fade —— 不重复排队列，
     * request 内部虽按 (path,page) 去重，但重复遍历纯属浪费。 */
    if (!strcmp(plant_name, "PlantPuffShroomElf")) {
        const PlantActionProfile *ep = plant_visual_profile(plant_name, PLANT_VISUAL_FADE);
        if (ep && ep->frames > 0)
            for (int f = 0; f < ep->frames; ++f)
                png_sprite_page_request_ex(ep->path, ep->frames, f, gray);
    }
    /* v310：巫师南瓜施法页 156x124（Idle 是 134x124），20s 才第一次播。
     * 分页 PNG 异步解码，第一次施法时若首页还没到，会在待机帧上停一两拍
     * 再跳成抬手 —— 选卡当帧先排首页（4 帧 624x124），后 5 页在 1.75s 的
     * 演出里按需加载足够赶上；不像 v309 那几株那样整段排进队列，省显存。 */
    if (!strcmp(plant_name, "PlantPumpkinWizard")) {
        const PlantActionProfile *wf = plant_visual_profile(plant_name, PLANT_VISUAL_FIRE);
        if (wf && wf->frames > 0)
            png_sprite_page_request_ex(wf->path, wf->frames, 0, gray);
    }
    /* V162D：状态页是异步解码的。种下第一帧就是「空膛/土里」状态，
     * 若那时首页还没到会先闪一下 Idle（装填完成/成熟）再切回去。
     * 选卡时把该株的所有状态首页排进加载队列，每株最多 2 页。 */
#if PLANT_STATE_ENABLE
    for (int i = 0; i < PLANT_STATE_CLIP_COUNT; ++i) {
        const PlantStateClip *s = &PLANT_STATE_CLIPS[i];
        if (!strcmp(s->name, plant_name))
            png_sprite_page_request_ex(s->path, s->frames, 0, gray);
    }
    /* v284：受伤页也预取首页 —— 坚果几乎一定会在本关被打到半血，
     * 到那一刻才异步解码会先闪一帧满血 Idle。 */
    for (int i = 0; i < PLANT_DAMAGE_CLIP_COUNT; ++i) {
        const PlantStateClip *s = &PLANT_DAMAGE_CLIPS[i];
        if (!strcmp(s->name, plant_name))
            png_sprite_page_request_ex(s->path, s->frames, 0, gray);
    }
#endif
}

static int plant_sprite_draw_state_impl(const char *plant_name, float cx, float bottom,
                         float height, double animation_time, int action,
                         double action_time, int gray, int facing_left, unsigned int tint,
                         int state, float state_time) {
    if (!plant_name || height <= 0) return 0;
    /* ---- v246：小喷菇丛 = 一格三株，复用 PlantPuffShroom 的 Idle / Fire 页。
     * 必须放在 split 判定与 catalog 查表之前：plant_idle_catalog.h /
     * plant_action_catalog.h 都是生成表，新植物没有条目，走下去会直接
     * return 0 变成灰块。这里把同一个精灵入口按品字布局画 3 遍，
     * 传进去的是 PlantPuffShroom，不会再命中本分支（无递归）。
     * 战场本体、种植虚影、图鉴、禅境花园等所有走本入口的地方一起生效。 */
    if (puff_cluster_is(plant_name)) {
        const float shrink = PUFF_CLUSTER_SHRINK;   /* v251：整丛 80% */
        /* v252：三株轮流开火。action / action_time 是整株共享的一份
         * （Plant 结构不为丛加字段），所以只能按 PUFF_CLUSTER_TURNS 把开火
         * 时间轴均分：第 i 株只在 [i*turn, (i+1)*turn) 里播 Fire，并把整条
         * 剪辑压进自己这一窗（action_time 乘 N → 帧号仍从 0 走满到末帧），
         * 窗口外一律画待机。于是三株依次「噗」一下，而不是三张同时喷。
         * 除 FIRE 以外的动作不参与轮转，三株照旧同步播。 */
        double turn = 0.0;
        if (action == PLANT_VISUAL_FIRE) {
            const PlantActionProfile *fp =
                plant_visual_profile(PUFF_CLUSTER_BASE, PLANT_VISUAL_FIRE);
            if (fp && fp->fps > 0.0f && fp->frames > 0)
                turn = (double)fp->frames /
                       (double)(fp->fps *
                                plant_anim_action_scale(PUFF_CLUSTER_BASE)) /
                       (double)PUFF_CLUSTER_TURNS;
        }
        for (int i = 0; i < PUFF_CLUSTER_N; ++i) {
            int    sh_action = action;
            double sh_time   = action_time + PUFF_CLUSTER_PH[i] * 0.25;
            if (turn > 0.0) {
                double local = action_time - (double)i * turn;
                if (local <= 0.0 || local >= turn) {
                    sh_action = PLANT_VISUAL_IDLE;  /* 没轮到 / 已喷完 */
                    sh_time   = 0.0;
                } else {
                    sh_time = local * (double)PUFF_CLUSTER_TURNS;
                }
            }
            plant_sprite_draw_state_impl(PUFF_CLUSTER_BASE,
                cx + PUFF_CLUSTER_DX[i] * height * shrink,
                bottom + PUFF_CLUSTER_DY[i] * height * shrink,
                height * PUFF_CLUSTER_SC[i] * shrink,
                animation_time + PUFF_CLUSTER_PH[i],
                sh_action, sh_time,
                gray, facing_left, tint, state, state_time);
        }
        return 1;
    }
    /* ---- v267：盛水陶盆（PlantWaterPot）---------------------------------
     * 战斗里唯一一株「直接贴素材、没有烘焙 Idle 页」的植物。素材就是禅境
     * 花园那套 zen_v2/pot_water.png（13 帧水面微波，12fps）。
     *
     * 为什么必须在 catalog 查表**之前**返回：plant_idle_catalog.h 是生成表，
     * 新植物没有条目，往下走会命中 else return 0，战场只能退回图集坐标
     * （ax..ah 全 0 = 什么都画不出来）。
     *
     * 呼吸形变（用户 2026-11-13 指定「轻微弹性形变，制造呼吸效果」）：
     * 纵向按 sin 周期 ±2.2% 胀缩，横向反向收 55% 的幅度（近似等体积，
     * 盆被水顶起来的手感），底边锚定不动 —— 盆沿起伏、盆底不离地。
     * 周期 2.6 rad/s ≈ 2.4 秒一次，比心跳慢、比水面微波慢，看起来安静。
     * 水面微波仍走素材自己的 13 帧，两条时间轴互相独立。 */
    static int s_wpot_prefetched;
    if (!strcmp(plant_name, PLANT_WATER_POT_NAME)) {
        /* 13 帧 = 4 页，一次把 4 页全排进解码队列，循环播放时不再逐圈换页。
         * 与 scene_zen.c::zen_water_pot_prefetch() 同一手法（那里的页预算更紧）。 */
        if (!s_wpot_prefetched) {
            s_wpot_prefetched = 1;
            for (int f = 0; f < PLANT_WATER_POT_FRAMES; f += 4)
                png_sprite_page_request_ex(PLANT_WATER_POT_ART,
                                           PLANT_WATER_POT_FRAMES, f, 0);
        }
        double t = animation_time;
        int frame = (int)(t * PLANT_WATER_POT_FPS) % PLANT_WATER_POT_FRAMES;
        int local = 0, count = 0;
        vita2d_texture *wtex = plant_exact_page(PLANT_WATER_POT_ART,
                                                  PLANT_WATER_POT_FRAMES,
                                                  frame, &local, &count, gray);
        if (!wtex || count <= 0) return 1;   /* 已登记：页还在解码，本帧留空 */
        int fw = vita2d_texture_get_width(wtex) / count;
        int fh = vita2d_texture_get_height(wtex);
        if (fw <= 0 || fh <= 0) return 0;
        float breath = 1.0f + 0.022f * sinf((float)t * 2.6f);
        float dh = height * breath;
        /* 横向按素材宽高比走，再反向收 —— 纵向涨多少，横向就压回一半多一点。 */
        float dw = dh * (PLANT_WATER_POT_W / PLANT_WATER_POT_H)
                       * (1.0f - 0.55f * (breath - 1.0f));
        plant_record(wtex, 1);
        /* v313：压扁残影也会命中这里（盛水陶盆能种下去、能被车碾）。 */
        float dhs = dh * s_squash_sy, dws = dw * s_squash_sx;
        if(!s_probe)vita2d_draw_texture_tint_part_scale(wtex, cx - dws * 0.5f, bottom - dhs,
                                            (float)(local * fw), 0.0f,
                                            (float)fw, (float)fh,
                                            dws / (float)fw, dhs / (float)fh, tint);
        return 1;
    }
    /* Standalone uses (e.g. a carried or potted pumpkin) need both halves. */
    if (plant_sprite_is_split(plant_name)) {
        plant_sprite_draw_split_impl(plant_name,cx,bottom,height,animation_time,action,action_time,gray,0,facing_left,tint);
        return plant_sprite_draw_split_impl(plant_name,cx,bottom,height,animation_time,action,action_time,gray,1,facing_left,tint);
    }
    /* V162D：状态页只替换「待机基底」。一次性动作（FIRE/ATTACK）仍在
     * 下面优先取自己的 profile，开火动画不会被状态页吃掉。
     * PLANT_STATE_ENABLE=0 时 sc 恒为 NULL，整条路径退回改动前的
     * 「Idle 待机 + 动作覆盖」，逐像素等价。 */
    const PlantStateClip *sc = state_clip_of(plant_name, state);
    const PlantIdleProfile *profile = idle_profile_of(plant_name);
    AnimClip timing;
    const char *path;
    if (sc) {
        /* 状态页 fps 已是原作源帧率，不乘 idle_scale：那段倍率是
         * BodyIdle 播放组件的配置，不属于状态剪辑。 */
        timing = (AnimClip){sc->path, sc->frames, sc->loop, sc->fps, NULL, 0};
        path = sc->path;
    } else if (profile) {
        timing = (AnimClip){profile->name, profile->frames, 1,
                            profile->fps*plant_anim_idle_scale(plant_name), NULL, 0};
        path = profile->path;
    } else if (!strcmp(plant_name, "PlantPeaShooterSingle")) {
        timing = pea_idle;
        path = "plants_anim/PeaShooterSingle/Idle.png";
    } else return 0;
    png_sprite_cache_workset_context(plant_name,state,timing.loop,(float)timing.fps);
    int frame;
    if (sc && !sc->loop) {
        /* Charge / Rise 是一次性剪辑：按状态已播时间线性前进，到末帧停住，
         * 绝不回卷 —— 回卷会让上膛/出土看起来像反复抽搐。 */
        int f = (int)(state_time * sc->fps);
        frame = f < 0 ? 0 : (f >= sc->frames ? sc->frames - 1 : f);
    } else {
        frame = anim_clip_frame(&timing, sc ? (double)state_time : animation_time);
    }
    int local = 0, count = 0;
    vita2d_texture *texture = NULL;
    const PlantActionProfile *action_profile = plant_visual_profile(plant_name, action);
    if (action_profile) {
        AnimClip clip = {action_profile->name, action_profile->frames, 0,
                         action_profile->fps*plant_anim_action_scale(plant_name), 0, 0};
        const char *apath = action_profile->path;
        png_sprite_cache_workset_context(plant_name,1024+action,0,(float)clip.fps);
        int action_frame = anim_clip_frame(&clip, action_time);
        texture = plant_exact_page(apath, action_profile->frames, action_frame, &local, &count, gray);
        /* Fast actions can cross a four-frame page before it is decoded. */
        /* v376：>=24 而不是 >24 —— 恰好 24fps 的动作（豌豆向日葵 Fire
         * 25 帧 @12×2.0）此前被排除，末页（只剩 1 帧）来不及解码，收尾闪帧。 */
        if (clip.fps >= 24.0f && action_frame + 4 < action_profile->frames)
            png_sprite_page_request_ex(apath, action_profile->frames, action_frame + 4, gray);
    }
    if (!action_profile) texture = plant_exact_page(path, timing.frames, frame, &local, &count, gray);
    if (!texture || count <= 0) return 1; /* Registered: no card art while loading. */
    int width = vita2d_texture_get_width(texture) / count;
    int tex_height = vita2d_texture_get_height(texture);
    if (width <= 0 || tex_height <= 0) return 0;
    float scale = height / (float)tex_height;
    float draw_cx = cx, draw_top = bottom - height;
    /* v226：三叶大嘴花的 Attack(BiteChain) / Swallow 是宽画布页（221x167），
     * 旧 Idle 画布落在页内 (L,T)=(31,45)。这两条页由
     * tools/rebake_chomper_wide_canvas.py 重烘，目的是把 v193c 被 112x108
     * 画布硬切掉的上颚 / 吸尘器 / 右移的头补回来。这里把它们还原到与 Idle
     * 完全重合的像素坐标系：
     *   · scale 换回 height/108 —— 若沿用 height/tex_height 整株会缩小 0.65 倍；
     *   · cx 补 (R-L)/2，让旧画布左边界仍落在 cx - 56*scale；
     *   · top 上移 T，让旧画布顶边仍落在 bottom - height。
     * 判定只认「这株植物 + 页几何」：分页 PNG 异步解码未就绪时会回退到 Idle
     * 页（108 高），那条路径尺寸不匹配，自然走原逻辑，不会被误补偿。
     * Idle / Chew 状态页、world_size 与 anchor 两张表都不需要改。 */
    if (!strcmp(plant_name, CHOMPER_WIDE_PLANT) &&
        tex_height == CHOMPER_WIDE_H && width == CHOMPER_WIDE_W) {
        scale    = height / (float)CHOMPER_WIDE_BASE_H;
        draw_cx  = cx + 0.5f * (CHOMPER_WIDE_R - CHOMPER_WIDE_L) * scale;
        draw_top = bottom - height - CHOMPER_WIDE_T * scale;
    }
    /* v305：保护伞 Block（伞盖从 1 倍撑到约 3 倍）。页 = Idle 画布 ∪ 撑开
     * 包围盒，所以绘制时用 Idle 画布高做缩放基准、按 idle_l/idle_t 把 Idle
     * 画布还原到原位：第一帧与待机逐像素重合，后续帧撑开溢出到相邻格。
     * 没有这一步，整段 Block 会按大画布高归一化 —— 伞先缩小到 0.4 倍再张开，
     * 切换瞬间像被压扁了一下。 */
    if (action == PLANT_VISUAL_BLOCK) {
        const PlantBlockGeom *bg = NULL;
        for (unsigned i = 0; i < sizeof(PLANT_BLOCK_GEOMS)/sizeof(PLANT_BLOCK_GEOMS[0]); ++i)
            if (!strcmp(plant_name, PLANT_BLOCK_GEOMS[i].name)) { bg = &PLANT_BLOCK_GEOMS[i]; break; }
        if (bg && width == bg->w && tex_height == bg->h) {
            scale    = height / (float)bg->idle_h;
            draw_cx  = cx + (0.5f * bg->w - (bg->idle_l + 0.5f * bg->idle_w)) * scale;
            draw_top = bottom - height - bg->idle_t * scale;
        }
    }
    /* v314：精灵系的 Scared / Fade 页比 Idle 画布大（Scared 100x101 vs
     * 84x77：缩成一团时整只趴到地面线以下；Fade 48x51 vs 44x39：消散时
     * 往上飘）。公式与 v226 / v305 完全一致 —— 用 idle_h 做缩放基准、
     * 按 idle_l/idle_t 把 Idle 画布还原到原位 —— 但**不按 kind 判定**：
     * 这两条页的尺寸是该株独有的（Idle 页尺寸不同），按「名字 + 页几何」
     * 已经唯一确定，加 kind 判据反而会让以后新增的同画布剪辑漏补偿。
     * 页宽横向对称留白（L==R），所以 draw_cx 实际上仍等于 cx，
     * facing_left 绕 draw_cx 镜像也不会偏。
     * 分页 PNG 还没解码时这里拿到的是 Idle 页（尺寸不同），自然不命中。 */
    for (unsigned i = 0; i < sizeof(PLANT_ACTION_GEOMS)/sizeof(PLANT_ACTION_GEOMS[0]); ++i) {
        const PlantActionGeom *ag = &PLANT_ACTION_GEOMS[i];
        if (strcmp(plant_name, ag->name)) continue;
        if (width != ag->w || tex_height != ag->h) break;
        scale    = height / (float)ag->idle_h;
        draw_cx  = cx + (0.5f * ag->w - (ag->idle_l + 0.5f * ag->idle_w)) * scale;
        draw_top = bottom - height - ag->idle_t * scale;
        break;
    }
    plant_record(texture,1);
    /* v80：烘焙页已按屏幕像素密度输出，scale 恒为 1.0；再把左上角 snap 到
     * 整数像素，整张图就是 1:1 贴图，不再被 GPU 双线性插值糊掉。
     * v140：只把绘制换成 tint 版，战场传白色 = 与旧行为逐像素一致。 */
    /* v313：压扁残影（s_squash_sy<1）：同一帧、同一锚点，纵向塌下来，
     * 横向按 s_squash_sx（默认 1 = 保持原宽，「压扁」而不是「缩小」）。 */
    draw_page_slice(texture, draw_cx, squash_top(draw_top, (float)tex_height * scale),
                    (float)(local * width), 0.0f,
                    (float)width, (float)tex_height,
                    scale * s_squash_sx, scale * s_squash_sy, tint, facing_left);
    return 1;
}

/* Render-only identities avoid modifying Plant or checkpoint formats. */
typedef struct {const void *entity;uint64_t generation;} PInstance;
#define PINSTANCE_COUNT 2048
static PInstance pinstances[PINSTANCE_COUNT];
static uint64_t pinstance_clock,pinstance_bound;
static PInstance *plant_instance(const void *entity){
 if(!entity)return NULL;
 unsigned start=(unsigned)(((uintptr_t)entity>>4)&(PINSTANCE_COUNT-1));
 for(unsigned n=0;n<PINSTANCE_COUNT;n++){
  PInstance *p=&pinstances[(start+n)&(PINSTANCE_COUNT-1)];
  if(p->entity==entity)return p;
  if(!p->entity){p->entity=entity;p->generation=++pinstance_clock;return p;}
 }
 return NULL;
}
void plant_sprite_new_instance(const void *entity){PInstance *p=plant_instance(entity);if(p)p->generation=++pinstance_clock;}
void plant_sprite_forget_instance(const void *entity){plant_sprite_new_instance(entity);}
void plant_sprite_bind_instance(const void *entity){PInstance *p=plant_instance(entity);pinstance_bound=p?p->generation:0;}
/* Pose parameters only. Textures remain owned by the shared page cache. */
typedef struct {
 char name[64];int x,y,kind,valid,action,gray,state;
 double time,action_time;float state_time;unsigned stamp;
 uint64_t identity;
} PHold;
#define PHOLD_COUNT 1024
static PHold phold[PHOLD_COUNT];
static unsigned phold_clock;
void plant_sprite_reset_instances(void){memset(pinstances,0,sizeof(pinstances));memset(phold,0,sizeof(phold));pinstance_bound=0;}
static PHold *plant_hold(const char *name,float x,float y,int kind){
 if(!name || strlen(name)>=sizeof(phold[0].name))return NULL;
 int qx=pinstance_bound?0:(int)floorf(x*.25f),qy=pinstance_bound?0:(int)floorf(y*.25f);
 unsigned hash=2166136261u;
 for(const unsigned char *p=(const unsigned char*)name;*p;p++)hash=(hash^*p)*16777619u;
 hash^=(unsigned)qx*73856093u^(unsigned)qy*19349663u^(unsigned)kind*83492791u;
 hash^=(unsigned)pinstance_bound^(unsigned)(pinstance_bound>>32);
 PHold *old=NULL;
 for(unsigned n=0;n<PHOLD_COUNT;n++){
  PHold *h=&phold[(hash+n)&(PHOLD_COUNT-1)];
  if(h->name[0] && h->identity==pinstance_bound && h->x==qx && h->y==qy && h->kind==kind && !strcmp(h->name,name)){
   h->stamp=++phold_clock;return h;
  }
  if(!old || !h->name[0] || (int)(h->stamp-old->stamp)<0)old=h;
  if(!h->name[0])break;
 }
 memset(old,0,sizeof(*old));snprintf(old->name,sizeof(old->name),"%s",name);
 old->identity=pinstance_bound;old->x=qx;old->y=qy;old->kind=kind;old->stamp=++phold_clock;return old;
}
/* A preflight checks the whole composition before any GPU draw. It reuses
 * existing cache requests and never loads or waits. Front/back ordering stays
 * with the battle renderer; each pass requires the same exact page pair. */
static int plant_attempt(const char *name,float cx,float bottom,float height,double time,
 int action,double action_time,int gray,int facing_left,unsigned tint,int state,float state_time,int foreground){
 png_sprite_cache_workset_context(name,action?1024+action:state,action==0&&state==0,12.0f);
 /* A one-slice sprite (including an already paired shell pass) cannot leave
  * a partial composition. Avoid a second catalog/cache walk on the hot path. */
 if(!puff_cluster_is(name) && (foreground>=0 || !plant_sprite_is_split(name))){
  unsigned long long before=sprite_draw_stats_serial(1);
  int registered=foreground<0?
   plant_sprite_draw_state_impl(name,cx,bottom,height,time,action,action_time,gray,facing_left,tint,state,state_time):
   plant_sprite_draw_split_impl(name,cx,bottom,height,time,action,action_time,gray,foreground,facing_left,tint);
  return sprite_draw_stats_serial(1)!=before?1:registered?0:-1;
 }
 s_probe=1;s_probe_count=s_probe_pending=0;
 int registered=foreground<0?
  plant_sprite_draw_state_impl(name,cx,bottom,height,time,action,action_time,gray,facing_left,tint,state,state_time):
  plant_sprite_draw_split_impl(name,cx,bottom,height,time,action,action_time,gray,foreground,facing_left,tint);
 s_probe=0;
 if(!registered)return -1;
 if(s_probe_pending || !s_probe_count)return 0;
 if(foreground<0)plant_sprite_draw_state_impl(name,cx,bottom,height,time,action,action_time,gray,facing_left,tint,state,state_time);
 else plant_sprite_draw_split_impl(name,cx,bottom,height,time,action,action_time,gray,foreground,facing_left,tint);
 return 1;
}
static int plant_replay_attempt(const char *name,float cx,float bottom,float height,double time,
 int action,double action_time,int gray,int facing_left,unsigned tint,int state,float state_time,int foreground){
 png_sprite_cache_workset_replay(1);
 int result=plant_attempt(name,cx,bottom,height,time,action,action_time,gray,facing_left,tint,state,state_time,foreground);
 png_sprite_cache_workset_replay(0);return result;
}
static int plant_draw_continuous_profiled(const char *name,float cx,float bottom,float height,double time,
 int action,double action_time,int gray,int facing_left,unsigned tint,int state,float state_time,int foreground){
 PHold *last=plant_hold(name,cx,bottom,foreground<0?0:foreground+1);
 /* Bound plants are invalidated by new/forget_instance. Normal action
  * transitions reset animation clocks and must not discard the held pose. */
 if(!pinstance_bound && last && last->valid && time<last->time)last->valid=0;
 int ready=plant_attempt(name,cx,bottom,height,time,action,action_time,gray,facing_left,tint,state,state_time,foreground);
 if(ready==1){
  if(last){last->valid=1;last->time=time;last->action=action;last->action_time=action_time;
   last->gray=gray;last->state=state;last->state_time=state_time;}return 1;
 }
 if(last && last->valid && plant_replay_attempt(name,cx,bottom,height,last->time,last->action,
    last->action_time,last->gray,facing_left,tint,last->state,last->state_time,foreground)==1){
  sprite_draw_stats_hold(1,0);return 1;
 }
 /* Only a never-rendered instance may use its own resident idle to establish
  * a baseline. An established snapshot must never switch back to idle. */
 if((!last || !last->valid) && (action!=PLANT_VISUAL_IDLE || state!=PLANT_STATE_IDLE) &&
    plant_replay_attempt(name,cx,bottom,height,time,PLANT_VISUAL_IDLE,0,gray,facing_left,tint,PLANT_STATE_IDLE,0,foreground)==1){
  if(last){last->valid=1;last->time=time;last->action=PLANT_VISUAL_IDLE;last->action_time=0;last->gray=gray;last->state=PLANT_STATE_IDLE;last->state_time=0;}
  sprite_draw_stats_hold(1,0);return 1;
 }
 sprite_draw_stats_hold(1,1);
 /* Registered but pending is handled. Never request early placeholder art. */
 return ready<0?0:1;
}
static int plant_draw_continuous(const char *name,float cx,float bottom,float height,double time,
 int action,double action_time,int gray,int facing_left,unsigned tint,int state,float state_time,int foreground){
 unsigned long long t=sprite_profile_begin(SDS_PHASE_PLANT);
 int r=plant_draw_continuous_profiled(name,cx,bottom,height,time,action,action_time,gray,facing_left,tint,state,state_time,foreground);
 sprite_profile_end(SDS_PHASE_PLANT,t);return r;
}
int plant_sprite_draw_ex_facing_state(const char *name,float cx,float bottom,float height,double time,
 int action,double action_time,int gray,int facing_left,unsigned tint,int state,float state_time){
 return plant_draw_continuous(name,cx,bottom,height,time,action,action_time,gray,facing_left,tint,state,state_time,-1);
}

/* v313：碾压 / 砸击残影 —— 用「这一帧」而不是图集立绘。
 * 与 plant_sprite_draw_ex_facing_state() 是同一条绘制路径（同一页、同一帧、
 * 同一锚点），只在最后一步把缩放换成 (sx, sy)：sy=0.22 把整株压成薄饼，
 * sx=1 保持原宽，底边钉在原地不浮起。tint 只用来做 alpha 淡出（战场传
 * RGBA8(255,255,255,a)，三个通道都是 255 = 不改变任何颜色）。
 *
 * 刻意不走 ex_facing_state() 的 PHold 连续性缓存：残影是一次性绘制，
 * 不该参与「这一株上一帧画了什么」的判定，否则同一格的活植物会被它的
 * 快照顶掉一帧。 */
int plant_sprite_draw_squashed(const char *name, float cx, float bottom, float height,
                               double time, int action, double action_time,
                               int gray, int facing_left, int state, float state_time,
                               float sx, float sy, unsigned int tint) {
    s_squash_sx = (sx > 0.0f) ? sx : 1.0f;
    s_squash_sy = (sy > 0.0f) ? sy : 1.0f;
    int ok = plant_sprite_draw_state_impl(name, cx, bottom, height, time, action,
                                          action_time, gray, facing_left, tint,
                                          state, state_time);
    s_squash_sx = 1.0f;
    s_squash_sy = 1.0f;
    return ok;
}

int plant_sprite_draw_split_facing(const char *name,float cx,float bottom,float height,
 double time,int action,double action_time,int gray,int foreground,int facing_left,unsigned tint){
 return plant_draw_continuous(name,cx,bottom,height,time,action,action_time,gray,facing_left,tint,PLANT_STATE_IDLE,0,foreground);
}

/* V162D：没有战斗状态的调用点（禅境花园、图鉴、卡面、种植预览）仍走旧入口，
 * state=IDLE -> 与改动前逐像素一致。 */
int plant_sprite_draw_ex_facing(const char *plant_name, float cx, float bottom,
                         float height, double animation_time, int action,
                         double action_time, int gray, int facing_left, unsigned int tint) {
    return plant_sprite_draw_ex_facing_state(plant_name, cx, bottom, height,
                                             animation_time, action, action_time,
                                             gray, facing_left, tint,
                                             PLANT_STATE_IDLE, 0.0f);
}

int plant_sprite_draw_ex_tint(const char *plant_name, float cx, float bottom,
                              float height, double animation_time, int action,
                              double action_time, int gray, unsigned int tint) {
    return plant_sprite_draw_ex_facing(plant_name, cx, bottom, height, animation_time,
                                       action, action_time, gray, 0, tint);
}

int plant_sprite_draw_ex(const char *plant_name, float cx, float bottom,
                         float height, double animation_time, int action,
                         double action_time, int gray) {
    return plant_sprite_draw_ex_tint(plant_name, cx, bottom, height,
                                     animation_time, action, action_time, gray,
                                     0xFFFFFFFFu);
}

int plant_sprite_draw(const char *plant_name, float cx, float bottom,
                      float height, double animation_time, int action, double action_time) {
    return plant_sprite_draw_ex(plant_name, cx, bottom, height,
                                animation_time, action, action_time, 0);
}

/* v124：绕图像中心旋转绘制待机帧（坚果保龄球滚动用）。
 *
 * 原作保龄球没有专门的滚动动画，BowlingComponent.RollProcessing 每物理帧做的
 * 就是 sprite.Rotate(velocity.X / selfRotationDivisor) —— 把待机帧整体转起来。
 * 移植版的植物动画是「烘焙 png 页」而不是图集，所以旋转绘制也必须走同一套页：
 * 取待机首帧的 page，绘制换成 part_tint_scale_rotate（以图像中心为轴）。
 *
 * 返回 1 = 已处理（含「有待机页但还在加载」的静默情况），
 * 返回 0 = 这株植物没有待机页，调用方自行决定回退（保龄球会去找同族普通坚果）。 */
int plant_sprite_draw_rotated(const char *plant_name, float cx, float bottom,
                              float height, float angle, unsigned int tint) {
    if (!plant_name || height <= 0.0f) return 0;
    const PlantIdleProfile *profile = idle_profile_of(plant_name);
    if (!profile) return 0;
    AnimClip timing = {profile->name, profile->frames, 1,
                       profile->fps*plant_anim_idle_scale(plant_name), NULL, 0};
    int local = 0, count = 0;
    vita2d_texture *texture = png_sprite_page(profile->path, profile->frames,
                                              anim_clip_frame(&timing, 0.0), &local, &count);
    if (!texture || count <= 0) return 0;
    int width = vita2d_texture_get_width(texture) / count;
    int tex_height = vita2d_texture_get_height(texture);
    if (width <= 0 || tex_height <= 0) return 0;
    float scale = height / (float)tex_height;
    /* 旋转轴 = 图像中心（原作 Godot sprite 原点居中）：底边锚点往上半个高度。 */
    float cy = bottom - height * 0.5f;
    sprite_draw_stats_record(texture, 1);
    vita2d_draw_texture_part_tint_scale_rotate(texture, cx, cy,
        (float)(local * width), 0.0f, (float)width, (float)tex_height,
        scale, scale, angle, tint ? tint : RGBA8(255,255,255,255));
    return 1;
}

/* v163/v164：世界刻度绘制（禅境花园、图鉴这类没有战斗状态的场景）。
 * 和战场 plant_visual_pose() 共用 plant_world_size_catalog.h 的同一组数据，
 * 详细口径见 plant_sprite.h 的 PlantRenderPose。 */
void plant_render_defaults(PlantRenderPose *pose, const char *name,
                           float cx, float bottom, float unit, double time) {
    if (!pose) return;
    pose->name        = name;
    pose->cx          = cx;
    pose->bottom      = bottom;
    pose->unit        = unit;
    pose->time        = time;
    pose->facing_left = 0;
    pose->tint        = 0xFFFFFFFFu;
}

int plant_render_draw(const PlantRenderPose *pose) {
    if (!pose || !pose->name || pose->unit <= 0.0f) return -1;
    const PlantVisualSize *vs = plant_visual_size(pose->name);
    if (!vs || vs->canvas_h <= 0.0f) return -1;
    return plant_sprite_draw_ex_facing(pose->name,
                                       pose->cx + vs->dx * pose->unit,
                                       pose->bottom + vs->pad * pose->unit,
                                       vs->canvas_h * pose->unit,
                                       pose->time, 0, 0.0, 0,
                                       pose->facing_left, pose->tint);
}

/* ---- v316：辣椒小喷菇的卡面 -------------------------------------------
 * 这株在 pck 里没有 Custom0 卡面，scenes/plant_card_art.h 里也没有它的行
 * （那张表给的是图集坐标，不是路径，没法挂 `@hue50`）。照常走图集只会在
 * 艺术窗里留一片空白。
 *
 * 这里按本工程既有的「只画艺术窗内容、卡框由调用方先画」惯例（同
 * render.c::draw_puff_cluster_card / plant_card.c::draw_water_pot_card），
 * 把战场本体的**待机首帧**直接画进艺术窗：那一页挂的是 `@hue50` 色相变体，
 * 画出来就是红色小喷菇，与战场上看到的一致；不需要新素材、不需要重打数据包。
 *
 * 几何按母本小喷菇的画布 37x41 反推：艺术窗按整幅 64x64 的语义给，
 * 取画布高 = 窗高的 0.78、底边落在窗高 0.94 处 —— 视觉比例与原作卡面一致。
 * tint 透传（灰卡 / 飞卡淡出都要它），gray 走同一份页的降饱和变体（
 * `@hue50@gray`，见 png_sprite_cache.c::key_variant 的叠加剥离）。 */
#define JALA_PUFF_CARD_PLANT "PlantJalaPuffShroom"
int plant_draw_jala_puff_card(float x, float y, float width, float height,
                              int gray, unsigned int tint) {
    if (width <= 0.0f || height <= 0.0f) return 0;
    float art_h = height * 0.78f;
    float cx = x + width * 0.5f;
    float bottom = y + height * 0.94f;
    return plant_sprite_draw_ex_facing(JALA_PUFF_CARD_PLANT, cx, bottom, art_h,
                                       0.0, 0, 0.0, gray, 0, tint) ? 1 : 0;
}

