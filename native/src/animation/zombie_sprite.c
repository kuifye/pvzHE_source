/* zombie_sprite.c —— 僵尸独立外观运行时
 *
 * 懒加载 + LRU 淘汰的精灵条缓存；按僵尸状态（WALK/EAT/DEATH）选 clip，
 * 变体随机（由调用方传入 var）。无独立贴图的僵尸返回 0，调用方回退共享图。
 *
 * v53 起支持 **护甲装饰层（Packet 装饰叠加）**：
 *   杂交版的路障/铁桶/铁门僵尸没有自己的动画，战斗里播的是基础僵尸的动画，
 *   护甲是叠上去的一层。原作在基础僵尸动画里预置了 anim_cone / anim_bucket /
 *   anim_screendoor / axe 图层，默认关着不显示，挂上护甲时才 SetFliters 打开。
 *   提取时这些图层被单独抽成 <Base>_<Clip>__armor_<kind>.png（cell 与 body 条
 *   完全一致），所以运行时只要按**同一帧号**再画一次就能精确对位；
 *   护甲被打掉（armor_hp 归零）后就不再画 —— 这是它必须做成运行时叠加、
 *   而不是烘焙成一张图的原因。
 *
 * 索引常量 ZSCLIP / ZSPR / ZS_COUNT 由 bake_zombie_sprites.py 生成到
 * zombie_sprites_data.h（本文件在 zombie_sprite.h 之后包含它）。
 */
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "zombie_head_art.h"   /* v87：各僵尸原作头碎片查表 */
#include <ctype.h>
#include <zlib.h>
#include <vita2d.h>

#include "zombie_sprite.h"
#include "zombie_sprites_data.h"
#include "zombie_pogo_clips.h"
#include "zombie_vehicle_clips.h"
#include "reported_vehicle_death.h"
#include "giant_death_jaw.h"
#include "reported_render_geometry.h"
static const struct ZSClip *zs_vehicle_clip(int type,int st){
    if(type<0 || type>=ZS_COUNT || !ZSPR[type].folder)return NULL;
    static const char *names[]={"ZombieCatapult","ZombieCatapow","ZombieImppult","ZombieZambonipult","ZombieBalloonpult"};
    for(int i=0;i<5;++i)if(!strcmp(ZSPR[type].folder,names[i]))return &VEHICLE_CLIPS[i][st==ZS_VEHICLE_IDLE];
    return NULL;
}
int zombie_sprite_vehicle_fire_info(int type,int *frames,float *fps,int *event_frame){
    const struct ZSClip *c=zs_vehicle_clip(type,ZS_VEHICLE_THROW);if(!c)return 0;
    if(frames)*frames=c->frames;if(fps)*fps=c->fps;if(event_frame)*event_frame=c->event_frame;return 1;
}
static const struct ZSClip *zs_pogo_clip(int type) {
    if(type<0 || type>=ZS_COUNT || !ZSPR[type].folder)return NULL;
    static const char *names[]={"ZombiePogo","ZombiePogoDancer","ZombiePogoJackson","ZombiePogoball"};
    for(int i=0;i<4;++i)if(!strcmp(ZSPR[type].folder,names[i]))return &POGO_CLIPS[i];
    return NULL;
}
#include "zombie_trap_sizes.h"
#include "zombie_body_box.h"   /* v194：站立帧水平包围盒（碾压 / 车底阴影） */
#include "pixel_align.h"
#include "zombie_disco_extra.h"
#include "zombie_digger_extra.h"
#include "zombie_clip_catalog.h"
/* Extra clips are not elements of ZSCLIP: never subtract their pointers. */
static AnimClip zs_timing_value(const struct ZSClip *c){
    uintptr_t p=(uintptr_t)c,base=(uintptr_t)ZSCLIP;
    if(p>=base&&p-base<sizeof(ZSCLIP)&&(p-base)%sizeof(ZSCLIP[0])==0)
        return ZOMBIE_CLIPS[(p-base)/sizeof(ZSCLIP[0])];
    return (AnimClip){c->file,c->frames,c->loop,c->fps,NULL,0};
}

#include "texture_retire.h"
#include "animation_data_path.h"
#include "zombie_armor_visual.h"
#include "zombie_head_armor.h"   /* v148：橄榄球盔 / 安全帽的独立图层归属 */
#include "zombie_armor_art.h"    /* v189：护甲像素在画布里的底边比例表（生成物） */
#include "zombie_balloon_clips.h" /* v150：气球僵尸的飞行 / 破裂姿态条 */
#include "zombie_swan_clips.h"    /* v323：白天鹅升空姿态条（复用 ZBClip） */
#include "zombie_pea_clips.h"     /* v324c：植物头僵尸的待机/开火整帧条 */
enum { SWAN_UNKNOWN, SWAN_AVAILABLE, SWAN_MISSING };
static unsigned char swan_strip_state[ZSWAN_COUNT];
#include "zombie_bungi_clips.h"   /* v152：蹦极系的 Drop/Grab/Hold/Raise */
#include "zombie_dolphin_clips.h" /* v193h：海豚系的入水/滑行/跃起/上浮 */
#include "zombie_necro_clips.h"   /* v190：死灵法师的 Spawn 召唤动作 */
#include "zombie_garg_throw_clips.h" /* v225：巨人投掷（Fire）动作条 */
#include "png_sprite_cache.h"
#include "zombie_pose_atomic.h"
#include "sprite_atlas.h"
#include "sprite_draw_stats.h"
#include "sprite_quad.h"
#include "orig/td_zombie.h"
_Static_assert(sizeof(ZSCLIP)/sizeof(ZSCLIP[0]) == ZOMBIE_CLIP_COUNT, "stale clip catalog");

/* ---- v88：整帧乘色 / 压扁拉伸 ------------------------------------------
 * 杂交版 TowerDefenseCharacterBuffHypnoses.cs:117/185 的
 *   CHARM_COLOR = Color(0.83, 0.34, 0.81, 1)
 *   FrameMeshColorMultiplier => CHARM_COLOR
 * 是挂在整个 frame mesh 上的颜色乘数：本体、护甲装饰层、铁门前景层
 * 全部一起变紫红，不是只染某一张贴图。所以做成绘制期模块级乘色，
 * 由调用方在画某一只僵尸前 set、画完 reset（单线程逐只绘制，无并发）。
 * g_zs_sx/sy 则用于「被巨人砸扁」的短暂残影：横向拉宽、纵向压平，
 * 对应原版 Plant::Squish() / Zombie::SquishAllInSquare()。
 * 默认白色 + 1:1，未 set 的所有旧调用点行为完全不变。 */
static unsigned int g_zs_tint = 0xFFFFFFFFu;
static float g_zs_sx = 1.0f, g_zs_sy = 1.0f;
/* v171：剪影遍（地面阴影层）标记。1 = 只画不提交视觉状态。 */
static int g_zs_no_commit = 0;
/* v137：当前这只僵尸的分层外观状态位。与 tint/squash 一样是绘制期模块级
 * 状态，调用方必须 set -> draw -> reset 成对使用。默认 0 = 整帧旧路径。 */
static unsigned int g_zs_visual = 0;
/* 跨帧持续的外观开关（胡子彩蛋 / 水面行）。战斗层每只僵尸绘制时
 * 把它与瞬时状态（大蒜 GROSSOUT）合并后再 set_visual。 */
static unsigned int g_zs_global_visual = 0;

/* ---- v154：完整视觉状态（per-entity last-known-good frame）--------------
 *
 * 症状：某些僵尸动画停滞 / 回退，路障破损到 stage2 会闪回完好路障，
 * 偶尔整只变成共享 zombie_walk.png 的普通僵尸。根因不是模拟卡顿，而是
 * PSV 时代留下的精灵缓存节流：prepare() 每帧只解码 1 张 PNG，而绘制期
 * 一只僵尸要 2~4 层页；某层缺页时旧代码会
 *   ① body 借邻近页的一帧（动画停滞 / 回退）
 *   ② 护甲层 fallback 到 __armor_<kind> 完好条（阶段闪回）
 *   ③ 分层路径落回整帧路径 / 整帧路径 return 0 让调用方画共享图
 * —— 三者都是「宁可画错也不能不画」，用状态跳变换取不消失。
 *
 * 用户口径（v154）：**完整视觉状态优先**。任一图层页未就绪时，整只复用
 * 同一实体上一次组装成功的完整帧（同一 frame、同一护甲 stage、同一套
 * 图层），绝不逐层借帧、绝不换阶段、绝不回默认贴图。新状态的页继续
 * 排队，加载完成后再原子切换。
 *
 * 快照只存「决定性参数」(frame / stage / mode / visual)，不存纹理指针：
 * 回放时按这些参数重走原绘制代码重新查页。每帧查询都会刷新 LRU 时间
 * 戳（lookup() 内 ++g_seq），因此被引用的页天然保温，不会被 48MB 预算
 * 优先驱逐，也不会拿到已释放的纹理。
 *
 * 冷启动（该实体还没有任何完整状态）允许跳过缺失的可选层，只画 body，
 * 并把该次绘制标记为 degraded、不提交快照；等整套页齐了才成为基线。
 * 这样既不画错状态，也不会在开局长时间空白。
 *
 * v161：图鉴 / 待机 / 选卡 / 种子卡 / 草坪预览同样启用，改由
 * zombie_sprite_set_preview() 绑定稳定身份并落在独立的预览段槽位。
 * 此前这些路径没设实体，缺页时直接 return -1 什么都不画 —— 这正是用户
 * 看到的「整只精灵静默消失 / 闪烁」，不是动画停不住。
 */
/* v156：状态表按僵尸池槽位直接索引，容量与 ZOMBIE_COUNT 一一对应
 * （ZOMBIE_SPRITE_STATE_SLOTS 在 zombie_sprite.h，battle_render.c 有编译期
 * 断言）。不再用指针散列 + 8 次探测：320 槽 / 300 只同屏时散列接近满载，
 * 探测失败后「强制覆盖基槽」会静默丢弃别人的完整状态。 */
#define ZVS_SLOTS ZOMBIE_SPRITE_STATE_SLOTS
#define ZVS_PREVIEW_BASE ZVS_SLOTS
#define ZVS_PREVIEW_SLOTS ZOMBIE_SPRITE_PREVIEW_SLOTS
#define ZVS_TOTAL (ZVS_SLOTS + ZVS_PREVIEW_SLOTS)
#define ZVS_NO_STAGE (-9999)
/* Last actually presented pose, including special-strip clips. Its slot,
 * type and generation are owned by the enclosing ZVState; no independent
 * cache keyed by the same entity can outlive a slot reuse or transform. */
typedef struct {
    uint64_t identity;
    int valid,type,st,var,armor_alive,arm_off,imp_thrown;
    int facing_right;
    int in_pool, dolphin;      /* T39: replay MUST use the old clip context */
    float time,armor_ratio,cx,top,h;
    unsigned visual;
} ZHold;
typedef struct {
    const void *entity;
    uint64_t identity;         /* v156：槽位代际 generation；变化即新实体 */
    int type, st, var;
    int frame;                 /* 上次完整状态的全局帧号 */
    int stage;                 /* 上次完整状态的护甲阶段（-1 = 无阶段图） */
    int mode;                  /* 0 = 整帧路径, 1 = 分层路径 */
    unsigned int visual;
    int armor_alive;
    float armor_ratio;         /* 单调不增；上升说明槽位被新实体复用 */
    int arm_off;               /* v161：断臂/扔小鬼会换 body 条，回放必须复原 */
    int imp_thrown;
    int facing_right;          /* T37: never mix previous clip with new facing */
    int in_pool, dolphin;      /* T39: snapshot the clip environment */
    unsigned stamp;
    int valid;
    float cx,top,h;
    ZHold last_drawn; /* special/whole-pose fallback within this same entity */
} ZVState;
static ZVState g_zvs_states[ZVS_TOTAL];
static const void *g_zs_entity;
static int g_zs_slot = -1;
static uint64_t g_zs_identity;
static char g_zvs_preview_anchor;     /* 仅作非 NULL 实体哨兵，不解引用 */
static int g_zs_preview;
static uint64_t g_zs_preview_tag;
static unsigned g_zvs_stamp;
static unsigned g_zvs_failures;
static int g_draw_replayed;
/* T39: unlike "consumed", this means a FULL pose actually reached GPU. */
static int g_zs_pose_complete;
/* v191 / v193f：当前这只的「在水里 / 还骑着海豚」状态。
 * 由 zombie_sprite_set_pool / _set_dolphin 在绘制前设置，取条时读。 */
static int g_zs_in_pool;
static int g_zs_dolphin;

/* 按槽位直接索引。generation 不同 => 该槽已被新僵尸复用，旧快照必须
 * 整体作废（cold 重新组装），绝不继承上一只的动画。slot 非法时返回
 * NULL，由 draw_zombie_sprite 走显式失败分支：绝不覆盖他人槽，也绝不
 * 落回 v153 的借帧 / 默认图路径。 */
static ZVState *zvs_slot(const void *entity, int slot,
                         uint64_t identity, int type) {
    if (!entity || slot < 0 || slot >= ZVS_TOTAL) return NULL;
    ZVState *s = &g_zvs_states[slot];
    /* Transforming a zombie in-place changes the artwork without changing
     * generation. Treat type mismatches as a cold-start like slot reuse. */
    if ((s->valid || s->last_drawn.valid) &&
        !zombie_pose_same_identity(1, s->identity, s->type,
                                   identity, type))
        memset(s, 0, sizeof(*s));
    if (!s->valid && !s->last_drawn.valid) {
        s->entity = entity; s->identity = identity; s->type = type;
    }
    return s;
}
void zombie_sprite_set_entity(const void *entity, int slot, uint64_t identity) {
    g_zs_entity = entity;
    g_zs_slot = slot;
    g_zs_identity = identity;
    g_zs_preview = 0;
    /* v193f：战斗里每只僵尸绘制前都会显式设置池/骑乘状态，收尾（entity=NULL）
     * 时清掉，免得上一次战斗的「水里 / 骑海豚」漏到图鉴、禅境这些场景。 */
    if (!entity) {
        g_zs_in_pool = 0;
        g_zs_dolphin = 0;
    }
}

/* v161：预览身份在拿到 type 之后才最终确定（draw_zombie_sprite 内混入），
 * 这样同一绘制位翻页换僵尸时会自然冷启动，不会回放上一个条目的画面。 */
static uint64_t zvs_preview_identity(uint64_t tag, int type, int slot) {
    uint64_t h = tag ^ (uint64_t)(unsigned)(slot + 1) * 0x9E3779B97F4A7C15ULL;
    h ^= (uint64_t)(unsigned)(type + 1) * 0xBF58476D1CE4E5B9ULL;
    return h | 1ULL;
}
void zombie_sprite_set_preview(int index, uint64_t tag) {
    if (index < 0) index = 0;
    if (index >= ZVS_PREVIEW_SLOTS) index %= ZVS_PREVIEW_SLOTS;
    g_zs_entity = &g_zvs_preview_anchor;
    g_zs_slot = ZVS_PREVIEW_BASE + index;
    g_zs_identity = 0;
    g_zs_preview = 1;
    g_zs_preview_tag = tag ? tag : 1ULL;
}
unsigned zombie_sprite_state_failures(void) { return g_zvs_failures; }

typedef struct {
    int active;                /* 本帧启用完整状态决议 */
    int replay;                /* 正在回放上一次状态 */
    int cold;                  /* 该实体还没有完整状态 */
    int degraded;              /* 本帧跳过了缺失的可选层，不可提交 */
    int complete;              /* 本次绘制组装出了完整状态 */
    int force_frame;           /* >=0 覆盖 anim_clip_frame */
    int force_stage;           /* != ZVS_NO_STAGE 覆盖护甲阶段 */
    int frame, stage, mode;
} ZVSResolve;
static ZVSResolve g_zvs;

/* v161：只校验身份（generation / 预览 identity）与类型。
 * 实体身份已由 (slot, generation) 唯一确定，状态/护甲变化不该成为「放弃
 * 回放」的理由 —— 旧版在这里挡掉护甲血量上升与死亡态切换，结果这些最
 * 容易伴随缺页发生的时刻恰恰整只消失。正确行为是停在上一个完整画面，
 * 直到新状态的页全部就绪再切换（回放统一使用 sn-> 参数，不会画错状态）。 */
static int zvs_compatible(const ZVState *s, uint64_t identity, int type) {
    if (!s->valid || s->identity != identity) return 0;
    return zombie_pose_same_identity(s->valid, s->identity, s->type,
                                     identity, type);
}


void zombie_sprite_set_tint(unsigned int tint) { g_zs_tint = tint; }
void zombie_sprite_set_squash(float sx, float sy) {
    g_zs_sx = sx > 0.01f ? sx : 1.0f;
    g_zs_sy = sy > 0.01f ? sy : 1.0f;
}
void zombie_sprite_set_no_commit(int on) { g_zs_no_commit = on ? 1 : 0; }
void zombie_sprite_set_visual(unsigned int flags) { g_zs_visual = flags & ZVIS_LAYER_MASK; }
unsigned int zombie_sprite_visual(void) { return g_zs_visual; }
void zombie_sprite_set_global_visual(unsigned int flags) {
    g_zs_global_visual = flags & ZVIS_LAYER_MASK;
}
unsigned int zombie_sprite_global_visual(void) { return g_zs_global_visual; }

/* 哪些 folder 已经有分层素材。tools/bake_zombie_layers.py 是单角色增量
 * 烘焙，跑通一个就在这里加一个；共用 ZombieNormal 身体资源的
 * ZombieNormalCone / Bucket / Flag 等会随 folder 自动获得分层能力。
 *
 * v146：植物头变体（ZombieNormalPeaShooter / ZombieImpPuffShroom …）也走
 * 分层路径 —— 它们有 __nohead（纯身体）+ __planthead（独立植物头），
 * 由 tools/bake_plant_head_layers.py 落盘。名单来自 zombie_head_data.h 的
 * ZOMBIE_PLANT_HEADS（按 td_packet 配方生成，51 个）。没烘层条的变体在
 * 找不到页时自然回退整帧条，所以这里不需要额外的开关。 */
static const char *const kLayerFolders[] = { "ZombieNormal" };
int zombie_sprite_has_layers(int type) {
    if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
    for (size_t i = 0; i < sizeof(kLayerFolders)/sizeof(kLayerFolders[0]); ++i)
        if (!strcmp(ZSPR[type].folder, kLayerFolders[i])) return 1;
    return zombie_head_is_plant(ZSPR[type].folder);
}

void zsprite_backend_stats(unsigned *native_ok, unsigned *native_fail) {
    if (native_ok) *native_ok = 0;
    if (native_fail) *native_fail = 0;
}
void zsprite_png_cache_stats(unsigned *loads, unsigned *failures) {
    png_sprite_cache_stats(loads, failures);
}
/* Optional compact atlases for a small set of high-use body clips. Metadata
 * and file integrity are checked at startup; missing data uses PNG pages. */
