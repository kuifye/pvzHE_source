/* zombie_sprite.h —— 僵尸独立外观
 *
 * v46 起，每种僵尸用自己的 Adobe Animate 精灵条（由 tools/extract_all_zombies.py
 * 从 pck 抽取、bake_zombie_sprites.py 降采样烘焙成 PNG 条 + 索引）绘制，
 * 不再共用一张 zombie_walk.png。
 *
 * 设计要点（对应 Vita 内存约束）：
 *   - 一条 clip = 一条 PNG 横向精灵条（cell 宽 = 整图宽 / frames，cell 高 = 原画布高）。
 *   - 全部僵尸的条不可能同时驻留 RAM（198 种 × 多 clip 轻易上 GB），
 *     所以运行时**懒加载 + LRU 淘汰**：只把当前在场僵尸用到的条缓存起来。
 *   - 状态分 WALK / EAT / ATTACK / DEATH 四态（v46 先做前两态，v49 补 DEATH
 *     死亡动画，v57 补 ATTACK —— 巨人砸击的 Smash clip 不是 Eat）；
 *     每态可有多个变体（如 Walk1/Walk2），出生时刻随机选一个。
 *   - 索引数据由 bake 脚本生成到 zombie_sprites_data.h（ZSCLIP / ZSPR），
 *     本文件只放结构体与运行时接口。
 */

#ifndef ZOMBIE_SPRITE_H
#define ZOMBIE_SPRITE_H
/* Clear both pose caches before reusing generation numbers in a new world. */
void zombie_sprite_reset_history(void);
void zombie_sprite_prune_level_pages(const int *types, int count);
#include <stdint.h>
#include "animation_clip.h"

/* v156：完整视觉状态表按僵尸池槽位一一对应，容量必须 >= ZOMBIE_COUNT。
 * battle_render.c 里有编译期 _Static_assert 保证两者同步。 */
#define ZOMBIE_SPRITE_STATE_SLOTS 320

/* v161：非战斗绘制（图鉴 / 待机 / 选卡 / 种子卡 / 草坪预览）同样必须保证
 * 「缺页时停在上一个完整画面」。它们不能占用战斗池的 0..319 槽 —— 种子卡
 * 与草坪预览和战斗僵尸同帧绘制，共用槽会互相清掉对方的完整状态。
 * 因此另开一段等量预览槽 320..639，两套身份互不干扰（约 40KB BSS）。 */
#define ZOMBIE_SPRITE_PREVIEW_SLOTS 320

/* 状态枚举
 *   v57 补 ATTACK：巨人系列的砸击（Smash）是独立 clip，不是 Eat。
 *   原作 TowerDefenseZombieGargantuarBase.AttackEntered 直接
 *   SetAnimation(attackAnimeClip, loop=true)，而 attackAnimeClip = "Smash"；
 *   伤害由该 clip 第 21 帧的动画事件 "smash" 触发（GargantuarSmashComponent
 *   .SmashAttack）。早期版本没有这一态，巨人砸植物时只能退回去播走路。
 *   v60 补 RUN / JUMP：撑杆跳僵尸是 Walk -> Run（助跑）-> Jump（撑杆跳）
 *   三段状态机，Run 和 Jump 各有独立 clip。之前它们被并进 WALK 槽，
 *   于是整只僵尸从出场到跳完只播走路动画。
 *   v61 补 GASP / ANGER / ANGEREAT：读报僵尸报纸（Paper 护甲）被打掉后
 *   原作会走 `ToGasp` -> Gasp（单次）-> angry=true -> AngryWalk/AngryEat，
 *   同时 timeScaleInit = 3。之前 AngryWalk/AngryEat 被当成 WALK/EAT 的
 *   「随机变体」收进槽里，zvar（出生随机 0/1）有一半概率直接播暴走动作，
 *   而报纸还拿在手上 —— 场上表现就是「走路动画不对」。
 * 顺序必须与 tools/bake_zombie_sprites.py 的 ZS_* 常量一致。 */
#define ZS_WALK   0
#define ZS_EAT    1
#define ZS_ATTACK 2
#define ZS_DEATH  3
#define ZS_RUN    4
#define ZS_JUMP   5
#define ZS_GASP   6
#define ZS_ANGER  7      /* 暴走走路（AngryWalk） */
#define ZS_ANGEREAT 8    /* 暴走啃食（AngryEat） */
/* v62：断肢（掉胳膊）之后的替换动作。
 * 原作 TowerDefenseZombie 的伤害点（DamagePoint）配置：
 *   ZombieNormalDamagePointArm.res
 *     animeFliterClose = Zombie_outerarm_hand & Zombie_outerarm_lower &
 *                        Zombie_outerarm_screendoor
 *     replaceMediaName = Zombie_outerarm_upper.png
 *     replaceMediaTexturePath = .../Zombie_outerarm_upper2.png（袖子 + 白骨截面）
 * 即「关小臂/手 + 上臂换断口贴图」，所以掉臂后的身体是重新合成的整条动画，
 * 不是把手臂图层一关了事（那样肩膀会留个洞）。
 * DEATH_NOARM 是"掉了胳膊之后才死"用的尸体条。 */
