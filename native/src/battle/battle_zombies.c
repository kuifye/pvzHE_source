#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "zombie_walk_policy.h"
#include "battle_internal.h"
#include "battle_umbrella.h"
#include "battle_hit_flash.h"   /* 受击闪亮每帧递减 */
#include "zombie_pool_tick.h" /* T10: same live-entity iterator in Vita and host */
#include "audio_sfx.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "battle_projectiles.h"
#include "battle_plants.h"
#include "battle_plant_life.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"
#include "orig/td_dancer.h"
#include "battle_damage.h"
#include "battle_burn.h"     /* v94 火豌豆燃烧/红热计时 */
#include "battle_frost.h"    /* v303 冰焰豌豆冻伤 10dps x 4s */
#include "battle_zombies.h"
#include "battle_zombie_boss.h"
#include "battle_zombie_vehicle.h"
#include "battle_zombie_special.h"
#include "battle_zombie_ability.h"
#include "battle_zombie_hypno_reaction.h"
#include "battle_zombie_vehicle_fire.h"
#include "battle_zombie_fire_projectile.h"
#include "battle_zombie_fire.h"
#include "battle_zombie_melee_target.h"
#include "battle_zombie_row_index.h"
#include "battle_zombie_melee_attack.h"
#include "battle_zombie_contact_special.h"
#include "battle_zombie_dancer.h"
#include "battle_zombie_pole.h"
#include "battle_night_rules.h"
#include "battle_zombie_aquatic.h" /* T38: water transitions / dolphin & snorkel contact */
#include "battle_zombie_bungee.h"
#include "zombie_imp_flight.h"
#include "battle_render.h"   /* v313：压扁残影（抓帧 + 入池） */
#include "boss_classic.h"
#include "battle_common.h"
#include "zombie_pogo.h"
#include "battle_garlic.h"
#include "zombie_special_action.h"
#include "plant_behavior.h"   /* v279：pb_explode_fuse 判一次性爆炸植物 */
#include "zombie_fire_policy.h"   /* v85 植物僵尸 FireComponent 参数表 */
#include "battle_world.h"         /* v125 向日葵僵尸产阳光：battle_world_spawn_sun */
#include "battle_map.h"          /* v190 亡语坑洞：水域行不留坑 */
#include "zombie_crater_art.h"    /* v190 坑洞图集格号（生成物） */
#include "battle_izm.h"           /* v193 我是僵尸：走到最左端改吃脑子 */
#define DANCER_RISE_SEC 1.5f

/* ---- v225 巨人半血抛小鬼（Fire = 原版 anim_throw）----
 * 原作 TowerDefenseZombieGargantuarBase 三段：
 *   ① 半血 DamagePointReach("ThrowImp") 只置 impThrowFlag（= throw_pending）
 *   ② IdleProcessing / WalkProcessing 调 Fire()：SetAnimation("Fire")，
 *      剪辑播到第 25 帧（绝对 129）的 fire 事件
 *   ③ fire 事件里 SetImpFilter() + SpawnImp()：小鬼从 impSpawnSlot 起飞，
 *      落点 landingGridMin=3 / landingGridMax=5（格），时长按 GetFallTime()
 * 这里把 ② 做成 throw_t 独占整帧，③ 在事件帧当帧结算。
 *
 * v271（维护者 2026-11-14「投掷距离好像短了」）：3~5 是**绝对地图列**，
 * 不是「巨人前方 3~5 格」。原作 ImpThrowerComponent.SpawnImp() 里
 *   num2 = GD.RandRange(GetMapCellPos(new Vector2I(landingGridMin,0)).X,
 *                       GetMapCellPos(new Vector2I(landingGridMax,0)).X);
 * 而 TowerDefenseManager.GetMapCellPos() = gridBeginPos + (gridPos - 1) * gridSize
 * （gridPos 是 1-indexed，返回格子**左上角**），所以落点恒在草坪左侧第
 * 3~5 列的左边缘之间，与巨人当下站哪完全无关。v225 把它读成相对距离
 * 「z->x - 3~5 格」，巨人还在右侧时落点就被推到更靠右（离屋子更远），
 * 看起来就是「扔得不够远」。移植侧对应 W2SX(GRID_X + (col - 1) * CELL_W)。
 * 只有 Sandbox 模式才把 num2 镜像成相对距离（TowerDefenseBattleProcessSandbox
 * 那一支），正式关卡不走。 */
/* T37: shared hypnotize-effect flags are in battle_zombie_hypno_reaction.h. */
/* ---- 蹦极时序（v75）----
 * 取自 TowerDefenseZombieBungi.cs：
 *   Spawn()                     base.z = 600
 *   CompleteDropPresentationAsync  先 1.0s 准星 + 1.0s 尖叫等待（skipBungeeTarget
 *                              时跳过），再 1.0s Tween 本体降到地面
 *   IdleProcessing              waitTimer < 3.0 秒才转 ToGrab
 *   GrabEntered                 SetAnimation("Grab", loop:false, 0.2)
 *   RiseEntered                 canBlock ? 1.5 : 0.75 秒升回 600
 * 这里把「准星 + 尖叫」两段表现合并进下降段（native 没有准星精灵），
 * 本体下降仍用原作 Tween 的 1.0s；总节奏与原作一致量级。 */
/* v152：催眠蹦极抓到植物后停留 10 秒才偷走（用户口径）。
 * 这 10 秒里植物处于永久沉睡，不攻击不产阳光。 */
/* v190：蹦极落地前的尖叫。原作 CompleteDropPresentationAsync 播
 * FOLEY_BUNGEE_SCREAM，随机两条变体；spawn 里就要用，所以定义在文件头。 */
static const char *const zombie_bungee_scream[2] = { "BungeeScream", "BungeeScream2" };
typedef struct {
    Game *world;
    const TowerDefenseLevelConfig *level;
    const BattleZombieEffects *effects;
    int night_warmth_count;
    unsigned char night_plant_heat[GRID_MAX_ROWS][GRID_MAX_COLS];
    int night_warmth_slots[ZOMBIE_COUNT];
} BattleZombiesContext;

/* v190：前置声明。zombie_crater_leave() 在 582 行就被调用、定义在 1261 行，
 * 以前靠隐式声明（GCC 只警告），MSVC 会报「重复定义、基类型不同」。 */
static void zombie_crater_leave(BattleZombiesContext *ctx, Zombie *z);
/* v-next：取本只僵尸的个体步速系数。0/负值 = 尚未抽签（存档读入、
 * 变形等未走 spawn 的路径），退化为 1.0 保持旧行为，不影响正确性。 */
static inline float zwalk_var_of(const Zombie *z) {
    return (z && z->walk_var > 0.0f) ? z->walk_var : 1.0f;
}
/* 自爆（v63）前向声明：定义在 zombie_walk 之前（那里 zdef/zombie_hurt_plant 已就绪），
 * 但 spawn（上方）与 zombie_try_death（更早）也要用到，故先声明。 */
typedef struct { const char *name; float range_x, range_y; float hurt; int timed; } ZombieSelfdestructDef;
static const ZombieSelfdestructDef *zombie_selfdestruct_def(const Zombie *z);
static void zombie_selfdestruct_explode(BattleZombiesContext *ctx, Zombie *z);
/* v126：基因小丑（JackGene）与玩偶匣共用一根引信，到点先做 3x3 基因突变
 * 再爆炸，故自爆通道要能调用突变结算（定义在下方 zombie_try_gene 段）。 */
static void zombie_gene_payload(BattleZombiesContext *ctx, Zombie *z);
/* v125 产阳光（ProduceComponent）：表定义在僵尸更新段，但 spawn 里就要
 * 查一次索引缓存到 Zombie.produce_id，所以类型与查表函数先声明在这里。 */
typedef struct { const char *zombie; float interval; int value; } ZombieProduceDef;
static int zombie_produce_index(const char *name);
static float zombie_produce_interval(int produce_id);
/* v196：召唤/护盾系的周期能力。定义在 necro 之后，但 spawn 里要先按名字
 * 取首次施法延迟缓存到 Zombie.ability_t，所以先声明在这里（缺了这句
 * MSVC 会按隐式 int 声明编译过，返回值直接变成垃圾）。 */
/* T36: declaration moved to battle_zombie_ability.h. */
static int ptype_by_name(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (strcmp(TD_PLANTS[i].saveName, name) == 0) return i + 1;
    return 0;
}

int plant_is_zombie_target(int type) {
	const TowerDefensePlantRow *r = pdef(type);
	if (!r) return 1;
	/* 漂浮类（physique & COFFEE=8：咖啡伞/阳光豆/咖啡豆）：
	 * 它浮在格子上方，僵尸从**下面**走过去，永远不把它当啃食目标。
	 *
	 * 为什么不能只靠 maskFlags：这类植物 mask=2、普通僵尸 collisionFlags=1，
	 * 1&2=0 本来就不相交；但数据表里 PlantMoonGodBean / PlantTabooBean
	 * 的 physique 位是 0、只留 mask=2，说明这两个字段并不是总同步。
	 * 这里按「物理类型」再挡一层，语义才是"漂浮"本身。 */
	if (r->physiqueTypeFlags & 0x008) return 0;
	if (r->maskFlags == 0) return 1;
	return pb_can_be_eaten(type);
}

/* ---- v289：免伤目标（能被打，但不掉血）--------------------------------
 * 【原版口径】PVZ-XPLAT 的 Zombie.cpp:6323 CanTargetPlant() 从头到尾**没有**
 * 把灰烬 / 上膛土豆雷 / 起跳倭瓜排除在攻击目标之外；保护写在别处：
 *   Zombie.cpp:7046 Eat()：StartEating() 之后，对樱桃/辣椒/毁灭菇/寒冰菇/
 *     魅惑菇 / 无敌态花盆莲叶 / SQUASH_LOOK / SQUASH_PRE_LAUNCH 以及
 *     「非 NOTREADY 的土豆雷」直接 return —— 咬得到，但一血不掉；
 *   Plant.cpp:2346 Squish()：被砸/被碾时这些植物走 DoSpecial() 就地引爆，
 *     而不是 mSquished = true 压扁消失。
 * 即原版是「可攻击 + 无敌」，不是「不可攻击」。移植版 v139 把杂交版
 * IsBiteImmune() 误当成索敌黑名单（plant_bite_immune 用在索敌里），于是
 *   · 巨人的 v91 前向索敌找不到上膛土豆雷，根本不挥锤；
 *   · 冰车碾压又把上膛土豆雷 plant_destroy() 掉，把接触引爆整发吞掉。
 * 这正是用户 2026-11-14 报的两个现象。
 *
 * v289 起这两个函数**不再参与索敌过滤**，只作为「免伤」判据：
 *   plant_blocks_bite = 上膛土豆雷 + 整个 squash 序列
 *   plant_bite_immune = 上面并集 + 引爆演出 / 引信中的一次性爆炸植物
 * 承伤侧同一道门在 battle_plant_life.c::plant_apply_damage()，两边口径
 * 必须逐条对齐：asleep 门只挡「灰烬 / 倭瓜」那一支（原版 Eat() 里
 * `if (jalapeno/.../SQUASH_LOOK) { if (!mIsAsleep) return; }` 带门，而
 * `if (POTATOMINE && mState != NOTREADY) return;` 不带门）。
 * 砸击命中上膛土豆雷的强制引爆在 zombie_smash_resolve()，碾压不销毁
 * 免伤株在 zombie_update_crush()。
 * 例外：pole_lookahead() 的撑杆跳起跳检测仍用 plant_blocks_bite 排除 ——
 * 那问的是「前方有没有障碍要跳」而不是「能不能攻击」，动它会打乱
 * v166 校准过的起跳点，本次不动。
 *
 * ⚠ battle_plants.c:3976 与 battle_internal.h:750 里「上膛后僵尸不再把它当
 * 目标 / 不可被啃 / 不可被碾压」是 v289 之前的旧口径，按本段理解。 */
static int plant_blocks_bite(const Plant *q) {
    if (!q || !q->used) return 0;
    /* 土豆雷：上膛后不可被啃（PotatoComponent.ProtectsFromBites）。 */
    if (pb_is_potato_mine(q->type) && q->armed) return 1;
    /* 倭瓜：整个 squash 序列都不可被啃 / 不可被砸。旧代码在索敌里只排除
     * phase2 或 elapsed>=0.75f，起跳前那 0.75 秒仍会被啃掉 —— 用户报的
     * 「倭瓜在动作中被啃掉」就是这个洞。idle 等待目标时 phase=0，原作
     * running=false，仍可被啃，这点保持不变。 */
    if (q->squash_phase) return 1;
    return 0;
}

/* v289：免伤判据（不再用于索敌过滤）。额外覆盖 ExplodeComponent.ProtectsFromBites。
 * 移植侧把原作 "explode.explode" 状态拆成两段：
 *   exploding=1       有 Explode 素材时的动画演出（引信归零后由
 *                     plant_update_one 早退接管，播完才结算伤害）
 *   explode_timer>0   无素材时以 fuse 倒计时代替同一段演出
 * pb_explode_fuse() 只对一次性爆炸型（非土豆雷）返回 >0，其余恒 0，
 * 所以不会误保护普通植物。以前这两段都不设防：樱桃/辣椒种下到炸开
 * 之间被僵尸啃死就 plant_destroy() 掉，演出中断、伤害永远不结算。 */
static int plant_bite_immune(const Plant *q) {
    if (plant_blocks_bite(q)) return 1;
    if (!q || !q->used) return 0;
    /* v327：躺倒的壳也不吃碾压 / 砸击。碾压走 battle_zombie_vehicle_crush()
     * 的 plant_immune 门（不靠索敌、逐格扫车头覆盖的格），这里不拦就会被
     * plant_destroy(PLANT_DIE_CRUSH) 掉，30 秒复活流程直接断在半路。
     * 与索敌侧的 holo_down 跳过同源：一趟车 / 一锤从壳上过去，什么都不发生。 */
    if (q->holo_down) return 1;
    /* v279：睡着的植物不进入「引爆中」状态。
     * 白天种下的蘑菇（毁灭菇等灰烬型）落位时 explode_timer 已经等于引信
     * 全长，而 plant_update_one() 在 `if (p->asleep) return;` 就早退，
     * 引信永远不递减 —— 于是 explode_timer 恒 > 0，僵尸每次索敌都把它
     * 当成「正在引爆、免啃」，睡着的灰烬蘑菇反而谁也打不到。
     * 原版 CanRunAbility() 要求 !instance.sleep，ExplodeComponent 不跑，
     * 自然不进 explode.explode 状态，僵尸照常啃；所以这里用 asleep 把
     * 「引信计时中」这一支整体挡掉。被咖啡豆唤醒后 explode_timer 仍在，
     * 立刻进入正常引爆流程，与原版一致。 */
    if (q->asleep) return 0;
    if (q->exploding || q->explode_timer > 0.0f) return 1;
    return 0;
}



/* 撑杆跳的「当前检测区」植物（v166）。
 * 原作 TowerDefenseZombiePolevaulter.RunProcessing 的起跳条件是
 *   _attackComponent2.HasAttackGridTargetCandidates()
 * （character.attack.1）；AttackComponent.TryGetCheckAreaWorldRect()
 * 以 parent.gridPos（僵尸**当前格**）为中心取 (_checkAreaGridRadius*2+1)
 * 格矩形，撑杆跳这条的半径是 0 —— 也就是只看当前格，不是「前方一格」。
 *
 * 早先这里多扫了 col-1，把起跳点提前了整整一格：起跳时僵尸距植物中心
 * ≈ +1.83 格（132.6px），而 Jump 播完只减 S(POLE_JUMP_ADVANCE)=151
 * 世界单位 ≈ 136.9px = 1.887 格，落点几乎正好压在植物中心，zombie_col
 * 仍算在植物所在格 → 落地后回头啃同一株，就是「有时候跳不过植物」。
 * 收紧到当前格后起跳点 ≈ +0.82 格（59.6px），落点稳定落进左边一格。
 * 跳跃期间逻辑 x 不动，所以 check 帧撞高个植物也用这一格，且不会再被
 * 「前方一格的高坚果」误拦（那只根本不是本次的跳跃目标）。 */
static Plant *pole_lookahead(BattleZombiesContext *ctx, const Zombie *z, int col, int *out_col) {
    if (out_col) *out_col = col;
    if (col < 0 || col >= COLS) return NULL;
    for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
        Plant *q = &ctx->world->plants[z->row][col][sl];
        if (!q->used) continue;
        if (q->floating || sl == TD_SLOT_AIR) continue;
        if (!plant_is_zombie_target(q->type)) continue;
        if (plant_blocks_bite(q)) continue;
        return q;
    }
    return NULL;
}

static float zombie_draw_h(const Zombie *z) {
    const TowerDefenseZombieDef *zd = zdef(z);
    float bh = 166.0f;
    if (zd->physique >= TD_ZP_HUGE)         bh = 258.0f;
    else if (zd->physique == TD_ZP_VEHICLE) bh = 140.0f;
    else if (zd->physique == TD_ZP_SMALL)   bh = 100.0f;
    float hz = zombie_sprite_world_h(z->type);
    /* v166：小僵尸大麻烦掉落的头颅 / 断肢要跟身体同比例缩小。
     * 原版 Zombie::OverrideParticleScale() 用 mScaleZombie 缩掉落粒子；
     * 这里让 part_rect 的定位高度与 scale_for 的基准一起缩小，抛出瞬间
     * 就把 prt_scl / prt_w / prt_h / 起始坐标全部带上倍率，绘制侧不用改。
     * zombie_draw_h 只有 battle_zombies_throw_part 一个调用点。 */
    return S(hz > 0.0f ? hz : bh) * little_zombie_scale(g_level);
}

/* v166：战斗中「换类型」会按新僵尸的定义重设满血（魅惑菇召唤红眼巨人、
 * 基因小丑把周围变种成普通僵尸）。这两条路径不经过 battle.c 的
 * spawn_zombie()，所以生成时那次小僵尸 /4 缩放够不到，必须就地再算一次。
 * 普通关 hs=1.0，与旧行为逐位一致。 */
static void zombie_reset_hp_for_level(Zombie *z, const TowerDefenseZombieDef *d) {
    float hs = level_is_little_zombie(g_level) ? LITTLE_ZOMBIE_HP_SCALE : 1.0f;
    z->hp = z->max_hp = (d->hp + d->armor) * hs;
    z->armor_hp = d->armor * hs;
}

void battle_zombies_throw_part(Zombie *z, int which) {
    if (!z || which < 0 || which > 1) return;
    z->prt_live[which] = 0;
    if (!zombie_sprite_has_part(z->type, which)) return;
    float h = zombie_draw_h(z);
    float box[4];
    if (!zombie_sprite_part_rect(z->type, which, z->x,
                                 cell_bottom(z->row) - h, h, box))
        return;
    z->prt_x[which] = box[0];
    z->prt_y[which] = box[1];
    z->prt_scl[which] = zombie_sprite_scale_for(z->type, h);
    float sc = (z->prt_scl[which] > 0.0f) ? z->prt_scl[which] : 1.0f;
    z->prt_w[which] = box[2] / sc;
    z->prt_h[which] = box[3] / sc;
    if (which == ZS_PART_HEAD) {
        z->prt_vx[which] =  S(112.0f);
        z->prt_vy[which] = -S(198.0f);
        z->prt_rv[which] =  4.2f;
    } else {
        z->prt_vx[which] =  S(82.0f);
        z->prt_vy[which] = -S(162.0f);
        z->prt_rv[which] =  6.2f;
    }
    z->prt_rot[which] = 0.0f;
    z->prt_t[which]   = 0.0f;
    /* v137：碎片版本 = 抛出瞬间的头部外观，不是「现在」的外观。
     * 死亡后 GROSSOUT 段会结束、胡子彩蛋开关也可能被切掉，靠现场读
     * 状态会出现「顶着恶心脸却掉普通头 / 有胡子却掉光下巴」。 */
    {
        unsigned int vis = zombie_sprite_global_visual()
                           & (ZVIS_MUSTACHE | ZVIS_WATER);
        if (z->garlic.phase == GARLIC_PHASE_GROSSOUT) vis |= ZVIS_GROSSOUT;
        z->prt_visual[which] = (unsigned char)vis;
    }
    z->prt_live[which] = 1;
}

void battle_zombies_update_parts(Zombie *z, float dt) {
    for (int k = 0; k < 2; k++) {
        if (!z->prt_live[k]) continue;
        z->prt_t[k] += dt;
        if (z->prt_live[k] == 1) {
            z->prt_vy[k] += S(780.0f) * dt;
            z->prt_x[k]  += z->prt_vx[k] * dt;
            z->prt_y[k]  += z->prt_vy[k] * dt;
            z->prt_rot[k] += z->prt_rv[k] * dt;
            float ground = cell_bottom(z->row);
            float bottom = z->prt_y[k] + z->prt_h[k] * z->prt_scl[k];
            if (bottom >= ground) {
                z->prt_y[k] -= (bottom - ground);
                z->prt_live[k] = 2;
                z->prt_t[k] = 0.0f;
                z->prt_vy[k] = 0.0f;
                z->prt_vx[k] *= 0.45f;      /* 落地擦地滑一小段 */
                z->prt_rv[k] *= 0.25f;
            }
        } else {
            z->prt_x[k]   += z->prt_vx[k] * dt;
            z->prt_rot[k] += z->prt_rv[k] * dt;
            z->prt_vx[k] *= (1.0f - 3.5f * dt);
            z->prt_rv[k] *= (1.0f - 4.5f * dt);
            if (z->prt_t[k] > 1.2f) z->prt_live[k] = 0;
        }
    }
}

static int dancer_slot_available(BattleZombiesContext *ctx, Zombie *z, int slot) {
    if (slot == 0 && (z->row <= 0 || !line_ok(ctx->level, z->row - 1))) return 0;
    if (slot == 1 && (z->row >= ROWS - 1 || !line_ok(ctx->level, z->row + 1))) return 0;
    if (slot == 3 && z->x + S(CELL_W * 1.25f) >= LAWN_RIGHT_S + 20.0f) return 0;
    return battle_zombie_resolve(ctx->world->zombies, z->dancer_slots[slot]) == NULL;
}

static int dancer_has_vacancy(BattleZombiesContext *ctx, Zombie *z) {
    for (int slot = 0; slot < 4; ++slot)
        if (dancer_slot_available(ctx, z, slot)) return 1;
    return 0;
}

static void dancer_record_spawn(BattleZombiesContext *ctx, Zombie *owner, int slot, int idx) {
    if (idx < 0 || idx >= ZOMBIE_COUNT) return;
    Zombie *child = &ctx->world->zombies[idx];
    child->rise_t = DANCER_RISE_SEC;
    child->night_fire_dancer = battle_night_is_fire_disco(zdef(owner)->name);
    owner->dancer_slots[slot] = battle_zombie_handle(ctx->world->zombies, idx);
    child->dancer_owner = battle_zombie_handle(ctx->world->zombies, (int)(owner - ctx->world->zombies));
}

/* 四槽位伴舞落点：槽 0/1 上下行同 x，槽 2/3 同行 ±1.25 格，空槽才补。
 * 原作 TowerDefenseZombieDisco.SpawnDancer() 与
 * TowerDefenseZombieDiscopaper.SpawnDancer():521-536 用的是同一套落点与
 * 「!IsInstanceValid(dancerList[slot])」判重，故抽成共用函数，让舞王家族
 * 与读报迪斯科暴走共用一份，不各写一遍。 */
static void spawn_backup_slots(BattleZombiesContext *ctx, Zombie *z, int bt) {
    if (bt <= 0) return;
    float off = S(CELL_W * 1.25f);
    /* 槽 0 = 上一行同 x */
    if (dancer_slot_available(ctx,z,0)) {
        int idx = ctx->effects->plants->spawn_zombie(bt, z->row - 1, z->x);
        dancer_record_spawn(ctx,z,0,idx);
    }
    /* 槽 1 = 下一行同 x */
    if (dancer_slot_available(ctx,z,1)) {
        int idx = ctx->effects->plants->spawn_zombie(bt, z->row + 1, z->x);
        dancer_record_spawn(ctx,z,1,idx);
    }
    /* 槽 2 = 同行 x - 1.25 格（往左，即更靠房子） */
    if (dancer_slot_available(ctx,z,2)) {
        float xl = z->x - off;
        int idx = ctx->effects->plants->spawn_zombie(bt, z->row, xl);
        dancer_record_spawn(ctx,z,2,idx);
    }
    /* 槽 3 = 同行 x + 1.25 格（往右，即更靠出生点） */
    {
        float xr = z->x + off;
        if (dancer_slot_available(ctx,z,3)) {
            int idx = ctx->effects->plants->spawn_zombie(bt, z->row, xr);
            dancer_record_spawn(ctx,z,3,idx);
        }
    }
}

static void spawn_dancer_backups(BattleZombiesContext *ctx, Zombie *z, const TowerDefenseDancerDef *dd) {
    spawn_backup_slots(ctx, z, ztype_by_name(dd->backup));
}

static void zombie_cherry_explode(BattleZombiesContext *ctx, Zombie *z) {
    int cr = z->row;
    int cc = zombie_col(z->x);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *t = &ctx->world->zombies[i];
        if (!t->used || t->hypno) continue;
        if (t->air) continue;
        if (abs(t->row - cr) > 1) continue;
        if (abs(zombie_col(t->x) - cc) > 1) continue;
        ctx->effects->plants->damage_zombie(t, 100.0f);
    }
}

/* v193f：海豚系（ZombieDolphinrider / DolphinDC / DolphinMJ /
 * ZombieDolphiSN）。注意 **不能** 用 "ZombieDolphin" 前缀匹配 ——
 * "ZombieDolphiSN" 在第 13 个字符上是 'S' 而不是 'n'，会比不出来。 */

/* ---- v279 水陆适配（维护者 2026-11-14）----------------------------------
 * 现象：泳圈 / 潜水 / 海豚僵尸会出现在草地行，冰车与其它载具会开进水池。
 *
 * 原版依据（PVZ-XPLAT Lawn/Board.cpp:2609-2660）：
 *   · IsZombieTypePoolOnly()：只有 ZOMBIE_SNORKEL / ZOMBIE_DOLPHIN_RIDER
 *     是「只能在水里」；
 *   · RowCanHaveZombieType()：水面行只刷 ZombieTypeCanGoInPool() 白名单里的
 *     11 种（普通/路障/铁桶/旗帜/潜水/海豚/各类植物头）；
 *     非水面行反过来不刷 pool-only 的那两种。
 *
 * 移植侧**只收口维护者点名的两类错位**，其余维持现状 —— 若照原版白名单
 * 全面收紧，泳池关的强度会整体变化（杂交版大量 ZombieNormal* 变体并不在
 * 原版 11 种里），那不是这次要修的东西。
 *   pool_only（只能水路）：泳圈 ZombieDuck* / 潜水 ZombieSnorkle* /
 *                          海豚 ZombieDolphi*（含 DolphinriderGatlingPea）
 *   land_only（只能陆地）：图鉴里标「类型：车辆」的全部条目 —— 冰车
 *                          Zamboni*、投石车 Catapult*·Catapow*、小鬼投石车
 *                          Imppult、扶梯投石车 LadderPult、气球车
 *                          Balloonpult、床车 Bed、电磁拖车 Magnetron、
 *                          雪橇队 *Bobsled*、白天鹅 SwanRider、飞行载具 Aircraft
 * 找不到合格行时**原样返回**：关卡数据里根本没有对应地形时，宁可照旧
 * 生成，也不要让整波僵尸凭空消失。 */
