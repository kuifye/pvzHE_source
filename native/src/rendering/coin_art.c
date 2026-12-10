#include "asset_path.h"
/* coin_art.c —— v121 用原版 PvZ1 分件贴图替换 v74 的几何圆片/方块；
 * v133 按 pck 的 adobe_animate 逐帧数据补上金币/银币翻转与钻石闪烁。
 *
 * 设计照 rendering/grave_art.c：贴图只加载一次，缺资源时返回 0 让
 * battle_render.c 回退到旧几何占位，绝不会出现「钱看不见」。
 *
 * 只负责外观：不读 coin_balance / coin_credit、不碰 flying / fly_t、
 * 不改拾取半径。飞行 1.0s + 到账后 0.25s 淡出仍由 battle_world.c 推进，
 * 这里只消费调用方算好的 alpha。
 */
#include <vita2d.h>
#include <math.h>       /* v234：钻石辉光的呼吸脉动 */
#include "coin_art.h"

#define COIN_ART_DIR "app0:assets/game/coin_parts/"

enum {
    CT_GLOW = 0,
    CT_GOLD_FACE,
    CT_GOLD_BACK,
    CT_GOLD_SPIN,       /* v228：4x41 厚度断面（reanim/coin_gold2.png） */
    CT_SILVER_FACE,
    CT_SILVER_BACK,
    CT_SILVER_SPIN,     /* v228：同上，银币版 */
    CT_DIAMOND,
    CT_SHINE1,          /* CT_SHINE1 .. CT_SHINE1+4 连续 */
    CT_COUNT = CT_SHINE1 + COIN_ART_SHINE_FRAMES
};

static const char *const kPaths[CT_COUNT] = {
    COIN_ART_DIR "CoinGlow.png",
    COIN_ART_DIR "coin_gold_dollar.png",
    COIN_ART_DIR "coin_black_gold.png",
    COIN_ART_DIR "coin_gold2.png",
    COIN_ART_DIR "coin_silver_dollar.png",
    COIN_ART_DIR "coin_black.png",
    COIN_ART_DIR "coin_silver2.png",
    COIN_ART_DIR "Diamond.png",
    COIN_ART_DIR "Diamond_shine1.png",
    COIN_ART_DIR "Diamond_shine2.png",
    COIN_ART_DIR "Diamond_shine3.png",
    COIN_ART_DIR "Diamond_shine4.png",
    COIN_ART_DIR "Diamond_shine5.png"
};

/* ==== 原作动画数据表（从 pck 的 adobe_animate/*.res 逐帧抽取）====
 * 金币 / 银币：41 帧 Idle，每帧 3 层的 x 缩放（变换矩阵 a 项）。
 *   按 f0 归一化：f0 三层都=1.0（与旧静态版观感一致），
 *   f20 压到最窄（金币 face=0.007），f40 回到 1.0 无缝循环。
 * 钻石：103 帧，每帧 shine1..5 的 alpha（0..255）。
 *   多层同时叠加 + 交叉淡化；约 f31 起全部为 0（长暗间隔）。
 * 节奏：三个 .res 都是 frameRate=60 / frameScale=2 → 30fps。
 */