#define ZS_WALK_NOARM  9
#define ZS_EAT_NOARM   10
#define ZS_DEATH_NOARM 11
#define ZS_NSTATES 12
/* Display-only Disco states; these do not index ZSpr.clip_start. */
#define ZS_DISCO_MOONWALK 12
#define ZS_DISCO_POINT_UP 13
#define ZS_DISCO_POINT_DOWN 14
#define ZS_DISCO_DANCE 15
#define ZS_BACKUP_DANCE 16
#define ZS_DIGGER_DIG 17
#define ZS_DIGGER_DRILL 18
#define ZS_DIGGER_LAND 19
#define ZS_DIGGER_DIZZY 20
/* v150：气球僵尸的飞行 / 破裂姿态（同样是「显示专用」，不进 clip_start[]）。
 *
 * 气球角色有两套完整合成条：带气球的飞行条（Idle / Swing / FlyEat / Pop）
 * 和不带气球的地面条（Walk / Eat / Death，在 ZSPR 里）。飞行时必须整条替换，
 * 不能拿气球层去叠地面 body —— 悬挂姿势、脚的位置都对不上。
 * 素材表见 zombie_balloon_clips.h（tools/bake_balloon_clips.py 生成）。 */
#define ZS_BALLOON_FLY     21   /* 悬停/飞行循环 */
#define ZS_BALLOON_SWING   22   /* 气球漂移 + 身体甩动（一次性，带位移） */
#define ZS_BALLOON_FLY_EAT 23   /* 飞行中啃食 */
#define ZS_BALLOON_POP     24   /* 气球破裂 -> 落地，一次性 */
/* v152：蹦极系的四段动作（同样是「显示专用」，不进 clip_start[]）。
 *
 * 这四只（Bungi / BungiBin / BungiSP / Hypnotist）在 .res 里是同一套骨架：
 *   Idle 挂在绳上晃 / Drop 往下探 / Grab 俯身抱 / Hold 蹲住 / Raise 抱着升
 * ZSPR 里只有一个槽（Idle），旧实现全靠 bungi_t/bungi_z 插高度、姿势不动。
 * 素材表见 zombie_bungi_clips.h（tools/bake_bungi_clips.py 烘）。 */
#define ZS_BUNGI_DROP      25   /* 下降 */
#define ZS_BUNGI_GRAB      26   /* 俯身抓取 */
#define ZS_BUNGI_HOLD      27   /* 抱稳（催眠师这里是停 10 秒） */
#define ZS_BUNGI_RAISE     28   /* 抱着植物升回 */
/* v193h：海豚系的四段（显示专用，不进 clip_start[]）。
 *   JumpInWater 跳进泳池那一下（45 帧 / DolphiSN 27 帧）
 *   DolphinRun  贴水面滑行（5 帧循环）
 *   DolphinJump 跃过植物（23 帧，末帧 drop 海豚）
 *   UpToEat     潜水海豚上浮啃咬（只有 DolphiSN 有，12 帧）
 * 素材表见 zombie_dolphin_clips.h（tools/bake_dolphin_clips.py 生成）。 */
#define ZS_DOLPHIN_JUMP_IN 29
#define ZS_DOLPHIN_RUN     30
#define ZS_DOLPHIN_JUMP    31
#define ZS_DOLPHIN_UP_EAT  32
/* v190：死灵法师施法（显示专用状态，同样不进 clip_start[]）。
 *
 * 三只法师共用这套框架，只有「进施法状态时做什么」与剪辑名不同
 * （TowerDefenseZombieNecromancer / ~B / ~G.cs）：
 *   BatchUpdate -> spawnTimer 累加到 spawnTime(10s) -> SendStateEvent
 *                  （N 是 "ToSpawn"，B/G 是 "ToShooting"）
 *   Entered -> AudioPlay("Skeleton") + SetAnimation(剪辑, loop:true, 0.2)
 *              N  剪辑 "Spawn"   ：召两只 ZombieSkeleton（Rise 2.5）
 *              B  剪辑 "Shooting"：给身后一只友军 x1.5 血 / x1.2 体型
 *              G  剪辑 "Shooting"：给 3x3 内友军回 20% 上限血
 *   Processing -> sprite.timeScale = timeScale * 1.5（动画加速 1.5 倍）
 *
 * 两个剪辑都是 25 帧 @12fps = 2.0833s，乘 1.5 倍速 -> 1.3889s。
 * 素材来自 pck 同名文件夹的第 144..168 帧，由 tools/export_zombie_crater_art.py
 * 单独烘成三条与各自 Walk 同尺寸的条带（不动 ZSPR/ZSCLIP 索引，
 * 见 handle_bake/README.md 的冻结约定），表在 zombie_necro_clips.h。 */
