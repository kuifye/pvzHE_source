/* Mote 主动特效：发光衰减 -> 产生/帮收 -> 每颗追击/游走/命中。
 * 池位管理与索敌策略移至独立单元；此处仍在同一植物帧更新阶段执行。 */
#include "battle_plant_mote_behavior.h"
#include "battle_plant_mote_pool.h"
#include "battle_plant_mote_target.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_world.h"
#include "audio_sfx.h"
#include <math.h>
#include <string.h>

/* ================= v208 小猫向日葵 / 骄阳豌豆射手 / 魅惑海草 =================
 * 维护者 2026-11-10 一次性给的六条改动里，这三株都需要新状态机，统一放在
 * 组件层（与 v19 那批同类）：数据表的射击字段不再能表达它们的行为。
 */

/* ---- ① 小猫向日葵的「萤火虫阳光」-------------------------------------
 * 维护者原话：「她自身每轮只会产 15 点阳光，但她会发射小阳光子弹，小阳光
 * 子弹可以驱逐半格见方的迷雾；在没有怪的时候，小猫向日葵会继续发送小阳光，
 * 这些阳光会持续像萤火虫一样停在草里（优先停到迷雾附近照亮四周，没有迷雾
 * 就会聚集在小猫向日葵附近），轻轻闪烁，并时不时在附近随机移动；等到僵尸
 * 来的时候，会一拥而上，每个小阳光击中僵尸都会掉落 15 阳光。」
 *
 * 实现：小阳光就是一颗 **mote 弹**（Bullet.mote=1），不复用任何弹道：
 *   · 由本组件独占推进（battle_projectiles.c 的更新循环第一句就跳过 mote）；
 *   · 弹种仍取数据表的 projectile（Sun，即她原本的小阳光图元），渲染层
 *     一行都不用改 —— draw_bullets 照常按 ptype 画；
 *   · 没有僵尸时在两个不同频率的正弦上叠加游走（看起来像随机飘动，但不会
 *     像真随机那样抽搐），锚点优先选附近迷雾最浓的格子；
 *   · 雾系统按小阳光的实时位置提亮附近雾层，飞行和唤醒途中都生效；
 *   · 本行前方出现僵尸 -> 直线扑上去，命中 20 伤并掉 15 阳光。
 * 数据表里她的 fireInterval 已改成 0（不再走通用射击），节奏全在本组件；
 * sunNum 25 -> 15 对应「每轮只产 15 点阳光」。
 *
 * v209（维护者 2026-11-11）：「攻击频率降低到 15 一次」——按字面取 15 秒
 * 凝一颗（原来是 2.5 秒）。这一条只改节奏，伤害 20 / 掉 15 阳光 / 6 颗上限
 * / 追怪速度全部不动。要回调成别的秒数只改 CAT_MOTE_SEC 一个数。 */
#define CAT_MOTE_SEC        15.0f
#define CAT_MOTE_MAX        6
#define CAT_MOTE_SUN        15
#define CAT_MOTE_WANDER_R   26.0f
#define CAT_MOTE_CHASE_SPD  260.0f

/* ---- v291 阳光魅惑菇（PlantHypnoShroomSun）------------------------------
 * 机制（维护者 2026-11-14）：
 *   · 附近出现阳光时自动帮玩家收集（内置 20 秒冷却），收集那一下自身发光；
 *   · 每收集一次在身边散出一枚「阳光孢子」（复用小猫向日葵的萤火虫 mote 弹）；
 *   · 身边最多 5 枚孢子；僵尸靠近时孢子迅速飞过去将那只僵尸魅惑（翻阵营）；
 *   · 孢子同样是 Bullet.mote，因此也能被骄阳类植物的吸收式唤醒复用。
 *     v297：④ 认领后会把 mote 拉向植物（一段可见的飞行），萤火虫与
 *     孢子共用这条路径，见 sunpea_wake_tick / battle_plant_mote_claimed。
 * 孢子视觉 = 小猫向日葵的萤火虫（battle_render.c 对 b->mote 统一画小阳光+
 * 辉光+呼吸闪烁），所以这里只改「生成来源 / 接触效果 / 收集触发」。 */
#define HYPNO_SUN_CD         20.0f   /* 帮收阳光的内置冷却（秒） */
#define HYPNO_SPORE_MAX      5       /* 身边最多 5 枚孢子 */
#define HYPNO_SPORE_WANDER_R 22.0f   /* 孢子悬停游走半径（世界像素） */
#define HYPNO_SUN_REACH      (S(CELL_W) * 2.0f)  /* 帮收阳光的拾取半径（2 格） */

