/* T26: per-zombie autonomous abilities extracted from battle_zombies.c.
 * Special-case dispatch intentionally keeps its exact name checks, mutations
 * and early-return ordering; do not merge with attack/plant contact decisions. */
#include <string.h>
#include <math.h>
#include "battle_zombie_special.h"
#include "battle_zombie_row_index.h"
#include "battle_internal.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_plant_life.h"
#include "plant_behavior.h"
#include "audio_sfx.h"

/* ---- v198 第三批：每帧专属机制 ----------------------------------------
 * 这些僵尸各自只有一条规则，做成表反而更难读，所以按名字分派。
 * 返回 1 = 本帧已被消费（站住 / 空中 / 潜行咀嚼），调用方直接 return 0。
 *
 * ability_t 在这里被复用成「通用计时」：这些僵尸都不在 ZOMBIE_ABILITY_DEFS
 * 里，那个字段对它们恒为 0，不会和周期能力打架。
 */
static int zability_row_has_normal_plant(const BattleZombieSpecialContext *ctx, Zombie *z) {
    int zc = zombie_col(z->x);
    if (zc >= COLS) zc = COLS - 1;
    for (int c = zc; c >= 0; --c) {
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            const Plant *p = &ctx->world->plants[z->row][c][sl];
            if (!p->used) continue;
            if (p->floating || sl == TD_SLOT_AIR) continue;
            if (pb_plant_height(p->type) <= 1) continue;
            return 1;
        }
    }
    return 0;
}

int battle_zombie_special_tick(const BattleZombieSpecialContext *ctx, Zombie *z, float *spd, float dt) {
    const char *nm = zdef(z)->name;

    /* 安眠术士：睡着的 10 秒站住不动；醒来 +1000 血、走得更快（图鉴）。 */
    if (z->sleep_t > 0.0f) {
        z->sleep_t -= dt;
        z->eating = 0;
        z->attacking = 0;
        if (z->sleep_t <= 0.0f) {
            z->sleep_t = 0.0f;
            z->max_hp += 1000.0f;
            z->hp += 1000.0f;
            z->speed *= 1.35f;
        }
        return 1;
    }

    if (!strcmp(nm, "ZombieMagicYeti") && !z->morph_done &&
        z->hp > 0.0f && z->hp <= z->max_hp * 0.5f) {
        z->morph_done = 1;
        z->max_hp = 2000.0f;
        z->hp = 2000.0f;
        audio_sfx_play("GargantuarDeath");
    }

    /* 白天鹅：血量低于 1000 后升空，作为空中单位继续前行。 */
    if (!strcmp(nm, "ZombieSwanRider") && !z->morph_done && z->hp < 1000.0f) {
        z->morph_done = 1;
        z->air = 1;
        z->speed *= 1.25f;
    }

    /* 电磁拖车：本行有正常高度植物就停车（射线由 ZAB_MAGNETRON 每 10 秒发一次）。 */
    if (!strcmp(nm, "ZombieMagnetron") && zability_row_has_normal_plant(ctx, z)) {
        z->eating = 0;
        z->attacking = 0;
        return 1;
    }

    /* 胆小鬼：「每次只要受到伤害就会换行」（伤害入口给 hop_t 打了 -1 的标记）。
     * 换到相邻行 + 短暂不可打（图鉴的「隐藏状态」）。 */
    if (!strcmp(nm, "ZombieImpScaredy") && z->hop_t < 0.0f) {
        z->hop_t = 0.0f;
        int nr = (z->row + 1 < ROWS) ? z->row + 1 : z->row - 1;
        if (nr >= 0 && nr < ROWS) z->row = nr;
        z->invuln_t = 1.0f;
    }

    /* 跳棋僵尸：一跳一跳地前进，跳跃期间不啃食也不能被索敌。 */
    if (!strcmp(nm, "ZombieChess")) {
        if (z->hop_t > 0.0f) {
            z->hop_t -= dt;
            z->x -= *spd * 2.2f * dt;
            z->anim += dt;
            z->eating = 0;
            z->attacking = 0;
            if (z->hop_t <= 0.0f) z->ability_t = 0.55f;   /* 落地停顿 */
            return 1;
        }
        z->ability_t -= dt;
        if (z->ability_t <= 0.0f) {
            z->ability_t = 0.55f;
            z->hop_t = 0.32f;
        }
        return 0;
    }

    /* 鲨鱼：浮出水面把面前那株植物整口吞掉，咀嚼 15 秒（图鉴）。 */
    if (!strcmp(nm, "ZombieShark") && z->in_pool) {
        if (z->ability_t > 0.0f) {
            z->ability_t -= dt;
            z->eating = 0;
            z->attacking = 0;
            return 1;
        }
        Plant *victim = ctx->find_plant(ctx->find_context, z, zombie_col(z->x), NULL);
        if (victim) {
            plant_destroy(ctx->world, victim, PLANT_DIE_EATEN, ctx->effects->plants);
            z->ability_t = 15.0f;
            audio_sfx_play("BigChomp");
            z->eating = z->attacking = 0;
            return 1;
        }
        return 0;
    }

    /* 女巫：碰到同阵营僵尸就消失，给那只回 500 血、移速提到 1.25 倍（不叠加）；
     * 撞到飞行植物则后退半格（图鉴两条）。 */
    if (!strcmp(nm, "ZombieWitch")) {
        /* T32: Witch is a per-frame same-row proximity lookup; iterate
         * candidates from the shared row index instead of 320 slots for
         * every Witch. Keep the original lowest-slot winner. */
        for (int i = battle_zombie_row_index_first(ctx->world, z->row);
             i >= 0; i = battle_zombie_row_index_next(ctx->world, z->row, i)) {
            Zombie *o = &ctx->world->zombies[i];
            if (!o->used || o == z || o->dying) continue;
            if (o->row != z->row || o->hypno != z->hypno) continue;
            if (fabsf(o->x - z->x) > S(24.0f)) continue;
            o->hp += 500.0f;
            if (o->hp > o->max_hp) o->hp = o->max_hp;
            /* T31: Witch grants at most one 1.25x multiplier per life.
             * Use an existing saved effect bit, not a sidecar indexed by a
             * recycled pool slot; healing still happens on every contact. */
            if (!(o->hypno_buff & ZOMBIE_EFFECT_WITCH_SPEED)) {
                o->speed *= 1.25f;
                o->hypno_buff |= ZOMBIE_EFFECT_WITCH_SPEED;
            }
            z->used = 0;
            audio_sfx_play("SplatNormal0");
            return 1;
        }
        int wc = zombie_col(z->x);
        if (wc >= 0 && wc < COLS) {
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                const Plant *p = &ctx->world->plants[z->row][wc][sl];
                if (p->used && (p->floating || sl == TD_SLOT_AIR)) {
                    if (z->ability_t <= 0.0f) {
                        z->x += S(CELL_W * 0.5f);      /* 后退半格 */
                        z->ability_t = 1.2f;
                    }
                    break;
                }
            }
        }
        if (z->ability_t > 0.0f) z->ability_t -= dt;
    }

    return 0;
}

