/* battle_shadow.h —— 角色脚底阴影的纯逻辑层（无渲染依赖，可单测）
 *
 * 用户 2026-11-09：僵尸有阴影贴图，植物也有（已确认）；阴影指示的是
 * **实际站地位置**，飞起来 / 被弹飞时影子要留在地面并随高度缩小。
 *
 * 三份源码的口径：
 *  原版 XPLAT Lawn/Zombie.cpp:11295 Zombie::DrawShadow()
 *      aScale = mScaleZombie                       （小僵尸 0.5 → 影子也 0.5）
 *      影子画在 aDrawPos.mImageOffsetY + mBodyY    （地面脚线，不随 z 上浮）
 *      PHASE_ZOMBIE_BURNED / 僵尸赢了画面 -> 不画
 *  原版 Lawn/Plant.cpp:4646 Plant::DrawShadow()
 *      默认 aScale=1.0、偏移 (-3, +51)；
 *      整段 return 的种子：LILYPAD / STARFRUIT / TANGLEKELP / SEASHROOM /
 *      COBCANNON / SPIKEWEED / SPIKEROCK / GRAVEBUSTER(在场上) / CATTAIL /
 *      INSTANT_COFFEE / 被蹦极吊起中 / 已烧毁；
 *      放大：FUMESHROOM|GLOOMSHROOM 1.3、TALLNUT 1.3、PUMPKINSHELL 1.4、
 *            GIANT_WALLNUT 1.7；缩小：PUFFSHROOM|SUNSHROOM(小)|UMBRELLA 0.5
 *  杂交版 ShadowComponent.cs:415-448 UpdateShadowValidated()
 *      num = 1 - owner.z / heightScaleFactor      (heightScaleFactor=900)
 *      num = Max(minimumHeightScale, num)
 *      _computedShadowScale = saveShadowScale * num * transformScale
 *      _computedShadowGlobalY = followHeight ? 逻辑脚线 : saveShadowPosition.Y
 *        - groundHeight * |globalScaleY|           （仍然钉在地面）
 *      SHADOW_SCALE_FACTOR = 900f
 *  贴图：Asset/Texture/Character/Effect/Shadow.png（86x36 软边黑椭圆，
 *      alpha 峰值 128），已由 tools/export_char_shadow.py 导出成
 *      native/assets/game/char_shadow.png（S_CHAR_SHADOW）。
 *
 * 移植版只用两条规则：①「高度 -> 缩放」；②「这株植物原版画不画 / 画多大」。
 * 原版那些像素级偏移（-3/+51、花盆 +46、高坚果 +54 …）是给固定锚点的
 * reanim 用的补偿量，本工程的绘制锚点本来就是「格底脚线」，不需要再平移。
 */
#ifndef BATTLE_SHADOW_H
#define BATTLE_SHADOW_H

#include <string.h>

/* char_shadow.png 的原图像素尺寸（86x36）。绘制时按 S() 换算成屏幕像素，
 * 保证和植物 / 僵尸同一套世界单位缩放。 */
#define CHAR_SHADOW_TEX_W   86.0f
#define CHAR_SHADOW_TEX_H   36.0f

/* ShadowComponent.heightScaleFactor = 900：飞高 900 世界单位时影子归零。
 * 气球僵尸离地 54（k≈0.94，几乎不变），蹦极升到 600（k≈0.33），
 * 窝瓜僵尸跳砸 / 弹飞小上抛都在这个连续函数里自然过渡。 */
#define CHAR_SHADOW_ALT_FACTOR 900.0f

/* 高度衰减系数 1..0（ShadowComponent 的 num）。alt 是**世界单位**的离地量，
 * 不是屏幕像素 —— 调用方用 (foot_ground - foot_now) / WORLD_SCALE 得到。 */
static inline float char_shadow_altitude_scale(float alt_world) {
    if (alt_world <= 0.0f) return 1.0f;
    float k = 1.0f - alt_world / CHAR_SHADOW_ALT_FACTOR;
    return k > 0.0f ? k : 0.0f;
}

