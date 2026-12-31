#ifndef BATTLE_PROJECTILE_CHANGE_H
#define BATTLE_PROJECTILE_CHANGE_H
#include "battle_internal.h"
#include <stdint.h>

/* ============================================================================
 * 弹丸转换（点火）机制 —— 原作 ChangeProjectileComponent 的移植
 * ----------------------------------------------------------------------------
 * 原版《植物大战僵尸》里「火焰树桩（Torchwood）」会把穿过自己格子的豌豆
 * 点燃成火豌豆（伤害 20 -> 40）。杂交版没有火树桩，但把同一套机制做成了
 * 一个**通用组件**：任何植物只要挂了 `ChangeProjectileComponent`，就能把
 * 穿过它格子的弹丸替换成另一种弹丸。
 *
 * 逆向依据（全部来自 pck 内的真实配置，不是猜的）：
 *   组件定义  Script/Component/TowerDefense/Character/ChangeProjectile/
 *             ChangeProjectileComponentDefinition.cs
 *   组件参数  同目录 Definitions/ 下的各个 .res，字段：
 *               changeName   转换后弹丸的「状态名」（Fire / IceFire / MegaFire / Star / GarlicFire）
 *               checkShape   触发框，AabbShape2DResource <- RectangleShape2D size=(100, 98)
 *                            外加 LocalTransform 的 x 偏移：
 *                              Centered   x = 0
 *                              Offset3    x = +3      （绝大多数植物用这个）
 *                              MinusHalf  x = -0.5
 *               exclusionPhysicsFrames  同一颗弹丸的再触发冷却（见下面「为什么不用冷却」）
 *   映射表    Asset/Config/ProjectileChange/<组>/Single/<A>To<B>.tres
 *             一条 ChangeProjectileSingleConfig = { projectileName: 源配置名,
 *                                                    projectileData: 目标配置 }
 *   伤害数值  Asset/Config/Projectile/Pea/FirePeaS.tres  baseDamage = 40.0
 *             Asset/Config/Projectile/Pea/IceFirePea.tres baseDamage = 40.0
 *             Asset/Config/Projectile/Pea/MegaFirePea.tres baseDamage = 80.0
 *             （普通豌豆 PeaDefault = 20.0，所以点火就是**翻倍**，与原版一致）
 *
 * v159 两种火豌豆拆分：点燃产物走 FirePeaS（橙红外观），
 *   向日葵女王的追踪弹走 FirePea（金色葵花籽），两者各用一套动画。
 * v171 按维护者口径补齐命中效果：FirePeaS 燃烧 40dps x 3s + 1.25 格
 *   30 点二次伤害；FirePea 燃烧 30dps x 3s（合计 90）+ 同格 12 点溅射；
 *   两者都挂 0.3 秒红热，完整梯子/铁门吸收烧灼与溅射。
 *   见 battle.c::fire_pea_after_hit() 与 tools/bake_fire_effects.py。
 *
 * 哪些植物挂了它（逐个 ComponentSet 反查得到）：
 *   PlantFirenut         火炬坚果     FireOffset3       -> 组 Fire
 *   PlantPumpkinFire     火焰南瓜壳   FireCentered      -> 组 Fire
 *   PlantFireTallnut     冰炬高坚果   IceFireOffset3    -> 组 IceFire
 *   PlantPumpkinFireIce  冰焰南瓜壳   IceFireMinusHalf  -> 组 IceFire
 *   （另有 Torchwood/TorchwoodZ/TorchwoodStar/UmbrellaTorch/GarlicWood/Snowwood/
 *     QueenSunFlower 等，均不在 TD_PLANTS 可种植表内，故未接入。）
 *
 * 为什么必须有 exclusionPhysicsFrames 冷却（v79 修正）：
 *   早先这里写「映射表有向无环、不需要冷却」，是错的。Fire 组同时有
 *     Pea -> FirePeaS  与    SnowPea -> Pea
 *   Pea 既是目标又是源，形成环：寒冰豌豆刚退化成普通豌豆，下一帧只要还在
 *   100 世界单位宽的触发框里，就会被 Pea->FirePeaS 再点成火豌豆。玩家看到
 *   的永远是「冰豌豆被点成火豌豆」，「烤化退回普通豌豆」这条机制等于没实现。
 *
 *   现在按**组**给每颗弹丸记 pc_cd[group]（Bullet 字段，帧计数）：
 *     · 同组转换后锁 40 帧，挡住 SnowPea->Pea->FirePeaS 二次点燃；
 *     · 不同组不互锁，Fire -> IceFire 的 FirePea->IceFirePea 串联仍成立。
 *   这就是原作 ChangeProjectileComponent.exclusionPhysicsFrames 的等价移植。
 *
 * 「点燃所有豌豆」（v79）：原作按 projectileName 匹配，不按弹道标志匹配。
 *   旧实现把 lob / track / pierce / angle / aoe 一刀切排除，导致豌豆许愿池
 *   的 36 向全圆弹、狂野射手的扇形弹、豌豆炸弹的任意角弹**一颗都点不着**。
 *   现在只靠映射表白名单过滤：只要是豌豆系弹种，平射 / 斜射 / 抛射 / 穿透
 *   一律点燃；玉米炮弹 (CabbageCob)、刺雨 (Spike)、流星 (Star) 不在表里，
 *   不会被误换。任意角弹按实际 y 判定落在哪一行，不再用「发射行」判。
 * ========================================================================== */

/* 若 `plant_type` 这株植物能点燃穿过它的 `src_ptype` 弹丸，返回转换后的
 * TD_PROJECTILES 下标；不转换返回 0（0 是空弹种，永远不是合法目标）。 */
int battle_projectile_change_ptype(int plant_type, int src_ptype);

/* 每帧调用一次：让场上所有点火类植物点燃落在自己格子里的弹丸。
 * 必须排在「植物开火」之后、「弹丸更新」之前 —— 同帧新生成的弹丸也要被点燃，
 * 否则从被点燃植物嘴里吐出来的豌豆会先以普通豌豆飞一帧。 */
void battle_projectile_change_update(Game *g);

/* 同一战斗步内、点火到收纳之间的只读槽号列表。不能跨弹道回调重用：
 * 命中可能向任意已释放的槽位补发新弹。列表不写入 Game 或存档。 */
typedef struct {
    int count;
    uint16_t slot[BULLET_COUNT];
} BattleProjectileSlots;
_Static_assert(BULLET_COUNT - 1 <= UINT16_MAX, "bullet slot must fit");
void battle_projectile_change_collect(Game *g, BattleProjectileSlots *active);

/* 这个弹种是不是「火系」（用于命中特效选火焰 splat）。
 * 目前 = 名字里带 FirePea 的弹种。 */
int battle_projectile_change_is_fire(int ptype);

#endif /* BATTLE_PROJECTILE_CHANGE_H */