typedef struct {
    const char *type_name, *clip, *directory;
    unsigned frames;
    unsigned char data[4096];
    SpriteAtlas atlas;
    int ready;
} ZombieAtlasClip;
static ZombieAtlasClip g_atlases[] = {
    {"ZombieNormal", "zombies/ZombieNormal/ZombieNormal_Walk1.png", "ZombieNormal_Walk1",47},
    {"ZombieNormal", "zombies/ZombieNormal/ZombieNormal_Eat.png", "ZombieNormal_Eat",40},
    {"ZombieNormal", "zombies/ZombieNormal/ZombieNormal_Death1.png", "ZombieNormal_Death1",39},
    {"ZombieGargantuar", "zombies/ZombieGargantuar/ZombieGargantuar_Walk.png", "ZombieGargantuar_Walk",49},
    {"ZombieGargantuar", "zombies/ZombieGargantuar/ZombieGargantuar_Smash.png", "ZombieGargantuar_Smash",33},
    {"ZombieGargantuar", "zombies/ZombieGargantuar/ZombieGargantuar_Death.png", "ZombieGargantuar_Death",59},
};
#if 0 /* Retired experimental atlas backend: old ux0 files may have stale art. */
static void zombie_atlas_init(ZombieAtlasClip *entry) {
    char path[160], relative[128];
    entry->ready=0;
    int len=snprintf(relative,sizeof(relative),"assets/game/atlas/%s/frames.bin",entry->directory);
    if(len<0 || len>=(int)sizeof(relative) || !animation_data_path(path,sizeof(path),relative)) return;
    FILE *f=fopen(path,"rb"); if(!f) return;
    size_t n=fread(entry->data,1,sizeof(entry->data),f); int extra=fgetc(f); fclose(f);
    if(extra!=EOF || !sprite_atlas_open(&entry->atlas,entry->data,n) || entry->atlas.count!=entry->frames) return;
    for(unsigned page=0;page<entry->atlas.page_count;++page) {
        len=snprintf(relative,sizeof(relative),"assets/game/atlas/%s/atlas_%03u.png",entry->directory,page);
        if(len<0 || len>=(int)sizeof(relative) || !animation_data_path(path,sizeof(path),relative)) return;
        f=fopen(path,"rb"); if(!f) return;
        unsigned char chunk[4096]; uLong crc=crc32(0L,Z_NULL,0); size_t got;
        while((got=fread(chunk,1,sizeof(chunk),f))>0) crc=crc32(crc,chunk,(uInt)got);
        int failed=ferror(f); fclose(f);
        if(failed || (unsigned)crc!=sprite_atlas_page_crc32(&entry->atlas,page)) return;
    }
    entry->ready=1;
}
#endif
void zsprite_init(void) {
    png_sprite_cache_init();
    /* PNG pages are the authoritative backend. Do not revive an older atlas
     * just because its self-contained CRC and metadata are internally valid. */
    for(unsigned i=0;i<sizeof(g_atlases)/sizeof(g_atlases[0]);++i) g_atlases[i].ready=0;
}
void zsprite_shutdown(void) { png_sprite_cache_shutdown(); }

/* ---- v191 泳池：水中优先游泳条 -------------------------------------
 * 原版 Zombie::StartWalkAnim():
 *     else if (mInPool && ... && aBodyReanim->TrackExists("anim_swim"))
 *         PlayZombieReanim("anim_swim", ...);
 * 也就是「有 swim 条才换，没有的继续用 walk」。素材里只有 11 只有
 * SwimWalk（海豚系 + 少数变体），22 只有 SwimDeath —— 普通僵尸没有，
 * 它们在水里就是 walk + 下沉（原版也是这么表现的）。
 *
 * 取条按文件名精确匹配 `<Folder>_SwimWalk.png`，并缓存 ZSCLIP 下标：
 * zs_pick 是每帧每僵尸的热路径，不能每帧扫 785 条。 */

static int zs_pool_suffix(int st) {
	if (st == ZS_WALK) return 0;
	if (st == ZS_EAT) return 1;
	if (st == ZS_DEATH) return 2;
	return -1;
}

static const struct ZSClip *zs_pool_clip(int type, int st) {
	int k = zs_pool_suffix(st);
	if (k < 0) return NULL;
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return NULL;
	static short cache[ZS_COUNT][3];      /* 0 = 未查，-1 = 没有，>0 = 下标 + 1 */
	short *slot = &cache[type][k];
	if (*slot) return (*slot > 0) ? &ZSCLIP[*slot - 1] : NULL;
	static const char *const SUF[3] = { "SwimWalk", "SwimEat", "SwimDeath" };
	char want[96];
	int n = snprintf(want, sizeof(want), "%s_%s.png", ZSPR[type].folder, SUF[k]);
	*slot = -1;
	if (n > 0 && n < (int)sizeof(want)) {
		for (int i = 0; i < ZOMBIE_CLIP_COUNT; ++i) {
			const char *slash = ZSCLIP[i].file ? strrchr(ZSCLIP[i].file, '/') : NULL;
			if (slash && !strcmp(slash + 1, want)) {
				*slot = (short)(i + 1);
				return &ZSCLIP[i];
			}
		}
	}
	return NULL;
}

static const struct {
    const char *folder; struct ZSClip swim; float surface_y;
} SNORKEL_SURFACE[] = {
    {"ZombieSnorkle",{"zombies/snorkel/ZombieSnorkle_Swim.png",7,1,12.0f,-1},199.0f},
    {"ZombieSnorkleTanglekelp",{"zombies/snorkel/ZombieSnorkleTanglekelp_Swim.png",7,1,12.0f,-1},198.0f},
    {"ZombieSnorkleDoomTanglekelp",{"zombies/snorkel/ZombieSnorkleDoomTanglekelp_Swim.png",7,1,12.0f,-1},198.0f},
};
static const struct ZSClip *snorkel_swim_clip(int type){
    if(type<0||type>=ZS_COUNT||!ZSPR[type].folder)return NULL;
    for(unsigned i=0;i<sizeof(SNORKEL_SURFACE)/sizeof(SNORKEL_SURFACE[0]);++i)
        if(!strcmp(ZSPR[type].folder,SNORKEL_SURFACE[i].folder))return &SNORKEL_SURFACE[i].swim;
    return NULL;
}
static const struct ZSClip *snorkel_rise_clip(int type){
 if(type<0 || type>=ZS_COUNT || !ZSPR[type].folder)return NULL;
 static short cached[ZS_COUNT];short *slot=&cached[type];
 if(!*slot){char want[128];snprintf(want,sizeof(want),"%s_UpToEat.png",ZSPR[type].folder);*slot=-1;
  for(int i=0;i<ZOMBIE_CLIP_COUNT;i++){const char*p=ZSCLIP[i].file?strrchr(ZSCLIP[i].file,'/'):NULL;if(p&&!strcmp(p+1,want)){*slot=(short)(i+1);break;}}}
 return *slot>0?&ZSCLIP[*slot-1]:NULL;
}
float zombie_sprite_snorkel_rise_sec(int type){const struct ZSClip*c=snorkel_rise_clip(type);return c&&c->fps>0?(float)c->frames/c->fps:1.0f;}
void zombie_sprite_set_pool(int in_pool) { g_zs_in_pool = in_pool ? 1 : 0; }
void zombie_sprite_set_dolphin(int on) { g_zs_dolphin = on ? 1 : 0; }

/* v193f：海豚僵尸在水面「骑海豚」那条 clip。
 * 文件名固定为 <Folder>_DolphinWalk.png（pck 里 5 只海豚系都有，39 帧）。
 * 只服务 ZS_WALK：啃食仍走 SwimEat，死亡仍走 SwimDeath。 */
static const struct ZSClip *zs_dolphin_clip(int type) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return NULL;
	static short cache[ZS_COUNT];         /* 0 = 未查，-1 = 没有，>0 = 下标 + 1 */
	short *slot = &cache[type];
	if (*slot) return (*slot > 0) ? &ZSCLIP[*slot - 1] : NULL;
	*slot = -1;
	char want[96];
	int n = snprintf(want, sizeof(want), "%s_DolphinWalk.png", ZSPR[type].folder);
	if (n > 0 && n < (int)sizeof(want)) {
		for (int i = 0; i < ZOMBIE_CLIP_COUNT; ++i) {
			const char *slash = ZSCLIP[i].file ? strrchr(ZSCLIP[i].file, '/') : NULL;
			if (slash && !strcmp(slash + 1, want)) {
				*slot = (short)(i + 1);
				return &ZSCLIP[i];
			}
		}
	}
	return NULL;
}

/* v193：取「陆上」那条 clip。
 *
 * 护甲层是**独立叠加层**，不跟 body 条绑定；但护甲条的路径一直是按当前
 * body 条名拼的（zs_armor_path(c->file, ...)），于是身体换成 SwimWalk 之后
 * 会去找 ZombieX_SwimWalk__armor_cone_stageN.png —— 绝大多数僵尸没有这张图
 * （烘焙器只给「确实有该图层」的条出图，实测 11 只有 SwimWalk 的僵尸里
 * 只有 ZombieFatGold 有 SwimWalk 护甲），结果就是「水里没戴路障」。
 *
 * 这里提供「忽略水中替换、拿陆上走路条」的入口，让护甲层有自己的基准条。
 * 不能再调 zs_pick 里那套逻辑重写一遍 —— 撑杆跳/迪斯科的 ZS_WALK 目录里
 * 混了 SwimWalk 条，按名取条的规则必须和 zs_pick 完全一致，所以直接复用，
 * 只是把 g_zs_in_pool 临时关掉。 */
static const struct ZSClip *zs_pick(int type, int st, int var);   /* 定义在后面 */

static const struct ZSClip *zs_clip_land(int type, int st) {
	int saved = g_zs_in_pool;
	g_zs_in_pool = 0;
	const struct ZSClip *c = zs_pick(type, st, 0);
	g_zs_in_pool = saved;
	return c;
}

typedef struct {
    const int *types;
    int count;
} ZombiePageRoster;

/* An animation directory may be shared by multiple zombie definitions.
 * Recognize reviewed replacements by filename, using the same sprite folder. */
static int zombie_page_outside_roster(const char *key, const void *context) {
    const ZombiePageRoster *roster = context;
    const char *folder;
    const char *fixed_type = NULL;
    char end;
    /* 共享资源目录：一个目录服务多个僵尸定义，文件名带僵尸名前缀，
     * 归属按 basename 判定。这些判断必须排在通用 "zombies/" 之前，
     * 否则 "zombies/snorkel/..." 会被当成僵尸名 "snorkel"。 */
    if (!strncmp(key, "zombies/bobsledteam/", sizeof("zombies/bobsledteam/") - 1)) {
        fixed_type = "ZombieBobsledTeam";
    } else if (!strncmp(key, "zombies/screendoor/", sizeof("zombies/screendoor/") - 1)) {
        fixed_type = "ZombieNormalScreendoor";
    } else if (!strncmp(key, "zombies/snorkel/", sizeof("zombies/snorkel/") - 1) ||
               !strncmp(key, "zombies/vehicle_death/", sizeof("zombies/vehicle_death/") - 1) ||
               !strncmp(key, "zombies/giant_death_p8/", sizeof("zombies/giant_death_p8/") - 1) ||
               !strncmp(key, "zombies/duckrider/", sizeof("zombies/duckrider/") - 1)) {
        const char *base = strrchr(key, '/');
        if (!base || strncmp(base + 1, "Zombie", 6)) return 0;
        folder = base + 1;
        end = '_';
    } else if (!strncmp(key, "zombies/", 8)) {
        folder = key + 8;
        end = '/';
    } else {
        return 0;
    }

    for (int i = 0; i < roster->count; ++i) {
        int type = roster->types[i];
        if (type < 0 || type >= ZS_COUNT) continue;
        if (fixed_type) {
            if (!strcmp(fixed_type, TD_ZOMBIE_DEFS[type].name)) return 0;
            continue;
        }
        const char *name = ZSPR[type].folder;
        if (!name) continue;
        size_t len = strlen(name);
        if (!strncmp(folder, name, len) && folder[len] == end) return 0;
    }
    return 1;
}

void zombie_sprite_prune_level_pages(const int *types, int count) {
    if (count <= 0) return;
    ZombiePageRoster roster = {types, count};
    png_sprite_cache_drop_matching(zombie_page_outside_roster, &roster);
}

static int zs_dolphisn(int type) {
    return type>=0 && type<ZS_COUNT && ZSPR[type].folder &&
           !strcmp(ZSPR[type].folder,"ZombieDolphiSN");
}

/* These are phases, not random walk variants. In particular, never draw
 * the submerged head on land, or choose UpToEat for a sustained bite. */
static const struct ZSClip *dolphisn_clip(const struct ZSpr *z,int st) {
    const int walk = st==ZS_WALK || st==ZS_WALK_NOARM;
    if (!walk && st!=ZS_EAT && st!=ZS_EAT_NOARM && st!=ZS_ATTACK) return NULL;
    const char *suffix=walk ? (g_zs_in_pool && !g_zs_dolphin ? "_SwimWalk.png" :
                               g_zs_dolphin ? "_DolphinWalk.png" : "_Walk.png")
                            : (g_zs_in_pool ? "_SwimEat.png" : "_Eat.png");
    int base=walk ? ZS_WALK : ZS_EAT;
    for (int i=0;i<z->clip_count[base];++i) {
        const struct ZSClip *c=&ZSCLIP[z->clip_start[base]+i];
        const char *tail=c->file ? strrchr(c->file,'_') : NULL;
        if (tail && !strcmp(tail,suffix)) return c;
    }
    return NULL;
}

static const struct ZSClip *zs_pick(int type, int st, int var) {
    if(st==ZS_SNORKEL_SWIM)return snorkel_swim_clip(type);
    if(type>=0 && type<ZS_COUNT && ZSPR[type].folder && !strcmp(ZSPR[type].folder,"ZombieBobsledTeam")){
        static const struct ZSClip drive={"zombies/bobsledteam/Drive.png",24,1,12.0f,-1};
        static const struct ZSClip broken={"zombies/bobsledteam/Broken.png",1,0,12.0f,-1};
        return (st==ZS_DEATH||st==ZS_DEATH_NOARM)?&broken:&drive;
    }
    if(type>=0 && type<ZS_COUNT && ZSPR[type].folder &&
       !strcmp(ZSPR[type].folder,"ZombieDuckRider") && (st==ZS_WALK || st==ZS_WALK_NOARM))
        return &DUCKRIDER_CLIPS[g_zs_in_pool?1:0].clip;
    if(type>=0&&type<ZS_COUNT&&ZSPR[type].folder&&(st==ZS_DEATH||st==ZS_DEATH_NOARM)){
        for(unsigned i=0;i<sizeof(REPORTED_VEHICLE_DEATH)/sizeof(REPORTED_VEHICLE_DEATH[0]);i++)
            if(!strcmp(ZSPR[type].folder,REPORTED_VEHICLE_DEATH[i].folder))return &REPORTED_VEHICLE_DEATH[i].clip;
    }
	if (type < 0 || type >= ZS_COUNT || st < 0 || st >= ZS_NSTATES) return NULL;
	const struct ZSpr *z = &ZSPR[type];
	if (!z->folder) return NULL;
    if (zs_dolphisn(type)) {
        const struct ZSClip *exact=dolphisn_clip(z,st);
        if (exact) return exact;
    }
	/* v193f：还骑着海豚、且已经在水里时不潜水 —— 水面滑行用 DolphinWalk 条，
	 * 优先于下面的 SwimWalk 替换（骑乘姿势本身就是「浮在水上」的）。
	 * 岸上仍用普通 Walk：原作海豚是入水才冒出来的（Walk 条里没有海豚）。 */
	if (g_zs_dolphin && g_zs_in_pool && st == ZS_WALK) {
		const struct ZSClip *dw = zs_dolphin_clip(type);
		if (dw) return dw;
	}
	/* v191：水中的走路 / 啃食 / 死亡优先用游泳条（找不到就照常往下走） */
	if (g_zs_in_pool) {
        int swim_state=st;
        if(!strncmp(ZSPR[type].folder,"ZombieSnorkle",13)){
            if(st==ZS_EAT_NOARM)swim_state=ZS_EAT;
            else if(st==ZS_WALK_NOARM)swim_state=ZS_WALK;
        }
		const struct ZSClip *sw = zs_pool_clip(type, swim_state);
		if (sw) return sw;
	}
	int c0 = z->clip_start[st], cn = z->clip_count[st];
	/* v62：断肢态没有专属条时退到基础态（没做 __noarm 素材的僵尸照常绘制）。
	 * 有素材时必须用 NOARM 条 —— 那条是按 DamagePoint 配置重新合成的
	 * （关小臂 + 上臂换白骨截面），不是简单少画一条胳膊。 */
	if (cn <= 0 && (st == ZS_WALK_NOARM || st == ZS_EAT_NOARM)) {
		st = (st == ZS_WALK_NOARM) ? ZS_WALK : ZS_EAT;
		c0 = z->clip_start[st]; cn = z->clip_count[st];
	}
	if (cn <= 0 && st == ZS_DEATH_NOARM) {
		st = ZS_DEATH;
		c0 = z->clip_start[st]; cn = z->clip_count[st];
	}
	if (cn <= 0) {                       /* 该态无 clip */
		if (st == ZS_DEATH) return NULL; /* 死亡态不回退 */
		if (st == ZS_ATTACK) {
			st = ZS_EAT;
			c0 = z->clip_start[st];
			cn = z->clip_count[st];
		}
		if (cn <= 0) {
			st = ZS_WALK;
			c0 = z->clip_start[st];
			cn = z->clip_count[st];
		}
	}
	if (cn <= 0) return NULL;
	/* The current battle maps are land. Polevaulter's catalog also contains
	 * SwimWalk; do not randomly select the swimming clip for a land zombie. */
	if (st == ZS_WALK && z->folder &&
		(!strcmp(z->folder, "ZombiePolevaulter") || !strcmp(z->folder, "ZombieDisco"))) {
		const char *wanted = !strcmp(z->folder, "ZombieDisco") ? "ZombieDisco_Walk.png" : "ZombiePolevaulter_Walk.png";
		for (int i = 0; i < cn; ++i) {
			const char *path = ZSCLIP[c0 + i].file;
			const char *base = path ? strrchr(path, '/') : NULL;
			if (base && !strcmp(base + 1, wanted))
				return &ZSCLIP[c0 + i];
		}
	}
	/* v182：气球僵尸的**地面**啃食必须是 Eat，不能吃到 FlyEat。
	 * 该族的 ZS_EAT 有两条 —— <F>_Eat.png（落地）与 <F>_FlyEat.png（挂着气球啃）。
	 * 飞行啃食本来由独立状态 ZS_BALLOON_FLY_EAT 负责，地面这条却仍按 zvar
	 * 在两条里随机取，于是「气球已破、站在地上的」僵尸有一半概率播飞行姿态，
	 * 就是玩家报的「进食时偶尔变成飞行气球」。
	 * 按文件名精确锁到 <folder>_Eat.png；找不到就退回原逻辑（宁可不动）。 */
	if (st == ZS_EAT && z->folder && !strncmp(z->folder, "ZombieBalloon", 13)) {
		char want[96];
		int wn = snprintf(want, sizeof(want), "%s_Eat.png", z->folder);
		if (wn > 0 && wn < (int)sizeof(want)) {
			for (int i = 0; i < cn; ++i) {
				const char *path = ZSCLIP[c0 + i].file;
				const char *slash = path ? strrchr(path, '/') : NULL;
				if (slash && !strcmp(slash + 1, want)) return &ZSCLIP[c0 + i];
			}
		}
	}
	/* v182：梯子僵尸的「有梯子 / 无梯子」两套动作。
	 *
	 * ZS_WALK 的两条是 [LadderWalk, Walk]，ZS_EAT 却是 [Eat, LadderEat] ——
	 * 生成器按**文件名字母序**排 clip，两个状态的顺序正好相反。于是拿同一个
	 * zvar 当变体号就会出现「走路扛着梯子、啃植物时梯子没了」这种自相矛盾的画面。
	 *
	 * 这里改成按名字取，`var` 只当开关用（0 = 有梯子，非 0 = 梯子已掉）。
	 * 调用侧在生成时固定 zvar=0、梯子被打掉/吸走时置 1（battle_zombies.c /
	 * battle_damage.c / battle_plants.c），渲染与帧数因此自动一致
	 * （两套条帧数相同：Walk 47 / Eat 24）。
	 *
	 * 名字有两个坑：ZombieLadderFB 的素材名拼成 `LaderWalk`（少一个 d），
	 * ZombieLadderPult 压根只有 Walk 一条。所以按候选名逐个试，
	 * 都不中就落回原来的 var 索引逻辑，绝不返回空。
	 */
	if (z->folder && !strncmp(z->folder, "ZombieLadder", 12) &&
	    (st == ZS_WALK || st == ZS_EAT)) {
		int gone = (var != 0);
		char cand[2][96];
		int nc = 0;
		snprintf(cand[nc++], 96, "%s%s", z->folder,
		         st == ZS_WALK ? (gone ? "_Walk.png" : "_LadderWalk.png")
		                       : (gone ? "_Eat.png"  : "_LadderEat.png"));
		if (st == ZS_WALK && !gone)      /* 素材名笔误：LaderWalk */
			snprintf(cand[nc++], 96, "%s_LaderWalk.png", z->folder);
		for (int k = 0; k < nc; ++k) {
			for (int i = 0; i < cn; ++i) {
				const char *path = ZSCLIP[c0 + i].file;
				const char *slash = path ? strrchr(path, '/') : NULL;
				if (slash && !strcmp(slash + 1, cand[k])) return &ZSCLIP[c0 + i];
			}
		}
	}
	if (var < 0) var = 0;
	if (var >= cn) var %= cn;
	/* 死亡态固定第 0 条（= death_priority 排第一的 Death / Death1）。
	 * 不能跟着 zvar 随机：zvar 是给 walk 姿势做「同种僵尸略有差异」的，
	 * 而一个僵尸往往有 2 条死亡动画（Death1 是标准倒地，
	 * Death2 是另一套倒地/化灰），跟着随机会出现「同样打死的普通僵尸，
	 * 一半播死亡动画 A、一半播 B」，看起来就是死亡动画不对。
	 * 原版 TowerDefenseZombie 死亡也是固定走 Death 状态机，不随机。 */
	if (st == ZS_DEATH || st == ZS_DEATH_NOARM) var = 0;
	return &ZSCLIP[c0 + var];
}

