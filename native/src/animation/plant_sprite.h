#ifndef PLANT_SPRITE_H
#define PLANT_SPRITE_H
/* Render-only lifecycle identity: never stored in gameplay saves. */
void plant_sprite_new_instance(const void *plant);
void plant_sprite_forget_instance(const void *plant);
void plant_sprite_bind_instance(const void *plant);
void plant_sprite_reset_instances(void);
/* 植物原生渲染尺寸（世界单位）。
 *
 * 杂交版原作是「1 美术像素 = 1 世界单位」绘制的：向日葵约 75、高坚果 120、
 * 汉堡射手 129。早先渲染层统一按 S(70) 绘制，等于把所有植物拉成同一高度，
 * 于是大株变小、小株变大。这张表由 tools/gen_plant_world_size.py 从
 * 真实烘焙页像素 + work/gen-fire|gen-idle 的源画布生成。
 *
 *   world_h  可视内容高度 —— 图集回退、血条定位用
 *   canvas_h 整张画布高度 —— 绘制时按它缩放（大画布角色烘焙时整体缩过 128）
 *   pad      画布底部空白 —— 内容底边贴格底时要往下补的量
 *   dx       内容水平中心修正（已取反）
 */
typedef struct {
    float world_h;
    float canvas_h;
    float pad;
    float dx;
} PlantVisualSize;

/* 查表；返回 NULL 表示没有这株植物的数据。返回的指针指向静态缓冲，
 * 不要保存跨调用使用。 */
const PlantVisualSize *plant_visual_size(const char *plant_name);

/* ---- V162D：状态替代页 -------------------------------------------------
 * 原版 anime 里有些剪辑不是「一次性动作」，而是由玩法状态长期决定的待机：
 *   大炮  Rest（空膛 CD 中）/ Charge（上膛过程）/ Idle（装填完成）
 *   土豆雷 Ready（埋在土里）/ Rise（出土）/ Idle（成熟）
 * 烘焙线历史上只导出了 Idle，这些状态全丢了。plant_state_catalog.h 列出
 * 补烘页，渲染层按玩法状态选它当「待机基底」；一次性动作（FIRE/ATTACK）
 * 仍优先于状态页，不会被吃掉。
 *
 * state_time 是该状态已经持续的秒数：loop=1 按待机时钟循环，loop=0
 * （Charge/Rise）线性前进到末帧停住，不回卷。 */
enum {
    PLANT_STATE_IDLE          = 0,
    PLANT_STATE_CANNON_REST   = 1,
    PLANT_STATE_CANNON_CHARGE = 2,
    PLANT_STATE_MINE_READY    = 3,
    PLANT_STATE_MINE_RISE     = 4,
    /* v193c：三叶大嘴花咀嚼中（原作 ChomperComponent chewState）。
     * 吞下之后 chewTime=30 秒里循环播 Chew，期间不能再咬。 */
    PLANT_STATE_CHOMPER_CHEW  = 5,
    /* v230 模仿者变身：种下后的 IMITATER_TRANSFORM_DELAY 秒里循环播
     * 「模仿茄子」4 帧变身页，时间到换成目标植物（灰色）。
     * 状态判定见 battle_render.c::plant_render_state()。 */
    PLANT_STATE_IMITATER_MORPH = 6,
    /* v256 胆小菇躲藏（原作 ScaredComponent 的 scared.scared_idle 状态）：
     * 判定范围内有僵尸时趴下不动、停火，ScaredIdle 11 帧循环。
     * 趴下/起身的一次性过渡走 PLANT_VISUAL_SCARED / PLANT_VISUAL_SCARED_RISE，
     * 状态页只在「已经趴好」之后作为待机基底，见 plant_render_state()。 */
    PLANT_STATE_SCAREDY_HIDE  = 7,
    /* v284 坚果受伤分阶（原作 DamagePoint Damage1 / Damage2）：
     * 不是新动画 —— 同一条 Idle 时间线，身体那个 media 换成裂纹图，
     * 所以页面与 Idle 同画布/同帧数/同 fps，只是「看起来伤得更重」。
     * 表由 tools/bake_plant_damage_clips.py 生成（plant_damage_catalog.h），
     * 按 hp/max_hp 跌破阈值选阶，见 plant_damage_state()。 */
    PLANT_STATE_DAMAGE1       = 8,   /* hp/max_hp <= Damage1 阈值（≈66%） */
    PLANT_STATE_DAMAGE2       = 9    /* hp/max_hp <= Damage2 阈值（≈33%） */
};
typedef struct {
    const char *name;
    int state;
    const char *path;
    int frames;
    float fps;
    int loop;
} PlantStateClip;

