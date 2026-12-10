/* T38: Aquatic presentation and contact state machines, extracted from
 * battle_zombies.c. Movement/bite ordering remains in the caller.
 * No new Zombie fields or save-format changes are required. */
#include <string.h>
#include <math.h>
#include "battle_zombie_aquatic.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_map.h"
#include "zombie_sprite.h"
#include "plant_behavior.h"
#include "audio_sfx.h"

#define DOLPHIN_JUMP_SEC  0.55f
#define DOLPHIN_CLEAR   104.0f

/* Shared post-dismount depth. DolphiSN's SwimWalk is authored for 40 units;
 * the other riders sink 48. All landing/update paths must agree, otherwise
 * one frame at 48 followed by the next frame at 40 visibly jumps upward. */
static float dolphin_dismount_sink(const Zombie *z) {
    return zombie_is_dolphi_sn(z) ? 40.0f : 48.0f;
}

int battle_zombie_aquatic_name_has_dolphin(const char *name) {
    /* "DolphiSN" is matched by the first 12 chars, not "Dolphin". */
    return name && !strncmp(name, "ZombieDolphi", 12);
}

static int aquatic_in_water(const TowerDefenseLevelConfig *lv, const Zombie *z) {
    if (!lv || z->row < 0 || z->row >= ROWS) return 0;
    /* Water is a property of the logical cell. Use the same anchor
     * correction as terrain_zombie_col, but floor outside the lawn. */
    int col = terrain_point_grid_col(z->row, z->x - 24.0f);
    return col >= 0 && col < COLS && battle_map_cell_is_water(lv, z->row, col);
}

void battle_zombie_aquatic_update(Game *world, const TowerDefenseLevelConfig *level, Zombie *z, float dt) {
    if (battle_zombie_above_water(z)) {
        z->in_pool = 0;
        z->pool_sink = 0.0f;
        return;
    }
    /* Entry and vault own the rider's pose until their animation finishes. */
    int wet = z->dolphin_in_t > 0.0f || z->dolphin_jt > 0.0f ||
              aquatic_in_water(level, z);
    if(wet && !z->in_pool && zombie_is_snorkel(z))z->dolphin_eat_t=-zombie_sprite_snorkel_rise_sec(z->type);
    if (wet) {
        if (!z->in_pool) {
            z->in_pool = 1;
            /* v193h：海豚系入水不是「慢慢沉下去」，是跳进去 —— 播
             * JumpInWater，播完整体前移 64 单位（原作 AnimeCompleted 里
             * logicalGlobalPosition.X -= 64）。 */
            if (z->dolphin) {
                float sec = zombie_sprite_dolphin_sec(z->type, ZS_DOLPHIN_JUMP_IN);
                z->dolphin_in_t = sec > 0.0f ? sec * 0.5f : 0.0f;
                z->anim = 0.0f;
            }
            /* 原作 PoolSplash(true) + FOLEY_ZOMBIE_ENTERING_WATER。
             * v193：这个音效其实一直在包里（Asset/Audio/Sfx/Zombie/
             * ZombieEnteringWater.ogg），只是没进常驻 PCM 表，v191 才拿
             * PlantWater 顶。现已加进 tools/gen_sfx_pcm.py 的 RESIDENT
             * 清单（带 200ms 冷却，防多只同帧入水叠成糊音）。 */
            audio_sfx_play("ZombieEnteringWater");
            /* v192：入水水花。原作 WaterInteractionComponent.OnEnterWater →
             * character.CreateSplash()，在 shadowSprite 上 20 单位处放一个
             * EffectSpriteOnce（Splash.reanim，0.74s 播一次）。这里走同一条
             * ImpactVisual 通道，落点就是该行的水面（脚线）。 */
            if (world) {
                for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
                    if (world->impacts[i].kind) continue;
                    world->impacts[i] = (ImpactVisual){
                        z->x, cell_foot(z->row), 0.0f, IMPACT_SPLASH, WATER_SPLASH_SEC };
                    break;
                }
            }
        }
        float depth = battle_zombie_aquatic_name_has_dolphin(zdef(z)->name)
                      ? dolphin_dismount_sink(z) : 40.0f;
        z->pool_sink = fminf(z->pool_sink + dt * 100.0f, depth);
        /* v193f：还骑着海豚时贴在水面上，不下沉（原版 DolphinRun 是
         * 水面滑行；只有跳过去、丢掉海豚之后才按潜水条沉到 -40）。 */
        if (z->dolphin || !strncmp(zdef(z)->name,"ZombieDuck",10)) z->pool_sink = 0.0f;

    } else if (z->in_pool) {
        if (z->dolphin) z->x += S(z->hypno ? 30.0f : -30.0f);
        z->pool_sink -= dt * 100.0f;
        if (z->pool_sink <= 0.0f) {
            z->pool_sink = 0.0f;
            z->in_pool = 0;      /* 完全升回水面才算离水（原版同口径） */
        }
    }
    /* Keep ordinary snorkel land-exit behavior intact. */
    if (zombie_is_snorkel(z) && !wet) {
        z->in_pool = 0;
        z->pool_sink = 0.0f;
        z->dolphin_eat_t = 0.0f;
    }

}

