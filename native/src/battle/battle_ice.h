/* battle_ice.h —— 冷冻特效的常量与纯几何（v95，仅依赖标准 C + math）
 *
 * 原作依据
 * --------
 * 1) 冰减速 `TowerDefenseCharacterBuffIceSpeedDown.cs`
 *      time = 15.0；Step() 里 `character.timeScale *= 0.5`
 *      FrameMeshColorMultiplier => ICE_SPEED_DOWN_COLOR = Color(0.2, 0.35, 1, 1)
 *    —— 命中后僵尸**整帧染冰蓝**并半速，持续 15 秒，Refresh 只回满不叠加。
 *    旧移植（v94 及以前）：只把血条染蓝（battle_render.c 的 bcol），
 *    僵尸本体毫无变化 —— 用户 2026-11-06「冷冻特效也检查一下」正是这个。
 *
 * 2) 完全冻结 `TowerDefenseCharacterBuffFrozen.cs`
 *      time = 8.0（IceBall.tres 覆盖成 3.0）；Step() 里 `timeScale *= 0`
 *      Enter() -> ShowIceTrapVisual()：把 BuffVisualDefinition("Frozen") 的
 *      贴图（Asset/Texture/Character/Effect/Icetrap.png，54x30 的一圈冰柱）
 *      挂到 spriteGroup 上；Exit() 再摘掉并补一个 15 秒 IceSpeedDown。
 *    旧移植：只有 `z->freeze` 计时（站住不动），没有任何冰块视觉。
 *
 * 3) 命中飞溅 `Prefab/Particles/Splats/SnowPeaSplats/SnowPeaSplats.tscn`
 *      主层 amount=4  texture=SnowPeaSplats.png   particles_anim_h_frames=4
 *      副层 amount=6  texture=SnowPeaParticles.png particles_anim_h_frames=3
 *      两层 lifetime=0.3 / one_shot / explosiveness=1.0
 *      材质 `SnowPeaSplats.tres`：spread=180（全向）、initial_velocity=148.44、
 *      gravity=(0,98,0)、scale_curve 1 -> 0（线性缩小）、anim_offset_max=1
 *    —— 四片碎雪从命中点**向四周**炸开、边飞边缩、0.3 秒消失，每片播 4 帧。
 *    旧移植：`kind 5..9` 把 4 帧**同时**铺在命中点两侧（横向 ±13 / 纵向 ±14），
 *    既不旋转也不缩到 0，看起来是一团定格的白色贴片，方向感和「雪炸开」都不对。
 *
 * 本文件只放常量与纯函数，host probe（tools/host_probe/probe_ice_fx.c）
 * 直接 include 就能复算落位，不必拖进 vita2d。
 */
#ifndef BATTLE_ICE_H
#define BATTLE_ICE_H

#include <math.h>

/* ---------------- 整帧乘色 ---------------- */

/* IceSpeedDown 的 FrameMeshColorMultiplier = (0.2, 0.35, 1.0, 1)。
 * 直接照搬会把烘焙 PNG 压成蓝紫剪影（红通道只剩 20%，同 v94 红热的坑）：
 * work/ice_fx_preview.png 第一版就是「几乎全黑的深蓝僵尸」，人形都看不清。
 * 原作之所以显得浅蓝，是因为美术帧上还叠了一层半透明白霜，纯乘色复现不了，
 * 所以这里把红/绿抬到 0.55/0.68 —— 保住明暗，观感仍是「冻住的青蓝色」。 */
#define ICE_TINT_R 0.55f
#define ICE_TINT_G 0.68f
#define ICE_TINT_B 1.00f

/* Frozen 在冰蓝之上再提亮 —— 原作是同一套乘色，但完全冻结时还套了冰壳，
 * 画面上明显更白。这里用更接近霜的系数，配合冰壳一起读作「冻成冰块」。 */
#define FROZEN_TINT_R 0.80f
#define FROZEN_TINT_G 0.90f
#define FROZEN_TINT_B 1.00f