#define ZS_NECRO_SPAWN     39   /* 独立编号：29 属于 ZS_DOLPHIN_JUMP_IN，避免施法误入海豚时间轴 */
/* v225：巨人投掷（Fire = 原版 anim_throw）显示专用状态。
 * 素材表见 zombie_garg_throw_clips.h（只有 4 个变体登记，其余变体的
 * Fire 条与身体 cell 不一致，暂不播动作、只抛小鬼）。 */
#define ZS_GARG_THROW      33
#define ZS_POGO            34
#define ZS_VEHICLE_THROW   35
#define ZS_VEHICLE_IDLE    36
#define ZS_SNORKEL_RISE    37
#define ZS_SNORKEL_DIVE    38
#define ZS_SNORKEL_SWIM    40
/* v323：白天鹅（ZombieSwanRider）升空。显示专用状态，不进 clip_start[]。
 *
 * 图鉴「白天鹅僵尸」：「承载僵尸后 / 天鹅血量低于 1000 时，会升到空中，
 * 作为空中单位继续前行」。Fly 是整套替换条（人前倾、天鹅展翅、双脚悬空），
 * 而且**条本身自带离地高度** —— assets cell 340 高里，Walk 脚底 y=273、
 * Fly 脚底 y=203，差 70px。所以渲染层不能再叠 z->air 的通用 54px 抬升
 * （battle_render.c 的 zombie_render_foot），否则会抬两次。
 * 素材表见 zombie_swan_clips.h。 */
#define ZS_SWAN_FLY        41
/* v324c：植物头僵尸（僵尸三线豌豆射手）的待机 / 开火。整帧条，不拆层，
 * 素材见 zombie_pea_clips.h。
 *   ZS_PEA_IDLE   —— 站着不动（大蒜熏停 / 召唤出土）时的呼吸循环；
 *   ZS_PEA_ATTACK —— 射击那一拍，三个豌豆头同时张嘴（13 帧一次性）。 */
#define ZS_PEA_IDLE        42
#define ZS_PEA_ATTACK      43
float zombie_sprite_snorkel_rise_sec(int type);
float zombie_sprite_snorkel_water_offset(int type, float height);
int zombie_sprite_vehicle_fire_info(int type,int *frames,float *fps,int *event_frame);
#define NECRO_SPAWN_SEC    10.0f  /* spawnTime / shootingTime 导出默认值 */
#define NECRO_SPAWN_FRAMES 25
#define NECRO_SPAWN_FPS    12.0f
#define NECRO_SPAWN_SPEED  1.5f   /* *Processing 的 timeScale 倍率 */
#define NECRO_CAST_SEC     ((float)NECRO_SPAWN_FRAMES / NECRO_SPAWN_FPS / NECRO_SPAWN_SPEED)
#define NECRO_RISE_SEC     2.5f   /* 被召唤骷髅的 Rise(2.5) */
#define NECRO_SKELETON     "ZombieSkeleton"
/* Pop 条的**默认**播放时长（秒）：28 帧 @24fps。实际时长按类型查表
 * （zombie_sprite_balloon_pop_sec）—— ZBALLOON 表里 pop_frames 不为 0 的
 * 角色（杰克逊：Pop 第 3 帧起就没有杰克逊本人了）只播前几帧。 */
#define ZOMBIE_BALLOON_POP_SEC (28.0f / 24.0f)

/* 肢体碎片编号（ZSpr.part 的下标块） */
#define ZS_PART_HEAD 0
#define ZS_PART_ARM  1

/* 缓存容量：同时驻留的精灵条上限。
 * TARGET=96px 下单条约 1~1.6MB（RGBA8），64 条 ≈ 64~100MB，
 * 与旧 64px×96条 的 RAM 峰值相当，避免 Vita 内存吃紧。 */
#define ZS_CACHE 64

/* 单条精灵条（烘焙生成） */
struct ZSClip {
	const char *file;   /* app0:assets/game/ 下相对路径（不含前缀） */
	int frames;
	int loop;          /* 1 = 循环 */
	float fps;         /* 该 clip 帧率（原作 manifest 每 clip 自带，一般 12.0） */
	/* 动画事件帧（0 基，-1 = 无）。
	 * 原作 AdobeAnimateUI.AnimeEvent 在指定帧回调角色脚本；巨人的
	 * "smash" 事件就在 Smash clip 的第 21 帧 —— 伤害是这一帧打出去的，
	 * 不是按固定秒数轮询。运行时见 battle.c 的僵尸攻击段。 */
	int event_frame;
};