/* 不改动主文件其它 proj_by_name 调用；此处按相同的表顺序查询 Sun/SunSpore。 */
static int mote_proj_by_name(const char *name) {
    if (!name) return 0;
    for (int i = 1; i < TD_PROJECTILE_COUNT; ++i)
        if (TD_PROJECTILES[i].name && !strcmp(TD_PROJECTILES[i].name, name)) return i;
    return 0;
}
static int cat_mote_ptype(const TowerDefensePlantRow *d) {
    if (d->projectile > 0) return d->projectile;
    return mote_proj_by_name("Sun");
}

/* 生产与帮收：最近的那枚阳光若已被认领，旧实现保持待命而不
 * 尝试次近阳光；保留这个优先关系和每次收集产生孢子的时机。 */
static void mote_emit_collect(Game *w, const BattlePlantEffects *effects, Plant *p,
                              int r, int c, const TowerDefensePlantRow *d,
                              float dt, int is_cat, int is_hypno) {
    /* ① 出弹 / 帮收：
     *   小猫向日葵 —— 每 CAT_MOTE_SEC 凝一颗小阳光（同格最多 CAT_MOTE_MAX）；
     *   阳光魅惑菇 —— 内置 20 秒冷却，附近出现可收集的阳光就帮玩家收掉，
     *                 收集那一下发光，并散出一枚阳光孢子（同格最多 5 枚）。
     *                 **不看阳光来源**：天空掉的、向日葵/阳光菇等植物产的、
     *                 小猫向日葵萤火虫掉的、僵尸掉的，只要落在半径内都收。 */
    if (is_cat) {
        p->fire_timer += dt;
        if (p->fire_timer >= CAT_MOTE_SEC) {
            p->fire_timer = 0.0f;
            if (battle_plant_mote_count(w, r, c) < CAT_MOTE_MAX)
                battle_plant_mote_spawn(w, effects, p, r, c, cat_mote_ptype(d), CAT_MOTE_WANDER_R);
        }
    } else if (is_hypno) {
        p->fire_timer += dt;
        if (p->fire_timer >= HYPNO_SUN_CD) {
            int best = -1;
            float bd = 1e9f;
            float px = cell_cx(c), py = cell_cy(r);
            for (int i = 0; i < SUN_POOL_MAX; i++) {
                Sun *s = &w->suns[i];
                /* v305：灵感是玩家手动供能的道具，别被阳光魅惑菇 / 小猫
                 * 向日葵的「帮忙收阳光」自动收走。 */
                if (!s->used || s->flying || s->sucked || s->insp) continue;
                /* v296：这里刻意不检查 from_sky / auto_collect_timer ——
                 * 植物产出的阳光也算，用户明确要求「附近其他产阳光植物
                 * 产生的阳光也会收集」。 */
                float dx = fabsf(s->x - px), dy = fabsf(s->y - py);
                if (dx > HYPNO_SUN_REACH || dy > HYPNO_SUN_REACH) continue;
                float d2 = dx * dx + dy * dy;
                if (d2 < bd) { bd = d2; best = i; }
            }
            if (best >= 0 && !battle_plant_mote_sun_claimed(w, best)) {
                Sun *s = &w->suns[best];
                /* 与手动拾取同视觉：飞向阳光卡槽再入账。 */
                s->flying = 1; s->fly_t = 0.0f;
                s->fly_x0 = s->x; s->fly_y0 = s->y;
                p->sun_glow_t = 1.0f;   /* 正在帮你收集：自身发光一下 */
                if (battle_plant_mote_count(w, r, c) < HYPNO_SPORE_MAX)
                    /* v296：效果复用萤火虫，但图元走「阳光孢子」自己的贴图。 */
                    battle_plant_mote_spawn(w, effects, p, r, c, mote_proj_by_name("SunSpore"),
                                   HYPNO_SPORE_WANDER_R);
                p->fire_timer = 0.0f;
            } else {
                /* 没有可收的阳光，或最近那枚正被骄阳射手吸收：保持就绪，
                 * 下一帧再试（锁定通常只有 1 秒，之后会选到别的阳光）。 */
                p->fire_timer = HYPNO_SUN_CD;
            }
        }
    }
}

