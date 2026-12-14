#include "asset_path.h"
/* render.c —— 渲染模块：贴图加载 / 精灵绘制 / 文字
 *
 * 文字用 vita2d 的 TrueType 通道（freetype），字体是游戏自带的 fzkt.ttf
 * （从 pck 的 .fontdata 里解出的原始 TTF，方正卡通体，含中文）。
 *
 * 对外接口保持"px = 点阵单元"的历史语义：内部换算成 font size = px * 7，
 * 这样所有调用点的字号不用改。
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <vita2d.h>

#include "render.h"
#include "texture_memory.h"
#include "shared_texture.h"
#include "../animation/texture_retire.h"
#include "sprite_desaturate.h"
#include "plant_tint.h"             /* v229：卡面按名染色（爆炸坚果红） */
#include "../gameplay/puff_cluster.h"  /* v246：小喷菇丛卡面（3 小喷菇 + 默认卡图） */
#include "../animation/plant_sprite.h" /* v268：盛水陶盆卡图路径 / 名字 */
#include "../scenes/plant_card_art.h"

static Sprite g_spr[S_COUNT];
static vita2d_font *g_font = NULL;
static vita2d_font *g_impact_font = NULL;
static vita2d_texture *g_plant_card_art;
static int g_plant_card_art_attempted;
/* v135 模仿者灰层：不再加载 pick_gray/ 的预烘焙图集。
 * 独立加载同一份原图集，在首次加载后原地做运行时降饱和，
 * 与战场植物共用 sprite_desaturate 的同一套数学（S=0，L / H / A 不变）。 */
static vita2d_texture *g_plant_card_art_gray;
static int g_plant_card_art_gray_attempted;
static vita2d_texture *g_seed_bank;
static int g_seed_bank_attempted;
/* Draw requests may mark a resource needed, but never decode it inside
 * GXM submission. Bounded fixed slots; no heap allocation. */
enum { CARD_COLOR, CARD_GRAY, CARD_WATER_COLOR, CARD_WATER_GRAY,
       CARD_PUFF_COLOR, CARD_PUFF_GRAY, CARD_BANK, CARD_RESOURCE_COUNT };
static unsigned card_pending;
static unsigned char sprite_pending[S_COUNT],sprite_failed[S_COUNT];
static int card_defer(unsigned slot) {
    if(!asset_png_is_drawing())return 0;
    card_pending|=1u<<slot;
    return 1;
}

vita2d_texture *original_seed_bank_texture(void) {
    if(!g_seed_bank_attempted && !card_defer(CARD_BANK)) {
        g_seed_bank_attempted=1;
        g_seed_bank=asset_load_png("app0:assets/game/pick/SeedBank.png");
    }
    return g_seed_bank;
}

static const PlantCardArt *find_card_art(const char *name) {
    if(!name) return NULL;
    for(unsigned i=0;i<sizeof(PLANT_CARD_ART)/sizeof(PLANT_CARD_ART[0]);++i)
        if(!strcmp(PLANT_CARD_ART[i].name,name)) return &PLANT_CARD_ART[i];
    return NULL;
}
/* ---- v250：小喷菇丛卡面 = 一张整立绘（pick/puff_cluster_card.png）----
 * 这个入口的语义和别的植物一致：**只画艺术窗内容**，卡框由调用方自己画
 * （选卡 / 传送带 draw_plant_packet_card / 图鉴 / 奖励 / 老虎机都会先画
 * PacketNormal）。v246 那套「PacketNormal + 三个卡面格」会在这里再叠一张
 * 缩小的卡框，出现「卡中卡」，v250 一并修掉。
 * gray（阳光不够的灰卡）用同一张 PNG 的降饱和孪生体，color 原样透传，
 * 与主路径逐像素口径一致。 */
static vita2d_texture *g_puff_art;
static vita2d_texture *g_puff_art_gray;
static int g_puff_art_tried;
static int g_puff_art_gray_tried;   /* v272：灰版独立惰性（见下） */
static int draw_puff_cluster_card(const char *name,float x,float y,
                                   float width,float height,
                                   vita2d_texture *atlas,unsigned int color,
                                   int gray) {
    (void)atlas;
    if(!puff_cluster_is(name)) return 0;
    if(!g_puff_art_tried && !card_defer(CARD_PUFF_COLOR)) {
        g_puff_art_tried=1;
        g_puff_art=asset_load_png(PUFF_CARD_ART_PATH);
    }
    /* v272：灰版改成独立惰性。预热（render_plant_card_prewarm）只解彩色版，
     * 不能再让 gray 请求因为「彩色版已 tried」而拿到空纹理 —— 那会让
     * 模仿者 / 阳光不足的灰卡在预热之后变成空卡框。 */
    if(gray && !g_puff_art_gray && !g_puff_art_gray_tried && !card_defer(CARD_PUFF_GRAY)) {
        g_puff_art_gray_tried=1;
        g_puff_art_gray=asset_load_png(PUFF_CARD_ART_PATH);
        if(g_puff_art_gray)
            (void)sprite_desaturate_texture(g_puff_art_gray,SPRITE_DESATURATE_FULL);
    }
    vita2d_texture *t = gray ? g_puff_art_gray : g_puff_art;
    if(!t) return 0;   /* 没加载出来就交回主路径（本植物无图集条目，最终什么都不画） */
    float tw=(float)vita2d_texture_get_width(t);
    float th=(float)vita2d_texture_get_height(t);
    if(tw<=0.0f || th<=0.0f) return 0;
    /* 立绘是整窗内容（含天空/草地底），直接铺满调用方给的艺术窗矩形。 */
    vita2d_draw_texture_tint_part_scale(t,x,y,0.0f,0.0f,tw,th,
                                        width/tw,height/th,color);
    return 1;
}
/* ---- v268：盛水陶盆卡面 = 用户手绘整窗卡图（pick/water_pot_card.png）--
 * 口径与上面小喷菇丛完全一致：整张 PNG 就是艺术窗内容（自带草地/天空底），
 * 铺满调用方给的矩形，卡框由调用方先画。gray 用同一张图的运行时降饱和
 * 孪生体，color（飞卡淡出 / 半透明灰卡）原样透传。
 * 它在 plant_card_art.h 生成表里没有条目，原先主路径会直接 return 0（空卡框）；
 * 现在提前拦下，选卡 / 传送带 / 图鉴 / 奖励 / 老虎机一起生效。 */