/* Shared aquatic rise timer is disjoint from the dolphin family; no save layout change. */
/* Pure Snorkle* owns a reversible Dive/UpToEat timer:
 * negative -> diving/hiding, positive -> rising/exposed, zero -> attack.
 * Losing a target during rise reverses from the current visual progress;
 * completing the rise must not also perform a bite on that tick. */
int battle_zombie_aquatic_snorkel_contact(Zombie *z, Plant *target, float dt) {
    if (!zombie_is_snorkel(z)) return 0;
    if (!z->in_pool) {
        z->dolphin_eat_t = 0.0f;
        return 0;
    }
    if (!target) {
        float sec = zombie_sprite_snorkel_rise_sec(z->type);
        if (z->eating) {
            float pose = sec - z->dolphin_eat_t;
            z->dolphin_eat_t = pose > 0.0f ? -pose : 0.0f;
        }
        z->eating = 0;
        if (z->dolphin_eat_t < 0.0f) {
            z->dolphin_eat_t += dt;
            if (z->dolphin_eat_t > 0.0f) z->dolphin_eat_t = 0.0f;
        }
        return 0;
    }
    if (!z->eating) {
        float sec = zombie_sprite_snorkel_rise_sec(z->type);
        z->dolphin_eat_t = z->dolphin_eat_t < 0.0f
                         ? sec + z->dolphin_eat_t : sec;
        if (z->dolphin_eat_t <= 0.0f) z->dolphin_eat_t = 1.0f / 12.0f;
        z->eating = 1;
        z->anim = 0.0f;
    }
    z->pool_sink = 40.0f;
    if (z->dolphin_eat_t > 0.0f) {
        z->dolphin_eat_t -= dt;
        if (z->dolphin_eat_t <= 0.0f) {
            z->dolphin_eat_t = 0.0f;
            z->anim = 0.0f;
        }
        return 1;
    }
    return 0;
}

/* DolphiSN is not a ZombieSnorkle* name and must not borrow the snorkel
 * dive clock. Its positive UpToEat timer belongs exclusively to its first
 * contact after losing the dolphin. -1 marks completion: normal Eat can
 * advance for as many ticks as the current target survives. */
static int aquatic_dolphisn_up_to_eat(Zombie *z, Plant *target, float dt) {
    if (!zombie_is_dolphi_sn(z) || z->dolphin || !z->in_pool) return 0;
    if (!target) {
        z->dolphin_eat_t = 0.0f;
        z->eating = 0;
        return 0;
    }
    if (!z->eating) {
        z->eating = 1;
        z->attacking = 0;
        z->anim = 0.0f;
        float sec = zombie_sprite_dolphin_sec(z->type, ZS_DOLPHIN_UP_EAT);
        z->dolphin_eat_t = sec > 0.0f ? sec : -1.0f;
    }
    if (z->dolphin_eat_t > 0.0f) {
        z->dolphin_eat_t -= dt;
        if (z->dolphin_eat_t <= 0.0f) {
            z->dolphin_eat_t = -1.0f;
            z->anim = 0.0f;
        }
        /* Completing the rise cannot bite on the same tick. */
        return 1;
    }
    return 0;
}

