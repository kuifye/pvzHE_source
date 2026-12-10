/* battle_melon_splat.h —— 西瓜（含冰瓜 / 黄金西瓜）碎裂粒子的常量与纯几何
 * （v103，只依赖标准 C + math，可以被宿主探针单独编译）
 *
 * 原作依据
 * --------
 * `Asset/Config/Projectile/Melon/MelonDefault.tres`：
 *     splatScene = res://Prefab/Particles/Splats/MelonpultSplats/MelonpultSplats.tscn
 *     splatAudio = "MelonImpact"
 *
 * `Prefab/Particles/Splats/MelonpultSplats/MelonpultSplats.tscn` 是这个碎裂的
 * 全部参数（GPUParticles2D，脚本 GPUParticles2DOnece 播一次就自毁）：
 *
 *   amount          = 12          一次 12 颗碎块
 *   lifetime        = 0.3         存活 0.3 秒
 *   one_shot        = true
 *   explosiveness   = 1.0         全部在 t=0 同时发射（不是分批喷）
 *   local_coords    = true        粒子留在发射点坐标系里（**不跟着子弹飞**）
 *   CanvasItemMaterial:
 *     particles_animation    = true
 *     particles_anim_h_frames = 9  纹理横排 9 格，每格 37x37
 *     particles_anim_v_frames = 1
 *     particles_anim_loop     = false
 *   ParticleProcessMaterial:
 *     emission_shape        = SPHERE, emission_sphere_radius = 20
 *     spread                = 180  （全向，不是只往两边）
 *     initial_velocity      = 148.44（min == max，恒定速度）
 *     gravity               = (0, 490, 0)
 *     scale_curve           = (0,1)(1,1)         碎块**全程不缩放**
 *     alpha_curve           = (0,1)(0.502,1)(1,0) 前半程全不透明，后半程线性淡出
 *     anim_offset_max       = 1.0                每颗随机取 9 帧之一
 *
 * 冰瓜 `WinterMelonSplats.tscn` 完全同参（amount=12）；黄金西瓜
 * `GoldMelonpultSplats.tscn` 只把 amount 改成 4，其余相同。
 *
 * v101 及以前的移植是「5 颗 × scale 0.65→0.33 × 固定的左右对称位移」：
 * 碎块只有原作的 1/3 大、方向只有水平两个、而且越飞越小，看起来是一小撮
 * 绿点往地上掉 —— 用户 2026-11-06 报「西瓜似乎缺少碎裂特效」就是这个。
 */
#ifndef BATTLE_MELON_SPLAT_H
#define BATTLE_MELON_SPLAT_H

#include <math.h>
#include <stdint.h>

/* 存活时间：tres 的 lifetime。projectile_impact() 要拿它当 ImpactVisual.life，
 * 否则会按默认 0.45 秒播放，粒子在 0.3 秒后就该消失却还在飘。 */
#define MELON_SPLAT_SEC        0.3f

/* 纹理横排 9 帧（334x37 的贴图，每格 37.1x37）。 */
#define MELON_SPLAT_FRAMES     9
#define MELON_SPLAT_ART_W      37.1f
#define MELON_SPLAT_ART_H      37.0f

/* 碎块数量：西瓜/冰瓜 12，黄金西瓜 4。 */
#define MELON_SPLAT_COUNT      12
#define MELON_SPLAT_COUNT_GOLD 4

/* 粒子参数（原像素单位；绘制时由调用方 S() 换成屏幕像素）。 */
#define MELON_SPLAT_SPEED      148.44f
#define MELON_SPLAT_GRAVITY    490.0f
#define MELON_SPLAT_RADIUS     20.0f

/* alpha_curve 的拐点：0 -> 1 保持满不透明，1 -> 0 线性淡出。 */
#define MELON_SPLAT_ALPHA_KNEE 0.502f

/* 确定性伪随机。
 *
 * 粒子方向/帧号必须在**同一颗粒子的整个生命周期内保持不变**，而绘制是每帧
 * 从 age 重算的（没有粒子对象）。所以不能用 rand()，也不适合像冰豌豆那样
 * 用整齐的黄金角 —— 原作是随机分布，整齐的放射状一眼就看得出是程序画的。
 * 用整数 hash 把「第 j 颗」映射成固定的一组随机量，每帧结果一致。 */
static inline unsigned int melon_splat_hash(unsigned int x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

static inline unsigned int melon_splat_seed(int j) {
    return melon_splat_hash((unsigned int)j * 2654435761U + 0x9e3779b9U);
}

/* 每颗碎块的动画帧（0..8）。原作 anim_offset_max = 1.0，即随机起始帧；
 * 碎片图 9 格是从大到小的 9 种形状，随机取一帧就等于「大小形状各异」。 */
static inline int melon_splat_frame(int j) {
    return (int)((melon_splat_seed(j) >> 8) % (unsigned int)MELON_SPLAT_FRAMES);
}

/* 碎块位移（**世界单位**，调用方自己 S() 转屏幕）。
 *
 * 发射点在半径 20 的球内随机，方向全向、速度恒定 148.44，之后只受重力。
 * 球内随机起点与初速同向相加 —— 半径 20 相对 0.3 秒的行程（44.5）很小，
 * 合起来与「先随机位置、再沿随机方向飞出」在视觉上不可分辨。
 *
 * 方向用「12 等分铺底 + hash 抖动 ±0.12 弧度」而不是纯 hash：
 * 纯随机时 12 颗里出现两片几乎同向是常事（实测最近夹角只有 0.012 弧度），
 * 两片叠在一起就是一个色块，看不出是「碎块飞散」。等分保证铺满一整圈，
 * 抖动幅度小于半个间隔，既不会露出机械的放射状，也不会叠成一片。 */
static inline void melon_splat_offset(int j, float age, float *dx, float *dy) {
    unsigned int h = melon_splat_seed(j);
    float jitter = ((float)(h & 0xFFFFU) / 65536.0f - 0.5f) * 0.24f;
    float ang = (float)j * (6.2831853f / (float)MELON_SPLAT_COUNT) + jitter;
    float rr  = sqrtf((float)((h >> 16) & 0xFFFFU) / 65536.0f) * MELON_SPLAT_RADIUS;
    float dist = rr + MELON_SPLAT_SPEED * (age < 0.0f ? 0.0f : age);
    if (dx) *dx = cosf(ang) * dist;
    if (dy) *dy = sinf(ang) * dist + 0.5f * MELON_SPLAT_GRAVITY * age * age;
}

/* alpha_curve (0,1)(0.502,1)(1,0) 的整数值（0..255）。 */
static inline int melon_splat_alpha(float age) {
    float t = age / MELON_SPLAT_SEC;
    if (t <= 0.0f) return 255;
    if (t >= 1.0f) return 0;
    if (t <= MELON_SPLAT_ALPHA_KNEE) return 255;
    return (int)(255.0f * (1.0f - t) / (1.0f - MELON_SPLAT_ALPHA_KNEE) + 0.5f);
}

/* 碎块数量：黄金西瓜只炸 4 颗。 */
static inline int melon_splat_count(int gold) {
    return gold ? MELON_SPLAT_COUNT_GOLD : MELON_SPLAT_COUNT;
}

#endif /* BATTLE_MELON_SPLAT_H */