static vita2d_texture *g_water_pot_card;
static vita2d_texture *g_water_pot_card_gray;
static int g_water_pot_card_tried;
static int g_water_pot_card_gray_tried;   /* v272：灰版独立惰性（同小喷菇丛） */
static int draw_water_pot_card(const char *name,float x,float y,
                               float width,float height,
                               unsigned int color,int gray) {
    if(!name || strcmp(name,PLANT_WATER_POT_NAME)) return 0;
    if(!g_water_pot_card_tried && !card_defer(CARD_WATER_COLOR)) {
        g_water_pot_card_tried=1;
        g_water_pot_card=asset_load_png(PLANT_WATER_POT_CARD_ART);
    }
    if(gray && !g_water_pot_card_gray && !g_water_pot_card_gray_tried && !card_defer(CARD_WATER_GRAY)) {
        g_water_pot_card_gray_tried=1;
        g_water_pot_card_gray=asset_load_png(PLANT_WATER_POT_CARD_ART);
        if(g_water_pot_card_gray)
            (void)sprite_desaturate_texture(g_water_pot_card_gray,SPRITE_DESATURATE_FULL);
    }
    vita2d_texture *t = gray ? g_water_pot_card_gray : g_water_pot_card;
    if(!t) return 0;
    float tw=(float)vita2d_texture_get_width(t);
    float th=(float)vita2d_texture_get_height(t);
    if(tw<=0.0f || th<=0.0f) return 0;
    vita2d_draw_texture_tint_part_scale(t,x,y,0.0f,0.0f,tw,th,
                                        width/tw,height/th,color);
    return 1;
}
/* v99：飞卡动画要边飞边淡出。vita2d 是乘法混合，tint 只动 alpha 时就是纯淡出，
 * 所以卡面单独开一个带 color 的入口；gray=1 用运行时降饱和的灰图集。
 * 坐标逻辑与彩色版完全一致，灰卡和原卡逐像素对齐。 */
int draw_original_plant_card_rect_ex(const char *name,float x,float y,float width,float height,
                                     int gray,unsigned int color) {
    if(!name || width<=0.0f || height<=0.0f)return 0;
    /* v268：盛水陶盆用自己的卡图，不依赖下面的原作图集，提前拦下。 */
    if(draw_water_pot_card(name,x,y,width,height,color,gray)) return 1;
    /* v316：辣椒小喷菇没有图集卡面（PLANT_CARD_ART 无此行），艺术窗改用
     * 战场本体的 @hue50 色相变体首帧。放在图集判定之前 —— 图集里根本没
     * 它的格子，晚拦一步就只剩空窗。 */
    if(!strcmp(name,"PlantJalaPuffShroom")) {
        (void)plant_draw_jala_puff_card(x,y,width,height,gray,color);
        return 1;
    }
    vita2d_texture **tex=gray?&g_plant_card_art_gray:&g_plant_card_art;
    int *attempted=gray?&g_plant_card_art_gray_attempted:&g_plant_card_art_attempted;
    if(!*attempted && !card_defer(gray?CARD_GRAY:CARD_COLOR)) {
        *attempted=1;
        *tex=shared_texture_acquire("app0:assets/game/pick/plant_cards_original.png",
                     gray?SHARED_TEXTURE_GRAY:SHARED_TEXTURE_COLOR);
    }
    if(!*tex)return 0;
    /* v246：小喷菇丛走叠加卡面（灰卡 / 飞卡淡出的 color 原样透传）。 */
    if(draw_puff_cluster_card(name,x,y,width,height,*tex,color,gray)) return 1;
    const PlantCardArt *a=find_card_art(name);
    if(!a)return 0;
    /* v229：爆炸坚果卡面按原版 Color(255,64,64) 做乘法染色。
     * 只乘 RGB 不动 alpha —— 传入的 color 可能是飞卡淡出 / 半透明灰卡，
     * 直接替换成红色会把这些透明度一起丢掉。放在这个统一入口里，
     * 选卡界面、传送带、奖励卡、老虎机、图鉴、商店会一起生效。 */
    vita2d_draw_texture_tint_part_scale(*tex,x,y,a->x,a->y,64,64,
            width/64.0f,height/64.0f,
            plant_tint_mul_rgb(color, plant_tint_for(name)));
    return 1;
}
int draw_original_plant_card_rect(const char *name,float x,float y,float width,float height) {
    return draw_original_plant_card_rect_ex(name,x,y,width,height,0,0xFFFFFFFFu);
}
int draw_original_plant_card(const char *name,float x,float y,float size) {
    return draw_original_plant_card_rect(name,x,y,size,size);
}
/* v135 去饱和版：给模仿者「灰色选择层」用。源图集缺失时返回 0，调用方退回彩色卡面。 */
int draw_original_plant_card_rect_gray(const char *name,float x,float y,float width,float height) {
    return draw_original_plant_card_rect_ex(name,x,y,width,height,1,0xFFFFFFFFu);
}
int draw_original_plant_card_gray(const char *name,float x,float y,float size) {
    return draw_original_plant_card_rect_gray(name,x,y,size,size);
}

/* v272：卡面图集预热。
 *
 * 背景：这张图集是 1024x1472 RGBA（解出来 5.8MB 纹理）。原先它只在
 * 「第一次真的要画卡」时解码 —— 也就是玩家点进植物图鉴列表的那一帧，
 * 那一帧要同时解码 48 张卡的图集 + 首次画 48 个卡面，观感就是「进图鉴
 * 卡一下」。图鉴的 almanac_enter() 现在开头就把这三张解出来，把这次
 * 一次性开销并进场景切换，列表页首帧不再有额外停顿。
 *
 * 只预热彩色版：灰版（模仿者选择层）图鉴不用，晚点再解也不迟。 */
void render_plant_card_prewarm_one(unsigned step) {
    switch(step) {
    case 0:
        if(!g_plant_card_art_attempted) {
            g_plant_card_art_attempted=1;
            g_plant_card_art=shared_texture_acquire("app0:assets/game/pick/plant_cards_original.png",SHARED_TEXTURE_COLOR);
        }
        break;
    case 1:
        if(!g_water_pot_card_tried) {
            g_water_pot_card_tried=1;
            g_water_pot_card=asset_load_png(PLANT_WATER_POT_CARD_ART);
        }
        break;
    case 2:
        if(!g_puff_art_tried) {
            g_puff_art_tried=1;
            g_puff_art=asset_load_png(PUFF_CARD_ART_PATH);
        }
        break;
    case 3:
        if(!g_plant_card_art_gray_attempted) {
            g_plant_card_art_gray_attempted=1;
            g_plant_card_art_gray=shared_texture_acquire("app0:assets/game/pick/plant_cards_original.png",SHARED_TEXTURE_GRAY);
        }
        break;
    case 4:
        if(!g_water_pot_card_gray_tried) {
            g_water_pot_card_gray_tried=1;
            g_water_pot_card_gray=asset_load_png(PLANT_WATER_POT_CARD_ART);
            if(g_water_pot_card_gray)
                (void)sprite_desaturate_texture(g_water_pot_card_gray,SPRITE_DESATURATE_FULL);
        }
        break;
    case 5:
        if(!g_puff_art_gray_tried) {
            g_puff_art_gray_tried=1;
            g_puff_art_gray=asset_load_png(PUFF_CARD_ART_PATH);
            if(g_puff_art_gray)
                (void)sprite_desaturate_texture(g_puff_art_gray,SPRITE_DESATURATE_FULL);
        }
        break;
    default: break;
    }
}
void render_plant_card_prewarm(void) {
    for(unsigned i=0;i<3;i++)render_plant_card_prewarm_one(i);
}