static const float kGoldSX[3][COIN_ART_COIN_FRAMES] = {
    {  /* glow / black / face 之一 */
        1.0000f, 1.0000f, 1.0000f, 0.9667f, 0.9333f, 0.9000f, 0.8667f, 0.8333f, 0.8000f, 0.7667f,
        0.7333f, 0.7000f, 0.6667f, 0.6333f, 0.6000f, 0.5667f, 0.5333f, 0.5000f, 0.4667f, 0.4333f,
        0.4000f, 0.4300f, 0.4600f, 0.4900f, 0.5200f, 0.5500f, 0.5800f, 0.6100f, 0.6400f, 0.6700f,
        0.7000f, 0.7300f, 0.7600f, 0.7900f, 0.8200f, 0.8500f, 0.8800f, 0.9100f, 0.9400f, 0.9700f,
        1.0000f
    },
    {  /* glow / black / face 之一 */
        1.0000f, 1.0000f, 1.0000f, 0.9863f, 0.9727f, 0.9590f, 0.9454f, 0.9317f, 0.9181f, 0.8537f,
        0.7893f, 0.7250f, 0.6606f, 0.6005f, 0.5405f, 0.4804f, 0.4204f, 0.3603f, 0.3003f, 0.2630f,
        0.2257f, 0.2572f, 0.2888f, 0.3454f, 0.4020f, 0.4586f, 0.5151f, 0.5717f, 0.6283f, 0.6887f,
        0.7491f, 0.8094f, 0.8698f, 0.8915f, 0.9132f, 0.9349f, 0.9566f, 0.9783f, 1.0000f, 1.0000f,
        1.0000f
    },
    {  /* glow / black / face 之一 */
        1.0000f, 1.0000f, 1.0000f, 0.9448f, 0.8897f, 0.8345f, 0.7793f, 0.7242f, 0.6690f, 0.6138f,
        0.5587f, 0.5035f, 0.4483f, 0.3932f, 0.3380f, 0.2828f, 0.2277f, 0.1725f, 0.1173f, 0.0622f,
        0.0070f, 0.0566f, 0.1063f, 0.1559f, 0.2056f, 0.2552f, 0.3049f, 0.3545f, 0.4042f, 0.4538f,
        0.5035f, 0.5531f, 0.6028f, 0.6524f, 0.7021f, 0.7517f, 0.8014f, 0.8510f, 0.9007f, 0.9503f,
        1.0000f
    },
};
static const float kSilverSX[3][COIN_ART_COIN_FRAMES] = {
    {  /* glow / black / face 之一 */
        1.0000f, 1.0000f, 1.0000f, 0.9667f, 0.9333f, 0.9000f, 0.8667f, 0.8333f, 0.8000f, 0.7667f,
        0.7333f, 0.7000f, 0.6667f, 0.6333f, 0.6000f, 0.5667f, 0.5333f, 0.5000f, 0.4667f, 0.4333f,
        0.4000f, 0.4300f, 0.4600f, 0.4900f, 0.5200f, 0.5500f, 0.5800f, 0.6100f, 0.6400f, 0.6700f,
        0.7000f, 0.7300f, 0.7600f, 0.7900f, 0.8200f, 0.8500f, 0.8800f, 0.9100f, 0.9400f, 0.9700f,
        1.0000f
    },
    {  /* glow / black / face 之一 */
        1.0000f, 1.0000f, 1.0000f, 0.9650f, 0.9299f, 0.8949f, 0.8598f, 0.8248f, 0.7897f, 0.7547f,
        0.7196f, 0.6846f, 0.6496f, 0.5885f, 0.5274f, 0.4663f, 0.4052f, 0.3441f, 0.2831f, 0.2220f,
        0.1609f, 0.1815f, 0.2021f, 0.2464f, 0.2908f, 0.3351f, 0.3794f, 0.4237f, 0.4681f, 0.5124f,
        0.5567f, 0.6010f, 0.6454f, 0.6897f, 0.7340f, 0.7784f, 0.8227f, 0.8670f, 0.9113f, 0.9557f,
        1.0000f
    },
    {  /* glow / black / face 之一 */
        1.0000f, 1.0000f, 1.0000f, 0.9448f, 0.8897f, 0.8345f, 0.7793f, 0.7242f, 0.6690f, 0.6138f,
        0.5587f, 0.5035f, 0.4483f, 0.3932f, 0.3380f, 0.2828f, 0.2277f, 0.1725f, 0.1173f, 0.0622f,
        0.0070f, 0.0567f, 0.1063f, 0.1560f, 0.2056f, 0.2553f, 0.3049f, 0.3546f, 0.4042f, 0.4539f,
        0.5035f, 0.5532f, 0.6028f, 0.6525f, 0.7021f, 0.7518f, 0.8014f, 0.8511f, 0.9007f, 0.9504f,
        1.0000f
    },
};
static const unsigned char kShineA[COIN_ART_DIAMOND_FRAMES][COIN_ART_SHINE_FRAMES] = {
    {255,  0,  0,  0,  0},  /* f000 */
    {255,  0,  0,  0,  0},  /* f001 */
    {255,  0,  0,  0,  0},  /* f002 */
    {255,  0,  0,  0,  0},  /* f003 */
    {255,255,  0,  0,  0},  /* f004 */
    {255,255,  0,  0,  0},  /* f005 */
    {255,255,  0,  0,  0},  /* f006 */
    {213,255,  0,  0,  0},  /* f007 */
    {170,255,255,  0,  0},  /* f008 */
    {128,255,255,  0,  0},  /* f009 */
    { 85,255,255,  0,  0},  /* f010 */
    { 43,213,255,  0,  0},  /* f011 */
    {  0,170,255,255,  0},  /* f012 */
    {  0,128,255,255,  0},  /* f013 */
    {  0, 85,255,255,  0},  /* f014 */
    {  0, 43,213,255,  0},  /* f015 */
    {  0,  0,170,255,255},  /* f016 */
    {  0,  0,128,255,255},  /* f017 */
    {  0,  0, 85,255,255},  /* f018 */
    {  0,  0, 43,213,255},  /* f019 */
    {  0,  0,  0,170,255},  /* f020 */
    {  0,  0,  0,128,255},  /* f021 */
    {  0,  0,  0, 85,255},  /* f022 */
    {  0,  0,  0, 43,213},  /* f023 */
    {  0,  0,  0,  0,170},  /* f024 */
    {  0,  0,  0,  0,128},  /* f025 */
    {  0,  0,  0,  0, 85},  /* f026 */
    {  0,  0,  0,  0, 43},  /* f027 */
    {  0,  0,  0,  0,  0},  /* f028 */
    {  0,  0,  0,  0,  0},  /* f029 */
    {  0,  0,  0,  0,  0},  /* f030 */
    {  0,  0,  0,  0,  0},  /* f031 */
    {  0,  0,  0,  0,  0},  /* f032 */
    {  0,  0,  0,  0,  0},  /* f033 */
    {  0,  0,  0,  0,  0},  /* f034 */
    {  0,  0,  0,  0,  0},  /* f035 */
    {  0,  0,  0,  0,  0},  /* f036 */
    {  0,  0,  0,  0,  0},  /* f037 */
    {  0,  0,  0,  0,  0},  /* f038 */
    {  0,  0,  0,  0,  0},  /* f039 */
    {  0,  0,  0,  0,  0},  /* f040 */
    {  0,  0,  0,  0,  0},  /* f041 */
    {  0,  0,  0,  0,  0},  /* f042 */
    {  0,  0,  0,  0,  0},  /* f043 */
    {  0,  0,  0,  0,  0},  /* f044 */
    {  0,  0,  0,  0,  0},  /* f045 */
    {  0,  0,  0,  0,  0},  /* f046 */
    {  0,  0,  0,  0,  0},  /* f047 */
    {  0,  0,  0,  0,  0},  /* f048 */
    {  0,  0,  0,  0,  0},  /* f049 */
    {  0,  0,  0,  0,  0},  /* f050 */
    {  0,  0,  0,  0,  0},  /* f051 */
    {  0,  0,  0,  0,  0},  /* f052 */
    {  0,  0,  0,  0,  0},  /* f053 */
    {  0,  0,  0,  0,  0},  /* f054 */
    {  0,  0,  0,  0,  0},  /* f055 */
    {  0,  0,  0,  0,  0},  /* f056 */
    {  0,  0,  0,  0,  0},  /* f057 */
    {  0,  0,  0,  0,  0},  /* f058 */
    {  0,  0,  0,  0,  0},  /* f059 */
    {  0,  0,  0,  0,  0},  /* f060 */
    {  0,  0,  0,  0,  0},  /* f061 */
    {  0,  0,  0,  0,  0},  /* f062 */
    {  0,  0,  0,  0,  0},  /* f063 */
    {  0,  0,  0,  0,  0},  /* f064 */
    {  0,  0,  0,  0,  0},  /* f065 */
    {  0,  0,  0,  0,  0},  /* f066 */
    {  0,  0,  0,  0,  0},  /* f067 */
    {  0,  0,  0,  0,  0},  /* f068 */
    {  0,  0,  0,  0,  0},  /* f069 */
    {  0,  0,  0,  0,  0},  /* f070 */
    {  0,  0,  0,  0,  0},  /* f071 */
    {  0,  0,  0,  0,  0},  /* f072 */
    {  0,  0,  0,  0,  0},  /* f073 */
    {  0,  0,  0,  0,  0},  /* f074 */
    {  0,  0,  0,  0,  0},  /* f075 */
    {  0,  0,  0,  0,  0},  /* f076 */
    {  0,  0,  0,  0,  0},  /* f077 */
    {  0,  0,  0,  0,  0},  /* f078 */
    {  0,  0,  0,  0,  0},  /* f079 */
    {  0,  0,  0,  0,  0},  /* f080 */
    {  0,  0,  0,  0,  0},  /* f081 */
    {  0,  0,  0,  0,  0},  /* f082 */
    {  0,  0,  0,  0,  0},  /* f083 */
    {  0,  0,  0,  0,  0},  /* f084 */
    {  0,  0,  0,  0,  0},  /* f085 */
    {  0,  0,  0,  0,  0},  /* f086 */
    {  0,  0,  0,  0,  0},  /* f087 */
    {  0,  0,  0,  0,  0},  /* f088 */
    {  0,  0,  0,  0,  0},  /* f089 */
    {  0,  0,  0,  0,  0},  /* f090 */
    {  0,  0,  0,  0,  0},  /* f091 */
    {  0,  0,  0,  0,  0},  /* f092 */
    {  0,  0,  0,  0,  0},  /* f093 */
    {  0,  0,  0,  0,  0},  /* f094 */
    {  0,  0,  0,  0,  0},  /* f095 */
    {  0,  0,  0,  0,  0},  /* f096 */
    {  0,  0,  0,  0,  0},  /* f097 */
    {  0,  0,  0,  0,  0},  /* f098 */
    {  0,  0,  0,  0,  0},  /* f099 */
    {  0,  0,  0,  0,  0},  /* f100 */
    {  0,  0,  0,  0,  0},  /* f101 */
    {  0,  0,  0,  0,  0},  /* f102 */
};

