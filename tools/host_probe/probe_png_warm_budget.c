/* T22 conservative physical-budget admission test (host C11). */
#include "../../native/src/animation/png_warm_budget.h"
#include <assert.h>
#include <stdio.h>
#define MB (1024ULL*1024ULL)
int main(void) {
    assert(png_warm_can_admit(32*MB,4*MB,2*MB,64*MB,8*MB));
    assert(png_warm_can_admit(48*MB,0,8*MB,64*MB,8*MB));
    assert(!png_warm_can_admit(49*MB,0,8*MB,64*MB,8*MB));
    assert(!png_warm_can_admit(32*MB,16*MB,9*MB,64*MB,8*MB));
    assert(!png_warm_can_admit(32*MB,0,0,64*MB,8*MB));
    assert(!png_warm_can_admit(UINT64_MAX,UINT64_MAX,UINT64_MAX,64*MB,8*MB));
    assert(!png_warm_can_admit(0,0,1,64*MB,64*MB));
    puts("T22 warm admission: PASS");
    return 0;
}