/* ------------------------------------------------------------------ *
 * v171 锚点修正：阴影要「压在脚上」，不是「顶在脚线上」
 *
 * 原版 Zombie::DrawShadow() 用的是 TodDrawImageCenterScaledF，把贴图的
 * **中心**放在 aShadowOffsetY + 92 处 —— 也就是中心落在脚线附近偏下，
 * 椭圆的上下两半跨在脚线两侧。早期移植把底边贴在脚线（整张椭圆都在脚
 * 上方），所以用户会看到「影子浮在小腿后面、不合脚」。
 *
 * SINK 就是「中心从脚线再往下沉多少」（按贴图高度归一化）。0.5 = 中心
 * 正好在脚线，椭圆上下各一半；0.58 稍微多沉一点，接触感更实。
 * ------------------------------------------------------------------ */
#define CHAR_SHADOW_GROUND_SINK 0.55f

/* 阴影中心 y（屏幕坐标）。ground 是脚线，tex_h 是本帧贴图高度（含 scale）。 */
static inline float char_shadow_center_y(float ground, float tex_h) {
    return ground - tex_h * 0.5f + tex_h * CHAR_SHADOW_GROUND_SINK;
}

/* ------------------------------------------------------------------ *
 * v173 逐类偏移（**屏幕像素**，不是世界单位）
 *
 * 用户 2026-11-09：「僵尸影子向右上方移动（11，8 个像素）」，
 * 「植物影子放在根茎居中点最下面，再下调 2px」。
 *
 * 僵 尸：脚线锚点本身没错，但素材走路的落脚点在整帧包围盒里偏左，
 *        椭圆压上去看着总往左脚后跟跑 —— 整体右移 11、上移 8 后正对双脚。
 * 植 物：v176 起 x 固定格心、y 固定格底线 + 本偏移（不再跟 pad/dx 走）。
 *        2026-11-10 用户实测：格底 +2 仍然偏低，再上移 14px 才贴合根茎。
 * ------------------------------------------------------------------ */
#define CHAR_SHADOW_ZOMBIE_DX  11.0f
#define CHAR_SHADOW_ZOMBIE_DY  (-8.0f)
#define CHAR_SHADOW_PLANT_DY   (-12.0f)   /* 屏幕像素；比 v176 的 +2 再上移 14 */

/* v197 地面占位物（罐子 / 墓碑）的脚线偏移，**屏幕像素**，负 = 上移。
 *
 * 用户 2026-11-10：「这个瓶子阴影，还有墓碑的阴影，我感觉都应该再往上 8px」。
 * 这两类不是角色而是「插在地上的物件」：脚线取的是贴图内容底边（墓碑土堆
 * 下沿 124/128、罐底 = 罐身画布底），底边本身带一圈厚度/土坡，椭圆压在
 * 底边上看着像掉在物件前面、而不是被物件压住，所以整体再上提 8。
 * 和植物那 12px 分开写：植物调的是「拖尾装饰撑长的包围盒」，这里调的是
 * 「物件自身的底厚」，后续单独微调互不影响。 */
#define CHAR_SHADOW_PROP_DY    (-8.0f)

/* ------------------------------------------------------------------ *
 * 立体投影（剪影阴影）
 *
 * 僵尸本体是分层绘制的，原版影子只是个椭圆，看不出体型；这里把**同一帧
 * 的本体**再画一遍，染成黑色 + 纵向压扁，就得到一张跟着姿势/体型走的
 * 剪影。三个关键点：
 *   1. zombie_sprite 的挤压锚点就是 foot_y，压扁后底边仍钉在脚线上，
 *      不需要额外算偏移（见 zombie_sprite.c 的 y = (top+h) - foot_y*scale*sy）。
 *   2. squash 用 0.34 —— 相当于「俯视约 20° 的地面投影」，和本工程格子的
 *      纵深比例（100/80）不打架。
 *   3. 投影往一侧偏一点，制造方向感（光源在左上，影子往右下）。
 *
 * 代价：每只僵尸多 1 遍本体绘制（2~4 个 quad），没有额外贴图绑定。
 * PSV 上按僵尸数做闸门：超过 CHAR_SHADOW_SIL_MAX 只留椭圆，防止大波僵尸
 * 时 draw call 翻倍把帧率打下来。
 * ------------------------------------------------------------------ */
