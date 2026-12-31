/* challenge_balance.h —— v245 挑战关整体平衡（运行期覆盖，不碰生成表）
 *
 * 用户 2026-11-12：「把所有挑战关卡的出怪量都减半，波次压缩 1/4，
 * 然后如果一个挑战的植物，需要种在别的植物身上，那就把那个原始的植物
 * 也加到卡池里（比如豌豆大炮需要种在豌豆上，那就把豌豆放进预选池里）」。
 *
 * 口径（醒目，便于一句话改）：
 *   - 「波次压缩 1/4」当年按 **减少 1/4、保留 3/4** 实现；v319（用户
 *     2026-12-04）要求再降一档，现在保留比是 **2/3**（见下方 CHB_KEEP_NUM/DEN
 *     与 v319 注释块）。若要的是「压到只剩 1/4」，把 CHB_KEEP_NUM 改成 1 即可。
 *   - 「出怪量减半」= 每条 spawn.num 向上取半（至少 1 只，避免小关整波空掉），
 *     并同样作用于动态池/事件出怪与墓碑冒僵尸。
 *   - 「需要种在别的植物身上」= plant_behavior.c 的 s_upgrade_base[] /
 *     s_dual_base[] 两张底座表，本文件镜像一份供补卡用（自检脚本会核对
 *     两边一致）。通配 PB_BASE_ANY_PEA 展开成最基础的「豌豆射手」
 *     PlantPeaShooterSingle —— 正是用户举的例子「把豌豆放进预选池里」。
 *
 * 为什么是纯头：工程当前无编译器可验证构建脚本，static inline + 静态缓冲
 * 不需要改 CMakeLists / build.sh（沿用 v228 battle_mount_lift.h 的做法）。
 *
 * 生成表 td_challenge_levels.h / td_challenge_special.h / td_wave_events.h
 * 一个字都不改；波表变换与波号映射在 battle_wave.c，卡池补卡接在
 * scene_pick.c / app.c / conveyor_rules.c / rain_rules.c 的查表入口。
 */
#ifndef CHALLENGE_BALANCE_H
#define CHALLENGE_BALANCE_H

#include <string.h>
#include "rain_rules.h"   /* RainPacketConfig（与本文件同在 gameplay/，相对 include 最稳） */

/* v319（用户 2026-12-04）：「挑战关的波次减少三分之一，出怪量线性压缩，
 * 大波次也对应压缩到对应的映射位置」—— 保留比从 3/4 改成 2/3。
 * 重采样公式 chb_src_wave_of() 本身是等距线性映射（首末波都保留），
 * 所以出怪量随波数同比例下降，旗帜波按 flagWaveInterval 的缩放落到新位置。 */
#define CHB_KEEP_NUM 2
#define CHB_KEEP_DEN 3

/* 挑战关名字统一前缀（CHALLENGE_LEVELS / CHALLENGE_DECKS / 各事件表都用它）。
 * 主线 Level*、小游戏 MiniGames_Level*、生存关卡名都不命中。 */
static inline int chb_is_challenge(const char *name) {
    return name && !strncmp(name, "Challenge_Level", 15);
}

/* 出怪量减半：向上取半、至少 1 只。num=1 保持 1（否则小关会整波空掉）。 */
static inline int chb_halve(int n) {
    return n > 0 ? (n + 1) / 2 : 0;
}

/* v317（用户 2026-12-03）：鬼影魅惑菇挑战 1-6（Challenge_Level_Diamond12_*）
 * 在 v245 的「减半」之上再薄 1/3 —— 即这三关的最终出怪量约为原表的 1/3。
 *
 * 只缩 num（与 chb_halve 同口径），不删条目：num<=1 原样，算完为 0 兜到 1。
 * 副作用是「每种僵尸 1 只」的波次（128 / 130 大量如此）已经减半后无空间再缩，
 * 这两关基本不变 —— 保留种类齐全比再薄一层更重要（同 d3_cut_third 的取舍）。 */
static inline int chb_d12_thin(const char *name, int n) {
    if (!name || strncmp(name, "Challenge_Level_Diamond12_", 26)) return n;
    if (n <= 1) return n;
    int v = n * 2 / 3;
    return v < 1 ? 1 : v;
}

