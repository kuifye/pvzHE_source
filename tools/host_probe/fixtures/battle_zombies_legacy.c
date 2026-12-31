/* 差分基线（v63 重冻）。
 *
 * 本文件 = native/src/battle/battle_zombies.c 在同一提交点的逐字副本，
 * 只把 4 个对外入口改名为 legacy_zombies_*，好和现役实现同时链接、做逐字节
 * 状态差分（tools/host_probe/zombies_probe.c）。
 *
 * 为什么是「现役副本」而不是更早的 Git 版本：
 *   v63 给三只自爆僵尸（Robot/BalloonBomb/Jackbox）加了 SELFDESTRUCT 行为，
 *   这是**有意变更**，基线必须跟着走一次；基线的作用是「以后再改时，别的
 *   僵尸会不会被顺手碰坏」，而不是「和旧行为保持一致」。
 *   同时 ca7ce40 的结构重构（单循环 -> BattleZombiesContext 分派）当时没有
 *   同步重冻夹具，导致夹具停留在旧结构，本次一并拉齐。
 *
 * 更新方式：改完机制、跑通 check_zombies_extraction 之后，
 *   执行 work/_refreeze_zombies.py 重新生成本文件并刷新 FIXTURE_SHA。
 *   改动夹具必须是一次显式的、说得出理由的动作，不能顺手同步。
 */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "battle_internal.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "battle_projectiles.h"
#include "battle_plants.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"
#include "orig/td_dancer.h"
#include "battle_damage.h"
#include "battle_zombies.h"
#define ZOMBIE_SMASH_INTERVAL 1.5f
#define DANCER_RISE_SEC 1.5f
typedef struct {Game *world;const TowerDefenseLevelConfig *level;const BattleZombieEffects *effects;} BattleZombiesContext;
/* 自爆（v63）前向声明：定义在 zombie_walk 之前（那里 zdef/zombie_hurt_plant 已就绪），
 * 但 spawn（上方）与 zombie_try_death（更早）也要用到，故先声明。 */
typedef struct { const char *name; float range_x, range_y; float hurt; int timed; } ZombieSelfdestructDef;
static const ZombieSelfdestructDef *zombie_selfdestruct_def(const Zombie *z);
static void zombie_selfdestruct_explode(BattleZombiesContext *ctx, Zombie *z);
static int line_ok(BattleZombiesContext *ctx,int row) {
    if (row < 0 || row >= ROWS) return 0;
    if (!ctx->level) return 1;
    return (ctx->level->lineMask >> row) & 1;
}
static const TowerDefensePlantRow *pdef(int type) {
    if (type <= 0 || type > TD_PLANT_COUNT) return &TD_PLANTS[0];
    return &TD_PLANTS[type - 1];
}

static inline const TowerDefenseZombieDef *zdef_of(int type) {
    /* 越界兜底也要落回普通僵尸，不能是 DEFS[0]——第 0 条是 ZombieAngel，
     * 那是空中单位（会飞、600 血），兜底成它比兜底成普通僵尸更离谱。 */
    if (type < 0 || type >= TD_ZOMBIE_DEF_COUNT)
        return td_zombie_find("ZombieNormal");
    return &TD_ZOMBIE_DEFS[type];
}

static inline const TowerDefenseZombieDef *zdef(const Zombie *z) {
    return zdef_of(z ? z->type : 0);
}

static int ztype_by_name(const char *name) {
    for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
        if (strcmp(TD_ZOMBIE_DEFS[i].name, name) == 0) return i;
    return 0;
}

static int ptype_by_name(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (strcmp(TD_PLANTS[i].saveName, name) == 0) return i + 1;
    return 0;
}

