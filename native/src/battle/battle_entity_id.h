#ifndef BATTLE_ENTITY_ID_H
#define BATTLE_ENTITY_ID_H
/* battle_entity_id.h —— 僵尸实体句柄（代际句柄，防止槽位复用导致悬空引用）。 */
#include <stdint.h>
/* Zero is invalid. Handles are local to one battle; battle_start clears both
 * pools and all outstanding bullets. Never persist them across battles. */
typedef struct {
    uint64_t generation;
    unsigned slot_plus_one;
} ZombieHandle;
#endif