static vita2d_texture *s_tex[CT_COUNT];
static int s_load_attempted;
static double s_anim_time;

static void coin_art_load(void) {
    if (s_load_attempted) return;
    s_load_attempted = 1;
    for (int i = 0; i < CT_COUNT; i++)
        s_tex[i] = asset_load_png(kPaths[i]);
}

int coin_art_ready(void) {
    coin_art_load();
    return s_tex[CT_GOLD_FACE] && s_tex[CT_SILVER_FACE] && s_tex[CT_DIAMOND];
}

void coin_art_advance(float dt) {
    if (dt <= 0.0f) return;
    s_anim_time += (double)dt;
    /* 一小时回绕，避免长时间挂机后 float 秒值丢失帧精度。 */
    if (s_anim_time > 3600.0) s_anim_time -= 3600.0;
}

float coin_art_time(void) { return (float)s_anim_time; }

static int coin_art_frame(float phase, int total) {
    long n = (long)(phase * COIN_ART_ANIM_FPS);
    if (n < 0) n = -n;
    return (int)(n % total);
}

int coin_art_diamond_frame(float phase) {
    return coin_art_frame(phase, COIN_ART_DIAMOND_FRAMES);
}

int coin_art_shine_alpha(int frame, int layer) {
    if (frame < 0) frame = 0;
    if (frame >= COIN_ART_DIAMOND_FRAMES) frame = COIN_ART_DIAMOND_FRAMES - 1;
    if (layer < 0 || layer >= COIN_ART_SHINE_FRAMES) return 0;
    return (int)kShineA[frame][layer];
}