const AnimClip *zombie_sprite_clip(int type, int st, int var) {
    const struct ZSClip *c = zs_pick(type, st, var);
    if(!c)return NULL;
    static AnimClip extra[sizeof(REPORTED_VEHICLE_DEATH)/sizeof(REPORTED_VEHICLE_DEATH[0])];
    for(unsigned i=0;i<sizeof(extra)/sizeof(extra[0]);i++)if(c==&REPORTED_VEHICLE_DEATH[i].clip){
        extra[i]=zs_timing_value(c);return &extra[i];
    }
    static AnimClip duck_timing[sizeof(DUCKRIDER_CLIPS)/sizeof(DUCKRIDER_CLIPS[0])];
    for(unsigned i=0;i<sizeof(duck_timing)/sizeof(duck_timing[0]);++i)if(c==&DUCKRIDER_CLIPS[i].clip){
        duck_timing[i]=zs_timing_value(c);return &duck_timing[i];
    }
    return &ZOMBIE_CLIPS[c-ZSCLIP];
}

/* The old native event adapters were inactive in the tested PNG build.
 * Return unavailable so battle continues to use its existing PNG timing. */
int zombie_sprite_native_death_anim(int type,int var,int *frames,float *fps) {
    (void)type; (void)var; (void)frames; (void)fps; return 0;
}
int zombie_sprite_native_event_time(int type,int st,int var,const char *command,
        double *event_time,double *duration) {
    (void)type; (void)st; (void)var; (void)command; (void)event_time; (void)duration; return 0;
}
int zombie_sprite_native_events(int type,int st,int var,double from,double to,
        int include_start,const char *command,uint64_t *count,double *duration) {
    (void)type; (void)st; (void)var; (void)from; (void)to; (void)include_start;
    (void)command; (void)count; (void)duration; return 0;
}
const AnimClip *zombie_sprite_clip_named(int type, const char *name) {
    if (type < 0 || type >= ZS_COUNT || !name || !ZSPR[type].folder) return NULL;
    char prefix[160];
    int n = snprintf(prefix, sizeof(prefix), "zombies/%s/", ZSPR[type].folder);
    if (n < 0 || n >= (int)sizeof(prefix)) return NULL;
    for (size_t i = 0; i < ZOMBIE_CLIP_COUNT; ++i)
        if (!strncmp(ZSCLIP[i].file, prefix, (size_t)n) &&
            !strcmp(ZOMBIE_CLIPS[i].name, name)) return &ZOMBIE_CLIPS[i];
    return NULL;
}

int zombie_sprite_anim(int type, int st, int var, int *frames, float *fps) {
	return zombie_sprite_anim_ev(type, st, var, frames, fps, NULL);
}

int zombie_sprite_anim_ev(int type, int st, int var, int *frames, float *fps,
                          int *event_frame) {
	const struct ZSClip *c = (st==ZS_SNORKEL_RISE || st==ZS_SNORKEL_DIVE) ? snorkel_rise_clip(type) : st==ZS_POGO ? zs_pogo_clip(type) :
        (st==ZS_VEHICLE_THROW || st==ZS_VEHICLE_IDLE) ? zs_vehicle_clip(type,st) : zs_pick(type, st, var);
	if (!c) return 0;
	if (frames) *frames = c->frames;
	if (fps)    *fps = (c->fps > 0.0f) ? c->fps : 12.0f;
	if (event_frame) *event_frame = c->event_frame;
	return 1;
}

static void zombie_sprite_prefetch_walk(int type, int in_pool, int dolphin, int variant);
/* T22: newborn animation's first page can be queued before draw(), instead
 * of waiting for workset observation on the following frame. The resolver is
 * exactly the same zs_pick() used for rendering, including pool/dolphin clips.
 * The cache owns queue de-duplication and the shared two-page frame limit. */
void zombie_sprite_prefetch_spawn(int type, int in_pool, int dolphin, int variant) {
    if (!png_sprite_cache_warm() || !png_sprite_cache_policy() ||
        !png_sprite_cache_lookahead() || !png_sprite_cache_prefetch_room()) return;
    zombie_sprite_prefetch_walk(type, in_pool, dolphin, variant);
}

void zombie_sprite_prefetch_wave(int type, int in_pool, int flight) {
    if (type < 0 || type >= ZS_COUNT || !png_sprite_cache_prefetch_room()) return;
    if (!flight) {
        zombie_sprite_prefetch_walk(type, in_pool, 0, 0);
        return;
    }
    const ZSwanSet *set = zombie_swan_set(ZSPR[type].folder);
    if (set && swan_strip_state[set-ZSWAN] != SWAN_MISSING)
        png_sprite_cache_prefetch_page(set->fly.file, set->fly.frames, 0, 0);
}

static void zombie_sprite_prefetch_walk(int type, int in_pool, int dolphin, int variant) {
    int saved_pool = g_zs_in_pool, saved_dolphin = g_zs_dolphin;
    g_zs_in_pool = !!in_pool;
    g_zs_dolphin = !!dolphin;
    const struct ZSClip *clip = zs_pick(type, ZS_WALK, variant);
    g_zs_in_pool = saved_pool;
    g_zs_dolphin = saved_dolphin;
    if (clip && clip->file && clip->frames > 0)
        png_sprite_cache_prefetch_page(clip->file, clip->frames, 0, 0);
}

int zombie_sprite_has_attack(int type) {
	if (type < 0 || type >= ZS_COUNT) return 0;
	const struct ZSpr *z = &ZSPR[type];
	if (!z->folder) return 0;
	return (z->clip_count[ZS_ATTACK] > 0) ? 1 : 0;
}

float zombie_sprite_world_h(int type) {
	if (type < 0 || type >= ZS_COUNT) return 0.0f;
	const struct ZSpr *z = &ZSPR[type];
	if (!z->folder) return 0.0f;
	return z->world_h;
}

/* v152：站立姿态在**素材原生像素**下有多高。
 *
 * 图鉴详情立绘固定按 142px 画（ALM_ZOMBIE_ART_HEIGHT），于是 scale = 142/ref_h。
 * 小鬼那批素材本体只有 76~92px 高，142/82 = 1.73 —— 整只被插值放大 73%，
 * 用户报的「小鬼统一糊」就是这个；ZombieBed 1.36、鬼影跳棋 1.12、ZombieFlag
 * 1.40 同理。反过来 1.2 倍余量重烘过的大僵尸 ref_h 已经 >= 142，本来就 1:1。
 * 所以调用方按「不超过 ref_h」取立绘高，任何一行都不会再放大。 */
float zombie_sprite_ref_h(int type) {
	if (type < 0 || type >= ZS_COUNT) return 0.0f;
	const struct ZSpr *z = &ZSPR[type];
	if (!z->folder) return 0.0f;
	return z->ref_h;
}

/* v100：冰冻冰壳的实测贴合尺寸（脚宽 / 脚中心偏移，均以渲染高归一）。
 * 表由 tools/gen_zombie_trap_sizes.py 离线量出来，见 zombie_trap_sizes.h。 */
int zombie_sprite_trap_box(int type, float h, float *out_w, float *out_dx) {
	if (type < 0 || type >= ZS_COUNT) return 0;
	if (ZTRAP_W[type] <= 0.0f) return 0;
	if (out_w) *out_w = ZTRAP_W[type] * h;
	if (out_dx) *out_dx = ZTRAP_DX[type] * h;
	return 1;
}

/* v194：站立中帧的水平包围盒（宽 / 中心偏移，均以渲染高归一）。
 * 表由 tools/gen_zombie_body_box.py 离线量出来，见 zombie_body_box.h。
 * 车类（雪橇车 / 床车 / 冰车）的精灵又扁又长，用身高当唯一尺度会同时
 * 低估「车头探出多远」（碾压判定）和「车底该多宽」（阴影椭圆）。 */
int zombie_sprite_body_box(int type, float h, float *out_w, float *out_dx) {
	if (type < 0 || type >= ZS_COUNT) return 0;
	if (ZBODY_W[type] <= 0.0f) return 0;
	if (out_w) *out_w = ZBODY_W[type] * h;
	if (out_dx) *out_dx = ZBODY_DX[type] * h;
	return 1;
}

/* v13x：所有「按体型缩放」的路径共用同一个基准。
 * 表里 ref_h 恒 > 0；万一表项损坏 / index 落到 folder=NULL 的空项，
 * 旧代码在 part_rect / scale_for 里退化成 1.0f，于是 scale = h/1.0
 * ≈ 186，25x22 的头碎片被画成 4650x4092 像素（用户报的「死亡瞬间
 * 头异常大」）；而 draw_zombie_sprite 同场景兜底是 th，身体却正常。
 * 统一用 world_h 量级兜底，三处口径一致且 scale 仍在 1 附近。 */
static float zs_ref_h(int type) {
	if (type < 0 || type >= ZS_COUNT) return 1.0f;
	const struct ZSpr *z = &ZSPR[type];
	if (z->ref_h > 0.0f) return z->ref_h;
	if (z->world_h > 0.0f) return z->world_h;
	return 1.0f;
}

/* Signed foot displacement: the median bottom of the authored head-only
 * Swim loop sits on the waterline, independent of ordinary zombie sinking. */
float zombie_sprite_snorkel_water_offset(int type,float height){
    if(type<0||type>=ZS_COUNT||!ZSPR[type].folder)return 0.0f;
    for(unsigned i=0;i<sizeof(SNORKEL_SURFACE)/sizeof(SNORKEL_SURFACE[0]);++i)
        if(!strcmp(ZSPR[type].folder,SNORKEL_SURFACE[i].folder))
            return (ZSPR[type].foot_y-SNORKEL_SURFACE[i].surface_y)*height/zs_ref_h(type);
    return 0.0f;
}

/* ---- v148：头部护甲件（橄榄球盔 / 安全帽）------------------------------
 * 路障/铁桶/铁门这类护甲是 td_packet 的独立配方（ZSPR.armor），而橄榄球盔
 * 和安全帽是**僵尸本体自带的护甲位**：每只僵尸的 ArmorData.res 里
 * fliterAllDictionary 写明「Helmet -> zombie_football_helmet」这样一条映射，
 * 护甲血量与三个破损阶段在 Registry/Armor/Config/<Kind>.res。
 *
 * 烘焙期（tools/bake_head_armor_layers.py）按同一规则产出
 *   <Folder>_<Clip>__armor_<kind>_stage<0|1|2>.png
 * 归属写在 zombie_head_armor.h（生成表），运行时在这里合并两种来源：
 * 有 ZSPR.armor 就用它（路障/铁桶/铁门/板斧），否则查头部护甲表。
 */
static const char *zs_armor_kind(int type) {
	if (type < 0 || type >= ZS_COUNT) return 0;
	const struct ZSpr *z = &ZSPR[type];
	if (z->armor && z->armor[0]) return z->armor;
    /* Base Ladder/FB carry a split armor page. Hybrid ladder variants still
     * carry the ladder in their body; zs_armor_visible distinguishes them by
     * the existing split-armor registry instead of hiding the whole family. */
	if (z->folder && !strncmp(z->folder, "ZombieLadder", 12)) return "ladder";
	return z->folder ? zombie_head_armor_kind(z->folder) : 0;
}

/* 哪些护甲件烘了 stage0/1/2 三张破损图。铁门（screendoor）没有阶段图，
 * 落到 -1 走无后缀那条；路障/铁桶/头盔/安全帽都有。
 * 阈值来自各 Kind 的 stagePersontage，全是 0.666 / 0.333。 */
static int zs_armor_has_stages(const char *kind) {
	/* 这些护甲的烘焙器都产 stage0/1/2 三张（见 tools/bake_armor_split.py）。
	 * 漏一个的后果不是「退回完好」，而是 stage 路径拼不出来、护甲整层消失，
	 * 所以新增护甲种类时必须同时加到这张表。 */
	static const char *const kHasStages[] = {
		"cone", "bucket", "axe",
		"helmet", "blackhelmet", "specialhelmet", "cathelmet",
		"helmetep", "helmetmagnet", "helmetportal", "helmetnano",
		"helmetdiamond", "gargantuargdhelmet",
		"hardhat", "workerhardhat",
		"ladder", "barrow", "paper", "target",
		"hat", "hatfarmer", "hatgold", "chess",
	};
	if (!kind) return 0;
	for (int i = 0; i < (int)(sizeof(kHasStages) / sizeof(kHasStages[0])); ++i)
		if (!strcmp(kind, kHasStages[i])) return 1;
	return 0;
}

/* 这一帧到底画不画护甲层。
 *
 * armor_alive 来自 armor_hp > 0：路障/铁桶/橄榄球盔/安全帽都有血量，扣光就消失。
 *
 * 兜底那条是给「有独立护甲图层、但数值表 armor 仍为 0」的类型留的：
 * 若也按 armor_alive 判定，护甲层会从「烘在身体里」直接变成「永远不画」。
 * 所以**本体没有护甲血量的类型，护甲层视为不可摧毁，一直画 stage0**。
 *
 * v182 已给安全帽补上 100 血（td_zombie.h 从本体挪 100 过去，总量不变），
 * 所以矿工/工人现在走正常分支；兜底仍保留给以后新拆层但没配血量的类型。 */
static int zs_armor_visible(int type, int armor_alive) {
	const char *akind = zs_armor_kind(type);
    /* Avoid drawing a second ladder only for variants that were NOT split. */
	if (akind && !strcmp(akind, "ladder") &&
        !zombie_head_armor_kind(ZSPR[type].folder)) return 0;
	if (armor_alive) return 1;
	if (!akind) return 0;
	if (type >= 0 && type < TD_ZOMBIE_DEF_COUNT && TD_ZOMBIE_DEFS[type].armor > 0.0f)
		return 0;
	return 1;
}

int zombie_sprite_has_armor(int type) {
	return zs_armor_kind(type) ? 1 : 0;
}

/* ---- v62：肢体碎片 ---- */
int zombie_sprite_has_part(int type, int which) {
	if (type < 0 || type >= ZS_COUNT) return 0;
	const struct ZSpr *z = &ZSPR[type];
	if (!z->folder) return 0;
	if (which != ZS_PART_HEAD && which != ZS_PART_ARM) return 0;
	if (z->part[which * 4] >= 0.0f) return 1;
	/* v87：ZSPR 没烘出 part 不等于没有头 —— anime_extract 给 118 个
	 * 僵尸都单独导出了各自的头，只是当时没进 VPK。这里只给 HEAD 补位，
	 * ARM 仍按原规则（没 part 就不掉胳膊）。 */
	if (which == ZS_PART_HEAD) return zombie_head_lookup(z->folder, NULL);
	return 0;
}

int zombie_sprite_part_rect(int type, int which, float cx, float top, float h,
                            float out[4]) {
	if (!zombie_sprite_has_part(type, which)) return 0;
	const struct ZSpr *z = &ZSPR[type];
	float scale = h / zs_ref_h(type);
	float cellx = cx - z->ref_cx * scale;
	float celly = (top + h) - z->foot_y * scale;
	if (z->part[which * 4] < 0.0f) {
		/* v87：改用独立导出的原作头 bbox（烘焙像素，与 ZSPR.part 同尺度） */
		float bb[4];
		if (which != ZS_PART_HEAD || !zombie_head_lookup(z->folder, bb)) return 0;
		out[0] = cellx + bb[0] * scale;
		out[1] = celly + bb[1] * scale;
		out[2] = bb[2] * scale;
		out[3] = bb[3] * scale;
		return 1;
	}
	out[0] = cellx + z->part[which * 4 + 0] * scale;
	out[1] = celly + z->part[which * 4 + 1] * scale;
	out[2] = z->part[which * 4 + 2] * scale;
	out[3] = z->part[which * 4 + 3] * scale;
	return 1;
}

float zombie_sprite_scale_for(int type, float h) {
	if (type < 0 || type >= ZS_COUNT) return 1.0f;
	/* v13x：与 draw_zombie_sprite / part_rect 同源，禁止退化成 h/1.0。 */
	return h / zs_ref_h(type);
}

int draw_zombie_part(int type, int which, float x, float y, float scale,
                     float rad, int alpha) {
    return draw_zombie_part_ex(type, which, x, y, scale, rad, alpha, g_zs_visual);
}

/* v137：碎片版本必须跟随「抛出瞬间」的头版本，否则会出现
 * 「僵尸顶着恶心脸，掉下来的却是普通头」/「有胡子却掉个光下巴」。
 * 所以 flags 由 Zombie.prt_visual[] 在 throw_part 时快照，不走模块级状态。 */
int draw_zombie_part_ex(int type, int which, float x, float y, float scale,
                        float rad, int alpha, unsigned int visual) {
	if (!zombie_sprite_has_part(type, which)) return 0;
	const struct ZSpr *z = &ZSPR[type];
	char rel[160];
	const char *nm = (which == ZS_PART_ARM) ? "arm" : "head";
	const char *suffix = "";
	if (which == ZS_PART_HEAD && zombie_sprite_has_layers(type)) {
		int gross = (visual & ZVIS_GROSSOUT) != 0;
		int mus   = (visual & ZVIS_MUSTACHE) != 0;
		if (gross && mus)      suffix = "_grossout_mustache";
		else if (gross)        suffix = "_grossout";
		else if (mus)          suffix = "_mustache";
	}
	int n;
	if (which == ZS_PART_HEAD && z->part[0] < 0.0f)
		/* v87：ZSPR 没 part 的头走独立导出的原作图 */
		n = snprintf(rel, sizeof(rel), "zombie_heads/%s__head%s.png",
		             z->folder, suffix);
	else
		n = snprintf(rel, sizeof(rel), "zombies/%s/%s__%s%s.png",
		             z->folder, z->folder, nm, suffix);
	if (n <= 0 || n >= (int)sizeof(rel)) return 0;
	vita2d_texture *t = png_sprite_texture_urgent(rel, 1);
	if (!t && suffix[0]) {
		/* 还没烘出该变体碎片的 folder：退回原图，绝不让碎片凭空消失。 */
		if (which == ZS_PART_HEAD && z->part[0] < 0.0f)
			n = snprintf(rel, sizeof(rel), "zombie_heads/%s__head.png", z->folder);
		else
			n = snprintf(rel, sizeof(rel), "zombies/%s/%s__%s.png",
			             z->folder, z->folder, nm);
		if (n > 0 && n < (int)sizeof(rel)) t = png_sprite_texture_urgent(rel, 1);
	}
	if (!t) return 0;
	float tw = (float)vita2d_texture_get_width(t);
	float th = (float)vita2d_texture_get_height(t);
	/* v13x 保险丝：碎片缩放脱离合理区间时退回 1，绝不画出满屏的头。 */
	if (!(scale > 0.05f && scale < 8.0f)) scale = 1.0f;
	float w = tw * scale, hh = th * scale;
	/* 绕自身中心旋转：vita2d 的 rotate 版本把传入坐标当作**图像中心**兼支点
	 * （顶点按 ±w/2/±h/2 建在原点、旋转后再平移到该点）。这里 (x,y) 是左上角，
	 * 所以直接传中心点即可；早先「先算旋转后的左上角再传」= 偏移施加两次，
	 * 断肢会绕着自身坐标画小圆弧。 */
	float cxx = x + w * 0.5f, cyy = y + hh * 0.5f;
    sprite_draw_stats_record(t,0);
	vita2d_draw_texture_part_tint_scale_rotate(t, cxx, cyy, 0.0f, 0.0f, tw, th,
	                                           scale, scale, rad,
	                                           RGBA8(255, 255, 255, alpha));
	return 1;
}

/* 由 body 条路径推出护甲条路径：
 *   zombies/ZombieNormal/ZombieNormal_Walk1.png
 *     -> zombies/ZombieNormal/ZombieNormal_Walk1__armor_cone.png */