/* 单僵尸：folder == NULL 表示无独立贴图，调用方应回退到共享 zombie_walk.png */
struct ZSpr {
	const char *folder;
	float cell_w, cell_h;            /* 烘焙后的 cell 像素尺寸（含死亡/游泳的余量） */
	/* 站立姿态度量（walk/idle 并集，烘焙时按 TARGET 缩放后的像素值）。
	 * cell 的底边经常被死亡/游泳动画撑出去，不能当地面；cell 高也不是角色高。
	 * 所以缩放的基准是 ref_h、落地基准是 foot_y、水平基准是 ref_cx ——
	 * 这样 198 种僵尸在同一个 world 高度下看起来一样大、脚都踩在同一条线上。 */
	float world_h;                   /* 站立姿态对应的世界单位高度（art px × 0.8） */
	float ref_h, foot_y, ref_cx;     /* 烘焙像素下：站立高 / 脚底线 / 水平中心 */
	int clip_start[ZS_NSTATES];      /* 在 ZSCLIP 中的起始下标 */
	int clip_count[ZS_NSTATES];      /* 该态变体数（0 = 无，调用方回退到 WALK） */
	/* 护甲装饰层后缀（"cone"/"bucket"/"screendoor"/"axe"），空串 = 没有护甲层。
	 * 有值时 draw_zombie_sprite 会在 body 之上按同帧号再画一条
	 * <Folder>/<Folder>_<Clip>__armor_<后缀>.png —— 这就是杂交版的
	 * 「基础僵尸 body + Packet 装饰层」机制。 */
	const char *armor;
	/* v62：肢体碎片盒，烘焙像素（cell 局部）。
	 *   [0..3] = 头 box（x, y, w, h）
	 *   [4..7] = 胳膊 box
	 * 由 extract 阶段「完整帧 - 缺部件帧」差分得到，形状就是原素材里被摘掉的
	 * 那块像素（不带身体背景）。-1 表示该僵尸没有可拆的部件。 */
	float part[8];
};

/* ZSCLIP / ZSPR / ZS_COUNT 由 bake 脚本生成到 zombie_sprites_data.h，
 * 该头文件只被 zombie_sprite.c 包含（内部 static，仅供本编译单元使用）。 */

/* Full metadata for the clip selected by the legacy state adapter.
 * Named lookup addresses currently baked clips only, including __noarm suffix.
 * Pointers remain valid for the lifetime of the program. */
const AnimClip *zombie_sprite_clip(int type, int st, int var);
const AnimClip *zombie_sprite_clip_named(int type, const char *name);
/* Count a command from the native timeline without retaining cache pointers.
 * Returns 0 when this adapter cannot resolve the requested native clip. */
int zombie_sprite_native_events(int type, int st, int var, double from, double to,
                                int include_start, const char *command,
                                uint64_t *count, double *duration);
/* Resolve the first source event time and clip duration in animation seconds. */
int zombie_sprite_native_event_time(int type, int st, int var, const char *command,
                                    double *event_time, double *duration);

/* Native Animate backend selection. AUTO preserves legacy PNG fallback. */
typedef enum {
    ZSPRITE_BACKEND_AUTO = 0,
    ZSPRITE_BACKEND_LEGACY = 1,
    ZSPRITE_BACKEND_NATIVE = 2
} ZSpriteBackend;
void zsprite_backend_stats(unsigned *native_ok, unsigned *native_fail);
void zsprite_png_cache_stats(unsigned *loads, unsigned *failures);

/* 初始化缓存（render_init 之后调用一次） */
void zsprite_init(void);
void zsprite_shutdown(void);

/* v154：完整视觉状态的实体上下文。
 * 战斗层在绘制每只僵尸前用 Zombie* 设置，画完置 NULL（与 set_tint /
 * set_squash / set_visual 同一套 set -> draw -> reset 纪律）。
 * 非 NULL 时该实体启用「上一次完整视觉状态」回放：任一图层页未就绪就
 * 整只复用上一次组装成功的帧，绝不逐层借帧、绝不回完好护甲、绝不回退
 * 到共享 zombie_walk.png。未设置的调用点（图鉴 / 选卡 / 预览）行为与
 * v153 完全一致。
 *
 * v156：额外传入 slot（僵尸池下标）与 identity（槽位代际 generation）。
 * 池是固定槽位、死亡后原地复用的，只按 Zombie* 指针做键会让「同类型、
 * 血量不高于旧值」的新僵尸合法继承上一只的动画帧 —— 这正是「悄悄返回
 * 另一只僵尸动画」的漏洞。改用 (slot, generation) 后：
 *   - 状态表按槽位直接索引，无散列冲突、无静默覆盖他人槽；
 *   - generation 变化即判定为新实体，旧快照整体作废，绝不继承。
 *
 * T37: a complete pose also contains facing_right (both regular atomically
 * assembled snapshots and last submitted special strips). A missing new
 * clip page must not replay yesterday's frame with today's opposite facing.
 * set_entity(NULL) resets the sprite's pool/dolphin clip flags as well, so
 * MULTI-PASS callers must rebind those flags before every body draw, not
 * only once at the start of draw_one_zombie(). */