/* v173 用户拍板：关掉立体剪影，只用 Shadow.png 椭圆素材。
 * 理由：每只僵尸多一遍本体绘制，PSV 上不划算，观感也没比椭圆好。
 * 置回 1 即恢复（下面的 squash / alpha / dx 仍然有效）。 */
#define CHAR_SHADOW_SIL           0
#define CHAR_SHADOW_SIL_SQUASH    0.34f
#define CHAR_SHADOW_SIL_ALPHA     70      /* 0..255，黑色叠加的整体浓度 */
/* 光源方位旋钮：投影整只往右偏多少（按渲染高归一化）。
 * 0 = 正上方光源（影子缩在脚下，大半被本体挡住）；0.12 ≈ 光线偏左上 20°，
 * 影子从右侧探出身形，是最容易看出「立体」的位置；再大就会脱脚。 */
#define CHAR_SHADOW_SIL_DX        0.12f
#define CHAR_SHADOW_SIL_MAX       34      /* 场上僵尸数超过这个值就不再画剪影 */

/* 离地超过这个高度（世界单位）就只留椭圆：气球/蹦极/被弹飞的姿势压扁了
 * 也不像影子，反而像地上贴了张图。
 * v54（气球）= 54、窝瓜跳砸峰值 ≈ 60，所以阈值取 20 只放过「贴地」的。 */
#define CHAR_SHADOW_SIL_MAX_ALT   20.0f

/* 原版 Plant::DrawShadow() 里整段 return 的植物：地刺/莲叶/海蘑菇/玉米炮
 * 这类「本来就没影子」的，或者光源就在它正上方的东西。按 saveName 子串
 * 匹配 —— 杂交版给同族加了大量变体（PlantPotatoCobCannon、
 * PlantPlanternTanglekelp …），逐个写死会漏。
 *
 * 注意不要匹配到普通蘑菇：这里只认 SpikeRock（地刺王），不是 SpikeShroom。 */
static inline int plant_shadow_hidden(const char *save_name) {
    static const char *const HIDDEN[] = {
        "LilyPad",      /* SEED_LILYPAD */
        "Starfruit",    /* SEED_STARFRUIT */
        "Tanglekelp",   /* SEED_TANGLEKELP */
        "SeaShroom",    /* SEED_SEASHROOM */
        "CobCannon",    /* SEED_COBCANNON */
        "SpikeRock",    /* SEED_SPIKEROCK */
        "Spikeweed",    /* SEED_SPIKEWEED（杂交版并入地刺王） */
        "Gravebuster",  /* SEED_GRAVEBUSTER */
        "CatTail",      /* SEED_CATTAIL（飞在空中的猫尾） */
        "Cattail",
        "Coffeebean",   /* SEED_INSTANT_COFFEE */
        "InstantCoffee",
    };
    if (!save_name) return 1;
    for (unsigned i = 0; i < sizeof(HIDDEN)/sizeof(HIDDEN[0]); ++i)
        if (strstr(save_name, HIDDEN[i])) return 1;
    return 0;
}

/* 原版逐株的 aScale（只取缩放，偏移量不适用，见文件头注释）。
 * 返回 0 表示这株不画影子。默认 1.0。 */
