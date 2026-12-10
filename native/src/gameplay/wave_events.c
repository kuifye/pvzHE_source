/* wave_events.c —— 原作波次事件的具体落地
 *
 * 数值与语义全部来自反编译 C#：
 *   RuneStormEffect.cs        damagePercentPerSecond=0.05 / healPerSecond=50
 *   TowerDefenseRuneMagicUtil ApplyStormContinuous / ApplyStormPerSecond /
 *                            ApplyGuardianStorm(5 格 + 5 僵尸各 500 护盾)
 *   TrioAmbushRules.cs        PickZombie 40/40/20，右侧 4 列，延迟 2s
 *   TowerDefensePortal.cs     一对门格，换行传送地面物件与弹丸，changeTime 周期换位
 *   TowerDefenseMap.cs        LineUseSet(line=1-based, open)
 *   TowerDefenseLevelEventMapChange / TipsPlay：运行时换地图 / 屏幕提示
 *
 * 简化边界（移植侧没有对应系统，行为仍生效但表现简化）：
 *   · MapChange 的 Duration 只作过渡演出，这里立即切换，Delay 忽略；
 *   · Purple 用 Plant.freeze（静止）+ Zombie.butter_time（定身）近似睡眠/眩晕；
 *   · Blue 的植物侧用间歇 freeze 近似半速，僵尸侧用已有的 weaken_t；
 *   · v162 起传送门按原作复刻（多对门 / 僵尸 / 弹丸 / 分段动画 / 逆向贴图），
 *     但割草机与 TowerDefenseProjectile 的独立传送未接（移植版无对应池）。
 */
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "wave_events.h"
#include "audio_sfx.h"               /* v162：开门/换位播放原作 Portal 音效 */
#include "battle_internal.h"
#include "battle_geometry.h"
#include "battle_common.h"
#include "battle_map.h"
#include "battle_plant_life.h"
#include "plant_behavior.h"          /* v285：pb_freeze_immune（符文冻结免疫） */
#include "orig/td_portal_levels.h"   /* v162：EventStart/Ready 漏掉的开局门配置 */
#include "portal_art_catalog.h"      /* v162：原作 AdobeAnimate 贴图的帧数 / fps */
#include "portal_route.h"            /* v162b：索敌射线与弹丸共用同一套门框几何 */

/* 与 TDWaveEventKind 无关的内部颜色编号，0 = 没有风暴。 */
enum { RUNE_PURPLE = 1, RUNE_BLUE, RUNE_RED, RUNE_GREEN, RUNE_ORANGE };

/* v162：弹丸进门后记下门对下标+1，离开所有门框才清零（原作 exclude 集合），
 * 否则停在另一扇门中心会每帧无限往返。 */
static int s_portal_guard[BULLET_COUNT];

static unsigned int rnd_of(const BattleWaveEffects *fx) {
    return (fx && fx->random) ? fx->random() : 0u;
}

static int rune_color_of(const char *s, const BattleWaveEffects *fx) {
    if (s) {
        if (!strcmp(s, "Purple")) return RUNE_PURPLE;
        if (!strcmp(s, "Blue"))   return RUNE_BLUE;
        if (!strcmp(s, "Red"))    return RUNE_RED;
        if (!strcmp(s, "Green"))  return RUNE_GREEN;
        if (!strcmp(s, "Orange")) return RUNE_ORANGE;
    }
    return RUNE_PURPLE + (int)(rnd_of(fx) % 5);   /* Type=Random */
}