void zombie_sprite_set_entity(const void *entity, int slot, uint64_t identity);

/* v161：给非战斗的一次绘制绑定稳定身份。index 是本帧内的绘制位序号
 * （渲染压测最多 300，落在预览段内），tag 区分场景。identity 自动混入
 * 僵尸 type：切换条目时旧快照作废、重新冷启动，绝不继承别只僵尸的画面。
 * 绘制完用 zombie_sprite_set_entity(NULL, -1, 0) 复位。 */
void zombie_sprite_set_preview(int index, uint64_t tag);

#define ZVS_TAG_GALLERY_BENCH   0xA1610001ULL
#define ZVS_TAG_GALLERY_DETAIL  0xA1610002ULL
#define ZVS_TAG_ALMANAC_COVER   0xA1610003ULL
#define ZVS_TAG_ALMANAC_LIST    0xA1610004ULL
#define ZVS_TAG_ALMANAC_DETAIL  0xA1610005ULL
#define ZVS_TAG_PICK_CARD       0xA1610006ULL
#define ZVS_TAG_BATTLE_SEED     0xA1610007ULL
#define ZVS_TAG_BATTLE_PREVIEW  0xA1610008ULL
/* v156/v161：正确性失败计数 —— 拿不到状态槽 + 回放上一完整状态仍失败，
 * 两者都计入。日志里的 zvs_failures 必须恒为 0。 */
/* v156：显式失败计数（拿不到状态槽的帧数），供 100/200/300 档实测观测。 */
unsigned zombie_sprite_state_failures(void);

/* 绘制一只僵尸。
 *   cx / top : 屏幕坐标——cx = 站立姿态的水平中心，foot 落在 top + h 处
 *              （绘制时按 ZSpr.ref_h / foot_y / ref_cx 反推 cell 左上角）。
 *   h        : 期望绘制高度（世界单位，按 physique 分档缩放）。
 *   st       : ZS_WALK / ZS_EAT / ZS_DEATH。
 *   var      : 变体序号（0..n-1，超出会取模）。
 *   anim_t   : 动画累计时间（秒），用于推进帧（按该 clip 自带 fps）。
 *   armor_alive : 1 = 护甲还在（叠加护甲装饰层），0 = 护甲已被打掉/吸走（不画）。
 *   arm_off : 伤害点已触发，独立于走路、攻击和死亡动画状态。
 *   imp_thrown : 巨人已投出背上的小鬼，用于选择对应的外观。
 * 返回 1 = 已绘制；0 = 无独立贴图，调用方应回退到共享图。
 * 注：ZS_DEATH 态**不会**回退到 WALK —— 没有死亡动画的僵尸应直接消失，
 *     而不是继续播走路动画。 */
int draw_zombie_sprite(int type, float cx, float top, float h,
                       int st, int var, float anim_t, int armor_alive,
                       float armor_ratio, int arm_off, int facing_right, int imp_thrown);

/* v146：植物头独立部件绘制。
 * 植物头僵尸（ZombieNormalPeaShooter / ZombieImpPuffShroom …）的头不再是
 * 烘死在身体条里的一块像素，而是一层与 body 同 cell、同帧序的
 * <Variant>_<Clip>__planthead.png。正常行走时 dx=dy=0、scale=1、rad=0、
 * alpha=255，效果与旧的整帧合成完全一致；需要独立演出（辣椒爆炸、倭瓜头
 * 飞出、头被啃掉一半）时用它单独画头。
 * 返回 1 = 画了；0 = 这不是植物头变体 / 层还没烘 / 页没到位。 */
int draw_zombie_plant_head(int type, float cx, float top, float h,
                           int st, int var, float anim_t,
                           float dx, float dy, float scale_m,
                           float rad, int alpha, int facing_right);

/* v88：绘制期整帧乘色 / 压扁拉伸（作用于本体 + 护甲 + 前景层）。
 * tint 用 RGBA8(...) 乘法口径，0xFFFFFFFF = 不染色。
 * 调用方必须成对使用：set -> draw -> reset，避免污染下一只僵尸。 */
void zombie_sprite_set_tint(unsigned int tint);
void zombie_sprite_set_squash(float sx, float sy);