/* v272：pvz_fzjz.ttf 的全局单例。
 *
 * 之前 pvz_nav_button.h（每 TU 一份 static）、scene_zen、scene_achievements、
 * battle_render 各自 vita2d_load_font_file 一次，1.5MB 的 TTF 被解析了 4 遍，
 * 内存里也躺着 4 份字体对象。这里统一成一份：第一次用到时加载，之后复用。
 * 返回值可能为 NULL（字体文件缺失），调用方按原来的分支处理。 */
static vita2d_font *g_pvz_fzjz;

vita2d_font *pvz_font_fzjz(void) {
    if(!g_pvz_fzjz) g_pvz_fzjz=asset_load_font("app0:assets/pvz_fzjz.ttf");
    return g_pvz_fzjz;
}

#define PX2SIZE(px) ((unsigned int)((px) * 7.0f + 0.5f))

typedef struct {
	const char *path;
	int frames;
} SpriteDef;

static const SpriteDef DEFS[S_COUNT] = {
	[S_BG]                 = { "app0:assets/game/bg_frontlawn.png", 1 },
	[S_ZOMBIE]             = { "app0:assets/game/zombie_walk.png", 32 },
	[S_MOWER]              = { "app0:assets/game/mower.png", 1 },
	/* v278：泳池 / 屋顶清洁车改用原作高清立绘（用户提供的成图，白底已抠成 alpha）。
	 * 两张的构图与 mower.png 不同，绘制高度在 draw_mowers() 里单独算。 */
	[S_POOL_CLEANER]       = { "app0:assets/game/pool_cleaner.png", 1 },
	[S_ROOF_CLEANER]       = { "app0:assets/game/roof_cleaner.png", 1 },
	[S_PEA]                = { "app0:assets/game/pea.png", 1 },
	[S_SNOWPEA]            = { "app0:assets/game/snowpea.png", 1 },
	[S_SUN]                = { "app0:assets/game/sun.png", SUN_FRAMES },
	/* v303 科技阳光（全息向日葵产出）：同一规格的 16 帧横条，只换贴图。 */
	[S_TECHSUN]            = { "app0:assets/game/TechSun.png", SUN_FRAMES },
	[S_PLANTS_ATLAS]       = { "app0:assets/game/plants_atlas.png", 1 },
	[S_PROJ_ATLAS]         = { "app0:assets/game/proj_atlas.png", 1 },
	[S_SOD]                = { "app0:assets/game/sod1.png", 1 },
	[S_SOD3]               = { "app0:assets/game/sod3.png", 1 },
	[S_SOD5]               = { "app0:assets/game/sod5.png", 1 },
	[S_BG_DAY]             = { "app0:assets/game/bg_frontlawn_day.png", 1 },
	[S_BG_NIGHT]           = { "app0:assets/game/bg_frontlawn_night.png", 1 },
	/* —— 各地图主背景（与 render.h 枚举一一对应，路径见 CMake FILE 注入）—— */
	[S_BG_BACKYARD]            = { "app0:assets/game/bg_backyard.png", 1 },
	[S_BG_BACKYARD_NIGHT]      = { "app0:assets/game/bg_backyard_night.png", 1 },
	[S_BG_BACKYARD_FULL]       = { "app0:assets/game/bg_backyard_full.png", 1 },
	[S_BG_BACKYARD_NIGHT_FULL] = { "app0:assets/game/bg_backyard_night_full.png", 1 },
	[S_BG_ROOF]                = { "app0:assets/game/bg_roof.png", 1 },
	[S_BG_ROOF_NIGHT]          = { "app0:assets/game/bg_roof_night.png", 1 },
	[S_BG_TREASURE_FL]         = { "app0:assets/game/bg_treasure_frontlawn.png", 1 },
	[S_BG_TREASURE_FL_NIGHT]   = { "app0:assets/game/bg_treasure_frontlawn_night.png", 1 },
	[S_BG_TREASURE_BY]         = { "app0:assets/game/bg_treasure_backyard.png", 1 },
	[S_BG_TREASURE_BY_NIGHT]   = { "app0:assets/game/bg_treasure_backyard_night.png", 1 },
	[S_BG_UNDEAD_LAWN]         = { "app0:assets/game/bg_undead_lawn.png", 1 },
	[S_BG_UNDEAD_HALFLAWN]     = { "app0:assets/game/bg_undead_halflawn.png", 1 },
	[S_BG_UNDEAD_EMPTY]        = { "app0:assets/game/bg_undead_empty.png", 1 },
	[S_BG_UNDEAD_BROKEN]       = { "app0:assets/game/bg_undead_broken.png", 1 },
	[S_BG_THREEPART]           = { "app0:assets/game/bg_threepart.png", 1 },
	[S_BG_THREEPART_NIGHT]     = { "app0:assets/game/bg_threepart_night.png", 1 },
	[S_BG_LAB]                 = { "app0:assets/game/bg_lab.png", 1 },
	[S_BG_LAB_ALERT]           = { "app0:assets/game/bg_lab_alert.png", 1 },
	[S_BG_LAB_RUINS]           = { "app0:assets/game/bg_lab_ruins.png", 1 },
	[S_BG_LAB_ALERT_RUINS]     = { "app0:assets/game/bg_lab_alert_ruins.png", 1 },
	[S_BG_MAGIC_GARDEN]        = { "app0:assets/game/bg_magic_garden.png", 1 },
	[S_BG_MAGIC_GARDEN_NIGHT]  = { "app0:assets/game/bg_magic_garden_night.png", 1 },
	[S_BG_MAGIC_POOL]          = { "app0:assets/game/bg_magic_pool.png", 1 },
	[S_BG_MAGIC_POOL_NIGHT]    = { "app0:assets/game/bg_magic_pool_night.png", 1 },
    [S_BG_FRONTLAWN_COLD]           = { "app0:assets/game/bg_frontlawn_cold.png", 1 },
    [S_BG_FRONTLAWN_COLD_BIG]       = { "app0:assets/game/bg_frontlawn_cold_big.png", 1 },
    [S_BG_FRONTLAWN_NIGHT_COLD]     = { "app0:assets/game/bg_frontlawn_night_cold.png", 1 },
    [S_BG_FRONTLAWN_NIGHT_COLD_BIG] = { "app0:assets/game/bg_frontlawn_night_cold_big.png", 1 },
    [S_BG_CHESS] = { "app0:assets/game/bg_chess.png", 1 },
    [S_BG_VAMPIRE] = { "app0:assets/game/bg_vampire.png", 1 },
    [S_BG_HEAVEN] = { "app0:assets/game/bg_heaven.png", 1 },
    [S_BG_FRONTLAWN_BIG] = { "app0:assets/game/bg_frontlawn_big.png", 1 },
    [S_BG_FRONTLAWN_NIGHT_BIG] = { "app0:assets/game/bg_frontlawn_night_big.png", 1 },
    [S_BG_FRONTLAWN_NIGHT_EMPTY] = { "app0:assets/game/bg_frontlawn_night_empty.png", 1 },
    [S_BG_OUTSIDE_FRONTLAWN] = { "app0:assets/game/bg_outside_frontlawn.png", 1 },
    [S_BG_OUTSIDE_FRONTLAWN_NIGHT] = { "app0:assets/game/bg_outside_frontlawn_night.png", 1 },
	/* v103：这三张是粒子纹理图集，横排 9 格（每格 37x37），不是单帧。
	 * 原作 MelonpultSplats.tscn / WinterMelonSplats.tscn / GoldMelonpultSplats.tscn
	 * 的 CanvasItemMaterial 都写 particles_anim_h_frames = 9；注册成 1 帧会让
	 * 绘制方按整条 334px 取样。 */
	[S_IMPACT_MELON] = { "app0:assets/game/MelonpultSplats.png", 9 },
    [S_IMPACT_WINTER] = { "app0:assets/game/WinterMelonSplats.png", 9 },
    [S_IMPACT_GOLD] = { "app0:assets/game/GoldMelonpultParticles.png", 9 },
    [S_IMPACT_FIRE] = { "app0:assets/game/FireballParticles.png", 1 },
    /* v92/v159 火豌豆真素材（tools/bake_fire_effects.py 从 pck 直接烘焙，
     * 见 native/assets/game/fire_fx_meta.json）：
     *   fire_pea.png        FirePea.res  25 帧，点燃后的金心火豌豆
     *   fire_pea_queen.png  FirePeaS.res 25 帧，向日葵女王的橙红追踪火球
     *   fire_splat.png      Fire.tres "Done" 46 帧命中火焰
     * v196：两套美术归属按维护者实机核对对调（只换贴图，行为不变）。 */
    [S_FIRE_PEA] = { "app0:assets/game/fire_pea.png", 25 },
    [S_FIRE_SPLAT] = { "app0:assets/game/fire_splat.png", 46 },
    [S_FIRE_PEA_QUEEN] = { "app0:assets/game/fire_pea_queen.png", 25 },
    [S_CHERRY_CLOUD] = { "app0:assets/game/ExplosionCloud.png", 1 },
    [S_CHERRY_POW] = { "app0:assets/game/ExplosionPowie.png", 1 },
    [S_PEA_BOMB_POW] = { "app0:assets/game/ExplosionPowiePea.png", 1 },
    [S_SUN_BOMB_POW] = { "app0:assets/game/SunBoomExplosionPowie.png", 1 },
    [S_IMITATER_CLOUDS] = { "app0:assets/game/ImitaterClouds.png", 2 },
    [S_IMITATER_PUFFS] = { "app0:assets/game/ImitaterPuffs.png", 8 },
    /* v95 冷冻特效：Icetrap = 原作 Asset/Texture/Character/Effect/Icetrap.png
     * （Frozen buff 的 ShowIceTrapVisual 挂的就是这张）；小雪点取自
     * Asset/Anime/Particles/Splats/SnowPeaParticles.png（3 帧 11x11）。
     * 由 tools/bake_ice_effects.py 从 pck 解码，见 ice_fx_meta.json。 */
    [S_ICETRAP] = { "app0:assets/game/Icetrap.png", 1 },
    [S_SPLAT_SNOWDOT] = { "app0:assets/game/SnowPeaParticles.png", 3 },
    [S_PROJECTILE_BUTTER] = { "app0:assets/game/ProjectileButter.png", 1 },
    [S_PROJECTILE_PUFF] = { "app0:assets/game/ProjectilePuffShroomPuff.png", 1 },
    [S_PROJECTILE_GLOOMPULT] = { "app0:assets/game/ProjectileGloompult.png", 1 },
    /* v214：骄阳子弹（维护者 2026-11-11 提供的 49x47 单帧）。
     * 独立 PNG、不进 proj_atlas —— 绘制侧按 Bullet.sunfire 分流，
     * 别的用 WhiteFirePea 图元的植物完全不受影响。 */
    [S_PROJECTILE_SUNFIRE] = { "app0:assets/game/SunFirePea.png", 1 },
    /* v285：骄阳仙人掌的骄阳尖刺。同样是独立 PNG、不进 proj_atlas ——
     * 只由 Bullet.sunspike 的绘制分支使用。 */
    [S_PROJECTILE_SUNCACTUS] = { "app0:assets/game/SunCactusSpike.png", 1 },
    [S_SPLAT_PEA] = { "app0:assets/game/PeaSplats.png", 1 },
    [S_SPLAT_SNOWPEA] = { "app0:assets/game/SnowPeaSplats.png", 4 },
    [S_SPLAT_STAR] = { "app0:assets/game/StarSplats.png", 1 },
    [S_SPLAT_SNOWSTAR] = { "app0:assets/game/SnowStarSplats.png", 1 },
    [S_SPLAT_ZOMBIEPEA] = { "app0:assets/game/ZombiePeaSplats.png", 1 },
	[S_BUTTER_SPLAT]       = { "app0:assets/game/butter_splat.png", 1 },
	[S_ZOMBIE_HEAD_GROSSOUT] = { "app0:assets/game/ZombieHeadGrossout.png", 1 },
	[S_ZOMBIES_WON]       = { "app0:assets/game/zombies_won.png", 1 },
	[S_SHADOW]             = { "app0:assets/game/shadow.png", 1 },
	[S_CHAR_SHADOW]        = { "app0:assets/game/char_shadow.png", 1 },
	/* v201 掉落物：巧克力直接复用禅境花园图标（CMake 已经打包同一张）。 */
	[S_CHOCOLATE]          = { "app0:assets/game/zen/icons/chocolate.png", 1 },
	/* v202：礼盒（逆向 Present.png / PresentOpen.png，与 IMAGE_PRESENT 同名资源）。 */
	[S_PRESENT]            = { "app0:assets/game/zen/icons/present.png", 1 },
	[S_PRESENT_OPEN]       = { "app0:assets/game/zen/icons/present_open.png", 1 },
	[S_ZOMBIE_CRATER]      = { "app0:assets/game/zombie_craters.png", 1 },
	/* v159 宝石迷阵原作素材（tools/export_bgh_assets.py 从 pck 导出） */
	[S_BGH_BG_WOOD]           = { "app0:assets/game/bgh/bg_wood.png", 1 },
	[S_BGH_BTN_BROWN]         = { "app0:assets/game/ui/beghouled/button.png", 1 },
	[S_BGH_BTN_BROWN_DOWN]    = { "app0:assets/game/ui/beghouled/button_selected.png", 1 },
	[S_BGH_BTN_PURPLE]        = { "app0:assets/game/ui/beghouled/button.png", 1 },
	[S_BGH_BTN_PURPLE_SMALL]  = { "app0:assets/game/bgh/btn_purple_small.png", 1 },
	[S_BGH_PRICE_TAG]         = { "app0:assets/game/bgh/price_tag.png", 1 },
	[S_BGH_PANEL_PAPER]       = { "app0:assets/game/ui/beghouled/panel.png", 1 },
	[S_BGH_THUMB_SWAP]        = { "app0:assets/game/bgh/thumb_swap.png", 1 },
	[S_BGH_THUMB_TWIST]       = { "app0:assets/game/bgh/thumb_twist.png", 1 },
	[S_BGH_FLASH]             = { "app0:assets/game/bgh/flash.png", 13 },
	/* v160 原版 PVZ 商店卡面 / Beghouled 专用图（见 render.h 注释） */
	[S_BGH_SHOP_UPGRADE]      = { "app0:assets/game/bgh/shop_upgrade.png", 1 },
	[S_BGH_SHOP_CRATER]       = { "app0:assets/game/bgh/shop_crater.png", 1 },
	[S_BGH_SHOP_SHUFFLE]      = { "app0:assets/game/bgh/shop_shuffle.png", 1 },
	[S_BGH_SHOP_TALLNUT]      = { "app0:assets/game/bgh/shop_tallnut.png", 1 },
	[S_BGH_CRATER]            = { "app0:assets/game/bgh/crater.png", 1 },
	[S_BGH_TWIST_OVERLAY]     = { "app0:assets/game/bgh/twist_overlay.png", 1 },
};

