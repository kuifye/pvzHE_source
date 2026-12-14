#ifndef BATTLE_ZOMBIES_H
#define BATTLE_ZOMBIES_H
/* battle_zombies.h —— 僵尸系统对外接口（生成、每帧更新、断肢碎片）。 */
#include "battle_internal.h"
#include "battle_plants.h"
#include "orig/td_level.h"

typedef struct {
    const BattlePlantEffects *plants;
    void (*start_death)(Zombie*);
    void (*land)(Zombie*);
} BattleZombieEffects;
/* Shared normal zombie target mask, including the floating-plant exception. */
int plant_is_zombie_target(int type);
/* Returns 1 when the original failure branch terminates the entire tick. */
int battle_zombies_update(Game*,const TowerDefenseLevelConfig*,float dt,const BattleZombieEffects*);
int battle_zombies_spawn(Game*,float (*random_float)(float,float),int type,int row,float x);
int battle_zombies_spawn_frozen(Game*,float (*random_float)(float,float),int type,int row,float x);
/* v301：就地「变身」成另一种僵尸（巫师南瓜的变形魔法）。
 * 目标保留 row / x / generation，血量/护甲/速度/碰撞/行为位/开火表按新
 * 配置重算，并清掉上一只留下的战斗状态（啃食、黄油、冰冻、气球已破等）。
 * 返回 1 = 已变身；0 = 名字查不到或目标已不可变（正在死 / 已被魅惑）。 */
int battle_zombie_transform_type(Game*, Zombie*, const char *name);
/* v279：水陆适配。把一只僵尸的目标行挪到「它走得上的地形」上 ——
 * 潜水/海豚/泳圈只能在水路，冰车等载具只能在陆地。见 battle_zombies.c 的
 * 名单与理由；找不到合适行时原样返回（宁可照旧生成，也别让整波消失）。
 * 调用点：battle.c::spawn_zombie()（所有出怪路径的唯一收口）。 */
int battle_zombies_fit_row(const TowerDefenseLevelConfig *lv, int rows,
                           const char *name, int row);
void battle_zombies_throw_part(Zombie*,int which);
void battle_zombies_update_parts(Zombie*,float dt);
/* v190 亡语坑洞：铲子铲到坑洞时跳过剩余风化时间、立刻放出僵尸（原作
 * TowerDefenseCellInstance.Shovel() -> TowerDefenseCrater.DieDown()）。
 * 返回 1 = 该格有坑洞且已被处理；0 = 该格没有坑洞。 */
int battle_zombies_zcrater_shovel(Game*,int row,int col);
/* v222：让第 zi 只僵尸吃一口蒜味、换到相邻行（与「被大蒜植物啃时驱赶」
 * 同一套 garlic 演出，不是第二份实现）。植物主动咬过去的场景用它 ——
 * 大蒜大嘴花咬完那一下要把目标赶走。
 * 返回 1 = 已起演出；0 = 正在别的蒜味冷却里 / 单行图没有合法目标行 / 下标无效。 */
int battle_zombies_garlic_repel(Game*,int zi);
/* v311：同上，但直接收僵尸指针（子弹命中点用，见 battle.c::bullet_hit）。
 * 返回 1 = 已起换行演出；0 = 演出/冷却中、魅惑僵尸、或单行图无合法目标行。 */
int battle_zombies_garlic_repel_one(Zombie *z);
/* v221 传送猫尾草命中的附带效果：开始「渐隐 -> 向后 1.5 格 -> 渐现」演出。
 * 概率抽签在 battle.c::bullet_hit()（只有带 Bullet::tp_zap 的弹会抽），
 * 这里只做资格判定 + 起步。返回 1 = 演出已开始；0 = 这只僵尸不能传送
 * （已在传送中 / 正在死亡 / 僵王 / 蹦极）。 */
int battle_zombie_tp_begin(Zombie*);
/* v318 魔法猫尾草（v331 后退 3 -> 1 格）：同上，但起的是「淡紫渐隐 -> 后退 1 格（钳到草坪右缘）
 * -> 紫色褪去渐现」那一套，内部用 tp_phase=3/4 与 v221 区分。概率抽签在
 * battle.c::bullet_hit() 按弹种名 SpikeMagic 判定，不用 Bullet::tp_zap
 * （那是传送猫尾草专属，两边互不干扰）。返回 1 = 演出已开始。 */
int battle_zombie_magic_tp_begin(Zombie*);
/* v330 魔法猫尾草的变形免疫名单。返回 1 = 该僵尸不吃「变成普通僵尸」
 * （僵王 / 女巫 / 天使 / 吸血鬼 / 幽灵 / 各类法师与机械、骨系等）；
 * 正在死亡、被魅惑、空指针同样返回 1。只做查询，不改状态。 */
int battle_zombie_magic_morph_immune(const Zombie*);
#endif