static int zombie_name_pool_only(const char *name) {
    if (!name) return 0;
    return !strncmp(name, "ZombieDuck", 10) ||
           !strncmp(name, "ZombieSnorkle", 13) ||
           battle_zombie_aquatic_name_has_dolphin(name);
}

static int zombie_name_land_only(const char *name) {
    if (!name) return 0;
    /* 车队名单按《僵尸图鉴》里「类型：车辆」的条目逐条核对过：
     *   雪橇车 ZombieZamboni*        投石车 ZombieCatapult / ZombieCatapow
     *   小鬼投石车 ZombieImppult     扶梯投石车 ZombieLadderPult
     *   气球车 ZombieBalloonpult     床车 ZombieBed
     *   电磁拖车 ZombieMagnetron     雪橇队 Zombie*Bobsled*
     *   白天鹅 ZombieSwanRider（升空前是车）  飞行载具 ZombieAircraft
     * 骑鸭 ZombieDuckRider 也标着「车辆」，但它是踩在水上的，归 pool_only。 */
    return strstr(name, "Zamboni") != NULL ||
           strstr(name, "Catapult") != NULL ||
           strstr(name, "Catapow") != NULL ||
           strstr(name, "Bobsled") != NULL ||
           strstr(name, "Aircraft") != NULL ||
           strstr(name, "Balloonpult") != NULL ||
           strstr(name, "Imppult") != NULL ||
           strstr(name, "LadderPult") != NULL ||
           strstr(name, "Magnetron") != NULL ||
           strstr(name, "SwanRider") != NULL ||
           strcmp(name, "ZombieBed") == 0;
}

int battle_zombies_fit_row(const TowerDefenseLevelConfig *lv, int rows,
                           const char *name, int row) {
    if (!lv || !name || rows <= 0 || td_zombie_is_air(td_zombie_find(name))) return row;
    int pool_only = zombie_name_pool_only(name);
    int land_only = zombie_name_land_only(name);
    if (!pool_only && !land_only) return row;
    if (row < 0 || row >= rows) return row;
    int is_pool = battle_map_row_is_water(lv, row);
    if (pool_only && is_pool) return row;
    if (land_only && !is_pool) return row;
    int want_pool = pool_only ? 1 : 0;
    int best = -1, best_d = rows + 1;
    for (int r = 0; r < rows; ++r) {
        if (battle_map_row_is_water(lv, r) != want_pool) continue;
        int d = (r > row) ? (r - row) : (row - r);
        if (d < best_d) { best_d = d; best = r; }
    }
    return best >= 0 ? best : row;
}

/* T25/phase 1: immutable spawn layout, core HP, base animation and tags.
 * Keep the initial two RNG calls (walk speed, anim offset) in this order. */
static void zombie_spawn_base(Zombie *z, const TowerDefenseZombieDef *d,
                              int type, int row, float x,
                              float (*random_float)(float,float)) {
    z->type = type;
    z->row = row;
    z->x = x;
    /* 血量 = 本体 + 护甲。护甲单独记一份剩余值：
     * 伤害先扣 armor_hp，扣光才扣本体（原作 Armor 是一个
     * 独立的 blood 条，ArmorHitpointsEmpty 时整块掉下来）。 */
    z->hp = z->max_hp = d->hp + d->armor;
    z->armor_hp = d->armor;
    z->speed = S(zombie_initial_walk_speed(d->name, d->speed));
    /* v-next：原版 PickRandomSpeed() —— 出生时为这一只抽一次步速系数。
     * 槽位复用时 begin_lifetime 的 memset 会清零并重抽，不会串号。 */
    z->walk_var = zombie_pick_walk_var(d->name, random_float);
    z->anim = random_float(0, 0.6f);
    if (!strcmp(d->name, "ZombieDisco")) {
        z->dance_state = 3; /* source MoonWalk before first Point */
        z->dance_intro_x = x;
        z->dance_intro_inside = x < LAWN_RIGHT_S;
        z->anim = 0.0f;
    }
    /* 可被磁力吸走的铁器：原作 MagnetComponent 只对金属护甲生效
     * （铁桶 / 铁门 / 梯子 / 头盔），路障是木头吸不动。 */
    z->armor = d->metal;
    /* v193f：海豚系一出场就骑着海豚（原作 _dolphin 默认 true）。 */
    z->dolphin = battle_zombie_aquatic_name_has_dolphin(d->name);
    /* 空中单位：collisionFlags 只有 OFF_GROUND(2) 的那些
     * ——气球 / 彩色气球 / 天使 / 小鬼云。
     * 它们的 maskFlags 也是 2，所以地面植物的子弹（collisionFlags
     * 不含 2）打不到，只有仙人掌/投手/香蒲这类能打空中。 */
    z->air = td_zombie_is_air(d);
    /* 专属行为标签（v43）：撑杆跳/跳跳/矿工。
     * 跳跳僵尸（Pogo）开局就在弹跳杆上（pogo=1），
     * 其余字段 memset 后为 0，按需在更新分支里置位。 */
    z->zbh = d->behave;
    if (z->zbh & TD_ZBF_DIGGER) z->dig = 1;
    /* v190：原作 TowerDefenseZombie.sizeUpNum 默认 2 —— 每只僵尸
     * 最多被 B 法师「强化」两次。begin_lifetime 的 memset 会清零，
     * 所以每次生成都要在这里重新落地一次（槽位复用同理）。 */
    z->size_up = 2;
    /* v164：读报迪斯科的报纸护甲 = 150，与 ZombiePaper /
     * PaperYeti / Paperball / GargantuarPaper 全系一致；连同
     * TD_ZBF_PAPER 行为位一起由 td_zombie.h 那一行给出，这里不再
     * 另写一份运行时影子数值（v163 硬编码的 500 已撤回）。
     * 上面的通用 spawn 已按 d->armor 填好 armor_hp / max_hp：
     * damage_common() 扣光护甲 -> Gasp -> 暴走 ->
     * zombie_try_gasp() 里召唤 4 只愤怒舞者，触发源就是表里的
     * armor + PAPER 位，不必在生成时特判这一只。 */
}

/* T25/phase 2: time-based component configuration. Preserve all random
 * phase draws before Bungee target selection and self-destruct timers. */
static void zombie_spawn_components(Zombie *z, const TowerDefenseZombieDef *d,
                                    float (*random_float)(float,float)) {
    /* v85 远程开火：植物僵尸的 fireInterval/fireNum/projectile 查一次表
     * 缓存到 fire_id（1-based），逐帧不再做字符串比较。初相位随机错开，
     * 免得同一波同类僵尸同帧齐射像一挺排枪。 */
    z->fire_id = zombie_fire_index(d->name) + 1;
    if (z->fire_id) {
        z->fire_cd = random_float(0.0f,
                ZOMBIE_FIRE_DEFS[z->fire_id - 1].interval * 0.5f);
        /* v196：投掷车的弹药数（0 = 无限）。打光后停火改碾压。 */
        z->fire_ammo = ZOMBIE_FIRE_DEFS[z->fire_id - 1].ammo;
    }
    /* v196：召唤/护盾系的首次施法时刻（原作都是「出场后先走一段，
     * 到点施法」；这里取整周期，避免一出生就在屏幕外放技能）。 */
    z->ability_t = battle_zombie_ability_first_delay(d->name);
    /* 友方向日葵类（ZombieNormalSunflower 等）产阳光：首产固定为
     * 种下后第 5 秒（杂交版口径，与植物侧 plant_update_sun 同口径），
     * 之后按整周期 produceInterval 走（produce_t 复位为 interval）。 */
    z->produce_id = zombie_produce_index(d->name) + 1;
    if (z->produce_id) {
        float iv = zombie_produce_interval(z->produce_id);
        /* produce_t = 距下次产出的秒数，直接预置成 5 即得「第 5 秒首产」；
         * interval<=5 的极端情形退化为整周期起算，避免首产反而晚于后续。 */
        z->produce_t = (iv > 5.0f) ? 5.0f : iv;
        if (z->produce_t < 1.0f) z->produce_t = 1.0f;
    }
    /* v125 辣椒僵尸：出场计时 time = RandRange(25,30)，走满就把
     * 自己这一行烧穿（TowerDefenseZombieNormalJalapeno.BatchUpdate）。 */
    if (!strcmp(d->name, "ZombieNormalJalapeno"))
        z->jala_t = random_float(25.0f, 30.0f);
    /* v125 辣椒火炬僵尸：同套整行自爆，计时更快（7~10s） */
    if (!strcmp(d->name, "ZombieNormalJalatorch"))
        z->jala_t = random_float(7.0f, 10.0f);
    /* v125 毁灭菇僵尸：同一套出场计时，time = RandRange(25,30) */
    if (!strcmp(d->name, "ZombieNormalDoomShroom"))
        z->doom_t = random_float(25.0f, 30.0f);
}

/* T25/phase 3: Bungee geometry/target reservation is a world mutation.
 * It must run after the ordinary component fields have been initialized. */
static void zombie_spawn_bungee(Game *world, Zombie *z,
                                const TowerDefenseZombieDef *d,
                                float (*random_float)(float,float)) {
    /* 蹦极（v75）：波次统一从 spawnColStart（草坪右缘外）刷怪，
     * 照搬会让 Bungi 像普通僵尸一样从右边走进来 —— 这是本次修的
     * 表现错误。原作 Spawn() 不看波次 x，而是扫描 Plant 组随机挑
     * 一株可收集的植物，把自己定位到那格头顶、z=600。 */
    if (z->zbh & TD_ZBF_BUNGEE) {
        /* v161：数组容量必须用编译期上限，COLS 已是运行时函数。 */
        int cand_r[MAX_ROWS * GRID_MAX_COLS], cand_c[MAX_ROWS * GRID_MAX_COLS], n = 0;
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                int has_plant = 0;
                for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                    if (world->plants[r][c][sl].used) { has_plant = 1; break; }
                }
                if (!has_plant) continue;
                /* 原作 Spawn() 排除已被同组 Bungi 占掉的 gridPos，
                 * 避免两只蹦极叠在同一格抢同一株植物。 */
                int taken = 0;
                for (int k = 0; k < ZOMBIE_COUNT; k++) {
                    const Zombie *o = &world->zombies[k];
                    if (o != z && o->used && (o->zbh & TD_ZBF_BUNGEE) &&
                        (o->bungi_state <= 2 || o->bungi_state == 4) && o->row == r && o->bungi_col == c) {
                        taken = 1; break;
                    }
                }
                if (!taken) { cand_r[n] = r; cand_c[n] = c; n++; }
            }
        }
        if (n > 0) {
            int pick = (int)random_float(0.0f, (float)n);
            if (pick >= n) pick = n - 1;
            z->row = cand_r[pick];
            z->bungi_col = cand_c[pick];
        } else {
            /* 场上没植物：原作直接 Destroy()。这里保留完整降落→升回
             * 演出再离场（空手），免得玩家看到「刷了怪却什么都没出现」，
             * 也不会有僵尸凭空卡在场上。 */
            z->bungi_col = COLS / 2;
        }
        z->bungi_row = z->row;
        z->x = cell_cx(z->bungi_col);
        z->bungi_z = BUNGI_TOP_Z;
        z->bungi_state = 0;
        z->bungi_t = 0.0f;
        z->bungi_all = (strstr(d->name, "BungiSP") != NULL ||
                        strstr(d->name, "BungiBin") != NULL);
        z->eating = 0;
        /* v190：蹦极的招牌尖叫。原作
         * TowerDefenseZombieBungi.CompleteDropPresentationAsync()
         * 在准星落下那一段播 FOLEY_BUNGEE_SCREAM（两条变体随机），
         * 移植版一直没接，于是它整段演出都是静音的。
         * 我们的 Drop 段（BUNGI_DROP_SEC=1.0s）就是那段表现，
         * 所以在这里播一次，正好在它从画面上方落下的同时响。 */
        audio_sfx_play_names(zombie_bungee_scream, 2);
    }
}

/* T25/phase 4: lifetime-specific flags after Bungee setup. Self-destruct
 * uses exactly one timer if it also carries the genetic payload. */
static void zombie_spawn_final(Game *world, Zombie *z, int type,
                               float (*random_float)(float,float)) {
    /* 计时自爆（v63）：Jackbox 出场 RandRange(9,20) 秒后主动 ToBomb 自爆。
     * 原作 TowerDefenseZombieJackbox：time = GD.RandRange(9.0, 20.0)，
     * 每帧 timer += delta，timer >= time 时 SendStateEvent(ToBomb) -> CreateEffect。 */
    if ((z->zbh & TD_ZBF_SELFDESTRUCT) && zombie_selfdestruct_def(z)
        && zombie_selfdestruct_def(z)->timed)
        z->self_t = random_float(9.0f, 20.0f);
    if (z->zbh & TD_ZBF_POGO) z->pogo = 1;
    /* 撑杆跳僵尸出生就在 Run（助跑）状态：原作 Walk() 被 override 成
     *   jumpOver ? ToWalk : ToRun
     * jumpOver 初始 false，所以第一次进 Walk 就直奔 Run。
     * 它跑到植物面前才起跳，跳过之后才转真正的 Walk。 */
    if (z->zbh & TD_ZBF_POLE) z->pole_state = 1;
    /* 独立外观变体（v46）：出生时刻按帧序号 + 类型挑一个 walk 变体，
     * 让同一种僵尸的走路姿态略有差异（Walk1 / Walk2…）。
     *
     * v182：梯子族例外 —— 它们的两个变体不是「姿势差异」，而是
     * **有梯子 / 没梯子**两套动作。随机挑会让一半僵尸出场就没梯子，
     * 还会和 ZS_EAT 的条目顺序打架（见 zs_pick 里的说明）。
     * 这里固定 0 = 扛着梯子，梯子掉了再由 battle_damage 置 1。 */
    if (zdef(z)->name && !strncmp(zdef(z)->name, "ZombieLadder", 12))
        z->zvar = 0;
    else
        z->zvar = (world->frames + type) & 1;
    /* 土豆雷矿工（v64）：出土后才开始上膛，地下阶段 mine_t=-1 不参与判定。 */
    z->mine_t = -1.0f;
    /* 寒冰菇冰车（v65）：出场 RandRange(25,30) 秒后全场冻结植物。 */
    if (z->zbh & TD_ZBF_COLDFIELD) z->cold_t = random_float(25.0f, 30.0f);
    /* 基因炸弹（v65）：出场 RandRange(9,20) 秒后 3x3 基因突变。
     * v126：基因小丑同时带 SELFDESTRUCT，必须和玩偶匣共用同一根
     * 引信（self_t），否则两个独立随机计时器会让「突变」和「爆炸」
     * 错帧甚至只发生一个（先执行的那个把实体销毁了）。 */
    if (z->zbh & TD_ZBF_GENE)
        z->gene_t = z->self_t > 0.0f ? z->self_t : random_float(9.0f, 20.0f);
}

static int zombie_spawn(Game *world, float (*random_float)(float,float),
                        int type, int row, float x, int frozen_arrival) {
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        if (!world->zombies[i].used) {
            Zombie *z = &world->zombies[i];
            if (!battle_zombie_begin_lifetime(z, &world->zombie_sequence)) return -1;
            /* 槽位复用：清掉穿透弹对旧实体的命中位（hitmask 只记下标，无 generation）。
             * 不清的话，新僵尸会顶着上一只的「已命中」标记被穿透弹漏打。 */
            battle_projectiles_forget_zombie(world->bullets, i);
            const TowerDefenseZombieDef *d = zdef_of(type);
            if (!frozen_arrival && battle_is_dave_chapter_six(g_level)) {
                const char *replacement = battle_night_spawn_replacement(d->name,
                    d->behave & TD_ZBF_BUNGEE, d->behave & TD_ZBF_DANCER,
                    &world->night_football_count);
                if (replacement) {
                    d = td_zombie_find(replacement);
                    type = (int)(d - TD_ZOMBIE_DEFS);
                }
            }
            /* T25: four stages preserve original side-effect/RNG order. */
            zombie_spawn_base(z, d, type, row, x, random_float);
            zombie_spawn_components(z, d, random_float);
            zombie_spawn_bungee(world, z, d, random_float);
            zombie_spawn_final(world, z, type, random_float);
            z->night_frozen_arrival = frozen_arrival;
            if (frozen_arrival) {
                /* Walk in normally, then freeze at a visible point near the right edge. */
                float depth = battle_night_arrival_depth(random_float(0.0f, 1.0f));
                z->night_arrival_stop_x = LAWN_RIGHT_S + 24.0f - S(CELL_W * depth);
            } else if (battle_is_dave_chapter_six(g_level) &&
                !battle_night_zombie_immune(d->name, td_zombie_is_vehicle(d))) {
                if (!strncmp(d->name, "ZombieFootball", 14)) {
                    /* 满血橄榄球的计时按个体减速后的步速对齐到底线附近。 */
                    float distance = fmaxf(S(CELL_W), x - (W2SX(MOWER_WORLD_X) - 26.0f));
                    float pace = z->speed * zwalk_var_of(z) * FREEZE_SLOW_MULT;
                    z->night_cold_limit = distance / fmaxf(1.0f, pace) *
                                          random_float(0.90f, 1.04f);
                } else {
                    z->night_cold_limit = NIGHT_ZOMBIE_FREEZE_SEC * random_float(0.85f, 1.15f);
                }
            }
            return i;
        }
    }
    return -1;
}
int battle_zombies_spawn(Game *world, float (*random_float)(float,float),
                         int type, int row, float x) {
    return zombie_spawn(world, random_float, type, row, x, 0);
}

int battle_zombies_spawn_frozen(Game *world, float (*random_float)(float,float),
                                int type, int row, float x) {
    return zombie_spawn(world, random_float, type, row, x, 1);
}

/* State helpers return one only when they consume this entity update.
 * Fall-through states deliberately keep later movement/push/boundary phases. */
static int zombie_try_death(BattleZombiesContext *ctx, Zombie *z, float dt) {
            /* v82：大蒜演出期间被灰烬/其它来源打死，不要留着半截演出状态，
             * 否则死亡动画会被 zombie_try_garlic 独占、头也不掉了。 */
            if (z->dying || z->hp <= 0.0f) garlic_abort(&z->garlic);
            /* 自爆（v63 / v126 修正）：只有「死亡爆炸型」（Robot，timed=0）
             * 在被打死的瞬间炸。计时型（Jackbox / JackGene）改由
             * zombie_try_selfdestruct 到点直接结算，这里不再参与——
             * 旧实现用 `self_t >= 0` 当触发条件，而倒计时递减几乎必然落到
             * 负数，判定恒假，正是「小丑僵尸不会自爆」的根因；同时原作
             * CanRunAbility()/nearDie 下被提前打死也不会 ToBomb。 */
            if (z->dying && !z->self_done) {
                const ZombieSelfdestructDef *sd = zombie_selfdestruct_def(z);
                if (sd && !sd->timed) zombie_selfdestruct_explode(ctx, z);
            }
            /* 死亡态（v49）：只推进死亡动画，不移动/不啃食/不攻击，
             * 播完 (die_t >= die_dur) 才真正从场景移除。 */
            {
                int was_used = z->used;
                if (battle_damage_update_death(z, dt, battle_zombies_update_parts)) {
                    /* v190：死亡演出收尾的这一帧留坑（等价原作 DestroySet）。 */
                    if (was_used && !z->used) {
                        zombie_crater_leave(ctx, z);
                        if(!strcmp(zdef(z)->name,"ZombieDuck"))
                            battle_world_spawn_duck_tube(ctx->world,z->row,z->x);
                        if(!strcmp(zdef(z)->name,"ZombieAngel")&&z->ability_done==2){
                            int type=z->type,row=z->row,ally=z->hypno;float x=z->x;
                            int revived=battle_zombies_spawn(ctx->world,ctx->effects->plants->rndf,type,row,x);
                            if(revived>=0){Zombie *fresh=&ctx->world->zombies[revived];
                                fresh->ability_done=1;if(ally)zombie_hypnotize(fresh);
                                audio_sfx_play("Portal");}
                        }
                    }
                    return 1;
                }
            }
            if (z->hp <= 0) { ctx->effects->start_death(z); return 1; }
            battle_zombies_update_parts(z, dt);          /* v62：断臂碎片（还没死时） */


    return 0;
}

static int zombie_try_frozen(Zombie *z, float dt) {
    /* 冰冻：站住不动也不啃（原作 EventForzen.time=3.0）
     * v95：结束时按 TowerDefenseCharacterBuffFrozen.Exit() 补一发
     * IceSpeedDown —— `character.CreateIceTrap(); ApplyIceSpeedDown();`
     * 其中 iceSpeedDownTime 默认 15.0。旧移植冻结一结束就完全恢复正常速度，
     * 少了「解冻后还冷一会儿」这一段，观感上是突然解冻。 */
    if (z->freeze > 0) {
        z->freeze -= dt;
        z->eating = 0;
        if (z->freeze <= 0.0f) {
            z->freeze = 0.0f;
            if (z->slow < FREEZE_SLOW_SEC) z->slow = FREEZE_SLOW_SEC;
        }
        return 1;
    }

    return 0;
}

static int zombie_try_butter(Zombie *z, float dt) {
    /* 黄油定身（v24）：TowerDefenseCharacterBuffButter
     *   time = 8.0
     *   Step(): character.timeScale *= 0.0
     * 也就是**彻底静止**——不走、不啃、动画停在原地，
     * 和冰冻（只停移动）不是一回事。
     * 这里直接 continue，连 anim 都不推进。 */
    if (z->butter_time > 0.0f) {
        z->butter_time -= dt;
        z->eating = 0;
        if (z->butter_time <= 0.0f) {
            z->butter_time = 0.0f;
            z->butter = 0;
        }
        return 1;
    }

    return 0;
}

/* v74 通用 debuff 结算：中毒 DoT + 削弱 + 概率冰封。
 * 三个计时器只在这里递减；实际效果（中毒跳伤 / 削弱攻速 / 冰封停走）
 * 由下面各自的接入点读取。
 *   中毒 poison_t：期间每 tick 跳一段持续伤害（DoT），跳伤间隔固定。
 *   削弱 weaken_t：期间攻速减半（BuffSquid timeScale *= 0.5）。
 *   冰封 seal_t：期间站住不动（BuffSealMagic 单发冰封，等价冻结）。 */
static void zombie_update_debuffs(BattleZombiesContext *ctx, Zombie *z, float dt) {
    (void)ctx;
    if (z->poison_t > 0.0f) {
        /* v311：中毒改成逐帧连续结算，与下面的燃烧同口径。
         * 原来那套「fmod(剩余+dt) < fmod(剩余)」的节拍判据在**递减**时
         * 永远不成立（剩余从 4.00 掉到 3.98 时 fmod 反而从 0 涨到 0.98），
         * 实际只会在毒到期那一刻跳一次 20 点。此前没有任何投毒者，所以
         * 这条死代码一直没暴露；现在由 GarlicP 弹触发，必须改成逐帧。 */
        float step = dt < z->poison_t ? dt : z->poison_t;
        z->poison_t -= dt;
        if (z->poison_t < 0.0f) z->poison_t = 0.0f;
        if (step > 0.0f) {
            ctx->effects->plants->damage_zombie(z, GARLIC_POISON_DPS * step);
            /* Poison lethal damage must not be followed by another damage
             * callback from burn/frost on the same dying entity. */
            if (!z->used || z->dying) return;
        }
    }
    if (z->weaken_t > 0.0f) {
        z->weaken_t -= dt;
        if (z->weaken_t <= 0.0f) z->weaken_t = 0.0f;
    }
    if (z->seal_t > 0.0f) {
        z->seal_t -= dt;
        if (z->seal_t <= 0.0f) z->seal_t = 0.0f;
    }
    /* ---- v94 燃烧（BuffBurn / FirePeaS hitTargetEventList）----
     * 原作 Step 里是 FlagHurt(dpsAttack * delta)：**逐帧连续扣血**，不是
     * 每秒跳一次。这里把「本帧应结算的秒数」乘上 40 点交给普通伤害通道，
     * 于是护甲/断肢/抛小鬼/死亡动画都走同一条既有链路。
     * 挂身火焰不进粒子池：渲染层按 burn_splat_t 自己播 FireSplats，
     * 这样僵尸被推走 / 换行时火焰跟着走，不会留在原地。 */
    if (z->burn_t > 0.0f) {
        float dmg = zombie_burn_step(z, dt);
        if (dmg > 0.0f) {
            ctx->effects->plants->damage_zombie(z, dmg);
            /* 被这一跳烧死：本帧不要再走路/啃食，交给死亡窗口。
             * （damage_zombie -> battle_damage_start_death 已把 dying 置 1） */
            if (!z->used || z->dying) return;
        }
    }
    /* ---- v303 冻伤（冰焰豌豆）----
     * 与上面的燃烧同一条「按 delta 连续扣血」口径，但走独立计时器，
     * 两者可以并存。10dps x 4 秒 = 合计 40，护甲/死亡动画同样由
     * damage_zombie 统一处理；被打死就本帧收手。 */
    if (z->frost_t > 0.0f) {
        float fdmg = zombie_frost_step(z, dt);
        if (fdmg > 0.0f) {
            ctx->effects->plants->damage_zombie(z, fdmg);
            if (!z->used || z->dying) return;
        }
    }
    if (z->red_heat_t > 0.0f) {
        z->red_heat_t -= dt;
        if (z->red_heat_t <= 0.0f) z->red_heat_t = 0.0f;
    }
}
/* T13：与动作许可无关的轻量生命周期时钟。先捕获当前减速状态，
 * 再推进计时；本帧仍按“计时前有效”应用移动倍率，保留旧版在最后
 * 一个减速帧的速度表现。即便后续传送/施法早退，也不再让这些时钟停表。
 * Blowing（已销毁碰撞箱的离场）与 Dying 不进入本阶段。 */
enum { ZPASSIVE_SLOW = 1u, ZPASSIVE_WEAK_SLOW = 2u };
static unsigned zombie_tick_passive_clocks(Zombie *z, float dt) {
    unsigned active = 0u;
    /* 临时魅惑由时钟自动复原阵营，永久魅惑的 hypno_t 为 0。 */
    if (z->hypno_t > 0.0f) {
        z->hypno_t -= dt;
        if (z->hypno_t <= 0.0f) {
            z->hypno_t = 0.0f;
            z->hypno = 0;
        }
    }
    /* 对存档/特殊变形入口漏清的友军冻结做兜底，早于 Frozen 动作门禁。 */
    if (z->hypno && z->freeze > 0.0f) z->freeze = 0.0f;
    if (z->slow > 0.0f) {
        active |= ZPASSIVE_SLOW;
        z->slow -= dt;
        if (z->slow < 0.0f) z->slow = 0.0f;
    }
    if (z->weak_freeze > 0.0f) {
        active |= ZPASSIVE_WEAK_SLOW;
        z->weak_freeze -= dt;
        if (z->weak_freeze < 0.0f) z->weak_freeze = 0.0f;
    }
    return active;
}

/* 函数体位于后文：前置声明供统一 Buff 阶段调用。 */
static void zombie_update_cherry(BattleZombiesContext *ctx, Zombie *z, float dt);
static void zombie_try_hypno_sun_buff(BattleZombiesContext *ctx, Zombie *z, float dt);

