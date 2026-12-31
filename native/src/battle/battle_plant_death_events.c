#include "battle_plant_summon.h"
/* DestroySet 可独立结算的亡语派生：不持有 private magic_tag、
 * 不修改冷冻环与咖啡豆提前唤醒。返回 1=事件已消费，0=交原宿主特殊分支。
 * Plant.used 此时尚未清零，原地接替仍只入队。 */
#include "battle_plant_death_events.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_world.h"
#include "battle_plant_replacement.h"
#include "battle_plant_life.h"
#include <string.h>

int battle_plant_death_event_try(Game *world, const BattlePlantEffects *effects,
                                 Plant *p, int r, int c, const PbDeathEvent *ev) {
    Game *w = world;
    /* v375：PB_DEATH_HYPNO_CELL 不碰 effects，允许一次性豆子化灰结束
     * 走 TIMEOUT 且 fx=NULL 时也能触发（见 battle_plants_death_wake_early）。 */
    if (!w || !p || !ev) return 0;
    if (!effects && ev->kind != PB_DEATH_HYPNO_CELL) return 0;
    switch (ev->kind) {
    case PB_DEATH_NONE:
        /* v303~v305 保留的「无亡语」占位条目（PlantLampShroom）。
         * 显式落一个空 case，check_v127 的「表内每种事件都有 case」才成立，
         * 也让「这株就是没有亡语」在运行时是明确的，不是 default 兜底。 */
        break;
    case PB_DEATH_SUN: {
        /* 负数 = 基础值，成长后翻倍（VIP 坚果 200 -> 400）。
         * 面值按 50 拆成多颗，和原作 SunCreate 的多颗表现一致。 */
        int total = ev->amount;
        if (total < 0) { total = -total; if (p->grown) total *= 2; }
        for (int left = total; left > 0; ) {
            int v = left > 50 ? 50 : left;
            left -= v;
            battle_world_spawn_sun(w,
                cell_cx(c) + effects->rndf(-16.0f, 16.0f),
                cell_cy(r) + effects->rndf(-10.0f, 10.0f), v);
        }
        /* v127 旗帜阳光豆：SunFlagbean.Explode() 在非终波时无条件
         * TowerDefenseBattleFeatureWave.NextWave()（cs:74）。battle_wave.c
         * 消费 wave_force，外层 wave_idx < waveCount 自己挡终波。 */
        if (ev->arg && !strcmp(ev->arg, "NextWave")) w->wave_force = 1;
        break;
    }
    case PB_DEATH_HYPNO_CELL:
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &w->zombies[i];
            if (!z->used || z->dying || z->hypno) continue;
            if (z->row != r || zombie_col(z->x) != c) continue;
            if (zombie_buff_immune(z, TD_BUF_HYPNOSES)) continue;   /* v190 免控僵尸 */
            zombie_hypnotize(z);
        }
        break;
    case PB_DEATH_HYPNO_ROWS: {
        /* 鬼影魅惑菇：每行最左列各生成一只，从屏幕左侧走上来。
         * 原作是 0.5s 缩放登场，这里复用 Rise 演出近似。 */
        int t = ev->arg ? ztype_by_name(ev->arg) : 0;
        if (t <= 0) break;
        for (int row = 0; row < w->rows; row++)
            battle_plant_summon_ally_at(w, effects, t, row, cell_cx(0) - S(CELL_W) * 0.6f, 0.5f);
        break;
    }
    case PB_DEATH_PACKET: {
        int t = ev->arg ? pb_type_of_name(ev->arg) : 0;
        if (t > 0) battle_world_spawn_packet(w, t, cell_cx(c), cell_cy(r), 15.0f);
        break;
    }
    case PB_DEATH_PACKET_RAND: {
        /* 灵感菇是「左右各飞一张」：两张时按 ±52px 分开，其余居中。 */
        int n = ev->amount > 0 ? ev->amount : 1;
        for (int i = 0; i < n; i++) {
            int t = battle_plants_pick_death_type(effects, ev->arg, -1, -1);
            if (t <= 0) continue;
            float dx = (n > 1) ? (i == 0 ? -52.0f : 52.0f) : 0.0f;
            battle_world_spawn_packet(w, t, cell_cx(c) + dx, cell_cy(r), 15.0f);
        }
        break;
    }
    case PB_DEATH_PLANT_RAND: {
        /* v380（用户）：礼物盒双特性 —— 只出冒险可得植物；坐在骄阳莲叶上只出冰火系。 */
        int t = battle_plants_pick_present_box(effects, ev->arg, w, r, c);
        if (t <= 0) break;
        if (ev->amount > 0) {
            /* 自费盒子：按卡价扣阳光，不够就不种（原作 PresentBoxGreen）。 */
            float cost = (float)TD_PLANTS[t - 1].cost;
            if (cost > 0.0f) {
                if (w->sun < cost) break;
                w->sun -= cost;
            }
        }
        battle_plant_respawn_push(w, t, r, c, 0, 0.0f, 0.0f);
        break;
    }
    case PB_DEATH_COINS: {
        /* 淘金豆：同格每株按 cost 折算，每 50 一金、余数每 10 一银。 */
        for (int slot = 0; slot < TD_SLOT_COUNT; slot++) {
            Plant *q = &w->plants[r][c][slot];
            if (!q->used || q == p) continue;
            if (q->type < 1 || q->type > TD_PLANT_COUNT) continue;
            int cost = TD_PLANTS[q->type - 1].cost;
            if (cost <= 0) continue;
            int gold = cost / 50, silver = (cost % 50) / 10;
            for (int i = 0; i < gold; i++)
                battle_world_spawn_coin(w, cell_cx(c), cell_cy(r) - 6.0f, COIN_KIND_GOLD, 50);
            for (int i = 0; i < silver; i++)
                battle_world_spawn_coin(w, cell_cx(c), cell_cy(r) - 6.0f, COIN_KIND_SILVER, 10);
        }
        break;
    }
    case PB_DEATH_UPGRADE: {
        /* 升值豆：同格其它植物销毁，掉一张更贵的卡（cost+25/50 区间）。
         * 销毁用 REPLACE 死法 —— 它们不是被打死的，不该再跑自己的亡语。 */
        int maxc = -1;
        for (int slot = 0; slot < TD_SLOT_COUNT; slot++) {
            Plant *q = &w->plants[r][c][slot];
            if (!q->used || q == p) continue;
            if (q->type < 1 || q->type > TD_PLANT_COUNT) continue;
            int cost = TD_PLANTS[q->type - 1].cost;
            if (cost > maxc) maxc = cost;
            plant_destroy(w, q, PLANT_DIE_REPLACE, NULL);
        }
        int t = (maxc >= 0) ? battle_plants_pick_death_type(effects, "Total/White", maxc + 1, maxc + 50) : 0;
        if (t <= 0) t = battle_plants_pick_death_type(effects, "Total/White", -1, maxc + 50);
        if (t > 0) battle_world_spawn_packet(w, t, cell_cx(c), cell_cy(r), 15.0f);
        break;
    }
    case PB_DEATH_CRATER_CELL:
        /* v208 坑洞坚果：塌成一个大坑（复用毁灭菇的弹坑池，占格禁种 180 秒），
         * 并把本格其它植物一起埋掉。铲子那条路走不到亡语，由
         * battle_actions_dig() 调同一个函数。 */
        battle_plants_wallnuthole_pit(w, r, c, p);
        break;
    case PB_DEATH_RESPAWN: {
        int t = ev->arg ? pb_type_of_name(ev->arg) : 0;
        if (t <= 0) break;
        int stage = p->die_stage;
        if (ev->amount > 0) {
            /* 有阶段上限：装甲高坚果 0..3。第 3 段碎掉只留裂痕，不再接替。 */
            if (stage >= ev->amount) break;
            stage += 1;
            float hp = 8000.0f - 2000.0f * (float)stage;   /* 8000 底血，每段 -2000 */
            battle_plant_respawn_push(w, t, r, c, stage, hp > 0.0f ? hp : 1.0f, 0.0f);
        } else {
            battle_plant_respawn_push(w, t, r, c, 0, 0.0f, 0.0f);
        }
        break;
    }
    default:
        return 0;
    }
    return 1;
}