/* v171/T37：只读投影遍（阴影剪影、减速冷光、受击/产阳光高光）专用。
 * 置 1 后 draw_zombie_sprite() 只按当前 tint/squash 画，
 * **不提交**这一帧的视觉状态（sn->valid / frame / stamp 保持不动）。
 *
 * 地面阴影层要在本体之前、用同一帧同一 pose 再画一遍；如果那一遍也去提交
 * 状态，就会和本体那一遍互相覆盖视觉状态表（缺页回放 / 降级判定的依据）。
 * 这些辅助遍只是「复读」，不是新状态，所以必须走 no-commit。
 * 完整身体的普通绘制遍才拥有推进历史姿态的写入权。
 * 调用方必须严格配对 set_no_commit(1) -> draw -> set_no_commit(0)。 */
void zombie_sprite_set_no_commit(int on);

/* ---- v137：分层外观（底图 + 同帧序层条带）------------------------------
 * 之前每换一种头部/护具/入水表现，都要给整条动画重烘一份完整 PNG；
 * 现在按「一条 __nohead 底图 + 若干条同 cell 同帧序的层」组合。
 * 层条带由 tools/bake_zombie_layers.py 用 raster_frame(only_layers=...)
 * 生成，图层自带逐帧仿射已在烘焙期烘进像素，运行时只按同一帧号叠加，
 * 不需要猜挂点、不会逐帧飘（现有 __armor_cone / __shield_front 同链路）。
 *
 * 默认 flags=0：完全走原来的整帧条带路径，一像素都不变。
 * 只有显式置位、且该 folder 确实烘了分层素材时才走层绘制；层页没解码
 * 到位时自动退回整帧路径（v100 教训：绝不让僵尸凭空消失）。 */
#define ZVIS_GROSSOUT  0x0001u   /* 大蒜/洋葱：厌恶脸头层 + 对应掉头碎片 */
#define ZVIS_MUSTACHE  0x0002u   /* 胡子彩蛋：独立胡子层 + 带胡子碎片 */
#define ZVIS_WATER     0x0004u   /* 水面行：泳圈 + 水花层 */
#define ZVIS_LAYER_MASK 0x0007u
void zombie_sprite_set_visual(unsigned int flags);
unsigned int zombie_sprite_visual(void);
/* 全局外观开关（胡子彩蛋 / 水面行等跨帧持续的外观状态），ZVIS_* 同口径。
 * 战斗层每只僵尸绘制时把它和瞬时状态（如大蒜 GROSSOUT）合并后 set_visual。 */
void zombie_sprite_set_global_visual(unsigned int flags);
unsigned int zombie_sprite_global_visual(void);
/* 该类型是否具备分层素材（按 folder 查表，推广时只需扩表）。 */
int zombie_sprite_has_layers(int type);
/* 碎片显式指定头版本：掉头是抛出瞬间决定的，不能读「当前」僵尸状态。 */
int draw_zombie_part_ex(int type, int which, float x, float y, float scale,
                        float rad, int alpha, unsigned int visual);

/* 该类型是否有可叠加的护甲装饰层（路障/铁桶/铁门/斧头）。 */
int zombie_sprite_has_armor(int type);

/* v150：该类型是否有「带气球的飞行条」（ZombieBalloon / Colour / Jackson）。
 * 有的话，飞行时 st 要传 ZS_BALLOON_FLY / _FLY_EAT / _POP，由
 * draw_zombie_sprite 直接画整套飞行合成条；地面态仍走原来的 Walk/Eat/Death。
 * 返回 0 的类型行为完全不变。 */
int zombie_sprite_has_balloon_flight(int type);

/* v323：该类型是否有「升空飞行条」（目前只有白天鹅）。
 * 有的话，z->air 时 st 要传 ZS_SWAN_FLY，由 draw_zombie_sprite 直接画
 * 整套飞行条；同时 zombie_render_foot() 必须跳过通用 54px 抬升 ——
 * 这条素材自带离地，见 ZS_SWAN_FLY 的说明。返回 0 的类型行为不变。 */
int zombie_sprite_has_swan_flight(int type);
/* v324c：该僵尸是否有植物头待机/开火条（见 zombie_pea_clips.h）。 */
int zombie_sprite_has_pea_clips(int type);
/* v324c：该僵尸开火姿态条一遍的秒数（无登记返回 0）。玩法侧只拿它当计时
 * 上限，动画帧率/帧数仍由 zombie_pea_clips.h 决定。 */
float zombie_sprite_pea_attack_sec(int type);

/* v150：该类型的破裂演出时长（秒）。0 = 没有飞行条。
 * ZBALLOON 表的 pop_frames 决定「Pop 条播到第几帧」（杰克逊只播 2 帧）。 */
float zombie_sprite_balloon_pop_sec(int type);
/* v152 蹦极系：是否有这套动作 / 某一段的时长（帧数 / fps） */
int   zombie_sprite_has_bungi(int type);
float zombie_sprite_bungi_sec(int type, int st);