/* ---- V162D 回退总开关（与 PLANT_ROOT_ANCHOR_ENABLE 同一惯例）----------
 * 置 0（或编译时 -DPLANT_STATE_ENABLE=0）时：
 *   · state_clip_of() 恒返回 NULL，大炮 Rest/Charge、土豆雷 Ready/Rise
 *     全都不绘制，回到原来的 Idle 待机；
 *   · plant_state_duration() 因此恒为 0，plant_render_state() 直接返回 IDLE；
 *   · 未上膛土豆雷的 0.72 缩放近似自动恢复；
 *   · 状态表本身不进编译，零 ROM / 零运行时开销。
 * 这是该开关唯一的真值来源 —— 生成的 plant_state_catalog.h 只引用它，
 * 不另定义一次，避免「改了生成头却没生效」。
 * 护盾前后层不由它控制：那是资源 + 场景绘制次序的改动，回退步骤见
 * docs/植物动画锚点与发射点管线操作手册.md §15.6。 */
#ifndef PLANT_STATE_ENABLE
#define PLANT_STATE_ENABLE 1
#endif

/* 返回该状态的剪辑时长（秒）；没有这个状态返回 0。渲染层用它算
 * Charge / Rise 的触发窗口，避免把秒数硬编码成两份。 */
float plant_state_duration(const char *plant_name, int state);

/* v284：按血量比例选坚果受伤页。
 *   hp_ratio = hp / max_hp（调用方保证 max_hp > 0）
 * 返回 PLANT_STATE_DAMAGE2 / _DAMAGE1，没有受伤页或血还满时返回 0。
 * 只在 plant_damage_catalog.h 登记过的株上生效 —— 没烘出受伤页的坚果
 * 会一直返回 0，表现与改动前完全一致。 */
int plant_damage_state(const char *plant_name, float hp_ratio);

/* Plants whose source scene places a separate rear sprite behind its host. */
int plant_sprite_is_split(const char *plant_name);
int plant_sprite_draw_split(const char *plant_name, float cx, float bottom,
    float height, double animation_time, int action, double action_time,
    int gray, int foreground);

/* Queue the first idle page when a card is selected. */
void plant_sprite_prefetch(const char *plant_name, int gray);
void plant_sprite_prefetch_idle_loop(const char *plant_name);

/* Return 0 only for unregistered plants; a pending page draws no placeholder. */
int plant_sprite_draw(const char *plant_name, float cx, float bottom,
                      float height, double animation_time, int action, double action_time);

/* v135 模仿者变身后的灰色版本：同一套动画、同一份源 PNG，
 * 由 png_sprite_page_ex(..., gray) 取「运行时降饱和」缓存变体。
 * 数学是 HSL 的 S=0、L / 色相 / alpha 不变，和选卡卡面共用
 * sprite_desaturate_texture()；不再是 v92 那套预烘焙灰度页。
 * gray=0 时行为与 plant_sprite_draw 完全一致。 */
int plant_sprite_draw_ex(const char *plant_name, float cx, float bottom,
                         float height, double animation_time, int action,
                         double action_time, int gray);

/* v124：绕图像中心旋转绘制待机首帧（坚果保龄球滚动用）。
 * 返回 0 = 这株植物没有待机页，调用方自行回退。
 *
 * v212：追加 tint 乘色。原版三种保龄球植物全部复用 REANIM_WALLNUT
 * （Plant.cpp:33/89/90），爆炸坚果的「独立外观」完全靠
 * `aBodyReanim->mColorOverride = Color(255,64,64)`（Plant.cpp:395）。
 * 移植版没有 reanim 染色层，就用这里的乘色等价复刻。
 * 传 0xFFFFFFFF 与旧行为逐像素一致。 */