/* T09: status effect tick and action permission are separate obligations.
 * A frozen/buttered zombie cannot act, but it remains a live damage target:
 * poison, burn, frost, weakening and sealing must still age and apply their
 * damage. Freeze and butter each expire on their own clock, including
 * while the other effect is blocking actions.
 *
 * This is the only per-entity continuous-effect tick at these gates.
 * Gameplay actions below only observe the returned permission and may not
 * accidentally skip damage callbacks by returning early. */
static int zombie_tick_status_phase(BattleZombiesContext *ctx, Zombie *z,
                                    float dt, int dizzy) {
    if (dizzy) {
        z->dizziness_t -= dt;
        if (z->dizziness_t < 0.0f) z->dizziness_t = 0.0f;
        z->eating = 0;
    }
    (void)zombie_try_frozen(z, dt);
    (void)zombie_try_butter(z, dt);
    const int blocked = dizzy || z->freeze > 0.0f || z->butter_time > 0.0f;
    zombie_update_debuffs(ctx, z, dt);
    /* 樱桃与阳光附魔是 Buff 自身的计时，不依赖僵尸能否走路/施法。
     * DoT 致死后不触发这两项；樱桃效果杀死本体时也不再掉阳光。 */
    if (z->used && !z->dying) {
        zombie_update_cherry(ctx, z, dt);
        if (z->used && !z->dying) zombie_try_hypno_sun_buff(ctx, z, dt);
    }
    return blocked || !z->used || z->dying;
}


static int zombie_try_gasp(BattleZombiesContext *ctx, Zombie *z, float dt) {
    /* ---- 读报暴走前摇：Gasp（v61）----
     * 报纸（Paper 护甲）被撕掉后，僵尸先原地仰头喘一口，播完才真正暴走。
     * 原作 TowerDefenseZombiePaper 是独立状态：
     *   GaspEntered   -> sprite.SetAnimation("Gasp", loop:false)
     *   GaspProcessing-> sprite.timeScale = timeScale
     *   AnimeCompleted("Gasp") -> timeScaleInit = 3.0; angry = true; Walk()
     * 早先实现是「护甲破 -> 立刻 ×3」，没有这段前摇也没有暴走动作，
     * 观感就是报纸一碎僵尸突然滑走。Gasp 期间不移动、不啃食。 */
    if (z->gasp_play) {
        int   nf = 0;
        float gfps = 12.0f, gdur = 1.1f;
        if (zombie_sprite_anim(z->type, ZS_GASP, 0, &nf, &gfps) && nf > 0) {
            gdur = (float)nf / (gfps > 0.0f ? gfps : 12.0f);
        }
        if (gdur < 0.2f) gdur = 0.2f;
        z->gasp_t += dt;
        z->eating = 0;
        z->attacking = 0;
        z->atk_t = 0.0f;
        z->atk_started = 0;
        if (z->gasp_t >= gdur) {
            z->gasp_play = 0;
            z->paper_angry = 1;
            /* v96：喘完进入暴走的那一下。原作 TowerDefenseZombieDiscopaper /
             * GargantuarPaper 在 angry = true 的分支 AudioPlay("NewspaperRarrgh")。 */
            audio_sfx_play("NewspaperRarrgh");
            /* AngryTimeScale = 3.0：原作改的是 timeScaleInit，而僵尸的
             * 位移是由动画自带的「地面点」驱动的（GroundMoveComponent
             * 跟踪 sprite 的着地点），所以时间流速 ×3 = 腿快 3 倍、
             * 前进也快 3 倍。这里位移走 speed、腿走 anim，两边一起乘。 */
            z->speed = S(zdef(z)->speed) * 3.0f;
            z->anim = 0.0f;
            /* v163：读报迪斯科暴走瞬间召唤 4 只愤怒舞者。
             * 原作 TowerDefenseZombieDiscopaper：Gasp 播完 -> angry=true
             * -> ToPoint -> AnimeEvent("spawn") -> SpawnDancer()，
             * 落点四槽位与舞王家族相同（:521-536）；图鉴③「失去报纸后
             * 进入愤怒状态……立即召唤4个愤怒的舞者僵尸」。
             * 工程没有 Point 状态机，就在暴走这一下直接召唤，等效于原作
             * 紧随其后的首次 spawn。只认 Discopaper 本体，普通读报僵尸
             * （ZombiePaper）照旧只暴走、不召唤。
             * dancer_record_spawn() 会给每只挂 1.5s rise_t —— 原作
             * PublishSpawnedCharacter(..., 1.5, walkAfterSpawn:false, ...)
             * 的 1.5 正是这个出土时长。 */
            if (!strcmp(zdef(z)->name, "ZombieDiscopaper"))
                spawn_backup_slots(ctx, z, ztype_by_name("ZombieBackuppaper"));
        }
        return 1;
    }

    return 0;
}

static void zombie_update_cherry(BattleZombiesContext *ctx, Zombie *z, float dt) {
    /* 樱桃 buff（v32）：BuffCherry time=3.0，倒计时归零原地自爆。
     * T13 改为由状态阶段推进：冻结/黄油/眩晕、传送/施法早退期间
     * 仍倒计时；到期只爆一次。不要在后置行动阶段重复调用。 */
    if (z->cherry > 0.0f) {
        z->cherry -= dt;
        if (z->cherry <= 0.0f) {
            z->cherry = 0.0f;
            zombie_cherry_explode(ctx, z);
        }
    }

}

static int zombie_try_launch(Zombie *z, float dt) {
    /* 弹射中（QQ弹弹大喷菇）：2 秒飞到落点，期间不前进、不啃食
     * （原作 jumpOver = true 的等效处理）。
     *
     * 【v36 缓动修正】原作 Hit() 的 Tween 是
     *   SetEase((EaseType)1)   = EASE_OUT
     *   SetTrans((TransitionType)7) = TRANS_CUBIC
     * 即 k = 1-(1-t)^3：起步瞬时速度 3 格/s，前 0.5 秒冲出 58%、
     * 前 1 秒 87.5%，剩下 1 秒只是滑行减速——「被弹簧猛地弹出去」。
     * 旧实现用线性匀速（1 格/s），观感就是「慢吞吞挪了两格」，
     * 用户反馈「弹得似乎短了」的真因。距离 2 格/2 秒本身没错。 */
    if (z->spring_cd > 0.0f) z->spring_cd -= dt;
    if (z->launch_t > 0.0f) {
        z->launch_t -= dt;
        float tt = (z->launch_t > 0.0f) ? (1.0f - z->launch_t / 2.0f) : 1.0f;
        float k = 1.0f - (1.0f - tt) * (1.0f - tt) * (1.0f - tt);
        z->x = z->launch_x0 + z->launch_dx * k;
        z->eating = 0;
        z->anim += dt * 2.0f;
        return 1;
    }

    return 0;
}

/* T29: T16 foe row index and tie-breaking stay in target module. */
static Zombie *zombie_find_foe_zombie(BattleZombiesContext *ctx, Zombie *z, int dir) {
    return battle_zombie_melee_find_foe(ctx->world, z, dir);
}

/* T29: foe-on-foe attacks cannot enter plant reactions.
 * The same damage/event-clock routine now handles both camps. */
static void zombie_bite_foe(BattleZombiesContext *ctx, Zombie *z, Zombie *foe, float dt) {
    const BattleZombieMeleeContext melee = {
        .world = ctx->world, .effects = ctx->effects,
        .plant_immune = plant_bite_immune,
    };
    battle_zombie_melee_bite_foe(&melee, z, foe, dt);
}

/* 被魅惑僵尸 = 友军（TowerDefenseCharacterBuffHypnoses.cs:226-241 Enter）：
 *   character.camp 由 ZOMBIE 翻成 PLANT、ApplyCharacterFacingSign(-1) 掉头
 *   向右、RefreshGroundMoveDirectionCache() 后按**新阵营**索敌。
 * 所以它是「一路往右啃掉挡路的敌方僵尸，走到最右侧才离场」，而不是
 * v38~v86 移植版错误简化的「掉头直接走掉、完全不参战」——那样僵尸坚果
 * 每 25s 辛苦召出来的兵，以及魅惑菇/魅惑大蒜转化的僵尸全是白给。
 *
 * 移植版没有显式 camp 字段，用 z->hypno 兼任「植物阵营」标记：植物弹索敌
 * (battle_projectile_policy.c) 与割草机 (battle_world.c) 都已排除 hypno，
 * 不会被己方误伤；这里补上友军主动攻击的另一半。 */
static int zombie_try_hypnotized(BattleZombiesContext *ctx, Zombie *z, float dt, float spd) {
    if (!z->hypno) return 0;

    /* v88：友军真正参战。索敌按阵营（见 zombie_find_foe_zombie），
     * 命中后走与「僵尸啃植物」完全相同的 zombie_attack_damage()：
     *   - 巨人/车类等带 smash 的类型会置 z->attacking 并按 Smash clip 的
     *     动画事件帧结算（渲染自然切到 ZS_ATTACK，不再只是啃食 dps）；
     *   - 其余类型保持连续啃食 dps。
     * 伤害目标是敌对阵营僵尸，不是植物。 */
    Zombie *foe = zombie_find_foe_zombie(ctx, z, 1);
    if (foe) {
        if (!z->attacking) {
            z->eating = 1;
            z->anim += dt * 2.0f;   /* 啃食动画比走路快一档 */
        }
        zombie_bite_foe(ctx, z, foe, dt);
        return 1;
    }

    z->eating = 0;
    z->attacking = 0;
    z->atk_t = 0.0f;
    z->atk_started = 0;
    z->smash_timer = 0.0f;
    z->anim += dt;
    z->x += spd * 1.5f * dt;
    /* v122：原作 TowerDefenseZombie.cs:1041 在 groundRight+150 才 Destroy，
     * 即整个身子走出画面之后。旧实现用 LAWN_RIGHT_S + 40（前院 ≈953），
     * 屏幕右缘是 960 —— 友军僵尸还整只站在画面右侧就凭空消失。 */
    if (z->x > battle_offscreen_right_limit()) z->used = 0;
    return 1;
}

static int zombie_try_digger(Zombie *z, float dt) {
    /* ---- 矿工（TD_ZBF_DIGGER）：出生即钻地，钻到最左端出土 ----
     * 原作 TowerDefenseZombieDigger.Walk() 被 override：
     *   首次进入 Walk 直接 ToDig（钻地），digOver 之后才正常走。
     *   Dig 状态：collisionFlags=16(UNDER_GROUND)、maskFlags=16，
     *     快速向左（speed=50，越靠右越快 ×2），不啃地面植物；
     *   digOver 判定：globalPosition.X < GetMapGroundLeft()+30
     *     （钻到草坪最左端，割草机线附近）；
     *   出土：Drill(0.5s Rise) -> Land(collisionFlags=1/maskFlags=9，
     *     播 Dizzy 眩晕) -> 正常 Walk。
     * 移植版用 dig 状态机近似：
     *   dig=1 钻地快速左移（无地面 target），到左端转 dig=2 出土，
     *   出土后 dig=2 永久落回普通僵尸逻辑（不再钻）。 */
    if (z->zbh & TD_ZBF_DIGGER) {
        if (z->dig == 1) {
            /* 地下：快速左移，忽略地面植物与啃食 */
            z->eating = 0;
            float rate = z->slow > 0.0f ? FREEZE_SLOW_MULT :
                         (z->weak_freeze > 0.0f ? WEAK_FREEZE_SLOW_MULT : 1.0f);
            z->anim += dt * rate;
            float offscreen = z->x > LAWN_RIGHT_S ? 2.0f : 1.0f;
            z->x -= S(50.0f) * dt * rate * offscreen;
            if (z->x < W2SX(MOWER_WORLD_X) + 30.0f) {
                /* 钻到最左端 -> 出土（原作 digOver -> ToDrill） */
                z->dig = 2;
                z->dig_t = 0.0f;
                z->dig_reversed = !z->hypno;
                z->anim = 0.0f;
            }
            return 1;
        }
        if (z->dig == 2 && z->dig_t < 3.75f) {
            /* Drill @2x, Land and Dizzy @1x; all three finish before walking. */
            z->dig_t += dt;
            if (z->dig_t >= 3.75f) {
                /* 土豆雷矿工（v64）：出土动画结束 -> 开始上膛
                 *   （原作 ArmPotatoMineAfterBurrow -> ReadyRise
                 *     -> ReadyEntered: StartReadyTimer(readyTime=5.0)）。 */
                if (z->zbh & TD_ZBF_MINE) z->mine_t = 5.0f;
            }
            z->anim += dt;
            return 1;
        }
        if (z->dig == 0) {
            /* 首次进入：立即钻地（原作 Walk()->ToDig） */
            z->dig = 1;
            z->anim = 0.0f;
            return 1;
        }
        /* dig==2 且出土动画结束：继续朝原作转身后的方向前进。 */
    }


    return 0;
}

static int zombie_try_rising(Zombie *z, float dt) {
    /* ---- 伴舞出土动画（v50）----
     * 伴舞（backup 类型）不是舞王本体，不带 DANCER 位，但带 rise_t。
     * 出土期间原地不动、不啃食、不推进任何舞王状态（伴舞是独立僵尸）。 */
    if (z->rise_t > 0.0f) {
        z->rise_t -= dt;
        z->eating = 0;
        z->anim += dt;      /* 出土动画：正常速度 */
        return 1;
    }


    return 0;
}

static Plant *zombie_find_plant(BattleZombiesContext *ctx, Zombie *z, int col, int *out_col);

/* ---- v190 死灵法师三兄弟的能力（TowerDefenseZombieNecromancer / ~B / ~G）--
 * 三个 .cs 的框架完全同构，只有「进施法状态时做什么」不同：
 *
 *   BatchUpdate（三者一致）
 *     spawnTimer += delta * timeScale，累到 spawnTime(10.0) 就
 *     SendStateEvent("ToSpawn"/"ToShooting") 并把 Timer 归零；
 *     CanRunAbility() 挡掉「死亡 / 濒死 / isDestroy / 睡眠 / 播放阻断型硬控
 *     （Frozen/Butter/ButterGene/EMP/Dizziness/MagicImmobilize/SealMagic/
 *     MagicBubble/SurfWaveHold）/ timeScale<=0」—— 所以被控期间计时不累计。
 *     注意：啃植物**不**挡技能，原作法师会一边啃一边照表施法。
 *   *Processing -> sprite.timeScale = timeScale * 1.5（见 NECRO_CAST_SEC）。
 *   AnimeCompleted(clip) -> Walk()。
 *
 *   ZombieNecromancer.SpawnEntered（剪辑 "Spawn"）
 *     AudioPlay("Skeleton")，生成两只 ZombieSkeleton：
 *         pos - (gridSize.X * 1.25, 0)
 *         pos - (gridSize.X * 1.25 + 20, 0)
 *     两只都 Rise(2.5) 出土，`if (instance.hypnoses) zombie.Hypnoses()`
 *     —— 友军法师召的骷髅也是友军。
 *   ZombieNecromancerB.ShootingEntered（剪辑 "Shooting"）
 *     AudioPlay("Skeleton")，从 GetCampFriendlyLine(this)（同行同阵营）里
 *     筛出「非 BOSS、sizeUpNum > 0、且在身后」的僵尸，随机挑一只：
 *         hitpointScale *= 1.5；体型 tween 到 1.2 倍（0.4s）；sizeUpNum--
 *     判身后的写法是 `X > x == hypnoses`：普通法师要目标在它**右侧**
 *     （更靠出生点 = 身后），被魅惑的友军法师反过来取左侧。
 *   ZombieNecromancerG.ShootingEntered（剪辑 "Shooting"）
 *     AudioPlay("Skeleton")，AABB 半径 1 格（SetGridRadius(Vector2I.One)，
 *     即 3x3）内所有同阵营、非 BOSS 的僵尸各回 20% 上限血并夹到满。
 *
 * 移植版把「施法演出」做成 necro_cast_t 独占整帧：1.389 秒里站住不动、
 * 不啃食、不推进走路帧，渲染层按 ZS_NECRO_SPAWN 播那 25 帧施法动画
 * （剪辑按 folder 选：N = Spawn，B/G = Shooting）。 */
static float necro_randf(float a, float b) {
    return a + (b - a) * (float)(rand() % 1000) / 1000.0f;
}

/* 召唤 / 复活共用的生成入口。
 * 优先走 battle.c 的 spawn_zombie() 包装（会把地图角色规则 timeScale /
 * visualScale / hpScale 落地、并重置槽位的哼唧计时），没有 effects 时
 * （例如铲子直接由 actions 层调用）退回裸 spawn —— 后者只是少一层地图
 * 倍率，begin_lifetime 已把三个倍率清 0，消费端按 1.0 兜底，不会崩。 */
static int necro_spawn_zombie(BattleZombiesContext *ctx, int type, int row, float x) {
    if (ctx && ctx->effects && ctx->effects->plants && ctx->effects->plants->spawn_zombie)
        return ctx->effects->plants->spawn_zombie(type, row, x);
    return battle_zombies_spawn(ctx->world, necro_randf, type, row, x);
}

/* ---- v190 亡语坑洞（TowerDefenseCraterN/K/NG/Imp + WeatheringComponent）----
 *
 * 四种坑洞与它们的「复活对象」是 1:1 的（同名 .cs 的 DieDown()）：
 *   CraterN  -> ZombieNecromancer    （图鉴：死灵坑洞）
 *   CraterK  -> ZombieSkeleton       （骷髅坑洞）
 *   CraterNG -> ZombieNecromancerG   （重生坑洞）
 *   CraterImp-> ZombieImpSkeleton    （骷髅小鬼坑洞）
 * 坑洞 30 秒、两阶段（0~15 完整 / 15~30 半塌），到点 SpawnWeatheredZombie
 * -> 在原地生成**满血**的同名僵尸并直接 Walk（没有出土动画），
 * 同时给新僵尸 `over = true`，让它下次死亡不再留坑 —— 这就是图鉴里
 * 「首次死亡时」的含义。 */
typedef struct {
    const char *zombie;
    int kind;
} ZombieCraterDef;

static const ZombieCraterDef ZOMBIE_CRATER_DEFS[] = {
    { "ZombieNecromancer",  ZCR_ART_KIND_NECROMANCER   },
    { "ZombieSkeleton",     ZCR_ART_KIND_SKELETON      },
    { "ZombieNecromancerG", ZCR_ART_KIND_NECROMANCER_G },
    { "ZombieImpSkeleton",  ZCR_ART_KIND_IMP_SKELETON  },
};
#define ZOMBIE_CRATER_DEF_COUNT \
    ((int)(sizeof(ZOMBIE_CRATER_DEFS) / sizeof(ZOMBIE_CRATER_DEFS[0])))

static int zombie_crater_kind_of(const char *name) {
    for (int i = 0; i < ZOMBIE_CRATER_DEF_COUNT; ++i)
        if (!strcmp(ZOMBIE_CRATER_DEFS[i].zombie, name))
            return ZOMBIE_CRATER_DEFS[i].kind;
    return -1;
}

static const char *zombie_crater_zombie(int kind) {
    for (int i = 0; i < ZOMBIE_CRATER_DEF_COUNT; ++i)
        if (ZOMBIE_CRATER_DEFS[i].kind == kind)
            return ZOMBIE_CRATER_DEFS[i].zombie;
    return NULL;
}

/* 死亡演出播完（used 刚归零）时留坑。对应原作 DestroySet()：
 *     if (!inWater && !over) { over = true; CraterCreate(nolimit:true, "<kind>"); }
 * 注意 `nolimit: true` —— 不查 CanCraterCreate，同格已有植物也照留。 */
static void zombie_crater_leave(BattleZombiesContext *ctx, Zombie *z) {
    if (!ctx || !z) return;
    if (z->crater_over) return;                      /* 已从坑里复活过 */
    int kind = zombie_crater_kind_of(zdef(z)->name);
    if (kind < 0) return;
    if (ctx->level && battle_map_row_is_water(ctx->level, z->row)) return;  /* 水里不留 */
    z->crater_over = 1;                              /* 原作 DestroySet 里的 over = true */
    int col = zombie_col(z->x);
    if (col < 0 || col >= COLS) return;
    /* 同格已有坑洞：原作 CraterCreate 会再 Plant 一个（同格覆盖），这里
     * 直接刷新计时，避免池子里堆同格重复项。 */
    for (int i = 0; i < ZCR_POOL_MAX; ++i) {
        ZombieCrater *zc = &ctx->world->zcraters[i];
        if (zc->used && zc->row == z->row && zc->col == col) {
            zc->age = 0.0f;
            zc->stage = 0;
            zc->kind = kind;
            zc->hypno = z->hypno;
            return;
        }
    }
    int slot = -1;
    for (int i = 0; i < ZCR_POOL_MAX; ++i) {
        if (!ctx->world->zcraters[i].used) { slot = i; break; }
    }
    if (slot < 0) {
        /* 池满：顶掉最老的（最接近复活的那个），保证新坑一定进得来。 */
        float best = -1.0f;
        for (int i = 0; i < ZCR_POOL_MAX; ++i) {
            if (ctx->world->zcraters[i].age > best) {
                best = ctx->world->zcraters[i].age;
                slot = i;
            }
        }
    }
    if (slot < 0) return;
    ZombieCrater *zc = &ctx->world->zcraters[slot];
    memset(zc, 0, sizeof(*zc));
    zc->used = 1;
    zc->row = z->row;
    zc->col = col;
    zc->kind = kind;
    zc->hypno = z->hypno;
}

/* 到点复活：SpawnWeatheredZombie(zombieName) -> 原地满血 + 直接 Walk。 */
static void zombie_crater_revive(BattleZombiesContext *ctx, ZombieCrater *zc) {
    const char *name = zombie_crater_zombie(zc->kind);
    if (!name) return;
    int t = ztype_by_name(name);
    if (t <= 0) return;
    float x = cell_cx(zc->col);
    int idx = necro_spawn_zombie(ctx, t, zc->row, x);
    if (idx < 0) return;
    Zombie *nz = &ctx->world->zombies[idx];
    nz->crater_over = 1;
    nz->anim = 0.0f;
    if (zc->hypno) zombie_hypnotize(nz);
}

/* 每帧推进：WeatheringComponent.Processing() 的等价实现。
 *   dieDownTimer += delta;
 *   if (dieDownTimer > dieDownTime/stageMax*(stage+1)) { stage++; ... DieDown(); }
 * 即 stage0 -> 15s 进 stage1 -> 30s 进 stage2 == DieDown。 */
static void zombie_crater_tick(BattleZombiesContext *ctx, float dt) {
    for (int i = 0; i < ZCR_POOL_MAX; ++i) {
        ZombieCrater *zc = &ctx->world->zcraters[i];
        if (!zc->used) continue;
        zc->age += dt;
        while (zc->stage < ZCR_STAGES &&
               zc->age > ZCR_LIFE_SEC / (float)ZCR_STAGES * (float)(zc->stage + 1)) {
            zc->stage++;
            if (zc->stage >= ZCR_STAGES) {
                zombie_crater_revive(ctx, zc);
                zc->used = 0;
                break;
            }
        }
    }
}

/* 铲子铲坑洞 —— 原作 TowerDefenseCellInstance.Shovel() 命中坑洞时直接调
 *     ((TowerDefenseCrater)shovelCharacter).DieDown();
 * 即「跳过剩余风化时间、立刻塌完并放出那只僵尸」，而不是把坑挖没了事。
 * 返回 1 = 这一格确实有坑洞并按这个语义处理掉了。 */
int battle_zombies_zcrater_shovel(Game *world, int row, int col) {
    if (!world) return 0;
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return 0;
    BattleZombiesContext ctx = {.world=world};
    for (int i = 0; i < ZCR_POOL_MAX; ++i) {
        ZombieCrater *zc = &world->zcraters[i];
        if (!zc->used || zc->row != row || zc->col != col) continue;
        zombie_crater_revive(&ctx, zc);
        zc->used = 0;
        return 1;
    }
    return 0;
}

/* 法师种类：0 = 召唤骷髅(N) / 1 = 强化友军(B) / 2 = 治疗友军(G)。 */
enum { NECRO_N = 0, NECRO_B = 1, NECRO_G = 2 };

static int necro_kind_of(const char *name) {
    if (!strcmp(name, "ZombieNecromancer"))  return NECRO_N;
    if (!strcmp(name, "ZombieNecromancerB")) return NECRO_B;
    if (!strcmp(name, "ZombieNecromancerG")) return NECRO_G;
    return -1;
}

/* N：左侧 1.25 格与再左 20 世界单位各生成一只 ZombieSkeleton。 */
static void necro_summon_skeletons(BattleZombiesContext *ctx, Zombie *z) {
    int t = ztype_by_name(NECRO_SKELETON);
    if (t <= 0) return;
    float x1 = z->x - S(CELL_W * 1.25f);
    float x2 = x1 - S(20.0f);
    int idx[2];
    idx[0] = necro_spawn_zombie(ctx, t, z->row, x1);
    idx[1] = necro_spawn_zombie(ctx, t, z->row, x2);
    for (int i = 0; i < 2; ++i) {
        if (idx[i] < 0) continue;
        Zombie *c = &ctx->world->zombies[idx[i]];
        c->rise_t = NECRO_RISE_SEC;         /* 原作 Rise(2.5) */
        if (z->hypno) zombie_hypnotize(c);
    }
}

/* B：同行、同阵营、身后、非 BOSS、还有强化次数的一只，随机挑中后
 *    「上限血 x1.5 + 体型 x1.2」。原作只改 hitpointScale（一个乘在血量上的
 *    系数），移植版没有那一层，直接乘 max_hp 并按同倍率抬高当前 hp ——
 *    等价于「强化后这只僵尸的相对血量不变、总血量变大」。 */
static void necro_size_up(BattleZombiesContext *ctx, Zombie *z) {
    int cand[ZOMBIE_COUNT];
    int n = 0;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *t = &ctx->world->zombies[i];
        if (t == z || !t->used || t->dying) continue;
        if (t->row != z->row) continue;
        if ((t->hypno != 0) != (z->hypno != 0)) continue;   /* 同阵营 */
        if (t->size_up <= 0) continue;
        if (zdef(t)->physique == TD_ZP_BOSS) continue;      /* ZOMBIE_PHYSIQUE.BOSS */
        /* `X > x == hypnoses`：普通法师要目标在右侧（更靠出生点 = 身后），
         * 被魅惑的友军法师取左侧。 */
        int behind = z->hypno ? (t->x < z->x) : (t->x > z->x);
        if (!behind) continue;
        cand[n++] = i;
    }
    if (n <= 0) return;                  /* 没目标：动作照播，什么也不发生 */
    Zombie *t = &ctx->world->zombies[cand[rand() % n]];
    t->max_hp *= 1.5f;
    t->hp *= 1.5f;
    t->visual_scale = (t->visual_scale > 0.0f ? t->visual_scale : 1.0f) * 1.2f;
    t->size_up--;
}

/* G：3x3（AABB 半径 1 格）内所有同阵营、非 BOSS 的僵尸各回 20% 上限血。 */
static void necro_heal(BattleZombiesContext *ctx, Zombie *z) {
    int zc = zombie_col(z->x);
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *t = &ctx->world->zombies[i];
        if (!t->used || t->dying) continue;
        if ((t->hypno != 0) != (z->hypno != 0)) continue;
        if (zdef(t)->physique == TD_ZP_BOSS) continue;      /* BOSS 不吃奶 */
        if (abs(t->row - z->row) > 1) continue;
        if (abs(zombie_col(t->x) - zc) > 1) continue;
        t->hp += 0.2f * t->max_hp;
        if (t->hp > t->max_hp) t->hp = t->max_hp;
    }
}