static inline float plant_shadow_scale(const char *save_name) {
    if (plant_shadow_hidden(save_name)) return 0.0f;
    struct { const char *key; float scale; } TABLE[] = {
        { "PuffShroom",  0.5f },   /* SEED_PUFFSHROOM：小蘑菇，影子也小 */
        { "SunShroom",   0.5f },   /* SEED_SUNSHROOM（小形态 0.5） */
        { "Umbrellaleaf",0.5f },   /* SEED_UMBRELLA */
        { "Umbrella",    0.5f },
        { "FumeShroom",  1.3f },   /* SEED_FUMESHROOM */
        { "GloomShroom", 1.3f },   /* SEED_GLOOMSHROOM */
        { "Tallnut",     1.3f },   /* SEED_TALLNUT */
        { "Pumpkin",     1.4f },   /* SEED_PUMPKINSHELL */
    };
    for (unsigned i = 0; i < sizeof(TABLE)/sizeof(TABLE[0]); ++i)
        if (strstr(save_name, TABLE[i].key)) return TABLE[i].scale;
    return 1.0f;
}

/* ------------------------------------------------------------------ *
 * v190 逐株「落脚点」修正（**屏幕像素**，负 = 上移）
 *
 * 绝大多数植物的美术底边就是它的脚，烘焙页按内容包围盒对齐格底之后，
 * 影子留在格底正好。但有些株底部是**拖地的装饰**（火焰、尾巴、水花），
 * 包围盒被这段装饰撑长，真正的脚反而悬在格底上方十几像素 ——
 * 影子留在格底就会露出到格子下沿之外，看着像「掉到地上了」。
 *
 * 骄阳豌豆射手（用户 2026-11-10 反馈「影子偏低、压到格底以下」）：
 *   Idle 首帧逐行不透明像素宽度：y 79 起从 52 骤降到 18，y 83 之后
 *   只剩 x 16..30 一条（左下的火焰尾），太阳环底在 y≈80、画布高 94，
 *   差 14 美术像素 × 0.9067 ≈ 13 屏幕像素。
 *
 * 加新株之前先量：取 Idle 首帧，从底部往上数，宽度掉到主体 30% 以下的
 * 那一段就是拖尾，它占多少美术像素 × WORLD_SCALE 就是这里该填的值。
 * 别凭手感填 —— 这个数会直接决定影子相对脚的偏移。
 * ------------------------------------------------------------------ */
static inline float plant_shadow_extra_dy(const char *save_name) {
    if (!save_name) return 0.0f;
    struct { const char *key; float dy; } TABLE[] = {
                { "SunPeashooter", -13.0f },
        /* v215（维护者 2026-11-11）：「向日葵女王和她的影子都向下调整 14 像素」。
         * 原来是 -10（脚比画布底高 10），下移 14 之后变成 +4；
         * 本体的位移在 battle_render.c 的 plant_visual_extra_dy，同样是 14。 */
        { "QueenSunFlower", 4.0f },
        /* v297：章鱼忧郁菇本体在 battle_render.c::plant_visual_extra_dy
         * 下移 10 屏幕像素，影子同步 +10，相对脚的位置不变。 */
        { "PlantSquidGloomShroom", 10.0f },
        /* v349b：治愈花盆本体下移 10，影子同值保持相对脚的高度不变。 */
        { "PlantMedicPot", 10.0f },
        /* v371：高冰果本体下移 4，影子同步 +4。 */
        { "PlantIceTallnut", 4.0f },
    };
    for (unsigned i = 0; i < sizeof(TABLE)/sizeof(TABLE[0]); ++i)
        if (strstr(save_name, TABLE[i].key)) return TABLE[i].dy;
    return 0.0f;
}


/* v-next：长条阴影（横向拉伸系数）。某些高株（向日葵女王）需要拉长的影子，
 * 而不是标准椭圆。返回 1.0 = 不拉伸。draw_char_shadow 用它做非均匀缩放。 */
static inline float plant_shadow_stretch(const char *save_name) {
    if (!save_name) return 1.0f;
    struct { const char *key; float sx; } TABLE[] = {
        { "QueenSunFlower", 1.70f },   /* 女王：长条阴影 */
    };
    for (unsigned i = 0; i < sizeof(TABLE)/sizeof(TABLE[0]); ++i)
        if (strstr(save_name, TABLE[i].key)) return TABLE[i].sx;
    return 1.0f;
}
#endif /* BATTLE_SHADOW_H */