/* 弱冰冻（v175）：效果是普通冰冻的一半（减速 ×0.75 而非 ×0.5），
 * 整帧乘色比 IceSpeedDown 更淡 —— 在白与冰蓝之间，读作「轻微结霜」。
 * ⚠ v219 起渲染不再引用 ICE_TINT_* / WEAK_ICE_TINT_*（改用下面的
 * COLD_MULT_*）。保留定义是为了 tools/verify_v95.py 与
 * tools/host_probe/probe_ice_fx.c 里那批历史断言仍然成立。 */
#define WEAK_ICE_TINT_R 0.82f
#define WEAK_ICE_TINT_G 0.90f
#define WEAK_ICE_TINT_B 1.00f

/* ---------------- v219：深寒 / 减速的整帧乘色（用户 2026-11-11）--------
 * 需求：弱减速 = 蓝色、透明度 20% 的轻微「正片叠底」；强减速 = 同样蓝色
 * 但透明度 30%，再补一圈极弱的蓝色辉光。植物与僵尸共用这套口径。
 *
 * 「蓝色正片叠底 + 透明度 a」在逐通道乘色里能精确表达，不需要真开 shader：
 *     out = base*(1-a) + (base*blue)*a
 *         = (base.r*(1-a), base.g*(1-a), base.b*1.0)
 * 也就是 R/G 各乘 (1-a)、B 通道原样保留。vita2d 的 tint 本来就是逐通道乘法，
 * 所以弱 = (0.80,0.80,1.00)、强 = (0.70,0.70,1.00)，见
 * battle_render.c::cold_mult_tint()。
 *
 * ⚠ 强弱按**玩法倍率**对齐，别按「哪个更常见」猜：
 *   弱减速 = 速度 ×0.75 -> 植物 Plant::cold_weak_t / 僵尸 Zombie::weak_freeze
 *   强减速 = 速度 ×0.50 -> 植物 Plant::cold_t      / 僵尸 Zombie::slow
 *   完全冻结（×0）不是减速，仍走 FROZEN_TINT + 冰壳，不受这两个常量影响。 */
#define COLD_MULT_WEAK    0.20f
#define COLD_MULT_STRONG  0.30f

/* 强减速的蓝色辉光：加法混合的轮廓光强度（0..255）与副本放大比。
 * 「极弱」—— 只有 0.14x，且只从 silhouette 外缘渗出一两像素。 */
#define COLD_GLOW_LEVEL   36.0f
#define COLD_GLOW_SCALE   1.14f

/* ---------------- 命中碎雪 ---------------- */

/* 两层粒子共用的存活时间（原作 lifetime = 0.3）。 */
#define ICE_SPLAT_SEC        0.3f

/* 主层：4 片碎雪，初速 148.44 原像素/秒，全向，重力 98 原像素/秒²。 */
#define ICE_SPLAT_COUNT      4
#define ICE_SPLAT_SPEED      148.44f
#define ICE_SPLAT_GRAVITY    98.0f

/* 起始相位：让 4 片呈「十字偏一点」散开，避免正上/正下被僵尸身体挡住。 */
#define ICE_SPLAT_BASE_ANGLE 0.7f

/* 副层：6 颗小雪点（SnowPeaParticles.png，3 帧 11x11），速度略高、无重力感。 */
#define ICE_DOT_COUNT        6
#define ICE_DOT_SPEED        170.0f

/* 粒子在 0.3 秒里播完整段动画（4 帧 / 3 帧），各粒子按序号错峰。 */
static inline int ice_splat_frame(float age, int j) {
    float t = (age < 0.0f) ? 0.0f : (age / ICE_SPLAT_SEC);
    if (t > 1.0f) t = 1.0f;
    int fr = (int)(t * 4.0f + (float)(j & 3) * 0.25f);
    return fr & 3;
}

static inline int ice_dot_frame(float age, int j) {
    float t = (age < 0.0f) ? 0.0f : (age / ICE_SPLAT_SEC);
    if (t > 1.0f) t = 1.0f;
    int fr = (int)(t * 3.0f + (float)(j % 3) * 0.34f);
    return fr % 3;
}