/* v225 巨人投掷（Fire = 原版 anim_throw）：
 * 查 zombie_garg_throw_clips.h 的登记表，取该类型的帧数 / 帧率 / 事件帧。
 * 返回 0 = 这个变体没有可用的投掷条（调用方只抛小鬼、不播动作），
 * 这时三个出参都不会被写。 */
int zombie_sprite_garg_throw_info(int type, int *frames, float *fps, int *event_frame);

/* 该类型在 world 单位下的站立高度（0 = 无独立贴图，调用方按 physique 兜底）。
 * 为什么不让调用方按体型给固定高度：体型只有 4 档，会把魔法幽灵（art 43px）
 * 和天使（art 240px）画成一样高。这里用「艺术像素 × 统一系数」，
 * 相对大小天然正确（小鬼小、巨人大、雪橇车扁）。 */
float zombie_sprite_world_h(int type);

/* v152：该类型站立姿态在**素材原生像素**下的高度（0 = 无独立贴图）。
 * 只用于"这张图最多能撑多大"的场合 —— 图鉴详情立绘按 142px 画，
 * 素材不足 142px 的行会被插值放大（小鬼最多 1.73x）。调用方取
 * min(期望高, ref_h) 就永远不会放大。 */
float zombie_sprite_ref_h(int type);

/* v100：冰冻冰壳（Icetrap）的贴合尺寸。
 * 返回 1 = 有实测数据，out_w = 冰壳世界宽，out_dx = 冰壳中心相对 cx 的偏移
 * （facing_right / 被魅惑镜像时调用方要把 out_dx 取反）。
 * 返回 0 = 该 type 没有精灵条（车类 / UFO 等），调用方按「渲染高 × 0.56」兜底。
 * 数据来自 tools/gen_zombie_trap_sizes.py 对每个僵尸脚部（脚线以上 22% 站高）
 * 不透明宽度的实测：脚宽的个体差异很大（小鬼 0.28×身高、巨人 0.65×身高），
 * 用统一系数会让小鬼的冰壳宽出一倍。 */
int zombie_sprite_trap_box(int type, float h, float *out_w, float *out_dx);

/* v194：站立中帧的**水平包围盒**（模型实际占多宽、中心偏多少），单位同 h
 * （传渲染高进来，拿到的就是屏幕像素）。前端探出量 = W/2 − DX。
 *
 * 专门给车类（physique=VEHICLE）用：雪橇车 / 床车 / 冰车又扁又长，
 *   ① 碾压判定只看锚点所在格 -> 车头压过植物还碾不到（「碾压位置太靠后」）；
 *   ② 阴影椭圆只按身高缩放 -> 车底那圈影子「特别短」。
 * 返回 0 = 该 type 没有精灵条，调用方自己兜底。 */
int zombie_sprite_body_box(int type, float h, float *out_w, float *out_dx);

/* 取某态动画的帧数与帧率（用于按自然时长驱动死亡动画）。
 *   var 语义与 draw_zombie_sprite 一致。
 * 返回 1 = 该态有专属 clip（并填充 frames/fps）；0 = 没有（如无死亡动画）。
 * 自然时长 = frames / fps，调用方据此决定播放速度与何时移除僵尸。 */
int zombie_sprite_anim(int type, int st, int var, int *frames, float *fps);

/* T22: request the selected newborn walk/body page before the first draw.
 * No synchronous file I/O or GPU operation; at most two speculative pages
 * across all clips per frame. Unsupported types are ignored. */
void zombie_sprite_request_preview(int type);
void zombie_sprite_prefetch_spawn(int type, int in_pool, int dolphin, int variant);
/* Optional first page, before a spawn. Never chooses a random variant. */
void zombie_sprite_prefetch_wave(int type, int in_pool, int flight);

/* Exact source range for native death timing, when that asset is available. */
int zombie_sprite_native_death_anim(int type, int var, int *frames, float *fps);

/* 同上，额外返回该 clip 的动画事件帧（-1 = 无）。
 * 砸击型僵尸（巨人）用它在 "smash" 帧结算伤害 —— 这样攻击节奏天然跟动画
 * 对齐（Smash 33 帧 @12fps = 2.75s 一下），而不是按固定间隔轮询。 */
int zombie_sprite_anim_ev(int type, int st, int var, int *frames, float *fps,
                          int *event_frame);

/* 该类型是否有独立的攻击动画（Smash/Fire）。0 = 走普通啃食表现。 */
int zombie_sprite_has_attack(int type);

/* ---- v62：肢体碎片（掉头 / 掉胳膊）----
 * 素材本身没有独立的掉头动画（本作 Animate 工程里没有 ZombieHead 这类资源），
 * 所以碎片是这样来的：extract 阶段用「完整帧 - 缺部件帧」差分出纯部件像素，
 * 单独存成 <Folder>__head.png / <Folder>__arm.png；运行时按抛物线抛出去并旋转。
 * 形状 100% 来自原素材，没有任何手绘帧。 */

