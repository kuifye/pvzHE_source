/* lookstar_rules.h —— 「观星 / 看星星」关卡规则（原作 LookStar feature）
 *
 * 对应 resources/pvz_src/TowerDefenseBattleFeatureLookStar.cs：
 *   · config.checkList[] = { packetName, gridPos }
 *   · InitializeChecks/EnsureCheckPreview：给每个 check 摆一个半透明虚影
 *   · FreshGround：`mapCell.HasCharacter(packetName)` 全中 -> TryFinish()
 *   · OnWaveReachFinal：图案没拼完就把波次回卷，别让波次先结算
 *
 * 移植版把这套判据拆成三处调用：
 *   battle_world.c  胜利判定 / battle_wave.c 终波回卷 /
 *   battle_render.c 虚影提示（复用 draw_plant_ghost 的绘制链路）。
 *
 * 图案数据在 orig/td_lookstar.h（tools/gen_lookstar.py 生成），本文件只放规则。
 */
#ifndef LOOKSTAR_RULES_H
#define LOOKSTAR_RULES_H

#include "battle_internal.h"      /* Game / Plant / COLS / TD_SLOT_COUNT */
#include "orig/td_lookstar.h"

/* 按关卡名（TowerDefenseLevelConfig.name）取配置；表里只收录 Open=true 的关。
 * 返回 NULL = 普通关卡，胜利仍按「波次打完且清场」判定。 */
const LookStarLevel *lookstar_level(const char *name);

/* 单个 check 是否已满足：该格任意槽位上有这株植物。
 * 原作 HasCharacter(packetName) 是查格子里的角色，不区分 GROUND/AIR/护盾槽。 */
int lookstar_cell_filled(const Game *world, const LookStarCheck *ck);

/* 整幅图案是否拼完。越界格按原作 GetMapCell() 无效时 continue 的口径跳过；
 * 至少要有一个有效格（原作 flag2），空表永不触发胜利。 */
int lookstar_complete(const Game *world, const LookStarLevel *cfg);

/* 原作 TowerDefenseBattleFeatureLookStar.OnWaveReachFinal():
 *   num   = Mathf.Max(1, waveFeature.config.flagWaveInterval)
 *   cur   = Mathf.Max(0, (wave.Count - 1) / num * num)
 * 返回回卷到哪一个波次索引（0-based，wm->wave[] 的下标）。 */
int lookstar_wave_loop(int wave_count, float flag_wave_interval);

#endif /* LOOKSTAR_RULES_H */
