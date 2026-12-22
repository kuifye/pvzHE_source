/* v310 宝藏树桩（PlantRichwood）：吞直射弹 -> 宝箱弹 -> 命中分两批爆弹。
 * 设计依据见 battle_richwood.h 顶部注释。 */
#include <math.h>
#include <float.h>
#include <string.h>

#include "battle_richwood.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "battle_projectile_policy.h"
#include "plant_behavior.h"
#include "orig/td_plant.h"
#include "audio_sfx.h"

/* 触发框沿用原作 ChangeProjectileComponent 的 checkShape：
 * RectangleShape2D(100, 98)，左右各比一格(80)多 10 世界单位，
 * 保证弹丸「进格 / 出格」都能被吃到。 */
#define RICHWOOD_BOX_HALF_W 50.0f

/* 新生成的弹丸（宝箱弹 / 命中爆出来的弹）在免收集帧内不会被同一株
 * 树桩立刻二次吞掉。30 帧 @60fps ≈ 0.5s，300px/s 能飞出 150px > 触发框。
 *
 * v313：命中后爆出来的 6 发不再用这个临时冷却，改挂「永久不可收集」(-1)。
 * 原本 30 帧一过，它们若又飞过第二株树桩就会被重新打包成第二枚宝箱弹，
 * 形成「一行 N 株树桩 = 每 6 发白拿 N×60 伤」的线性叠加，而子弹数守恒
 * （每轮都爆回 6 发），等于没有自然衰减。堵住这条链，30 帧只留给
 * 宝箱弹出膛时防同株二次吞。 */
#define RICHWOOD_COLLECT_CD     30
#define RICHWOOD_COLLECT_NEVER (-1)

/* v313：6 发拆成两批各 3 发，第二批延迟 0.2 秒从同一个命中点放出。
 * 两批发射点相同但散开偏移按 k=0..5 连续取值，看起来是「两波齐射」。 */
#define CHEST_BURST_DELAY 0.2f
/* Positive ready-now sentinel: older builds can still dispatch this batch,
 * and a zero/negative timer still means a vacant checkpoint slot. */
#define CHEST_FIRST_RETRY FLT_MIN
#define CHEST_SECOND_RETRY (2.0f * FLT_MIN)

/* v313 平衡裁定：原作 ChestDefault.tres 的 baseDamage 是 100。
 * 图鉴「每 6 枚换 1 枚宝箱弹」+「命中后爆出收集的子弹」意味着 6 发子弹
 * 数量守恒、净白送 100 伤，折算 16.7 伤/发；下调到 60（10 伤/发），
 * 让增益明确低于火炬树桩「每发豌豆 20→40」的 +100%/发。
 * 6 枚门槛保持原作值不动：改成 8 枚只会拉长「攒弹期零输出」的真空，
 * 那是削体验不是削强度。这是人为偏离 pck 原值，重跑生成器时请保留。 */
#define CHEST_DMG             60.0f
#define CHEST_HITBACK_CELLS  0.15f   /* HitBack.length（原作值，不随伤害缩放） */
#define CHEST_HITBACK_SEC    0.1f    /* HitBack.time */
#define CHEST_SHOT_SPEED     300.0f  /* FireComponentFireProjectileConfig.speed 默认 */
#define CHEST_HIT_RADIUS     20.0f   /* 直线弹默认 hitRadius */

static int chest_ptype(void) {
    for (int i = 1; i < TD_PROJECTILE_COUNT; ++i)
        if (!strcmp(TD_PROJECTILES[i].name, "Chest")) return i;
    return 0;
}

/* 「直射子弹」的白名单反过来写成黑名单：只排除抛物线 / 追踪 / 任意角 /
 * 落雪 / 专用弹道，以及带专用命中脚本的弹。后者若被收纳，4 字节的
 * ChestStored 复活不出 pow_blast / sunfire / jala_fire 这些效果，
 * 玩家会看到「吞进去的是特效弹、吐出来是白板弹」，所以干脆不收。 */
