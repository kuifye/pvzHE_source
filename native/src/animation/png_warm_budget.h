#ifndef PNG_WARM_BUDGET_H
#define PNG_WARM_BUDGET_H
/* T22: speculative PNG warm-up never forces a resident eviction or GPU fence.
 * Logical estimates are only a preflight; actual allocation gets checked in
 * load_texture() after decode. Unsigned subtraction avoids overflow. */
#include <stdint.h>
static inline int png_warm_can_admit(uint64_t resident, uint64_t retired,
        uint64_t estimate, uint64_t budget, uint64_t reserve) {
    if (!estimate || reserve >= budget || resident > budget - reserve)
        return 0;
    uint64_t free_after_reserve = budget - reserve - resident;
    return retired <= free_after_reserve &&
           estimate <= free_after_reserve - retired;
}
#endif