static int plant_is_zombie_target(int type) {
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

static int plant_blocks_bite(const Plant *q) {
    if (!q || !q->used) return 0;
    /* 土豆雷：上膛后不可被啃 */
    if (pb_is_potato_mine(q->type) && q->armed) return 1;
    return 0;
}

static inline float zdps(const Zombie *z) {
    const TowerDefenseZombieDef *d = zdef(z);
    return (d->attack > 0.0f) ? d->attack : 100.0f;
}

static inline float zombie_smash_damage(const Zombie *z) {
    const TowerDefenseZombieDef *d = zdef(z);
    if (d->smash <= 0.0f) return 0.0f;
    if (d->physique == TD_ZP_VEHICLE) return 10000.0f;
    if (strcmp(d->name, "ZombieKangaroo") == 0) return 10000.0f;
    return d->smash;
}

static const TowerDefenseDancerDef *dancer_def(const Zombie *z) {
    const TowerDefenseZombieDef *d = zdef(z);
    for (int i = 0; i < TD_DANCER_COUNT; i++)
        if (strcmp(TD_DANCER_DEFS[i].owner, d->name) == 0) return &TD_DANCER_DEFS[i];
    return NULL;
}

static Plant *pole_lookahead(BattleZombiesContext *ctx, const Zombie *z, int col, int *out_col) {
    if (out_col) *out_col = col;
    for (int c = col; c >= col - 1 && c >= 0; c--) {
        if (c >= COLS) continue;
        for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
            Plant *q = &ctx->world->plants[z->row][c][sl];
            if (!q->used) continue;
            if (q->floating || sl == TD_SLOT_AIR) continue;
            if (!plant_is_zombie_target(q->type)) continue;
            if (plant_blocks_bite(q)) continue;
            if (out_col) *out_col = c;
            return q;
        }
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
    return S(hz > 0.0f ? hz : bh);
}

void legacy_zombies_throw_part(Zombie *z, int which) {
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
    z->prt_live[which] = 1;
}

void legacy_zombies_update_parts(Zombie *z, float dt) {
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

static void spawn_dancer_backups(BattleZombiesContext *ctx, Zombie *z, const TowerDefenseDancerDef *dd) {
    int bt = ztype_by_name(dd->backup);
    if (bt <= 0) return;
    float off = S(CELL_W * 1.25f);
    /* 槽 0 = 上一行同 x */
    if (z->row > 0 && line_ok(ctx,z->row - 1)) {
        int idx = ctx->effects->plants->spawn_zombie(bt, z->row - 1, z->x);
        if (idx >= 0) ctx->world->zombies[idx].rise_t = DANCER_RISE_SEC;
    }
    /* 槽 1 = 下一行同 x */
    if (z->row < ROWS - 1 && line_ok(ctx,z->row + 1)) {
        int idx = ctx->effects->plants->spawn_zombie(bt, z->row + 1, z->x);
        if (idx >= 0) ctx->world->zombies[idx].rise_t = DANCER_RISE_SEC;
    }
    /* 槽 2 = 同行 x - 1.25 格（往左，即更靠房子） */
    {
        float xl = z->x - off;
        int idx = ctx->effects->plants->spawn_zombie(bt, z->row, xl);
        if (idx >= 0) ctx->world->zombies[idx].rise_t = DANCER_RISE_SEC;
    }
    /* 槽 3 = 同行 x + 1.25 格（往右，即更靠出生点） */
    {
        float xr = z->x + off;
        if (xr < LAWN_RIGHT_S + 20.0f) {
            int idx = ctx->effects->plants->spawn_zombie(bt, z->row, xr);
            if (idx >= 0) ctx->world->zombies[idx].rise_t = DANCER_RISE_SEC;
        }
    }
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

int legacy_zombies_spawn(Game *world, float (*random_float)(float,float), int type, int row, float x) {
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        if (!world->zombies[i].used) {
            Zombie *z = &world->zombies[i];
            if (!battle_zombie_begin_lifetime(z, &world->zombie_sequence)) return -1;
            /* 槽位复用：清掉穿透弹对旧实体的命中位（hitmask 只记下标，无 generation）。
             * 不清的话，新僵尸会顶着上一只的「已命中」标记被穿透弹漏打。 */
            battle_projectiles_forget_zombie(world->bullets, i);
            const TowerDefenseZombieDef *d = zdef_of(type);
            z->type = type;
            z->row = row;
            z->x = x;
            /* 血量 = 本体 + 护甲。护甲单独记一份剩余值：
             * 伤害先扣 armor_hp，扣光才扣本体（原作 Armor 是一个
             * 独立的 blood 条，ArmorHitpointsEmpty 时整块掉下来）。 */
            z->hp = z->max_hp = d->hp + d->armor;
            z->armor_hp = d->armor;
            z->speed = S(d->speed);
            z->anim = random_float(0, 0.6f);
            /* 可被磁力吸走的铁器：原作 MagnetComponent 只对金属护甲生效
             * （铁桶 / 铁门 / 梯子 / 头盔），路障是木头吸不动。 */
            z->armor = d->metal;
            /* 空中单位：collisionFlags 只有 OFF_GROUND(2) 的那些
             * ——气球 / 彩色气球 / 天使 / 小鬼云。
             * 它们的 maskFlags 也是 2，所以地面植物的子弹（collisionFlags
             * 不含 2）打不到，只有仙人掌/投手/香蒲这类能打空中。 */
            z->air = td_zombie_is_air(d);
            /* 专属行为标签（v43）：撑杆跳/跳跳/矿工。
             * 跳跳僵尸（Pogo）开局就在弹跳杆上（pogo=1），
             * 其余字段 memset 后为 0，按需在更新分支里置位。 */
            z->zbh = d->behave;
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
             * 让同一种僵尸的走路姿态略有差异（Walk1 / Walk2…）。 */
            z->zvar = (world->frames + type) & 1;
            /* 土豆雷矿工（v64）：出土后才开始上膛，地下阶段 mine_t=-1 不参与判定。 */
            z->mine_t = -1.0f;
            /* 寒冰菇冰车（v65）：出场 RandRange(25,30) 秒后全场冻结植物。 */
            if (z->zbh & TD_ZBF_COLDFIELD) z->cold_t = random_float(25.0f, 30.0f);
            /* 基因炸弹（v65）：出场 RandRange(9,20) 秒后 3x3 基因突变。 */
            if (z->zbh & TD_ZBF_GENE) z->gene_t = random_float(9.0f, 20.0f);
            return i;
        }
    }
    return -1;
}
/* State helpers return one only when they consume this entity update.
 * Fall-through states deliberately keep later movement/push/boundary phases. */
static int zombie_try_death(BattleZombiesContext *ctx, Zombie *z, float dt) {
            /* 自爆（v63）：dying 刚置位、还没炸过（self_t>=0）时，
             * 对周围矩形范围植物结算一次伤害（炸完 self_t 置 -1 防重）。
             * 死亡爆炸型（Robot）self_t 初始 0，死亡瞬间炸；
             * 计时型（Jackbox）由 zombie_try_selfdestruct 到点置 dying，同样走这里。 */
            if (z->dying && z->self_t >= 0.0f) zombie_selfdestruct_explode(ctx, z);
            /* 死亡态（v49）：只推进死亡动画，不移动/不啃食/不攻击，
             * 播完 (die_t >= die_dur) 才真正从场景移除。 */
            if (battle_damage_update_death(z, dt, legacy_zombies_update_parts)) return 1;
            if (z->hp <= 0) { ctx->effects->start_death(z); return 1; }
            legacy_zombies_update_parts(z, dt);          /* v62：断臂碎片（还没死时） */


    return 0;
}

static int zombie_try_frozen(Zombie *z, float dt) {
    /* 冰冻：站住不动也不啃（原作 EventForzen.time=3.0） */
    if (z->freeze > 0) {
        z->freeze -= dt;
        z->eating = 0;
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

static int zombie_try_gasp(Zombie *z, float dt) {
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
            /* AngryTimeScale = 3.0：原作改的是 timeScaleInit，而僵尸的
             * 位移是由动画自带的「地面点」驱动的（GroundMoveComponent
             * 跟踪 sprite 的着地点），所以时间流速 ×3 = 腿快 3 倍、
             * 前进也快 3 倍。这里位移走 speed、腿走 anim，两边一起乘。 */
            z->speed = S(zdef(z)->speed) * 3.0f;
            z->anim = 0.0f;
        }
        return 1;
    }

    return 0;
}

static void zombie_update_cherry(BattleZombiesContext *ctx, Zombie *z, float dt) {
    /* 樱桃 buff（v32）：BuffCherry time=3.0，倒计时归零原地自爆。
     * 注意黄油/冰冻期间照样计时（原作 buff Step 独立于移动），
     * 但 continue 掉的分支走不到这里——原作里被冻住的僵尸
     * buff 也在走，这里冰冻/黄油期不爆是引擎已有的节流近似。 */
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

static int zombie_try_hypnotized(Zombie *z, float dt, float spd) {
    /* 被魅惑：掉头往右走，走出草坪就消失。
     * 移植版没有阵营系统，用「反向离场」表示它已经不听僵尸指挥了。 */
    if (z->hypno) {
        z->eating = 0;
        z->anim += dt;
        z->x += spd * 1.5f * dt;
        if (z->x > LAWN_RIGHT_S + 40.0f) z->used = 0;
        return 1;
    }


    return 0;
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
            z->anim += dt * 2.0f;
            z->x -= S(50.0f) * dt;
            if (z->x < W2SX(MOWER_WORLD_X) + 30.0f) {
                /* 钻到最左端 -> 出土（原作 digOver -> ToDrill） */
                z->dig = 2;
                z->dig_t = 0.5f;   /* 出土动画 0.5s，期间原地 */
            }
            return 1;
        }
        if (z->dig == 2 && z->dig_t > 0.0f) {
            /* 出土动画期间原地不动（原作 Drill.Rise(0.5)） */
            z->dig_t -= dt;
            if (z->dig_t <= 0.0f) {
                /* 土豆雷矿工（v64）：出土动画结束 -> 开始上膛
                 *   （原作 ArmPotatoMineAfterBurrow -> ReadyRise
                 *     -> ReadyEntered: StartReadyTimer(readyTime=5.0)）。 */
                if (z->zbh & TD_ZBF_MINE) z->mine_t = 5.0f;
            }
            z->anim += dt * 2.0f;
            return 1;
        }
        if (z->dig == 0) {
            /* 首次进入：立即钻地（原作 Walk()->ToDig） */
            z->dig = 1;
            return 1;
        }
        /* dig==2 且出土动画结束：落回下方普通僵尸逻辑 */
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

static int zombie_try_dancer(BattleZombiesContext *ctx, Zombie *z, float dt) {
    /* ---- 舞王召唤伴舞（v50，TD_ZBF_DANCER）----
     * 原作 DancingComponent 状态机：Walk -> Point(指人召唤) -> Dance -> Walk 循环。
     *   walk   ：正常走路（走满 walk_sec 个走路循环），期间仍可啃食；
     *   point  ：原地指人，到 spawn_sec 在 4 槽位召唤伴舞（只召一次），
     *            到 point_sec 转跳舞；
     *   dance  ：与伴舞一起跳 ArmRise，到 dance_sec 转回走路（循环）。
     * 舞王在 point/dance 期间不移动也不啃食（原作这两个状态 maskFlags 置 0，
     * 对植物「看不见」，且 sprite 在播指人/跳舞动画）。
     * 注意：PogoJackson 同时带 POGO 位，pogo 分支在「有 target 且还在弹跳杆上」时
     *   continue 掉，走不到这里——那是它「踩弹跳杆跳过植物」的专属走法，
     *   一旦 Pogo 护甲被打掉落地，pogo=0，就落回这里正常走/召唤。 */
    if (z->zbh & TD_ZBF_DANCER) {
        const TowerDefenseDancerDef *dd = dancer_def(z);
        if (dd) {
            if (z->dance_state == 0) {
                /* 走路阶段：走满 walk_sec 转指人。
                 * 这里不 continue——让下方普通走路/啃食逻辑照常推进，
                 * 只在这里累计时长。走满后切 state=1 并清零计时。 */
                z->dance_t += dt;
                if (z->dance_t >= dd->walk_sec) {
                    z->dance_state = 1;
                    z->dance_t = 0.0f;
                    z->spawn_done = 0;
                }
            } else if (z->dance_state == 1) {
                /* 指人：原地不动、不啃食。到 spawn_sec 召唤伴舞（一次），
                 * 到 point_sec 转跳舞。 */
                z->eating = 0;
                z->dance_t += dt;
                if (!z->spawn_done && z->dance_t >= dd->spawn_sec) {
                    spawn_dancer_backups(ctx, z, dd);
                    z->spawn_done = 1;
                }
                if (z->dance_t >= dd->point_sec) {
                    z->dance_state = 2;
                    z->dance_t = 0.0f;
                }
                z->anim += dt;   /* 指人动画推进 */
                return 1;
            } else {
                /* 跳舞：原地、不啃食，到 dance_sec 转回走路（循环） */
                z->eating = 0;
                z->dance_t += dt;
                if (z->dance_t >= dd->dance_sec) {
                    z->dance_state = 0;
                    z->dance_t = 0.0f;
                }
                z->anim += dt;   /* 跳舞动画推进 */
                return 1;
            }
        }
    }


    return 0;
}

static void zombie_update_air_landing(BattleZombiesContext *ctx, Zombie *z, float *spd) {
    if (z->air && z->x < W2SX(MOWER_WORLD_X) + 30.0f) {
        ctx->effects->land(z);
        *spd = z->speed;
    }

}

static Plant * zombie_find_plant(BattleZombiesContext *ctx, Zombie *z, int col) {
    Plant *target = NULL;
    if (col >= 0 && col < COLS && !z->air) {
        float cx = cell_cx(col);
        if (z->x - 24.0f < cx + 26.0f) {
            /* 同格可能有多个槽位的植物（漂浮/花盆/保护类）。
             * 僵尸优先啃「地面槽」（最靠前、挡路的那个），
             * 保护壳（shield）优先承伤。
             *
             * 这里要按原作掩码过滤：地刺（mask=8）、阳光豆（mask=2）
             * 等植物与普通僵尸 collisionFlags=1 位与为 0，
             * 僵尸**不会**把它们当目标，直接从上面走过去。
             * 旧实现没有这个过滤，僵尸会停下来啃地刺。 */
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *q = &ctx->world->plants[z->row][col][sl];
                if (!q->used) continue;
                /* 漂浮植物（AIR 槽 / TD_AF_FLOAT）永远不是障碍：
                 * 僵尸从它下面走过去。即便它的 type 判定出了偏差，
                 * 这一条也能保证「越过」而不是停下啃。 */
                if (q->floating || sl == TD_SLOT_AIR) continue;
                if (!plant_is_zombie_target(q->type)) continue;
                /* 已上膛的土豆雷：原作 ProtectsFromBites，啃不动。
                 * 跳过它 -> 僵尸继续往前走 -> 踩进接触框被炸。 */
                if (plant_blocks_bite(q)) continue;
                if (sl == TD_SLOT_GROUND || sl == TD_SLOT_WATER ||
                    sl == TD_SLOT_LILYPAD || sl == TD_SLOT_POT) {
                    target = q;
                    break;
                }
                if (!target) target = q;
            }
        }
    }


    return target;
}

static void zombie_update_crush(BattleZombiesContext *ctx, Zombie *z, int col, Plant **target) {
    /* ---- 碾压型僵尸（巨人/冰车）遇到地刺 ----
     * 原作 TowerDefenseZombieZamboni.cs:126-142：
     *   if (target is TowerDefensePlant && target.cell.HasSpike())
     *       attackComponent.target = target.cell.GetSpike();
     *   if ((target.instance.physiqueTypeFlags & 0x10) == 0) {
     *       attackComponent.SmashAttackCell(smashAttack);  // 普通碾压
     *   } else {
     *       if (target.instance.spikeHurt != -1.0)
     *           target.Hurt(100000.0, ..., spikeHurt);       // 地刺受伤
     *       Die();                                         // 冰车同归于尽
     *   }
     * cell.HasSpike() = HasPhysiqueType(16) = SPIKE 位
     *
     * 【必须独立于 target 判断】
     *   地刺不会被普通僵尸选中（掩码不匹配），上面的 target 循环
     *   会把它跳过。碾压分支若还挂在 target 上就永远不触发。
     *
     * 【巨人 ≠ 冰车】
     *   冰车撞上地刺是同归于尽（原作 Die()）；
     *   巨人只是把地刺砸碎，**自己不死**，继续向前走。
     *   旧实现把两者都写成同归于尽，等于地刺白换一个巨人。
     *
     * 【spikeHurt】
     *   Hurt(100000, damageLimit=spikeHurt) 的最后一参是单次伤害上限，
     *   地刺王 spikeHurt=50 / HP450 -> 能扛 9 次碾压；
     *   本作可玩的三株地刺变体 .res 里 spikeHurt 都等于 hitpoints(300)，
     *   也就是「一次碾压即毁」，所以这里直接把 hp 清零。 */
    if (td_zombie_is_crush(zdef(z))) {
        if (col >= 0 && col < COLS && z->x - 24.0f < cell_cx(col) + 26.0f) {
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *sp = &ctx->world->plants[z->row][col][sl];
                if (!sp->used) continue;
                if (!pb_is_spike(sp->type)) continue;
                sp->hp = 0.0f;
                sp->used = 0;          /* 地刺被碾碎 */
                if (td_zombie_is_vehicle(zdef(z))) {
                    z->hp = 0.0f;      /* 冰车同归于尽 */
                    ctx->effects->start_death(z);   /* v49：走死亡动画再消失 */
                }
                /* 巨人砸碎地刺后继续前进，且不再啃本格其它植物 */
                *target = NULL;
                break;
            }
        }
    }

}

static int zombie_try_pole(BattleZombiesContext *ctx, Zombie *z, float dt, int col, Plant **target) {
    /* ---- 撑杆跳（TD_ZBF_POLE）：Walk -> Run 助跑 -> Jump 撑杆跳（v60）----
     * 原作 TowerDefenseZombiePolevaulter 是显式状态机：
     *   Walk()        -> jumpOver ? ToWalk : ToRun   （出生就进 Run）
     *   RunEntered    -> SetAnimation("Run", loop:true)，timeScale ×3
     *   RunProcessing -> 前方出现可攻击植物 -> 事件 ToJump
     *   JumpEntered   -> SetAnimation("Jump", loop:false)，timeScale ×2，
     *                    影子隐藏、collisionFlags/maskFlags 清零（对植物隐形）
     *   Jump 第 21 帧 -> 事件 "check"，此后才检测高个植物：
     *                    撞上坚果/高坚果 -> StopAtTallJumpBlocker：
     *                      x = blocker.X + 40、Bonk、转 Walk（jumpOver = true）
     *   Jump 播完     -> x -= 148、转 Walk（之后就是普通僵尸，会正常啃）
     *
     * 这一段必须放在 target 判定**之外**：跳跃途中已经越过植物，
     * target 会变 NULL，挂在 if (target && ...) 里就永远跳不完。
     * 早先的实现是「贴上植物 -> 0.4 秒平移一格」，播的还是走路动画，
     * 所以看着既不助跑、也不撑杆 —— 用户反馈的「动画和行为都不对」。 */
    if ((z->zbh & TD_ZBF_POLE) && !z->pole_done) {
        if (z->pole_state == 2) {
            /* ---- 撑杆跳中：逻辑位置不动，位移全在动画里 ----
             * Jump 精灵条逐帧保留角色在画布内的原始位置：43 帧里角色
             * 从画布 x≈316 移到 x≈163（-153 美术像素）。播完把逻辑 x
             * 减掉同样的距离，最后一帧的视觉位置与走路第 0 帧正好衔接
             * （原作 AnimeCompleted("Jump") 里那句 x -= 148 同理）。 */
            int nf = 0, ev = -1;
            float afps = 12.0f, jdur = 1.79f, tev = 0.88f;
            if (zombie_sprite_anim_ev(z->type, ZS_JUMP, 0, &nf, &afps, &ev) && nf > 0) {
                jdur = (float)nf / (afps * 2.0f);              /* timeScale ×2 */
                tev = (ev >= 0 && ev < nf)
                    ? ((float)ev + 1.0f) / (afps * 2.0f) : jdur;
            }
            z->eating = 0;
            z->attacking = 0;
            z->pole_jt += dt;
            z->anim += dt * 2.0f;
            if (z->pole_jt >= tev) {
                /* "check" 帧之后才可能被高个植物拦下 */
                int pcol = col;
                Plant *blk = pole_lookahead(ctx, z, col, &pcol);
                if (blk && pb_is_tall(blk->type)) {
                    z->x = cell_cx(pcol) + S(40.0f);
                    z->pole_done = 1;
                    z->pole_state = 0;
                    z->anim = 0.0f;
                    return 1;
                }
            }
            if (z->pole_jt >= jdur) {
                z->x -= S(POLE_JUMP_ADVANCE);
                z->pole_done = 1;
                z->pole_state = 0;
                z->anim = 0.0f;
            }
            return 1;
        }
        /* ---- 助跑（含出生即跑）：动画 3 倍速，位移速度不变 ----
         * 原作 RunProcessing 只改 sprite.timeScale（×3），移动速度仍是
         * 僵尸表里的 17 世界单位/秒 —— 腿动得飞快、人走得慢，
         * 就是撑杆跳僵尸那个「小碎步冲过来」的招牌动作。 */
        z->eating = 0;
        z->attacking = 0;
        /* 起跳判定不是「贴脸」（target），而是「前方一格内出现植物」：
         * 原作用 AttackComponent 的检测区（覆盖前方一格）判断
         * HasAttackGridTargetCandidates()，所以僵尸在离植物还有大半格时
         * 就撑起来了，跳完正好落在植物左边一格 —— 这才是撑杆跳的样子。
         * 用贴脸判定的话，起跳点贴着植物，落下反而多跳半格。 */
        int pcol0 = col;
        Plant *ahead = pole_lookahead(ctx, z, col, &pcol0);
        (void)pcol0;
        if (ahead) {
            /* 前方有植物：起跳。本帧不再前进，下一帧开始播 Jump。 */
            z->pole_state = 2;
            z->pole_jt = 0.0f;
            z->anim = 0.0f;      /* Jump clip 从第 0 帧开始 */
            return 1;
        }
        /* 没贴到植物就继续跑：置空 target 让它走下方 else 分支前进，
         * 但仍要经过冰冻/击退/割草机判定 —— 这里不能 continue，
         * 否则撑杆跳僵尸会被三叶草吹不动、被冰冻也不减速。 */
        z->anim += dt * 2.0f;    /* 加上 else 里的 dt，合计 3 倍速 */
        *target = NULL;
    }


    return 0;
}

static int zombie_try_pogo(Zombie *z, float dt, float spd, Plant *target) {
    /* ---- 跳跳（TD_ZBF_POGO）----
     * 弹跳过植物（持续），遇高个植物或 Pogo 护甲被打掉
     * -> 失去弹跳杆落地变普通（原作 ArmorDelete("Pogo")）。
     * 越过期间不啃食、直接前进（原作 Jump 状态 collisionFlags/maskFlags=0，
     * 对目标「看不见」，落地 JumpExited 才恢复 1）。 */
    if (target && (z->zbh & TD_ZBF_POGO)) {
        int tall = pb_is_tall(target->type);
        if (z->pogo && tall) {
            /* 高个植物跳不过去：失去弹跳杆，落地变普通 */
            z->pogo = 0;
            z->speed = S(TD_ZOMBIE_DEFS[ztype_by_name("ZombieNormal")].speed);
        } else if (z->pogo) {
            /* 弹跳过植物：前进不啃（原作 PogoProcessing 跳到目标前） */
            z->eating = 0;
            z->anim += dt;
            z->x -= spd * dt;
            return 1;
        }
        /* pogo=0 后走下方普通啃食逻辑 */
    }


    return 0;
}

static int zombie_try_plant_reaction(Zombie *z, Plant *target) {
    /* ---- 被啃时反制（魅惑大蒜 / 红眼菇）----
     * HypnoGarlic.cs:35 AttackDeal("Eat")
     *   instance.invincibleHurt = true（啃不掉血）
     *   character.Garlic(); character.Hypnoses();
     *   -> 僵尸被魅惑掉头走，大蒜自己留着继续魅惑下一只。
     *
     * GargantuarShroom.cs:32 AttackDeal("Eat")
     *   -> 把啃食者 Destroy()，原地生成 ZombieGargantuarRedEyes
     *      并 Hypnoses()，同时自身 Destroy()。
     *   -> 吃红眼菇的僵尸会被替换成「己方红眼巨人」。 */
    if (pb_is_hypno(target->type)) {
        z->eating = 0;
        z->attacking = 0;
        z->atk_t = 0.0f;
        z->hypno = 1;
        if (pb_is_garg_spawn(target->type)) {
            /* 换成"己方红眼巨人"：按巨人配置重建（本体 3000、无护甲） */
            z->type = ztype_by_name("ZombieGargantuar");
            const TowerDefenseZombieDef *gd = zdef(z);
            z->hp = z->max_hp = gd->hp + gd->armor;
            z->armor_hp = gd->armor;
            z->speed = S(gd->speed);
            z->armor = gd->metal;
            target->used = 0;   /* 红眼菇自身消失 */
        }
        return 1;
    }

    return 0;
}

static float zombie_attack_damage(Zombie *z, float dt) {
                /* 本帧造成的伤害：
                 *   有独立攻击动画的砸击型（巨人 Smash）= 打在**动画事件帧**上；
                 *   其它砸击型（车类/袋鼠）= 周期轮询，到间隔结算一次；
                 *   啃食型 = dps * dt 连续掉血。
                 *
                 * 巨人为什么要按动画事件：原作 AttackEntered 把动画切成
                 * "Smash" 且 loop=true，AnimeEvent("smash") 在第 21 帧回调
                 * GargantuarSmashComponent.SmashAttack()。33 帧 @12fps = 每
                 * 2.75s 砸一下。之前移植成固定 1.5s 轮询，比原作快近一倍，
                 * 而且完全没有攻击动画。 */
                float hurt = 0.0f;
                float smash_dmg = zombie_smash_damage(z);
                int has_atk = (smash_dmg > 0.0f) && zombie_sprite_has_attack(z->type);
                if (has_atk) {
                    z->attacking = 1;
                    int nf = 0, ev = -1;
                    float afps = 12.0f;
                    if (zombie_sprite_anim_ev(z->type, ZS_ATTACK, 0, &nf, &afps, &ev)
                        && nf > 0) {
                        float dur = (float)nf / afps;      /* 一遍动画时长 */
                        if (dur < 0.05f) dur = 0.05f;
                        /* Consume all smash events crossed by this step, including
                         * loop boundaries. Keep only the bounded drawing phase. */
                        const AnimClip *meta = zombie_sprite_clip(z->type, ZS_ATTACK, 0);
                        AnimClip attack = *meta;
                        attack.loop = 1; /* preserve existing sustained attack policy */
                        int has_smash = 0;
                        for (size_t i = 0; i < attack.event_count; ++i)
                            if (!strcmp(attack.events[i].command, "smash")) has_smash = 1;
                        AnimEvent fallback;
                        if (!has_smash) {
                            /* Legacy fallback only; do not turn unrelated source
                             * commands into damage callbacks. */
                            if (ev >= 0 && ev < nf) fallback.frame = ev;
                            else { attack.frames = 5; attack.fps = 5.0 / dur; fallback.frame = 3; }
                            fallback.command = "smash"; fallback.argument = NULL;
                            attack.events = &fallback; attack.event_count = 1;
                        }
                        AnimStep step = {&attack, z->atk_t, (double)z->atk_t + dt,
                                         !z->atk_started, 0};
                        uint64_t hits = anim_step_events(&step, "smash", NULL, NULL);
                        z->atk_started = 1;
                        z->atk_t = fmod(step.to, anim_clip_duration(&attack));
                        hurt = smash_dmg * (float)hits;
                    } else {
                        z->attacking = 0;
                        hurt = smash_dmg;              /* 取不到动画参数：即时结算 */
                    }
                } else if (smash_dmg > 0.0f) {
                    z->attacking = 0;
                    z->smash_timer += dt;
                    if (z->smash_timer >= ZOMBIE_SMASH_INTERVAL) {
                        z->smash_timer -= ZOMBIE_SMASH_INTERVAL;
                        hurt = smash_dmg;
                    }
                } else {
                    z->attacking = 0;
                    hurt = zdps(z) * dt;
                }

    return hurt;
}

static void zombie_hurt_plant(BattleZombiesContext *ctx, Zombie *z, Plant *target, int col, float hurt) {
    if (hurt > 0.0f) {
        /* 护盾优先承伤（原作 plantCover 语义）：
         * 僵尸先打护盾植物，护盾被打掉后才打被保护者。 */
        if (target->shield && target->shield_hp > 0) {
            target->shield_hp -= hurt;
            if (target->shield_hp <= 0) {
                target->shield = 0;
                target->shield_hp = 0;
            }
        } else {
            target->hp -= hurt;
            /* 魔法石坚果：受伤即 CastHaste（原作在 DamagePoint 变化时调用） */
            if (pb_is_haste(target->type)) battle_plants_cast_haste(ctx->world);
            if (target->hp <= 0) {
                /* ---- 亡语爆炸（被打死才炸）----
                 * 原作：EXPLODE 标签但非 ONESHOT 的植物
                 * （高冰果 PlantIceTallnut、雷果子 PlantSpikeShroom）
                 * 在生命归零时触发 ExplodeComponent，
                 * 而不是种下即炸。伤害 1000。 */
                PbExplode dx;
                if (pb_death_explode(target->type, &dx)) {
                    /* 亡语也按 explodeMethod 分派：
                     * 高冰果/雷果子是 Range，火爆坚果是 Line（烧整行）。 */
                    battle_plants_explode(ctx->world,ctx->effects->plants,&dx, z->row, col, pb_can_hit_air(target->type));
                }
                /* v38 死亡生成钩子（原作 DestroySet 一族）：
                 * 备用物资掉免费种子卡 / 僵尸坚果出友方巨人 */
                battle_plants_death_spawn(ctx->world,ctx->effects->plants,target, z->row, col);
                target->used = 0;
            }
        }
    }

}

/* ---- 自爆（v63，TD_ZBF_SELFDESTRUCT）----
 * 对自身周围矩形范围伤害植物。参数来自逆向源码：
 *   ZombieRobot  0.25x0.25 格 @ 500  （死亡自爆：TowerDefenseZombieRobot.DestroySet）
 *   ZombieJackbox 1.5 x1.5  格 @ 1800（计时自爆：出场 RandRange(9,20) 后 ToBomb）
 * 爆炸范围在脚本里是 CreateExplode(pos, Vector2(rx,ry), ...) 明文；伤害是
 * eventList 里 TowerDefenseCharacterEventExplodeHurt 的 num（默认 1800，实例可覆盖）。
 * Robot 覆盖 500，Jackbox 用默认 1800。Robot 额外有「修复同类」亡语（见下）。
 *
 * 注意：BalloonBomb 不在本表——它的爆炸是「FlyAttack 投弹动画」触发（投掷载体），
 * 不是死亡/计时自爆，图鉴也标注其机制已实现，不属于本批缺失项。
 */
static const ZombieSelfdestructDef ZOMBIE_SELFDESTRUCT_TABLE[] = {
    { "ZombieRobot",        0.25f, 0.25f,  500.0f, 0 },
    { "ZombieJackbox",      1.5f,  1.5f,  1800.0f, 1 },
};

static const ZombieSelfdestructDef *zombie_selfdestruct_def(const Zombie *z) {
    if (!(z->zbh & TD_ZBF_SELFDESTRUCT)) return NULL;
    const char *nm = zdef(z)->name;
    for (unsigned i = 0; i < sizeof(ZOMBIE_SELFDESTRUCT_TABLE)/sizeof(ZOMBIE_SELFDESTRUCT_TABLE[0]); i++)
        if (strcmp(ZOMBIE_SELFDESTRUCT_TABLE[i].name, nm) == 0)
            return &ZOMBIE_SELFDESTRUCT_TABLE[i];
    return NULL;
}

/* 范围爆炸：伤害矩形内所有植物（复用 zombie_hurt_plant 的护盾/亡语/死亡钩子）。
 * self_t 兼作「已炸」标志：>0 表示还没炸，炸完置 -1 防重入。
 * Robot 额外亡语「修复同类」：爆炸后遍历场上其它 ZombieRobot（未死且血<3000），
 * 最多 5 只，每只 Health(min(500, 3000-hp))（原作 DestroySet 同段逻辑）。 */
static void zombie_selfdestruct_explode(BattleZombiesContext *ctx, Zombie *z) {
    const ZombieSelfdestructDef *d = zombie_selfdestruct_def(z);
    if (!d || z->self_t < 0.0f) return;   /* 无自爆 / 已炸过 */
    z->self_t = -1.0f;
    float bx = z->x;
    float rx = d->range_x * CELL_W;
    float ry = d->range_y * CELL_H;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *t = &ctx->world->plants[r][c][sl];
                if (!t->used) continue;
                float cx = cell_cx(c);
                float cy = cell_cy(r);
                if (fabsf(cx - bx) <= rx && fabsf(cy - cell_cy(z->row)) <= ry)
                    zombie_hurt_plant(ctx, z, t, c, d->hurt);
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

/* 计时自爆（Jackbox）：出场 self_t 秒后主动进入死亡（死亡瞬间走上面的范围爆炸）。
 * 返回 1 表示本帧进入死亡、消费了这次更新。 */
static int zombie_try_selfdestruct(BattleZombiesContext *ctx, Zombie *z, float dt) {
    const ZombieSelfdestructDef *d = zombie_selfdestruct_def(z);
    if (!d || !d->timed || z->self_t < 0.0f) return 0;
    if (z->self_t > 0.0f) { z->self_t -= dt; return 0; }
    ctx->effects->start_death(z);   /* 到点：进入死亡，dying 置位后触发爆炸 */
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
                t->freeze = 3.0f;               /* 全场冻结 3 秒 */
                zombie_hurt_plant(ctx, z, t, c, 20.0f);   /* +20 伤害 */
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
static int zombie_try_gene(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (!(z->zbh & TD_ZBF_GENE)) return 0;
    if (z->gene_t > 0.0f) { z->gene_t -= dt; return 0; }
    int cr = z->row;
    int cc = zombie_col(z->x);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *t = &ctx->world->zombies[i];
        if (!t->used || t->hypno) continue;
        if (t->dying) continue;
        if (abs(t->row - cr) > 1) continue;
        if (abs(zombie_col(t->x) - cc) > 1) continue;
        /* BOSS 不变种（physique == TD_ZP_BOSS） */
        const TowerDefenseZombieDef *d = zdef(t);
        if (d && d->physique == TD_ZP_BOSS) continue;
        /* 已经是普通僵尸则跳过（避免重复重建） */
        if (t->type == ztype_by_name("ZombieNormal")) continue;
        t->type = ztype_by_name("ZombieNormal");
        const TowerDefenseZombieDef *nd = zdef(t);
        t->hp = t->max_hp = nd->hp + nd->armor;
        t->armor_hp = nd->armor;
        t->speed = S(nd->speed);
        t->armor = nd->metal;
        t->zbh = nd->behave;
        t->air = td_zombie_is_air(nd);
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
                sp->spawn_timer = 0.0f; sp->arm_timer = 0.0f; sp->armed = 1;
                sp->floating = 0; sp->shield = 0; sp->shield_hp = 0;
                sp->grow_timer = 0.0f; sp->grown = 0; sp->freeze = 0.0f;
            }
        }
    }
    z->used = 0;   /* 原作 Destroy() */
    return 1;
}