static unsigned int coin_art_color(float alpha) {
    int a = (int)(alpha * 255.0f + 0.5f);
    if (a < 0) a = 0;
    if (a > 255) a = 255;
    return RGBA8(255, 255, 255, a);
}

/* v235：辉光的轻微闪烁乘子（0.88~1.00）。
 * 用全局单调时钟 s_anim_time，所以金币、银币、钻石、巧克力、礼盒在同一
 * 瞬间取到的是同一条亮度曲线，整片场地看起来是"环境光在动"，不是每件
 * 东西各闪各的。两个频率不通约（1.6 : 4.3），肉眼数不出周期。 */
static float coin_art_glow_flicker(void) {
    float t = (float)s_anim_time;
    float a = 0.5f + 0.5f * sinf(t * 6.2831853f * 1.6f);
    float b = 0.5f + 0.5f * sinf(t * 6.2831853f * 4.3f + 1.7f);
    float m = a * 0.65f + b * 0.35f;
    return 1.0f - COIN_ART_GLOW_FLICKER_AMP * (1.0f - m);
}

/* 把一整张分件贴图按 scale 等比缩放、居中画到 (cx,cy)。
 * sx 是原作变换矩阵的横向缩放（1.0=正常，0=压成竖线＝币的侧边）；
 * tint 只带 alpha，不染色（原作分件本身已上色）。 */
