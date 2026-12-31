#include <assert.h>
#include <stdint.h>
#include "shop_rules.h"
int main(void){int slots=10;int64_t money=10000000;assert(!shop_next_slot_stage(10));assert(!shop_next_slot_stage(16));assert(!shop_buy_slot(&slots,&money));assert(slots==10 && money==10000000);return 0;}