static unsigned background_clock,background_used[S_COUNT];
int render_sprite_is_background(int id){return id>=0&&id<S_COUNT&&DEFS[id].path&&strstr(DEFS[id].path,"assets/game/bg_")!=NULL;}
static int render_sprite_is_beghouled(int id){return id>=S_BGH_BG_WOOD&&id<=S_BGH_TWIST_OVERLAY;}
int render_sprite_is_deferred(int id){return render_sprite_is_background(id)||render_sprite_is_beghouled(id);}
static void load_sprite(int id){
 g_spr[id].tex=shared_texture_acquire(DEFS[id].path,SHARED_TEXTURE_COLOR);
 if(g_spr[id].tex){g_spr[id].w=vita2d_texture_get_width(g_spr[id].tex);g_spr[id].h=vita2d_texture_get_height(g_spr[id].tex);}
}
/* v362 启动分片加载 ------------------------------------------------------
 * 102 个精灵（含 1440x1728 的植物图集、2048x128 的阳光横条）原本在标题页
 * 一次解完，进度条只能停在那儿等。拆成 begin + step 之后，主循环可以在
 * 授权页 / 宝开 LOGO 放映的那几秒里就把它们装进来，标题页的加载条几乎
 * 一出现就走满。
 *
 * 调用约束：begin / step 都必须在 vita2d_start_drawing() 之外调用。
 * load_sprite → shared_texture_acquire → asset_load_png 会创建 GPU 纹理，
 * 不能与一帧绘制交错提交。
 *
 * 幂等：begin 只初始化一次，step 从游标续跑。shared_texture 是引用计数，
 * 重复 acquire 会涨引用，所以不能用「再跑一遍 render_init」来补进度。
 *
 * v363 重图集通道：解码最贵的那几张不从轻量通道装，改由调用方用
 * allow_heavy 授权 —— 只在「画面静止窗口」装。淡入淡出阶段画面在变化，
 * 单张几十毫秒的解码会掉一帧，看得出来；全亮段整屏静止，同一耗时不可见。
 *
 * v365 预算边界：时间片只能在两张图之间切，单张解码不可中断 —— 所以
 * 「每帧给 N 毫秒」对一张超预算的图无效，它仍会把那一帧撑爆。调用方
 * （main.c）因此只在全亮段切时间片，并对窗口末尾留出重图集的余量；
 * 装不完的部分顺延到标题页加载条。这里不做抢占，也做不到。 */