static void zombie_walk(Zombie *z, float dt, float spd) {
    z->eating = 0;
    z->attacking = 0;
    z->atk_t = 0.0f;
    z->atk_started = 0;
    z->smash_timer = 0.0f;
    z->x -= spd * dt;
    /* 暴走（读报 v61）：位移已经靠 speed×3 变快，腿也要跟着快 3 倍，
     * 否则会看到「跑得飞快却在走慢步」。原作是靠 timeScaleInit 让
     * 整条 sprite 快放，位移由动画自带的地面点驱动，天然同步。 */
    z->anim += dt * (z->paper_angry ? 3.0f : 1.0f);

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
        if (z->x > LAWN_RIGHT_S + 40.0f) z->x = LAWN_RIGHT_S + 40.0f;
        if (z->push_t <= 0.0f) {
            z->push_t = 0.0f;
            z->push_v = 0.0f;
        }
    }


}

static int zombie_check_house(BattleZombiesContext *ctx, Zombie *z) {
    /* 走到割草机位置 */
    if (z->x < W2SX(MOWER_WORLD_X) + 30.0f && ctx->world->mower_alive[z->row] && !ctx->world->mower_running[z->row]) {
        ctx->world->mower_running[z->row] = 1;
    }
    if (z->x < W2SX(MOWER_WORLD_X) - 26.0f && !ctx->world->mower_alive[z->row]) {
        ctx->world->state = ST_LOSE;
        return 1;
    }

    return 0;
}

