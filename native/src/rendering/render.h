/* render.h —— 渲染模块：贴图加载 / 精灵 / 位图文字
 * 只依赖 vita2d，不含任何玩法逻辑（低耦合）。
 */
#ifndef RENDER_H
#define RENDER_H

#include <vita2d.h>
#include <stdio.h>

typedef struct {
	vita2d_texture *tex;
	int w, h;
	int frames;      /* 横向帧数，1 表示单图 */
} Sprite;

/* 阳光精灵条的帧数。贴图由 tools/export_sun_sprite.py 从原作
 * Asset/Anime/Effect/Sun/Sun.res（61 帧 / 60fps 脉动循环）抽帧生成。
 * 每帧 SUN_CELL_PX 见方，横条总宽 = SUN_FRAMES * SUN_CELL_PX。 */
#define SUN_FRAMES   16
#define SUN_CELL_PX  128

enum {
	S_BG = 0, S_ZOMBIE, S_MOWER, S_POOL_CLEANER, S_PEA, S_SNOWPEA, S_SUN,
	S_PLANTS_ATLAS,      /* 115 株植物的图集 1440x1728，每格 144 */
	S_PROJ_ATLAS,        /* 弹药图集 512x448，每格 64；第 6/7 行由 tools/bake_projectile_art.py 烘焙 */
	S_SOD,               /* 裸地前院 1 行草坪（原作 FrontlawnSod1Row） */
	S_SOD3,              /* 裸地前院 3 行草坪（原作 FrontlawnSod3Row） */
	S_SOD5,              /* 裸地前院 5 行草坪（原作从 Frontlawn.jpg 裁 region） */
	S_BG_DAY,            /* 普通前院草地背景（原作 Frontlawn.jpg，自带 5 行草） */
	S_BG_NIGHT,          /* 夜间前院背景（原作 FrontlawnNight.jpg，自带草地） */
	S_BUTTER_SPLAT, S_PROJECTILE_BUTTER, S_PROJECTILE_PUFF, S_PROJECTILE_GLOOMPULT,
	/* v214 骄阳豌豆射手的骄阳子弹（独立 PNG，不占 proj_atlas 的格）。 */
	S_PROJECTILE_SUNFIRE,
	/* v285 骄阳仙人掌的骄阳尖刺（维护者 2026-11-14 提供的 337x176 单帧）。 */
	S_PROJECTILE_SUNCACTUS, S_SPLAT_PEA, S_SPLAT_SNOWPEA, S_SPLAT_STAR, S_SPLAT_SNOWSTAR, S_SPLAT_ZOMBIEPEA, S_IMPACT_MELON, S_IMPACT_WINTER, S_IMPACT_GOLD, S_IMPACT_FIRE,
	/* v92/v159 火豌豆真素材（tools/bake_fire_effects.py 从 pck 烘焙）
	 *   S_FIRE_PEA       25 帧 / 12fps，118x44 一格，中心=豌豆核心
	 *                    FirePea.res 焦黑核 + 黄色火星：普通豌豆经火焰点燃后的火豌豆
	 *   S_FIRE_PEA_QUEEN 25 帧 / 12fps，112x44 一格，中心=豌豆核心
	 *                    FirePeaS.res 橙红圆核：向日葵女王的追踪火球
	 *   S_FIRE_SPLAT     46 帧 / 60fps，39x65 一格（FireSplats 0.5 倍缩放）
	 * v196：两套美术的归属按维护者 2026-11-10 实机核对对调（只换贴图，
	 *       弹种名 / 伤害 / 命中附带效果都没动）。原作注册表里 .res 名字与美术
	 *       是交叉的（女王组件 projectileName="FirePea" 却打橙红核），
	 *       **别按名字改回去**，see tools/bake_fire_effects.py 顶部注释。 */
	S_FIRE_PEA, S_FIRE_SPLAT, S_FIRE_PEA_QUEEN, S_CHERRY_CLOUD, S_CHERRY_POW, S_PEA_BOMB_POW, S_SUN_BOMB_POW, S_IMITATER_CLOUDS, S_IMITATER_PUFFS,
	/* v95 冷冻特效（pck 直接解码，见 battle_ice.h 的考证）
	 *   冰壳   54x30 单帧，被完全冻住时套在腿上的冰柱圈
	 *   小雪点 33x11（3 帧 11x11），冰豌豆命中时溅出的小雪粒 */
	S_ICETRAP, S_SPLAT_SNOWDOT,
	S_SHADOW,            /* 抛射弹的地面影子（96x48 软边椭圆，v30） */
	/* 角色脚底阴影：杂交版 ShadowComponent 的默认贴图，pck
	 * Asset/Texture/Character/Effect/Shadow.png（86x36，中心 alpha 128），
	 * 由 tools/export_char_shadow.py 导出。比 S_SHADOW 更淡更扁，
	 * 专给僵尸/植物「钉在地面」的落点提示用，不要和抛射弹影子混用。 */
	S_CHAR_SHADOW,
	/* v190 亡语坑洞图集（死灵法师 / 骷髅 / 重生法师 / 骷髅小鬼 四种坑洞，
	 * 每种两阶段 x 四地形 = 8 行 x 4 列，96x96 一格）。
	 * 由 tools/export_zombie_crater_art.py 从 pck 的 Crater 角色按图层组
	 * （CraterWhole / CraterHalf）分阶段烘焙；格号见 battle/zombie_crater_art.h。 */
	S_ZOMBIE_CRATER,
	/* —— 各地图主背景（Phase A：背景美术迁移，由 battle_map 模块选用）—— */
	S_BG_BACKYARD,            /* 后院·白天（含水池） */
	S_BG_BACKYARD_NIGHT,      /* 后院·夜间 */
	S_BG_BACKYARD_FULL,       /* 后院·白天满水 */
	S_BG_BACKYARD_NIGHT_FULL, /* 后院·夜间满水 */
	S_BG_ROOF,                /* 屋顶·白天 */
	S_BG_ROOF_NIGHT,          /* 屋顶·夜间 */
	S_BG_TREASURE_FL,         /* 宝藏岛·前院·白天 */
	S_BG_TREASURE_FL_NIGHT,   /* 宝藏岛·前院·夜间 */
	S_BG_TREASURE_BY,         /* 宝藏岛·后院（含水池） */
	S_BG_TREASURE_BY_NIGHT,   /* 宝藏岛·后院·夜间 */
	S_BG_UNDEAD_LAWN,         /* 亡灵村·满草 */
	S_BG_UNDEAD_HALFLAWN,     /* 亡灵村·半草 */
	S_BG_UNDEAD_EMPTY,        /* 亡灵村·裸地 */
	S_BG_UNDEAD_BROKEN,       /* 亡灵村·废墟 */
	S_BG_THREEPART,           /* 前院·三段式（左=瓦屋顶 / 中=水面 / 右=草地） */
	S_BG_THREEPART_NIGHT,     /* 前院·三段式·夜间 */
	S_BG_LAB,                 /* 实验室（现代世界） */
	S_BG_LAB_ALERT,           /* 实验室·警戒 */
	S_BG_LAB_RUINS,           /* 实验室·废墟 */
	S_BG_LAB_ALERT_RUINS,     /* 实验室·警戒废墟 */
	S_BG_MAGIC_GARDEN,        /* 魔法花园·白天 */
	S_BG_MAGIC_GARDEN_NIGHT,  /* 魔法花园·夜间 */
	S_BG_MAGIC_POOL,          /* 魔法池·白天（整片水面） */
	S_BG_MAGIC_POOL_NIGHT,    /* 魔法池·夜间 */
	S_BG_FRONTLAWN_COLD,            /* 前院·冰（pck FrontlawnCold.jpg，v131 逆向） */
	S_BG_FRONTLAWN_COLD_BIG,        /* 前院·冰·大草坪（FrontlawnColdBig.jpg） */
	S_BG_FRONTLAWN_NIGHT_COLD,      /* 前院·霜夜（FrontlawnNightCold.jpg） */
	S_BG_FRONTLAWN_NIGHT_COLD_BIG,  /* 前院·霜夜·大草坪（FrontlawnNightColdBig.jpg） */
	S_BG_CHESS,  /* Chess.jpg（v132 pck 逆向） */
	S_BG_VAMPIRE,  /* Vampire.jpg（v132 pck 逆向） */
	S_BG_HEAVEN,  /* Heaven.jpg（v132 pck 逆向） */
	S_BG_FRONTLAWN_BIG,  /* FrontlawnBig.jpg（v132 pck 逆向） */
	S_BG_FRONTLAWN_NIGHT_BIG,  /* FrontlawnNightBig.jpg（v132 pck 逆向） */
	S_BG_FRONTLAWN_NIGHT_EMPTY,  /* FrontlawnNightEmpty.jpg（v132 pck 逆向） */
	S_BG_OUTSIDE_FRONTLAWN,  /* OutsideFrontlawn.jpg（v132 pck 逆向） */
	S_BG_OUTSIDE_FRONTLAWN_NIGHT,  /* OutsideFrontlawnNight.jpg（v132 pck 逆向） */