/* 压缩后波数 = ceil(n * KEEP_NUM / KEEP_DEN)，至少 2、不超过 n。
 * n 很小（2~3 波）时可能与 n 相等 —— 此时只减半不压波，仍走同一条路径。 */
/* v319（用户 2026-12-04）：「挑战关的整体难度再下降四分之一」，
 * 另外「全息卡牌投影挑战二（Challenge_Level_Diamond7_2）出怪量减一半」。
 * 接在 v245 减半 / v317 d12 再薄 1/3 之后，三条出怪路径共用。
 * 只缩 num，不删条目；算完为 0 兜到 1，避免整波空掉。 */
static inline int chb_extra_thin(const char *name, int n) {
    if (!chb_is_challenge(name) || n <= 0) return n;
    int v = n * 3 / 4;                                  /* 再降 1/4 */
    if (name && !strcmp(name, "Challenge_Level_Diamond7_2"))
        v = (v + 1) / 2;                                /* 该关再减半 */
    return v < 1 ? 1 : v;
}

static inline int chb_dst_waves(int n) {
    if (n < 2) return n;
    int m = (n * CHB_KEEP_NUM + CHB_KEEP_DEN - 1) / CHB_KEEP_DEN;
    if (m < 2) m = 2;
    if (m > n) m = n;
    return m;
}

/* 等距线性重采样：压缩后第 i 波取自原表第几波（与 v234 同一公式）。
 * 首末波都保留，不合并相邻波。 */
static inline int chb_src_wave_of(int i, int n_src, int n_dst) {
    if (n_src < 2 || n_dst < 2) return i;
    return (i * (n_src - 1) + (n_dst - 1) / 2) / (n_dst - 1);
}

/* ---- 底座依赖表（镜像 plant_behavior.c 的 s_upgrade_base / s_dual_base） ----
 * 只用于「补卡」：把卡池里这些植物所需的原始植物递归补进去。
 * 自检 tools/check_v245_challenge_balance.py 会解析 plant_behavior.c 核对
 * 本表与那两张表逐项一致，防止将来只改一边。 */
