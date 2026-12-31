#include <assert.h>
#include <stdio.h>
#define PNG_PAGE_PENDING 0
#define PNG_PAGE_RESIDENT 1
#define PNG_PAGE_ABSENT 2
#include "zombie_pose_atomic.h"

static void test_atomic_pages(void) {
    int layers[3] = {PNG_PAGE_RESIDENT, PNG_PAGE_RESIDENT, PNG_PAGE_RESIDENT};
    assert(zombie_pose_atomic_ready(PNG_PAGE_RESIDENT, layers, 3));
    assert(!zombie_pose_atomic_ready(PNG_PAGE_PENDING, layers, 3));
    assert(!zombie_pose_atomic_ready(PNG_PAGE_ABSENT, layers, 3));
    assert(zombie_pose_atomic_ready(PNG_PAGE_RESIDENT, NULL, 0));
    for (unsigned i=0;i<3;i++) {
        layers[i] = PNG_PAGE_PENDING;
        assert(!zombie_pose_atomic_ready(PNG_PAGE_RESIDENT, layers, 3));
        layers[i] = PNG_PAGE_RESIDENT;
    }
    for (unsigned i=0;i<3;i++) {
        layers[i] = PNG_PAGE_ABSENT;
        assert(zombie_pose_atomic_ready(PNG_PAGE_RESIDENT, layers, 3));
        layers[i] = PNG_PAGE_RESIDENT;
    }
}
static void test_pool_generation(void) {
    /* 320 live slots: no identity recycling, including full 300-entity loads. */
    unsigned long long gen[320];
    int types[320];
    for(int i=0;i<320;i++){ gen[i]=(unsigned long long)i+1ULL;types[i]=i%17; }
    for(int i=0;i<300;i++) {
        assert(zombie_pose_same_identity(1,gen[i],types[i],gen[i],types[i]));
        assert(!zombie_pose_same_identity(1,gen[i],types[i],gen[i]+1ULL,types[i]));
        assert(!zombie_pose_same_identity(1,gen[i],types[i],gen[i],types[i]+1));
        assert(!zombie_pose_same_identity(0,gen[i],types[i],gen[i],types[i]));
        for(int j=i+1;j<300;j++)
            assert(!zombie_pose_same_identity(1,gen[i],types[i],gen[j],types[j]));
    }
    assert(!zombie_pose_same_identity(1,1ULL,4,0x9E3779B97F4A7C15ULL,4));
}
int main(void) {
    test_atomic_pages();
    test_pool_generation();
    puts("T08 atomic pose and slot/generation identity PASS");
    return 0;
}