static int zombie_try_necro_ability(BattleZombiesContext *ctx, Zombie *z, float dt) {
    int kind = necro_kind_of(zdef(z)->name);
    if (kind < 0) return 0;

    /* T07: actual production transition kernel. It advances the gameplay
     * timer, not the sprite's currently resident PNG/frame. A cast effect
     * occurs only on START, never during resumed frames. */
    ZombieSpecialStep step = zombie_special_step_necro(
        z, dt, NECRO_SPAWN_SEC, NECRO_CAST_SEC);
    if (step.events & ZSPECIAL_EVENT_CAST_ENTRY) {
        audio_sfx_play("Skeleton");
        if (kind == NECRO_N)      necro_summon_skeletons(ctx, z);
        else if (kind == NECRO_B) necro_size_up(ctx, z);
        else                      necro_heal(ctx, z);
    }
    return step.consumes_update;
}

/* T36: ability definitions, timing and cast effects now belong to a
 * dedicated module. Keep the adapter in this exact priority-chain position:
 * casting consumes one tick, but inactive timers permit movement/attack. */
static int zombie_try_ability(BattleZombiesContext *ctx, Zombie *z, float dt) {
    const BattleZombieAbilityContext ability = {
        .world = ctx->world, .effects = ctx->effects
    };
    return battle_zombie_ability_tick(&ability, z, dt);
}

/* T33: authoritative plant target, crew slots and spawn formation stay
 * here; only the Dancer's own Walk/Point/Dance state machine moved. */
static Plant *zombie_dancer_find(void *opaque, Zombie *z, int col, int *out_col) {
    return zombie_find_plant((BattleZombiesContext *)opaque, z, col, out_col);
}
static int zombie_dancer_vacancy(void *opaque, Zombie *z) {
    return dancer_has_vacancy((BattleZombiesContext *)opaque, z);
}
static void zombie_dancer_spawn(void *opaque, Zombie *z,
                                const TowerDefenseDancerDef *dd) {
    spawn_dancer_backups((BattleZombiesContext *)opaque, z, dd);
}
static int zombie_try_dancer(BattleZombiesContext *ctx, Zombie *z, float dt) {
    const BattleZombieDancerContext dancer = {
        .world = ctx->world, .opaque = ctx,
        .find_plant = zombie_dancer_find,
        .has_vacancy = zombie_dancer_vacancy,
        .spawn_backups = zombie_dancer_spawn,
    };
    return battle_zombie_dancer_tick(&dancer, z, dt);
}

/* v140：气球僵尸家族（纯 OFF_GROUND 的 5 个 ZombieBalloon* 变体）。
 * 气球炸弹 / 气球车的 collisionFlags 含 GROUND 位，本来就不是空中单位；
 * 调用处再与 z->air 合用，确保只筛「正在飞」的气球。 */
static int zombie_is_balloon(const Zombie *z) {
    return strncmp(zdef(z)->name, "ZombieBalloon", 13) == 0;
}

/* v140：飞行中的气球不攻击（不啃植物、不咬被魅惑的友军）；已经在行底
 * 破裂落地的气球也不再索敌，一路走到房子。其余空中单位（天使 / 小鬼云 /
 * UFO / 女巫 / 飞行器）保持原有行为，不受这条规则影响。 */
static int zombie_balloon_no_attack(const Zombie *z) {
    if (z->landed_past_lawn) return 1;
    /* v155：气球破裂演出窗口（balloon_pop_t）内整帧不索敌。Pop 条是
     * 「气球炸开 -> 落体 -> 起身」的一次性演出，下面 zombie_walk 也会在
     * 同一窗口里冻结水平位移；这 1.17 秒里既不该啃植物也不该平移，否则
     * 看到的是「一边走一边炸」，不是演出。被对空火力打落的气球演完照常
     * 恢复索敌（landed_past_lawn 只由行底落地置位），不改变 v140 口径。 */
    if (z->balloon_pop_t > 0.0f) return 1;
    return z->air && zombie_is_balloon(z);
}

/* v140：气球「飞到行底才破裂」。
 * 原作 TowerDefenseZombieBalloon.FlyProcessing（:226）：
 *   if (globalPosition.X < GetMapGroundLeft() - 20.0) ArmorDelete("Balloon")
 * 旧实现把阈值钉在割草机触发线 W2SX(MOWER_WORLD_X)+30，换算下来约等于
 * 草坪左缘再往右 3 个屏幕像素 —— 气球其实还压在第 0 列上。land() 一清
 * air，同一帧 zombie_find_plant() 就锁到最左一株植物开啃，用户看到的
 * 「到达行末后原因不明啃植物」就是这个；zombie_col() 对 -0.x 向零截断
 * 又把草坪左缘外的位置也算成第 0 列，进一步放大了它。
 *
 * 现在改到草坪左缘外 20 世界单位（逐地图跟随 GRID_X），并在落地这一帧
 * 置 landed_past_lawn：之后无论击退、割草机还是列映射怎么变，都不再回头
 * 啃植物，只会按地面速度继续往前走。 */
static void zombie_update_air_landing(BattleZombiesContext *ctx, Zombie *z, float *spd) {
    if (z->air && z->x < LAWN_LEFT_S - S(20.0f)) {
        ctx->effects->land(z);
        z->landed_past_lawn = 1;
        *spd = z->speed * zwalk_var_of(z);   /* v-next：别把个体步速抽签丢掉 */
    }

}

/* T29: contact target finder lives with authoritative shield/slot policy. */
static Plant *zombie_find_plant(BattleZombiesContext *ctx, Zombie *z,
                               int col, int *out_col) {
    return battle_zombie_melee_find_plant(ctx->world, z, col, out_col);
}

/* T24: forward vehicle-specific ice lifecycle; do not move its call
 * below zombie_walk(), because breaking up consumes the current tick. */
static int zombie_update_ice(BattleZombiesContext *ctx, Zombie *z, float *spd, float dt) {
    const BattleZombieVehicleContext v = {
        .world = ctx->world, .effects = ctx->effects,
        .plant_immune = plant_bite_immune,
    };
    return battle_zombie_vehicle_ice(&v, z, spd, dt);
}

/* T26: preserve the calling context for zombie_find_plant, including
 * existing terrain/body masks and target priority. This wrapper does not
 * re-run contact acquisition or advance ability_t separately. */
static Plant *zombie_special_find_plant(void *opaque, Zombie *z, int col, int *out_col) {
    return zombie_find_plant((BattleZombiesContext *)opaque, z, col, out_col);
}
static int zombie_special_tick(BattleZombiesContext *ctx, Zombie *z, float *spd, float dt) {
    const BattleZombieSpecialContext special = {
        .world = ctx->world, .effects = ctx->effects,
        .find_context = ctx, .find_plant = zombie_special_find_plant,
    };
    return battle_zombie_special_tick(&special, z, spd, dt);
}

/* T24: contact-stage adapter. Spike collision may kill the car before
 * regular movement; keep this invocation above zombie_update_ice(). */
static void zombie_update_crush(BattleZombiesContext *ctx, Zombie *z, Plant **target) {
    const BattleZombieVehicleContext v = {
        .world = ctx->world, .effects = ctx->effects,
        .plant_immune = plant_bite_immune,
    };
    battle_zombie_vehicle_crush(&v, z, target);
}

/* T34: keep the authoritative current-cell pole target lookup here.
 * The standalone state machine only consumes the original callback. */
static Plant *zombie_pole_lookahead(void *opaque, const Zombie *z,
                                   int col, int *out_col) {
    return pole_lookahead((BattleZombiesContext *)opaque, z, col, out_col);
}
static int zombie_try_pole(BattleZombiesContext *ctx, Zombie *z,
                           float dt, int col, Plant **target) {
    const BattleZombiePoleContext pole = {
        .opaque = ctx, .lookahead = zombie_pole_lookahead,
    };
    int was_running_or_vaulting = !z->pole_done || z->pole_state == 2;
    int consumed = battle_zombie_pole_tick(&pole, z, dt, col, target);
    if (was_running_or_vaulting && z->pole_done && z->pole_state == 0 &&
        !strcmp(zdef(z)->name, "ZombiePolevaulter"))
        z->walk_var = zombie_pick_walk_var("ZombieNormal", ctx->effects->plants->rndf);
    return consumed;
}

/* pogo: 1 approach, 2/3 waiting for two landings, 4 cross, 5 finish arc. */
static int zombie_try_pogo(Zombie *z,float dt,float spd,Plant *target,float zscale) {
    if(!(z->zbh & TD_ZBF_POGO))return 0;
    if(!z->pogo) {
        if(z->pole_jt<0){z->pole_jt+=dt;if(z->pole_jt>0)z->pole_jt=0;}
        return 0;
    }
    if(target && pb_is_tall(target->type)) {
        zombie_pogo_drop(z,S(TD_ZOMBIE_DEFS[ztype_by_name("ZombieNormal")].speed),1);
        z->armor_drop_pending=1;audio_sfx_play("Bonk");return 1;
    }
    float rate=z->speed>0 ? spd/(z->speed*zwalk_var_of(z)) : 1;
    if(rate<0)rate=0;if(rate>1)rate=1;
    float step=dt*rate,period=zombie_pogo_period(z);
    z->pole_jt+=step;z->anim+=step;z->eating=0;
    if(z->pole_jt>=period) {
        z->pole_jt=fmodf(z->pole_jt,period);
        if(z->pogo==2)z->pogo=3;
        else if(z->pogo==3){z->pogo=4;z->pogo_t=0;z->pole_jt=0;}
        else if(z->pogo==5)z->pogo=1;
    }
    if(z->pogo==1 && target){z->pogo=2;z->pogo_t=0;}
    if(z->pogo==4) {
        float old=z->pogo_t/.5f;z->pogo_t+=step;
        float now=z->pogo_t/.5f;if(now>1)now=1;
        float e0=.5f-.5f*cosf(old*3.14159265f),e1=.5f-.5f*cosf(now*3.14159265f);
        z->x+=(z->hypno?1:-1)*S(CELL_W+10.0f)*zscale*(e1-e0);
        if(now>=1)z->pogo=5;
        return 1;
    }
    if(z->pogo==2 || z->pogo==3)return 1;
    /* Keep dancer/ally combat dispatch while approaching without a plant. */
    if(!target && ((z->zbh&TD_ZBF_DANCER)||z->hypno))return 0;
    z->x+=(z->hypno?1:-1)*spd*dt*zscale;
    return 1;
}

/* v110：大蒜花盆（PlantPotGarlic）的能力要「遗传」给种在它上面的植物。
 * 原作 GarlicComponent 挂在花盆自己身上，按格命中；移植版僵尸优先挑主植物
 * 当啃食目标，所以判定必须往同格其他槽位再看一层，不能只看被啃的那株。
 * （只用 pb_is_garlic_repeller 判定，不写死槽位号：花盆/大蒜系植物只要
 *   立在同格就生效，将来挪槽也不会失效。） */
static int plant_cell_has_garlic_repeller(Game *w, const Plant *target) {
    if (!w || !target) return 0;
    if (target->row < 0 || target->row >= w->rows) return 0;
    if (target->col < 0 || target->col >= COLS) return 0;
    for (int k = 0; k < TD_SLOT_COUNT; k++) {
        const Plant *q = &w->plants[target->row][target->col][k];
        if (!q->used || q == target) continue;
        if (pb_is_garlic_repeller(q->type)) return 1;
    }
    return 0;
}

/* ---- 被啃反制的时序拆分（v157）------------------------------------------
 * 原作 AttackDeal("Eat") 是 AttackComponent 一次啃食攻击的**事件回调**：
 * 僵尸先把 Eat 播到咬合帧、把这一口伤害结算掉，植物才在回调里响应。
 * 旧实现把整段「被啃反制」挂在 zombie_update_one() 的 `if (target)`
 * 最前面，顺序是
 *     zombie_try_plant_reaction() -> 置 eating -> 推进 Eat 动画 -> 算伤害
 * 于是接触当帧就 Hypnoses()，一口没咬 —— 用户 2026-11-09 报的
 * 「诱惑菇可能在第一次啃食动画前触发魅惑」。
 *
 * 两类反制不能一起往后挪：大蒜驱赶要独占本帧、由它自己结一口
 * GARLIC_BITE_DAMAGE（见下方「本帧不再走常规啃食，避免一口被结算两次」），
 * 留在常规啃食之前才不会把一口结算两次。只有魅惑支是啃食事件回调，
 * 移到 plant_apply_damage() 之后（见本文件末尾 zombie_update_one 的调用点）：
 *   zombie_try_plant_reaction() = 接触即反应（大蒜），啃食前调用；
 *   zombie_try_hypno_reaction() = 啃食后反应（魅惑），伤害后调用。
 */
/* ---- v303 全息系列：啃满三口 -> 嫌弃 -> 放过这一格 ------------------
 * 用户口径（2026-11-15）：
 *   · 每只僵尸对每株全息植物最多啃 3 口，第 3 口之后露出嫌弃表情，
 *     然后不管它继续往前走；
 *   · 复用大蒜那套恶心演出（绿脸 + Yuck + 站定），**只是不换行**；
 *   · 被砸 / 被碾 / 被偷不触发 —— 这三条路径不经过这里。
 * 实现在这里而不是 zombie_try_plant_reaction()：那条是「接触即反应」，
 * 而全息系列要的是「先被啃，啃够 3 口才反应」，必须挂在啃食结算之后。
 * 计数按目标格归属（holo_bite_row/col），换一株就重新数。 */
static int zombie_try_holo_grossout(BattleZombiesContext *ctx, Zombie *z,
                                    Plant *target) {
    (void)ctx;
    if (!z || !target) return 0;
    if (target->asleep) return 0;                 /* 睡着的照常啃 */
    if (!garlic_can_trigger(&z->garlic)) return 0; /* 演出中 / 刚结束的冷却 */
    if (z->holo_bite_row != target->row || z->holo_bite_col != target->col) {
        z->holo_bite_row = target->row;
        z->holo_bite_col = target->col;
        z->holo_bite = 0;
    }
    z->holo_bite++;
    if (z->holo_bite < HOLO_BITE_LIMIT) return 0;
    z->holo_bite = 0;
    /* move_row 与当前行相同 => CHANGE 段只往前走、不换行。 */
    garlic_trigger(&z->garlic, z->row, z->row, target->col, target->row);
    z->holo_skip = 1;
    z->holo_skip_row = target->row;
    z->holo_skip_col = target->col;
    audio_sfx_play_names(battle_zombie_melee_chomp_variants, 3);
    z->eating = 0;
    z->attacking = 0;
    z->atk_t = 0.0f;
    z->atk_started = 0;
    return 1;
}

static int zombie_garlic_destination(const TowerDefenseLevelConfig *level,const Zombie *z){
    int candidates[2],preferred[2],n=0,pn=0;
    int col=terrain_zombie_col(z->row,z->x);if(col<0)col=0;if(col>=COLS)col=COLS-1;
    const int stays_on_surface = !battle_zombie_above_water(z);
    int wet=stays_on_surface && (level ? battle_map_cell_is_water(level,z->row,col) : z->in_pool);
    int rows=level?battle_map_row_count(level):ROWS;if(rows<=0||rows>ROWS)rows=ROWS;
    for(int d=-1;d<=1;d+=2){int r=z->row+d;if(r<0||r>=rows)continue;
        candidates[n++]=r;
        int other=stays_on_surface && (level ? battle_map_cell_is_water(level,r,col) : wet);
        if(other==wet)preferred[pn++]=r;
    }
    if(pn)return preferred[pn==2?(rand()&1):0];
    return n?candidates[n==2?(rand()&1):0]:z->row;
}

static int zombie_try_plant_reaction(BattleZombiesContext *ctx, Zombie *z,
                                     Plant *target) {
    Game *w = ctx->world;

    /* 大蒜系驱赶（GarlicComponent.Garlic / GarlicAsync）：
     * 原作 TowerDefensePlantGarlic.AttackDeal("Eat")：
     *   SkipInvincibleHurt(Mathf.Max(10.0, num))  -> 这一口绕过 invincibleHurt，
     *                                               至少给大蒜掉 10 血
     *   character.Garlic()                        -> 然后才启动 2 秒三段演出
     * v82 只看了 _Ready() 里的 invincibleHurt=true，误写成「被啃不结算伤害」，
     * 结果大蒜永远满血、僵尸也没真啃。这里补回「啃一口」：一口伤害 + Chomp 音，
     * 演出开头 0.2s（garlic_biting）由渲染层播 Eat，0.5s 后播 Yuck + 绿脸。
     *
     * 方向对齐 ResolveMoveDirection()：原作 gridPos.Y 是 1-based，
     * 第一行(Y<=1)必向下、最后一行(Y>=gridNum.Y)必向上，中间行按
     * moveDownChance=0.5 随机。C 侧 z->row 是 0-based，所以边界是
     * 0 / ROWS-1（v75 写成「row<=1 都向下」多钉了一行）。
     * src_col/src_row 记下大蒜位置，渲染层据此画飘向僵尸的蒜味臭气。 */
    /* v145：`!target->asleep &&` 只作用于“本体是蒜”这一支；
     * plant_cell_has_garlic_repeller() 查的是同格**其它槽位**，那是独立的
     * 大蒜花盆实体，不受被啃植物睡没睡影响。 */
    /* 魅惑大蒜同时挂了 HYPNO + GARLIC：大蒜支会先 return 1，走不到
     * 下面的 zombie_try_hypno_reaction()，所以这里把它那段 HYPNO_GARLIC_SEC
     * 魅惑一并结掉。type 必须在 plant_apply_damage 前取好（这一口可能啃死它）。 */
    int hypno_on_bite = !target->asleep && pb_is_hypno(target->type);
    if (((!target->asleep && pb_is_garlic_repeller(target->type)) ||
         plant_cell_has_garlic_repeller(w, target)) &&
        garlic_can_trigger(&z->garlic)) {
        int tr = zombie_garlic_destination(ctx->level,z);
        if (tr >= 0 && tr < ROWS && tr != z->row) {
            garlic_trigger(&z->garlic, z->row, tr, target->col, target->row);
            /* 先 trigger 再结伤害：这一口可能把大蒜啃死，plant_destroy()
             * 会把槽位 used 归零，src_col/src_row 必须先在活体上取好。
             * 走统一入口而不是直接扣 hp —— 护盾 / 受伤被动 / 致死亡语照跑。 */
            plant_apply_damage(w, target, GARLIC_BITE_DAMAGE,
                               PLANT_HURT_BITE, ctx->effects->plants);
            if (hypno_on_bite) {
                int was_hypno = z->hypno;
                /* v190：法师/骷髅等免疫僵尸不被魅惑大蒜翻阵营（原作
                 * BuffHypnoses.Enter 先看 unUseBuffFlags）。 */
                if (!zombie_buff_immune(z, TD_BUF_HYPNOSES))
                    zombie_hypnotize(z);
                /* 只有实际翻阵营成功才挂临时魅惑时钟；免疫单位不可
                 * 留下一枚潜伏计时器，日后误清其它魅惑。 */
                if (!was_hypno && z->hypno) z->hypno_t = HYPNO_GARLIC_SEC;
            }
            audio_sfx_play_names(battle_zombie_melee_chomp_variants, 3);
            z->eating = 0;
            z->attacking = 0;
            z->atk_t = 0.0f;
            return 1;   /* 本帧不再走常规啃食，避免一口被结算两次 */
        }
        /* 没有合法目标行（单行地图）：不空转演出，照常啃 */
    }

    return 0;
}

/* T37: post-bite hypnotize effects now have a single owner.
 * Keep the same callback timing: damage and bite happen first. */
static int zombie_try_hypno_reaction(BattleZombiesContext *ctx, Zombie *z,
                                     Plant *target) {
    const BattleZombieHypnoReactionContext reaction = {
        .world = ctx->world,
        .effects = ctx->effects,
        .reset_hp_for_level = zombie_reset_hp_for_level
    };
    return battle_zombie_hypno_reaction_apply(&reaction, z, target);
}

/* v222：植物侧发起的蒜味驱赶（大蒜大嘴花「咬一口 -> 换行」那一半）。
 * 与 zombie_try_plant_reaction() 里「僵尸啃大蒜」支共用同一个 garlic 状态机，
 * 方向规则也照抄：首行必向下、末行必向上、中间行按 50% 随机。
 * src_col/src_row 记发生地点，渲染层据此画飘向僵尸的臭气。
 * 调用方（comp_garlicchomper_try）只负责「咬一口」，换行演出全在这里。 */
/* v311：同一套换行的「僵尸指针」入口。
 * 大蒜三线射手的 Garlic 弹命中点在 battle.c::bullet_hit()，那里手上只有
 * Zombie*（既没有 Game 也没有下标），所以把换行本体抽成这个函数，
 * 下面那个 Game+下标版本改为纯包装。触发资格仍由 garlic 状态机自己把关
 * （演出中 / 冷却中不重复触发），所以子弹命中侧不需要再加概率。 */
int battle_zombies_garlic_repel_one(Zombie *z) {
    if (!z || !z->used || z->hypno) return 0;
    /* v342 大蒜三线射手图鉴：「大蒜子弹会使僵尸换行（车辆、boss、
     * 免控僵尸除外）」。原来这里只判 garlic_can_trigger（演出中 /
     * 冷却），于是一颗大蒜豌豆能把冰车、僵王直接搬到隔壁行。
     * 三道门与植物侧同源：ZombieBoss 的 unUseBuffFlags = 1020 本来就
     * 含 TD_BUF_GARLIC(128)，physique 这一条只是兜底；车类不在 buff 表里，
     * 必须显式排除（对齐 explode_garlic_repel 的 fliterCar）。 */
    if (td_zombie_is_vehicle(zdef(z))) return 0;
    if (zdef(z)->physique >= TD_ZP_BOSS) return 0;
    if (zombie_buff_immune(z, TD_BUF_GARLIC)) return 0;
    if (!garlic_can_trigger(&z->garlic)) return 0;
    int tr = zombie_garlic_destination(g_level,z);
    if (tr < 0 || tr >= ROWS || tr == z->row) return 0;   /* 单行图：不空转演出 */
    garlic_trigger(&z->garlic, z->row, tr, zombie_grid_col(z->x), z->row);
    z->eating = 0;
    z->attacking = 0;
    z->atk_t = 0.0f;
    return 1;
}

int battle_zombies_garlic_repel(Game *w, int zi) {
    if (!w || zi < 0 || zi >= ZOMBIE_COUNT) return 0;
    return battle_zombies_garlic_repel_one(&w->zombies[zi]);
}

static int zombie_try_garlic(Zombie *z, float dt, float spd) {
    /* v82：三段演出独占整帧；演出结束后 garlic_step() 仍要被调用来走冷却。
     * 反应/被熏两段冻结不啃，CHANGE 段由状态机自己播 Walk + 横移。 */
    int active = garlic_active(&z->garlic);
    garlic_step(&z->garlic, dt, &z->row, &z->x, &z->anim, spd);
    /* 原作 AudioPlay("Yuck") 在 reactionDelay 走完、换上绿脸那一刻，
     * 即 REACTION -> GROSSOUT 的边界。状态机只置标志（不依赖音频层），
     * 这里消费一次；掉帧一帧跨多段时标志仍在，不会漏播。 */
    if (z->garlic.yuck_pending) {
        z->garlic.yuck_pending = 0;
        audio_sfx_play("Yuck");
    }
    if (!active) return 0;
    z->eating = 0;
    z->attacking = 0;
    z->atk_t = 0.0f;
    return 1;
}


/* 伤害进入植物现在只有一个入口：plant_apply_damage()（battle_plant_life.c）。
 * 本文件不再保留本地包装 —— 啃食与砸击只在「传哪种 PlantHurtKind」上不同，
 * 多套一层只会让读者两头找。护盾归属（含砸击穿透）、受伤被动、致死销毁
 * 全在那个函数里。
 *
 * 留一段原作依据，免得以后再误读 isSmash 分支：
 *   DestroyAsync()
 *     ├─ NotifyOwnerBeforeDestroy() -> ExplodeComponent.OnOwnerBeforeDestroy()
 *     │    -> ShouldExplodeOnOwnerDeath() -> CommitDeathExplosion()   亡语爆炸
 *     ├─ ExecuteDeathEvents()                                          dieEvent 列表
 *     └─ if (isSmash) SpecialDestroyAsync(Smash)
 *            └─ ApplyDestroySetAsync() -> character.DestroySet()       僵尸坚果出巨人
 * isSmash 只把结尾换成 ApplySmashVisual（压扁贴图），死亡事件与 DestroySet
 * 全都照跑。v90 曾误读那段分支、以为砸死不触发亡语，把两条钩子都挡掉，
 * 制造了「砸死高冰果不炸、砸死僵尸坚果不出巨人」的假 bug。
 */

/* ---- 自爆（v63，TD_ZBF_SELFDESTRUCT）----
 * 对自身周围矩形范围伤害植物。参数来自逆向源码：
 *   ZombieRobot  0.25x0.25 格 @ 500  （死亡自爆：TowerDefenseZombieRobot.DestroySet）
 *   ZombieJackbox 1.5 x1.5  格 @ 1800（计时自爆：出场 RandRange(9,20) 后 ToBomb）
 * 爆炸范围在脚本里是 CreateExplode(pos, Vector2(rx,ry), ...) 明文；伤害是
 * eventList 里 TowerDefenseCharacterEventExplodeHurt 的 num（默认 1800，实例可覆盖）。
 * Robot 覆盖 500，Jackbox 用默认 1800。Robot 额外有「修复同类」亡语（见下）。
 *
 * BalloonBomb uses its separate contact-triggered explosion below, not this timer/death table.
 */
static const ZombieSelfdestructDef ZOMBIE_SELFDESTRUCT_TABLE[] = {
    { "ZombieRobot",        0.25f, 0.25f,  500.0f, 0 },
    { "ZombieJackbox",      1.5f,  1.5f,  1800.0f, 1 },
    /* v126：基因小丑与玩偶匣同款 CreateEffect()（1.5x1.5 / 1800 / 自毁），
     * 只是 eventList 里多挂一个基因突变事件，见 zombie_try_selfdestruct。 */
    { "ZombieJackGene",     1.5f,  1.5f,  1800.0f, 1 },
};

static const ZombieSelfdestructDef *zombie_selfdestruct_def(const Zombie *z) {
    if (!(z->zbh & TD_ZBF_SELFDESTRUCT)) return NULL;
    const char *nm = zdef(z)->name;
    for (unsigned i = 0; i < sizeof(ZOMBIE_SELFDESTRUCT_TABLE)/sizeof(ZOMBIE_SELFDESTRUCT_TABLE[0]); i++)
        if (strcmp(ZOMBIE_SELFDESTRUCT_TABLE[i].name, nm) == 0)
            return &ZOMBIE_SELFDESTRUCT_TABLE[i];
    return NULL;
}

/* 范围爆炸：对矩形内所有敌对目标结算（植物用 plant_apply_damage 走护盾/
 * 亡语/死亡钩子）。判重用独立的 self_done，不再拿 self_t 的正负号兼用
 * ——那正是 v126 修掉的自爆失效根因。
 * Robot 额外亡语「修复同类」：爆炸后遍历场上其它 ZombieRobot（未死且血<3000），
 * 最多 5 只，每只 Health(min(500, 3000-hp))（原作 DestroySet 同段逻辑）。 */