static int zs_armor_path(const char *body, const char *armor, int stage, char *out, int cap) {
	const char *dot = strrchr(body, '.');
	int n;
	if (!dot) return 0;
	int stem = (int)(dot - body);
	/* Damaged-body frames share the same armor timeline and geometry. */
	if (stem >= 7 && !strncmp(dot - 7, "__noarm", 7)) stem -= 7;
	if (stage >= 0)
		n = snprintf(out, cap, "%.*s__armor_%s_stage%d%s", stem, body, armor, stage, dot);
	else
		n = snprintf(out, cap, "%.*s__armor_%s%s", stem, body, armor, dot);
	return (n > 0 && n < cap) ? 1 : 0;
}

void zombie_sprite_request_preview(int type) {
    const struct ZSClip *clip = zs_pick(type, ZS_WALK, 0);
    if (!clip || !clip->file || clip->frames <= 0) return;
    png_sprite_page_request_ex(clip->file, clip->frames, 0, 0);
    const char *kind = zs_armor_kind(type);
    char path[160];
    if (kind && zs_armor_path(clip->file, kind, zs_armor_has_stages(kind) ? 0 : -1,
                              path, sizeof(path)))
        png_sprite_page_request_ex(path, clip->frames, 0, 0);
}

/* Additional precomposed body and foreground pages use the same frame cells. */
static int zs_suffix_path(const char *body, const char *suffix, char *out, int cap) {
    /* v324c：ThreePeater 曾在这里被改道到 fixes/threepeater/ 的一套 11-21
     * 旧页（三个头朝右、没有茎，且只在 loose 目录、pak 里没有）。v324b 已把
     * 正确的 __planthead 页打进标准路径，特判删掉，统一走同名后缀。 */
	const char *dot = strrchr(body, '.');
	if (!dot) return 0;
	int n = snprintf(out, cap, "%.*s__%s%s", (int)(dot-body), body, suffix, dot);
	return n > 0 && n < cap;
}


/* v154：严格取某一层的目标帧。只接受目标帧所在页，绝不借邻近页。
 * 返回 NULL 且 *ok=1 = 该层在这套素材里确认不存在（可选层）；
 * *ok=0 = 页仍在加载中，调用方必须整只回放上一次完整状态。 */
static vita2d_texture *zvs_page(const char *path, int frames, int frame,
                                int *local, int *page_frames, int *ok) {
    const char *original = path;
    *ok = 1;
retry_page:
    png_sprite_cache_workset_layer(path,frames,frame,0);
    vita2d_texture *ready=png_sprite_page_cached(path,frames,frame,local,page_frames);
    if(ready)return ready;
    int state = png_sprite_page_state(path, frames, frame);
    /* Preserve rare legacy-strip semantics while keeping hot pages one lookup. */
    if (state == PNG_PAGE_RESIDENT)
        return png_sprite_page_cached(path, frames, frame, local, page_frames);
    if (state == PNG_PAGE_ABSENT) {
        /* Older full packs may contain the original clip without the
         * reviewed copy. Keep the same zombie, action, frame and stage. */
        if (path != original) {
            path = original;
            goto retry_page;
        }
        return NULL;
    }
    /* PENDING：持续排队，否则 prepare() 的 epoch 过滤会丢掉请求，
     * 新状态（如 stage2 护甲页）永远加载不出来。 */
    int lf = 0, pc = 0;
    (void)png_sprite_page_aligned(path, frames, frame, &lf, &pc, NULL, 0);
    *ok = 0;
    return NULL;
}

/* ---- v102：镜像绘制不再依赖负 x_scale --------------------------------
 *
 * 已知事实：vita2d_draw_texture_part_scale_generic() 只是把 tex_w 乘上
 * x_scale 当宽度，传负值时右侧两个顶点落到锚点左边，四边形**顶点绕序随之
 * 翻转**（UV 顺序不变，所以图像本身是正确镜像的）。
 *
 * 别再照抄「绕序翻转就被背面剔除剔掉」——那条**不成立**：
 * SCE_GXM_CULL_NONE == 0，工程与 vita2d 都没有调用 sceGxmSetCullMode
 * （native/src 全库 grep 零命中，libvita2d.a 反汇编里也没有该符号），
 * 也就是剔除一直关着，负缩放理论上画得出来。实机表现却对不上，根因未坐实。
 *
 * 但镜像分支确实是「魅惑僵尸 / 矿工反向出土」与正常绘制之间的唯一差异，
 * 而这两类角色先后都报过「没有贴图」。既然理论行为与实机表现不一致，
 * 这里就不再赌负缩放：自己建 4 个顶点，几何从左到右（绕序与正常绘制
 * 完全一致），把 u0/u1 对调来做水平翻转。像素结果与负缩放等价；
 * 如果某天坐实了负缩放没问题，换回也不会掉东西。
 *
 * 顺带修掉一个真 bug：改动前本文件所有绘制点走的都是**不带 color** 的
 * vita2d_draw_texture_part_scale()（vita2d.h:125），而带颜色的是另一个
 * 函数 draw_part_normal()（vita2d.h:135）。
 * g_zs_tint 因此只被「无独立贴图」的回退分支消费 —— v88 的魅惑紫红、
 * v94 红热、v95 冰冻/冰慢染色其实一直是死代码。现在统一走 _tint_ 版本。
 */
/* The clip/armor system has already resolved the page and selected its
 * exact frame before reaching this boundary. Keep that visual decision in
 * zombie_sprite.c; submission is delegated to the immediate quad backend.
 * It must not defer or reorder layers, including armor/front-hand overlays. */
static void draw_part_mirrored(vita2d_texture *tex, float right_x, float y,
                               float tex_x, float tex_y, float tex_w, float tex_h,
                               float scale_x, float scale_y, unsigned int tint) {
    const SpriteQuadCommand cmd = {
        tex, right_x, y, tex_x, tex_y, tex_w, tex_h,
        scale_x, scale_y, tint, 1
    };
    sprite_quad_submit(&cmd);
}

static void draw_part_normal(vita2d_texture *tex, float x, float y,
                             float tex_x, float tex_y, float tex_w, float tex_h,
                             float scale_x, float scale_y, unsigned int tint) {
    const SpriteQuadCommand cmd = {
        tex, x, y, tex_x, tex_y, tex_w, tex_h,
        scale_x, scale_y, tint, 0
    };
    sprite_quad_submit(&cmd);
}

/* 旧路径：整帧合成条带。v137 起由 draw_zombie_sprite() 调度，
 * flags=0 或层页未就绪时都落到这里，行为与 v136 完全一致。 */
/* ---- v150：气球僵尸的飞行 / 破裂姿态 -----------------------------------
 *
 * 气球角色（ZombieBalloon / Colour / Jackson）在 .res 里是两套**完整**合成条：
 *   飞：Idle / Swing / FlyEat / Pop —— 气球、悬挂身体、螺旋桨帽都在图里
 *   地：Walk / Eat / Death        —— 气球破掉之后的地面动作
 * 旧实现只用了地面那套，飞行时播 Walk（脚踩着空气走路）再在头顶画一个
 * 代码椭圆当气球 —— 这就是「气球僵尸问题很大」的根源。
 *
 * 这里把飞行条当成**整条替换**画：几何口径与 draw_zombie_legacy 完全一致
 * （scale = h / ref_h、ref_cx 对中、foot_y 钉脚线）。两套条共用同一张符号
 * 画布，origin 一致，所以逐帧对位不需要额外锚点表。
 * 螺旋桨是独立 3 帧条，按表里的 fps 叠在帽子上转；破裂瞬间不画（叶片被
 * 气球碎片挡住，原作也没画）。
 */
int zombie_sprite_has_balloon_flight(int type) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	return zombie_balloon_set(ZSPR[type].folder) ? 1 : 0;
}

/* v323：白天鹅的升空条。与气球同一套「整套替换」口径，区别只在素材：
 * 气球的飞行条是地面锚、靠 z->air 的 54px 抬起来；天鹅的 Fly 条自带
 * 70px 离地，所以 battle_render.c 必须对这类角色跳过那 54px。 */
int zombie_sprite_has_swan_flight(int type) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	const ZSwanSet *set = zombie_swan_set(ZSPR[type].folder);
	if (!set) return 0;
	unsigned char *status = &swan_strip_state[set-ZSWAN];
	if (*status == SWAN_UNKNOWN) {
		/* This lookup only queues work. Until a complete first page is
		 * available, retain the old airborne pose and matching 54px lift.
		 * Geometry and animation resolve in the same draw, without I/O. */
		int local, count;
		const ZBClip *c = &set->fly;
		if (png_sprite_page_exact_ex(c->file,c->frames,0,&local,&count,0))
			*status = SWAN_AVAILABLE;
		else if (png_sprite_page_state(c->file,c->frames,0) == PNG_PAGE_ABSENT)
			*status = SWAN_MISSING;
	}
	return *status == SWAN_AVAILABLE;
}

/* v324c：植物头僵尸的待机/开火条。 */
int zombie_sprite_has_pea_clips(int type) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	return zombie_pea_set(ZSPR[type].folder) ? 1 : 0;
}

/* v324c：开火条一遍的秒数。13 帧 @12fps = 1.083s，与 1.5s 的
 * fireInterval 之间留 0.4s 的走路空档，看起来是「走两步、抬头喷一轮」。 */
float zombie_sprite_pea_attack_sec(int type) {
	if (!zombie_sprite_has_pea_clips(type)) return 0.0f;
	return ZPEA_ATTACK_SEC;
}

static const ZBClip *zs_balloon_clip(int type, int st) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	const ZBalloonSet *set = zombie_balloon_set(ZSPR[type].folder);
	if (!set) return 0;
	const ZBClip *c = 0;
	switch (st) {
	case ZS_BALLOON_FLY:     c = &set->fly; break;
	case ZS_BALLOON_SWING:   c = &set->swing; break;
	case ZS_BALLOON_FLY_EAT: c = &set->fly_eat; break;
	case ZS_BALLOON_POP:     c = &set->pop; break;
	default: break;
	}
	if (!c || !c->file || !c->file[0] || c->frames <= 0) return 0;
	return c;
}

float zombie_sprite_balloon_pop_sec(int type) {
	const ZBClip *c = zs_balloon_clip(type, ZS_BALLOON_POP);
	if (!c) return 0.0f;
	const ZBalloonSet *set = zombie_balloon_set(ZSPR[type].folder);
	int frames = (set && set->pop_frames > 0) ? set->pop_frames : c->frames;
	float fps = c->fps > 0.0f ? c->fps : 24.0f;
	if (frames <= 0) return 0.0f;
	return (float)frames / fps;
}

/* v225：巨人投掷（Fire = 原版 anim_throw）的时长信息。
 * 数据来自 zombie_garg_throw_clips.h 的手工登记表（4 个变体），
 * 没登记的变体一律返回 0 —— 行为层据此只抛小鬼、不播动作，
 * 绝不能拿「近似帧数」去猜，页是按 frames 算的，猜错就是错位帧。 */
int zombie_sprite_garg_throw_info(int type, int *frames, float *fps, int *event_frame) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	const ZGargThrowClip *c = zombie_garg_throw_clip(ZSPR[type].folder);
	if (!c || c->frames <= 0) return 0;
	if (frames) *frames = c->frames;
	if (fps) *fps = c->fps > 0.0f ? c->fps : 12.0f;
	if (event_frame) *event_frame = c->event_frame;
	return 1;
}

/* 画一条气球条（cell 内的第 frame 帧）。返回 0 = 页还没到位。 */
static int zb_draw_strip(const ZBClip *c, int frame, float x, float y,
                         float scale_x, float scale_y, int mirrored) {
	int lf = 0, pf = 0, disp = 0;
    png_sprite_cache_workset_layer(c->file,c->frames,frame,0);
	/* T39: NEVER borrow the nearest resident page when recording a pose.
     * allow_nearest=1 silently changed the displayed animation frame,
     * yet this function returned "drawn" and ZHold saved the target time.
     * The page request still enters the cache queue with 0; the enclosing
     * entity will replay its previous truly complete frame instead. */
	vita2d_texture *tex = png_sprite_page_aligned(c->file, c->frames, frame,
	                                             &lf, &pf, &disp, 0);
	if (!tex) return 0;
	int fw = vita2d_texture_get_width(tex) / (pf > 0 ? pf : 1);
	int th = vita2d_texture_get_height(tex);
	if (fw <= 0 || th <= 0) return 0;
	sprite_draw_stats_record(tex, 0);
	if (mirrored)
		draw_part_mirrored(tex, px_snap(x), px_snap(y),
			(float)lf * (float)fw, 0.0f, (float)fw, (float)th,
			scale_x, scale_y, g_zs_tint);
	else
		draw_part_normal(tex, px_snap(x), px_snap(y),
			(float)lf * (float)fw, 0.0f, (float)fw, (float)th,
			scale_x, scale_y, g_zs_tint);
	return 1;
}

/* T39: a special composed presentation must have ALL its pages resident
 * and dimensionally valid before submitting the first quad. Unlike an
 * on-demand draw, this never decodes or evicts pages during the preflight. */
static int zb_strip_ready(const ZBClip *c, int frame) {
    if (!c || !c->file || frame < 0 || frame >= c->frames) return 0;
    int local = 0, count = 0;
    png_sprite_cache_workset_layer(c->file, c->frames, frame, 0);
    vita2d_texture *tex = png_sprite_page_cached(
        c->file, c->frames, frame, &local, &count);
    if (!tex || count <= 0 || local < 0 || local >= count) {
        png_sprite_page_request_ex(c->file, c->frames, frame, 0);
        return 0;
    }
    int width = (int)vita2d_texture_get_width(tex);
    int height = (int)vita2d_texture_get_height(tex);
    return height > 0 && width / count > 0 &&
           local * (width / count) < width;
}

/* ---- v152：蹦极系（Bungi / BungiBin / BungiSP / Hypnotist）----------
 *
 * 这四只的动作是「整套换条」：挂在绳上（Idle）、下降（Drop）、俯身抓（Grab）、
 * 抱稳（Hold）、升回（Raise）。ZSPR 里只有一个槽，所以旧实现全程停在 Idle，
 * 只有 bungi_z 在动 —— 看起来就是一只姿势不变的僵尸在平移。
 *
 * 几何口径与气球一致：scale = h / ref_h、ref_cx 对中、foot_y 钉脚线；
 * 四条都是同一张符号画布烘出来的，origin 天然对得上。
 * 缺页时返回 1（已消费）——绝不回落到 Idle，否则会闪一帧「挂着的僵尸」。
 */
int zombie_sprite_has_bungi(int type) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	for (int i = 0; i < ZBUNGI_COUNT; ++i)
		if (zb_streq(ZBUNGI[i].folder, ZSPR[type].folder)) return 1;
	return 0;
}

static const ZBungiClip *zs_bungi_clip(int type, int st) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	const ZBungiSet *set = 0;
	for (int i = 0; i < ZBUNGI_COUNT; ++i)
		if (zb_streq(ZBUNGI[i].folder, ZSPR[type].folder)) { set = &ZBUNGI[i]; break; }
	if (!set) return 0;
	const ZBungiClip *c = 0;
	switch (st) {
	case ZS_BUNGI_DROP:  c = &set->drop;  break;
	case ZS_BUNGI_GRAB:  c = &set->grab;  break;
	case ZS_BUNGI_HOLD:  c = &set->hold;  break;
	case ZS_BUNGI_RAISE: c = &set->raise; break;
	default: break;
	}
	if (!c || !c->file || !c->file[0] || c->frames <= 0) return 0;
	return c;
}

float zombie_sprite_bungi_sec(int type, int st) {
	const ZBungiClip *c = zs_bungi_clip(type, st);
	if (!c) return 0.0f;
	float fps = c->fps > 0.0f ? c->fps : 12.0f;
	return (float)c->frames / fps;
}

static int draw_bungi_state(int type, float cx, float top, float h,
                            int st, float anim_t, int facing_right) {
	const ZBungiClip *c = zs_bungi_clip(type, st);
	if (!c) return 0;
	float scale = h / zs_ref_h(type);
	float sx = scale * g_zs_sx;
	float sy = scale * g_zs_sy;
	float x = cx - ZSPR[type].ref_cx * sx;
	float y = (top + h) - ZSPR[type].foot_y * sy;
	AnimClip timing = { c->file, c->frames, 0, (double)c->fps, NULL, 0 };
    png_sprite_cache_workset_timing(timing.loop,(float)timing.fps);
	int frame = anim_clip_frame(&timing, anim_t);
	/* zb_draw_strip 吃的是 ZBClip；字段同形（file/frames/fps/loop），
	 * 直接搭一个临时结构，省得复制一份绘制代码。 */
	ZBClip tmp = { c->file, c->frames, c->fps, 0 };
	/* Missing PNG is consumed (never switch to unrelated Walk), but it
     * must not replace the last complete pose snapshot. */
    g_zs_pose_complete = zb_draw_strip(&tmp, frame, x, y, sx, sy, facing_right);
	return 1;
}

/* ---- v193h：海豚系（入水 / 滑行 / 跃起 / 上浮）-------------------------
 * 与蹦极同一套写法：整套替换条、与各自 Walk 同 cell 同 origin、
 * 缺页返回 1（已消费）绝不回落到 Walk —— 那会闪一帧「站在水面上的僵尸」。
 * 素材表见 zombie_dolphin_clips.h（tools/bake_dolphin_clips.py 生成）。 */
int zombie_sprite_has_dolphin_clips(int type);

static const ZDolphinSet *zs_dolphin_set(int type) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	for (int i = 0; i < ZDOLPHIN_COUNT; ++i)
		if (zb_streq(ZDOLPHIN[i].folder, ZSPR[type].folder)) return &ZDOLPHIN[i];
	return 0;
}

static const ZDolphinClip *zs_dolphin_state_clip(int type, int st) {
	const ZDolphinSet *set = zs_dolphin_set(type);
	if (!set) return 0;
	const ZDolphinClip *c = 0;
	switch (st) {
	case ZS_DOLPHIN_JUMP_IN: c = &set->jump_in; break;
	case ZS_DOLPHIN_RUN:     c = &set->run;     break;
	case ZS_DOLPHIN_JUMP:    c = &set->jump;    break;
	case ZS_DOLPHIN_UP_EAT:  c = &set->up_eat;  break;
	default: break;
	}
	if (!c || !c->file || !c->file[0] || c->frames <= 0) return 0;
	return c;
}

int zombie_sprite_has_dolphin_clips(int type) {
	return zs_dolphin_set(type) != 0;
}

float zombie_sprite_dolphin_sec(int type, int st) {
	const ZDolphinClip *c = zs_dolphin_state_clip(type, st);
	if (!c) return 0.0f;
	float fps = c->fps > 0.0f ? c->fps : 12.0f;
	return (float)c->frames / fps;
}

/* 329x272 DolphiSN pages: the common ZSPR anchor (188.5,243) belongs
 * to neither the swimming head nor the mounted body. Median visible
 * edges are fixed per loop; keep the authored bob instead of bounding
 * each frame. Transition end points anticipate the logical 64/104-unit
 * step that occurs only when the corresponding animation finishes. */
static float dolphisn_blend(int frame,int first,int last) {
    float t=fminf(1.f,fmaxf(0.f,(float)(frame-first)/(last-first)));
    return t*t*(3.f-2.f*t);
}

static void dolphisn_anchor(int type,int st,int frame,float *ax,float *ay) {
    const struct ZSpr *z=&ZSPR[type];
    const float unit=z->ref_h/z->world_h;
    *ax=z->ref_cx; *ay=195.f;
    if (st==ZS_DOLPHIN_JUMP_IN) {
        float t=dolphisn_blend(frame,3,19);
        *ax+=(136.f+64.f*unit-*ax)*t;
        *ay+=(242.f-*ay)*t;
    } else if (st==ZS_DOLPHIN_RUN || st==ZS_DOLPHIN_JUMP) {
        float t=st==ZS_DOLPHIN_RUN ? 0.f : dolphisn_blend(frame,14,22);
        *ax=136.f+(23.f+104.f*unit-136.f)*t;
        *ay=242.f-56.f*t;
    } else if (st==ZS_DOLPHIN_UP_EAT) {
        float t=dolphisn_blend(frame,0,11);
        *ax=195.5f-14.5f*t; *ay=135.f+8.f*t;
    } else if (g_zs_in_pool && (st==ZS_EAT || st==ZS_EAT_NOARM || st==ZS_ATTACK)) {
        *ax=181.f; *ay=143.f;
    } else if (g_zs_in_pool && !g_zs_dolphin && (st==ZS_WALK || st==ZS_WALK_NOARM)) {
        *ax=195.5f; *ay=135.f;
    }
}