/* 碎雪的位移（**世界单位**，调用方自己 S() 转屏幕）。
 * 原作粒子是 2D：水平初速 cos、竖直初速 sin + 重力累积。 */
static inline void ice_splat_offset(int j, float age, float *dx, float *dy) {
    float a = ICE_SPLAT_BASE_ANGLE + (float)j * (6.2831853f / (float)ICE_SPLAT_COUNT);
    float v = ICE_SPLAT_SPEED;
    if (dx) *dx = cosf(a) * v * age;
    if (dy) *dy = sinf(a) * v * age + 0.5f * ICE_SPLAT_GRAVITY * age * age;
}

static inline void ice_dot_offset(int j, float age, float *dx, float *dy) {
    float a = 0.35f + (float)j * (6.2831853f / (float)ICE_DOT_COUNT);
    float v = ICE_DOT_SPEED;
    if (dx) *dx = cosf(a) * v * age;
    if (dy) *dy = sinf(a) * v * age + 0.5f * ICE_SPLAT_GRAVITY * age * age;
}

/* scale_curve = 1 -> 0：整段线性收小，最后一帧彻底消失。 */
static inline float ice_splat_scale(float age) {
    float t = (age < 0.0f) ? 0.0f : (age / ICE_SPLAT_SEC);
    if (t > 1.0f) t = 1.0f;
    return 1.0f - t;
}

/* ---------------- 完全冻结的冰壳 ---------------- */

/* Asset/Texture/Character/Effect/Icetrap.png：54x30 的一圈冰柱。
 *
 * v100：尺寸改为**跟随僵尸渲染高**，不再用固定世界高度。
 * 原作 TowerDefenseCharacterBuffFrozen.Enter() -> ShowIceTrapVisual() 是把这张
 * 贴图 AddChild 到 character.spriteGroup 下，由 BuffVisualDefinition 的
 * position/scale 微调；而 spriteGroup 本身带角色体型缩放，所以冰壳天生随
 * 僵尸大小走 —— 小鬼的冰壳小、巨人的冰壳大。
 * v95 的移植写成固定 ICETRAP_WORLD_H=52（宽 ≈ 94 世界单位），普通僵尸
 * (world_h 130) 只有约 40 世界单位的躯干宽，冰壳宽出去一倍多；小鬼
 * (world_h 100) 更是接近 2.3 倍（用户 2026-11-06 反馈「几乎有僵尸的两点三倍宽」）。
 *
 * 定宽比例的依据：烘焙后僵尸的站立不透明宽 ≈ 0.57 × 渲染高
 * （ZombieNormal 的 ZSpr：ref_h 91.3、walk 帧不透明宽中位 52 ⇒ 52/91.3 = 0.57），
 * 所以 ICETRAP_W_COEF 取 0.56 让冰壳正好裹住僵尸、不外扩也不内缩；
 * 高度由贴图 54:30 反算（≈0.31 × 渲染高），落在小腿到膝盖之间，
 * 与原图「一圈矮冰柱」的比例一致。 */
#define ICETRAP_ART_W   54.0f
#define ICETRAP_ART_H   30.0f

/* 冰壳宽 / 僵尸渲染高。0.56 ≈ 僵尸站立不透明宽比，见上方说明。 */
#define ICETRAP_W_COEF  0.56f

/* 极小体型兜底（大头贴/婴儿僵尸的渲染高可能只有十几），避免缩成不可见的点。 */
#define ICETRAP_MIN_W   10.0f

/* 冰壳落位：底边压脚线下方多少（世界单位，按僵尸渲染高的比例给）。 */
#define ICETRAP_SINK_COEF 0.03f

/* 给定僵尸渲染高，算冰壳的世界宽高（保持 54:30）。 */
static inline void ice_trap_size(float zombie_h, float *out_w, float *out_h) {
    float w = zombie_h * ICETRAP_W_COEF;
    if (w < ICETRAP_MIN_W) w = ICETRAP_MIN_W;
    if (out_w) *out_w = w;
    if (out_h) *out_h = w * (ICETRAP_ART_H / ICETRAP_ART_W);
}

#endif /* BATTLE_ICE_H */