static const int HEAVY_SPRITES[] = { S_PLANTS_ATLAS };
#define HEAVY_SPRITE_COUNT ((int)(sizeof(HEAVY_SPRITES) / sizeof(HEAVY_SPRITES[0])))
/* 纳入标准：非延迟项里解码耗时明显超出一帧预算的。目前只有植物图集
 * 1440x1728 = 2.49M 像素；第二大的非延迟项是 512x448 的弹药图集，只占
 * 它的 1/15，装了也看不出来。新增大图集请一并加进来。 */

static int render_init_is_heavy(int id) {
	for (int k = 0; k < HEAVY_SPRITE_COUNT; k++)
		if (HEAVY_SPRITES[k] == id) return 1;
	return 0;
}

static int s_init_cursor = -1;   /* 轻量通道游标 0..S_COUNT */
static int s_init_heavy;         /* 重图集通道游标 0..HEAVY_SPRITE_COUNT */
static int s_init_light_done;    /* 轻量通道已计数项（延迟项也计） */
static int s_init_heavy_done;    /* 重图集已装项 */

void render_init_begin(void) {
	if (s_init_cursor >= 0) return;
	g_font = asset_load_font("app0:assets/font.ttf");
	g_impact_font = asset_load_font("app0:assets/impact.ttf");
	for (int i = 0; i < S_COUNT; i++) {
		g_spr[i].tex = NULL;
		g_spr[i].frames = DEFS[i].frames;
		g_spr[i].w = g_spr[i].h = 0;
	}
	s_init_cursor = 0;
	s_init_heavy = 0;
	s_init_light_done = 0;
	s_init_heavy_done = 0;
}