/* ---- 一次性：橙色守护风暴 ------------------------------------------------ */
static void rune_guardian(Game *g, const BattleWaveEffects *fx) {
    int given = 0;
    /* v161：plants 的定长维度是 GRID_MAX_ROWS x GRID_MAX_COLS，
     * 线性扫全池必须用编译期上限，不能用本关的运行时 COLS。 */
    int total = GRID_MAX_ROWS * GRID_MAX_COLS * TD_SLOT_COUNT;
    for (int k = 0; k < total && given < 5; k++) {
        Plant *p = &g->plants[0][0][0] + k;
        if (p->used && (rnd_of(fx) % 2u) == 0u) { p->shield_hp += 500; given++; }
    }
    given = 0;
    for (int i = 0; i < ZOMBIE_COUNT && given < 5; i++) {
        Zombie *z = &g->zombies[i];
        if (z->used && !z->dying && z->hp > 0 && (rnd_of(fx) % 2u) == 0u) {
            z->armor_hp += 500.0f; given++;
        }
    }
}

/* ---- 每秒结算：红/绿/蓝/紫 ---------------------------------------------- */
static void rune_apply(Game *g, const BattlePlantEffects *pfx) {
    int color = g->rune_color;
    for (int r = 0; r < g->rows && r < MAX_ROWS; r++)
        for (int c = 0; c < COLS; c++)
            for (int s = 0; s < TD_SLOT_COUNT; s++) {
                Plant *p = &g->plants[r][c][s];
                if (!p->used) continue;
                switch (color) {
                case RUNE_RED: {
                    float dmg = p->max_hp * 0.05f;
                    if (dmg < 1.0f) dmg = 1.0f;
                    /* 唯一伤害入口：护盾/亡语/解绑都由 plant_apply_damage 负责。 */
                    if (pfx) plant_apply_damage(g, p, dmg, PLANT_HURT_BULLET, pfx);
                    else { p->hp -= dmg; if (p->hp < 1.0f) p->hp = 1.0f; }
                    break;
                }
                case RUNE_GREEN:
                    p->hp += 50.0f;
                    if (p->hp > p->max_hp) p->hp = p->max_hp;
                    break;
                case RUNE_BLUE:
                    /* v285：冰冻免疫的植物不吃符文冻结（骄阳仙人掌）。 */
                    if (!pb_freeze_immune(p->type) && !plant_cold_guard_active(p) && p->freeze < 0.55f) p->freeze = 0.55f;
                    break;
                case RUNE_PURPLE:
                    if (!pb_freeze_immune(p->type) && !plant_cold_guard_active(p) && p->freeze < 1.05f) p->freeze = 1.05f;
                    break;
                default: break;
                }
            }
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &g->zombies[i];
        if (!z->used || z->dying || z->hp <= 0.0f) continue;
        switch (color) {
        case RUNE_RED:
            z->hp -= z->max_hp * 0.05f;   /* battle_zombies_update 统一收死亡 */
            break;
        case RUNE_GREEN:
            z->hp += 50.0f;
            if (z->hp > z->max_hp) z->hp = z->max_hp;
            break;
        case RUNE_BLUE:
            if (z->weaken_t < 1.05f) z->weaken_t = 1.05f;
            break;
        case RUNE_PURPLE:
            z->butter = 1;
            if (z->butter_time < 1.05f) z->butter_time = 1.05f;
            break;
        default: break;
        }
    }
}

/* ---- 珊瑚三人组：2 秒后从右侧 4 列冒出 --------------------------------- */
static void coral_spawn(Game *g, const TowerDefenseLevelConfig *lv,
                        const BattleWaveEffects *fx) {
    if (!fx) return;
    for (int k = 0; k < 3; k++) {
        unsigned roll = rnd_of(fx) % 100u;
        const char *nm = roll < 40u ? "ZombieNormal" :
                         (roll < 80u ? "ZombieNormalCone" : "ZombieNormalBucket");
        int t = fx->type_from_name ? fx->type_from_name(nm) : 0;
        int row = (int)(rnd_of(fx) % (unsigned)MAX_ROWS);
        for (int tries = 0; tries < 8 && !line_ok(lv, row); tries++)
            row = (int)(rnd_of(fx) % (unsigned)MAX_ROWS);
        if (!line_ok(lv, row)) continue;
        int col = COLS - 4 + (int)(rnd_of(fx) % 4u);
        float sx = W2SX(GRID_X + (float)col * CELL_W);
        if (fx->spawn_zombie_ex) fx->spawn_zombie_ex(t, row, sx, 0);
        else if (fx->spawn_zombie) fx->spawn_zombie(t, row, sx);
    }
}