/* 每颗仅认 owner slot；被骄阳唤醒流程认领后，主人仍推进 mote_t
 * （呼吸动画），但不再修改 mote 位置。 */
static void mote_advance_owned(Game *w, const BattlePlantEffects *effects, Plant *p,
                               int r, int c, float dt, int is_cat, int is_hypno) {
    /* ② 推进本株的每一颗 mote（只认自己的归属槽位）。 */
    float wander_r = is_cat ? CAT_MOTE_WANDER_R : HYPNO_SPORE_WANDER_R;
    /* Build one short-lived spatial index only when it can amortize its cost.
     * For sparse waves / a single Mote keep the original straight scan.
     * Zombie count is refreshed before the plant loop; each owner's cache is
     * private to this update and MUST NOT survive into the next Plant. */
    int use_index = w->zombie_alive_count >= 80 &&
                    battle_plant_mote_count(w, r, c) >= 2;
    MoteTargetIndex target_index;
    battle_plant_mote_target_index_init(&target_index);
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &w->bullets[i];
        if (!b->used || !b->mote) continue;
        if (b->mote_row != r || b->mote_col != c) continue;
        if (b->mote_owner_slot != p->slot) continue;
        if (!p->mote_identity || b->mote_owner_identity != p->mote_identity)
            continue; /* same reusable slot is not the same plant generation */
        b->mote_t += dt;   /* 呼吸闪烁照走，飞行途中也别让它定格 */

        /* v297：这颗已被一株睡着的骄阳植物认领，正在飞过去唤醒它。
         * 位置改由 sunpea_wake_tick 独占推进；这里若再套游走 / 追僵尸公式，
         * 每帧都会把「飞向植物」的坐标覆盖回悬停锚点，飞行就永远看不见。 */
        if (battle_plant_mote_claimed(w, i)) continue;

        Zombie *zt = use_index
            ? battle_plant_mote_choose_indexed(w, b, is_hypno, &target_index)
            : battle_plant_mote_choose_target(w, b, is_hypno);
        if (zt) {
            /* 一拥而上：直线扑过去，贴身即结算。 */
            float dx = zt->x - b->x;
            float dy = cell_shot_y(zt->row) - b->y;
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 18.0f) {
                if (is_hypno) {
                    zombie_hypnotize(zt);   /* 阳光孢子：魅惑那只僵尸 */
                } else {
                    effects->damage_zombie(zt, CAT_MOTE_DMG);
                    battle_world_spawn_sun(w, b->x, b->y, CAT_MOTE_SUN);
                    audio_sfx_play_pick("SplatNormal", 3);
                }
                /* Damage/hypnotize can change eligibility and even spawn or
                 * move Zombies. The following Mote must rebuild from the
                 * *current* world instead of following a stale target. */
                if (use_index)
                    battle_plant_mote_target_index_invalidate(&target_index);
                b->used = 0;
                continue;
            }
            float step = CAT_MOTE_CHASE_SPD * dt;
            if (step > len) step = len;
            b->x += dx / len * step;
            b->y += dy / len * step;
        } else {
            /* 悬停游走：两条不同频率的正弦叠加，观感是「时不时挪一下」。 */
            float ph = b->mote_t;
            b->x = b->mote_ax + sinf(ph * 0.90f) * wander_r;
            b->y = b->mote_ay + cosf(ph * 1.37f) * wander_r * 0.45f
                             + sinf(ph * 2.90f) * 1.6f;
        }
    }
}

void battle_plant_mote_update(Game *w, const BattlePlantEffects *effects,
                              Plant *p, int r, int c,
                              const TowerDefensePlantRow *d, float dt) {
    if (!d->saveName || !battle_plant_mote_owner_name(d->saveName)) return;
    int is_cat   = !strcmp(d->saveName, "PlantCatFlower");
    int is_hypno = !strcmp(d->saveName, "PlantHypnoShroomSun");

    /* 收集发光：帮收 / 出弹那一下的「自身一亮」随帧淡出。 */
    if (p->sun_glow_t > 0.0f)
        p->sun_glow_t = (p->sun_glow_t > dt * 1.5f) ? p->sun_glow_t - dt * 1.5f : 0.0f;

    mote_emit_collect(w, effects, p, r, c, d, dt, is_cat, is_hypno);
    mote_advance_owned(w, effects, p, r, c, dt, is_cat, is_hypno);
}
