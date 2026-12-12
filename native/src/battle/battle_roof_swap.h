/*
 * v343：屋顶关冰车 -> 篮球车（运行期波表覆盖）。
 *
 * 用户 2026-12-13：「把屋顶关所有的冰车都替换成篮球车」。
 * 篮球车 = ZombieCatapult（图鉴「投掷篮球攻击植物，最多 20 枚」），也正是
 * 屋顶关原生就在用的那台车 —— Level5_3 / Level5_4 / Level5_6、
 * Level6_2 / Level6_9 的波表里本来就有它，动画 VehicleThrow/VehicleIdle、
 * 投掷组件、保护伞与爆胎弱点全部已接，不需要任何新资源。
 *
 * 为什么在波表这一层换、而不是手改 td_levels_data.h：
 *   那张表是 tools/gen_levels.py 从 pck 生成的（头注释写明勿手改），手改
 *   后期重新生成即丢；v212 起所有关卡调整都走 level_wave_manager() 的运行期
 *   覆盖，这里沿用同一手法。
 *
 * 判据用 lv->map 而不是按关卡名列举：
 *   · 主线屋顶关 = Level5_1..10（map=Roof）+ Level6_1..10（map=RoofNight）；
 *   · 戴夫章节 Dave3_* / Dave6_* 在 app.c::order_prepare() 里 map 被改写成
 *     DaveHighlandDay / DaveHighlandNight / DaveFogBackyardNight 等，不含
 *     "Roof"，天然不命中；
 *   · 挑战关 Challenge_Level_Diamond8_3、小游戏 MiniGames_Level11_1 也挂
 *     Roof 图，用户口径是「所有屋顶关」，一并覆盖；
 *   · 生存模式没有屋顶图，不受影响。
 *
 * 只换名字：波数 / 每波只数 / 旗帜节奏 / dynamicPlantfood / 事件表波号索引
 * （battle_wave_source_index 按波号查事件）全部保持原值，所以挑战关与小游戏
 * 的事件出怪不会错位。冰车全家按前缀匹配：ZombieZamboni / ZombieZambonipult
 * / ZombieZamboniGatlingPea / ZombieZamboniIceShroom —— 目前屋顶表里只有前两
 * 种（普通冰车 34 只、投冰车 30 只），后两种以后有人加进屋顶表也会一起换。
 *
 * 放在独立头里（header-inline + TU 内 static 缓冲）是为了让
 * tools/pvztool/tests/test_roof_icecar_v343.py 的编译探针能 include 真实
 * 代码做行为验证，不必复制一份逻辑 —— 与 battle_geometry.h /
 * battle_projectile_wall.h 同一个手法。**只允许 battle_wave.c 与测试探针
 * include 这个词头**：缓冲是 static，多个 TU 各拿一份虽然不会链接冲突，
 * 但缓存会各算各的，没必要。
 */
#ifndef BATTLE_ROOF_SWAP_H
#define BATTLE_ROOF_SWAP_H

#include <string.h>

#include "orig/td_level.h"

/* 每关最多波数 / 每波最多 spawn 条目：主线屋顶最长 28 波（L6_9），
 * 单波条目最多 8 条，40x40 留足余量；越界一律回落原表，不发错位波。 */
#define ROOF_SWAP_MAX_WAVES 40
#define ROOF_SWAP_MAX_SPAWN 40

static TowerDefenseLevelWaveConfig g_roof_swap_wave[ROOF_SWAP_MAX_WAVES];
static TowerDefenseLevelSpawnConfig g_roof_swap_spawn[ROOF_SWAP_MAX_WAVES][ROOF_SWAP_MAX_SPAWN];
static TowerDefenseLevelWaveManagerConfig g_roof_swap_wm;
static const TowerDefenseLevelConfig *g_roof_swap_level;
static const TowerDefenseLevelWaveManagerConfig *g_roof_swap_src;

static int roof_map_is_roof(const TowerDefenseLevelConfig *lv) {
    return lv && lv->map && (!strcmp(lv->map, "Roof") || !strcmp(lv->map, "RoofNight"));
}

/* 冰车家族 = ZombieZamboni 前缀（冰车 / 投冰车 / 机枪冰车 / 寒冰菇冰车）。 */
static int roof_zombie_is_ice_car(const char *nm) {
    return nm && !strncmp(nm, "ZombieZamboni", 13);
}

static const TowerDefenseLevelWaveManagerConfig *roof_icecar_swap(
        const TowerDefenseLevelConfig *lv, const TowerDefenseLevelWaveManagerConfig *src) {
    if (!src || !src->wave || src->waveCount <= 0) return src;
    if (!roof_map_is_roof(lv)) return src;
    /* 同一关每帧都会查 wm，命中缓存直接复用（src 指针也一起比，防止切换关卡
     * 时指针恰好落在同一块静态缓冲上）。 */
    if (g_roof_swap_level == lv && g_roof_swap_src == src &&
        g_roof_swap_wm.waveCount == src->waveCount) return &g_roof_swap_wm;
    if (src->waveCount > ROOF_SWAP_MAX_WAVES) return src;
    int has_ice_car = 0;
    for (int i = 0; i < src->waveCount; ++i) {
        const TowerDefenseLevelWaveConfig *w = &src->wave[i];
        if (w->spawnCount < 0 || w->spawnCount > ROOF_SWAP_MAX_SPAWN) return src;
        if (w->spawnCount > 0 && !w->spawn) return src;
        for (int k = 0; k < w->spawnCount; ++k)
            if (roof_zombie_is_ice_car(w->spawn[k].zombie)) has_ice_car = 1;
    }
    if (!has_ice_car) {
        /* 这张屋顶图没有冰车（如 Level5_1..7、Level6_1..5）：清缓存、原样返回。 */
        g_roof_swap_level = NULL;
        g_roof_swap_src = NULL;
        return src;
    }
    for (int i = 0; i < src->waveCount; ++i) {
        const TowerDefenseLevelWaveConfig *w = &src->wave[i];
        g_roof_swap_wave[i] = *w;
        if (w->spawnCount <= 0) continue;
        g_roof_swap_wave[i].spawn = g_roof_swap_spawn[i];
        for (int k = 0; k < w->spawnCount; ++k) {
            g_roof_swap_spawn[i][k] = w->spawn[k];
            if (roof_zombie_is_ice_car(g_roof_swap_spawn[i][k].zombie))
                g_roof_swap_spawn[i][k].zombie = "ZombieCatapult";
        }
    }
    g_roof_swap_wm = *src;
    g_roof_swap_wm.wave = g_roof_swap_wave;
    g_roof_swap_level = lv;
    g_roof_swap_src = src;
    return &g_roof_swap_wm;
}

#endif /* BATTLE_ROOF_SWAP_H */