static void zombie_selfdestruct_explode(BattleZombiesContext *ctx, Zombie *z) {
    const ZombieSelfdestructDef *d = zombie_selfdestruct_def(z);
    if (!d || z->self_done) return;   /* 无自爆 / 已炸过 */
    z->self_done = 1;
    float bx = z->x;
    /* v126：cell_cx/cell_cy 是 W2SX 缩放后的屏幕坐标，半径必须同口径 S()，
     * 否则 1.5 格在画面上会差一个 WORLD_SCALE(0.9067) 的系数。 */
    float rx = S(d->range_x * CELL_W);
    float ry = S(d->range_y * CELL_H);
    /* v198：残留物版本的地刺会被小丑/基因小丑自爆清掉（范围与植物侧同口径）。 */
    battle_world_spikerind_explode(ctx->world, bx, cell_cy(z->row), rx, ry);
    if (z->hypno) {
        /* 被魅惑的小丑阵营翻到植物方：原作 CreateExplode(camp) 打僵尸，
         * 和植物侧灰烬是同一个 GetCharactersForGridWindowList 语义。
         * v132：改用不裁剪草坪边界的格窗口，草坪边缘外的僵尸不再漏。 */
        int range_rows = (int)d->range_y;
        int range_cols = (int)d->range_x;
        if (range_rows < 0) range_rows = 0;
        if (range_cols < 0) range_cols = 0;
        int center_col = zombie_grid_col(z->x);
        for (int i = 0; i < ZOMBIE_COUNT; ++i) {
            Zombie *t = &ctx->world->zombies[i];
            if (!t->used || t == z || t->hypno || t->dying) continue;
            /* v279：载具按包围盒占用的格列区间判，与植物侧爆炸同口径。 */
            if (!battle_zombie_in_grid_window(z->row, center_col, range_rows, range_cols,
                                              t)) continue;
            ctx->effects->plants->damage_zombie(t, d->hurt);
        }
        return;   /* 友军自爆不再伤植物，Robot 修复同类也不适用 */
    }
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            Plant *hits[TD_SLOT_COUNT];
            int count=plant_damage_targets_cell(ctx->world,r,c,hits);
            for (int sl = 0; sl < count; sl++) {
                Plant *t = hits[sl];
                if (!t->used) continue;
                /* v171：地刺王扎在地里，小丑/基因小丑的爆炸炸不掉它。 */
                if (strstr(zdef(z)->name, "Jack")) {
                    const TowerDefensePlantRow *pd = pdef(t->type);
                    if (pd && pd->saveName && !strcmp(pd->saveName, "PlantSpikeRock"))
                        continue;
                }
                float cx = cell_cx(c);
                float cy = cell_cy(r);
                if (fabsf(cx - bx) <= rx && fabsf(cy - cell_cy(z->row)) <= ry)
                    plant_apply_damage(ctx->world, t, d->hurt,
                                       PLANT_HURT_BITE, ctx->effects->plants);
            }
        }
    }
    /* Robot 修复同类（v63）：原作 DestroySet 爆炸后遍历同名组，
     * 最多 5 只、未死（!die && !nearDie）且 hitpoints<3000 的同类，加血补到 3000 封顶。 */
    if (strcmp(zdef(z)->name, "ZombieRobot") == 0) {
        int healed = 0;
        for (int i = 0; i < ZOMBIE_COUNT && healed < 5; i++) {
            Zombie *o = &ctx->world->zombies[i];
            if (!o->used || o == z || o->dying) continue;
            if (o->type != z->type) continue;         /* 只修同类型 Robot */
            if (o->hp >= 3000.0f) continue;           /* 上限 3000 */
            float add = 500.0f;
            if (o->hp + add > 3000.0f) add = 3000.0f - o->hp;
            o->hp += add;
            healed++;
        }
    }
}

/* 计时自爆（Jackbox / JackGene）：出场 9~20 秒后原地爆炸并 Destroy()。
 * 原作 TowerDefenseZombieJackbox.BatchUpdate：timer += delta * timeScale，
 * timer >= time 时 SendStateEvent(ToBomb) -> BombEntered 播 "JackSurprise"，
 * Bomb 动画播完 AnimeCompleted("Bomb") -> CreateEffect() + Destroy()。
 * CreateEffect = JACKBOX_EXPLOSION 粒子 + CreateExplode(1.5x1.5 格, 1800)
 *              + AudioPlay("ExplodeCherrybomb")；基因小丑的 eventList
 *              里额外挂 TowerDefenseCharacterEventGeneExplode。
 *
 * v126 修正：旧实现到点只调 start_death，指望下一帧 zombie_try_death 里
 * 的 `self_t >= 0` 触发爆炸；但倒计时每帧减 dt 几乎必然落到负数，判定
 * 恒假，于是玩偶匣僵尸只是静默死亡、从不自爆。现在到点就在本次更新内
 * 一次性结算（突变 -> 范围伤害 -> 粒子/音效 -> 自毁），不再绕死亡通道。
 * 返回 1 表示本帧已自毁、消费了这次更新。 */
static int zombie_try_selfdestruct(BattleZombiesContext *ctx, Zombie *z,
                                   float dt, int control_held_on_entry) {
    const ZombieSelfdestructDef *d = zombie_selfdestruct_def(z);
    if (!d || !d->timed || z->self_done) return 0;
    /* 原作 timer 乘 timeScale：冻结/黄油/冰封期间 timeScale=0，引信停表。
     * T13 把 Buff 更新时间挪到技能前；这里必须看“本帧入口快照”，
     * 否则 freeze 在同一帧归零会让引信额外走一次 dt。
     * 已进死亡态（被玩家提前打死）时 CanRunAbility() 为假。 */
    if (z->dying || control_held_on_entry) return 0;
    if (z->self_t > 0.0f) z->self_t -= dt;
    if (z->self_t <= 0.75f && !z->jack_warn) {
        z->jack_warn = 1;
        audio_sfx_play("JackSurprise");   /* BombEntered：盒盖弹开的预警 */
    }
    if (z->self_t > 0.0f) return 0;
    z->self_t = 0.0f;                    /* 钳到 0，不再留下负数 */
    /* 基因小丑：同一根引信同时结算 3x3 基因突变（原作与 ExplodeHurt
     * 属于同一次 CreateExplode 的 eventList）。 */
    if (z->zbh & TD_ZBF_GENE) zombie_gene_payload(ctx, z);
    zombie_selfdestruct_explode(ctx, z);  /* 1.5x1.5 格 @1800 */
    /* JACKBOX_EXPLOSION 粒子：移植版复用植物侧樱桃炸弹云（kind 13）。 */
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) if (!ctx->world->impacts[i].kind) {
        ctx->world->impacts[i] = (ImpactVisual){
            z->x, cell_foot(z->row) + S(roof_dy_x(ctx->world, z->x) - 30.0f),
            0.0f, 13, 1.0f };
        break;
    }
    audio_sfx_play("ExplodeCherrybomb");
    z->used = 0;   /* 原作 Destroy()：本体立即消失，不走死亡动画、不掉钱 */
    return 1;
}

/* 寒冰菇冰车（v65，TD_ZBF_COLDFIELD）：计时到点 -> 全场植物冻结 3s + 20 伤害，自己消失。
 * 原作 TowerDefenseZombieZamboniIceShroom.BatchUpdate：
 *   time = RandRange(25,30)，timer>=time 时 CreateColdEffect(camp, gridPos) + Destroy()。
 *   CreateColdEffect = CreateSnowEventList：EventForzen{time=3.0} + EventHurt{num=20}，
 *   对敌方（僵尸的敌人 = 植物）全场生效。对称于植物 freezer 的「全场冻结僵尸」。 */
static int zombie_try_coldfield(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (!(z->zbh & TD_ZBF_COLDFIELD)) return 0;
    if (z->cold_t > 0.0f) { z->cold_t -= dt; return 0; }
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *t = &ctx->world->plants[r][c][sl];
                if (!t->used) continue;
                /* v285：骄阳仙人掌免疫冰冻 —— 冻结状态不挂，20 点伤害照吃。 */
                if (!pb_freeze_immune(t->type) && !plant_cold_guard_active(t))
                    t->freeze = 3.0f;   /* 全场冻结 3 秒 */
                plant_apply_damage(ctx->world, t, 20.0f,
                                   PLANT_HURT_BITE, ctx->effects->plants);   /* +20 伤害 */
            }
        }
    }
    z->used = 0;   /* 原作 Destroy()：直接消失，不播死亡动画 */
    return 1;
}

/* 基因炸弹（v65，TD_ZBF_GENE）：计时到点 -> 3x3 范围基因突变，自己消失（原作 Destroy()）。
 * 原作 TowerDefenseZombieJackGene + TowerDefenseCharacterEventGeneExplode.Run：
 *   僵尸（非 BOSS、未死/濒死跳过）-> TransformTo("ZombieNormal")；
 *   植物 -> TransformPlantsTo("PlantPeaShooterSingle")：整格植物全部移除，留 1 株单发豌豆，
 *       继承最后一株血量；被南瓜机器人（移植版以 shield 近似）保护的整格跳过；
 *   其它目标 -> 1800 伤害（移植版无此类实体，略）。 */
/* v126：把「到点后的结算」抽成独立函数，好让玩偶匣自爆通道在点爆的
 * 同一帧先做基因突变（原作二者同属一次 CreateExplode 的 eventList）。 */
static void zombie_gene_payload(BattleZombiesContext *ctx, Zombie *z) {
    int cr = z->row;
    int cc = zombie_col(z->x);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *t = &ctx->world->zombies[i];
        /* v126：不能把施法者自己也变种。原通道结算完立刻 Destroy() 所以
         * 看不出来；现在突变与自爆同帧串联，一旦把自己改成 ZombieNormal，
         * 随后的 zombie_selfdestruct_def() 查名字/标志都会失败，爆炸又会丢。 */
        if (t == z) continue;
        if (!t->used || t->hypno) continue;
        if (t->dying) continue;
        if (abs(t->row - cr) > 1) continue;
        if (abs(zombie_col(t->x) - cc) > 1) continue;
        /* BOSS 不变种（physique == TD_ZP_BOSS） */
        const TowerDefenseZombieDef *d = zdef(t);
        if (d && d->physique == TD_ZP_BOSS) continue;
        /* 已经是普通僵尸则跳过（避免重复重建） */
        if (t->type == ztype_by_name("ZombieNormal")) continue;
        /* T31：所有类型替换都由同一个组件重建入口完成。此前只改
         * type/hp/speed/behave，旧的 fire_id / ability_t / produce_id /
         * burst 仍在继续执行，普通僵尸可能继承上一种僵尸的开火/召唤。
         * 本路径依旧保留 v166 小僵尸模式的 HP 缩放、原先的基础步速，
         * 以及不变的槽位 generation / 位置。 */
        if (!battle_zombie_transform_type(ctx->world, t, "ZombieNormal"))
            continue;
        const TowerDefenseZombieDef *nd = zdef(t);
        zombie_reset_hp_for_level(t, nd);
        t->speed = S(nd->speed);  /* preserve gene's previous movement scale */
        t->landed_past_lawn = 0;
    }

    /* 植物分支（v65 收尾）：3x3 范围内每格做「整格变种」。
     * 原作 mapCell.TransformPlantsTo("PlantPeaShooterSingle")：收集该格所有未死植物 ->
     *   全部移除，只留 1 株单发豌豆射手并继承最后一株血量；被南瓜保护（shield）的整格跳过。
     * 遍历格子而非单株，避免同格重复处理。 */
    int pea = ptype_by_name("PlantPeaShooterSingle");
    if (pea > 0) {
        for (int r = cr - 1; r <= cr + 1; r++) {
            if (r < 0 || r >= ROWS) continue;
            for (int c = cc - 1; c <= cc + 1; c++) {
                if (c < 0 || c >= COLS) continue;
                int protected_cell = 0, used_any = 0, survivor = -1;
                for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                    Plant *t = &ctx->world->plants[r][c][sl];
                    if (!t->used) continue;
                    used_any = 1;
                    if (t->shield) { protected_cell = 1; break; }
                }
                if (!used_any || protected_cell) continue;
                for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                    Plant *t = &ctx->world->plants[r][c][sl];
                    if (t->used) { survivor = sl; break; }
                }
                if (survivor < 0) continue;
                float keep_hp = ctx->world->plants[r][c][survivor].hp;
                for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                    if (sl == survivor) continue;
                    ctx->world->plants[r][c][sl].used = 0;
                }
                Plant *sp = &ctx->world->plants[r][c][survivor];
                sp->type = pea;
                sp->hp = sp->max_hp = keep_hp > 0.0f ? keep_hp : pdef(pea)->hitpoints;
                sp->fire_timer = 0.0f; sp->sun_timer = 0.0f;
                sp->burst_timer = 0.0f; sp->burst_left = 0;
                sp->melee_timer = 0.0f; sp->act_timer = 0.0f; sp->act_done = 0;
                sp->magnet_timer = 0.0f; sp->chew_timer = 0.0f; sp->patch_timer = 0.0f;
                sp->haste = 0.0f; sp->splat_left = 0; sp->splat_timer = 0.0f;
                sp->spike_timer = 0.0f; sp->rain_timer = 0.0f; sp->rain_left = 0;
                sp->rain_tick = 0; sp->rain_total = 0; sp->rain_seed = 0;  /* v188 */
                sp->spawn_timer = 0.0f; sp->arm_timer = 0.0f; sp->armed = 1;
                sp->explode_timer = 0.0f;
                sp->floating = 0; sp->shield = 0; sp->shield_hp = 0;
                sp->grow_timer = 0.0f; sp->grown = 0; sp->freeze = 0.0f;
            }
        }
    }
}

/* 基因炸弹的独立计时通道：只给「不带 SELFDESTRUCT」的 GENE 僵尸用。
 * v126：基因小丑（JackGene）behave = 576(GENE|SELFDESTRUCT)，引信已由
 * zombie_try_selfdestruct 统一驱动并顺带调用 zombie_gene_payload，
 * 这里直接放行，避免两个计时器重复结算 / 重复 Destroy。 */
static int zombie_try_gene(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (!(z->zbh & TD_ZBF_GENE)) return 0;
    if (z->zbh & TD_ZBF_SELFDESTRUCT) return 0;
    if (z->gene_t > 0.0f) { z->gene_t -= dt; return 0; }
    zombie_gene_payload(ctx, z);
    z->used = 0;   /* 原作 Destroy() */
    return 1;
}

/* v337：蹦极空投的 payload 下落段。
 * 与载体的 Drop 段共用 BUNGI_TOP_Z / BUNGI_DROP_SEC，且在同一帧起步，
 * 所以两边逐帧重合；高度再减掉 payload 自身站立高度，让它挂在载体脚下
 * 而不是和载体叠在同一处（见 battle_bungi_carry_end_z）。
 * 落地那一帧解掉 airdrop，之后完全按普通僵尸走。 */
static int zombie_try_airdrop(Zombie *z, float dt) {
    if (!z->airdrop) return 0;
    const float h = battle_bungi_carry_end_z(z->type);
    z->drop_t += dt;
    float t = z->drop_t / BUNGI_DROP_SEC;
    if (t > 1.0f) t = 1.0f;
    z->drop_z = BUNGI_TOP_Z * (1.0f - t) - h;
    if (z->drop_z < 0.0f) z->drop_z = 0.0f;
    z->eating = 0;
    z->attacking = 0;
    if (t >= 1.0f || z->drop_z <= 0.0f) {
        z->airdrop = 0;
        z->drop_z = 0.0f;
        z->drop_t = 0.0f;
        z->anim = 0.0f;
    }
    return 1;
}

/* T35: bungee continues to run in the same exclusive pre-control slot. */
static int zombie_try_bungee(BattleZombiesContext *ctx, Zombie *z, float dt,
                             int control_held) {
    const BattleZombieBungeeContext bungi = { .world = ctx->world };
    return battle_zombie_bungee_tick(&bungi, z, dt, control_held);
}

/* ---- v191 泳池：入水 / 出水 ----------------------------------------
 * 原作 Zombie::UpdateZombiePool() + UpdateZombie():
 *   aIsPoolSquare = IsPoolSquare(PixelToGridX(mX + 75)) &&
 *                   IsPoolSquare(PixelToGridX(mX + 45)) && mX < 680;
 *   if (!mInPool && aIsPoolSquare)  { HEIGHT_IN_TO_POOL;  mInPool = true;  PoolSplash(true); }
 *   else if (mInPool && !aIsPoolSquare) { HEIGHT_OUT_OF_POOL; StartWalkAnim(0); }
 * 高度：HEIGHT_IN_TO_POOL 每帧 -- 到 -40*mScaleZombie；
 *       HEIGHT_OUT_OF_POOL 每帧 ++ 到 0（Snorkel 每帧 +2）。
 * 原版 100fps，所以换算成 100 世界单位/秒。
 *
 * 为什么要「两点都在水格」：只判身体中心会让半只脚跨上岸的僵尸在水陆之间
 * 反复闪（每帧入水/出水各播一次水花）。
 * ---------------------------------------------------------------- */
/* ---- v125：植物僵尸的产阳光（ProduceComponent）------------------------
 * 原作每个「向日葵系」植物僵尸都在 _Ready() 里取 ProduceComponent 并写：
 *   TowerDefenseZombieNormalSunflower: produceInterval=25, sunNum=25
 *   TowerDefenseZombieImpSunShroom  : produceInterval/sunNum 同名同义
 * 所以它们一边走向房子一边掉阳光。表只登记关卡里真的会刷出来的那些
 * （td_levels_data.h 引用统计：Sunflower 314 处；ImpSunShroom 0 处，
 * 等有图/有波次再补）。interval/value 都来自各自 .cs 的默认值。
 * ------------------------------------------------------------------- */
/* v190：与植物侧 SUN_GLOW_LEAD(0.8s) 同口径的产阳光前导辉光窗口。
 * 原作 ProduceComponent.glowLeadTime=1.5 / glowFadeInTime=1.5，移植版
 * 植物侧压到 0.8s，僵尸侧跟随植物侧，避免两套节奏。 */
#define Z_SUN_GLOW_LEAD 0.8f
static const ZombieProduceDef ZOMBIE_PRODUCE_DEFS[] = {
    /* v190（用户 2026-11-10）：向日葵僵尸单颗价值 25 -> 15。
     * interval 仍是原作 produceInterval=25.0，不改周期。 */
    { "ZombieNormalSunflower", 25.0f, 15 },
    /* v125 小鬼阳光菇：produceInterval=10 / sunNum=15（TowerDefenseZombieImpSunShroom） */
    { "ZombieImpSunShroom",    10.0f, 15 },
};
#define ZOMBIE_PRODUCE_COUNT ((int)(sizeof(ZOMBIE_PRODUCE_DEFS)/sizeof(ZOMBIE_PRODUCE_DEFS[0])))

static int zombie_produce_index(const char *name) {
    if (!name) return -1;
    for (int i = 0; i < ZOMBIE_PRODUCE_COUNT; ++i)
        if (!strcmp(ZOMBIE_PRODUCE_DEFS[i].zombie, name)) return i;
    return -1;
}

static float zombie_produce_interval(int produce_id) {
    if (produce_id <= 0 || produce_id > ZOMBIE_PRODUCE_COUNT) return 0.0f;
    return ZOMBIE_PRODUCE_DEFS[produce_id - 1].interval;
}

/* 产出推进：与走路/啃食完全并行（原作是独立组件，啃植物时照样产）。
 * 冰冻/黄油/冰封期间暂停 —— 这几个状态在原作里是 timeScale=0 的停顿，
 * 计时器理应不动，否则解冻瞬间会「补发」一颗阳光。 */
static void zombie_try_produce(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (z->produce_id <= 0) { z->sun_glow_t = 0.0f; return; }
    /* 停顿态不推进计时，辉光也一并熄灭，免得解冻瞬间还挂着一团黄光。 */
    if (z->dying || z->freeze > 0.0f || z->butter || z->seal_t > 0.0f) {
        z->sun_glow_t = 0.0f;
        return;
    }
    const ZombieProduceDef *d = &ZOMBIE_PRODUCE_DEFS[z->produce_id - 1];
    z->produce_t -= dt;
    /* v190：产阳光前导辉光。原作 ProduceComponent 在出阳光前会先让本体
     * 渐亮（glowLeadTime / glowFadeInTime），移植版 v167 只给植物侧接了
     * sun_glow_t；这里补上僵尸侧，口径与 plant_update_sun 完全一致：
     * 距下次产出不足 Z_SUN_GLOW_LEAD 秒时相位 0->1 线性爬升，出阳光那
     * 一帧恰好满辉光。产出后不手动清零 —— produce_t 复位为 interval，
     * 下一帧 u<0 自动熄灭，与植物侧同口径。 */
    {
        float u = (Z_SUN_GLOW_LEAD - z->produce_t) / Z_SUN_GLOW_LEAD;
        if (u < 0.0f) u = 0.0f;
        if (u > 1.0f) u = 1.0f;
        z->sun_glow_t = u;
    }
    if (z->produce_t > 0.0f) return;
    z->produce_t = d->interval;
    /* 掉落点用僵尸当前站位，重量与植物侧同口径：格中心往上 10px，
     * 由 battle_world_spawn_sun 自带的 vy=70 往下落到地面。 */
    battle_world_spawn_sun(ctx->world, z->x, cell_cy(z->row) - 10.0f, d->value);
}

/* ---- v146：魅惑附魔 ---------------------------------------------------
 * 阳光魅惑菇（HypnoShroomSun.cs:44）：被它魅惑的僵尸挂 ProduceComponent，
 *   produceInterval=5.0 / num=25，produceType 按阵营取 Sun。这是一次性的
 *   附魔，与僵尸自身是不是向日葵僵尸无关 —— 所以单独一套计时，不复用
 *   ZOMBIE_PRODUCE_DEFS（那张表按僵尸名字查，且是它的固有产出）。
 * 冰炬魅惑菇（HypnoShroomIce.cs:88）：被魅惑的僵尸死时触发 ExplodeComponent
 *   explodeMethod="Line" + explodeJalaFireType="IceFire" + explodeJalaNum=1800，
 *   即**整行**冰火：1800 伤害、冰冻 3 秒、减速 15 秒。移植版照辣椒僵尸的
 *   整行结算写一遍，只打敌方阵营（hypno==0）—— 这只自己已经是友军。
 * 荧光魅惑菇的 BuffRadiance 移植版不复刻：它本体只是夜间光照/发光
 *   （ApplyGameplayState 给 instance.physiqueTypeFlags 置 LIGHT 位），
 *   唯一的数值是 flashOnDeath 死亡时给同格 1x1 窗口的敌对角色挂
 *   BuffDizziness(time=5.0)。移植版既没有光照系统、也没有「眩晕」
 *   状态机（定身只能借 butter_time，会画出黄油），而看不见的定身
 *   更像卡住，所以这里只保留翻阵营 + 发光不做。 */
/* T13：魅惑阳光 Buff 自身的 5s 周期独立于 Walk/Fire/Ability；
 * 仅由 zombie_tick_status_phase() 调用，死亡后不再掉落。 */
static void zombie_try_hypno_sun_buff(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (!(z->hypno_buff & HYPNO_BUFF_SUN)) return;
    if (z->dying) return;
    z->hypno_sun_t -= dt;
    if (z->hypno_sun_t > 0.0f) return;
    z->hypno_sun_t = 5.0f;
    battle_world_spawn_sun(ctx->world, z->x, cell_cy(z->row) - 10.0f, 25);
}

static void zombie_hypno_ice_death(BattleZombiesContext *ctx, Zombie *z) {
    if (z->row < 0 || z->row >= ROWS) return;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *t = &ctx->world->zombies[i];
        if (!t->used || t == z) continue;
        if (t->hypno) continue;              /* 只烧敌方阵营 */
        if (t->row != z->row) continue;      /* Line = 整行 */
        ctx->effects->plants->damage_zombie(t, 1800.0f);
        /* v318（用户 2026-11-17）：「冰炬魅惑菇可以冻结被烧到的单位 8s
         * （如果没烧死的话）」。原口径是冻结 3 秒，这里提到 8 秒，且改成
         * 「取较长一份」—— 原本是无条件赋值，会把正在冻更久（10s）的单位
         * 缩短回 3 秒。1800 整行伤害与 15 秒减速都不动。 */
        if (t->used && !t->dying) {
            if (t->freeze < 8.0f) t->freeze = 8.0f;
            t->slow = 15.0f;
        }
    }
    /* 2026-12-12：此前只有伤害/冻结，没有画面。复用植物侧冰焰魅惑菇的
     * IceFire 整行火焰（kind 15），从死亡僵尸所在列向两侧铺开。 */
    battle_plants_fire_line_visual(ctx->world, z->row, zombie_grid_col(z->x), 15);
    /* 仓库没有冰焰专属爆炸音（IceFirePea 的 Ignite 只是命中音），
     * 与植物侧火焰型爆炸同口径复用 ExplodeJalapeno。 */
    audio_sfx_play("ExplodeJalapeno");
}

/* ---- v307：荧光魅惑菇附魔的死亡闪光（TowerDefenseCharacterBuffRadiance）----
 * PlayDeathFlash -> PlayFlashEffect + ApplyFlashDizziness：
 *   GetCharactersForGridWindowList(center.X, center.Y, 1, 1, ...) —— 以死亡格
 *   为中心的 3x3 窗口，逐个 `camp != character.camp` 的活体挂
 *   BuffDizziness{time = 5.0}。零伤害，纯控制。
 * 触发条件里还有 `!deathFlashRequireSameCamp || !IsCampFlipped()`：
 * 这只僵尸必须还在植物方（hypno == 1）才会炸，中途翻回敌方就不炸 ——
 * 下面这条 return 就是它。 */
static void zombie_hypno_light_death(BattleZombiesContext *ctx, Zombie *z) {
    if (!z->hypno) return;                       /* IsCampFlipped() */
    int zr = z->row;
    int zc = zombie_grid_col(z->x);
    if (zr < 0 || zc < 0) return;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *t = &ctx->world->zombies[i];
        if (!t->used || t == z || t->dying) continue;
        if (t->hypno) continue;                  /* camp != character.camp */
        if (abs(t->row - zr) > 1) continue;
        if (abs(zombie_grid_col(t->x) - zc) > 1) continue;
        if (zombie_buff_immune(t, TD_BUF_DIZZINESS)) continue;
        if (t->dizziness_t < 5.0f) t->dizziness_t = 5.0f;
    }
}

/* ---- v125：窝瓜僵尸的跳砸（TowerDefenseZombieNormalSquash）-------------
 * 原作不是「走到植物面前啃」，而是 Walk 里一发现目标就 StartSquashJump：
 *   0.5s 内把头部 tween 到目标格（JumpUp 动画），随后 JumpDown 落地，
 *   CreateExplode(savePos, 0.5 x 0.2 格) + "GargantuarThump" + 震屏，
 *   0.5 秒后 Die（头部隐藏）。
 * 移植版没有头部的 JumpUp/JumpDown 动画条（植物头是烘焙静态图），
 * 所以用**整只僵尸的抛物线位移**表现这一跳：起跳点 -> 目标格中心，
 * 高度 sin(π·p)·140px，砸下段 0.1 秒压回地面。观感与「跳过去坐死」
 * 一致，也保留了原作「跳起来这段时间不吃子弹」的语义（这里用
 * sq_state != 0 让僵尸不再被当啃食目标处理）。
 * 砸中伤害取窝瓜植物的 1800，走 SMASH 通道（穿透南瓜壳）。
 * ------------------------------------------------------------- */