static void coin_art_layer(int id, float cx, float cy, float scale, float sx,
                           unsigned int color) {
    vita2d_texture *t = s_tex[id];
    if (!t || sx <= 0.0f) return;
    float w = (float)vita2d_texture_get_width(t);
    float h = (float)vita2d_texture_get_height(t);
    vita2d_draw_texture_tint_part_scale(t,
        cx - w * scale * sx * 0.5f, cy - h * scale * 0.5f,
        0.0f, 0.0f, w, h, scale * sx, scale, color);
}

/* v228d：硬币绕竖轴转一整圈，厚度只可能出现在靠近观察者的一侧。
 * 前半圈（f0..f20，币面从满宽压到最窄）是右侧转过来 → 只画中心以右（+1）；
 * 后半圈（f20..f40）那一面已经转过去了 → 只画中心以左（-1）。
 * 两边都画会在币面上糊出一整片暗色，看着像币被压扁而不是转过去。 */
static int coin_art_near_half(int f) {
    return (f <= COIN_ART_COIN_FRAMES / 2) ? 1 : -1;
}

/* v228e：各分件的不透明边界（量自 PNG 的 alpha 通道，连续像素坐标）：
 *   coin_gold_dollar.png   45x45  墨迹画满            x[0..45]  y[0..45]
 *   coin_black_gold.png    43x40  墨迹 x[2..43] y[0..40]（左侧 2px 透明）
 *   coin_silver_dollar.png 43x40  墨迹 x[2..43] y[0..40]
 *   coin_black.png         43x40  墨迹 x[2..43] y[0..40]
 * 暗面画布比金币面窄 2px、矮 5px，所以它的目标尺寸不能按自己的画布算，
 * 一律取币面墨迹的宽高；源区域也只取墨迹那一段（避开 2px 透明边）。 */