static int richwood_collectable(const Bullet *b) {
    if (!b->used || b->camp != BULLET_CAMP_PLANT) return 0;
    /* v313：chest_cd > 0 = 临时免收集冷却；< 0 = 宝箱弹爆出来的弹，
     * 永不再被任何树桩收纳。只有 == 0 的「原生子弹」才够格进箱。 */
    if (b->chest_bullet || b->chest_cd != 0) return 0;
    if (b->dir <= 0) return 0;                   /* 向后射的（裂荚）不算经过 */
    if (b->ptype <= 0 || b->ptype >= TD_PROJECTILE_COUNT) return 0;
    if (b->lob || b->track || b->angle || b->fall || b->mote ||
        b->nutpult || b->mag_lob || b->tp || b->pierce || b->pierce_left ||
        b->spread || b->cannon_arc || b->spike_blow) return 0;
    if (b->pow_blast || b->sunfire || b->sunspike || b->jala_fire ||
        b->land_cell_all || b->pea_bomb || b->cannon_land || b->air_double)
        return 0;
    if (b->vehicle_projectile || b->boss_edgar_fireball ||
        b->boss_classic_ball || b->boss_dave_missile) return 0;
    return 1;
}

static unsigned char richwood_pack_flags(const Bullet *b) {
    unsigned char f = 0;
    if (b->fire)        f |= CHEST_FLAG_FIRE;
    if (b->frozen)      f |= CHEST_FLAG_FROZEN;
    if (b->frozen_weak) f |= CHEST_FLAG_FROZEN_WEAK;
    if (b->butter)      f |= CHEST_FLAG_BUTTER;
    if (b->air_hit)     f |= CHEST_FLAG_AIR_HIT;
    return f;
}

/* 从任意屏幕坐标生成一颗「纯直线弹」。不走 fire_bullet_proj()：那是
 * battle_plants.c 的 static，而且绑定「植物按表开火」的一整套语义；
 * 这里只需要一颗最朴素的直线弹，字段与 fire_bullet_proj 的默认口径一致。 */
static Bullet *richwood_spawn(Game *g, int row, float x, float y,
                              int ptype, float dmg, unsigned char flags) {
    if (!g || ptype <= 0 || ptype >= TD_PROJECTILE_COUNT) return NULL;
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &g->bullets[i];
        if (b->used) continue;
        memset(b, 0, sizeof(*b));
        b->used = 1;
        b->row = row;
        b->ptype = ptype;
        b->dmg = dmg;
        b->camp = BULLET_CAMP_PLANT;
        b->dir = 1;
        b->x = x;   b->y = y;
        b->fly_z = projectile_launch_z(row, y);
        b->ox = x;  b->oy = y;
        b->speed = CHEST_SHOT_SPEED;
        b->hit_radius = CHEST_HIT_RADIUS;
        b->fire        = (flags & CHEST_FLAG_FIRE) != 0;
        b->frozen      = (flags & CHEST_FLAG_FROZEN) != 0;
        b->frozen_weak = (flags & CHEST_FLAG_FROZEN_WEAK) != 0;
        b->butter      = (flags & CHEST_FLAG_BUTTER) != 0;
        b->air_hit     = (flags & CHEST_FLAG_AIR_HIT) != 0;
        b->chest_cd = RICHWOOD_COLLECT_CD;
        return b;
    }
    return NULL;
}

/* 放出一批里的某一发。k 是 0..5 的原始序号，用来做微小散开偏移，
 * 两批共用同一套偏移，视觉上是「先 3 发、0.2 秒后再 3 发」。
 * 返回 NULL = 弹池满，调用方必须保留这份快照下帧重试。 */
static Bullet *richwood_burst_one(Game *g, int row, float x, float y,
                                  int k, const ChestStored *st) {
    if (!g || !st || !st->ptype || st->ptype >= TD_PROJECTILE_COUNT) return NULL;
    const float dx = (float)(k - (CHEST_MAX - 1) * 0.5f) * S(3.0f);
    const float dy = (float)((k % 3) - 1) * S(6.0f);
    Bullet *out = richwood_spawn(g, row, x + dx, y + dy,
                                 (int)st->ptype, (float)st->dmg, st->flags);
    /* v313：开过箱的弹永久不再进入任何树桩的收纳槽。只给 30 帧临时
     * 冷却的话，冷却一过又被下一株打包成新宝箱弹，一行 N 株就能白拿
     * N 发宝箱伤、子弹数还不减少。 */
    if (out) out->chest_cd = RICHWOOD_COLLECT_NEVER;
    return out;
}