static int zombie_try_squash(BattleZombiesContext *ctx, Zombie *z, float dt,
                             Plant *target, int tcol) {
    if (strcmp(zdef(z)->name, "ZombieNormalSquash")) return 0;
    if (z->sq_state == 0) {
        if (!target || tcol < 0 || tcol >= COLS) return 0;
        z->sq_state = 1;
        z->sq_t = 0.0f;
        z->sq_x0 = z->x;
        z->sq_x1 = cell_cx(tcol);
        z->sq_lift = 0.0f;
        z->eating = z->attacking = 0;
        return 1;
    }
    if (z->sq_state == 1) {
        /* 跳起 0.5 秒：横向插值到落点，纵向走一条正弦弧线 */
        z->sq_t += dt;
        float p = z->sq_t / 0.5f;
        if (p > 1.0f) p = 1.0f;
        z->x = z->sq_x0 + (z->sq_x1 - z->sq_x0) * p;
        z->sq_lift = sinf(p * 3.14159265f) * S(140.0f);
        if (z->sq_t >= 0.5f) { z->sq_state = 2; z->sq_t = 0.0f; }
        return 1;
    }
    if (z->sq_state == 2) {
        /* 砸下 0.1 秒：从最高点压回地面，落地瞬间结算 */
        z->sq_t += dt;
        float p = z->sq_t / 0.1f;
        if (p > 1.0f) p = 1.0f;
        z->sq_lift = S(140.0f) * (1.0f - p);
        if (z->sq_t >= 0.1f) {
            z->sq_lift = 0.0f;
            int col = zombie_col(z->x);
            /* 0.5 格宽的落点：只覆盖落点那一列（0.5 格半径正好半格，
             * 相邻格中心在 1 格外，不该被波及）。 */
            if (col >= 0 && col < COLS) {
                for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                    Plant *q = &ctx->world->plants[z->row][col][sl];
                    if (!q->used) continue;
                    plant_apply_damage(ctx->world, q, 1800.0f,
                                       PLANT_HURT_SMASH, ctx->effects->plants);
                }
            }
            audio_sfx_play("GargantuarThump");
            z->sq_state = 3;
            z->sq_t = 0.0f;
        }
        return 1;
    }
    /* sq_state == 3：砸完静置 0.5 秒后消失（原作 Die + 头部隐藏） */
    z->sq_t += dt;
    if (z->sq_t >= 0.5f) z->used = 0;
    return 1;
}

/* ---- v125：大嘴花僵尸的一口吞（TowerDefenseZombieNormalChomper）---------
 * 原作 _Ready(): chomperComponent.chewTime = chewTime(10.0)，
 *   _attackComponent2.SetCheckAreaSegmentLengthX(0, grid.X)
 * 命中即 ChomperComponent 直接吞掉目标（biteAttack=-1，不走伤害），
 * 然后**原地咀嚼 chewTime=10 秒**：这 10 秒它站桩、不能再咬，是玩家
 * 唯一的反击窗口。移植版此前把它当普通僵尸照啃 100 dps，毫无特征。
 * 这里：碰到第一株植物 -> 立刻结算「吞掉」（1800 秒杀）+ "BigChomp"，
 * 然后进入 10 秒咀嚼硬直（chomp_t 递减，期间不走路不啃）。
 * ------------------------------------------------------------- */
static int zombie_try_chomper(BattleZombiesContext *ctx, Zombie *z, float dt,
                              Plant *target, int tcol) {
    if (strcmp(zdef(z)->name, "ZombieNormalChomper")) return 0;
    (void)tcol;
    /* 咀嚼硬直：站桩，啥也不干 */
    if (z->chomp_t > 0.0f) {
        z->chomp_t -= dt;
        z->eating = z->attacking = 0;
        return 1;
    }
    if (!target) return 0;
    /* 一口闷：秒杀目标（护盾穿透，走 SMASH），自己进入 10 秒咀嚼 */
    plant_apply_damage(ctx->world, target, 1800.0f,
                       PLANT_HURT_SMASH, ctx->effects->plants);
    audio_sfx_play("BigChomp");
    z->chomp_t = 10.0f;
    z->eating = z->attacking = 0;
    return 1;
}

/* ---- v125：缠绕海草僵尸的拖拽（TowerDefenseZombieSnorkleTanglekelp）------
 * 原作 TanglekelpComponent: grabNum=1 / dragDelay=0.5 / destroyUse=true /
 *   targetDestroyUse=true / dragAudio="Floop"。行为是「碰到第一株植物就
 * 抓住，0.5 秒后把它拖进水里秒杀，自己跟着一起消失」——一对一同归于尽，
 * 不是站桩啃。移植版此前就是普通僵尸照啃（关卡里 70 处引用，影响很大）。
 * 这里：碰到目标 -> 抓取 0.5 秒（站桩）-> 结算双方同时消失 + "Floop"。
 * 水面判定从简：不区分陆地/水中，只要抓到就同归于尽（原作泳池里才有效，
 * 但本作大量关卡就是普通草坪，按同归处理辨识度更高、也更简单）。
 * ------------------------------------------------------------- */
static int zombie_try_tanglekelp(BattleZombiesContext *ctx, Zombie *z, float dt,
                                 Plant *target) {
    if (strcmp(zdef(z)->name, "ZombieSnorkleTanglekelp") &&
        strcmp(zdef(z)->name, "ZombieSnorkleDoomTanglekelp")) return 0;
    if (z->grab_t > 0.0f) {
        /* 抓取中：站桩 0.5 秒，到点双方同归于尽 */
        z->grab_t -= dt;
        z->eating = z->attacking = 0;
        if (z->grab_t <= 0.0f) {
            if (z->grab_col >= 0 && z->grab_col < COLS) {
                for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                    Plant *q = &ctx->world->plants[z->row][z->grab_col][sl];
                    if (q->used)
                        plant_apply_damage(ctx->world, q, 1800.0f,
                                           PLANT_HURT_SMASH, ctx->effects->plants);
                }
            }
            audio_sfx_play("Floop");
            z->used = 0;   /* destroyUse：拉完自己也消失 */
        }
        return 1;
    }
    if (!target) return 0;
    z->grab_t = 0.5f;
    z->grab_col = target->col;   /* 目标所在格列，结算时定位 */
    z->eating = z->attacking = 0;
    return 1;
}

/* ---- v125：辣椒僵尸 / 辣椒火炬僵尸的整行自爆 ---------------------------
 * 原作 BatchUpdate：出场计时走满 time 就播 "Explode"，AnimeCompleted 调
 * CreateJalapenoFire(camp, gridPos, 1800) —— 整行 1800 灰烬伤害（火能烧
 * 空中），自己随即死亡。所以它不是「走到房子」，而是「走一段路以后把这
 * 一行烧穿」，对玩家来说是必须优先处理的威胁。
 * 两种僵尸同构，只是计时与音效不同（均来自各自 .cs 的默认值）：
 *   ZombieNormalJalapeno : time = RandRange(25,30)，音 ExplodeJalapeno
 *   ZombieNormalJalatorch: time = RandRange(7,10) ，音 ReverseExplosion
 * 计时放在 jala_t，到点一次性结算整行并消失。
 * ------------------------------------------------------------- */
static int zombie_try_jalapeno(BattleZombiesContext *ctx, Zombie *z, float dt) {
    int is_torch = !strcmp(zdef(z)->name, "ZombieNormalJalatorch");
    if (strcmp(zdef(z)->name, "ZombieNormalJalapeno") && !is_torch) return 0;
    if (z->jala_done) return 0;
    /* 冰冻/黄油/冰封期间停表（原作 timeScale=0 时 delta 不推进计时） */
    if (z->dying || z->freeze > 0.0f || z->butter || z->seal_t > 0.0f) return 0;
    z->jala_t -= dt;
    if (z->jala_t > 0.0f) return 0;
    z->jala_done = 1;
    if (z->row >= 0 && z->row < ROWS) {
        for (int c = 0; c < COLS; ++c) {
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                Plant *q = &ctx->world->plants[z->row][c][sl];
                if (!q->used || q->floating) continue;   /* 火能烧空中槽位 */
                plant_apply_damage(ctx->world, q, 1800.0f,
                                   PLANT_HURT_BULLET, ctx->effects->plants);
            }
            if (battle_is_dave_chapter_six(ctx->level))
                battle_plants_heat_cell(ctx->world, z->row, c);
        }
    }
    audio_sfx_play(is_torch ? "ReverseExplosion" : "ExplodeJalapeno");
    /* 2026-12-12：此前自爆只有音效、没有火焰画面。复用火爆辣椒的 Fire
     * 整行火焰（kind 14），从自爆僵尸所在列向两侧铺开。 */
    battle_plants_fire_line_visual(ctx->world, z->row, zombie_grid_col(z->x), 14);
    z->used = 0;
    return 1;
}

/* ---- v125：毁灭菇僵尸的反向爆炸（TowerDefenseZombieNormalDoomShroom）----
 * 原作 BatchUpdate: time = RandRange(25,30)；timer 走满后
 *   AudioPlay("ReverseExplosion") + head 播 "Explode" ->
 *   explodeComponent.Explode()（3x3、1800 伤害）
 * 与辣椒僵尸同一套「出场计时」，只是范围从整行变成 3x3，音效不同。
 * 特效用与植物侧毁灭菇爆炸同一块贴图（kind 20 的上升蘑菇云）。
 * ------------------------------------------------------------- */
static int zombie_try_doom(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (strcmp(zdef(z)->name, "ZombieNormalDoomShroom")) return 0;
    if (z->doom_done) return 0;
    if (z->dying || z->freeze > 0.0f || z->butter || z->seal_t > 0.0f) return 0;
    z->doom_t -= dt;
    if (z->doom_t > 0.0f) return 0;
    z->doom_done = 1;
    /* 3x3 结算：以自身所在格为中心（与植物侧 apply_explode 同口径） */
    int col = zombie_col(z->x);
    if (z->row >= 0 && z->row < ROWS && col >= 0 && col < COLS) {
        for (int r = z->row - 1; r <= z->row + 1; ++r) {
            if (r < 0 || r >= ROWS) continue;
            for (int c = col - 1; c <= col + 1; ++c) {
                if (c < 0 || c >= COLS) continue;
                for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                    Plant *q = &ctx->world->plants[r][c][sl];
                    if (!q->used) continue;
                    plant_apply_damage(ctx->world, q, 1800.0f,
                                       PLANT_HURT_BULLET, ctx->effects->plants);
                }
            }
        }
    }
    /* 特效：与植物侧毁灭菇爆炸同源（kind 20 上升蘑菇云，2 秒） */
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) if (!ctx->world->impacts[i].kind) {
        ctx->world->impacts[i] = (ImpactVisual){
            cell_cx(col), cell_foot(z->row) + S(roof_dy_col(ctx->world, col) - 30.0f),
            0.0f, 20, 2.0f };
        break;
    }
    audio_sfx_play("ReverseExplosion");
    z->used = 0;
    return 1;
}

/* T27: same exclusive callsite, with existing public/legacy target
 * policies forwarded instead of duplicating eligibility and ally scans. */
static int zombie_try_vehicle_fire(BattleZombiesContext *ctx, Zombie *z, float dt) {
    const BattleZombieVehicleFireContext fire = {
        .world = ctx->world, .effects = ctx->effects,
        .plant_target = plant_is_zombie_target,
        .ally_row_target = battle_zombie_fire_ally_row_target,
    };
    return battle_zombie_vehicle_fire_try(&fire, z, dt);
}

/* T28: the ordinary shooter keeps its original slot after vehicle fire.
 * Explicitly pass the authoritative plant-target rule rather than cloning it. */
static void zombie_try_fire(BattleZombiesContext *ctx, Zombie *z, float dt) {
    const BattleZombieFireContext fire = {
        .world = ctx->world, .effects = ctx->effects,
        .plant_target = plant_is_zombie_target,
    };
    battle_zombie_fire_tick(&fire, z, dt);
}

static void zombie_walk(Zombie *z, float dt, float spd, float zscale) {
    if (z->eating || z->attacking) { z->anim = 0.0f; z->chomp_phase = 0.0f; }
    if (!(zscale > 0.0f)) zscale = 1.0f;
    z->eating = 0;
    z->attacking = 0;
    z->atk_t = 0.0f;
    z->atk_started = 0;
    z->smash_timer = 0.0f;
    /* v194：舞王入场太空步 —— 步速按舞者组放大、动画按 .res 的
     * moonWalkAnimeTimeScale(=2) 快放。派生见 zombie_walk_policy.h。 */
    int moonwalk = (z->dance_state == 3);
    float moon_spd = moonwalk ? ZWALK_MOONWALK_MULT : 1.0f;
    float moon_anim = moonwalk ? ZWALK_MOONWALK_ANIM_MULT : 1.0f;
    /* v166 原版 Zombie.cpp:4066：_ground 轨道速度 * mScaleZombie，
     * 即小僵尸每帧位移只有 0.5 倍（步幅变小）。初版反过来把整帧 dt
     * 乘 2，用户反馈「行动速度被加快得有点多」。 */
    if (((z->zbh & TD_ZBF_DIGGER) && z->dig == 2 && z->dig_reversed) ||
        z->steal_done)                       /* v198 园丁偷到东西后掉头离场 */
        z->x += spd * moon_spd * zscale * dt;
    else
        z->x -= spd * moon_spd * zscale * dt;
    /* 暴走（读报 v61）：位移已经靠 speed×3 变快，腿也要跟着快 3 倍，
     * 否则会看到「跑得飞快却在走慢步」。原作是靠 timeScaleInit 让
     * 整条 sprite 快放，位移由动画自带的地面点驱动，天然同步。
     * v166 原版 Zombie.cpp:6677：aAnimRate ... / mScaleZombie，
     * 小僵尸步频 2 倍 —— 步幅减半 + 步频翻倍 = 小碎步，不是冲刺。 */
    /* v-next 原版 Zombie.cpp:6669 UpdateAnimSpeed()：aAnimRate ∝ mVelX。
     * 步速抽签后腿速必须同比，否则「走得快却迈慢步」会滑步。 */
    z->anim += dt * zombie_walk_animation_rate(zdef(z)->name, z->paper_angry)
               * zwalk_var_of(z) / zscale * moon_anim;

}


static void zombie_update_push(Zombie *z, float dt) {
    /* ---- 三叶草击退（BlowBackComponent.blowBackNum）----
     * 原作是「每秒位移量叠加」，与僵尸自己的移动/啃食互不干扰：
     * 被吹的僵尸即使正在啃植物也会被一起拖走。
     * 推 1 格 / 0.5 秒 = 160 世界单位/秒，明显快于走路（17），
     * 观感是"猛地被吹退"；推 0.5 格 / 2 秒只有 20，几乎与走路抵消。 */
    if (z->push_t > 0.0f) {
        z->push_t -= dt;
        z->x += z->push_v * dt;
        /* v122：击退上限跟着「完全出屏」阈值走，否则被三叶草吹到
         * 草坪右缘附近就被钉住，连正常往外走都被截住。 */
        float lim = battle_offscreen_right_limit();
        if (z->x > lim) z->x = lim;
        if (z->push_t <= 0.0f) {
            z->push_t = 0.0f;
            z->push_v = 0.0f;
        }
    }


}

static int zombie_try_contact_gift(BattleZombiesContext *ctx,Zombie *z){
    if(!z->used || strcmp(zdef(z)->name,"ZombieBalloonBomb"))return 0;
    /* Contact is independent of eating: airborne balloons cannot acquire an
     * eating target, but the gift still collides with ground plants. */
    int contact=0;
    for(int c=0;c<COLS&&!contact;c++)for(int sl=0;sl<TD_SLOT_COUNT;sl++){
        Plant *p=&ctx->world->plants[z->row][c][sl];
        if(!p->used || p->hp<=0.0f || p->floating || sl==TD_SLOT_AIR || pb_is_elf(p->type))continue;
        int span=pb_plant_col_span(p->type);if(span<1)span=1;
        float extra=S(CELL_W*0.5f*(span-1));
        if(fabsf(z->x-(terrain_cell_cx(z->row,c)+extra))<=S(50.0f)+extra){contact=1;break;}
    }
    if(!contact)return 0;
        /* Contact gift: consume once; damage uses the normal shield/death path. */
        /* Original CreateEffect uses a 1.5 x 1.5 cell radius. Port damage: 100. */
        float rx=S(1.5f*CELL_W),ry=S(1.5f*CELL_H);
        for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++){
            /* Gift contact/explosion use translated screen-space centers.
             * Grid-defined attacks elsewhere retain their logical row/column ranges. */
            float cx=terrain_cell_cx(r,c);
            float cy=cell_cy(r)+S(roof_dy_x(ctx->world,cx));
            float zy=cell_cy(z->row)+S(roof_dy_x(ctx->world,z->x));
            if(fabsf(cx-z->x)>rx || fabsf(cy-zy)>ry)continue;
            /* Resolve every alias BEFORE applying damage: breaking the shell
             * must not turn its later slot into another damage event. Keep
             * genuinely independent plants in the same cell as distinct hits. */
            Plant *hits[TD_SLOT_COUNT];
            int count=plant_damage_targets_cell(ctx->world,r,c,hits);
            for(int i=0;i<count;i++)if(hits[i]->used)
                plant_apply_damage(ctx->world,hits[i],100.0f,PLANT_HURT_BULLET,ctx->effects->plants);
        }
        for(int i=0;i<IMPACT_POOL_MAX;i++)if(!ctx->world->impacts[i].kind){
            ctx->world->impacts[i]=(ImpactVisual){z->x,cell_foot(z->row)+S(roof_dy_x(ctx->world,z->x)-30.0f),0.0f,13,1.0f};
            break;
        }
        audio_sfx_play("ExplodeCherrybomb");
        z->used=0;
        return 1;
}

static int zombie_check_house(BattleZombiesContext *ctx, Zombie *z) {
    if ((z->zbh & TD_ZBF_DIGGER) && z->dig == 2 && z->dig_reversed) {
        /* TowerDefenseZombie removes a reversed unit beyond groundRight+150.
         * v122：同样换成「完全出屏」，与友军僵尸 / 小推车共用一条边界。 */
        if (z->x > battle_offscreen_right_limit()) z->used = 0;
        return 0;
    }
    /* 走到割草机位置。
     * v140：飞着的空中单位（collisionFlags=2 / maskFlags=2）不该点着推车。
     * 原作 MowerHitComponent.CanHitCharacter 用 parent.CanCollision(maskFlags)，
     * 割草机只有 GROUND 位，气球直接被筛掉；割草机扫荡时也已经跳过 z->air。
     * 旧实现让气球飞过这条线就把推车放出去、空跑一趟，等它落了地反而没人
     * 拦。现在必须「先破气球落地、再触发推车」。
     * v155：还要等破裂演出播完。行底落点 x≈135px 已在割草机触发线
     * （≈156px）左侧，落地当帧 air=0 就会点着推车，而 Pop 条要 1.167s
     * 才放完 —— 推车会直接把还在演出的气球碾掉。气球已经越过草坪左缘、
     * 不会再啃任何植物，延后这一秒不会放跑它；推车照样会碾，只是别把
     * 「爆炸 -> 掉下来」这段掐了。 */
    if (!z->air && z->balloon_pop_t <= 0.0f &&
        z->x < W2SX(MOWER_WORLD_X) + 30.0f &&
        ctx->world->mower_alive[z->row] && !ctx->world->mower_running[z->row]) {
        ctx->world->mower_running[z->row] = 1;
        audio_sfx_play("Mower");
    }
    /* Airborne invaders bypass ground mowers, but must still enter the house. */
    if (z->x < W2SX(MOWER_WORLD_X) - 26.0f &&
        (z->air || !ctx->world->mower_alive[z->row])) {
        /* v193 我是僵尸：原作 TowerDefenseBattleProcessIZM.ZombieEnterHouse()
         * 在这里不是 GameFail()，而是吃掉该行脑子（每行一个，吃光即胜），
         * 僵尸随后淡出移除。IZM 关已把 mower_alive 全压 0，才能走到这里。 */
        if (ctx->world->izm_mode) {
            izm_on_zombie_house(ctx->world, z);
            return 1;
        }
        /* v79：进入失败演出。end_timer 同时是演出时间轴，必须从 0 起算，
         * 否则（存档恢复 / 二次触发）会跳过渐暗和脑子放大直接到结算。 */
        ctx->world->state = ST_LOSE;
        ctx->world->end_timer = 0.0f;
        return 1;
    }

    return 0;
}

/* Boss state machines extracted to battle_zombie_boss.c.
 * T14 ordering unchanged: Boss exclusivity still runs in the same slot of
 * zombie_try_postcontrol_exclusive(). Ports call existing shared effects. */
static int zombie_try_boss(BattleZombiesContext *ctx, Zombie *z, float dt) {
    const BattleZombieBossContext boss = {
        .world = ctx->world, .level = ctx->level, .effects = ctx->effects,
        .smash_impact = battle_zombie_melee_smash_impact,
        .projectile_index = battle_zombie_projectile_index,
        .plant_target = plant_is_zombie_target,
    };
    return battle_zombie_boss_try(&boss, z, dt);
}

/* v188：Blow() 的唯一启动入口。原作 TowerDefenseZombieBalloon.cs:313
 * HitBoxDestroy() + StartLogicalBlowTween()，1 秒后到点才 Destroy()。
 * 从 comp_blower_try 抽出来，是为了让「起风瞬间吹」和「首根刺命中吹」
 * 走同一份状态初始化，飞行期语义完全一致（见 battle_common.h）。 */
/* 2026-11-14：天使僵尸不吃「吹飞出屏」，只沿 +X 后退 4 格。
 * 用现有 push_v/push_t 走 0.6 秒位移，而不是 blowing 状态 ——
 * blowing 会触发 HitBoxDestroy，仙人掌刺 / 猫尾草 / 传送猫尾草就打不到了。
 * 因此这里只改位置，不碰 air，也不清目标，天使仍可被对空火力击杀。
 *
 * v350（用户 2026-11-27）：女巫僵尸按同一套「免疫吹飞、但会被吹退」的机制，
 * 只有距离不同（女巫 5 格、天使 4 格）。所以把格数提成参数共用一条滑行
 * 通道，两个调用点各自传 4.0f / 5.0f（见 zombie_blow_start）。 */
static void zombie_air_blowback(Zombie *z, float cells) {
    if (!z || !z->used || z->angel_blow_cd > 0.0f) return;
    z->angel_blow_cd = 3.0f;
    float target = z->x + S(CELL_W * cells);
    float lim = battle_offscreen_right_limit();
    if (target > lim) target = lim;
    if (target <= z->x) return;
    /* v320（用户 2026-11-17）：原来这里是当帧 `z->x = target`，4 格后退
     * 是纯闪现。现改成 ANGEL_BLOW_SEC 内的插值滑行，位置由
     * zombie_update_one() 开头推进 —— 天使可能正在啃植物，而啃食 / 各专属
     * 分支都会在走到 zombie_update_push() 之前 return，所以不能复用 push_t。
     * 仍旧不进 blowing：那是 HitBoxDestroy 出屏通道，对空火力会打不到。 */
    z->angel_slide_t  = ANGEL_BLOW_SEC;
    z->angel_slide_x0 = z->x;
    z->angel_slide_x1 = target;
    z->push_t = 0.0f;
    z->push_v = 0.0f;
    z->eating = 0;
    z->attacking = 0;
    z->atk_t = 0.0f;
}

/* 天使 4 格的薄包装（v350 起实际实现在 zombie_air_blowback）。 */
static void zombie_angel_blowback(Zombie *z) { zombie_air_blowback(z, 4.0f); }

int zombie_blow_start(Zombie *z) {
    if (!z || !z->used || !z->air) return 0;
    if (z->blowing || z->dying || z->hypno) return 0;
    /* 天使：不进入 blowing，只后退 4 格，仍保持可索敌 / 可受伤。
     * 放在免疫位判定之前，避免以后数据表给天使补 BLOW 位时又被挡掉。 */
    if (!strcmp(zdef(z)->name, "ZombieAngel")) {
        zombie_angel_blowback(z);
        return 0;
    }
    /* v350（用户 2026-11-27）：女巫僵尸同样「免疫吹飞，但会被吹退」，
     * 完全复用天使那条滑行通道，只把距离改成 5 格。
     * 图鉴见 orig/td_almanac_zombies.h 的 ZombieWitch 条；原作
     * TowerDefenseZombieWitch.Blow() 就是 BlowBack(1 格 / 1 秒) + Swing
     * 动作，移植版没有 Swing 素材，先只做位移。
     * 数据表（td_zombie_buff_immune.h，生成器产物、勿手改）里女巫没有
     * BLOW 免疫位，所以和天使一样，判定必须放在免疫位检查之前。 */
    if (!strcmp(zdef(z)->name, "ZombieWitch")) {
        zombie_air_blowback(z, 5.0f);
        return 0;
    }
    /* v190：免疫吹飞的僵尸不飞（unUseBuffFlags & BLOW，例如蹦极 / 催眠蹦极 /
     * Boss）。三叶草与「首根刺命中吹」两条入口都走这里，判定只写一处。 */
    if (zombie_buff_immune(z, TD_BUF_BLOW)) return 0;
    z->blowing = 1;
    z->blow_t = 0.0f;
    z->blow_x0 = z->x;
    /* 原作位移 = 格高 × 行数 × 2（世界单位）；取它与「完全出屏」阈值
     * 的较大者，保证一定飞出屏幕。 */
    z->blow_x1 = z->x + S(CELL_H * (float)ROWS * 2.0f);
    float lim = battle_offscreen_right_limit() + S(60.0f);
    if (z->blow_x1 < lim) z->blow_x1 = lim;
    z->eating = 0;
    z->attacking = 0;
    z->push_t = 0.0f;
    z->push_v = 0.0f;
    return 1;
}

/* v190：免疫僵尸的兜底清理。
 *
 * 杂交版的免疫是**施加端**判定（TowerDefenseCharacterBuffXxx.Enter 先看
 * unUseBuffFlags），移植版减益施加点分散在子弹命中 / 灰烬爆炸 / 光环 /
 * 黄油溅射 / 燃烧点燃等十几处，逐点接线容易漏。这里在每帧开头按免疫位
 * 把不该存在的状态清掉：
 *   - 冻结 / 概率冰封 / 减速 / 黄油 / 中毒 / 削弱 / 樱桃 / 大蒜演出
 *   - 燃烧与红热：数据里没有独立位，只在 flags == -1（「免疫所有负面
 *     效果」，法师与骷髅都是）时清
 * 清理后本帧后续的 try_frozen / try_butter / update_debuffs / try_garlic
 * 都读不到它们，等价于「从来没被挂上」。魅惑 / 吹飞 / 弹射不走这条兜底，
 * 在各自的施加入口单独判定（那几个会改阵营或改整帧演出，不能事后回滚）。
 *
 * 被魅惑的友军（hypno）本身也是植物阵营，清这些只会有好处：
 * v154 已经在清 freeze 了。 */
