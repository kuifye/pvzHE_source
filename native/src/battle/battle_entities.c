#include <string.h>
#include "battle_entities.h"

/* 实体槽位与「代际句柄（generation handle）」机制。
 *
 * 僵尸数组是固定大小的池（ZOMBIE_COUNT 个槽）。直接保存裸指针/下标会在
 * 「槽位被复用」时产生悬空引用——例如 A 僵尸死亡，槽位 i 被新僵尸 B 复用，
 * 旧句柄若仍指向 i 就会误伤 B。解决：每个槽带一个自增的 generation 计数，
 * 句柄 = (generation, slot+1)。resolve 时比对 generation，不匹配即判定句柄失效。
 * battle_start 会重置 sequence，因此句柄只在本局内有效，不可跨局持久化。 */

/* 在一个空闲槽上开始新实体生命周期：清零槽位、分配新代际并返回 1。
 * sequence 到达 UINT64_MAX 时停止分配（防止回绕造成代际 collision）。 */
int battle_zombie_begin_lifetime(Zombie *slot, uint64_t *sequence) {
    if (!slot || !sequence || slot->used || *sequence == UINT64_MAX) return 0;
    uint64_t next = *sequence + 1;
    memset(slot, 0, sizeof(*slot));
    slot->generation = next;
    slot->used = 1;
    *sequence = next;
    return 1;
}
/* 由数组下标构造句柄；槽未使用或代际为 0 返回空句柄（generation 0 恒无效）。 */
ZombieHandle battle_zombie_handle(const Zombie zombies[ZOMBIE_COUNT], int index) {
    if (!zombies || index < 0 || index >= ZOMBIE_COUNT || !zombies[index].used ||
        !zombies[index].generation) return (ZombieHandle){0};
    return (ZombieHandle){zombies[index].generation, (unsigned)index + 1};
}
/* 把句柄解析回实体指针；代际不匹配或槽越界返回 NULL（句柄已失效）。 */
Zombie *battle_zombie_resolve(Zombie zombies[ZOMBIE_COUNT], ZombieHandle h) {
    if (!zombies || !h.generation || !h.slot_plus_one || h.slot_plus_one > ZOMBIE_COUNT) return NULL;
    Zombie *z = &zombies[h.slot_plus_one - 1];
    return z->used && z->generation == h.generation ? z : NULL;
}