/* ---- v162 传送门 --------------------------------------------------------
 * 原作 TowerDefensePortal.ChangePosAsync：从 posRange 里列出所有格，剔除
 * GetNodesInGroup("Portal") 里其它门已占的格，随机取两个不同格；换位置时先播
 * Dissapper，动画结束再重新选格播 Appear + 循环 Pulse。
 * 传送（TryTeleport / TeleportBulletData）：进门者 gridPos.Y 必须等于门格行，
 * 普通植物 / 弹坑 / 墓碑不传；僵尸、割草机、保龄球植物、弹丸会传，并加入
 * exclude 直到离开门框，避免来回抖。移植版没有割草机/Projectile 独立池，
 * 这里覆盖僵尸 + Bullet，其余在文档里记为已知边界。
 */
static unsigned portal_rand(Game *g, const BattleWaveEffects *fx) {
    if (fx && fx->random) return fx->random();
    uint32_t x = g->portal_rng ? g->portal_rng : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    g->portal_rng = x;
    return x;
}

static void portal_phase(PortalPair *p, int phase) {
    p->phase = phase;
    p->anim_t = 0.0f;
    p->hittable = (phase != PORTAL_PHASE_DISSAPPER);
}

static void portal_pick(Game *g, PortalPair *p, const BattleWaveEffects *fx) {
    int c0 = p->x0, c1 = p->x1, r0 = p->y0, r1 = p->y1;
    if (c0 > c1) { int t = c0; c0 = c1; c1 = t; }
    if (r0 > r1) { int t = r0; r0 = r1; r1 = t; }
    if (c0 < 1) c0 = 1;
    if (c1 > COLS) c1 = COLS;
    if (r0 < 1) r0 = 1;
    if (r1 > g->rows) r1 = g->rows;
    if (c1 < c0 || r1 < r0) { p->active = 0; return; }
    int cc[GRID_MAX_ROWS * GRID_MAX_COLS];
    int rr[GRID_MAX_ROWS * GRID_MAX_COLS];
    int n = 0;
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            int taken = 0;
            for (int k = 0; k < PORTAL_MAX_PAIRS && !taken; ++k) {
                PortalPair *q = &g->portals[k];
                if (!q->active || q == p) continue;
                if ((q->col1 == c && q->row1 == r) ||
                    (q->col2 == c && q->row2 == r)) taken = 1;
            }
            if (!taken) { cc[n] = c; rr[n] = r; ++n; }
        }
    }
    if (n < 2) { p->active = 0; return; }
    int i = (int)(portal_rand(g, fx) % (unsigned)n);
    p->col1 = cc[i]; p->row1 = rr[i];
    cc[i] = cc[n - 1]; rr[i] = rr[n - 1]; --n;   /* 原作 list.RemoveAt(index) */
    int j = (int)(portal_rand(g, fx) % (unsigned)n);
    p->col2 = cc[j]; p->row2 = rr[j];
    portal_phase(p, PORTAL_PHASE_APPEAR);
}

static int portal_add(Game *g, int shape, int x0, int y0, int x1, int y1,
                      float change_time, const BattleWaveEffects *fx) {
    if (g->portal_count >= PORTAL_MAX_PAIRS) return 0;
    PortalPair *p = &g->portals[g->portal_count];
    memset(p, 0, sizeof(*p));
    p->active = 1;
    p->shape = shape;
    p->x0 = x0; p->y0 = y0; p->x1 = x1; p->y1 = y1;
    p->change_time = change_time > 0.0f ? change_time : 0.0f;
    p->change_timer = p->change_time;
    ++g->portal_count;
    portal_pick(g, p, fx);
    /* 原作 Init() -> ChangePos(isInit: true) -> ChangePosAsync 开头
     * AudioManager.Instance.AudioPlay("Portal")，开门瞬间就有一声。 */
    if (p->active) audio_sfx_play("Portal");
    return p->active;
}