static int draw_dolphin_state(int type, float cx, float top, float h,
                              int st, float anim_t, int facing_right) {
	const ZDolphinClip *c = zs_dolphin_state_clip(type, st);
	if (!c) return 0;
	float scale = h / zs_ref_h(type);
	float sx = scale * g_zs_sx;
	float sy = scale * g_zs_sy;
	AnimClip timing = { c->file, c->frames, c->loop,
	                    (double)(c->fps > 0.0f ? c->fps : 12.0f), NULL, 0 };
    png_sprite_cache_workset_timing(timing.loop,(float)timing.fps);
	int frame = anim_clip_frame(&timing, anim_t);
	if (!c->loop && frame >= c->frames) frame = c->frames - 1;
	if (frame < 0) frame = 0;
    float ax=ZSPR[type].ref_cx, ay=ZSPR[type].foot_y;
    if (zs_dolphisn(type)) dolphisn_anchor(type,st,frame,&ax,&ay);
    float x=cx+(facing_right?1.f:-1.f)*ax*sx;
    float y=top+h-ay*sy;
	ZBClip tmp = { c->file, c->frames, (c->fps > 0.0f ? c->fps : 12.0f), 0 };
	/* Missing PNG is consumed (never switch to unrelated Walk), but it
     * must not replace the last complete pose snapshot. */
    g_zs_pose_complete = zb_draw_strip(&tmp, frame, x, y, sx, sy, facing_right);
	return 1;
}

/* ---- v225：巨人投掷（Fire = 原版 anim_throw）-------------------------
 * 与蹦极/海豚同一套写法：整套替换条、与自身 Walk 同 cell 同 origin。
 * 这一段第 25 帧才是把小鬼甩出去的那一刻，播完 34 帧收手。
 * 缺页返回 0 —— 让上层退回 Walk 条（巨人还在走路），只是没有投掷动作，
 * 不会出现「空气巨人」；表外的巨人变体（红眼/铲子等）本来就没登记。 */
static int draw_garg_throw_state(int type, float cx, float top, float h,
                                 float anim_t, int facing_right,
                                 int armor_alive, float armor_ratio) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	const ZGargThrowClip *c = zombie_garg_throw_clip(ZSPR[type].folder);
	if (!c || c->frames <= 0) return 0;
	float fps = c->fps > 0.0f ? c->fps : 12.0f;
	float scale = h / zs_ref_h(type);
	float sx = scale * g_zs_sx;
	float sy = scale * g_zs_sy;
	float x = cx + (facing_right ? 1.0f : -1.0f) * ZSPR[type].ref_cx * sx;
	float y = (top + h) - ZSPR[type].foot_y * sy;
	AnimClip timing = { c->file, c->frames, 0, (double)fps, NULL, 0 };
    png_sprite_cache_workset_timing(timing.loop,(float)timing.fps);
	int frame = anim_clip_frame(&timing, anim_t);
	if (frame >= c->frames) frame = c->frames - 1;   /* 不循环：停在最后一帧 */
	if (frame < 0) frame = 0;
	/* 9 页条带在第一次抬手时都是冷的。整帧路径（气球的 Pop 等）遇到缺页
	 * 直接不画，短条带看不出来；这里 2.8 秒的演出中途断一页就是「巨人凭空
	 * 消失两帧」。所以退到**最后一页已就绪的帧**顶着，页一到位就追上；
	 * 连第一页都没就绪才交回常规路径（宁可不播动作，也不能把人画没）。
	 * 同时提前一拍请求下一页，让 9 页在这 2.8 秒里跟得上。 */
	/* Request body and EXPECTED armor before any GPU submission. The first
	 * drawable frame must have a complete layer set: never record a Fire
	 * body alone and then commit it as an armor-complete animation pose. */
	png_sprite_page_request_ex(c->file, c->frames, frame, 0);
	if (frame + 4 < c->frames)
		png_sprite_page_request_ex(c->file, c->frames, frame + 4, 0);
	char armor_path[160] = {0};
	if (zs_armor_visible(type, armor_alive) && zombie_sprite_has_armor(type)) {
		const char *akind = zs_armor_kind(type);
		int stage = zs_armor_has_stages(akind)
		          ? zombie_armor_visual_stage(armor_ratio) : -1;
		if (zs_armor_path(c->file, akind, stage, armor_path,
		                  sizeof(armor_path))) {
			png_sprite_page_request_ex(armor_path, c->frames, frame, 0);
			if (frame + 4 < c->frames)
				png_sprite_page_request_ex(armor_path, c->frames, frame + 4, 0);
		}
	}
	int draw_frame = frame, body_state = PNG_PAGE_PENDING;
	int armor_state = PNG_PAGE_RESIDENT;
	/* PNG pages contain four frames, so every frame in a missing page
	 * has the same residency. Jump to the previous page's last frame:
	 * at most 9 probes for a 34-frame Fire instead of up to 34 probes. */
	for (; draw_frame >= 0;
	     draw_frame = (draw_frame / 4) * 4 - 1) {
		body_state = png_sprite_page_state(c->file, c->frames, draw_frame);
		armor_state = armor_path[0]
		   ? png_sprite_page_state(armor_path, c->frames, draw_frame)
		   : PNG_PAGE_RESIDENT;
		if (zombie_pose_atomic_ready(body_state, &armor_state,
		                             armor_path[0] ? 1u : 0u))
			break;
	}
	if (draw_frame < 0) {
		/* A page may be missing, but the game Fire clock continues. The
		 * caller replays the same entity's last COMPLETE presentation. */
		png_sprite_cache_note_atomic_wait(
			body_state == PNG_PAGE_RESIDENT &&
			armor_state == PNG_PAGE_PENDING);
		return 0;
	}
	ZBClip tmp = { c->file, c->frames, fps, 0 };
    ZBClip at = { armor_path, c->frames, fps, 0 };
    /* The held Fire body and helmet are atomic. Check BOTH exact pages
     * before drawing either; cache eviction cannot turn a partial helmet
     * into the entity's last successful complete pose. */
    if (!zb_strip_ready(&tmp, draw_frame) ||
        (armor_path[0] && !zb_strip_ready(&at, draw_frame))) {
        png_sprite_cache_note_atomic_wait(1);
        return 0;
    }
    int drawn = zb_draw_strip(&tmp, draw_frame, x, y, sx, sy, facing_right);
	if (armor_path[0] && armor_state == PNG_PAGE_RESIDENT)
        drawn &= zb_draw_strip(&at, draw_frame, x, y, sx, sy, facing_right);
    g_zs_pose_complete = drawn;
	return drawn;
}

/* 返回 1 = 已消费（无论页是否到位）：气球僵尸绝不能因为飞行条没解码就
 * 回落去画地面 body —— 那会闪出一帧「没气球的走路僵尸」，比空一帧更糟。 */
static int draw_balloon_state(int type, float cx, float top, float h,                              int st, float anim_t, int facing_right) {
	const ZBClip *c = zs_balloon_clip(type, st);
	if (!c) return 0;
	const ZBalloonSet *set = zombie_balloon_set(ZSPR[type].folder);
	if (!set) return 0;
	float scale = h / zs_ref_h(type);
	float sx = scale * g_zs_sx;
	float sy = scale * g_zs_sy;
	float x = cx + (facing_right ? 1.0f : -1.0f) * ZSPR[type].ref_cx * sx;
	float y = (top + h) - ZSPR[type].foot_y * sy;
	AnimClip timing = { c->file, c->frames, c->loop, (double)c->fps, NULL, 0 };
    png_sprite_cache_workset_timing(timing.loop,(float)timing.fps);
	int frame = anim_clip_frame(&timing, anim_t);
	/* Pop 只播前 pop_frames 帧：杰克逊的 Pop 从第 3 帧起就没有杰克逊本人，
	 * 整条播完会看到「人凭空消失、只剩那只小气球僵尸」。 */
	if (st == ZS_BALLOON_POP && set->pop_frames > 0 && frame >= set->pop_frames)
		frame = set->pop_frames - 1;
	/* Resolve all visible pages before submitting the first quad. Some
	 * balloons draw both a PopBurst and a body, or a body and a propeller.
	 * Previously an unavailable overlay was silently omitted, then the
	 * partially drawn pose could be recorded as complete. */
	int burst_frame = -1, prop_frame = -1;
	if (st == ZS_BALLOON_POP && set->burst.frames > 0 &&
	    set->burst.file && set->burst.file[0]) {
		float bfps = set->burst.fps > 0.0f ? set->burst.fps : 24.0f;
		int bf = (int)(anim_t * (double)bfps);
		if (bf >= 0 && bf < set->burst.frames) burst_frame = bf;
	}
	if (st != ZS_BALLOON_POP && set->prop.frames > 0 &&
	    set->prop.file && set->prop.file[0]) {
		float fps = set->prop.fps > 0.0f ? set->prop.fps : 12.0f;
		int pf = (int)(anim_t * (double)fps);
		if (pf < 0) pf = 0;
		prop_frame = pf % set->prop.frames;
	}
	png_sprite_page_request_ex(c->file, c->frames, frame, 0);
	int body_state = png_sprite_page_state(c->file, c->frames, frame);
	int overlays[2], overlay_count = 0;
	int burst_state = PNG_PAGE_ABSENT, prop_state = PNG_PAGE_ABSENT;
	if (burst_frame >= 0) {
		png_sprite_page_request_ex(set->burst.file, set->burst.frames,
		                           burst_frame, 0);
		burst_state = png_sprite_page_state(set->burst.file,
		                                    set->burst.frames, burst_frame);
		overlays[overlay_count++] = burst_state;
	}
	if (prop_frame >= 0) {
		png_sprite_page_request_ex(set->prop.file, set->prop.frames,
		                           prop_frame, 0);
		prop_state = png_sprite_page_state(set->prop.file,
		                                   set->prop.frames, prop_frame);
		overlays[overlay_count++] = prop_state;
	}
	if (!zombie_pose_atomic_ready(body_state, overlays,
	                              (unsigned)overlay_count)) {
		png_sprite_cache_note_atomic_wait(body_state == PNG_PAGE_RESIDENT);
		return 1; /* consumed but intentionally drew no partial pose */
	}
    /* A resident entry with malformed cells is NOT a complete frame.
     * Preflight exact pages for body, burst and prop before any draw. */
    if (!zb_strip_ready(c, frame) ||
        (burst_frame >= 0 && !zb_strip_ready(&set->burst, burst_frame)) ||
        (prop_frame >= 0 && !zb_strip_ready(&set->prop, prop_frame))) {
        png_sprite_cache_note_atomic_wait(1);
        return 1;
    }
    int all_drawn = 1;
	if (burst_frame >= 0 && burst_state == PNG_PAGE_RESIDENT)
        all_drawn &= zb_draw_strip(&set->burst, burst_frame, x, y,
                                  sx, sy, facing_right);
    all_drawn &= zb_draw_strip(c, frame, x, y, sx, sy, facing_right);
	if (prop_frame >= 0 && prop_state == PNG_PAGE_RESIDENT)
        all_drawn &= zb_draw_strip(&set->prop, prop_frame, x, y,
                                  sx, sy, facing_right);
    g_zs_pose_complete = all_drawn;
	return 1;
}

/* v323：白天鹅升空。单条飞行循环，没有 overlay（气球那套 burst/prop
 * 这里用不上），几何口径与 draw_balloon_state 完全一致：scale = h/ref_h、
 * ref_cx 对中、foot_y 钉脚线 —— 所以 Fly 条自带的 70px 离地会自然保留，
 * 渲染层不再额外抬升。
 * 缺页时返回 1（已消费）而不是 0：绝不能回落去画地面 body，
 * 那会闪出一帧「站在地上走路的天鹅」。 */
static int draw_swan_state(int type, float cx, float top, float h,
                           int st, float anim_t, int facing_right) {
	(void)st;
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	const ZSwanSet *set = zombie_swan_set(ZSPR[type].folder);
	if (!set) return 0;
	const ZBClip *c = &set->fly;
	if (!c->file || !c->file[0] || c->frames <= 0) return 0;
	float scale = h / zs_ref_h(type);
	float sx = scale * g_zs_sx;
	float sy = scale * g_zs_sy;
	float x = cx + (facing_right ? 1.0f : -1.0f) * ZSPR[type].ref_cx * sx;
	float y = (top + h) - ZSPR[type].foot_y * sy;
	AnimClip timing = { c->file, c->frames, c->loop, (double)c->fps, NULL, 0 };
	png_sprite_cache_workset_timing(timing.loop, (float)timing.fps);
	int frame = anim_clip_frame(&timing, anim_t);
	/* Unlike a page-only request, exact_ex also requests the legacy strip
	 * after confirmed ENOENT. Do not equate a pending read with missing art. */
	int local, count;
	(void)png_sprite_page_exact_ex(c->file, c->frames, frame, &local, &count, 0);
	int body_state = png_sprite_page_state(c->file, c->frames, frame);
	if (!zombie_pose_atomic_ready(body_state, 0, 0)) {
		png_sprite_cache_note_atomic_wait(body_state == PNG_PAGE_RESIDENT);
		return 1;
	}
	if (!zb_strip_ready(c, frame)) {
		png_sprite_cache_note_atomic_wait(1);
		return 1;
	}
	g_zs_pose_complete = zb_draw_strip(c, frame, x, y, sx, sy, facing_right);
	return 1;
}

/* v324c：植物头僵尸的待机 / 开火。加载中等待精确页；分片和整条均
 * 确认不存在后，返回 0，让调用方走这一只僵尸自己的 Walk 分层。 */
static int draw_pea_state(int type, float cx, float top, float h,
                          int st, float anim_t, int facing_right) {
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	const ZPeaSet *set = zombie_pea_set(ZSPR[type].folder);
	if (!set) return 0;
	const ZBClip *c = (st == ZS_PEA_ATTACK) ? &set->attack : &set->idle;
	if (!c->file || !c->file[0] || c->frames <= 0) return 0;
	float scale = h / zs_ref_h(type);
	float sx = scale * g_zs_sx;
	float sy = scale * g_zs_sy;
	float x = cx + (facing_right ? 1.0f : -1.0f) * ZSPR[type].ref_cx * sx;
	float y = (top + h) - ZSPR[type].foot_y * sy;
	AnimClip timing = { c->file, c->frames, c->loop, (double)c->fps, NULL, 0 };
	png_sprite_cache_workset_timing(timing.loop, (float)timing.fps);
	int frame = anim_clip_frame(&timing, anim_t);
	/* Page-only requests never request the legacy strip, leaving the state
	 * PENDING forever on old packs. exact_ex queues the strip only after
	 * a confirmed missing page; it never decodes or borrows a nearby frame. */
	int local, count;
	(void)png_sprite_page_exact_ex(c->file, c->frames, frame, &local, &count, 0);
	int body_state = png_sprite_page_state(c->file, c->frames, frame);
	/* 页在数据包里根本没有（旧数据包 / 没重跑 package_data）：退回分层
	 * Walk/Eat，别让这只僵尸整只消失。ABSENT 是永久状态，不是「加载中」，
	 * 所以不能像 PENDING 那样等 —— 等下去就是永远不画。 */
	if (body_state == PNG_PAGE_ABSENT) return 0;
	if (!zombie_pose_atomic_ready(body_state, 0, 0)) {
		png_sprite_cache_note_atomic_wait(body_state == PNG_PAGE_RESIDENT);
		return 1;
	}
	if (!zb_strip_ready(c, frame)) {
		png_sprite_cache_note_atomic_wait(1);
		return 1;
	}
	g_zs_pose_complete = zb_draw_strip(c, frame, x, y, sx, sy, facing_right);
	return 1;
}

/* T39: only a complete, drawable frame may become an authoritative pose.
 * Texture presence alone is not enough: a malformed zero-width page would
 * previously be silently skipped (layered path) and then committed.
 * Validate every required layer before the first sprite quad is submitted.
 * No decode or VRAM allocation is performed by this predicate. */
static int zs_pose_layer_drawable(vita2d_texture *tex, int page_frames,
                                  int local_frame) {
    if (!tex || page_frames <= 0 || local_frame < 0 ||
        local_frame >= page_frames) return 0;
    int width = (int)vita2d_texture_get_width(tex);
    int height = (int)vita2d_texture_get_height(tex);
    if (width <= 0 || height <= 0) return 0;
    int cell_width = width / page_frames;
    return cell_width > 0 && local_frame * cell_width < width;
}