typedef struct { float x0, y0, x1, y1; } CoinInk;
static const CoinInk kInkGoldFace   = { 0.0f, 0.0f, 45.0f, 45.0f };
static const CoinInk kInkGoldBack   = { 2.0f, 0.0f, 43.0f, 40.0f };
static const CoinInk kInkSilverFace = { 2.0f, 0.0f, 43.0f, 40.0f };
static const CoinInk kInkSilverBack = { 2.0f, 0.0f, 43.0f, 40.0f };

/* v228d：暗面层（硬币的厚度）。取贴图的半边来画，右半从币心向右、
 * 左半从币心向左，正好贴住币面的那一侧边缘。
 * v228e：尺寸全部对齐币面 —— 高 = 币面墨迹高 * scale（金币 45、银币 40），
 * 半宽 = 币面墨迹宽的一半 * scale * sx；源区域取暗面墨迹的对应半边，
 * 因此暗面的外缘与币面外缘严格同高、同宽，不再有 2.5px 的上下缝。
 * half > 0 取右半边，< 0 取左半边；sx <= 0 时整层不画。 */
static void coin_art_back(int id, const CoinInk *bi, const CoinInk *fi,
                          float cx, float cy, float scale, float sx, int half,
                          unsigned int color) {
    vita2d_texture *t = s_tex[id];
    if (!t || sx <= 0.0f) return;
    float face_h = (fi->y1 - fi->y0) * scale;
    float dst_w = (fi->x1 - fi->x0) * 0.5f * scale * sx;
    float src_h = bi->y1 - bi->y0;
    /* 按墨迹中心分半，不按画布中心 —— 素材墨迹整体右移了 1px */
    float src_cx = (bi->x0 + bi->x1) * 0.5f;
    float src_x = (half > 0) ? src_cx : bi->x0;
    float src_w = (half > 0) ? (bi->x1 - src_cx) : (src_cx - bi->x0);
    if (face_h <= 0.0f || dst_w <= 0.0f || src_h <= 0.0f || src_w <= 0.0f) return;
    float x = (half > 0) ? cx : cx - dst_w;
    vita2d_draw_texture_tint_part_scale(t, x, cy - face_h * 0.5f,
                                        src_x, bi->y0, src_w, src_h,
                                        dst_w / src_w, face_h / src_h, color);
}

/* v228：硬币翻到接近侧视时补的那条厚度。
 * coin_gold2 / coin_silver2 是 4x41 的竖直断面（素材包 manifest 里叫
 * *_spin），宽度就是硬币的厚度本身。
 * v228b：币面横向缩到 COIN_ART_SPIN_SX 以下时，辉光 / 暗面 / 币面三层
 * 都不画了（暗面 f20 仍有 0.226*45≈10px，留着会像"币还没侧过去"）——
 * 这几帧整枚币只剩这条边：宽度恒为素材原宽 4px * scale。
 * v228c：纵向高度改成跟币面一样高（face 贴图高 * scale）。素材
 * coin_gold2 是 4x41，而金币面 coin_gold_dollar 是 45x45 —— 照原高画
 * 会比币矮 4px，上下各留一条缝，看着像"币下面叠了块小黄片"。
 * 颜色用整枚币的 alpha，不做淡入，否则进阈值的第一帧会反而看不见币。
 * 返回 1 = 断面已画；0 = 素材缺失，调用方退回画完整三层。 */
static int coin_art_spin(int id, int face_id, float cx, float cy, float scale,
                         unsigned int color) {
    vita2d_texture *t = s_tex[id];
    vita2d_texture *face = s_tex[face_id];
    if (!t || !face) return 0;
    float w = (float)vita2d_texture_get_width(t);
    float h = (float)vita2d_texture_get_height(t);
    float th = (float)vita2d_texture_get_height(face) * scale;
    if (w <= 0.0f || h <= 0.0f || th <= 0.0f) return 0;
    float dw = w * scale;
    /* 纵向单独缩放撑到币面高，横向仍用 scale，所以断面不会被拉宽。 */
    float sy = th / h;
    vita2d_draw_texture_tint_part_scale(t,
        cx - dw * 0.5f, cy - th * 0.5f,
        0.0f, 0.0f, w, h, scale, sy, color);
    return 1;
}