static void portal_change_begin(Game *g) {
    int any = 0;
    for (int k = 0; k < g->portal_count; ++k) {
        PortalPair *p = &g->portals[k];
        if (!p->active || p->phase == PORTAL_PHASE_DISSAPPER) continue;
        p->pending_change = 1;
        portal_phase(p, PORTAL_PHASE_DISSAPPER);
        any = 1;
    }
    /* 原作每对门各播一次，但同一帧多对门会被音效层 400ms 冷却合并成一声。 */
    if (any) audio_sfx_play("Portal");
}

/* 开局门：EventStart / EventReady 在 td_wave_events.h 里被漏掉，由独立表补上。 */
static void portal_init_level(Game *g, const char *level,
                              const BattleWaveEffects *fx) {
    if (!g || !level) return;
    g->portal_level_inited = 1;
    if (!g->portal_rng) g->portal_rng = g->rng_state ^ 0xA5A5A5A5u;
    for (int i = 0; i < TD_PORTAL_SPAWN_COUNT; ++i) {
        const TDPortalSpawn *s = &TD_PORTAL_SPAWNS[i];
        if (s->wave != -1 || strcmp(s->level, level)) continue;
        portal_add(g, s->shape, s->x0, s->y0, s->x1, s->y1,
                   s->change_time, fx);
    }
}

static void portal_fire_wave(Game *g, const char *level, int wave,
                             const BattleWaveEffects *fx) {
    for (int i = 0; i < TD_PORTAL_SPAWN_COUNT; ++i) {
        const TDPortalSpawn *s = &TD_PORTAL_SPAWNS[i];
        if (s->wave == wave && !strcmp(s->level, level))
            portal_add(g, s->shape, s->x0, s->y0, s->x1, s->y1,
                       s->change_time, fx);
    }
    for (int i = 0; i < TD_PORTAL_CHANGE_COUNT; ++i) {
        const TDPortalChange *c = &TD_PORTAL_CHANGES[i];
        if (c->wave == wave && !strcmp(c->level, level)) {
            portal_change_begin(g);
            break;
        }
    }
}

static float portal_clip_seconds(int shape, int phase) {
    if (shape < 0 || shape >= PORTAL_ART_SHAPES) shape = 1;
    const PortalArtClip *c = &PORTAL_ART[shape][phase];
    return c->fps > 0.0f ? (float)c->frames / c->fps : 1.0f;
}

