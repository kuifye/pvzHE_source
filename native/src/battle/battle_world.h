#ifndef BATTLE_WORLD_H
#define BATTLE_WORLD_H
#include "battle_internal.h"
#include "orig/td_level.h"

void battle_world_update_armor_fly(Game *world, float dt);

/* v133：胜利结算期间不再刷新阳光 / 钱币。
 * 原版 TowerDefenseBattleFeatureSun.Process() 只在 isRunning 时 SunCreate()，
 * Destroy()/GameFail() 会把它置 false；移植版没有 feature 生命周期，
 * 于是 ST_WIN 之后天空阳光仍在掉。这里用一个统一判据代替那个开关：
 * 只有 ST_PLAY 才允许产出，两个 spawn 函数是全项目唯一的掉落物入口。 */
int battle_world_drops_enabled(const Game *world);
/* 进入结算时只自动回收阳光。尚未拾取的钱币与礼物保留供触摸。 */
void battle_world_collect_end_pickups(Game *world);

void battle_world_spawn_sun(Game *world, float x, float y, int value);
/* v197 我是僵尸：ProduceComponent 在 IZM 下产出的是 BrainSun 掉落物
 * （isBaseIZM → SunDropKind.BrainSun），共用阳光池与收集入账，只换渲染贴图。
 * 与 battle_world_spawn_sun 同受 battle_world_drops_enabled() 门禁。 */
void battle_world_spawn_brain_sun(Game *world, float x, float y, int value);
/* v214：天空阳光（Sun.from_sky=1）。骄阳豌豆射手只认这一种 —— 维护者口径
 * 「必须天上的阳光，产出来的不行」。与其它入口同受 drops_enabled 门禁。 */
void battle_world_spawn_sky_sun(Game *world, float x, float y, int value);
/* v303 全息向日葵的「科技阳光」：同样落进阳光池、同样可点可自动收集，
 * 差别只在收集完成时进的是 Game.tech_discount（卡槽降价池）而不是阳光栏。
 * 贴图换成维护者提供的科技阳光（assets/game/TechSun.png）。 */
void battle_world_spawn_magic_sun(Game *world, int row, int col, int value);
void battle_world_spawn_tech_sun(Game *world, float x, float y, int value);
/* ---- v305 灵感菇 ----------------------------------------------------
 * spawn_inspiration：落一枚「灵感」进阳光池（复用飞行/收集链，产物是感叹号）。
 * lamp_type / plant_gone：给 battle_plant_life.c 的销毁钩子用 ——
 * 灵感菇被吃 / 被铲时把卡槽 CD 立刻归零（只归零，不触发爆发）。 */
void battle_world_spawn_inspiration(Game *world, float x, float y);
int  battle_inspiration_lamp_type(void);
void battle_inspiration_plant_gone(Game *world);
/* v74：掉一枚金币/钻石（原作 TowerDefenseCoinBase，num 是价值）。 */
void battle_world_spawn_coin(Game *world, float x, float y, int kind, int value);
/* v201：通用的地面掉落物生成。kind 取 COIN_KIND_*；payload 只有
 * COIN_KIND_ZEN_PLANT 用（TD_PLANTS 的 1-based type），其余传 0。
 * 钱币、巧克力、禅境盆栽都走这一个入口，池 / 上抛 / 寿命 / 拾取完全共用。 */
void battle_world_spawn_loot(Game *world, float x, float y, int kind, int value, int payload);
/* v201：拾取到账的唯一出口。以前「飞向钱袋」和「被吸金磁拉走」两处各写一遍
 * coin_balance += value，加新掉落物容易漏一处；现在按 kind 分派：
 * 钱记金币、巧克力记待领取数、禅境盆栽直接入池（园满折成钻石价）。 */
void battle_world_grant_coin(Game *world, Coin *c);
/* v124：种下一颗保龄球（不占植物槽位，生成游离球）。
 * 返回 1 = 成功；0 = 池满或不是保龄球品种。 */
int battle_world_spawn_bowling(Game *world, int type, int row, int col);
int battle_world_spawn_rake(Game *world,int row,int col,int sun);
void battle_world_update_rake(Game *world,float dt,void (*damage)(Zombie*,float));
/* v74：立一座墓碑（原作 TowerDefenseGravestone）。返回是否成功。 */
int battle_world_spawn_grave(Game *world, int row, int col, float hp);
int battle_world_spawn_duck_tube(Game *world,int row,float x);
/* v84：推进所有墓碑的钻出进度（0.6 秒）。每帧在 battle_tick 里调一次。 */
void battle_world_tick_graves(Game *world, float dt);
/* v80：同上，但指定外观（orig/td_gravestone.h 的 TD_GRAVE_LOOK_*）。
 * 墓碑 / 符文石 / 宝箱是同一类占格障碍，只是画得不一样。 */