/* JumpInWater completes into mounted Run. The separate vault sheds
 * the mount and commits the landing offset after its in-air movement. */
int battle_zombie_aquatic_dolphin_contact(Game *world, Zombie *z, float dt,
                                           float scale, Plant *target) {
    if (z->dolphin_in_t > 0.0f) {
        z->dolphin_in_t -= dt;
        if (z->dolphin_in_t <= 0.000001f) {
            z->dolphin_in_t = 0.0f;
            z->x += S(z->hypno ? 64.0f : -64.0f) * scale;
            z->anim = 0.0f;
        }
        z->eating = z->attacking = 0;
        return 1;
    }
    if (z->dolphin_jt > 0.0f) {
        float elapsed = fminf(dt, z->dolphin_jt);
        z->dolphin_jt -= elapsed;
        float direction = z->hypno ? 1.0f : -1.0f;
        z->x += direction * S(16.0f) * elapsed * scale;
        /* Original metadata: rider/DC/MJ check at 150/151 minus 143,
         * DolphiSN at 131 minus 125. The gatling variant reuses rider clips. */
        float total = zombie_sprite_dolphin_sec(z->type, ZS_DOLPHIN_JUMP);
        if (total <= 0.0f) total = DOLPHIN_JUMP_SEC;
        const char *name = zdef(z)->name;
        int check_frame = zombie_is_dolphi_sn(z) ? 6 :
                          !strcmp(name, "ZombieDolphinDC") ||
                          !strcmp(name, "ZombieDolphinMJ") ? 8 : 7;
        int can_block = total - z->dolphin_jt >= check_frame / 12.0f ||
                        z->dolphin_jt <= 0.0f;
        if (can_block && world) {
            Plant *blocker = NULL;
            float nearest = INFINITY;
            for (int col = 0; col < COLS; ++col) for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
                Plant *candidate = &world->plants[z->row][col][slot];
                if (!candidate->used || candidate->hp <= 0 || candidate->floating ||
                    !pb_is_tall(candidate->type)) continue;
                float gap = direction * (terrain_cell_cx(z->row, col) - z->x);
                if (gap < -S(40.0f) || gap > S(144.0f) || gap >= nearest) continue;
                blocker = candidate;
                nearest = gap;
            }
            if (blocker) {
                z->x = terrain_cell_cx(z->row, blocker->col) - direction * S(40.0f);
                z->dolphin_jt = 0.0f;
                z->dolphin = 0;
                z->pool_sink = dolphin_dismount_sink(z);
                z->anim = 0.0f;
                audio_sfx_play("Bonk");
                return 1;
            }
        }
        z->eating = z->attacking = 0;
        if (z->dolphin_jt <= 0.0f) {
            z->dolphin = 0;
            z->x += direction * S(DOLPHIN_CLEAR) * scale;
            z->pool_sink = dolphin_dismount_sink(z);
            z->anim = 0.0f;
        }
        return 1;
    }
    if (!z->dolphin) return aquatic_dolphisn_up_to_eat(z, target, dt);
    if (!z->in_pool || !target || z->x < terrain_cell_cx(z->row, target->col)) return 0;
    z->dolphin_jt = zombie_sprite_dolphin_sec(z->type, ZS_DOLPHIN_JUMP);
    if (z->dolphin_jt <= 0.0f) z->dolphin_jt = DOLPHIN_JUMP_SEC;
    z->dolphin_hi = 0.0f;
    z->eating = z->attacking = 0;
    return 1;
}