/* v313：宝箱弹出膛时锁定「同行、在弹右侧、当前血量最高」的活僵尸。
 * 用 ZombieHandle 而不是裸下标：僵尸池会复用槽位，句柄带 token，
 * 目标死了之后同一格刷出的新僵尸不会被误认成旧目标。 */
static void richwood_lock_target(Game *g, Bullet *b) {
    if (!g || !b) return;
    b->has_target = 0;
    b->target_id = (ZombieHandle){0};
    Zombie *best = NULL;
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *z = &g->zombies[k];
        if (!z->used || z->dying || z->hypno || z->hp <= 0.0f) continue;
        if (z->row != b->row) continue;
        if (z->x <= b->x) continue;              /* 已经飞过去的不再追 */
        if (z->air && !b->air_hit) continue;
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        if (!best || z->hp > best->hp) best = z;
    }
    if (!best) return;   /* 同行没有目标：不锁定，宝箱弹碰谁打谁 */
    b->has_target = 1;
    b->target_id = battle_zombie_handle(g->zombies, (int)(best - g->zombies));
    b->target_row = best->row;
    b->target_x = best->x;
}

/* v313：目标死亡 / 被魅惑 / 被弹飞过头时解除锁定。
 * 否则 update_straight 会把所有其它僵尸都过滤掉，宝箱弹只能空飞出屏，
 * 玩家那 6 发子弹就白白没了。解除后回退成普通直线弹碰谁打谁。 */
static void richwood_target_upkeep(Game *g, Bullet *b) {
    if (!b->chest_bullet) return;
    /* A contact held for capacity remains a real chest, never a used=0
     * pseudo-slot. If its victim leaves, resume flight rather than lock up. */
    if (b->speed == 0.0f) {
        Zombie *held = b->has_target ? battle_zombie_resolve(g->zombies,b->target_id) : NULL;
        if (!held || held->row != b->row || fabsf(held->x-b->x) >= b->hit_radius ||
            !battle_projectile_target_allowed(held,b,BATTLE_TARGET_ACQUIRE))
            b->speed = CHEST_SHOT_SPEED;
    }
    if (!b->has_target) return;
    Zombie *t = battle_zombie_resolve(g->zombies, b->target_id);
    if (!t || !battle_projectile_target_allowed(t, b, BATTLE_TARGET_ACQUIRE) ||
        t->x < b->x - b->hit_radius) {
        b->has_target = 0;
        b->target_id = (ZombieHandle){0};
    }
}

static void richwood_drain(Game *g, RichwoodPending *q) {
    const int first = q->t == CHEST_FIRST_RETRY;
    int done = 0;
    while (done < q->n) {
        int k = (first ? RICHWOOD_BURST_HALF : CHEST_MAX) - q->n + done;
        if (!q->shot[done].ptype || q->shot[done].ptype>=TD_PROJECTILE_COUNT) {
            ++done;
            continue;
        }
        if (!richwood_burst_one(g,q->row,q->x,q->y,k,&q->shot[done])) break;
        ++done;
    }
    if (done < q->n) {
        for (int k=0;k+done<q->n;++k) q->shot[k]=q->shot[k+done];
        q->n -= done;
        if (!first) q->t = CHEST_SECOND_RETRY;
    } else {
        q->n = 0;
        q->t = 0.0f;
    }
}

/* Retry overflow before competing new shots can take every vacated slot.
 * No time advances here; the ordinary two-batch path stays in its old phase. */
void battle_richwood_retry(Game *g, float dt) {
    if (!g || dt<=0.0f) return;
    for (int i=0; i<RICHWOOD_PENDING_MAX; ++i) {
        RichwoodPending *q=&g->richwood_pending[i];
        if (q->n>0 && q->n<=RICHWOOD_BURST_HALF &&
            (q->t==CHEST_FIRST_RETRY || q->t==CHEST_SECOND_RETRY))
            richwood_drain(g,q);
    }
}