static void portal_teleport(Game *g) {
    /* v162b：门框半宽改由 portal_route.h 统一提供，索敌射线用同一个值，
     * 否则会出现「射线判这行能打、弹丸却按另一套半宽提前/延后进门」。 */
    float half = portal_gate_half_width();

    /* 僵尸：原作 TowerDefenseCharacter 走 SetLogicalGlobalPosition(另一端门中心)
     * 并改 gridPos；植物不传，所以这里只遍历僵尸池。 */
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &g->zombies[i];
        if (!z->used) continue;
        int inside = 0;
        for (int k = 0; k < g->portal_count && !inside; ++k) {
            PortalPair *p = &g->portals[k];
            if (!p->active || !p->hittable) continue;
            int r1 = p->row1 - 1, r2 = p->row2 - 1;
            float x1 = cell_cx(p->col1 - 1), x2 = cell_cx(p->col2 - 1);
            if ((z->row == r1 && fabsf(z->x - x1) < half) ||
                (z->row == r2 && fabsf(z->x - x2) < half)) inside = 1;
        }
        if (!inside) { z->portal_guard = 0; continue; }
        if (z->portal_guard) continue;
        for (int k = 0; k < g->portal_count; ++k) {
            PortalPair *p = &g->portals[k];
            if (!p->active || !p->hittable) continue;
            int r1 = p->row1 - 1, r2 = p->row2 - 1;
            float x1 = cell_cx(p->col1 - 1), x2 = cell_cx(p->col2 - 1);
            int to2 = (z->row == r1 && fabsf(z->x - x1) < half);
            int to1 = (!to2 && z->row == r2 && fabsf(z->x - x2) < half);
            if (!to2 && !to1) continue;
            z->x = to2 ? x2 : x1;
            z->row = to2 ? r2 : r1;
            z->portal_guard = k + 1;
            break;
        }
    }

    /* 弹丸：沿用 v132 的换行/飞行距离重算，护门 latch 换成持久 guard。 */
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &g->bullets[i];
        if (!b->used) continue;
        int inside = 0;
        for (int k = 0; k < g->portal_count && !inside; ++k) {
            PortalPair *p = &g->portals[k];
            if (!p->active || !p->hittable) continue;
            int r1 = p->row1 - 1, r2 = p->row2 - 1;
            float x1 = cell_cx(p->col1 - 1), x2 = cell_cx(p->col2 - 1);
            if ((b->row == r1 && fabsf(b->x - x1) < half) ||
                (b->row == r2 && fabsf(b->x - x2) < half)) inside = 1;
        }
        if (!inside) { s_portal_guard[i] = 0; continue; }
        if (s_portal_guard[i]) continue;
        for (int k = 0; k < g->portal_count; ++k) {
            PortalPair *p = &g->portals[k];
            if (!p->active || !p->hittable) continue;
            int r1 = p->row1 - 1, r2 = p->row2 - 1;
            float x1 = cell_cx(p->col1 - 1), x2 = cell_cx(p->col2 - 1);
            int to2 = (b->row == r1 && fabsf(b->x - x1) < half);
            int to1 = (!to2 && b->row == r2 && fabsf(b->x - x2) < half);
            if (!to2 && !to1) continue;
            float dx = to2 ? (x2 - x1) : (x1 - x2);
            float dy = to2 ? (cell_cy(r2) - cell_cy(r1))
                           : (cell_cy(r1) - cell_cy(r2));
            b->x += dx + (b->dir >= 0 ? half * 1.2f : -half * 1.2f);
            b->y += dy;
            b->target_y += dy;
            b->row = to2 ? r2 : r1;
            b->target_row = b->row;
            b->ox = b->x; b->oy = b->y;   /* 飞行距离累计重新起算 */
            s_portal_guard[i] = k + 1;
            break;
        }
    }
}

static void portal_tick(Game *g, float dt, const BattleWaveEffects *fx) {
    int changed = 0;
    for (int k = 0; k < g->portal_count; ++k) {
        PortalPair *p = &g->portals[k];
        if (!p->active) continue;
        p->anim_t += dt;
        float dur = portal_clip_seconds(p->shape, p->phase);
        if (p->phase == PORTAL_PHASE_APPEAR && p->anim_t >= dur) {
            portal_phase(p, PORTAL_PHASE_PULSE);
        } else if (p->phase == PORTAL_PHASE_DISSAPPER && p->anim_t >= dur) {
            p->pending_change = 0;
            portal_pick(g, p, fx);
            p->change_timer = p->change_time;
        }
        if (p->change_time > 0.0f && p->phase != PORTAL_PHASE_DISSAPPER) {
            p->change_timer -= dt;
            if (p->change_timer <= 0.0f) {
                p->pending_change = 1;
                portal_phase(p, PORTAL_PHASE_DISSAPPER);
                p->change_timer = p->change_time;
                changed = 1;
            }
        }
    }
    if (changed) audio_sfx_play("Portal");   /* changeTime 到点自动换位 */
    portal_teleport(g);
}

void wave_events_reset(void) {
    battle_map_clear_runtime_map();
    memset(s_portal_guard, 0, sizeof(s_portal_guard));
}