	/* v82 大蒜演出：原作 grossoutTexture 换掉 Zombie_head.png 的绿脸吐舌贴图
	 * （pck: res://Asset/Texture/Character/Effect/Zombie/ZombieHeadGrossout.png,
	 *  uid://bbidqxovk4j7y）。C 侧僵尸是烘焙好的整条精灵，没法只换一个图层，
	 * 所以由渲染层在演出第二段把它叠画在头部位置。 */
	S_ZOMBIE_HEAD_GROSSOUT,

	/* v79 失败演出：原版 REANIM_ZOMBIES_WON 的「僵尸吃掉了你的脑子！」
	 * 564x468 滴血白字（res://.../reanim/ZombiesWon_.png），已把黑底转 alpha。 */
	S_ZOMBIES_WON,

	/* v159 宝石迷阵：tools/export_bgh_assets.py 从 pck 里抽出的原作素材。
	 * 前 9 张是 ctex 静态贴图，flash 是已有渲染管线从 Effect/MagicFlash.res
	 * 烘出的 13 帧横条。路径统一在 assets/game/bgh/，CMake 用 glob 注入 vpk。 */
	S_BGH_BG_WOOD,
	S_BGH_BTN_BROWN,
	S_BGH_BTN_BROWN_DOWN,
	S_BGH_BTN_PURPLE,
	S_BGH_BTN_PURPLE_SMALL,
	S_BGH_PRICE_TAG,
	S_BGH_PANEL_PAPER,
	S_BGH_THUMB_SWAP,
	S_BGH_THUMB_TWIST,
	S_BGH_FLASH,          /* 13 帧 / 12fps */