static void richwood_pending_update(Game *g, float dt) {
    for (int i=0; i<RICHWOOD_PENDING_MAX; ++i) {
        RichwoodPending *q=&g->richwood_pending[i];
        if (q->t<=0.0f) continue;
        if (q->n<=0 || q->n>RICHWOOD_BURST_HALF){q->n=0;q->t=0;continue;}
        if (q->t!=CHEST_FIRST_RETRY) {
            q->t -= dt;
            if (q->t>0.0f) continue;
            q->t=0.0f;
        }
        richwood_drain(g,q);
    }
}

/* 满 6 枚时把快照交给一枚宝箱弹并清空收纳槽。
 * 返回 0 = 弹池满没发出去：调用方保留 p->chest_n == CHEST_MAX，
 * 下一帧原样重试，绝不把玩家那 6 发子弹凭空抹掉。 */
static int richwood_fire(Game *g, Plant *p, int r, int c, float cx, int cp) {
    if (!g || !p || p->chest_n < CHEST_MAX || !cp) return 0;
    /* A nearly saturated board must keep at least one non-chest slot for
     * outstanding batches to make progress. Never discard the plant's six. */
    int room=0;
    for (int i=0; i<BULLET_COUNT && room<2; ++i) {
        const Bullet *shot=&g->bullets[i];
        if (!shot->used || (!shot->chest_bullet && !shot->mote)) ++room;
    }
    if (room<2) return 0;
    const float y = terrain_cell_shot_y(g,r,c);
    Bullet *nb = richwood_spawn(g, r, cx, y, cp, CHEST_DMG, 0);
    if (!nb) return 0;
    nb->chest_bullet = 1;
    nb->chest_n = CHEST_MAX;
    memcpy(nb->chest, p->chest, sizeof(p->chest));
    richwood_lock_target(g, nb);
    audio_sfx_play_pick("ProjectileThrow", 2);
    p->chest_n = 0;
    memset(p->chest, 0, sizeof(p->chest));
    return 1;
}

void battle_richwood_update(Game *g, float dt, const BattleProjectileSlots *active) {
    if (!g) return;

    /* 冷却先递减（每帧一次），本帧新置的冷却不会被立刻扣掉。
     * v313：只递减正值；RICHWOOD_COLLECT_NEVER(-1) 是永久标记，
     * 不能在这里被减到 -2/-3，也不能自然衰减回 0 重新变得可收集。 */
    for (int i = 0; i < active->count; ++i) {
        Bullet *b = &g->bullets[active->slot[i]];
        if (b->chest_cd > 0) b->chest_cd--;
        richwood_target_upkeep(g, b);
    }
    /* 这两段不依赖 Chest 弹种是否登记：场上已有的宝箱弹 / 待爆队列
     * 必须照常收尾，不能因为弹种表缺项就卡住。 */
    richwood_pending_update(g, dt > 0.0f ? dt : 1.0f / 60.0f);

    int cp = 0;
    const int cols = COLS;
    for (int r = 0; r < g->rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            for (int s = 0; s < TD_SLOT_COUNT; ++s) {
                Plant *p = &g->plants[r][c][s];
                if (!p->used || !pb_is_richwood(p->type)) continue;
                if (!cp) {
                    cp = chest_ptype();
                    if (!cp) return; /* 弹种缺失时仍已处理在途宝箱与延迟队列。 */
                }
                /* 旧档 / 异常数据兜底：只允许 0..CHEST_MAX。
                 * == CHEST_MAX 是合法状态（上帧弹池满、宝箱弹没发出去），
                 * 下一帧会原样重试，不能把它清成 0 白白吞掉 6 发子弹。 */
                if (p->chest_n < 0 || p->chest_n > CHEST_MAX) {
                    p->chest_n = 0;
                    memset(p->chest, 0, sizeof(p->chest));
                }
                const float cx = terrain_plant_cx(r,c,pb_plant_col_span(p->type));

                /* 上帧已凑满但弹池没空位：先补发，成功后再继续收纳。 */
                if (p->chest_n >= CHEST_MAX && !richwood_fire(g, p, r, c, cx, cp))
                    continue;   /* 仍发不出去，这株本帧暂停收纳，避免越界 */

                /* 本阶段新生的只有宝箱弹和禁止再次收纳的爆弹，故无需追加槽号。
                 * 前一株可能清空或复用旧槽，每次仍以此刻的完整收纳条件为准。 */
                for (int i = 0; i < active->count; ++i) {
                    Bullet *b = &g->bullets[active->slot[i]];
                    if (!richwood_collectable(b)) continue;
                    if (b->row != r) continue;
                    if (fabsf(b->x - cx) > S(RICHWOOD_BOX_HALF_W)) continue;

                    ChestStored *st = &p->chest[p->chest_n++];
                    st->ptype = (unsigned char)b->ptype;
                    st->dmg   = (short)b->dmg;
                    st->flags = richwood_pack_flags(b);
                    memset(b, 0, sizeof(*b));   /* 原弹消失（被树桩吞下） */

                    if (p->chest_n >= CHEST_MAX) {
                        richwood_fire(g, p, r, c, cx, cp);
                        break;   /* 本株这帧已凑满，交给下一株，避免同帧连发 */
                    }
                }
            }
        }
    }
}