int plant_sprite_draw_rotated(const char *plant_name, float cx, float bottom,
                              float height, float angle, unsigned int tint);

/* v140：tint 孪生 —— 与 plant_sprite_draw_ex / _split 完全同一条绘制路径，
 * 只多一个乘色参数。战场传 0xFFFFFFFF（等价原函数），种植预览传半透明
 * alpha；两者取同一页同一帧、同一尺寸算法，松手瞬间才能无缝接续。
 * 不带 tint 的公开接口保留为薄包装，所有既有调用点行为不变。 */
int plant_sprite_draw_ex_tint(const char *plant_name, float cx, float bottom,
                              float height, double animation_time, int action,
                              double action_time, int gray, unsigned int tint);
int plant_sprite_draw_split_tint(const char *plant_name, float cx, float bottom,
                                 float height, double animation_time, int action,
                                 double action_time, int gray, int foreground,
                                 unsigned int tint);

/* ---- v163 朝向 / 世界刻度 --------------------------------------------
 * 朝向（facing_left）：0 = 朝右（默认，与既有一切调用逐像素相同），
 * 1 = 朝左。烘焙页只烘了朝右一套，朝左用**整幅水平镜像**实现 —— 等价于
 * 原作 Godot 的 flip_h，不需要第二份素材，也不会多占显存。
 * 镜像以 cx（内容水平中心）为轴，所以实体、种植预览、手套虚影三者
 * 在任一朝向下都仍然重合。
 *
 * 战斗与禅境花园共用这两个入口；区别只在「谁算锚点」：
 *   战斗 -> plant_visual_pose()（含底座抬高、成长/睡眠缩放等玩法状态）
 *   禅境 -> plant_render_draw()（只按 plant_world_size_catalog 的原生尺寸）
 * 两者查的是同一张尺寸表，所以同一株植物在两个场景占地一致。 */
int plant_sprite_draw_ex_facing(const char *plant_name, float cx, float bottom,
                                float height, double animation_time, int action,
                                double action_time, int gray, int facing_left,
                                unsigned int tint);
/* V162D：带玩法状态的战场入口。state=PLANT_STATE_IDLE 时与
 * plant_sprite_draw_ex_facing() 逐像素一致；旧接口保留为薄包装，
 * 禅境花园 / 图鉴 / 卡面等没有战斗状态的调用点不用改。 */
int plant_sprite_draw_ex_facing_state(const char *plant_name, float cx, float bottom,
                                float height, double animation_time, int action,
                                double action_time, int gray, int facing_left,
                                unsigned int tint, int state, float state_time);
int plant_sprite_draw_split_facing(const char *plant_name, float cx, float bottom,
                                   float height, double animation_time, int action,
                                   double action_time, int gray, int foreground,
                                   int facing_left, unsigned int tint);

/* ---- v313：压扁残影 ---------------------------------------------------
 * 被车碾 / 被巨人砸扁时，不再画图集立绘（pdef()->ax/ay/aw/ah），而是把
 * **死亡那一刻正在播的那一帧**重画一遍再压扁 —— 同一页、同一帧、同一锚点，
 * 只有最后的缩放不同：
 *   sy = 0.22  纵向塌成薄饼（底边钉在原地，顶边往下掉）
 *   sx = 1.0   横向保持原宽（「压扁」而不是「缩小」）
 * tint 只用于 alpha 淡出（战场传 RGBA8(255,255,255,a)），不做任何染色。
 *
 * 返回值与 plant_sprite_draw_ex_facing_state() 同义：0 = 这株没有烘焙页。
 * 参数就是那次绘制需要的全部输入，由 battle_render.c::battle_squash_capture()
 * 在 plant_destroy() 之前抓成 PlantSquashSnap。 */
int plant_sprite_draw_squashed(const char *plant_name, float cx, float bottom,
                               float height, double animation_time, int action,
                               double action_time, int gray, int facing_left,
                               int state, float state_time,
                               float sx, float sy, unsigned int tint);

