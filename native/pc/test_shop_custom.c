#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "shop_rules.h"

int main(void) {
    unsigned char owned[SHOP_CUSTOM_MAX] = {0};
    int64_t coins = 5000;
    assert(shop_custom_count() == 52);
    assert(shop_custom_index_of(2, 0) == 0);
    assert(!strcmp(shop_custom_at(0)->key, "SunShroomCustom1"));
    assert(shop_custom_index_of(0, 0) == -1);
    assert(shop_custom_at(-1) == 0 && shop_custom_at(52) == 0);
    assert(!shop_buy_custom(1, owned, &coins)); /* 需要 8000 */
    assert(coins == 5000 && !owned[1]);
    assert(shop_buy_custom(0, owned, &coins));
    assert(coins == 0 && owned[0]);
    coins = 5000;
    assert(!shop_buy_custom(0, owned, &coins));
    assert(coins == 5000);
    return 0;
}