	/* v160：原版 PVZ 商店卡面与 Beghouled 专用图。
	 * 主源 pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/Resources/images
	 * （原版逆向仓库自带的原作图集），另一份
	 * pvz原版、杂交版github代码参考/另一个版本的杂交版exe/main.pak
	 * （SexyApp PAK / XOR 0xF7）交叉校验，4/6 字节完全一致。
	 * 依据 Resources/properties/resources.xml 的 cols 与
	 * SeedPacket.cpp / Challenge.cpp 的 cel 索引，见 export_bgh_assets.py。 */
	S_BGH_SHOP_UPGRADE,   /* seeds.png cel1 紫色升级卡底 */
	S_BGH_SHOP_CRATER,    /* seeds.png cel3 土坑（清坑） */
	S_BGH_SHOP_SHUFFLE,   /* seeds.png cel4 循环箭头（洗牌） */
	S_BGH_SHOP_TALLNUT,   /* packet_plants.png cel3 高坚果 */
	S_BGH_CRATER,         /* crater.png cel1 弹坑本体 */
	S_BGH_TWIST_OVERLAY,  /* Beghouled_Twist_overlay.png 旋转指示 */

	/* v201 掉落物图标：巧克力（禅境花园加速道具）。
	 * 图直接复用禅境花园的图标 assets/game/zen/icons/chocolate.png（57x66），
	 * 不再另画一套 —— 同一个道具在战场和花园里应该是同一张脸。 */
	S_CHOCOLATE,
	/* v202 禅境盆栽掉落 = 原版礼盒（原作 Coin::COIN_PRESENT_PLANT）。
	 * 两张都是 PVZ-XPLAT 逆向素材，没有手绘：
	 *   present.png      IMAGE_PRESENT      80x80   躺在地上
	 *   present_open.png IMAGE_PRESENTOPEN 100x100  点开的一瞬（随后淡出）
	 * 盆栽品种不再画成卡面 —— 卡面会剧透里面是什么，原版也是礼盒。 */
	S_PRESENT,
	S_PRESENT_OPEN,
	/* v313：黄金碎片掉落物的精灵编号已随之删除，编号不复用。 */

