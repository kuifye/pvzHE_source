| 类 | 文件:行 | 所属函数 | 判据 |
|---|---|---|---|
| A | `battle_plants.c:123` | `static int pj_lob(BattlePlantsContext *ctx, int pj)` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:576` | `static void apply_explode(BattlePlantsContext *ctx, const PbExpl` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:595` | `static void apply_explode(BattlePlantsContext *ctx, const PbExpl` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:1796` | `if (pb_is_blower(p->type))` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:1922` | `if (pb_is_chomper(p->type))` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:2165` | `if (pb_is_spring(p->type))` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:2208` | `if (pb_is_firepatch(p->type))` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:2241` | `static void comp_planternsix_update(BattlePlantsContext *ctx, Pl` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:2965` | `static int plant_try_explosion(BattlePlantsContext *ctx, Plant *` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_plants.c:3063` | `static int plant_try_explosion(BattlePlantsContext *ctx, Plant *` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_projectiles.c:169` | `static Zombie *find_tracking_target(const BattleProjectileWorld ` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_projectiles.c:270` | `static Zombie *find_tracking_target(const BattleProjectileWorld ` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_projectiles.c:409` | `void battle_projectile_advance_spread(Bullet *b, float dt)` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_projectiles.c:419` | `void battle_projectile_advance_spread(Bullet *b, float dt)` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_world.c:44` | `void battle_world_update_rake(Game *world,float dt,void (*damage` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_world.c:531` | `void battle_world_update_mowers(Game *world, float dt)` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_zombies.c:782` | `static Zombie *zombie_find_foe_zombie(BattleZombiesContext *ctx,` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_zombies.c:899` | `static int zombie_smash_hit_count(const Zombie *z, float hurt)` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| A | `battle_zombies.c:2141` | `static int zombie_ally_row_target(const Game *world, int row, fl` | 有明确行过滤，按行桶可砍掉 5/6 遍历 |
| B | `battle_gloom.c:30` | `void battle_gloom_update(Game *world, float dt, void (*damage)(Z` | 仅 x/距离过滤，需行段 + x 有序段（或格桶） |
| B | `battle_plants.c:588` | `static void apply_explode(BattlePlantsContext *ctx, const PbExpl` | 仅 x/距离过滤，需行段 + x 有序段（或格桶） |
| B | `battle_plants.c:2974` | `static int plant_try_explosion(BattlePlantsContext *ctx, Plant *` | 仅 x/距离过滤，需行段 + x 有序段（或格桶） |
| B | `battle_plants.c:3203` | `static int squash_begin(BattlePlantsContext *ctx,Plant *p,const ` | 仅 x/距离过滤，需行段 + x 有序段（或格桶） |
| B | `battle_plants.c:3503` | `static void bowling_ball_update(BattlePlantsContext *ctx, Bowlin` | 仅 x/距离过滤，需行段 + x 有序段（或格桶） |
| B | `battle_projectiles.c:137` | `static Zombie *find_tracking_target(const BattleProjectileWorld ` | 仅 x/距离过滤，需行段 + x 有序段（或格桶） |
| B | `battle_projectiles.c:189` | `static Zombie *find_tracking_target(const BattleProjectileWorld ` | 仅 x/距离过滤，需行段 + x 有序段（或格桶） |
| B | `battle_projectiles.c:449` | `void battle_projectile_advance_spread(Bullet *b, float dt)` | 仅 x/距离过滤，需行段 + x 有序段（或格桶） |
| C | `battle_plants.c:164` | `static int pj_lob(BattlePlantsContext *ctx, int pj)` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:274` | `static int zombie_ray_rect(BattlePlantsContext *ctx, const Zombi` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:328` | `static int zombie_anywhere(BattlePlantsContext *ctx, int air_ok,` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:607` | `static void apply_explode(BattlePlantsContext *ctx, const PbExpl` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:621` | `static void apply_explode(BattlePlantsContext *ctx, const PbExpl` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:669` | `static void apply_explode_hypno(BattlePlantsContext *ctx, const ` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:695` | `static void apply_explode_sun(BattlePlantsContext *ctx, const Pb` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:805` | `static void cold_effect_all_ex(BattlePlantsContext *ctx, int sun` | 全场冰冻/阳光，语义就是全场 |
| C | `battle_plants.c:1676` | `static int melee_apply(BattlePlantsContext *ctx, const PbMelee *` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:1731` | `static int melee_apply_butter(BattlePlantsContext *ctx, const Pb` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:1750` | `static int melee_has_target(BattlePlantsContext *ctx, const PbMe` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:2093` | `if (pb_is_magnet(p->type))` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:2981` | `static int plant_try_explosion(BattlePlantsContext *ctx, Plant *` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:2990` | `static int plant_try_explosion(BattlePlantsContext *ctx, Plant *` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:3139` | `static void plant_update_spikes(BattlePlantsContext *ctx, Plant ` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:3174` | `static void plant_update_spikes(BattlePlantsContext *ctx, Plant ` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:3276` | `static void squash_update(BattlePlantsContext *ctx,Plant *p,int ` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:3285` | `static void squash_update(BattlePlantsContext *ctx,Plant *p,int ` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:3698` | `static void plant_update_melee(BattlePlantsContext *ctx, Plant *` | 无明显行列过滤，索引无收益 |
| C | `battle_plants.c:3976` | `void battle_plants_update(Game *world, float dt, const BattlePla` | 全场 alive_count 统计，索引不减少遍历 |
| C | `battle_projectiles.c:86` | `static Zombie *find_balloon_target(const BattleProjectileWorld *` | 无明显行列过滤，索引无收益 |
| C | `battle_projectiles.c:246` | `static Zombie *find_tracking_target(const BattleProjectileWorld ` | 无明显行列过滤，索引无收益 |
| C | `battle_projectiles.c:290` | `static Zombie *find_tracking_target(const BattleProjectileWorld ` | 无明显行列过滤，索引无收益 |
| C | `battle_wave.c:28` | `(top)` | 无明显行列过滤，索引无收益 |
| C | `battle_zombies.c:2949` | `static int zombie_update_one(BattleZombiesContext *ctx, Zombie *` | 无明显行列过滤，索引无收益 |
| D | `battle.c:221` | `static void fire_pea_after_hit(const Bullet *b, Zombie *hit)` | 命中后溅射，事件触发 |
| D | `battle.c:254` | `static void melon_after_hit(const Bullet *b, Zombie *hit)` | 命中后溅射，事件触发 |
| D | `battle_plants.c:1257` | `static void magic_restore_consume(Game *w, float dt, const Battl` | 30 秒复原事件，低频 |
| D | `battle_plants.c:1337` | `static void magic_restore_consume(Game *w, float dt, const Battl` | 30 秒复原事件，低频 |
| D | `battle_zombies.c:322` | `static void zombie_cherry_explode(BattleZombiesContext *ctx, Zom` | 樱桃炸弹事件一次性 |
| D | `battle_zombies.c:333` | `int battle_zombies_spawn(Game *world, float (*random_float)(floa` | 找空槽 + 蹦极占位检查，生成时一次性 |
| D | `battle_zombies.c:414` | `int battle_zombies_spawn(Game *world, float (*random_float)(floa` | 找空槽 + 蹦极占位检查，生成时一次性 |
| D | `battle_zombies.c:1826` | `static void zombie_selfdestruct_explode(BattleZombiesContext *ct` | 自爆事件一次性 |
| D | `battle_zombies.c:1852` | `static void zombie_selfdestruct_explode(BattleZombiesContext *ct` | 自爆事件一次性 |
| D | `battle_zombies.c:1941` | `static void zombie_gene_payload(BattleZombiesContext *ctx, Zombi` | 基因突变事件一次性 |
| D | `battle_zombies.c:2334` | `static void zombie_hypno_ice_death(BattleZombiesContext *ctx, Zo` | 死亡事件一次性 |
| D | `wave_events.c:59` | `static void rune_guardian(Game *g, const BattleWaveEffects *fx)` | 符文守护一次性给甲，低频 |
| D | `wave_events.c:97` | `static void rune_apply(Game *g, const BattlePlantEffects *pfx)` | 符文事件一次性全场，低频 |
| E | `battle.c:718` | `static void zombie_groan_update(float dt)` | 每池槽音频计时，按槽位索引天然 O(n)，别动 |
| E | `battle_render.c:1113` | `static void draw_garlic_effects(const Game *world)` | 遍历所有大蒜特效，全池是语义要求 |
| E | `battle_render_order.c:33` | `int battle_zombie_draw_order(const Zombie zombies[ZOMBIE_COUNT],` | 每帧绘制排序本身就要全池 + 建链表，索引无意义 |

COUNTS {'A': 19, 'B': 8, 'C': 25, 'D': 13, 'E': 3}
A+B by file {'battle/battle_plants.c': 14, 'battle/battle_projectiles.c': 7, 'battle/battle_world.c': 2, 'battle/battle_zombies.c': 3, 'battle/battle_gloom.c': 1}