int coin_art_glow(float cx, float cy, float diameter_px, float alpha) {
    coin_art_load();
    vita2d_texture *t = s_tex[CT_GLOW];
    if (!t || diameter_px <= 0.0f || alpha <= 0.0f) return 0;
    float w = (float)vita2d_texture_get_width(t);
    float h = (float)vita2d_texture_get_height(t);
    if (w <= 0.0f || h <= 0.0f) return 0;
    /* 按最长边归一：CoinGlow 是 80x80 正方形，给非方形的图标画也不会变形。 */
    float k = diameter_px / (w > h ? w : h);
    /* v235：叠一层轻微闪烁（见 coin_art_glow_flicker）。挂在 alpha 上，
     * 两层一起呼吸，不会出现"外圈在闪、内圈不动"的割裂感。 */
    float a = alpha * coin_art_glow_flicker();
    /* v234：画两层。CoinGlow.png 满 alpha 只有 125，单层叠在亮绿草坪上
     * 几乎看不出来（实测物外 30px 处只提亮约 10%）；两层把外圈 alpha
     * 累积到 1-(1-a)^2，才是肉眼能认出「地上一件会发光的东西」的程度。
     * 金币/银币的原作单层已由 coin_art_draw 单独加强，不受这里影响。 */
    for (int i = 0; i < 2; i++) {
        vita2d_draw_texture_tint_part_scale(t,
            cx - w * k * 0.5f, cy - h * k * 0.5f,
            0.0f, 0.0f, w, h, k, k, coin_art_color(a));
    }
    return 1;
}

