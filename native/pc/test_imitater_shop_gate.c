/* v236：变身茄子（模仿者）必须先在戴夫商店买下才算拥有。
 *
 * 这里用真实的 gameplay/shop_rules.c 走一遍购买流程，再按
 * app.c::app_plant_shop_owned() 的口径检查 shop_orig_owned[]：
 * 钱不够 -> 不解锁；付 3000 金币 -> 解锁；买断后再买 -> 不重复扣钱。
 * 选卡界面 / 战场的门禁由 tools/check_v236_imitater_shop.py 静态核对。
 *
 * 编译（在仓库根目录）：
 *   gcc -std=c11 -Wall -I native/pc -I native/src -I native/src/gameplay \
 *       -I native/src/orig native/pc/test_imitater_shop_gate.c \
 *       native/src/gameplay/shop_rules.c -o /tmp/test_imitater_shop_gate
 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "shop_rules.h"
#include "orig/td_shop_original.h"

/* app.c::app_plant_shop_owned 的等价判定：只认商店货架下标 + 已购次数。 */
static int plant_shop_owned(const int *owned, const char *name) {
    int index = shop_orig_plant_index(name);
    return index >= 0 && owned[index] > 0;
}

int main(void) {
    int owned[SHOP_ORIG_SLOTS] = {0};
    int64_t coins = 2999;
    int index = shop_orig_plant_index("PlantLmitater");

    assert(index >= 0);
    assert(!strcmp(shop_orig_key(1, 4), "Imitater"));
    assert(shop_orig_cost(1, 4) == 3000);
    assert(shop_orig_max_owned(1, 4) == 1);

    /* 没买过：判定必须是 0，即选卡界面不给灰卡、战场不收模仿卡。 */
    assert(!plant_shop_owned(owned, "PlantLmitater"));
    assert(!shop_buy_orig(index, owned, &coins));       /* 金币不足 */
    assert(coins == 2999 && !plant_shop_owned(owned, "PlantLmitater"));

    /* 买下：扣 3000，记录 +1，判定放行。 */
    coins = 3000;
    assert(shop_buy_orig(index, owned, &coins));
    assert(coins == 0);
    assert(owned[index] == 1);
    assert(plant_shop_owned(owned, "PlantLmitater"));

    /* 买断制：再点一次不能再扣钱、也不能重复叠加。 */
    coins = 3000;
    assert(!shop_buy_orig(index, owned, &coins));
    assert(coins == 3000 && owned[index] == 1);
    assert(plant_shop_owned(owned, "PlantLmitater"));

    /* 别把别的紫卡一起解锁了。 */
    assert(!plant_shop_owned(owned, "PlantGatlingPea"));
    return 0;
}