int render_init_total(void) { return S_COUNT; }
int render_init_done_count(void) {
	return s_init_cursor < 0 ? 0 : s_init_light_done + s_init_heavy_done;
}
int render_init_finished(void) {
	return s_init_cursor >= S_COUNT && s_init_heavy >= HEAVY_SPRITE_COUNT;
}
int render_init_heavy_pending(void) {
	return s_init_heavy < HEAVY_SPRITE_COUNT;
}

int render_init_step_ex(int max_items, void (*progress)(int done, int total), int allow_heavy) {
	if (s_init_cursor < 0) render_init_begin();
	if (max_items < 1) max_items = 1;
	int done_items = 0;
	while (s_init_cursor < S_COUNT && done_items < max_items) {
		int i = s_init_cursor++;
		/* 重图集不在这一遍装：不占预算、也不动进度（进度只报真实增量）。 */
		if (render_init_is_heavy(i)) continue;
		if (!render_sprite_is_background(i) && !render_sprite_is_beghouled(i)) {
			load_sprite(i);
			/* 背景 / 宝石迷阵那几张留给 render_prepare_deferred()，w/h 保持 0。 */
			if (g_spr[i].tex) {
				g_spr[i].w = vita2d_texture_get_width(g_spr[i].tex);
				g_spr[i].h = vita2d_texture_get_height(g_spr[i].tex);
			}
		}
		++s_init_light_done;
		++done_items;
		if (progress) progress(render_init_done_count(), S_COUNT);
	}
	if (s_init_cursor < S_COUNT) return RENDER_INIT_MORE;
	/* 轻量项都装完了，只剩重图集：不在静止窗口就整帧让出，不要空转吃预算。 */
	if (!allow_heavy && s_init_heavy < HEAVY_SPRITE_COUNT) return RENDER_INIT_BLOCKED;
	while (s_init_heavy < HEAVY_SPRITE_COUNT && done_items < max_items) {
		int id = HEAVY_SPRITES[s_init_heavy++];
		++s_init_heavy_done;
		++done_items;
		if (!render_sprite_is_deferred(id)) {
			load_sprite(id);
			if (g_spr[id].tex) {
				g_spr[id].w = vita2d_texture_get_width(g_spr[id].tex);
				g_spr[id].h = vita2d_texture_get_height(g_spr[id].tex);
			}
		}
		if (progress) progress(render_init_done_count(), S_COUNT);
	}
	return render_init_finished() ? RENDER_INIT_DONE : RENDER_INIT_MORE;
}

int render_init_step(int max_items, void (*progress)(int done, int total)) {
	return render_init_step_ex(max_items, progress, 1);
}

void render_init_with_progress(void (*progress)(int done, int total)) {
	render_init_begin();
	while (render_init_step_ex(1, progress, 1) != RENDER_INIT_DONE) { }
}

void render_init(void) { render_init_with_progress(NULL); }
/* Only Beghouled uses this contiguous resource group. The first screen can
 * now avoid these images entirely. Do not free outside a completed draw. */
void render_beghouled_enter(void) {
 static const int game_art[] = {
     S_BGH_BTN_PURPLE, S_BGH_PANEL_PAPER, S_BGH_FLASH,
     S_BGH_SHOP_UPGRADE, S_BGH_SHOP_CRATER, S_BGH_SHOP_SHUFFLE,
     S_BGH_CRATER, S_BGH_TWIST_OVERLAY,
 };
 for (unsigned i = 0; i < sizeof(game_art) / sizeof(game_art[0]); ++i)
     if (!g_spr[game_art[i]].tex) load_sprite(game_art[i]);
}
void render_beghouled_leave(void) {
 /* All owners released before one GPU fence; returns memory to the allocator
  * before the next scene allocates its own large atlas. */
 for(int i=S_BGH_BG_WOOD;i<=S_BGH_TWIST_OVERLAY;i++)if(g_spr[i].tex) {
  shared_texture_release(&g_spr[i].tex);
  g_spr[i].w=g_spr[i].h=0;
 }
 texture_retire_flush();
}
/* GPU mapped bytes for render.c-managed textures. Fonts and Vita2D/GXM
 * internal allocations belong to the untracked kernel-memory remainder. */
typedef struct {const char *path;const vita2d_texture *tex;} RenderMemItem;
static unsigned render_mem_items(RenderMemItem *dst,unsigned cap) {
 unsigned n=0;
 for(int i=0;i<S_COUNT;i++)if(g_spr[i].tex&&n<cap) {
  /* Alias sprite IDs can share one GPU allocation. Do not count twice. */
  int already=0;
  for(unsigned j=0;j<n;j++)if(dst[j].tex==g_spr[i].tex){already=1;break;}
  if(!already)dst[n++]=(RenderMemItem){DEFS[i].path,g_spr[i].tex};
 }
 const RenderMemItem extra[]={
  {"pick/SeedBank.png",g_seed_bank},
  {"pick/plant_cards_original.png",g_plant_card_art},
  {"pick/plant_cards_original_gray",g_plant_card_art_gray},
  {"pick/puff_cluster_card.png",g_puff_art},
  {"pick/puff_cluster_card_gray",g_puff_art_gray},
  {"pick/water_pot_card.png",g_water_pot_card},
  {"pick/water_pot_card_gray",g_water_pot_card_gray}
 };
 for(unsigned i=0;i<sizeof(extra)/sizeof(extra[0]);i++)
  if(extra[i].tex&&n<cap)dst[n++]=extra[i];
 return n;
}
void render_texture_stats(RenderTextureStats *out) {
 if(!out)return;
 memset(out,0,sizeof(*out));
 RenderMemItem items[S_COUNT+8];unsigned n=render_mem_items(items,S_COUNT+8);
 for(unsigned i=0;i<n;i++) {
  texture_ledger_observe(items[i].tex,TEX_LEDGER_GLOBAL);
  TextureMemory m=texture_memory_allocation(items[i].tex);
  out->cdram_bytes+=m.cdram;out->other_gpu_bytes+=m.other;
  out->total_bytes+=m.total;++out->textures;
  out->estimated+=(unsigned)(m.estimated!=0);
 }
}
void render_texture_report(FILE *out,unsigned top) {
 if(!out)return;
 RenderMemItem items[S_COUNT+8];unsigned n=render_mem_items(items,S_COUNT+8);
 TextureMemory sizes[S_COUNT+8];
 RenderTextureStats totals={0};
 for(unsigned i=0;i<n;i++) {
  sizes[i]=texture_memory_allocation(items[i].tex);
  totals.cdram_bytes+=sizes[i].cdram;totals.other_gpu_bytes+=sizes[i].other;
  totals.total_bytes+=sizes[i].total;++totals.textures;
  totals.estimated+=(unsigned)(sizes[i].estimated!=0);
 }
 fprintf(out,"TEXTURE_OWNER owner=GLOBAL resident=%llu cdram=%llu user_gpu=%llu textures=%u estimated=%u\n",
  totals.total_bytes,totals.cdram_bytes,totals.other_gpu_bytes,totals.textures,totals.estimated);
 unsigned char seen[S_COUNT+8]={0};if(top>n)top=n;
 for(unsigned rank=0;rank<top;rank++) {
  int best=-1;
  for(unsigned i=0;i<n;i++)if(!seen[i]&&(best<0||sizes[i].total>sizes[best].total))best=(int)i;
  if(best<0)break;
  seen[best]=1;
  fprintf(out,"TEXTURE_TOP owner=GLOBAL rank=%u cdram=%llu user_gpu=%llu bytes=%llu path=%s\n",
   rank+1,sizes[best].cdram,sizes[best].other,sizes[best].total,items[best].path);
 }
}