typedef struct { const char *up; const char *base[5]; int n; } ChbDep;
static const ChbDep CHB_DEPS[] = {
    { "PlantSplitPeaCat", { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    { "PlantCatTail",           { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    { "PlantCatTailTP",         { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    { "PlantCatTailZ",          { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    { "PlantCattailMagic",      { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    { "PlantCatPumpkin",        { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    { "PlantSpikeShroom",       { "PlantFumeShroom" }, 1 },
    { "PlantGloomShroom",       { "PlantFumeShroom", "PlantStressShroom", "PlantSpringFumeShroom" }, 3 },
    /* v257 同步：plant_behavior.c 的 s_upgrade_base[] 给忧郁菇投手补了第 4 个
     * 底座「冰瓜大喷菇」（PlantWinterMelonShroom），镜像表跟着补，否则挑战关
     * 卡池会漏这一个底座、把一张本来能种的组合判成「缺底座」。 */
    { "PlantGloompult",         { "PlantFumeShroom", "PlantStressShroom", "PlantGloomShroom", "PlantWinterMelonShroom", "PlantSpringFumeShroom" }, 5 },
    { "PlantButterGloomShroom", { "PlantGloomShroom" }, 1 },
    { "PlantGatlingPea",        { "PlantPeaShooter" }, 1 },
    { "PlantCobCannon",         { "PlantCornpult" }, 1 },
    { "PlantWinterMelon",       { "PlantMelonpult" }, 1 },
    { "PlantTwinSunflower",     { "PlantSunFlower" }, 1 },
    { "PlantQueenSunFlower",    { "PlantSunFlower", "PlantSunShroom", "PlantCatFlower" }, 3 },
    { "PlantSpikeRock",         { "PlantMagnetsShroom" }, 1 },
    { "PlantGoldMagnet",        { "PlantMagnetsShroom" }, 1 },
    /* v312：镜像 plant_behavior.c 新增的招财猫底座（莲叶类三选一）。 */
    { "PlantGoldCat",           { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    /* PB_BASE_ANY_PEA（任意豌豆类）在补卡侧展开成最基础的豌豆射手。 */
    { "PlantHamburger",         { "PlantPeaShooterSingle" }, 1 },
    { "PlantHotDog",            { "PlantPeaShooterSingle" }, 1 },
    { "PlantPeaCannon",         { "PlantPeaShooterSingle" }, 1 },
    /* v302：原始钢刺果是升级紫卡（种在原始坚果 / 魔法树根上）。
     * 镜像 plant_behavior.c 的 s_upgrade_base 新增项，否则挑战关 / 传送带
     * 只发钢刺果时会因为没有底座而永远种不下去。 */
    { "PlantTallnutPS",         { "PlantPrimalNut", "PlantMagicRoot" }, 2 },
    /* v306：镜像 plant_behavior.c::s_upgrade_base[] 的大喷菇升级链两行。
     * 否则挑战关 / 传送带只发这两张卡时不补底座，卡永远种不下去。 */
    { "PlantFumeShroomC",       { "PlantFumeShroom" }, 1 },
    { "PlantPowShroom",         { "PlantFumeShroom", "PlantSpringFumeShroom" }, 2 },
    /* v312：镜像 plant_behavior.c::s_upgrade_base[] 新增的 14 行「戴夫商店
     * Packet 货架」升级卡。底座列表逐项照抄，MagicRoot 一样垫最后一档。
     * 壳类两株（冰焰南瓜壳 / 南瓜堡垒）规则侧没进底座表，这里同样不进 ——
     * 虽然是商店卖的，但走 SURROUND 同槽顶替，不是「撤底座」语义。
     * tools/check_v245_challenge_balance.py 会对账两表，只改一边会红灯。
     *
     * 末尾 3 行是顺带补的既有缺口：v287 加进 s_upgrade_base[] 的
     * PlantFireSnowPeaG / PlantTwinKabbage 与 v295 的 PlantPeaCat，
     * 当初只改了规则表没同步镜像表，挑战卡池因此不会给它们补底座。
     * 既然这张表这次要动，就一次性对齐，免得留个半对半错的表。 */
    { "PlantFireTallnut", { "PlantFirenut", "PlantSnowwood", "PlantMagicRoot" }, 3 },
    { "PlantIceSunMine", { "PlantSunMine", "PlantMagicRoot" }, 2 },
    { "PlantIceSpearPea", { "PlantSnowPea", "PlantMagicRoot" }, 2 },
    { "PlantTwinSunShroom", { "PlantSunShroom", "PlantMagicRoot" }, 2 },
    { "PlantGatlingCat", { "PlantPeaCat", "PlantMagicRoot" }, 2 },
    { "PlantThreeCactus", { "PlantReCactus", "PlantMagicRoot" }, 2 },
    { "PlantHypnoPatch", { "PlantHypnoShroom", "PlantMagicRoot" }, 2 },
    { "PlantSpringFumeShroomIceCold", { "PlantSpringFumeShroom", "PlantMagicRoot" }, 2 },
    { "PlantPopcornpult", { "PlantCornpult", "PlantThreeCornpult", "PlantMagicRoot" }, 3 },
    { "PlantCabbageCobX", { "PlantCabbageCob", "PlantCabbagepult", "PlantCabbagepultInside", "PlantMagicRoot" }, 4 },
    { "PlantGatlingPeaZ", { "PlantPeashooterZ", "PlantMagicRoot" }, 2 },
    { "PlantCornRotater", { "PlantThreeCornpult", "PlantCornpult", "PlantMagicRoot" }, 3 },
    { "PlantDoomShroomGar", { "PlantGargantuarShroom", "PlantMagicRoot" }, 2 },
    /* v287 / v295 漏同步的 3 项，v312 补齐 */
    { "PlantFireSnowPeaG",      { "PlantFireSnowPea" }, 1 },
    { "PlantTwinKabbage",       { "PlantKabbageTail" }, 1 },
    { "PlantPeaCat",            { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
    /* v324（用户 2026-11-22）：镜像 plant_behavior.c 给玉米卷香蒲新增的莲叶底座。
     * 双重玉米卷香蒲的底座是本株，chb_augment_cards() 的递归补卡会自动再补莲叶。 */
    { "PlantKabbageTail",       { "PlantLilyPad", "PlantSunPad", "PlantPeaLilyPad" }, 3 },
};
#define CHB_DEPS_COUNT ((int)(sizeof(CHB_DEPS) / sizeof(CHB_DEPS[0])))

static inline int chb_has_card(const char **cards, int n, const char *name) {
    for (int i = 0; i < n; ++i)
        if (cards[i] && !strcmp(cards[i], name)) return 1;
    return 0;
}

/* base[] 是「允许的底座列表」，不是「要同时凑齐的几株」：
 * 卡池里只要有其中任意一个，这个升级植物就能种下去。 */
static inline int chb_dep_satisfied(const char **cards, int n, const ChbDep *d) {
    for (int b = 0; b < d->n; ++b)
        if (chb_has_card(cards, n, d->base[b])) return 1;
    return 0;
}

/* 选卡卡池容量上限（app.h::APP_MAX_SEEDS）。scene_pick.c 里有
 * int cards[APP_MAX_SEEDS] 这类定长数组，补卡绝不能撑爆它。 */
#define CHB_MAX_CARDS 16

/* 给选卡卡池补底座植物。src 是生成表的 CH_Lxxx_CARDS，out 是可写缓冲。
 * 递归展开：新补进来的植物如果自己也需要底座（黄油忧郁菇 -> 忧郁菇 ->
 * 大喷菇），循环会继续处理它，直到「原始植物」也在卡池里。
 * 已有一个合格底座就不补；缺则只补一个（实测最大 16，不越界）。
 * out 传 NULL 时只返回补卡后的数量，供 app_seed_capacity() 扩容用。 */
static inline int chb_augment_cards(const char *const *src, int n,
                                    const char **out, int cap) {
    const char *local[CHB_MAX_CARDS];
    const char **buf = out ? out : local;
    int room = out ? (cap < CHB_MAX_CARDS ? cap : CHB_MAX_CARDS) : CHB_MAX_CARDS;
    int m = 0;
    for (int i = 0; i < n && m < room; ++i)
        if (src && src[i]) buf[m++] = src[i];
    for (int i = 0; i < m && m < room; ++i) {
        for (int d = 0; d < CHB_DEPS_COUNT; ++d) {
            if (!buf[i] || strcmp(buf[i], CHB_DEPS[d].up)) continue;
            if (chb_dep_satisfied(buf, m, &CHB_DEPS[d])) continue;
            for (int b = 0; b < CHB_DEPS[d].n && m < room; ++b) {
                if (chb_has_card(buf, m, CHB_DEPS[d].base[b])) continue;
                buf[m++] = CHB_DEPS[d].base[b];
                break;   /* 只补一个 */
            }
        }
    }
    return m;
}

static inline int chb_has_packet(const RainPacketConfig *p, int n, const char *name) {
    for (int i = 0; i < n; ++i)
        if (p[i].name && !strcmp(p[i].name, name)) return 1;
    return 0;
}

/* 给传送带 / 种子雨卡池补底座植物（CH_CONV_P*，RainPacketConfig 数组）。
 * 新增条目权重取 10、min/max 用 -1/0（无约束），与原池里大量无约束条目一致；
 * 不追求精确概率，只保证「底座卡在池里、玩家能抽到」。同样只补一个。 */
static inline int chb_augment_packets(const RainPacketConfig *src, int n,
                                      RainPacketConfig *out, int cap) {
    int m = 0;
    if (!out || cap < 1) return 0;
    for (int i = 0; i < n && m < cap; ++i)
        if (src) out[m++] = src[i];
    for (int i = 0; i < m && m < cap; ++i) {
        for (int d = 0; d < CHB_DEPS_COUNT; ++d) {
            if (!out[i].name || strcmp(out[i].name, CHB_DEPS[d].up)) continue;
            int ok = 0;
            for (int b = 0; b < CHB_DEPS[d].n; ++b)
                if (chb_has_packet(out, m, CHB_DEPS[d].base[b])) { ok = 1; break; }
            if (ok) continue;
            for (int b = 0; b < CHB_DEPS[d].n && m < cap; ++b) {
                const char *dep = CHB_DEPS[d].base[b];
                if (chb_has_packet(out, m, dep)) continue;
                out[m].name = dep;
                out[m].weight = 10;
                out[m].min_count = -1;   out[m].min_multiplier = 0.0;
                out[m].max_count = -1;   out[m].max_multiplier = 0.0;
                ++m;
                break;   /* 只补一个 */
            }
        }
    }
    return m;
}

#endif /* CHALLENGE_BALANCE_H */