/* 该僵尸是否有可抛出的某类碎片。which = ZS_PART_HEAD / ZS_PART_ARM。 */
int zombie_sprite_has_part(int type, int which);

/* 该类型在期望高度 h 下的绘制倍率（= h / ref_h）。碎片要用同一个倍率，
 * 否则掉出来的头和身体不是一个尺度。 */
float zombie_sprite_scale_for(int type, float h);

/* 取碎片在某姿态下的屏幕矩形（用于初始化抛物线起点）。
 * 返回 1 = 有该碎片，out = {x, y, w, h}（屏幕像素，左上角 + 尺寸）。 */
int zombie_sprite_part_rect(int type, int which, float cx, float top, float h,
                            float out[4]);

/* 绘制碎片：x,y = 左上角，scale = 与僵尸同倍率，rad = 旋转弧度，alpha = 0..255。
 * 旋转以 (x + w*scale/2, y + h*scale/2) 为中心。返回 1 = 已绘制。 */
int draw_zombie_part(int type, int which, float x, float y, float scale,
                     float rad, int alpha);

/* ---- v181：护甲图层（磁力吸附 / 打爆掉落演出）------------------------
 * 护甲在烘焙里是独立图层
 *   <Folder>/<Folder>_<Clip>__armor_<kind>[_stageN].png
 * 与 body 同 cell、同帧序，**只含护甲像素**。所以这两个接口不改任何烘焙：
 * 把同一张图层画到别处，就是「护甲脱离僵尸」。
 *
 * zombie_armor_sprite_info：查该僵尸 Walk 首帧的护甲图层。
 *   stage = -1 取完好层；0..2 取破损阶段（无阶段图的 kind 自动回落到 -1）。
 *   成功返回 1，path/frames/fw/fh 就绪；无护甲或无图层返回 0。
 *
 * zombie_sprite_cell_origin：该僵尸当前绘制下，整张精灵画布的左上角屏幕坐标
 *   （cx/top/h 与 draw_zombie_sprite 同参）。护甲图层与画布同尺寸，
 *   所以左上角一致 —— 飞行/掉落时以它为起点即可，护甲像素自然落在原位。
 * 无护甲图层的僵尸（如 ZombieFootball 的橄榄球盔烘在 body 里）返回 0，
 * 调用方应直接跳过演出，不要退化成「从身体里抠一块」。 */
int zombie_armor_sprite_info(int type, int stage, char *path, int cap,
                             int *frames, int *fw, int *fh);
void zombie_sprite_cell_origin(int type, float cx, float top, float h,
                               float *ox, float *oy);
/* v189：护甲像素在整帧画布里的底边比例（bbox_bottom / 页高）。
 * 掉落演出要用它把「护甲本体」而不是「整张画布」放到地面上：
 *   页面左上角 y = 地面 − (fh·scale) × 本函数返回值
 * 数据来自 animation/zombie_armor_art.h（tools/gen_armor_art_table.py 生成）。
 * 无护甲 / 表里没有的 kind 返回 0.45 兜底。 */
float zombie_armor_bottom_frac(int type);
/* v190：护甲 bbox 中心（画布归一化坐标），掉落自转的支点。
 * 数据来自 animation/zombie_armor_art.h；未知 kind 回落 0.5/0.5。 */
void zombie_armor_pivot(int type, float *cx, float *cy);
/* v191：水中的僵尸优先用游泳条（SwimWalk / SwimEat / SwimDeath）。
 * 原版是 `mInPool && TrackExists("anim_swim")` 才换条，没有 swim 的
 * （普通僵尸等）继续用 walk —— 这里同口径：按文件名精确找，找不到就落回。
 * 只影响 ZS_WALK / ZS_EAT / ZS_DEATH 三条主体状态，护甲层不受影响。 */
void zombie_sprite_set_pool(int in_pool);
/* v193f 海豚僵尸：还骑着海豚时，水里不用 SwimWalk 而用 `DolphinWalk`
 * （海豚 + 骑乘姿势，贴着水面滑行）。原版 Walk() 在 inWater && dolphin 时
 * 切 Run 状态播 DolphinRun；本工程没有单独的 Run 状态，直接把 Walk 换成
 * DolphinWalk 条，动作语义一致。落地后 dolphin=0，照常回到 SwimWalk。 */
void zombie_sprite_set_dolphin(int on);
/* v193h：海豚系是否烘了入水/滑行/跃起/上浮四条（决定 render 是否切显示态），
 * 以及某条显示态的时长（秒）——玩法侧用它对时（入水、跃起、上浮）。 */
int zombie_sprite_has_dolphin_clips(int type);
float zombie_sprite_dolphin_sec(int type, int st);

#endif
