#ifndef BATTLE_RICHWOOD_H
#define BATTLE_RICHWOOD_H
#include "battle_internal.h"
#include "battle_projectile_change.h"

/* ============================================================================
 * v310 宝藏树桩（PlantRichwood）—— 原作组件的移植
 * ----------------------------------------------------------------------------
 * 图鉴原文（work/plant_intros_full.json 的 handbook）：
 *   韧性 1500
 *   特点：收集经过的直射子弹，每 6 枚子弹转换成一枚宝箱子弹向前发射
 *   宝箱子弹：伤害 100，附带 0.15 格击退，命中后爆出收集的子弹
 *   亡语：掉落 1 张黄金碎片
 *
 * 原作配置依据（pck 0.30.0.Csharp）：
 *   TowerDefensePlantRichwood.res 的 derive 里 fireInterval=0 /
 *   projectile=null，能力全在 PlantRichwood.cs 组件层，自动生成的数据表
 *   抓不到 —— 所以必须像火炬树桩那样按组件层单独实现。
 *   Asset/Config/Projectile/Chest/ChestDefault.tres：
 *     name="Chest"、baseDamage=100.0、
 *     hitTargetEventList=[HitBack{length=0.15,time=0.1},
 *                         ExplodeProjectileFromMetaData]、
 *     splatScene=ChestBroke.tscn、splatAudio="Bonk"
 *
 * 两个对外入口：
 *   battle_richwood_update()  每帧一次，排在「植物开火」之后、「弹丸更新」
 *                             之前（紧接 battle_projectile_change_collect）。
 *   battle_richwood_on_hit()  宝箱弹命中僵尸时调用：击退 + 分两批爆出
 *                             6 枚原弹（v313，间隔 0.2 秒）。
 *                             必须挂在命中回调而不是 projectile_impact，
 *                             后者在飞出屏 / 落地销毁时也会走，原作的
 *                             HitBack / ExplodeProjectileFromMetaData 都只在
 *                             hitTargetEventList 里，即命中目标才触发。
 *
 * v313 平衡裁定（维护者 2026-11-15，人为偏离原作，重跑生成器时保留）：
 *   ① 宝箱弹 baseDamage 100 -> 60。原作「每 6 枚换 1 枚 + 命中爆回 6 枚」
 *      使子弹数守恒、净白送 100 伤（16.7 伤/发），折算增益高于火炬树桩
 *      「每发 20->40」的 +100%/发；压到 60（10 伤/发）后明确低一档。
 *      6 枚门槛不动 —— 抬到 8 枚只会拉长攒弹期的输出真空。
 *   ② 命中爆出的 6 发挂永久不可收集标记，堵掉「一行多株树桩链式
 *      叠加宝箱伤」的无衰减通道。击退 0.15 格 / 0.1s 保持原作值。
 *   ③ 堵完链式后把省下的强度还给单株：宝箱弹出膛锁定同行血量最高的
 *      僵尸、途中穿透其它僵尸只打它；6 发拆成「立刻 3 发 + 0.2 秒后
 *      3 发」两批，减少齐射溢出、覆盖两只高血目标。
 *   ④ 亡语「掉 1 张黄金碎片」整套关闭（移植端本就折成 10 金币）。
 *   详见 docs-开发日志/V313_RICHWOOD_NERF_20261115.md。
 * ========================================================================= */
void battle_richwood_update(Game *g, float dt, const BattleProjectileSlots *active);
void battle_richwood_retry(Game *g, float dt);
void battle_richwood_on_hit(Game *g, Bullet *b, Zombie *z);

#endif /* BATTLE_RICHWOOD_H */