void draw_impact_number(float x,float y,int height,unsigned int color,const char *str,int centered) {
    if(!str || !*str || height<=0)return;
    /* Impact digits occupy approximately 0.78 em. x is either left or center. */
    unsigned int size=(unsigned int)((float)height/0.78f+0.5f);
    if(g_impact_font) {
        if(centered)x-=vita2d_font_text_width(g_impact_font,size,str)*0.5f;
        vita2d_font_draw_text(g_impact_font,(int)x,(int)(y+height),color,size,str);
    } else {
        float px=(float)height/7.0f;
        if(centered)draw_text_center(x,y,px,color,str);else draw_text(x,y,px,color,str);
    }
}

int render_font_ok(void) { return g_font != NULL; }

Sprite *spr(int id) {
 if(id<0||id>=S_COUNT)id=0;
 /* Defensive fallback for any out-of-scene BGH user. Normal Beghouled
  * access is prewarmed by render_beghouled_enter() before its first draw. */
 if(render_sprite_is_beghouled(id)&&!g_spr[id].tex&&!sprite_failed[id]) {
  if(asset_png_is_drawing())sprite_pending[id]=1;
  else {load_sprite(id);sprite_failed[id]=g_spr[id].tex==NULL;}
 }
 if(render_sprite_is_background(id)){
  if(!g_spr[id].tex&&!sprite_failed[id]){
   if(asset_png_is_drawing()) {
    sprite_pending[id]=1;
    return &g_spr[id];
   }
   int count=0,oldest=-1;
   for(int i=0;i<S_COUNT;i++)if(render_sprite_is_background(i)&&g_spr[i].tex){
    count++;if(oldest<0||background_used[i]<background_used[oldest])oldest=i;
   }
   if(count>=3&&oldest>=0){
    shared_texture_release(&g_spr[oldest].tex);
    /* It is about to be replaced with another background, so finish GPU
     * retirement before the replacement can claim the freed CDRAM. */
    texture_retire_flush();
    g_spr[oldest].w=g_spr[oldest].h=0;
   }
   load_sprite(id);
   sprite_failed[id]=g_spr[id].tex==NULL;
  }
  background_used[id]=++background_clock;
 }
 return &g_spr[id];
}
void render_prewarm_background(int id){if(render_sprite_is_background(id))(void)spr(id);}

void render_release_background_cache(void) {
    for (int id = 0; id < S_COUNT; ++id) {
        if (!render_sprite_is_background(id)) continue;
        shared_texture_release(&g_spr[id].tex);
        g_spr[id].w = g_spr[id].h = 0;
        background_used[id] = 0;
    }
    background_clock = 0;
}

/* One deferred fixed-art operation per prepare call. The normal battle entry
 * prewarms the expected background; a draw miss requests a later preparation. */
void render_prepare_deferred(void) {
    if(asset_png_is_drawing())return;
    for(int id=0;id<S_COUNT;id++)if(sprite_pending[id]){
        sprite_pending[id]=0;
        if(!g_spr[id].tex&&!sprite_failed[id]){(void)spr(id);return;}
    }
    static const unsigned steps[]={0,3,1,4,2,5};
    for(unsigned i=0;i<CARD_RESOURCE_COUNT;i++)if(card_pending&(1u<<i)){
        card_pending&=~(1u<<i);
        if(i==CARD_BANK)(void)original_seed_bank_texture();
        else render_plant_card_prewarm_one(steps[i]);
        return;
    }
}
void render_clear_deferred(void) {
    memset(sprite_pending,0,sizeof(sprite_pending));
    memset(sprite_failed,0,sizeof(sprite_failed));
    card_pending=0;
    if (!g_plant_card_art) g_plant_card_art_attempted = 0;
    if (!g_plant_card_art_gray) g_plant_card_art_gray_attempted = 0;
    if (!g_seed_bank) g_seed_bank_attempted = 0;
}


void draw_sprite(Sprite *s, float x, float y, float h, int frame) {
	if (!s || !s->tex || s->h == 0) return;
	float fw = (float)s->w / (float)(s->frames > 0 ? s->frames : 1);
	if (frame < 0) frame = 0;
	if (s->frames > 0) frame %= s->frames;
	float scale = h / (float)s->h;
	vita2d_draw_texture_part_scale(s->tex, x, y,
			(float)frame * fw, 0.0f, fw, (float)s->h, scale, scale);
}

void draw_sprite_center(Sprite *s, float cx, float y, float h, int frame) {
	if (!s || !s->tex || s->h == 0) return;
	float fw = (float)s->w / (float)(s->frames > 0 ? s->frames : 1);
	float scale = h / (float)s->h;
	draw_sprite(s, cx - fw * scale * 0.5f, y, h, frame);
}

void draw_sprite_tint(Sprite *s, float x, float y, float h, int frame,
		unsigned int tint) {
	if (!s || !s->tex || s->h == 0) return;
	float fw = (float)s->w / (float)(s->frames > 0 ? s->frames : 1);
	if (frame < 0) frame = 0;
	if (s->frames > 0) frame %= s->frames;
	float scale = h / (float)s->h;
	vita2d_draw_texture_tint_part_scale(s->tex, x, y,
			(float)frame * fw, 0.0f, fw, (float)s->h, scale, scale, tint);
}

/* 植物图集绘制：按内容区域取图，脚底对齐
 *
 * aw/ah <= 0 表示「美术资源还没补」，按用户 2026-10-31 的约定
 * 先用白图占位（美术统一放到最后处理），画一个浅白方块标出占位。 */
/* 绕图像中心旋转的公共实现（弹丸 / 保龄球共用），实现在文件下方。 */
static void draw_part_rotated(vita2d_texture *tex, float ax, float ay, float aw, float ah,
                              float cx, float cy, float h, float angle);