	/* v277 屋顶清洁车（商店 RoofCleaner 买断后屋顶关才出现）。
	 * v278：原作在 pck 里确实没有整张成图（只有 RoofCleaner.reanim 的零件），
	 * 现改用用户提供的高清立绘 assets/game/roof_cleaner.png（320x240 银色刷盘，
	 * 白底已抠成 alpha；商店图标 icon_roofcleaner.png 就是它）。 */
	S_ROOF_CLEANER,

	/* v303 全息向日葵的「科技阳光」（维护者 2026-11-15 提供的 2048x128 横条，
	 * 16 帧 / 128px 一格，与 sun.png 同规格）。收集后飞进卡槽做 -25 降价。 */
	S_TECHSUN,

	S_COUNT
};

void render_init(void);
void render_init_with_progress(void (*progress)(int done, int total));
/* v362 启动分片加载：render_init_begin() 只做字体与表初始化，
 * render_init_step() 每次装 max_items 个（至少 1 个），返回 1 表示全部完成。
 * 两者都必须在 vita2d_start_drawing() 之外调用 —— 纹理创建不能与绘制帧
 * 交错提交。begin 幂等，step 从游标续跑，重复调用不会二次 acquire。
 *
 * v363：解码最贵的那几张（植物图集）只在「画面静止窗口」装，见
 * scene_boot.c 的 boot_static_window()。render_init_step_ex() 的 allow_heavy
 * 为 0 时会给它们让路，返回 RENDER_INIT_BLOCKED 表示「只剩它们在等」。 */
enum { RENDER_INIT_MORE = 0, RENDER_INIT_DONE = 1, RENDER_INIT_BLOCKED = 2 };
void render_init_begin(void);
int  render_init_step(int max_items, void (*progress)(int done, int total));
int  render_init_step_ex(int max_items, void (*progress)(int done, int total), int allow_heavy);
int  render_init_total(void);
int  render_init_done_count(void);
int  render_init_finished(void);
/* v365：重图集通道是否还有未装项。启动预加载据它决定全亮段末尾留多少余量
 * （重图集单张就上百毫秒，必须留够，否则会拖进淡出段）。 */
int  render_init_heavy_pending(void);
/* Original packet artwork shared by the picker and battle HUD. */
int draw_original_plant_card(const char *name,float x,float y,float size);
int draw_original_plant_card_rect(const char *name,float x,float y,float width,float height);
/* v135 去饱和（S=0，L / H / A 不变）版卡面：模仿者灰色选择层专用，
 * 坐标与原版一致；灰图由运行时滤镜生成，不再依赖预烘焙图集。 */
int draw_original_plant_card_gray(const char *name,float x,float y,float size);
int draw_original_plant_card_rect_gray(const char *name,float x,float y,float width,float height);
/* v99 飞卡动画：带 color 的卡面（只改 alpha 即纯淡出）。
 * gray != 0 用运行时降饱和生成的灰图集（v135 起不再依赖 pick_gray/）。 */