int battle_world_spawn_grave_kind(Game *world, int row, int col, float hp, int look,
                                 const char *name);
/* v81：按名字查占格障碍的总表（名字 -> hp + 外观）。命中返回 1。
 * 表在 orig/td_gravestone.h，由 tools/gen_grave_tables.py 从 pck 生成。 */
int battle_world_grave_info(const char *name, float *hp, int *look);
/* v81：波次墓碑生成事件（原作 GravestoneCreateRandom）。
 * 在波次下标 wave_idx 这一波**开始时**调用一次：按 orig/td_grave_events.h 的表，
 * 在该矩形范围内随机挑空格补上占格障碍。random 返回无符号随机数。 */
void battle_world_apply_grave_events(Game *world, const TowerDefenseLevelConfig *level,
                                     int wave_idx, unsigned int (*random)(void));
/* v190：开局（EventInit / EventReady / EventStart）铺好的符文石 / 宝箱。
 * 按 orig/td_start_graves.h 的表在 battle_start() 里调用一次，与波次事件
 * 互不重叠；落位规则（随机空格 + 统一防线）与 apply_grave_events 一致。
 * 少了它第七章右侧几列开局全空、能在石头地形上种植物。
 * random 返回无符号随机数；关卡不在表里时是空操作。 */
void battle_world_apply_start_graves(Game *world, const TowerDefenseLevelConfig *level,
                                     unsigned int (*random)(void));
/* v83：波次「从墓碑冒僵尸」事件（原作 GravestoneSpawnZombie）。
 * 按 orig/td_grave_zombie_events.h 的表，从**当前已存在**的墓碑里随机挑
 * num 座，各写出一条 {row, col, zombie} 计划；实际生成由 battle_wave.c
 * 用自己的 spawn_zombie 回调完成，world 层不依赖波次回调结构。
 * 返回写出的条数。必须在 apply_grave_events 之后调用（原作 Event[] 顺序）。 */
typedef struct {
	int row, col;
	const char *zombie;
} BattleGraveSpawn;
int battle_world_grave_spawn_plan(const Game *world, const TowerDefenseLevelConfig *level,
                                  int wave_idx, int difficulty, unsigned int (*random)(void),
                                  BattleGraveSpawn *out, int max);
/* v74：清除某格的墓碑（墓碑埋雷者 / 清墓碑家族）。返回是否清掉。 */
int battle_world_clear_grave(Game *world, int row, int col);
/* ---- v341 海盗三线射手的「对宝箱特攻」--------------------------------
 * 原作 PeaBombDefault.tres 的 hitChestsScale = 3.0：打宝箱（GraveStone
 * 目录下的 ChestCoin 3000 血 / ChestCoinGold 6000 血，isChests=true）
 * 时伤害 x3。移植里这些占格障碍只有 used/hp，没有任何扣血入口，
 * 所以补两个小接口：
 *   chest_ahead  —— 本行前方有没有宝箱（海盗的索敌用）
 *   chest_damage —— 扣宝箱的血，hp<=0 即清掉那格（不再挡种植）
 * 只有海盗三线的 PeaBomb / CaskPea 会调用，别的弹丸照旧穿过宝箱。
 * graves 直接传 Game.graves，避免弹道模块依赖 Game。 */
int battle_world_chest_ahead(const Grave *graves, int row, float from_x);
int battle_world_chest_damage(Grave *graves, int row, int col, float dmg);
/* v74：某格是否有墓碑占位（种植/索敌要挡住）。 */
int battle_world_grave_at(const Game *world, int row, int col);
/* Spawn a reusable one-use card pickup; returns 0 if arguments/pool are invalid. */
int battle_world_spawn_packet(Game *world, int plant_type, float x, float y, float lifetime);
/* The caller owns sky_timer; retain its existing lifetime across restarts. */
void battle_world_update_sky(Game *world, const TowerDefenseLevelConfig *level,
                             float dt, float *sky_timer, float (*random_float)(float,float));
void battle_world_update_cooldowns(Game *world, float dt);
void battle_world_update_mowers(Game *world, float dt);
void battle_world_update_pickups(Game *world, float dt);
/* v122：这株植物是不是吸金磁（PlantGoldMagnet / PlantMariGoldMagnet）。
 * 两株在反编译 ComponentSet 里都挂了 MagnetCoinComponentDefinition。 */