static void zombie_strip_immune_buffs(Zombie *z) {
    const char *nm = zdef(z)->name;
    int flags = td_zombie_buff_flags(nm);
    if ((z->zbh&TD_ZBF_POGO) && !z->pogo) return;
    if (flags == 0) return;
    if (td_zombie_immune(nm, TD_BUF_FROZEN)) {
        z->freeze = 0.0f;
        z->seal_t = 0.0f;
    }
    if (td_zombie_immune(nm, TD_BUF_DIZZINESS)) z->dizziness_t = 0.0f;
    if (td_zombie_immune(nm, TD_BUF_ICESPEEDDOWN)) z->slow = 0.0f;
    if (td_zombie_immune(nm, TD_BUF_BUTTER)) {
        z->butter = 0;
        z->butter_time = 0.0f;
    }
    if (td_zombie_immune(nm, TD_BUF_POISONING)) z->poison_t = 0.0f;
    if (td_zombie_immune(nm, TD_BUF_SQUID)) z->weaken_t = 0.0f;
    if (td_zombie_immune(nm, TD_BUF_CHERRY)) z->cherry = 0.0f;
    if (td_zombie_immune(nm, TD_BUF_REDHEAT)) z->red_heat_t = 0.0f;
    if (flags == TD_BUF_ALL) {
        z->burn_t = 0.0f;
        z->burn_splat_t = 0.0f;
        z->burn_dps = 0.0f;
        z->burn_layers = 0;
        z->burn_tick_dmg = 0.0f;
        z->burn_tick_int = 0.0f;
        z->burn_ticks_total = 0;
        z->burn_ticks_fired = 0;
        z->burn_tick_acc = 0.0f;
        /* v303：全 buff 免疫的僵尸同样清掉冻伤。 */
        z->frost_t = 0.0f;
        z->frost_dps = 0.0f;
    }
    if (td_zombie_immune(nm, TD_BUF_GARLIC) &&
        z->garlic.phase != GARLIC_PHASE_NONE) {
        memset(&z->garlic, 0, sizeof(z->garlic));
    }
}

/* ---- v221 传送猫尾草 10%：把僵尸「渐隐 -> 向后 1.5 格 -> 渐现」----------
 * 触发点在 battle.c::bullet_hit()（那一发弹带 Bullet::tp_zap），概率
 * ZTP_CHANCE。渐隐期间独占整帧：不走路、不啃食、不索敌；已挂的灼烧 /
 * 中毒照常结算（debuff 排在它之前）。位移只在 alpha 归零那一帧发生一次，
 * 所以玩家看到的是「原地淡出、原处淡入」，而不是一路飘过去。
 *
 * 僵王 / 蹦极这类自带位置脚本的僵尸不参与：它们的位置每帧由自己的状态机
 * 直接写，被拽回来会与脚本打架（而且它们会先 return，演出根本跑不完）。 */
static int zombie_tp_begin_impl(Zombie *z, int phase) {
    if (!z || !z->used || z->dying || z->squashed) return 0;
    if (z->tp_phase) return 0;
    if (battle_zombie_boss_is_boss(z)) return 0;
    if (z->zbh & TD_ZBF_BUNGEE) return 0;
    z->tp_phase = phase;
    z->tp_t = 0.0f;
    z->tp_alpha = 1.0f;
    z->eating = 0;
    z->attacking = 0;
    return 1;
}

int battle_zombie_tp_begin(Zombie *z) { return zombie_tp_begin_impl(z, 1); }

/* v318：魔法版，只差起始 phase（3）与后面的 fade / back / 边界 / 染色，
 * 资格判定与 v221 完全共用 —— 同一时刻一只僵尸只能进一套演出。 */
int battle_zombie_magic_tp_begin(Zombie *z) { return zombie_tp_begin_impl(z, 3); }

/* 返回 1 = 本帧被传送演出独占。 */
static int zombie_try_tp_fade(Zombie *z, float dt) {
    if (!z->tp_phase) return 0;
    /* v318：tp_phase >= 3 是魔法猫尾草那一套（淡紫 / 1 格 / 草坪右缘钳制）。
     * 两个流派共用同一份状态字段与「渐隐 -> 一次位移 -> 渐现」骨架，
     * 只是各自的时长和位移量不同；v221 的 1/2 分支行为一字未改。 */
    int magic = (z->tp_phase >= 3);
    float fade = magic ? MZTP_FADE_SEC : ZTP_FADE_SEC;
    z->tp_t += dt;
    z->eating = 0;
    z->attacking = 0;
    if (z->tp_phase == 1 || z->tp_phase == 3) {
        z->tp_alpha = 1.0f - z->tp_t / fade;
        if (z->tp_alpha <= 0.0f) {
            z->tp_alpha = 0.0f;
            /* 向后 = 僵尸来路那一侧（+x，远离植物）。一次位移，不留中间态。 */
            float one_cell = cell_cx(1) - cell_cx(0);
            if (magic) {
                /* v318：最远送到草坪右缘（屏幕内最右侧可见处），超出就截断。
                 * 只允许 +x：本来就站在边界外侧的入场僵尸，clamp 不得把它
                 * 往植物方向「拉回来」，那种情况下原地不动即可。 */
                float old_x = z->x;
                float dest = old_x + one_cell * MZTP_BACK_CELLS;
                if (dest > LAWN_RIGHT_S) dest = LAWN_RIGHT_S;
                if (dest > old_x) z->x = dest;
            } else {
                z->x += one_cell * ZTP_BACK_CELLS;
                float lim = battle_offscreen_right_limit();
                if (z->x > lim) z->x = lim;
            }
            z->tp_phase = magic ? 4 : 2;
            z->tp_t -= fade;           /* 超出的那一帧不浪费 */
        }
        return 1;
    }
    z->tp_alpha = z->tp_t / fade;
    if (z->tp_alpha >= 1.0f) {
        z->tp_alpha = 1.0f;
        z->tp_phase = 0;            /* 紫色也随这一帧结束（tint 只看 phase） */
        z->tp_t = 0.0f;
    }
    return 1;
}

/* ---- v225：巨人抛小鬼的三段实现 ---------------------------------------
 * damage 层只把 throw_pending 置位（那边要保持逐字段可比，见
 * tools/host_probe/damage_probe.c），演出与生成全部收在这里。
 *
 * 「抛出」这一步的独立函数，因为除了「Fire 条播到第 25 帧」这一路，还有
 * 一条退路要用它：没登记投掷动作条的巨人变体（红眼 / 铲子 / 钻石…）没有
 * Fire 素材可以套（cell 与身体条不一致），只能保持 v225 之前的行为 ——
 * 当帧直接把小鬼放到地上（不播动作），至少不会「人都不动、肩上突然少一只」。
 */
static void zombie_garg_release_imp(BattleZombiesContext *ctx, Zombie *z) {
    if (!ctx || !z) return;
    int t = ztype_by_name("ZombieImp");
    float rf = (ctx->effects && ctx->effects->plants && ctx->effects->plants->rndf)
               ? ctx->effects->plants->rndf(0.0f, 1.0f) : 0.5f;
    /* v271：抽的是**绝对列号**，不是「前方几格」。 */
    float col = GARG_IMP_LAND_MIN + rf * (GARG_IMP_LAND_MAX - GARG_IMP_LAND_MIN);
    z->imp_thrown = 1;
    z->throw_pending = 0;
    if (t <= 0) return;
    /* 起飞点在巨人身前一点（impSpawnSlot 那侧）；落点按原作 GetMapCellPos
     * 换算成屏幕 x。巨人若已经走到落点左侧，x1 会在 x0 右边，抛物线照样
     * 往回抛（原作 Tween 也是直接 tween 到绝对 x，没有方向限制）。 */
    /* v374：被魅惑巨人（朝右）把起飞点与落点整体镜像：起飞点挪到身前右侧，
     * 落点按逆向 ImpThrowerComponent num5=+1 口径 x0 + |land_ref - x0|
     * 向右抛；普通巨人保持原样（身前左侧起飞、第 3~5 列绝对落点、夹左缘）。 */
    float x0 = z->x + (z->hypno ? S(CELL_W) * 0.35f : -S(CELL_W) * 0.35f);
    float land_ref = W2SX(GRID_X + (col - 1.0f) * CELL_W);
    float x1;
    if (z->hypno) {
        x1 = x0 + fabsf(land_ref - x0);
    } else {
        x1 = land_ref;
        float floor_x = W2SX(GRID_X + 0.5f * CELL_W);   /* 别扔出草坪左缘（进屋子） */
        if (x1 < floor_x) x1 = floor_x;
    }
    /* 时长按**实际水平距离**算：绝对落点下，巨人站得越靠右飞得越远，
     * 不能再用抽到的列号当格数（那会变成「扔 4~6 格却只飞 0.9 秒」）。 */
    float cells = fabsf(x1 - x0) / S(CELL_W);
    int idx = necro_spawn_zombie(ctx, t, z->row, x0);
    if (idx < 0) return;
    Zombie *imp = &ctx->world->zombies[idx];
    if (z->hypno) zombie_hypnotize(imp);   /* 友军巨人抛的也是友军小鬼 */
    imp->imp_fly = 1;
    imp->imp_fly_t = 0.0f;
    imp->imp_fly_x0 = x0;
    imp->imp_fly_x1 = x1;
    imp->imp_fly_z = GARG_IMP_START_Z;
    imp->imp_fly_hi = GARG_IMP_ARC_Z;
    imp->imp_fly_dur = GARG_IMP_ARC_SEC + GARG_IMP_SEC_CELL * cells;
    imp->eating = 0;
    imp->attacking = 0;
    imp->anim = 0.0f;
}

/* 返回 1 = 本帧被投掷演出独占（不走、不啃、不索敌）。
 * 时序全部从登记表取：frames / fps / event_frame，所以补新变体只改表。 */
static int zombie_try_garg_throw(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (!(z->zbh & TD_ZBF_IMPTHROW)) return 0;
    if (!z->throw_pending && !z->throwing) return 0;

    int frames = 0, event_frame = 0;
    float fps = 0.0f;
    /* Clip metadata is a static authored table, NOT PNG page residency.
     * A cache miss cannot pause or restart the actual throw event. */
    int has_clip = zombie_sprite_garg_throw_info(
        z->type, &frames, &fps, &event_frame);
    if (fps <= 0.0f) fps = 12.0f;
    float release_t = (event_frame > 0 ? (float)event_frame : 25.0f) / fps;
    float end_t = (frames > 0 ? (float)frames : 34.0f) / fps;

    ZombieSpecialStep step = zombie_special_step_garg(
        z, dt, has_clip, release_t, end_t);
    if (step.events & ZSPECIAL_EVENT_RELEASE_IMP)
        zombie_garg_release_imp(ctx, z);
    return step.consumes_update;
}

/* T09/T12：独占动作优先级的单一顺序契约：传送、Boss、蹦极、
 * 计时自爆、寒场、基因。状态时钟先推进，但保持此阶段优先于普通
 * 冻结/黄油行动阻断（兼容旧版特殊行为），不要重排这些 return。
 * v383：control_held_on_entry 快照同时喂给蹦极与计时自爆 —— 受控期间
 * 这两套演出时钟按原作 timeScale=0 停表。 */
static int zombie_try_precontrol_exclusive(BattleZombiesContext *ctx, Zombie *z,
                                           float dt, int control_held_on_entry) {
    /* v221 传送猫尾草 10%：渐隐 -> 后退 1.5 格 -> 渐现。
     * 放在死亡判定之后（被打死的当帧就走死亡演出，不该再被「送走」）、
     * 僵王 / 蹦极之前独占整帧（那两类在 battle_zombie_tp_begin() 已被拒绝）。 */
    if (zombie_try_tp_fade(z, dt)) return 1;
    /* v172 僵王博士：死亡判定之后、所有通用分支之前短路接管。Boss 无攻击
     * 组件、不啃植物、不跳跳、不触发推车，独占走自己的演出状态机。 */
    if (zombie_try_boss(ctx, z, dt)) return 1;
    /* v75 蹦极：Drop/Wait/Grab/Rise 独占整帧，绝不落到下面的走路/啃食/
     * 进房子分支。放在死亡判定之后，落地窗口被打死时仍走正常死亡动画。 */
    /* v337：空投 payload 下落中独占整帧（与蹦极同一段时长，落点同时）。 */
    if (zombie_try_airdrop(z, dt)) return 1;
    if (zombie_try_bungee(ctx, z, dt, control_held_on_entry)) return 1;
    if (zombie_try_selfdestruct(ctx, z, dt, control_held_on_entry)) return 1;   /* v63 计时自爆（Jackbox） */
    if (zombie_try_coldfield(ctx, z, dt)) return 1;      /* v65 寒冰菇冰车全场冻结 */
    if (zombie_try_gene(ctx, z, dt)) return 1;           /* v65 基因炸弹基因突变 */
    return 0;
}

/* 状态许可之后的动作优先级：Garlic -> Seal -> Garg -> Gasp ->
 * Cherry -> Rise -> Necro -> Ability -> Special。Cherry 是非独占效果，
 * spd 以指针传入是为了保留 special_tick 对普通移速的修改。 */
static int zombie_try_postcontrol_exclusive(BattleZombiesContext *ctx, Zombie *z,
                                            float dt, float *spd) {
    /* v82 大蒜演出：反应 → 被熏（绿脸+臭气）→ 走过去，三段共 2 秒。
     * 放在 debuff 之后、其它行为之前，保证演出期间不啃食/不索敌/不跳跳。 */
    if (zombie_try_garlic(z, dt, *spd)) return 1;
    /* v225 巨人半血抛小鬼：抬手 ~2.8 秒独占整帧。放在大蒜 / 冰封之后 ——
     * 被冻住、被熏住的巨人先照常站住，抬手期间被打死也已经由 try_death 收走。 */
    if (z->seal_t > 0.0f) { z->eating = 0; return 1; }
    if (zombie_try_garg_throw(ctx, z, dt)) return 1;
    if (zombie_try_gasp(ctx, z, dt)) return 1;
    /* T13：樱桃 Buff 已在状态阶段统一推进，不能在这里二次计时。 */
    /* v87：出土演出（伴舞 1.5s / 友军僵尸 Rise 2.5s）必须挡在开火之前，
     * 否则刚从地里冒头就能射。对 rise_t==0 的僵尸这条恒返回 0，
     * 所以把它从原来的 dancer 之前提前到这里不影响其它状态机。 */
    if (zombie_try_rising(z, dt)) return 1;
    /* v190 死灵法师三兄弟：每 10 秒施法一次（N 召骷髅 / B 强化友军 /
     * G 治疗友军），施法 1.39 秒独占整帧。 */
    if (zombie_try_necro_ability(ctx, z, dt)) return 1;
    /* v196：船长 / 农夫 / 守护术士的周期能力（凑在死灵旁边，都是「每 N 秒
     * 干一件事、施法那一帧站住」的同一类）。 */
    if (zombie_try_ability(ctx, z, dt)) return 1;
    /* v198：第三批专属机制（睡着的安眠术士 / 跳跃的跳棋 / 潜行的鲨鱼 /
     * 停车的电磁拖车 / 女巫接触 / 魔化狂暴 / 白天鹅升空）。 */
    if (zombie_special_tick(ctx, z, spd, dt)) return 1;
    return 0;
}

/* T29: keep original reaction ordering via explicit ports.
 * Before damage: garlic. After Eat event: holo grossout then hypnosis. */
static int melee_contact_reaction(void *opaque, Zombie *z, Plant *p) {
    return zombie_try_plant_reaction((BattleZombiesContext *)opaque, z, p);
}
static int melee_holo_grossout(void *opaque, Zombie *z, Plant *p) {
    return zombie_try_holo_grossout((BattleZombiesContext *)opaque, z, p);
}
static int melee_hypno_reaction(void *opaque, Zombie *z, Plant *p) {
    return zombie_try_hypno_reaction((BattleZombiesContext *)opaque, z, p);
}
static int zombie_bite_plant(BattleZombiesContext *ctx, Zombie *z,
                             Plant *target, int tcol, Zombie *foe, float dt) {
    const BattleZombieMeleeContext melee = {
        .world = ctx->world, .effects = ctx->effects,
        .reaction_ctx = ctx, .plant_immune = plant_bite_immune,
        .contact_reaction = melee_contact_reaction,
        .holo_grossout = melee_holo_grossout,
        .hypno_reaction = melee_hypno_reaction,
    };
    return battle_zombie_melee_bite_plant(&melee, z, target, tcol, foe, dt);
}

/* T14：单只僵尸的接触判定／特殊接触行为／最终战斗调度。
 * 只从 zombie_update_one() 的状态与能力阶段之后进入。保留原顺序：
 * 寻找植物 -> 浮潜/车辆碰撞 -> 特殊互动 -> 友方僵尸 -> 三类主动接触技能
 * -> 车辆碾压/移动 -> 啃食或互殴或脑子 -> push -> 入屋检查。
 * 返回值沿用原 zombie_update_one：仅“入屋导致整局终止”返回 1。
 * spd 按值传入，水上/伴舞/冰车等特例的本帧速度修改不泄漏到别的阶段。 */
/* T14：目标获取与特殊接触互动的可观察返回语义。
 * CONTINUE：输出仍可攻击的目标、敌对僵尸和本帧速度；
 * CONSUMED：互动已消费本帧（实体更新返回 0）；
 * HOUSE：推车/进屋已终止整局（实体更新返回 1）。
 * 不把“本帧消费”和“关卡终止”混成同一个 bool。 */
typedef enum {
    ZCONTACT_CONTINUE = 0,
    ZCONTACT_CONSUMED = 1,
    ZCONTACT_HOUSE = 2,
} ZombieContactOutcome;

typedef struct {
    Plant *plant;
    Zombie *foe;
    int plant_col;
    float speed;
} ZombieContactFrame;

/* 仅处理目标资格、接触交互和特殊行动，不在这里结算普通啃咬伤害。
 * 原先顺序保留：Gift -> Snorkel -> Crush -> Holo/Chomper吸附 ->
 * Gardener/Ladder -> Pole/Pogo/Dolphin -> Dancer -> 友军 -> Squash/Chomper/Kelp
 * -> Vehicle Ice/Walk。触发 HOUSE 后上层必须返回 1。 */
typedef struct {
    int col, tcol, no_attack;
    Plant *target;
    Zombie *foe;
    float speed;
} ZombieContactState;

/* Phase A: calculate original contact-column snapshot, air-landing speed,
 * gift, plant candidate, snorkel and vehicle crush. Crush must precede
 * all target-specific reactions and may destroy the actor. */
static ZombieContactOutcome zombie_contact_acquire(BattleZombiesContext *ctx,
        Zombie *z, float dt, ZombieContactState *state) {
    float spd = state->speed;
    int reverse = (z->zbh & TD_ZBF_DIGGER) && z->dig == 2 && z->dig_reversed;
    int col = terrain_zombie_col(z->row,z->x + (reverse ? 48.0f : 0.0f));
    zombie_update_air_landing(ctx, z, &spd);
    /* v140：飞行状态不攻击（用户口径）。zombie_find_plant() 本来就有
     * !z->air 这道门，这里再把 foe（被魅惑的友军僵尸）以及后面的
     * squash / chomper / tanglekelp 分支一并收口，整帧都不产生攻击目标；
     * 已在行底落地的气球同理，只走路。 */
    if(zombie_try_contact_gift(ctx,z))return ZCONTACT_CONSUMED;
    int no_attack = zombie_balloon_no_attack(z);
    int tcol = col;
    Plant *target = no_attack ? NULL : zombie_find_plant(ctx, z, col, &tcol);
    if (battle_zombie_aquatic_snorkel_contact(z, target, dt)) return ZCONTACT_CONSUMED;
    zombie_update_crush(ctx, z, &target);
    if (!z->used || z->dying) return ZCONTACT_CONSUMED;
    state->speed = spd;
    state->col = col;
    state->tcol = tcol;
    state->target = target;
    state->no_attack = no_attack;
    return ZCONTACT_CONTINUE;
}

/* Phase B: target-specific obstacles have already been resolved.
 * Keep pole -> pogo (house-aware) -> dolphin -> dancer exactly ordered. */
static ZombieContactOutcome zombie_contact_obstacle_actions(BattleZombiesContext *ctx,
        Zombie *z, float dt, float zscale, ZombieContactState *state,
        const BattleZombieContactSpecialContext *special) {
    int col = state->col;
    float spd = state->speed;
    Plant *target = state->target;
    if (zombie_try_pole(ctx, z, dt, col, &target)) return ZCONTACT_CONSUMED;
    if (zombie_try_pogo(z, dt, spd, target,zscale)) return zombie_check_house(ctx, z) ? ZCONTACT_HOUSE : ZCONTACT_CONSUMED;
    /* v193f 海豚僵尸：骑着海豚时遇植物直接跃过去（高个跳不过）。 */
    if (battle_zombie_aquatic_dolphin_contact(ctx->world, z, dt, zscale, target)) return ZCONTACT_CONSUMED;
    if (battle_zombie_contact_dancer(special, z, target, &spd))
        return ZCONTACT_CONSUMED;
    state->target = target;
    state->speed = spd;
    return ZCONTACT_CONTINUE;
}

/* Phase C: after dance speed/hold, choose the nearest hostile target;
 * preserve v88's plant-vs-foe priority and special zombie skills. */
static ZombieContactOutcome zombie_contact_attack_choice(BattleZombiesContext *ctx,
        Zombie *z, float dt, ZombieContactState *state) {
    /* v88：敌方僵尸主动反击被魅惑的友军。
     * CanTarget() 只判阵营不同（TowerDefenseCharacter.cs:4776），所以一只
     * camp=ZOMBIE 的僵尸遇到 camp=PLANT 的友军僵尸会停下来打它，而不是
     * 无视它径直走过去。谁更靠近就先打谁：友军站在植物右侧（更靠僵尸）
     * 时优先打友军，否则仍按原逻辑啃植物。 */
    Zombie *foe = state->no_attack ? NULL : zombie_find_foe_zombie(ctx, z, -1);
    if (foe) {
        float plant_x = (state->col >= 0 && state->col < COLS) ? terrain_cell_cx(z->row,state->tcol) : z->x;
        if (!state->target || foe->x >= plant_x) state->target = NULL;
    }
    if (state->no_attack) state->target = NULL;   /* 兜底：上面的特殊分支不许写回目标 */
    /* v125 窝瓜僵尸：有目标就跳过去砸（不啃）。放在啃食之前，
     * 起跳/砸下/消失三个阶段都由它独占本帧。 */
    if (zombie_try_squash(ctx, z, dt, state->target, state->tcol)) return ZCONTACT_CONSUMED;
    /* v125 大嘴花僵尸：一口吞 + 10 秒咀嚼（不啃） */
    if (zombie_try_chomper(ctx, z, dt, state->target, state->tcol)) return ZCONTACT_CONSUMED;
    /* v125 缠绕海草僵尸：抓取 0.5 秒后同归于尽（不啃） */
    if (zombie_try_tanglekelp(ctx, z, dt, state->target)) return ZCONTACT_CONSUMED;
    state->foe = foe;
    return ZCONTACT_CONTINUE;
}

/* Phase D: vehicle-only ice/movement/house path. General walkers
 * must not enter here; ordinary bite/move/push stays in contact_tick.
 * Ice breakup consumes this tick before walk/push/house. */
static ZombieContactOutcome zombie_contact_vehicle_move(BattleZombiesContext *ctx,
        Zombie *z, float dt, float zscale, ZombieContactState *state) {
    /* v156：车辆（physique==VEHICLE）碾压 = 边走边碾，不停下、无前摇。
     * 植物的销毁在 zombie_update_crush() 里按所在格周期处理；车辆本身不进入
     * 下方「啃食 / 带前摇砸击」分支，避免「碾到植物先停一下」。巨人
     * （physique==HUGE）仍走 zombie_smash_resolve() 的停下前摇砸击，不受影响。 */
    if (td_zombie_is_vehicle(zdef(z))) {
        /* v197 冰道：铺冰 / 冰上加速 / 跑到冰尽头散架（散架时整帧消费掉） */
        if (zombie_update_ice(ctx, z, &state->speed, dt)) return ZCONTACT_CONSUMED;
        zombie_walk(z, dt, state->speed, zscale);
        zombie_update_push(z, dt);
        return zombie_check_house(ctx, z) ? ZCONTACT_HOUSE : ZCONTACT_CONSUMED;
    }
    return ZCONTACT_CONTINUE;
}

/* T30: explicit sequential contact phases; no second target scan or
 * extra index build. Return semantics match ZCONTACT_CONSUMED/HOUSE exactly.
 * The grid column is intentionally sampled before air landing, as before. */
static ZombieContactOutcome zombie_contact_prepare(BattleZombiesContext *ctx,
        Zombie *z, float dt, float zscale, ZombieContactFrame *out) {
    ZombieContactState state = { .speed = out->speed };
    ZombieContactOutcome result = zombie_contact_acquire(ctx, z, dt, &state);
    if (result != ZCONTACT_CONTINUE) return result;

    const BattleZombieContactSpecialContext special = {
        .world = ctx->world, .effects = ctx->effects, .walk_var = zwalk_var_of,
    };
    battle_zombie_contact_filter_holo(z, state.col, &state.target);
    if (battle_zombie_contact_sucked(&special, z, state.target, dt))
        return ZCONTACT_CONSUMED;
    battle_zombie_contact_obstacles(&special, z, &state.target);

    result = zombie_contact_obstacle_actions(ctx, z, dt, zscale, &state, &special);
    if (result != ZCONTACT_CONTINUE) return result;
    result = zombie_contact_attack_choice(ctx, z, dt, &state);
    if (result != ZCONTACT_CONTINUE) return result;
    result = zombie_contact_vehicle_move(ctx, z, dt, zscale, &state);
    if (result != ZCONTACT_CONTINUE) return result;

    out->plant = state.target;
    out->foe = state.foe;
    out->plant_col = state.tcol;
    out->speed = state.speed;
    return ZCONTACT_CONTINUE;
}