void wave_events_fire(Game *g, const TowerDefenseLevelConfig *lv, int wave,
                      const BattleWaveEffects *fx) {
    if (!g || !lv || !lv->name || wave < 0) return;
    /* v162：开局门（EventStart/EventReady）惰性初始化，再按本波执行门事件。
     * 旧表 WAVE_EVENTS 只收波次里的门事件，且已全部并入 TD_PORTAL_SPAWNS。 */
    if (!g->portal_level_inited) portal_init_level(g, lv->name, fx);
    portal_fire_wave(g, lv->name, wave, fx);
    for (int i = 0; i < WAVE_EVENT_COUNT; i++) {
        const TDWaveEvent *e = &WAVE_EVENTS[i];
        if ((int)e->wave != wave || strcmp(e->level, lv->name)) continue;
        switch (e->kind) {
        case WAVE_EV_MAP_CHANGE:
            if (e->s && *e->s) {
                battle_map_set_runtime_map(e->s);
                g->is_day = (battle_map_is_night(lv) || battle_map_prevents_sleep(lv)) ? 0 : 1;
                g->map_lifesteal = battle_map_attack_dps_lifesteal(lv);
            }
            break;
        case WAVE_EV_TIPS:
            snprintf(g->wave_tip, sizeof(g->wave_tip), "%s", e->s ? e->s : "");
            g->wave_tip_t = e->f > 0.0f ? e->f : 2.0f;
            break;
        case WAVE_EV_RUNE: {
            float mn = e->a > 0 ? e->a / 10.0f : 10.0f;
            float mx = e->b > 0 ? e->b / 10.0f : 15.0f;
            if (mx < mn) mx = mn;
            g->rune_color = rune_color_of(e->s, fx);
            g->rune_t = mn + (mx - mn) * (float)(rnd_of(fx) % 1000u) / 1000.0f;
            g->rune_tick = 0.0f;
            if (g->rune_color == RUNE_ORANGE) rune_guardian(g, fx);
            break;
        }
        case WAVE_EV_CORAL_TRIO:
            g->coral_pending = 1;
            g->coral_delay = 2.0f;
            break;
        case WAVE_EV_CREATE_PORTAL:
        case WAVE_EV_PORTAL_CHANGE:
            /* v162：这两类事件统一由 TD_PORTAL_SPAWNS / TD_PORTAL_CHANGES
             * 驱动（见 wave_events_fire 开头），此处不再重复开门。 */
            break;
        case WAVE_EV_LINE_USE:
            if (e->s && !strcmp(e->s, "LineUseSet") && e->a >= 1 && e->a <= 31) {
                if (!g->wave_row_mask) g->wave_row_mask = 0x7F;
                int bit = 1 << (e->a - 1);
                if (e->b) g->wave_row_mask |= bit;
                else      g->wave_row_mask &= ~bit;
            }
            break;
        case WAVE_EV_STRIPE:
            g->stripe_row = e->a;
            break;
        default: break;
        }
    }
}

void wave_events_tick(Game *g, const TowerDefenseLevelConfig *lv, float dt,
                      const BattleWaveEffects *fx,
                      const BattlePlantEffects *pfx) {
    if (!g || dt <= 0.0f) return;
    if (g->wave_tip_t > 0.0f) {
        g->wave_tip_t -= dt;
        if (g->wave_tip_t < 0.0f) g->wave_tip_t = 0.0f;
    }
    if (g->coral_pending) {
        g->coral_delay -= dt;
        if (g->coral_delay <= 0.0f) {
            g->coral_pending = 0;
            coral_spawn(g, lv, fx);
        }
    }
    if (g->rune_t > 0.0f && g->rune_color) {
        g->rune_t -= dt;
        g->rune_tick -= dt;
        int guard = 0;
        while (g->rune_tick <= 0.0f && guard++ < 4) {
            rune_apply(g, pfx);
            g->rune_tick += 1.0f;
        }
        if (g->rune_t <= 0.0f) { g->rune_t = 0.0f; g->rune_color = 0; }
    }
    /* v162：每对门各自推进动画 / 自动换位，并对僵尸与弹丸结算传送。 */
    if (g->portal_count > 0) portal_tick(g, dt, fx);
}