int battle_world_is_coin_magnet(int type);
/* v312：这株吸金磁的吸币冷却（秒）。坚果存钱罐 2.8，其余 5.0。 */
float battle_world_coin_magnet_interval(int type);
/* v122：僵尸死亡掉币的加权抽取（roll = 0..599）。
 * 返回 -1 = 这次不掉，否则 COIN_KIND_*。 */
int battle_world_coin_drop_kind(unsigned roll);
int battle_world_coin_value(int kind);
void battle_world_update_conveyor(Game *world, float dt, unsigned int (*random_uint)(void));
/* Returns without generation for non-rain or unsupported configurations. */
void battle_world_update_rain(Game *world, const TowerDefenseLevelConfig *level, float dt,
                              unsigned int (*random_uint)(void), float (*random_float)(float,float));
/* Consumes the existing pre-zombie-update count; no new recount here. */
void battle_world_update_result(Game *world, const TowerDefenseLevelConfig *level);
/* v163：毁灭菇爆炸在 (row,col) 留一个弹坑。同格再炸只把计时刷新回 180 秒；
 * 池满时顶掉最接近消失的那个。返回 1 = 新建槽位，0 = 刷新已有 / 参数非法。 */
int battle_world_add_crater(Game *world, int row, int col);
/* v382：软弹坑（禁忌咖啡豆 buff 到期）—— 同样绘制与计时，但不拦种植。 */
int battle_world_add_crater_soft(Game *world, int row, int col);
/* v163：每帧推进弹坑寿命，到 CRATER_LIFE_SEC 移除。 */
void battle_world_tick_craters(Game *world, float dt);

/* ---- v197 冰道（原作 TowerDefenseIceCap）---------------------------------
 * 每行一条冰面，从草坪右缘铺到「冰车走过的最左端」。
 *   extend : 冰车每帧调用一次（front_x 是世界 x，车尾位置）。已存在的冰
 *            只会继续向左长，不会因为车往回走而缩；同时把 90 秒寿命刷新。
 *   tick   : 每帧推进寿命，归零整行清掉（原作 clearTimer -> QueueFree）。
 *   row    : 该行有没有冰。
 *   front  : 该行冰面最左端（世界 x）；没有冰时返回哨兵 +INFINITY。
 *   at     : 该格是否被冰覆盖（种植要拦）。口径对齐原作
 *            TowerDefenseCellInstance.cs:1020：冰面前缘所在格及其右侧全部算覆盖。
 *   clear  : 整行清冰（火爆辣椒烧整行时调用，原作 TowerDefenseCharacter.cs:6443）。
 */
void  battle_world_ice_extend(Game *world, int row, float front_x);
void  battle_world_ice_tick(Game *world, float dt);
int   battle_world_ice_row(const Game *world, int row);
float battle_world_ice_front(const Game *world, int row);
int   battle_world_ice_at(const Game *world, int row, int col);
void  battle_world_clear_ice_row(Game *world, int row);
/* v164：原版 Board.cpp:415 GetCraterAt / :2907 PLANTING_NOT_ON_CRATER。
 * 返回 1 = 该格还有未淡完的毁灭菇弹坑，玩家不能在这里种植。
 * 只查运行时弹坑；关卡自带的静态废墟坑仍由 battle_map_cell_is_blocked() 管。 */
int battle_world_crater_at(const Game *world, int row, int col);
/* v190：僵尸亡语坑洞占格查询（死灵法师 / 骷髅 / 重生法师 / 骷髅小鬼）。
 * 坑洞存在期间该格不能种植，与毁灭菇弹坑同口径。 */
int battle_world_zcrater_at(const Game *world, int row, int col);
/* ---- v198：地刺西瓜投掷物残留物 ------------------------------------------
 * 全部按落点自由坐标工作，不写 world->plants[][]，不占植物格。
 * add    : 落点 (x,row,col) 生成一个残留物，full=1 完整 / 0 破损；返回 1 = 新建。
 * update : 每帧推进寿命、结算车辆一次性伤害、破损残留扎移动僵尸、
 *          巨人砸击把完整型打碎成破损型；damage 由 battle.c 传伤害回调。
 * smash  : 巨人砸击落点附近，把完整残留转成破损（重新计时 8 秒）。
 * explode: 小丑自爆矩形内的残留物全部清掉。
 */
int  battle_world_add_spikerind(Game *world, float x, int row, int col, int full);
void battle_world_update_spikerinds(Game *world, float dt,
                                    void (*damage)(Zombie*,float));
void battle_world_spikerind_smash(Game *world, float x, int row);
void battle_world_spikerind_explode(Game *world, float bx, float by,
                                    float rx, float ry);

#endif