static int zombie_contact_tick(BattleZombiesContext *ctx, Zombie *z,
                               float dt, float spd, float zscale) {
    ZombieContactFrame frame = { .plant = NULL, .foe = NULL,
                                 .plant_col = 0, .speed = spd };
    ZombieContactOutcome outcome = zombie_contact_prepare(ctx, z, dt, zscale, &frame);
    if (outcome != ZCONTACT_CONTINUE) return outcome == ZCONTACT_HOUSE;

    Plant *target = frame.plant;
    Zombie *foe = frame.foe;
    int tcol = frame.plant_col;
    spd = frame.speed;
    if (target) {
        if (zombie_bite_plant(ctx, z, target, tcol, foe, dt)) return 0;
    } else if (foe) {
        /* 普通僵尸咬友军：与啃植物同一套攻击计时，伤害打到僵尸身上。 */
        if (!z->attacking) {
            z->eating = 1;
            z->anim += dt * battle_zombie_melee_eat_anim_speed(z);
        }
        zombie_bite_foe(ctx, z, foe, dt);
    } else if (izm_brain_reach(ctx->world, z)) {
        /* v276 我是僵尸：走到最左端不是「到边就消失」，而是停在脑子前啃。
         * 原作 Zombie::CheckIfPreyCaught() 里 FindPlantTarget 之后才是
         * IZombieEatBrain()，所以顺序与上面一致：先植物、再友军、最后脑子。
         * 动画仍走 ZS_EAT（StartEating），咬合拍出 Chomp（AnimateChewEffect
         * 同时把脑子打亮一下），啃满 2.8s 才 Gulp + Destroy。 */
        if (!z->eating) { z->anim = 0.0f; z->chomp_phase = 0.0f; }
        z->eating = 1;
        z->anim += dt * battle_zombie_melee_eat_anim_speed(z);
        if (battle_zombie_melee_eat_sfx(z)) izm_brain_flash_hit(ctx->world, z->row);
        (void)izm_eat_brain(ctx->world, z, dt);
    } else {
        /* v155：气球破裂演出窗口内原地定格。land() 当帧已把 speed 换成地面
         * 值，若照常 zombie_walk()，28 帧 Pop 条（1.167s）里人会一边播
         * 「爆炸 -> 落体 -> 起身」一边向左平移约 18 屏幕像素；行底落点只有
         * 135px、割草机线 156px、进屋线 100px，滑过去演出就散了。
         * 传 0 只冻结水平位移：zombie_walk 仍清 attacking/eating 并推进
         * anim，Pop 动画时间轴另由 draw_zombie_body 用 balloon_pop_t 计算，
         * 两条时间线互不干扰。计时器归零后自然恢复地面步速继续往房子走。 */
        zombie_walk(z, dt, z->balloon_pop_t > 0.0f ? 0.0f : spd, zscale);
    }
    zombie_update_push(z, dt);
    return zombie_check_house(ctx, z);
}

/* T14：画面独占与离场动画阶段。返回 1 表示本帧已被消费；
 * 其中 Blowing 是销毁 HitBox 的退场，不进入死亡/攻击/进屋逻辑。
 * Angel slide 独占位置插值，但仍仅推进一轮 T13 被动时钟与 DoT。
 * 保持在 pool/death 处理之前，不得与普通 push 叠加。 */
static int zombie_tick_early_visual_exit(BattleZombiesContext *ctx, Zombie *z, float dt) {
    zombie_strip_immune_buffs(z);   /* v190：法师/骷髅等免控僵尸不吃上一帧的减益 */
    if (z->angel_blow_cd > 0.0f) z->angel_blow_cd -= dt;
    z->dancer_dancing = 0;
    /* v320：天使僵尸被吹退的滑行帧（起点见 zombie_angel_blowback）。
     * 必须在这里推进：下面的啃食 / 各专属分支都可能提前 return，走不到
     * 末尾的 zombie_update_push()。滑行期间独占本帧（不走、不啃、不索敌），
     * 否则走路位移与插值会同时写 x，净位移缩水、「被吹退」看不出来。 */
    if (z->angel_slide_t > 0.0f) {
        if (z->dying) {
            /* 滑行途中被打死：就停在半路，别让尸体继续往后飘。 */
            z->angel_slide_t = 0.0f;
        } else {
            /* 滑行独占 x 插值，但 Buff/DoT 依然推进一次；本分支必定
             * return，因此不会落到下方普通状态阶段而二次结算。 */
            (void)zombie_tick_passive_clocks(z, dt);
            (void)zombie_tick_status_phase(ctx, z, dt, z->dizziness_t > 0.0f);
            if (!z->used || z->dying) {
                z->angel_slide_t = 0.0f;
                return 1;
            }
            z->angel_slide_t -= dt;
            float k = 1.0f - z->angel_slide_t / ANGEL_BLOW_SEC;
            if (k < 0.0f) k = 0.0f;
            if (k > 1.0f) k = 1.0f;
            /* 缓出：起步按吹飞的最高速，接近落点时收住，避免硬停。 */
            {
                float e = 1.0f - (1.0f - k) * (1.0f - k);
                z->x = z->angel_slide_x0 +
                       (z->angel_slide_x1 - z->angel_slide_x0) * e;
            }
            z->anim += dt;   /* 飞行姿态照常播，别定格成静帧 */
            z->eating = 0;
            z->attacking = 0;
            if (z->angel_slide_t <= 0.0f) {
                z->angel_slide_t = 0.0f;
                z->x = z->angel_slide_x1;   /* 落点对齐，消掉浮点余差 */
            }
            return 1;
        }
    }
    /* v187：三叶草 Blow() 的 1 秒飞出画面 tween 独占整帧。
     * HitBoxDestroy 之后不吃伤害、不索敌、不啃食、不触发推车 / 进屋，
     * 也不走死亡演出 —— 一直画到屏幕右缘之外才 used = 0。 */
    if (z->blowing) {
        z->blow_t += dt;
        float k = z->blow_t / ZOMBIE_BLOW_SEC;
        if (k >= 1.0f) {
            z->x = z->blow_x1;
            z->blowing = 0;
            z->used = 0;
        } else {
            z->x = z->blow_x0 + (z->blow_x1 - z->blow_x0) * k;
        }
        z->anim += dt;   /* 飞行姿态继续播，别定格成静帧 */
        return 1;
    }
    return 0;
}

/* T14：落地演出、小鬼飞行落点、泳池姿态和亡语/死亡结算。
 * 这些必须先于 Buff 伤害时钟：例如水里被击杀当帧使用 SwimDeath，
 * 附魔死亡闪光只能触发一次。返回 1 表示已经进入死亡演出或退出。 */
static int zombie_tick_presentation_and_death(BattleZombiesContext *ctx,
                                              Zombie *z, float dt) {
    /* v150：气球破裂演出计时。落地帧之后每帧都要走，否则渲染层会一直
     * 停在 Pop 首帧（气球炸开的那一下）。死亡 / 冻结也不影响它 —— 尸体
     * 落地比僵在空中好看。 */
    if (z->balloon_pop_t > 0.0f) {
        z->balloon_pop_t -= dt;
        if (z->balloon_pop_t < 0.0f) z->balloon_pop_t = 0.0f;
    }
    /* v225：被巨人抛出的小鬼在空中。位置由抛物线接管（x 插值 + imp_fly_z
     * 抬升），落到 imp_fly_x1 后清标志、照常走路。飞行中被打死的就地落地播
     * 死亡动画 —— 飞行窗口不到 1.2 秒，硬把尸体吊在空中反而更怪。 */
    if (z->imp_fly) {
        if (z->dying) {
            z->imp_fly = 0;
            z->imp_fly_z = 0.0f;
        } else {
            z->imp_fly_t += dt;
            float dur = z->imp_fly_dur > 0.0f ? z->imp_fly_dur : 0.9f;
            float k = z->imp_fly_t / dur;
            if (k >= 1.0f) {
                z->imp_fly = 0;
                z->imp_fly_z = 0.0f;
                z->x = z->imp_fly_x1;
                z->anim = 0.0f;
            } else {
                z->x = z->imp_fly_x0 + (z->imp_fly_x1 - z->imp_fly_x0) * k;
                /* 从出手高度线性下落，再叠一条 4k(1-k) 的拱（两端为 0） */
                z->imp_fly_z = GARG_IMP_START_Z * (1.0f - k)
                             + z->imp_fly_hi * 4.0f * k * (1.0f - k);
            }
        }
    }
    /* Resolve water contact before choosing the death clip. */
    battle_zombie_aquatic_update(ctx->world, ctx->level, z, dt);
    /* v146 冰炬魅惑菇附魔：被魅惑的僵尸死亡时整行冰火。
     * 放在死亡演出之前一次性结算，用清位防重入。 */
    if (z->dying && (z->hypno_buff & HYPNO_BUFF_ICE_DEATH)) {
        z->hypno_buff &= ~HYPNO_BUFF_ICE_DEATH;
        zombie_hypno_ice_death(ctx, z);
    }
    /* v307 荧光魅惑菇附魔：被魅惑的僵尸死亡时 3x3 闪光眩晕 5 秒。 */
    if (z->dying && (z->hypno_buff & HYPNO_BUFF_LIGHT_FLASH)) {
        z->hypno_buff &= ~HYPNO_BUFF_LIGHT_FLASH;
        zombie_hypno_light_death(ctx, z);
    }
    if (zombie_try_death(ctx, z, dt)) return 1;
    return 0;
}

/* Frozen weather owns gameplay movement while ordinary status damage
 * keeps ticking. Enter the usual death sequence so drops and wave clear work. */
static int zombie_is_night_heat_source(const Zombie *z) {
    return z->night_fire_dancer || battle_night_is_fire_disco(zdef(z)->name);
}

static int zombie_has_night_warmth(const BattleZombiesContext *ctx, const Zombie *z) {
    if (!ctx->night_warmth_count && !z->hypno) return 0;
    /* Use the same planted-cell footprint as zombie contact, including terrain shifts. */
    int col = terrain_point_grid_col(z->row, z->x - 24.0f);
    if (z->hypno && z->row >= 0 && z->row < ctx->world->rows &&
        col >= 0 && col < ctx->world->cols && ctx->night_plant_heat[z->row][col]) return 1;
    for (int i = 0; i < ctx->night_warmth_count; ++i) {
        const Zombie *source = &ctx->world->zombies[ctx->night_warmth_slots[i]];
        if (!source->used || source->dying || source->hp <= 0.0f || source->rise_t > 0.0f ||
            source->hypno != z->hypno || abs(source->row - z->row) > 1 ||
            !zombie_is_night_heat_source(source)) continue;
        int source_col = terrain_point_grid_col(source->row, source->x - 24.0f);
        if (battle_night_warmth_reaches(source->row, source_col, z->row, col)) return 1;
    }
    return 0;
}

static void zombie_thaw_weather(Zombie *z) {
    if (z->night_frozen_arrival && (z->night_frozen || z->x <= z->night_arrival_stop_x)) {
        z->night_frozen_arrival = 0;
        z->night_arrival_stop_x = 0.0f;
    }
    z->night_cold_age = 0.0f;
    z->night_cold_damage_t = 0.0f;
    z->night_frozen = 0;
}

static int zombie_tick_night_cold(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (z->dying || !battle_is_dave_chapter_six(ctx->level) ||
        z->night_fire_dancer || battle_night_zombie_immune(zdef(z)->name, td_zombie_is_vehicle(zdef(z)))) return 0;
    if (zombie_has_night_warmth(ctx, z)) {
        zombie_thaw_weather(z);
        return 0;
    }
    if (!z->night_frozen) {
        if (z->night_frozen_arrival) {
            if (z->x > z->night_arrival_stop_x) return 0;
        } else {
            z->night_cold_age += dt;
            float hp_fraction = fminf(1.0f, fmaxf(0.0f, z->hp / fmaxf(1.0f, z->max_hp)));
            float limit = z->night_cold_limit > 0.0f ? z->night_cold_limit : NIGHT_ZOMBIE_FREEZE_SEC;
            if (z->night_cold_age < limit * (0.45f + 0.55f * hp_fraction)) return 0;
        }
        z->night_frozen = 1;
        z->eating = 0;
        return 1;
    }
    z->night_cold_damage_t += dt;
    float ticks = floorf(z->night_cold_damage_t);
    z->night_cold_damage_t -= ticks;
    z->hp -= ticks;
    if (z->hp <= 0.0f) {
        ctx->effects->start_death(z);
        return 0;
    }
    (void)zombie_tick_passive_clocks(z, dt);
    (void)zombie_tick_status_phase(ctx, z, dt, z->dizziness_t > 0.0f);
    return 1;
}

static int zombie_update_one(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (zombie_tick_night_cold(ctx, z, dt)) return 0;
    /* v166：小僵尸大麻烦的体型倍率，只作用于位移与走路步频，
     * 不进 dt —— 攻击 / 自爆 / 状态计时按原版保持不变。 */
    const float zscale = little_zombie_scale(ctx->level);
    /* T14：先结算互斥视觉/退场，再结算落地与死亡；两阶段不可颠倒。 */
    if (zombie_tick_early_visual_exit(ctx, z, dt)) return 0;
    if (zombie_tick_presentation_and_death(ctx, z, dt)) return 0;
    /* T13：按进入本帧前的冻结/黄油/封印状态保存受控快照。
     * 先更新 Buff 时钟后，冻结可能恰好过零，不能因此让小丑引信
     * 在本该被控制的最后一帧提前走一次。v383：同一份快照也用于蹦极
     * 状态机停表（冻结/黄油期间偷取计时不再照跑）。 */
    const int control_held_on_entry =
        z->freeze > 0.0f || z->butter || z->seal_t > 0.0f;
    const unsigned passive_on_entry = zombie_tick_passive_clocks(z, dt);
    /* 活体统一推进持续效果；眩晕仍拦截后续所有特殊动作。 */
    if (z->dizziness_t > 0.0f) {
        (void)zombie_tick_status_phase(ctx, z, dt, 1);
        return 0;
    }
    const int status_blocked = zombie_tick_status_phase(ctx, z, dt, 0);
    if (!z->used || z->dying) return 0;  /* DoT 当帧致死不再允许特殊施法 */
    if (zombie_try_precontrol_exclusive(ctx, z, dt, control_held_on_entry)) return 0;
    if ((z->zbh & TD_ZBF_MINE) && z->mine_t > 0.0f) z->mine_t -= dt;   /* v64 上膛倒计时 */
    /* T13：临时魅惑、友军冻结兜底和减速时钟已在早退前结算。
     * 中立天气产生的黄油仍由统一状态阶段单独管理，不在此处清除。 */
    /* v-next：出生时没抽到签的（存档读入 / 变形直接改 type 的路径）这里补抽，
     * 保证场上每只僵尸都有个体步速差；已抽过的不动，生命周期内恒定。
     * 用独立乘数而非改 z->speed，下面所有基于 spd 的派生（减速×0.5、
     * 变身重设、暴走×3）都会自动带着这个差异。 */
    if (z->walk_var <= 0.0f)
        z->walk_var = zombie_pick_walk_var(zdef(z)->name,
                                           ctx->effects->plants->rndf);
    float spd = z->speed * zwalk_var_of(z);
    /* Original dolphin riding phase: 0.90 vs normal 0.275; losing the
     * dolphin restores the base walk speed, without rewriting authored stats. */
    if(z->dolphin && z->in_pool)spd*=0.90f/0.275f;
    /* 时钟已提前推进；倍率继续按进入本帧时的快照应用。 */
    if ((passive_on_entry & ZPASSIVE_SLOW) || z->night_cold_age > 0.0f) spd *= FREEZE_SLOW_MULT;
    if (passive_on_entry & ZPASSIVE_WEAK_SLOW) spd *= WEAK_FREEZE_SLOW_MULT;
    /* 专属早退入口与普通阶段都已共享本帧唯一一次状态推进。 */
    /* 普通移动/攻击许可与 Buff 推进分离：上方已经结算 DoT，不可再 tick。 */
    if (status_blocked) return 0;
    if ((z->dolphin_in_t > 0.0f || z->dolphin_jt > 0.0f) &&
        battle_zombie_aquatic_dolphin_contact(ctx->world, z, dt, zscale, NULL))
        return 0;
    /* v225：还在空中的小鬼 —— 位置已由上面的抛物线接管，这里只推进姿态，
     * 不索敌、不啃食、不自己挪步（否则会跟插值抢 x，落点飘走）。 */
    if (z->imp_fly) { z->anim += dt; z->eating = 0; return 0; }
    /* T12：独占动作分派集中到一个保持原顺序的函数。 */
    if (zombie_try_postcontrol_exclusive(ctx, z, dt, &spd)) return 0;
    /* v85：FireComponent 与啃食并行。v87 友军（hypno）也照常开火，
     * 只是索敌目标和弹阵营反过来打僵尸。 */
    if(zombie_try_vehicle_fire(ctx,z,dt))return 0;
    zombie_try_fire(ctx, z, dt);
    /* v125：ProduceComponent 同样与啃食/开火并行 —— 向日葵僵尸边走边掉阳光。 */
    zombie_try_produce(ctx, z, dt);
    /* T13：阳光魅惑附魔已由状态阶段推进；此处不可重复掉落。 */
    /* v125 辣椒僵尸：25~30 秒到点整行自爆，爆完直接退场 */
    if (zombie_try_jalapeno(ctx, z, dt)) return 0;
    if (zombie_try_doom(ctx, z, dt)) return 0;
    if (zombie_try_launch(z, dt)) return 0;
    if (zombie_try_hypnotized(ctx, z, dt, spd)) return 0;
    if (zombie_try_digger(z, dt)) return 0;
    if (zombie_try_dancer(ctx, z, dt)) return 0;

    /* T14：实体动作/效果阶段结束，转交接触行为与最终攻击结算。 */
    return zombie_contact_tick(ctx, z, dt, spd, zscale);
}
/* v200：火焰命中解冻 —— 僵尸正在减速/冰冻时被烧灼或火焰攻击，两个效果立刻取消。
 *
 * 原作依据：Zombie::ApplyBurn()（PVZ-XPLAT Zombie.cpp:8699）先调
 * RemoveIceTrap()，而该函数除了拆冰壳，还会
 *   if (mChilledCounter > 0) { mChilledCounter = 0; UpdateAnimSpeed(); }
 * 即「冰壳 + 冰减速」一起清。移植版对应的两个计时器：
 *   z->freeze  完全冻结剩余秒数（速度 x0，渲染冰壳）
 *   z->slow    冰减速剩余秒数（速度 x0.5，整帧染蓝）
 * 必须两个一起清：只清 freeze 的话，下面 update 里「freeze 归零时补
 * FREEZE_SLOW_SEC」的逻辑会立刻重新挂回 15 秒减速。
 *
 * 不动 z->butter / butter_time：黄油是定身不是冰，本次口径只含冰与减速。 */
void battle_zombies_fire_thaw(Zombie *z) {
    if (!z || !z->used) return;
    z->freeze = 0.0f;
    z->slow = 0.0f;
    z->weak_freeze = 0.0f;
    if (z->night_frozen) zombie_thaw_weather(z);
}

/* Adapter keeps the full 6k-line real entity behavior in production.
 * Only pool traversal/time-scale/hit-flash scheduling moved to a portable
 * kernel for device-free integration tests. */
static int zombie_pool_update_one(void *context, Zombie *z, float scaled_dt) {
    BattleZombiesContext *ctx = (BattleZombiesContext *)context;
    int prior_row = z->row;
    int result = zombie_update_one(ctx, z, scaled_dt);
    /* Any actor that changed row can be a target for a later actor in the
     * same frame. Rebuild lazily at the next query instead of using stale
     * row membership; newly spawned slots are handled by zombie_sequence. */
    battle_zombie_row_index_moved(prior_row, z->row);
    return result;
}

int battle_zombies_update(Game *world, const TowerDefenseLevelConfig *level,
                          float dt, const BattleZombieEffects *effects) {
    BattleZombiesContext ctx = {.world=world, .level=level, .effects=effects};
    /* Preserve existing pre-loop graveyard/crater spawn processing. */
    zombie_crater_tick(&ctx, dt);
    if (battle_is_dave_chapter_six(level)) {
        battle_night_warm_cells(world, ctx.night_plant_heat);
        for (int i = 0; i < ZOMBIE_COUNT; ++i) {
            const Zombie *z = &world->zombies[i];
            if (z->used && !z->dying && zombie_is_night_heat_source(z))
                ctx.night_warmth_slots[ctx.night_warmth_count++] = i;
        }
    }
    battle_zombie_row_index_begin(world);
    int house = zombie_pool_tick(world, ZOMBIE_COUNT, dt, &ctx,
                                 zombie_pool_update_one);
    battle_zombie_row_index_end(); /* non-pool entry points use fallback */
    return house;
}

/* ---- v301 僵尸「变身」：巫师南瓜的变形魔法 ------------------------------
 *
 * 原作不是新建一只角色，而是 TowerDefenseCharacterEventTransform.Run()：
 * 对命中的目标执行 character.EventTransform(transformName)，
 * 目标保留自己的网格与位置、换成新配置（血条/速度/碰撞/行为全部按新配置
 * 重算），并在原地播一次特效。PumpkinWizard.tres 的 hitTargetEventList 写的是
 *   transformName     = "ZombieImp"      （场上的僵尸 -> 小鬼僵尸）
 *   plantTransformName = "PlantPuffShroom"（敌方的可收集植物 -> 小喷菇）
 *
 * 移植版没有阵营/敌我植物，这里只做僵尸侧：把 type 换成目标类型，并按
 * spawn 时同一套字段重算一次 —— 血量、护甲、速度、空中标记、行为位、
 * 开火表、体型上限、以及所有「上一只僵尸留下的」战斗状态（啃食、黄油、
 * 冰冻、气球已破…）全部清掉，避免小鬼顶着巨人的状态继续走。
 * 返回 1 = 已变身；0 = 名字查不到 / 目标已不可变。 */
int battle_zombie_transform_type(Game *world, Zombie *z, const char *name) {
    if (!world || !z || !z->used || !name || !*name) return 0;
    if (z->dying || z->hypno) return 0;
    int type = -1;
    for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
        if (!strcmp(TD_ZOMBIE_DEFS[i].name, name)) { type = i; break; }
    if (type < 0) return 0;
    const TowerDefenseZombieDef *d = &TD_ZOMBIE_DEFS[type];

    z->type     = type;
    z->max_hp   = d->hp + d->armor;
    z->hp       = z->max_hp;
    z->armor_hp = d->armor;
    z->armor    = d->metal;
    z->speed    = S(zombie_initial_walk_speed(d->name, d->speed));
    /* 步速个体抖动系数：变形后的新种类不该继续用上一只的抽取结果。
     * 这里没有 random 回调（调用点在命中结算里），退回中性的 1.0。 */
    z->walk_var = 1.0f;  /* do not inherit the old species' random speed */
    z->air      = td_zombie_is_air(d);
    z->zbh      = d->behave;
    z->popped   = 0;
    z->dolphin  = 0;
    z->dig      = (d->behave & TD_ZBF_DIGGER) ? 1 : 0;
    z->dig_t = 0.0f;
    z->dig_reversed = 0;
    z->pole_done = 0; z->pole_jt = 0.0f;
    z->pole_state = (d->behave & TD_ZBF_POLE) ? 1 : 0;
    z->pogo = (d->behave & TD_ZBF_POGO) ? 1 : 0;
    z->pogo_t = 0.0f;
    z->dolphin_jt = z->dolphin_in_t = z->dolphin_eat_t = 0.0f;
    z->paper_angry = z->gasp_play = 0; z->gasp_t = 0.0f;
    z->throw_pending = z->throwing = z->imp_thrown = 0;
    z->throw_t = 0.0f;
    z->landed_past_lawn = 0;
    z->size_up  = 2;                    /* 原作 sizeUpNum 默认 2 */
    /* T31: a type change is a component rebind, not a bare sprite swap.
     * Clear cached dispatch IDs and both in-flight shooting state machines.
     * Preserve 1-based fire/produce IDs (zero = no component). */
    z->fire_id = zombie_fire_index(d->name) + 1;
    z->fire_cd = 0.0f;
    z->fire_burst = 0;
    z->fire_burst_t = 0.0f;
    z->fire_ammo = (z->fire_id > 0)
        ? ZOMBIE_FIRE_DEFS[z->fire_id - 1].ammo : 0;
    z->vehicle_firing = z->vehicle_wait = 0;
    z->vehicle_t = z->vehicle_target = 0.0f;
    z->produce_id = zombie_produce_index(d->name) + 1;
    z->produce_t = 0.0f;
    if (z->produce_id > 0) {
        float iv = zombie_produce_interval(z->produce_id);
        z->produce_t = iv > 5.0f ? 5.0f : iv;
        if (z->produce_t < 1.0f) z->produce_t = 1.0f;
    }
    z->sun_glow_t = 0.0f;
    z->ability_t = battle_zombie_ability_first_delay(d->name);
    z->ability_done = 0;
    /* The saved buff bit is also the Witch's nonstacking speed latch.
     * New species receive the new base speed, so they can be boosted once
     * again; do not remove unrelated hypnotic effect bits. */
    z->hypno_buff &= ~ZOMBIE_EFFECT_WITCH_SPEED;
    z->anim = 0.0f;
    z->chomp_phase = 0.0f;
    z->smash_timer = 0.0f;
    z->eating   = 0;
    z->attacking = 0;
    z->atk_started = 0;
    z->atk_t    = 0.0;
    z->butter   = 0;
    z->butter_time = 0.0f;
    z->freeze   = 0.0f;
    z->slow     = 0.0f;
    z->weak_freeze = 0.0f;
    z->frost_t  = 0.0f;
    z->frost_dps = 0.0f;
    z->shell_hp = 0.0f;
    z->angel_slide_t = 0.0f;   /* v320：变身打断吹退滑行 */
    z->jala_t = z->doom_t = z->self_t = z->gene_t = z->cold_t = 0.0f;
    z->fire_burst_t = 0.0f;
    z->chomp_t = z->grab_t = 0.0f;
    z->sleep_t = z->hop_t = 0.0f;
    z->holo = z->morph_done = z->steal_done = z->ladder_used = 0;
    z->holo_bite = z->holo_skip = 0;
    z->squashed = 0;
    z->launch_t = 0.0f; z->push_t = 0.0f; z->push_v = 0.0f;
    z->rise_t = 0.0f; z->sq_state = 0; z->sq_t = 0.0f;
    /* No saved-struct layout change; stale identity handles must not be
     * inherited by the new form (especially a former dance leader). */
    memset(z->dancer_slots, 0, sizeof(z->dancer_slots));
    memset(&z->dancer_owner, 0, sizeof(z->dancer_owner));
    z->night_fire_dancer = 0;
    z->dance_state = z->spawn_done = z->dancer_dancing = z->dancer_hold = 0;
    z->dance_t = 0.0f;
    hit_flash_tick(&z->hit_flash_t, 99.0f);   /* 清掉受击闪亮 */
    return 1;
}

/* ---- v330 魔法猫尾草变形免疫名单 ----------------------------------------
 * 用户点名不吃「变成普通僵尸」的种类。按 saveName 精确匹配 + 几个成族
 * 前缀（Shadow / Skeleton / Skeletuar 都有多个变体），再加 physique 的
 * BOSS 判定兜底，避免新加的僵王变体漏进来。纯查询，不改任何状态。
 * 已死 / 被魅惑 / 查不到定义的同样返回 1，调用点不必重复挡。 */
int battle_zombie_magic_morph_immune(const Zombie *z) {
    if (!z || !z->used || z->dying || z->hypno) return 1;
    const TowerDefenseZombieDef *d = zdef(z);
    if (!d || !d->name) return 1;
    if (d->physique == TD_ZP_BOSS) return 1;
    static const char *const exact[] = {
        "ZombieWitch", "ZombieAngel", "ZombieVampire",
        "ZombieGhost", "ZombieChessHypnoShroomGhost",
        "ZombieDivineMage", "ZombieEvoker", "ZombieQX",
        "ZombieRobot", "ZombieSeaDemon", "ZombieSleepMage", "ZombieUfo",
        "ZombieGargantuarGD", "ZombieMagicYeti", "ZombieTimeMage",
        "ZombieBoss", "ZombieBossDave", "ZombieBossEdgarII"
    };
    for (unsigned i = 0; i < sizeof(exact)/sizeof(exact[0]); ++i)
        if (!strcmp(d->name, exact[i])) return 1;
    static const char *const family[] = {
        "ZombieShadow", "ZombieSkeleton", "ZombieSkeletuar", "ZombieBoss"
    };
    for (unsigned i = 0; i < sizeof(family)/sizeof(family[0]); ++i)
        if (!strncmp(d->name, family[i], strlen(family[i]))) return 1;
    return 0;
}