static int zombie_update_one(BattleZombiesContext *ctx, Zombie *z, float dt) {
    if (zombie_try_death(ctx, z, dt)) return 0;
    if (zombie_try_selfdestruct(ctx, z, dt)) return 0;   /* v63 计时自爆（Jackbox） */
    if (zombie_try_coldfield(ctx, z, dt)) return 0;      /* v65 寒冰菇冰车全场冻结 */
    if (zombie_try_gene(ctx, z, dt)) return 0;           /* v65 基因炸弹基因突变 */
    if ((z->zbh & TD_ZBF_MINE) && z->mine_t > 0.0f) z->mine_t -= dt;   /* v64 上膛倒计时 */
    float spd = z->speed;
    if (z->slow > 0) { z->slow -= dt; spd *= 0.45f; }
    if (zombie_try_frozen(z, dt)) return 0;
    if (zombie_try_butter(z, dt)) return 0;
    if (zombie_try_gasp(z, dt)) return 0;
    zombie_update_cherry(ctx, z, dt);
    if (zombie_try_launch(z, dt)) return 0;
    if (zombie_try_hypnotized(z, dt, spd)) return 0;
    if (zombie_try_digger(z, dt)) return 0;
    if (zombie_try_rising(z, dt)) return 0;
    if (zombie_try_dancer(ctx, z, dt)) return 0;

    int col = zombie_col(z->x);
    zombie_update_air_landing(ctx, z, &spd);
    Plant *target = zombie_find_plant(ctx, z, col);
    zombie_update_crush(ctx, z, col, &target);
    if (!z->used) return 0;
    if (zombie_try_pole(ctx, z, dt, col, &target)) return 0;
    if (zombie_try_pogo(z, dt, spd, target)) return 0;
    if (target) {
        /* 土豆雷矿工（v64）：上膛完成（mine_t 递减到 0）接触植物即单格 1800 自爆 + 自毁。
         * 原作 PotatoComponent.ChargeProcessing：CanAttackOnContact() -> Explode() -> Destroy()。 */
        if ((z->zbh & TD_ZBF_MINE) && z->mine_t <= 0.0f && z->mine_t >= 0.0f) {
            z->mine_t = -1.0f;   /* 先标记已炸，防重入 */
            zombie_hurt_plant(ctx, z, target, col, 1800.0f);
            z->used = 0;         /* destroyAfterExplode：炸完自毁 */
            return 0;
        }
        if (zombie_try_plant_reaction(z, target)) return 0;
        z->eating = 1;
        z->anim += dt * (z->paper_angry ? 3.0f : 1.0f);
        float hurt = zombie_attack_damage(z, dt);
        zombie_hurt_plant(ctx, z, target, col, hurt);
    } else {
        zombie_walk(z, dt, spd);
    }
    zombie_update_push(z, dt);
    return zombie_check_house(ctx, z);
}

int legacy_zombies_update(Game *world, const TowerDefenseLevelConfig *level,
                          float dt, const BattleZombieEffects *effects) {
    BattleZombiesContext ctx = {world, level, effects};
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &world->zombies[i];
        if (z->used && zombie_update_one(&ctx, z, dt)) return 1;
    }
    return 0;
}