int coin_art_draw(int kind, float cx, float cy, float scale, float alpha, float phase) {
    coin_art_load();
    if (scale <= 0.0f || alpha <= 0.0f) return 0;
    unsigned int col = coin_art_color(alpha);
    /* v228：辉光不再打 55% 折扣 —— 原作 self_modulate 是纯白 1.0，
     * CoinGlow.png 本身满 alpha 只有 125，再打折就只剩 69，肉眼几乎看不见。
     * v235：外圈 alpha 再叠轻微闪烁；另加一层 0.82 倍内圈，让辉光贴住币面
     * （用户「金币的辉光再稍微明显一点点」）。 */
    float fl = coin_art_glow_flicker();
    unsigned int glow    = coin_art_color(alpha * fl);
    unsigned int glow_in = coin_art_color(alpha * fl * COIN_ART_GLOW_INNER_ALPHA);
    int f;

    switch (kind) {
    case COIN_ART_GOLD: {
        if (!s_tex[CT_GOLD_FACE]) return 0;
        f = coin_art_frame(phase, COIN_ART_COIN_FRAMES);
        /* v228b：币面缩到 0.18 以下，整枚币只剩一条竖直断面 */
        if (kGoldSX[2][f] < COIN_ART_SPIN_SX &&
            coin_art_spin(CT_GOLD_SPIN, CT_GOLD_FACE, cx, cy, scale, col)) return 1;
        coin_art_layer(CT_GLOW,      cx, cy, scale * COIN_ART_GLOW_SCALE,
                       kGoldSX[0][f], glow);
        coin_art_layer(CT_GLOW,      cx, cy,
                       scale * COIN_ART_GLOW_SCALE * COIN_ART_GLOW_INNER_SCALE,
                       kGoldSX[0][f], glow_in);
        coin_art_back(CT_GOLD_BACK, &kInkGoldBack, &kInkGoldFace, cx, cy, scale,
                      kGoldSX[1][f], coin_art_near_half(f), col);
        coin_art_layer(CT_GOLD_FACE, cx, cy, scale, kGoldSX[2][f], col);
        return 1;
    }
    case COIN_ART_SILVER: {
        if (!s_tex[CT_SILVER_FACE]) return 0;
        f = coin_art_frame(phase, COIN_ART_COIN_FRAMES);
        if (kSilverSX[2][f] < COIN_ART_SPIN_SX &&
            coin_art_spin(CT_SILVER_SPIN, CT_SILVER_FACE, cx, cy, scale, col)) return 1;
        coin_art_layer(CT_GLOW,        cx, cy, scale * COIN_ART_GLOW_SCALE,
                       kSilverSX[0][f], glow);
        coin_art_layer(CT_GLOW,        cx, cy,
                       scale * COIN_ART_GLOW_SCALE * COIN_ART_GLOW_INNER_SCALE,
                       kSilverSX[0][f], glow_in);
        coin_art_back(CT_SILVER_BACK, &kInkSilverBack, &kInkSilverFace, cx, cy,
                      scale, kSilverSX[1][f], coin_art_near_half(f), col);
        coin_art_layer(CT_SILVER_FACE, cx, cy, scale, kSilverSX[2][f], col);
        return 1;
    }
    case COIN_ART_DIAMOND:
        if (!s_tex[CT_DIAMOND]) return 0;
        /* v234：钻石补一圈常亮底光（2.3 倍贴图宽）+ 慢呼吸。
         * 原来的 shine1..5 是"闪一下就没"的粒子层，帧表 f28 之后全 0，
         * 场上干站着的钻石看起来和静态贴图一样，没有掉落物的存在感。 */
        {
            float breathe = 1.0f - COIN_ART_DIAMOND_PULSE
                          + COIN_ART_DIAMOND_PULSE
                            * (0.5f + 0.5f * sinf(phase * 2.0f * 3.14159265f * 0.9f));
            float gd = (float)vita2d_texture_get_width(s_tex[CT_DIAMOND])
                       * scale * COIN_ART_DIAMOND_GLOW;
            /* 外层（2 层）+ 内圈再补一层，钻石的光晕比巧克力/礼盒更实，
             * 但内圈尺寸小一档，不会糊成一团白光。 */
            coin_art_glow(cx, cy, gd, alpha * breathe);
            coin_art_glow(cx, cy, gd * 0.72f, alpha * breathe * 0.55f);
        }
        coin_art_layer(CT_DIAMOND, cx, cy, scale, 1.0f, col);
        f = coin_art_diamond_frame(phase);
        for (int i = 0; i < COIN_ART_SHINE_FRAMES; i++) {
            int a = (int)kShineA[f][i];
            if (a <= 0) continue;
            coin_art_layer(CT_SHINE1 + i, cx, cy, scale, 1.0f,
                           coin_art_color(alpha * (float)a / 255.0f));
        }
        return 1;
    default:
        /* 未知 kind 按金币处理，避免掉出一枚空白币。 */
        if (!s_tex[CT_GOLD_FACE]) return 0;
        f = coin_art_frame(phase, COIN_ART_COIN_FRAMES);
        if (kGoldSX[2][f] < COIN_ART_SPIN_SX &&
            coin_art_spin(CT_GOLD_SPIN, CT_GOLD_FACE, cx, cy, scale, col)) return 1;
        coin_art_layer(CT_GLOW,      cx, cy, scale * COIN_ART_GLOW_SCALE,
                       kGoldSX[0][f], glow);
        coin_art_layer(CT_GLOW,      cx, cy,
                       scale * COIN_ART_GLOW_SCALE * COIN_ART_GLOW_INNER_SCALE,
                       kGoldSX[0][f], glow_in);
        coin_art_back(CT_GOLD_BACK, &kInkGoldBack, &kInkGoldFace, cx, cy, scale,
                      kGoldSX[1][f], coin_art_near_half(f), col);
        coin_art_layer(CT_GOLD_FACE, cx, cy, scale, kGoldSX[2][f], col);
        return 1;
    }
}
