/*
 * v212：关卡数据覆盖层的轻量入口。
 *
 * `orig/td_levels_data.h` 是 tools/gen_levels.py 从 pck 生成的（文件头写明
 * 勿手改，且生成器现已停用：现有数据包含手工调整），所以对个别关卡做
 * 「对齐原版 / 压缩波数」的调整都不能直接改那张表，只能在运行期做覆盖。
 * 覆盖表本身放在 battle_wave.c（那里已经有生存模式的可变波表基建），
 * 这里只暴露一个查询函数。
 *
 * v227 起覆盖分两类：v212 的 Level1_5 是整张替换表（对齐原版 8 波），
 * v227 的 4 个第一章长关是「原波表索引裁剪」（只删纯重复波，spawn 数组
 * 仍指向原表、零拷贝，波数 15/15/15/18 -> 14/14/14/15）。两类都在
 * level_wave_manager() 里按 lv->name 分支，回退只需删掉对应分支。
 *
 * v234 再加第三类：Level1_10 传送带关的「线性压缩」，把 14 波当成等距
 * 时间轴上的采样点重采样成 10 波（keep = round(i*13/9)），旗子间隔按
 * 10*10/14 -> 7 同步线性缩放。仍是零拷贝、运行期覆盖，原表一字不动；
 * 原表波数被别人改短时自动整关回落，不发错位波。
 *
 * 为什么不把声明放进 battle_wave.h：那个头会拉进
 * `orig/td_survival_levels.h`（565KB 静态生存表）。战斗渲染、胜利判定、
 * 入场预览这类模块只需要问一句「这关有几波」，不该为此付出那个编译代价
 * —— 与 v194 把 SURV_ST_* 拆到 battle_checkpoint.h 是同一个考虑。
 */
#ifndef BATTLE_LEVEL_OVERRIDE_H
#define BATTLE_LEVEL_OVERRIDE_H

#include "orig/td_level.h"
#include <string.h>

static inline int battle_wave_flag_name(const char *name) {
    return name && strstr(name, "Flag") != NULL;
}

/* One marker per actual huge wave, even when authored and periodic coincide. */
static inline int battle_wave_is_huge(const TowerDefenseLevelWaveManagerConfig *wm, int i) {
    if (!wm || i < 0 || i >= wm->waveCount) return 0;
    int step = (int)wm->flagWaveInterval;
    if (step > 0 && (i+1)%step == 0) return 1;
    if (!wm->wave) return 0;
    const TowerDefenseLevelWaveConfig *w = &wm->wave[i];
    for (int j=0; w->spawn && j<w->spawnCount; ++j)
        if (battle_wave_flag_name(w->spawn[j].zombie)) return 1;
    return 0;
}

/* 返回该关卡生效的波次配置。
 * - 普通关卡：原样返回 &lv->waveManager（指针指向关卡表，只读）；
 * - 被覆盖的关卡（Level1_5 + 第一章 4 个长关，v234 起再加 Level1_10）：
 *   返回内部静态表。
 * lv 为 NULL 时返回 NULL（调用方需自行保证非空，正常流程不会传空）。
 *
 * ⚠ 凡是「读波数 / 遍历波表」的地方都必须走这里。漏一处就会出现
 *   「按 8 波出怪、按 14 波判胜」这种永远打不完的错位。 */
const TowerDefenseLevelWaveManagerConfig *level_wave_manager(const TowerDefenseLevelConfig *lv);

/* 映射挑战关压缩后的波号，用于读取实际事件和动态出怪。 */
int battle_wave_source_index(int idx);

#endif /* BATTLE_LEVEL_OVERRIDE_H */