void draw_plant_at(int ax, int ay, int aw, int ah,
		float cx, float bottom, float h) {
	Sprite *s = &g_spr[S_PLANTS_ATLAS];
	if (aw <= 0 || ah <= 0) {
		float w = h * 0.75f;
		vita2d_draw_rectangle(cx - w * 0.5f, bottom - h, w, h,
				RGBA8(235, 235, 235, 210));
		return;
	}
	if (!s->tex) return;
	float sc = h / (float)ah;
	float w = (float)aw * sc;
	vita2d_draw_texture_part_scale(s->tex, cx - w * 0.5f, bottom - h,
			(float)ax, (float)ay, (float)aw, (float)ah, sc, sc);
}



/* v88：被巨人砸扁的植物残影。与 draw_plant_at 同源，但纵横向缩放独立
 * （压扁 = 高度 0.22×、宽度 1.35×），并允许整体乘色做「压烂」的暗调。 */
void draw_plant_at_tint_stretch(int ax, int ay, int aw, int ah,
                                float cx, float bottom, float h,
                                float stretch_x, unsigned int tint) {
	Sprite *s = &g_spr[S_PLANTS_ATLAS];
	if (aw <= 0 || ah <= 0) {
		float w = h * 0.75f * stretch_x;
		vita2d_draw_rectangle(cx - w * 0.5f, bottom - h, w, h, tint);
		return;
	}
	if (!s->tex) return;
	float scy = h / (float)ah;
	float scx = scy * stretch_x;
	float w = (float)aw * scx;
	vita2d_draw_texture_tint_part_scale(s->tex, cx - w * 0.5f, bottom - h,
			(float)ax, (float)ay, (float)aw, (float)ah, scx, scy, tint);
}

/* 弹药图集绘制：以 (cx, cy) 为中心 */
void draw_proj_at(int ax, int ay, int aw, int ah, float cx, float cy, float h) {
	Sprite *s = &g_spr[S_PROJ_ATLAS];
	if (!s->tex || aw <= 0 || ah <= 0) return;
	float sc = h / (float)ah;
	float w = (float)aw * sc;
	vita2d_draw_texture_part_scale(s->tex, cx - w * 0.5f, cy - h * 0.5f,
			(float)ax, (float)ay, (float)aw, (float)ah, sc, sc);
}

/* 旋转绘制的支点 = (cx, cy) = 图像中心。
 *
 * vita2d 的 *rotate 系列把 (x, y) 当作**图像中心**（同时也是旋转支点）：
 * 顶点按 ±(w/2, h/2) 建在原点，用 cos/sin 旋转后再整体平移到 (x, y)。
 * 这一点已由 libvita2d.a 反汇编确认（vita2d_draw_texture_part_tint_scale_rotate：
 * 先 vmul 半宽/半高，再 vadd 到入参 x/y）。头文件没有任何说明，容易踩。
 *
 * 早先的写法把「旋转之后的左上角」算出来再传进去，等于把同一个半宽半高偏移
 * 施加了两次：图像中心会被摆到 (cx,cy)+R·(-w/2,-h/2)，然后 vita2d 又绕着
 * 那个点转 —— 结果是整颗弹丸**绕着弹丸坐标画圆弧**，圆弧半径 = 半条对角线。
 * 用户 2026-11-05 报的「西瓜不自转、是绕着某个点甩」就是它（v65 f443d36 引入）。
 * 现在直接传中心，图像原地自转。 */
static void draw_part_rotated(vita2d_texture *tex, float ax, float ay, float aw, float ah,
                              float cx, float cy, float h, float angle) {
    if (!tex || aw <= 0.0f || ah <= 0.0f) return;
    float scale = h / ah;
    vita2d_draw_texture_part_tint_scale_rotate(tex, cx, cy,
        ax, ay, aw, ah, scale, scale, angle, RGBA8(255,255,255,255));
}
void draw_proj_rotated(int ax, int ay, int aw, int ah, float cx, float cy, float h, float angle) {
    draw_part_rotated(g_spr[S_PROJ_ATLAS].tex, ax, ay, aw, ah, cx, cy, h, angle);
}
void draw_sprite_rotated(Sprite *s, float cx, float cy, float h, float angle) {
    if (!s || !s->tex || s->h <= 0) return;
    draw_part_rotated(s->tex, 0, 0, s->w, s->h, cx, cy, h, angle);
}

/* v92：横条精灵按帧号绘制。支点同样是图像中心（见 draw_part_rotated 注释），
 * 所以火豌豆的烘焙必须把「豌豆核心」放在单元格中心（tools/bake_fire_effects.py
 * 用两个 FirePea 场景共同的 offset(-40,-40) 做锚点），旋转才不会甩尾。 */
void draw_sprite_frame_rotated(Sprite *s, int frame, float cx, float cy,
                               float h, float angle) {
    if (!s || !s->tex || s->frames <= 0 || s->h <= 0) return;
    int fw = s->w / s->frames;
    if (fw <= 0) return;
    if (frame < 0) frame = 0;
    frame %= s->frames;
    draw_part_rotated(s->tex, (float)(frame * fw), 0, (float)fw, (float)s->h,
                      cx, cy, h, angle);
}

void draw_sprite_frame(Sprite *s, int frame, float cx, float cy, float h) {
    if (!s || !s->tex || s->frames <= 0 || s->h <= 0) return;
    int fw = s->w / s->frames;
    if (fw <= 0) return;
    if (frame < 0) frame = 0;
    frame %= s->frames;
    float sc = h / (float)s->h;
    float w = (float)fw * sc;
    vita2d_draw_texture_part_scale(s->tex, cx - w * 0.5f, cy - h * 0.5f,
            (float)(frame * fw), 0.0f, (float)fw, (float)s->h, sc, sc);
}

/* ---------------- 文字 ---------------- */

/* y 沿用"文字顶部"的语义，vita2d_font 需要基线，所以下移一个行高 */
void draw_text(float x, float y, float px, unsigned int color, const char *str) {
	if (!str || !*str) return;
	if (g_font) {
		vita2d_font_draw_text(g_font, (int)x, (int)(y + px * 7.0f), color,
				PX2SIZE(px), str);
	} else {
		vita2d_draw_rectangle(x, y, strlen(str) * px * 2.0f, px * 7.0f, color);
	}
}

float text_width(const char *str, float px) {
	if (!str || !*str) return 0.0f;
	if (g_font) return (float)vita2d_font_text_width(g_font, PX2SIZE(px), str);
	return (float)strlen(str) * px * 1.6f;
}

void draw_text_right(float xr, float y, float px, unsigned int color, const char *str) {
	draw_text(xr - text_width(str, px), y, px, color, str);
}

void draw_text_center(float cx, float y, float px, unsigned int color, const char *str) {
	draw_text(cx - text_width(str, px) * 0.5f, y, px, color, str);
}