/* ---- 世界刻度绘制：pose 结构 ------------------------------------------
 * 「没有战斗状态」的场景（禅境花园、将来的图鉴）用这一条链路，它和战场
 * plant_visual_pose() 查同一张 plant_world_size_catalog.h：
 *   height = canvas_h * unit       底边 = bottom + pad * unit
 *   cx     = cx + dx * unit        unit 是唯一的缩放入口（战斗 S()、禅境 ZS）
 *
 * 用结构体而不是 7 个位置参数，是为了让「加一个视觉维度」只改这里：
 * 加字段时调用方只要用 plant_render_defaults() 起手就不用动，而且读
 * call site 不必数「第几个 float 是时间」。 */
typedef struct {
    const char   *name;         /* 植物 saveName */
    float         cx;           /* 水平锚点：画布中心 */
    float         bottom;       /* 垂直锚点：脚底（土面 + 底座抬高） */
    float         unit;         /* 世界单位 -> 屏幕单位倍率 */
    double        time;         /* 该场景自己的待机时钟（秒） */
    int           facing_left;  /* 0 = 朝右（默认），1 = 朝左 */
    unsigned int  tint;         /* RGBA8 乘色；0xFFFFFFFFu = 不染色 */
} PlantRenderPose;

/* 填默认值：朝右、不染色、待机时钟 = time。 */
void plant_render_defaults(PlantRenderPose *pose, const char *name,
                           float cx, float bottom, float unit, double time);

/* 返回 -1 = 这株植物没有尺寸表/待机页（调用方用占位图），
 *       0 = 已登记但页面还没加载完（调用方可用占位图顶一帧），
 *       1 = 已绘制。 */
int plant_render_draw(const PlantRenderPose *pose);

/* ---- v316：辣椒小喷菇的卡面 -------------------------------------------
 * 这株没有 Custom0 卡面，关卡/选卡的艺术窗只能靠自己的待机页填。本函数把
 * `@hue240` 色相变体的首帧按"只画艺术窗内容"的惯例画进 (x,y,width,height)，
 * 卡框仍由调用方先画。render.c 与 plant_card.c 两条卡面路径共用这一份几何。
 * 返回 1 = 已画；0 = 页面还没就绪（调用方什么也别补，下一帧会画出来）。 */
int plant_draw_jala_puff_card(float x, float y, float width, float height,
                              int gray, unsigned int tint);
/* ---- v267：盛水陶盆（PlantWaterPot）素材 -------------------------------
 * 与禅境花园 scene_zen.c 的 ZEN_WATER_POT_* 是**同一份 PNG、同一组数值**
 * （那边是禅境里的水盆，这边是战场上能种下去的「盛水陶盆」底座）。抽到
 * 公共头，让 plant_sprite.c（战场 / 图鉴 / 种植虚影）和 plant_card.c
 * （卡面）共用一处真值，避免三份硬编码各自漂移。
 *   13 帧 = 原版 Pot.reanim 的 anim_waterplants(26..38)，12fps 与 reanim 一致；
 *   92x73 是紧包围盒尺寸，底边 y=73、水平中心 x=40（bake_water_pot.py 实测）。 */
#define PLANT_WATER_POT_NAME   "PlantWaterPot"
#define PLANT_WATER_POT_ART    "zen_v2/pot_water.png"
#define PLANT_WATER_POT_FRAMES 13
#define PLANT_WATER_POT_FPS    12.0f
#define PLANT_WATER_POT_W      92.0f
#define PLANT_WATER_POT_H      73.0f

/* v268（用户 2026-11-14）：卡面换成用户手绘的整窗卡图，与上面那套 13 帧
 * zen_v2 素材彻底分家 —— 后者继续画战场本体 / 禅境水盆 / 种植虚影，卡面
 * 只认这一张 PNG。render.c 主路径与 plant_card.c 回退路径共用此处真值。 */
#define PLANT_WATER_POT_CARD_ART "app0:assets/game/pick/water_pot_card.png"

#endif
