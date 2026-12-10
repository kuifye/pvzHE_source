/* 亡语接替队列：只负责登记与下一帧消费，不主动修改事件调度顺序。
 * 边界规则与魔术豆复原共用宿主判定，防止空地孤壳穿过实体回写。 */
#include "battle_plant_replacement.h"
#include "battle_actions.h"
#include "plant_behavior.h"

/* v137 特例：判断某格现在有没有「能被护盾保护的宿主」。
 * 口径与 battle_actions_preplant() 的孤壳门禁、pb_shield_host_slot() 一致。
 * 关卡预置 / 亡语接替 / 魔术豆复原这三条非玩家路径在落位之后还有整块
 * 实体回写（亡语补 hp / die_stage，魔术豆 memcpy 整个 Plant），所以落位前
 * 先判一次，免得回写把「没有保护对象」的孤壳又带回来。
 * 玩家主动种植不走这里（走 pb_can_place，允许空地孤壳）。 */
int battle_plant_cell_has_shield_host(const Game *w, int r, int c) {
    if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return 0;
    unsigned occ = 0;
    for (int k = 0; k < TD_SLOT_COUNT; k++)
        if (k != TD_SLOT_SURROUND && w->plants[r][c][k].used) occ |= 1u << k;
    return pb_shield_host_slot(occ) >= 0;
}

void battle_plant_respawn_push(Game *w, int type, int r, int c,
                               int stage, float hp, float delay) {
    if (!w || type <= 0) return;
    if (w->death_respawn_n >= DEATH_RESPAWN_MAX) return;
    DeathRespawn *d = &w->death_respawn[w->death_respawn_n++];
    d->type = type; d->row = r; d->col = c;
    d->stage = stage; d->hp = hp; d->delay = delay;
}

/* 消费接替队列。放在 battle_plants_update() 的最前面：上一帧 plant_destroy
 * 清掉的槽位到这里已经空了，plant_place_init 才落得下去。 */
void battle_plant_respawn_consume(Game *w, float dt) {
    if (!w) return;
    for (int i = 0; i < w->death_respawn_n; i++) {
        DeathRespawn *d = &w->death_respawn[i];
        d->delay -= dt;
        if (d->delay > 0.0f) continue;
        int slot = pb_slot_of(d->type);
        if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
        /* v137 特例：亡语接替不允许在空地上接出一个孤壳。
         * battle_actions_preplant() 已挡住落位，这里再挡住下面的
         * hp / die_stage 回写（槽里残留同类型实体时会被误当成接替成功）。 */
        if (slot == TD_SLOT_SURROUND &&
            !battle_plant_cell_has_shield_host(w, d->row, d->col)) {
            w->death_respawn[i] = w->death_respawn[--w->death_respawn_n];
            i--;
            continue;
        }
        battle_actions_preplant(w, d->type, d->row, d->col);
        Plant *np = &w->plants[d->row][d->col][slot];
        if (np->used && np->type == d->type) {
            if (d->hp > 0.0f) { np->hp = d->hp; np->max_hp = d->hp; }
            np->die_stage = d->stage;
        }
        w->death_respawn[i] = w->death_respawn[--w->death_respawn_n];
        i--;
    }
}