void battle_richwood_on_hit(Game *g, Bullet *b, Zombie *z) {
    if (!g || !b || !b->used || !b->chest_bullet) return;
    const int n = b->chest_n < CHEST_MAX ? b->chest_n : CHEST_MAX;
    const int first = n < RICHWOOD_BURST_HALF ? n : RICHWOOD_BURST_HALF;
    RichwoodPending *free_q[2];
    int count=0;
    for (int i=0;i<RICHWOOD_PENDING_MAX && count<2;++i) {
        RichwoodPending *q=&g->richwood_pending[i];
        if (q->t<=0.0f) free_q[count++]=q;
    }
    /* Reserve before applying damage. If only the delayed batch fits the
     * queue, all first shots must fit in free slots excluding this chest. */
    const int tails = n>first;
    int room=0;
    if (count==tails)
        for (int i=0;i<BULLET_COUNT && room<first;++i)
            if (!g->bullets[i].used) ++room;
    if (count<tails || (count==tails && room<first)) {
        if (z && !b->has_target) {
            for (int k=0;k<ZOMBIE_COUNT;++k) if (&g->zombies[k]==z) {
                b->target_id=battle_zombie_handle(g->zombies,k);
                b->has_target=1;
                break;
            }
        }
        b->speed=0.0f;
        return;
    }

    /* 原作 TowerDefenseCharacterEventHitBack：length=0.15 格、time=0.1 秒。
     * 与三叶草 / 坚果投手同源，复用僵尸的 push_v / push_t 击退通道。 */
    if (z && !z->dying) {
        z->push_v = S(CELL_W) * CHEST_HITBACK_CELLS / CHEST_HITBACK_SEC;
        z->push_t = CHEST_HITBACK_SEC;
    }

    /* TowerDefenseCharacterEventExplodeProjectileFromMetaData：把收纳的子弹
     * 从命中点放出来继续向前飞。v313 起拆成两批各 3 发：第一批立刻放，
     * 第二批进 Game 延迟队列，0.2 秒后从同一命中点放出。 */
    int done=0;
    for (int k=0;k<first;++k) {
        if (!b->chest[k].ptype || b->chest[k].ptype>=TD_PROJECTILE_COUNT) {
            ++done; /* Invalid legacy metadata is not a retryable resource shortage. */
            continue;
        }
        Bullet *shot=richwood_burst_one(g, b->row, b->x, b->y, k, &b->chest[k]);
        if (!shot) break;
        ++done;
    }
    int slot=0;
    if (done<first) {
        RichwoodPending *q=free_q[slot++];
        q->row=b->row;q->x=b->x;q->y=b->y;q->t=CHEST_FIRST_RETRY;
        q->n=first-done;
        memcpy(q->shot,b->chest+done,q->n*sizeof(*q->shot));
    }
    if (tails) {
        RichwoodPending *q=free_q[slot];
        q->row=b->row;q->x=b->x;q->y=b->y;q->t=CHEST_BURST_DELAY;
        q->n=n-first;
        memcpy(q->shot,b->chest+first,q->n*sizeof(*q->shot));
    }
    /* 一发只爆一次：穿透弹 / 同帧重复命中都不能再放第二遍。 */
    b->chest_bullet = 0;
    b->chest_n = 0;
}