int draw_original_plant_card_rect_ex(const char *name,float x,float y,float width,float height,
                                     int gray,unsigned int color);
vita2d_texture *original_seed_bank_texture(void);
/* v272：把卡面图集（以及两个特例卡：小喷菇丛 / 盛水陶盆）提前解出来。
 * 都是为了「进入图鉴时一次性付清，别在点进植物列表那一刻才解码 6MB 纹理」。
 * 已经解过就是空操作，重复调用安全。灰版（模仿者）不预热 —— 图鉴不用。 */
void render_plant_card_prewarm(void);
/* Prewarm ONE card-art asset per update during the 4.5s adventure transition.
 * Keep the existing all-at-once API for other callers. No work in draw. */
void render_plant_card_prewarm_one(unsigned step);
void render_prepare_deferred(void);
void render_clear_deferred(void);
/* v272：pvz_fzjz.ttf 的全局单例。导航按钮 / 成就 / 禅境花园原本每个 TU
 * 各自 vita2d_load_font_file 一次（1.5MB TTF 解析 + 一份独立的字形表），
 * 这里统一成一份；首次调用才加载，之后直接复用。 */
vita2d_font *pvz_font_fzjz(void);
/* Impact digits: height is the requested approximate visible glyph height. */
void draw_impact_number(float x,float y,int height,unsigned int color,const char *str,int centered);
Sprite *spr(int id);
int render_sprite_is_background(int id);
/* Startup audit must not treat intentionally deferred images as missing. */
int render_sprite_is_deferred(int id);
void render_prewarm_background(int id);
void render_release_background_cache(void);
/* Scene-owned Beghouled art: avoid loading it on the title screen. */
void render_beghouled_enter(void);
void render_beghouled_leave(void);
typedef struct {
 unsigned long long cdram_bytes,other_gpu_bytes,total_bytes;
 unsigned textures,estimated;
} RenderTextureStats;
void render_texture_stats(RenderTextureStats *out);
void render_texture_report(FILE *out,unsigned top);

void draw_sprite(Sprite *s, float x, float y, float h, int frame);
void draw_sprite_center(Sprite *s, float cx, float y, float h, int frame);
void draw_sprite_tint(Sprite *s, float x, float y, float h, int frame,
		unsigned int tint);

/* 从植物图集里取一块画到草坪上（脚底对齐 bottom，按 h 缩放） */
void draw_plant_at(int ax, int ay, int aw, int ah,
		float cx, float bottom, float h);
/* v88 砸扁残影：独立横纵缩放 + 乘色。 */
void draw_plant_at_tint_stretch(int ax, int ay, int aw, int ah,
		float cx, float bottom, float h, float stretch_x, unsigned int tint);

/* 从弹药图集取一块画到 (cx, cy) 中心 */
void draw_proj_at(int ax, int ay, int aw, int ah, float cx, float cy, float h);
void draw_proj_rotated(int ax, int ay, int aw, int ah, float cx, float cy, float h, float angle);
void draw_sprite_rotated(Sprite *s, float cx, float cy, float h, float angle);
/* v92：横条精灵按帧号绘制（帧宽 = w / frames）。
 *   frame_rotated 绕 (cx,cy) 旋转，用于火豌豆这种「核心居中、焰尾拖后」的弹丸；
 *   frame_plain   不旋转，用于命中火焰这种固定朝上的特效。 */
void draw_sprite_frame_rotated(Sprite *s, int frame, float cx, float cy,
		float h, float angle);
void draw_sprite_frame(Sprite *s, int frame, float cx, float cy, float h);

void draw_text(float x, float y, float px, unsigned int color, const char *str);
void draw_text_right(float xr, float y, float px, unsigned int color, const char *str);
void draw_text_center(float cx, float y, float px, unsigned int color, const char *str);
float text_width(const char *str, float px);

#endif