static int draw_zombie_legacy(int type, float cx, float top, float h,
                       int st, int var, float anim_t, int armor_alive,
                       float armor_ratio, int arm_off, int facing_right, int imp_thrown) {
	/* v13x：ZSPR[type] 在下方多处被直接索引，越界读到表外数据会让
	 * scale = h/ref_h 乱跳（用户报的「撑杆跳僵尸有时候莫名变大」）。
	 * 这里统一挡住，越界时由调用方回退到共享 zombie_walk.png。 */
	if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
	const struct ZSClip *c = NULL;
	int special = 0;
    if(st==ZS_SNORKEL_RISE || st==ZS_SNORKEL_DIVE){c=snorkel_rise_clip(type);special=1;}
    if(st==ZS_SNORKEL_SWIM){c=snorkel_swim_clip(type);special=1;}
    if(st==ZS_POGO){c=zs_pogo_clip(type);special=1;}
    if(st==ZS_VEHICLE_THROW || st==ZS_VEHICLE_IDLE){c=zs_vehicle_clip(type,st);special=1;}
	if (type >= 0 && type < ZS_COUNT && ZSPR[type].folder && !strcmp(ZSPR[type].folder, "ZombieDisco")) {
		if (st >= ZS_DISCO_POINT_UP && st <= ZS_DISCO_DANCE) {
			c = &DISCO_EXTRA_CLIPS[st - ZS_DISCO_POINT_UP];
			special = 1;
		} else if (st == ZS_DISCO_MOONWALK) {
			const struct ZSpr *spr = &ZSPR[type];
			for (int i = 0; i < spr->clip_count[ZS_WALK]; ++i) {
				const struct ZSClip *clip = &ZSCLIP[spr->clip_start[ZS_WALK] + i];
				if (strstr(clip->file, "ZombieDisco_MoonWalk.png")) { c = clip; break; }
			}
		}
	}
	if (type >= 0 && type < ZS_COUNT && ZSPR[type].folder &&
		!strcmp(ZSPR[type].folder, "ZombieBackup") && st == ZS_BACKUP_DANCE) {
		c = &DISCO_EXTRA_CLIPS[3];
		special = 1;
	}
	/* v190：死灵法师三兄弟举杖施法。剪辑按 folder 选：N 是 "Spawn"，
	 * B/G 是 "Shooting"，三条都由 NECRO_EXTRA_CLIPS 提供。 */
	if (type >= 0 && type < ZS_COUNT && st == ZS_NECRO_SPAWN) {
		int ni = necro_clip_index(ZSPR[type].folder);
		if (ni >= 0) { c = &NECRO_EXTRA_CLIPS[ni]; special = 1; }
	}
	if (type >= 0 && type < ZS_COUNT && ZSPR[type].folder && st >= ZS_DIGGER_DIG && st <= ZS_DIGGER_DIZZY) {
		const char *folder = ZSPR[type].folder;
		int base = !strcmp(folder, "ZombieDigger") ? 0 :
			!strcmp(folder, "ZombieDiggerGatlingPea") ? 4 :
			!strcmp(folder, "ZombieDiggerPotatoMine") ? 8 :
			!strcmp(folder, "ZombieYetiDigger") ? 12 : -1;
		/* v76：还有别的僵尸也带 TD_ZBF_DIGGER（雪橇/小鬼矿工等），
		 * 它们没有专属的 Dig/Drill/Land/Dizzy 素材。原作这些矿工钻地时
		 * 同样播「拿镐子挖地」，统一回退到 ZombieDigger 那一组，避免
		 * 状态 17..20 取不到 clip 后 return 0（场上表现为僵尸整个消失）。 */
		if (base < 0 && type < TD_ZOMBIE_DEF_COUNT &&
			(TD_ZOMBIE_DEFS[type].behave & TD_ZBF_DIGGER)) base = 0;
		if (base >= 0) { c = &DIGGER_EXTRA_CLIPS[base + st - ZS_DIGGER_DIG]; special = 1; }
	}
	/* v76 最后兜底：DIGGER_* 是「显示专用状态」，编号在 ZS_NSTATES 之外。
	 * 万一上面任何一步没匹配到（新增矿工、folder 改名、素材缺失），
	 * 也要退回该僵尸自己的 Walk 条，绝不能返回 0 让僵尸变成空白。 */
	if (!c && st >= ZS_DIGGER_DIG && st <= ZS_DIGGER_DIZZY)
		c = zs_pick(type, ZS_WALK, var);
	/* v190：召唤动作同理 —— 素材缺失或类型不匹配时退回 Walk，
	 * 绝不能让法师在施法那 1.4 秒里变成空白。 */
	if (!c && st == ZS_NECRO_SPAWN) c = zs_pick(type, ZS_WALK, var);
    if(armor_alive&&type<TD_ZOMBIE_DEF_COUNT&&!strcmp(TD_ZOMBIE_DEFS[type].name,"ZombieNormalScreendoor")){
        static const struct ZSClip shield_walk1={"zombies/screendoor/Walk1.png",47,1,12.0f,-1};
        static const struct ZSClip shield_walk2={"zombies/screendoor/Walk2.png",47,1,12.0f,-1};
        static const struct ZSClip shield_eat={"zombies/screendoor/Eat.png",40,1,12.0f,-1};
        if(st==ZS_WALK||st==ZS_WALK_NOARM)c=(var&1)?&shield_walk2:&shield_walk1;
        if(st==ZS_EAT||st==ZS_EAT_NOARM)c=&shield_eat;
    }
	if (!c && st < ZS_NSTATES) c = zs_pick(type, st, var);
    if (!c) return 0;
	AnimClip effective_timing = special
		? (AnimClip){c->file, c->frames, c->loop, c->fps, NULL, 0}
		: zs_timing_value(c);
	/* v135：原作 TowerDefenseZombie.cs:1325-1334 的 AttackEntered() 对**所有**
	 * 僵尸都是 SetAnimation(attackAnimeClip, loop: true, 0.2)。烘焙元数据把
	 * Eat clip 一律写成 loop=0，那只是导出口径，不是运行时语义。
	 * 旧代码只给 ZombieNormal / ZombieFootball / ZombiePolevaulter 三个 folder
	 * 放行；植物僵尸各有自己的 folder（ZombieNormalPeaShooter 等），于是
	 * anim_clip_frame() 在 40 帧播完后返回最后一帧并永久定格 —— 用户看到的
	 * 「进食动画卡住」。改成对所有 Eat 态统一循环。 */
	if (type >= 0 && type < ZS_COUNT &&
		(st == ZS_EAT || st == ZS_EAT_NOARM || st == ZS_ANGEREAT))
		effective_timing.loop = 1;
	const AnimClip *timing=&effective_timing;
    png_sprite_cache_workset_context(TD_ZOMBIE_DEFS[type].name,st,timing->loop,(float)timing->fps);

	int frames = c->frames;
	int frame = anim_clip_frame(timing, anim_t);
	/* v154：回放时强制使用上一次完整状态的帧号，而不是当前动画时钟。 */
	if (g_zvs.active && g_zvs.force_frame >= 0) frame = g_zvs.force_frame;
	if (frame < 0 || frame >= frames) frame = 0;
	int local_frame=0,page_frames=0;
	/* v138：原来只认 "ZombieNormalScreendoor"，其它带铁门的变体（摇旗铁门
	 * 等）会跳过 __shield / __shield_front，门板直接盖住「拿门的手」。
	 * 改为按 ZSPR 的护甲名判定：screendoor 类型走
	 * 「body -> 泳圈 -> 门 -> 前景手」层序（前景手必须在画面最前）。
	 *
	 * v140：摇旗 + 铁门是「预留组合变体」。原作没有正式类型，但用户要求
	 * 渲染规则必须完整、以后想加就能加。规则不是「不画手」，而是：
	 *   普通铁门   __shield_front = 25 + 26（两只拿门的手）
	 *   摇旗铁门   __shield_front = 26 只（右手），左臂 5/25 不绘制
	 * 因此运行时不需要按类型排除；只要新类型的 ZSPR.armor == "screendoor"
	 * 且 folder 里带自己的 __shield_front，下面的通用分支就会在门之后
	 * 用同一帧把它画出来。完整契约见 docs/僵尸组件渲染层次.md 第 9 节。 */
    int blast_door = ZSPR[type].folder && !strcmp(ZSPR[type].folder,"ZombieShieldArmor");
    int ladder_front = armor_alive && ZSPR[type].folder &&
        (!strcmp(ZSPR[type].folder,"ZombieLadder") || !strcmp(ZSPR[type].folder,"ZombieLadderFB"));
	int shield_variant = blast_door || (armor_alive && type >= 0 && type < TD_ZOMBIE_DEF_COUNT &&
		ZSPR[type].armor && !strcmp(ZSPR[type].armor, "screendoor"));
    int layered_front = shield_variant || ladder_front;
	/* 预留组合变体有专用 body，不走「共享 ZombieNormal body」的 __shield
	 * 身体替换条；但 __armor_screendoor 与 __shield_front 仍照常绘制。 */
	int flag_door_composite = type >= 0 && type < TD_ZOMBIE_DEF_COUNT &&
		ZSPR[type].folder && !strcmp(ZSPR[type].folder, "ZombieFlagScreendoor");
	char shield_path[160];
	vita2d_texture *tex = NULL;
    SpriteAtlasFrame atlas_frame;
    ZombieAtlasClip *atlas_entry=NULL;
    int use_atlas=0;
    if(type>=0 && type<TD_ZOMBIE_DEF_COUNT && !arm_off && !imp_thrown) {
        const char *type_name=TD_ZOMBIE_DEFS[type].name;
        for(unsigned i=0;i<sizeof(g_atlases)/sizeof(g_atlases[0]);++i) {
            ZombieAtlasClip *candidate=&g_atlases[i];
            if(candidate->ready && !strcmp(type_name,candidate->type_name) && !strcmp(c->file,candidate->clip)) {
                atlas_entry=candidate; break;
            }
        }
    }
    if(atlas_entry && sprite_atlas_frame(&atlas_entry->atlas,(unsigned)frame,&atlas_frame)) {
        if(atlas_frame.atlas<0) return 1;
        char atlas_path[128];
        int length=snprintf(atlas_path,sizeof(atlas_path),"atlas/%s/atlas_%03d.png",atlas_entry->directory,atlas_frame.atlas);
        if(length>0 && length<(int)sizeof(atlas_path)){png_sprite_cache_workset_texture(atlas_path,1,0,0);tex=png_sprite_texture(atlas_path,1);}
        use_atlas=tex && vita2d_texture_get_width(tex)==atlas_entry->atlas.atlas_size &&
            vita2d_texture_get_height(tex)==atlas_entry->atlas.atlas_size;
        if(!use_atlas) tex=NULL;
    }
    /* ---- v154：整帧原子组装 -------------------------------------------
     * 旧代码在这里「找一个所有层都 resident 的任意共同帧」，目标帧缺页
     * 就把 body 退到上一页最后一帧；护甲层还允许用 intact 页顶替 stage
     * 页。两者合起来就是「动画停滞 / 回退」与「路障闪回完好阶段」。
     * 现在只在目标 frame 上组装：body / 护甲 / 前景手全部同帧、护甲阶段
     * 正确且 resident 才提交绘制；任一层仍在加载中 -> 返回 -1 触发回放。 */
    char body_buf[160];
    const char *body_rel = c->file;
    /* __noimp / __shield 是可选的整条替换：只有确认不存在才能退回原
     * clip；加载中绝不能悄悄换回普通 body（那是另一种状态跳变）。 */
    if (imp_thrown && ZSPR[type].folder &&
        (st == ZS_WALK || st == ZS_ATTACK || st == ZS_DEATH || st == ZS_DEATH_NOARM) &&
        (!strcmp(ZSPR[type].folder, "ZombieGargantuarGloompult") ||
         !strcmp(ZSPR[type].folder, "ZombieGargantuarPresentBox") ||
         !strcmp(ZSPR[type].folder, "ZombieGargantuarWallnutZ")) &&
        zs_suffix_path(c->file, "noimp", body_buf, sizeof(body_buf)) &&
        png_sprite_page_state(body_buf, frames, frame) != PNG_PAGE_ABSENT)
        body_rel = body_buf;
    else if (layered_front && !flag_door_composite &&
             zs_suffix_path(c->file, "shield", body_buf, sizeof(body_buf)) &&
             png_sprite_page_state(body_buf, frames, frame) != PNG_PAGE_ABSENT)
        body_rel = body_buf;

    if(st==ZS_DEATH || st==ZS_DEATH_NOARM){
        for (unsigned i=0; i<sizeof(GIANT_DEATH_JAW)/sizeof(GIANT_DEATH_JAW[0]); ++i) {
            if (strcmp(body_rel, GIANT_DEATH_JAW[i].source)) continue;
            const char *fixed = GIANT_DEATH_JAW[i].fixed;
            if (png_sprite_page_state(fixed, frames, frame) != PNG_PAGE_ABSENT) {
                body_rel = fixed;
                use_atlas = 0;
            }
            break;
        }
    }
    int body_ok = 1;
    if (!use_atlas) {
        tex = zvs_page(body_rel, frames, frame, &local_frame, &page_frames, &body_ok);
        if (!body_ok || !tex) return -1;
    }

    /* 护甲层（含 stage）与铁门前景手都必须在提交任何顶点之前解析完毕，
     * 否则会出现「body 已经是新帧、护甲却回完好阶段」的半套画面。 */
    vita2d_texture *at = NULL, *front = NULL;
    int af = 0, armor_frames = 0, sf = 0, front_frames = 0;
    int stage = -1, have_armor = 0, have_front = 0;
    if (zs_armor_visible(type, armor_alive) && zombie_sprite_has_armor(type)) {
        const char *akind = zs_armor_kind(type);
        stage = zs_armor_has_stages(akind)
              ? zombie_armor_visual_stage(armor_ratio) : -1;
        if (g_zvs.active && g_zvs.force_stage != ZVS_NO_STAGE)
            stage = g_zvs.force_stage;
        char apath[160];
        /* v193：护甲层的**基准条**。默认跟 body 同条（原作就是这么挂的），
         * 但 body 换成游泳条之后该条未必烘了护甲层 —— 这时退回陆上走路条的
         * 护甲层。护甲条与 body 页同 cell、同锚点（实测 Walk1/SwimWalk 都是
         * 199×178），绘制端又共用同一个 (x,y,scale)，所以能直接叠在游泳姿势上。
         *
         * 必须是**反应式**回退：先按当前条试，确认「页不存在」才换。
         * 绝不能无条件换成陆上条 —— ZombieFatGold 这类僵尸的 SwimWalk
         * 有自己的护甲条（hatgold），无脑替换等于把它已有的正确图层丢掉。 */
        const struct ZSClip *abase = c;
        int abase_frames = frames, aframe = frame;
        if (zs_armor_path(abase->file, akind, stage, apath, sizeof(apath))) {
            int armor_ok = 1;
            at = zvs_page(apath, abase_frames, aframe, &af, &armor_frames, &armor_ok);
            /* armor_ok=1 且 at=NULL 才是「该页确认不存在」（zvs_page 的约定）；
             * PENDING 时 armor_ok=0，保持原样等加载，绝不把「还在加载」当「没有」。 */
            if (!at && armor_ok) {
                /* Fall back to the LAND version of the SAME animation. Using
                 * Walk armor while the body plays SwimEat made the gate
                 * animate at walk cadence, detached from the biting hands. */
                const struct ZSClip *land = zs_clip_land(type,
                    st == ZS_WALK_NOARM ? ZS_WALK :
                    st == ZS_EAT_NOARM ? ZS_EAT : st);
                if (land && land != c && land->file && land->frames > 0 &&
                    zs_armor_path(land->file, akind, stage, apath, sizeof(apath))) {
                    abase = land;
                    abase_frames = land->frames;
                    aframe = frame % land->frames;
                    at = zvs_page(apath, abase_frames, aframe,
                                  &af, &armor_frames, &armor_ok);
                }
            }
            /* Older clips may store the intact stage without a suffix. */
            if (!at && armor_ok && stage == 0 &&
                zs_armor_path(abase->file, akind, -1, apath, sizeof(apath)))
                at = zvs_page(apath, abase_frames, aframe, &af, &armor_frames, &armor_ok);
            if (!armor_ok) {
                /* Never draw/commit body-only while the actual helmet page is pending. */
                png_sprite_cache_note_atomic_wait(1);
                return -1;
            }
            have_armor = (at != NULL);
        }
    }
    vita2d_texture *door = NULL;int door_frame=0,door_frames=0;
    if(blast_door && zs_armor_path(c->file,"screendoor",-1,shield_path,sizeof(shield_path))){
        int door_ok=1;door=zvs_page(shield_path,frames,frame,&door_frame,&door_frames,&door_ok);
        if(!door_ok || (door&&!zs_pose_layer_drawable(door,door_frames,door_frame))){
            png_sprite_cache_note_atomic_wait(1);return -1;
        }
    }
    if (layered_front && zs_suffix_path(c->file, "shield_front", shield_path, sizeof(shield_path))) {
        int front_ok = 1;
        front = zvs_page(shield_path, frames, frame, &sf, &front_frames, &front_ok);
        if (!front_ok) {
                png_sprite_cache_note_atomic_wait(1);
                return -1;
            }
        have_front = (front != NULL);
    }

	/* Resolve and validate body + armor + front hands BEFORE drawing body.
     * A malformed resident page must not silently remove one of these
     * layers and still enter ZVState as a complete pose. */
    if (!use_atlas && !zs_pose_layer_drawable(tex, page_frames, local_frame))
        return -1;
    if (have_armor && !zs_pose_layer_drawable(at, armor_frames, af)) {
        png_sprite_cache_note_atomic_wait(1);
        return -1;
    }
    if (have_front && !zs_pose_layer_drawable(front, front_frames, sf)) {
        png_sprite_cache_note_atomic_wait(1);
        return -1;
    }
	int fw = use_atlas ? (int)atlas_entry->atlas.canvas_w : vita2d_texture_get_width(tex) / (page_frames > 0 ? page_frames : 1);
	int th = use_atlas ? (int)atlas_entry->atlas.canvas_h : vita2d_texture_get_height(tex);
	if (fw <= 0 || th <= 0) return -1;
	/* 缩放基准是「站立姿态的像素高度」，不是 cell 高 —— cell 高度里混着
	 * 死亡/游泳/跳舞动画撑出来的余量，按 cell 高归一化会让死亡动画夸张的
	 * 僵尸（橄榄球 239px cell vs 普通 178px）在场上莫名其妙地小一圈。 */
	/* v13x：身体 / 头 / 碎片三处共用 zs_ref_h()，不再各写一份兜底。
	 * th 仍用于下面撑杆跳脚线的相对比例换算。 */
	float scale = h / zs_ref_h(type);

	/* 脚底钉在 top + h：cell 内的 foot_y 就是站立姿态的脚底线。
	 * 水平按站立姿态中心对齐 cx，而不是 cell 中心（cell 左右也可能被
	 * 倒地的尸体撑偏）。 */
	float foot_y = ZSPR[type].foot_y;
    float ref_x = ZSPR[type].ref_cx;
    if (zs_dolphisn(type)) dolphisn_anchor(type,st,0,&ref_x,&foot_y);
	/* Polevaulter's common canvas includes a long pole and a large empty lower
	 * margin. In the existing 176px land sheets, grounded Walk/Eat and Run
	 * feet are around y=119; the generic y=140.9 anchor floats above ground.
	 *
	 * 2026-11-05 修复「撑杆跳僵尸死亡位置偏上」：这是**画布属性**，不是
	 * 状态属性。ZombiePolevaulter 的 Walk/Eat/Run/Jump/Death/DeathNoArm/
	 * Swim* 全部烘焙成 176px 同款画布（实测每张 PNG 高度都是 176），
	 * 脚线同样在 y≈119。旧代码按状态枚举列举，漏了 ZS_DEATH /
	 * ZS_DEATH_NOARM，于是僵尸一死就切回 foot_y=140.9，尸体整体往上跳
	 * 21.9 个美术像素 —— 场上看就是「尸体悬空 / 落点偏上」。
	 * 回退到 Walk clip 的 GASP/ANGER 等状态也有同样问题。
	 * 原作 TowerDefenseZombiePolevaulter.DieProcessing() 只改 timeScale，
	 * 不碰位置，尸体就该贴地和站立时同一条线。所以这里只按
	 * th + folder 判定，不再列举状态。 */
	/* v80：烘焙像素密度提到屏幕密度后 th 不再是 176，改成**相对比例**，
	 * 让脚线锚点与烘焙 target 解耦（119/176 = 0.6761，旧值在新旧分辨率下
	 * 都落在同一条身体线上）。 */
	if (ZSPR[type].folder && !strcmp(ZSPR[type].folder, "ZombiePolevaulter"))
		foot_y = (float)th * (119.0f / 176.0f);
	/* Rebuilt Zamboni giant sheets add seven top pixels to retain the head.
	 * Match the old foot position; old 189px sheets retain their old anchor. */
	if (ZSPR[type].folder &&
		(!strcmp(ZSPR[type].folder, "ZombieGargantuarZamboni") ||
		 !strcmp(ZSPR[type].folder, "ZombieGargantuarZamboniRedEyes")))
		foot_y += (float)th * (7.0f / 196.0f);   /* v80：同上，按相对比例 */
	float y = (top + h) - foot_y * scale * g_zs_sy;
	float x = cx - ref_x * scale * g_zs_sx;
    /* Wider DuckRider pages restore the previously filtered duck front.
     * Shift only the canvas origin; body size and its old world anchor stay. */
    float source_dx=0.0f;
    for(unsigned i=0;i<sizeof(DUCKRIDER_CLIPS)/sizeof(DUCKRIDER_CLIPS[0]);++i)
        if(c==&DUCKRIDER_CLIPS[i].clip){
            source_dx=DUCKRIDER_CLIPS[i].dx*scale*g_zs_sx;
            x+=source_dx;y+=DUCKRIDER_CLIPS[i].dy*scale*g_zs_sy;break;
        }


	int mirrored = (st == ZS_DISCO_MOONWALK) || facing_right;
    /* T39: exact same screen-space anchor for body, shield and hands.
     * Both reference offset and squash factor must be applied to all. */
    float mirrored_x = cx + ref_x * scale * g_zs_sx;
    mirrored_x-=source_dx;
    sprite_draw_stats_record(tex,0);
    if (use_atlas) {
        float ax,ay;
        float sx=mirrored ? -scale*g_zs_sx : scale*g_zs_sx;
        sprite_atlas_position(&atlas_frame,mirrored ? mirrored_x : x,y,sx,scale*g_zs_sy,&ax,&ay);
        draw_part_normal(tex,px_snap(ax),px_snap(ay),(float)atlas_frame.x,(float)atlas_frame.y,
                                       (float)atlas_frame.w,(float)atlas_frame.h,sx,scale*g_zs_sy,g_zs_tint);
    } else if (mirrored) {
		draw_part_mirrored(tex, px_snap(mirrored_x), px_snap(y),
			(float)local_frame * (float)fw, 0.0f, (float)fw, (float)th,
			scale*g_zs_sx, scale*g_zs_sy, g_zs_tint);
	} else {
		draw_part_normal(tex, px_snap(x), px_snap(y),
			(float)local_frame * (float)fw, 0.0f, (float)fw, (float)th,
			scale*g_zs_sx, scale*g_zs_sy, g_zs_tint);
	}

	/* 护甲装饰层：v154 已在绘制前按同一 frame / 同一 stage 解析完毕，
	 * 这里只提交顶点，不再做任何页查询或 fallback。 */
	if (have_armor && at && armor_frames > 0) {
		int afw = vita2d_texture_get_width(at) / armor_frames;
		int ath = vita2d_texture_get_height(at);
		if (afw > 0 && ath > 0) {
			if (af * afw >= vita2d_texture_get_width(at)) af = 0;
			float draw_x = mirrored ? mirrored_x : x;
			sprite_draw_stats_record(at, 0);
			if (mirrored)
				draw_part_mirrored(at, px_snap(draw_x), px_snap(y),
					(float)af * (float)afw, 0.0f,
					(float)afw, (float)ath,
					scale*g_zs_sx, scale*g_zs_sy, g_zs_tint);
			else
				draw_part_normal(at, px_snap(draw_x), px_snap(y),
					(float)af * (float)afw, 0.0f,
					(float)afw, (float)ath,
					scale*g_zs_sx, scale*g_zs_sy, g_zs_tint);
		}
	}
    /* The blast door is a second armor layer; keep it between the rear arm
     * (body) and the front hand. Resolve all pages before submitting any. */
    if(door && door_frames>0){
        int dw=vita2d_texture_get_width(door)/door_frames,dh=vita2d_texture_get_height(door);
        sprite_draw_stats_record(door,0);
        if(mirrored)draw_part_mirrored(door,px_snap(mirrored_x),px_snap(y),(float)(door_frame*dw),0,(float)dw,(float)dh,scale*g_zs_sx,scale*g_zs_sy,g_zs_tint);
        else draw_part_normal(door,px_snap(x),px_snap(y),(float)(door_frame*dw),0,(float)dw,(float)dh,scale*g_zs_sx,scale*g_zs_sy,g_zs_tint);
    }
	/* 铁门前景手：与 body / 门同一帧。可选层确认不存在时直接跳过。 */
	if (have_front && front && front_frames > 0) {
		int sw = vita2d_texture_get_width(front) / front_frames;
		int sh = vita2d_texture_get_height(front);
		if (sw > 0 && sh > 0) {
			if (sf * sw >= vita2d_texture_get_width(front)) sf = 0;
			float draw_x = mirrored ? mirrored_x : x;
			sprite_draw_stats_record(front, 0);
			if (mirrored)
				draw_part_mirrored(front, px_snap(draw_x), px_snap(y),
					(float)(sf * sw), 0.0f, (float)sw, (float)sh,
					scale*g_zs_sx, scale*g_zs_sy, g_zs_tint);
			else
				draw_part_normal(front, px_snap(draw_x), px_snap(y),
					(float)(sf * sw), 0.0f, (float)sw, (float)sh,
					scale*g_zs_sx, scale*g_zs_sy, g_zs_tint);
		}
	}
	if (g_zvs.active && !g_zvs.replay) {
		g_zvs.complete = 1;
		g_zvs.frame = frame;
		g_zvs.stage = stage;
		g_zvs.mode = 0;
	}
	return 1;
}

/* ---- v137：分层绘制（底图 + 同帧序层条带）-----------------------------
 * 层条带由 tools/bake_zombie_layers.py 用 raster_frame(only_layers=...)
 * 烘出，cell / 帧数 / 帧序与 body 条完全一致，图层自带的逐帧仿射在
 * 烘焙期就烘进像素了。所以运行时只做两件事：
 *   1) 把所有层页一起排队，找一个「全部 resident」的共同帧；
 *   2) 按 drawOrder 顺序、用同一个 x/y/scale/mirrored 逐层叠加。
 * 没有挂点计算、没有层间插值 —— 这正是现有 __armor_cone / __bucket
 * 已经验证过的那条链路，所以不会飘。
 *
 * 任何一层没到位就整只退回 draw_zombie_legacy()：v100 修过「返回已绘制
 * 却不提交顶点」让僵尸凭空消失的 bug，这里绝不重犯。 */
#define ZL_MAX_PAGES 8
typedef struct {
    char path[160];
    vita2d_texture *tex;
    int local, count;
} ZLayerPage;

static int zl_push(ZLayerPage *pg, int *n, const char *body, const char *suffix) {
    char path[160];
    if (*n >= ZL_MAX_PAGES) return 0;
    if (!zs_suffix_path(body, suffix, path, sizeof(path))) return 0;
    int k = *n;
    snprintf(pg[k].path, sizeof(pg[k].path), "%s", path);
    pg[k].tex = NULL; pg[k].local = 0; pg[k].count = 0;
    *n = k + 1;
    return 1;
}

static int draw_zombie_layered(int type, float cx, float top, float h,
                               int st, int var, float anim_t, int armor_alive,
                               float armor_ratio, int arm_off,
                               int facing_right, int imp_thrown,
                               unsigned int visual) {
    if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
    /* 这些状态要走整帧重合成的专用条（__noarm / __noimp / DISCO / DIGGER），
     * 分层底图没有对应版本，交给旧路径，避免拼出错误的身体。 */
    if (arm_off || imp_thrown || st >= ZS_NSTATES) return 0;
    if (st == ZS_WALK_NOARM || st == ZS_EAT_NOARM || st == ZS_DEATH_NOARM) return 0;
    /* 铁门有「身体 -> 门 -> 前景手」三段层序，分层底图目前只按 nohead 烘，
     * 先留给整帧路径，避免手和门错位。
     * v140：预留组合 ZombieFlagScreendoor 若日后带齐 __nohead / __head 等
     * 分层条带，应当允许走分层路径；这里只排除现有的正式铁门类型。
     * 没烘分层资源时本函数会在找齐层页那一步自然返回 0，落回整帧路径。 */
    if (type >= 0 && type < TD_ZOMBIE_DEF_COUNT &&
        strstr(TD_ZOMBIE_DEFS[type].name, "Screendoor") &&
        strcmp(TD_ZOMBIE_DEFS[type].name, "ZombieFlagScreendoor")) return 0;

    const struct ZSClip *c = zs_pick(type, st, var);
    if (!c || !c->file) return 0;
    AnimClip timing = zs_timing_value(c);
    if (st == ZS_EAT || st == ZS_ANGEREAT) timing.loop = 1;
    png_sprite_cache_workset_context(TD_ZOMBIE_DEFS[type].name,st,timing.loop,(float)timing.fps);
    int frames = c->frames;
    int frame = anim_clip_frame(&timing, anim_t);
    /* v154：回放时强制使用上一次完整状态的帧号。 */
    if (g_zvs.active && g_zvs.force_frame >= 0) frame = g_zvs.force_frame;
    if (frames <= 0 || frame < 0 || frame >= frames) return 0;

    ZLayerPage pg[ZL_MAX_PAGES];
    int n = 0;
    /* v146：植物头变体的「头」是独立部件，不是僵尸头层。
     * 顺序固定为 身体(__nohead) -> 植物头(__planthead) -> 胡子/水 -> 护甲，
     * 所以橄榄球头盔、路障、铁桶这些头部护甲永远压在植物头上面；护甲被
     * 磁力菇吸走时只少一层，植物头留在原位。 */
    int plant_head = zombie_head_is_plant(ZSPR[type].folder);
    if (!zl_push(pg, &n, c->file, "nohead")) return 0;
    if (plant_head) {
        if (!zl_push(pg, &n, c->file, "planthead")) return 0;
    } else if (!zl_push(pg, &n, c->file,
                        (visual & ZVIS_GROSSOUT) ? "head_grossout" : "head")) {
        return 0;
    }
    if (visual & ZVIS_MUSTACHE) zl_push(pg, &n, c->file, "mustache");
    if (visual & ZVIS_WATER)    zl_push(pg, &n, c->file, "water");

    /* v154：只在目标 frame 上组装全部图层，不再「找任意共同 resident 帧」。
     * 那条 candidate 循环会把 body / 头 / 水层一起退到旧页的最后一帧，
     * 就是用户看到的「动画停滞」。任一必需层仍在加载中 -> 返回 -1，由
     * draw_zombie_sprite 整只回放上一次完整状态。 */
    for (int i = 0; i < n; ++i) {
        int ok = 1;
        pg[i].tex = zvs_page(pg[i].path, frames, frame,
                             &pg[i].local, &pg[i].count, &ok);
        if (!ok) return -1;
        if (!pg[i].tex) {
            /* 基础层（__nohead / __head|__planthead）没烘 -> 落回整帧路径，
             * 保持 v100「绝不让僵尸凭空消失」的兼容行为。 */
            if (i < 2) return 0;
            /* 可选层（胡子 / 水）确认不存在：从本帧绘制列表移除。 */
            memmove(&pg[i], &pg[i + 1], (size_t)(n - i - 1) * sizeof(pg[0]));
            --n; --i;
        }
    }
    int chosen = frame;

    /* 护甲层与 water 的 __arm_front 也必须在提交顶点之前解析完，
     * 否则会出现「身体已换帧 / 护甲还停在完好阶段」的半套画面。 */
    vita2d_texture *at = NULL, *ft = NULL;
    int af = 0, ac = 0, ff = 0, fc = 0;
    int stage = -1, have_armor = 0, have_front = 0;
    if (zs_armor_visible(type, armor_alive) && zombie_sprite_has_armor(type)) {
        const char *akind = zs_armor_kind(type);
        stage = zs_armor_has_stages(akind)
              ? zombie_armor_visual_stage(armor_ratio) : -1;
        if (g_zvs.active && g_zvs.force_stage != ZVS_NO_STAGE)
            stage = g_zvs.force_stage;
        char apath[160];
        if (zs_armor_path(c->file, akind, stage, apath, sizeof(apath))) {
            int armor_ok = 1;
            at = zvs_page(apath, frames, chosen, &af, &ac, &armor_ok);
            /* A confirmed missing damaged layer never borrows intact armor. */
            if (!at && armor_ok && stage == 0 &&
                zs_armor_path(c->file, akind, -1, apath, sizeof(apath)))
                at = zvs_page(apath, frames, chosen, &af, &ac, &armor_ok);
            if (!armor_ok) {
                /* Never draw/commit body-only while the actual helmet page is pending. */
                png_sprite_cache_note_atomic_wait(1);
                return -1;
            }
            have_armor = (at != NULL);
        }
    }
    if (visual & ZVIS_WATER) {
        char fpath[160];
        if (zs_suffix_path(c->file, "arm_front", fpath, sizeof(fpath))) {
            int front_ok = 1;
            ft = zvs_page(fpath, frames, chosen, &ff, &fc, &front_ok);
            if (!front_ok) {
                png_sprite_cache_note_atomic_wait(1);
                return -1;
            }
            have_front = (ft != NULL);
        }
    }

    /* All layers, armor and foreground are resolved at this point.
     * Validate their cell dimensions before the first quad. Returning -1
     * here replays the previous complete pose, with no partial draw. */
    for (int i = 0; i < n; ++i)
        if (!zs_pose_layer_drawable(pg[i].tex, pg[i].count, pg[i].local))
            return -1;
    if (have_front && !zs_pose_layer_drawable(ft, fc, ff))
        return -1;
    if (have_armor && !zs_pose_layer_drawable(at, ac, af))
        return -1;

    float scale = h / zs_ref_h(type);
    float ax=ZSPR[type].ref_cx, ay=ZSPR[type].foot_y;
    if (zs_dolphisn(type)) dolphisn_anchor(type,st,0,&ax,&ay);
    float y = (top + h) - ay * scale * g_zs_sy;
    float x = cx - ax * scale * g_zs_sx;
    int mirrored = facing_right;
    float mirrored_x = cx + ax * scale * g_zs_sx;


    for (int i = 0; i < n; ++i) {
        int fw = (int)(vita2d_texture_get_width(pg[i].tex) / pg[i].count);
        int th = (int)vita2d_texture_get_height(pg[i].tex);
        if (fw <= 0 || th <= 0) continue;
        if (pg[i].local * fw >= (int)vita2d_texture_get_width(pg[i].tex))
            pg[i].local = 0;
        sprite_draw_stats_record(pg[i].tex, 0);
        if (mirrored)
            draw_part_mirrored(pg[i].tex, px_snap(mirrored_x), px_snap(y),
                (float)pg[i].local * fw, 0.0f, (float)fw, (float)th,
                scale * g_zs_sx, scale * g_zs_sy, g_zs_tint);
        else
            draw_part_normal(pg[i].tex, px_snap(x), px_snap(y),
                (float)pg[i].local * fw, 0.0f, (float)fw, (float)th,
                scale * g_zs_sx, scale * g_zs_sy, g_zs_tint);
    }

    /* v139：外侧右手（编号 27/28/30）压在泳圈上，用同帧 __arm_front 补画。
     * v154：纹理已在绘制前解析，缺页时整只回放，绝不单独借帧。 */
    if (have_front && ft && fc > 0) {
        int ffw = (int)(vita2d_texture_get_width(ft) / fc);
        int fth = (int)vita2d_texture_get_height(ft);
        if (ffw > 0 && fth > 0) {
            if (ff * ffw >= (int)vita2d_texture_get_width(ft)) ff = 0;
            float draw_x = mirrored ? mirrored_x : x;
            sprite_draw_stats_record(ft, 0);
            if (mirrored)
                draw_part_mirrored(ft, px_snap(draw_x), px_snap(y),
                    (float)ff * ffw, 0.0f, (float)ffw, (float)fth,
                    scale * g_zs_sx, scale * g_zs_sy, g_zs_tint);
            else
                draw_part_normal(ft, px_snap(x), px_snap(y),
                    (float)ff * ffw, 0.0f, (float)ffw, (float)fth,
                    scale * g_zs_sx, scale * g_zs_sy, g_zs_tint);
        }
    }
    /* 护甲装饰层：与整帧路径同一套 stage / 命名规则，同帧号叠加。
     * v148：植物头的层序是 body -> 植物头 -> 护甲。 */
    if (have_armor && at && ac > 0) {
        int afw = (int)(vita2d_texture_get_width(at) / ac);
        int ath = (int)vita2d_texture_get_height(at);
        if (afw > 0 && ath > 0) {
            if (af * afw >= (int)vita2d_texture_get_width(at)) af = 0;
            float draw_x = mirrored ? mirrored_x : x;
            sprite_draw_stats_record(at, 0);
            if (mirrored)
                draw_part_mirrored(at, px_snap(draw_x), px_snap(y),
                    (float)af * afw, 0.0f, (float)afw, (float)ath,
                    scale * g_zs_sx, scale * g_zs_sy, g_zs_tint);
            else
                draw_part_normal(at, px_snap(draw_x),
                    px_snap(y), (float)af * afw, 0.0f, (float)afw, (float)ath,
                    scale * g_zs_sx, scale * g_zs_sy, g_zs_tint);
        }
    }
    if (g_zvs.active && !g_zvs.replay) {
        g_zvs.complete = 1;
        g_zvs.frame = frame;
        g_zvs.stage = stage;
        g_zvs.mode = 1;
    }
    return 1;
}

/* v146：把植物头当成**独立部件**单独画（供火爆辣椒爆炸、倭瓜头飞出等演出用）。
 *
 * 和 draw_zombie_sprite 分开的原因：这些演出里身体要留在原地、头要自己动，
 * 所以头必须是可单独定位/缩放/淡出的一层。层条 __planthead 与 body 同 cell、
 * 同帧序，位置就是它正常挂在脖子上的位置 —— dx/dy=0 时和不拆层完全一致。
 *
 * dx/dy  : cell 像素偏移（缩放前），正数向右/向下
 * scale_m : 额外缩放倍数（绕头自身中心），1.0 = 原大小
 * rad    : 弧度旋转（同样绕头中心）；ZSPR.part 有头框时用它当支点，
 *          否则退回 cell 中心（见下方注释）
 * alpha  : 0..255，淡出用
 */
int draw_zombie_plant_head(int type, float cx, float top, float h,
                           int st, int var, float anim_t,
                           float dx, float dy, float scale_m,
                           float rad, int alpha, int facing_right) {
    if (type < 0 || type >= ZS_COUNT || !ZSPR[type].folder) return 0;
    if (!zombie_head_is_plant(ZSPR[type].folder)) return 0;
    const struct ZSClip *c = zs_pick(type, st, var);
    if (!c || !c->file) return 0;
    char path[160];
    if (!zs_suffix_path(c->file, "planthead", path, sizeof(path))) return 0;
    AnimClip timing = zs_timing_value(c);
    if (st == ZS_EAT || st == ZS_ANGEREAT) timing.loop = 1;
    png_sprite_cache_workset_context(TD_ZOMBIE_DEFS[type].name,st,timing.loop,(float)timing.fps);
    int frames = c->frames;
    int frame = anim_clip_frame(&timing, anim_t);
    if (frames <= 0 || frame < 0 || frame >= frames) return 0;
    int lf = 0, pc = 0;
    png_sprite_cache_workset_layer(path,frames,frame,0);
    vita2d_texture *t = png_sprite_page_aligned(path, frames, frame,
                                                &lf, &pc, NULL, 0);
    if (!t || pc <= 0) return 0;
    int fw = (int)(vita2d_texture_get_width(t) / pc);
    int th = (int)vita2d_texture_get_height(t);
    if (fw <= 0 || th <= 0) return 0;
    if (lf * fw >= (int)vita2d_texture_get_width(t)) lf = 0;

    if (!(scale_m > 0.05f && scale_m < 8.0f)) scale_m = 1.0f;
    float scale = h / zs_ref_h(type) * scale_m;
    float sy = scale * g_zs_sy;
    float x = cx - ZSPR[type].ref_cx * scale * g_zs_sx + dx;
    float y = (top + h) - ZSPR[type].foot_y * sy + dy;
    if (facing_right) {
        /* 镜像时 cell 原点要翻到另一侧：与分层路径同一套算法。 */
        x = cx + ZSPR[type].ref_cx * scale * g_zs_sx + dx;
    }
    float w = fw * scale * g_zs_sx, hh = th * sy;

    /* 旋转支点优先用烘焙期记下的头框中心（cell 像素 -> 屏幕）。
     * 植物头变体的 part 在 v146 由 compose 填好；没填的旧数据退回 cell 中心，
     * 会绕着身体转，属于「能用但不好看」的降级，不会画错像素。 */
    float px = x + w * 0.5f, py = y + hh * 0.5f;
    if (ZSPR[type].part[0] >= 0.0f) {
        float hx = ZSPR[type].part[0] + ZSPR[type].part[2] * 0.5f;
        float hy = ZSPR[type].part[1] + ZSPR[type].part[3] * 0.5f;
        float base_x = facing_right
            ? cx + ZSPR[type].ref_cx * scale * g_zs_sx
            : cx - ZSPR[type].ref_cx * scale * g_zs_sx;
        float base_y = (top + h) - ZSPR[type].foot_y * sy;
        float kx = facing_right ? -1.0f : 1.0f;   /* 镜像后 cell x 反向 */
        px = base_x + kx * hx * scale * g_zs_sx + dx;
        py = base_y + hy * sy + dy;
    }
    float draw_rad = facing_right ? -rad : rad;
    sprite_draw_stats_record(t, 0);
    vita2d_draw_texture_part_tint_scale_rotate(
        t, px_snap(px), px_snap(py),
        (float)lf * fw, 0.0f, (float)fw, (float)th,
        scale * g_zs_sx, sy, draw_rad,
        RGBA8(255, 255, 255, alpha < 0 ? 0 : (alpha > 255 ? 255 : alpha)));
    return 1;
}

/* v154/v161：绘制一只僵尸 —— 完整视觉状态决议 + 回放。
 * 战斗层用 set_entity、非战斗绘制用 set_preview 绑定身份；确实没有独立
 * PNG 的类型才退回 v153 的普通路径。 */
static int zvs_dispatch(int type, float cx, float top, float h,
                        int st, int var, float anim_t, int armor_alive,
                        float armor_ratio, int arm_off, int facing_right,
                        int imp_thrown, unsigned int visual, int forced_mode) {
    if(st==ZS_DEATH||st==ZS_DEATH_NOARM){
        const struct ZSClip *death=zs_pick(type,st,var);
        if(death&&!strncmp(death->file,"zombies/vehicle_death/",19))
            return draw_zombie_legacy(type,cx,top,h,st,var,anim_t,armor_alive,armor_ratio,arm_off,facing_right,imp_thrown);
    }
    if (forced_mode == 1)
        return draw_zombie_layered(type, cx, top, h, st, var, anim_t,
                                  armor_alive, armor_ratio, arm_off,
                                  facing_right, imp_thrown, visual);
    if (forced_mode == 0)
        return draw_zombie_legacy(type, cx, top, h, st, var, anim_t,
                                 armor_alive, armor_ratio, arm_off,
                                 facing_right, imp_thrown);
    int plant = (type >= 0 && type < ZS_COUNT && ZSPR[type].folder)
                ? zombie_head_is_plant(ZSPR[type].folder) : 0;
    if ((visual || plant) && zombie_sprite_has_layers(type)) {
        int r = draw_zombie_layered(type, cx, top, h, st, var, anim_t,
                                    armor_alive, armor_ratio, arm_off,
                                    facing_right, imp_thrown, visual);
        if (r == -1) return -1;   /* 分层页加载中：不能落回整帧路径换外观 */
        if (r == 1) return 1;
    }
    return draw_zombie_legacy(type, cx, top, h, st, var, anim_t,
                              armor_alive, armor_ratio, arm_off,
                              facing_right, imp_thrown);
}

static int draw_zombie_sprite_impl(int type, float cx, float top, float h,
                       int st, int var, float anim_t, int armor_alive,
                       float armor_ratio, int arm_off, int facing_right,
                       int imp_thrown) {
    if ((st==ZS_VEHICLE_THROW || st==ZS_VEHICLE_IDLE) && zs_vehicle_clip(type,st)) {
        int drawn = draw_zombie_legacy(type,cx,top,h,st,var,anim_t,armor_alive,
                                       armor_ratio,arm_off,facing_right,imp_thrown);
        /* These two direct paths bypass the normal VZState dispatcher,
         * but they are still full, exact-body presentations when drawn. */
        g_zs_pose_complete = (drawn == 1);
        return drawn;
    }
    if (st==ZS_POGO && zs_pogo_clip(type)) {
        int drawn = draw_zombie_legacy(type,cx,top,h,st,var,anim_t,armor_alive,
                                       armor_ratio,arm_off,facing_right,imp_thrown);
        g_zs_pose_complete = (drawn == 1);
        return drawn;
    }
    unsigned int visual = g_zs_visual & ZVIS_LAYER_MASK;
    if (g_zs_preview)
        g_zs_identity = zvs_preview_identity(g_zs_preview_tag, type, g_zs_slot);
    /* v150：气球飞行 / 破裂是整套替换条，缺页时 draw_balloon_state 已经
     * 返回 1 而不画任何东西（不回落地面 body、不回共享图），不纳入决议。 */
    if (st >= ZS_BALLOON_FLY && st <= ZS_BALLOON_POP &&
        draw_balloon_state(type, cx, top, h, st, anim_t, facing_right))
        return 1;
    /* v323：白天鹅升空同样是整套替换条，缺页也不回落分层/整帧路径。 */
    if (st == ZS_SWAN_FLY &&
        draw_swan_state(type, cx, top, h, st, anim_t, facing_right))
        return 1;
    /* v324c：植物头僵尸的待机 / 开火，整帧条。缺页（数据包里没有这套页）
     * 时 draw_pea_state 返回 0，必须把状态改回 ZS_WALK 再往下走 —— 下面的
     * 分层/整帧路径会拿 st 直接索引 clip_start[st]，而那张表只有 12 个槽
     * （ZS_NSTATES），42/43 会越界读到表外。 */
    if (st == ZS_PEA_IDLE || st == ZS_PEA_ATTACK) {
        if (draw_pea_state(type, cx, top, h, st, anim_t, facing_right)) return 1;
        st = ZS_WALK;
    }
    /* v152：蹦极系四段（Drop/Grab/Hold/Raise）同样是整套替换条，
     * 缺页也不回落分层/整帧路径 —— 那会闪一帧「挂着的僵尸」。 */
    if (st >= ZS_BUNGI_DROP && st <= ZS_BUNGI_RAISE &&
        draw_bungi_state(type, cx, top, h, st, anim_t, facing_right))
        return 1;
    /* v193h：海豚系四段（入水 / 滑行 / 跃起 / 上浮）同样是整套替换条。 */
    if (st >= ZS_DOLPHIN_JUMP_IN && st <= ZS_DOLPHIN_UP_EAT &&
        draw_dolphin_state(type, cx, top, h, st, anim_t, facing_right))
        return 1;
    /* v225：巨人投掷（Fire = 原版 anim_throw）。未登记的巨人变体返回 0，
     * 落到下面的常规路径继续画 Walk —— 只是没有投掷动作。
     * 素材页还没解码时同样落到 Walk，**不能**放它继续往下走到共享图那个
     * 「通用僵尸」：ZS_GARG_THROW 在 ZS_NSTATES 之外，legacy 路径取不到
     * clip 会返回 0，外层就会画一只张冠李戴的默认僵尸。 */
    if (st == ZS_GARG_THROW) {
        if (draw_garg_throw_state(type, cx, top, h, anim_t, facing_right,
                                  armor_alive, armor_ratio))
            return 1;
        /* A registered Fire clip with a pending body/helmet must never
         * produce Walk vertices and then label them Fire in the hold
         * history. Defer the whole pose; the outer layer may replay the
         * previous complete pose or use the same-character Walk fallback. */
        if (zombie_sprite_garg_throw_info(type, NULL, NULL, NULL))
            return 1;
        st = ZS_WALK; /* truly unregistered variant */
    }

    ZVState *sn = zvs_slot(g_zs_entity, g_zs_slot, g_zs_identity, type);
    int has_art = (type >= 0 && type < ZS_COUNT && ZSPR[type].folder != NULL);
    if (!sn || !has_art) {
        /* v156：绑定了实体却拿不到状态槽属于显式失败。绝不复用他人槽，
         * 也绝不落回 v153 的借帧 / 默认图路径 —— 有专属 PNG 的僵尸
         * 宁可空一帧，也不能画成另一只僵尸的状态。 */
        g_zvs.active = 0;
        if (!sn && g_zs_entity && has_art) { ++g_zvs_failures; return 1; }
        /* 确实没有独立贴图：v153 行为原样保留（非战斗绘制现在也会走上面
         * 的完整状态分支，不再落到这里）。 */
        return zvs_dispatch(type, cx, top, h, st, var, anim_t, armor_alive,
                            armor_ratio, arm_off, facing_right, imp_thrown,
                            visual, -1);
    }

    memset(&g_zvs, 0, sizeof(g_zvs));
    g_zvs.active = 1;
    g_zvs.cold = !sn->valid;
    g_zvs.force_frame = -1;
    g_zvs.force_stage = ZVS_NO_STAGE;
    int r = zvs_dispatch(type, cx, top, h, st, var, anim_t, armor_alive,
                         armor_ratio, arm_off, facing_right, imp_thrown,
                         visual, -1);

    if (r == 1 && g_zvs.complete && !g_zvs.degraded) {
        /* A successful atomic legacy/layered assembly is a complete
         * presentation even when it is a no-commit shadow/glow pass. */
        g_zs_pose_complete = 1;
        /* v171：剪影遍只复读、不提交。地面阴影层会在本体之前用同一帧同一
         * pose 调一次 draw_zombie_sprite；那一遍如果也提交，就会把状态表
         * 的 stamp/valid 往前推，干扰「缺页停在上一个完整画面」的判定。 */
        if (!g_zs_no_commit) {
            /* 原子提交：只有各层同帧、阶段正确的一次组装才成为新的完整状态。 */
            sn->identity = g_zs_identity;
            sn->type = type; sn->st = st; sn->var = var;
            sn->frame = g_zvs.frame; sn->stage = g_zvs.stage;
            sn->mode = g_zvs.mode; sn->visual = visual;
            sn->armor_alive = armor_alive; sn->armor_ratio = armor_ratio;
            sn->arm_off = arm_off; sn->imp_thrown = imp_thrown;
            sn->facing_right = facing_right;
            sn->in_pool = g_zs_in_pool; sn->dolphin = g_zs_dolphin;
            sn->cx=cx;sn->top=top;sn->h=h;
            sn->stamp = ++g_zvs_stamp; sn->valid = 1;
        }
        g_zvs.active = 0;
        return 1;
    }
    /* 目标状态的某一层尚未就绪（-1）、或本帧被降级（degraded）、或没有
     * 可用 clip（0）：整只复用上一次「完整且正确」的视觉状态，直到新页
     * 加载完成。绝不逐层借帧、绝不换阶段。 */
    /* After a vault the cached generic pose may still be the pre-entry
     * land walk. Defer to the last complete special pose instead. */
    if (sn->valid && zvs_compatible(sn, g_zs_identity, type) &&
        !((sn->in_pool!=g_zs_in_pool || sn->dolphin!=g_zs_dolphin) && zs_dolphisn(type))) {
        g_zvs.replay = 1;png_sprite_cache_workset_replay(1);
        g_zvs.force_frame = sn->frame;
        g_zvs.force_stage = sn->stage;
        g_zvs.complete = 0;
        /* v161：回放必须用「上一次完整状态」的全部决定性参数重走绘制。
         * 旧代码沿用了当前帧的 st/var/armor_alive/armor_ratio/arm_off/
         * imp_thrown，于是 zs_pick() 选中另一个 clip，force_frame 落到
         * 一个根本不存在的页
         * 上 -> zvs_page() 判 PENDING -> return -1 -> 整只什么都不画。
         * 这就是「缺页时没停在上一个画面，而是静默消失」的直接原因。 */
        int landing=sn->st==ZS_JUMP && st!=ZS_JUMP;
        int saved_pool = g_zs_in_pool, saved_dolphin = g_zs_dolphin;
        g_zs_in_pool = sn->in_pool;
        g_zs_dolphin = sn->dolphin;
        g_draw_replayed=1;
        int rr = zvs_dispatch(type, landing?sn->cx:cx, landing?sn->top:top, landing?sn->h:h, sn->st, sn->var, anim_t,
                              sn->armor_alive, sn->armor_ratio, sn->arm_off,
                              sn->facing_right, sn->imp_thrown,
                              sn->visual, sn->mode);
        if (rr != 1) ++g_zvs_failures;   /* 回放失败也计入正确性红线，不再静默 */
        g_zs_in_pool = saved_pool;
        g_zs_dolphin = saved_dolphin;
        g_zvs.replay = 0;png_sprite_cache_workset_replay(0);
    }
    g_zvs.active = 0;
    /* 对确定拥有专属 PNG 的僵尸，缺页时**绝不返回 0**：
     * 返回 0 会让 battle_render.c 画共享 zombie_walk.png，
     * 那就是「整只回退回普通僵尸」的源头。宁可空一帧。 */
    return 1;
}

/* Continuity covers special strips too (balloon/bungi/dolphin/Pogo),
 * including paths which historically returned success without a draw.
 * Only parameters are retained; cache pages are protected across prepare.
 * Generation/type checks prevent another entity inheriting this pose. */
void zombie_sprite_reset_history(void){
 memset(swan_strip_state,0,sizeof(swan_strip_state));
 memset(g_zvs_states,0,sizeof(g_zvs_states));
 memset(&g_zvs,0,sizeof(g_zvs));g_zs_entity=NULL;g_zs_slot=-1;g_zs_identity=0;
 g_zs_preview=0;g_draw_replayed=0;
}
/* T39: completely different silhouette families must never become cold
 * fallbacks for one another. A missing DolphinJump/JumpInWater page may hold
 * the last COMPLETE dolphin animation, not an unrelated Walk-on-land frame.
 * No new state/counters: only a render policy on the existing pose history. */
static int zs_special_family(int st) {
    if (st >= ZS_DOLPHIN_JUMP_IN && st <= ZS_DOLPHIN_UP_EAT) return 1;
    if (st >= ZS_BUNGI_DROP && st <= ZS_BUNGI_RAISE) return 2;
    if (st >= ZS_BALLOON_FLY && st <= ZS_BALLOON_POP) return 3;
    if (st == ZS_SWAN_FLY) return 4;
    if (st == ZS_PEA_IDLE || st == ZS_PEA_ATTACK) return 5;
    return 0;
}

static int draw_zombie_sprite_profiled(int type,float cx,float top,float h,int st,int var,
    float time,int armor_alive,float armor_ratio,int arm_off,int facing_right,int imp_thrown){
    g_draw_replayed=0;
    g_zs_pose_complete=0;
    if(type>=0 && type<TD_ZOMBIE_DEF_COUNT)png_sprite_cache_workset_context(TD_ZOMBIE_DEFS[type].name,st,st==ZS_WALK||st==ZS_EAT||st==ZS_ANGEREAT,12.0f);
    if(g_zs_preview)g_zs_identity=zvs_preview_identity(g_zs_preview_tag,type,g_zs_slot);
    /* One entity slot owns both the exact layered snapshot and the last
     * submitted whole-pose fallback. zvs_slot invalidates them together. */
    ZVState *history = zvs_slot(g_zs_entity, g_zs_slot, g_zs_identity, type);
    /* A placed/destroyed ladder is irreversible. An old complete pose with
     * the ladder must NOT be replayed while the new sans-ladder Walk/Eat PNG
     * is still pending. Invalidate both snapshots for this entity only. */
    if (history && history->valid && history->var == 0 && var != 0 &&
        !armor_alive && type >= 0 && type < ZS_COUNT &&
        ZSPR[type].folder &&
        !strncmp(ZSPR[type].folder, "ZombieLadder", 12)) {
        history->valid = 0;
        history->last_drawn.valid = 0;
    }
    ZHold *last = history ? &history->last_drawn : NULL;
    unsigned long long before=sprite_draw_stats_serial(0);
    (void)draw_zombie_sprite_impl(type,cx,top,h,st,var,time,armor_alive,armor_ratio,
                                  arm_off,facing_right,imp_thrown);
    if(sprite_draw_stats_serial(0)!=before){
        if(g_draw_replayed)png_sprite_cache_note_atomic_replay();
        if(last && g_zs_pose_complete && !g_zs_no_commit && !g_draw_replayed) {
            /* T37: record only a drawn, authoritative body pass. A glow
             * projection uses no_commit and must not replace this history.
             * Direction is part of the completed pose, like clip/stage. */
            *last = (ZHold){
                .identity = g_zs_identity, .valid = 1, .type = type,
                .st = st, .var = var, .armor_alive = armor_alive,
                .arm_off = arm_off, .imp_thrown = imp_thrown,
                .facing_right = facing_right,
                .in_pool = g_zs_in_pool, .dolphin = g_zs_dolphin,
                .time = time, .armor_ratio = armor_ratio,
                .cx = cx, .top = top, .h = h, .visual = g_zs_visual
            };
        }
        return 1;
    }
    int family = zs_special_family(st);
    if(last && last->valid &&
       (!family || zs_special_family(last->st) == family)){
        png_sprite_cache_workset_replay(1);
        unsigned visual=g_zs_visual;g_zs_visual=last->visual;
        int saved_pool = g_zs_in_pool, saved_dolphin = g_zs_dolphin;
        g_zs_in_pool = last->in_pool;
        g_zs_dolphin = last->dolphin;
        /* The terminal dolphin art includes the step. Replaying it at
         * the already advanced logical x would move the rider twice. */
        int discontinuity=(last->st==ZS_JUMP && st!=ZS_JUMP) ||
            (last->st!=st && (last->st==ZS_DOLPHIN_JUMP_IN || last->st==ZS_DOLPHIN_JUMP)
             && zs_dolphisn(type));
        (void)draw_zombie_sprite_impl(type,discontinuity?last->cx:cx,discontinuity?last->top:top,discontinuity?last->h:h,last->st,last->var,last->time,
            last->armor_alive,last->armor_ratio,last->arm_off,last->facing_right,last->imp_thrown);
        g_zs_in_pool = saved_pool;
        g_zs_dolphin = saved_dolphin;
        g_zs_visual=visual;png_sprite_cache_workset_replay(0);
        if(sprite_draw_stats_serial(0)!=before){
            png_sprite_cache_note_atomic_replay();
            sprite_draw_stats_hold(0,0);return 1;
        }
    }
    /* Takeoff may start halfway through the clip. Prefer this entity's last
     * complete flight pose above; otherwise borrow frame zero, not a land
     * body. A borrowed frame must not enter history at the requested time. */
    if (st == ZS_SWAN_FLY) {
        png_sprite_cache_workset_replay(1);
        (void)draw_swan_state(type, cx, top, h, st, 0.0f, facing_right);
        png_sprite_cache_workset_replay(0);
        if (sprite_draw_stats_serial(0) != before) {
            png_sprite_cache_note_atomic_replay();
            sprite_draw_stats_hold(0,0);
            return 1;
        }
    }
    /* Special silhouette strips have no logically equivalent land-Walk
     * fallback: land Walk while jumping into a pool is a wrong pose, even
     * if it is the same character. Wait for the exact page instead. */
    if (family) {
        sprite_draw_stats_hold(0, 1);
        return 1;
    }
    /* Cold/invalid identity: regular animations may attempt a resident
     * Walk clip of this SAME zombie, never shared ordinary-zombie art. */
    g_zvs.active=0;png_sprite_cache_workset_replay(1);
    (void)draw_zombie_legacy(type,cx,top,h,ZS_WALK,var,0,armor_alive,armor_ratio,
                            arm_off,facing_right,imp_thrown);
    png_sprite_cache_workset_replay(0);
    if(sprite_draw_stats_serial(0)!=before){sprite_draw_stats_hold(0,0);return 1;}
    sprite_draw_stats_hold(0,1);
    /* A cold dedicated sprite must never borrow the generic zombie artwork
     * at its own (possibly huge) canvas height. Existing exact-pose replay
     * and same-character Walk were already attempted above. */
    return type>=0 && type<ZS_COUNT && ZSPR[type].folder!=NULL;
}

int draw_zombie_sprite(int type,float cx,float top,float h,int st,int var,
 float time,int armor_alive,float armor_ratio,int arm_off,int facing_right,int imp_thrown){
 unsigned long long t=sprite_profile_begin(SDS_PHASE_ZOMBIE);
 int r=draw_zombie_sprite_profiled(type,cx,top,h,st,var,time,armor_alive,armor_ratio,arm_off,facing_right,imp_thrown);
 sprite_profile_end(SDS_PHASE_ZOMBIE,t);return r;
}

/* ---- v181：护甲图层（磁力吸附 / 打爆掉落）----------------------------
 * 见 zombie_sprite.h 的说明：护甲是独立图层，直接复用，不抠图。 */
int zombie_armor_sprite_info(int type, int stage, char *path, int cap,
                             int *frames, int *fw, int *fh) {
    if (type < 0 || type >= ZS_COUNT || !path || cap <= 0) return 0;
    if(zs_pogo_clip(type)) {
        int n=snprintf(path,cap,"zombies/%s/%s_PogoPole.png",ZSPR[type].folder,ZSPR[type].folder);
        if(n<0 || n>=cap)return 0;
        if(frames)*frames=1;
        if(fw)*fw=(int)ZSPR[type].cell_w;
        if(fh)*fh=(int)ZSPR[type].cell_h;
        return 1;
    }
    if (!zombie_sprite_has_armor(type)) return 0;
    const char *kind = zs_armor_kind(type);
    if (!kind || !kind[0]) return 0;
    /* 注意类型：zombie_sprite_clip() 对外是 AnimClip*，但表里实际是 ZSClip
     * （file/frames 同布局）。这里直接用 zs_pick() 拿 ZSClip，才能读 ->file。 */
    const struct ZSClip *c = zs_pick(type, ZS_WALK, 0);
    if (!c || !c->file || !c->file[0] || c->frames <= 0) return 0;
    /* 没有阶段图的 kind（铁门等）回落完好层，与原绘制口径一致 */
    if (stage >= 0 && !zs_armor_has_stages(kind)) stage = -1;
    /* 反向：有阶段图的 kind 一定没有「无后缀」那张，所以 -1 必须落到 stage0。
     * 磁力吸附传的就是 -1（此时 armor_hp 已被清零，算不出比例），
     * 不补这一条会去拼 __armor_<kind>.png、加载失败、整段飞行演出静默消失。 */
    if (stage < 0 && zs_armor_has_stages(kind)) stage = 0;
    if (!zs_armor_path(c->file, kind, stage, path, cap)) return 0;
    int local = 0, count = 0;
    vita2d_texture *t = png_sprite_page(path, c->frames, 0, &local, &count);
    if (!t || count <= 0) return 0;
    int tw = vita2d_texture_get_width(t) / count;
    int th = vita2d_texture_get_height(t);
    if (tw <= 0 || th <= 0) return 0;
    if (frames) *frames = count;
    if (fw) *fw = tw;
    if (fh) *fh = th;
    return 1;
}

float zombie_armor_bottom_frac(int type) {
    const char *kind = zs_armor_kind(type);
    return zombie_armor_bottom_frac_by_kind(kind);
}

void zombie_armor_pivot(int type, float *cx, float *cy) {
    const char *kind = zs_armor_kind(type);
    zombie_armor_pivot_frac_by_kind(kind, cx, cy);
}

void zombie_sprite_cell_origin(int type, float cx, float top, float h,
                               float *ox, float *oy) {
    if (type < 0 || type >= ZS_COUNT) {
        if (ox) *ox = cx;
        if (oy) *oy = top;
        return;
    }
    const struct ZSpr *z = &ZSPR[type];
    float scale = h / zs_ref_h(type);
    if (ox) *ox = cx - z->ref_cx * scale;
    if (oy) *oy = (top + h) - z->foot_y * scale;
}
