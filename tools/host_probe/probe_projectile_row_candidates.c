/* T21 host test: cc -std=c11 -Wall -Wextra -Werror
 * tools/host_probe/probe_projectile_row_candidates.c -o /tmp/t21 && /tmp/t21 */
#define GRID_MAX_ROWS 15
#define ZOMBIE_COUNT 320
#include "../../native/src/battle/battle_projectile_row_candidates.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    ProjectileRowCandidates p;
    projectile_row_candidates_clear(&p);
    projectile_row_candidates_add(&p,319,3,0);
    projectile_row_candidates_add(&p,0,4,0);
    projectile_row_candidates_add(&p,64,3,0);
    projectile_row_candidates_add(&p,5,8,1);
    projectile_row_candidates_add(&p,73,4,0);
    projectile_row_candidates_add_airborne(&p,319,3);
    projectile_row_candidates_add_airborne(&p,73,4);
    /* Invalid-row pool members are visible to global targeting but not to
     * a fixed-row query. Include them explicitly in the oracle. */
    projectile_row_candidates_add(&p,250,-1,0);
    projectile_row_candidates_add_airborne(&p,250,-1);
    ProjectileRowCandidateQuery q;
    projectile_row_candidates_pool_query(&p,0,1,&q);
    int pool[]={0,5,64,73,250,319};
    for(int i=0;i<6;i++)assert(projectile_row_candidate_next(&q)==pool[i]);
    assert(projectile_row_candidate_next(&q)==-1);
    projectile_row_candidates_pool_query(&p,1,1,&q);
    int flying[]={73,250,319};
    for(int i=0;i<3;i++)assert(projectile_row_candidate_next(&q)==flying[i]);
    assert(projectile_row_candidate_next(&q)==-1);
    projectile_row_candidates_pool_query(&p,1,0,&q);
    for(int i=0;i<ZOMBIE_COUNT;i++)assert(projectile_row_candidate_next(&q)==i);
    assert(projectile_row_candidate_next(&q)==-1);
    projectile_row_candidates_query(&p,3,4,0,1,&q);
    int expect[]={0,64,73,319};
    for(int i=0;i<4;i++) assert(projectile_row_candidate_next(&q)==expect[i]);
    assert(projectile_row_candidate_next(&q)==-1);
    /* Air-first mask: same row, but only flying slots may survive. */
    projectile_row_candidates_query(&p,3,3,0,1,&q);
    for(int w=0;w<BP_ROW_WORDS;w++)q.bits[w]&=p.airborne[3][w];
    assert(projectile_row_candidate_next(&q)==319);
    assert(projectile_row_candidate_next(&q)==-1);
    projectile_row_candidates_query(&p,3,3,1,1,&q);
    int with_boss[]={5,64,319};
    for(int i=0;i<3;i++) assert(projectile_row_candidate_next(&q)==with_boss[i]);
    assert(projectile_row_candidate_next(&q)==-1);
    projectile_row_candidates_query(&p,3,3,0,0,&q);
    for(int i=0;i<320;i++) assert(projectile_row_candidate_next(&q)==i);
    assert(projectile_row_candidate_next(&q)==-1);
    /* Differential oracle: 200 reproducible pool layouts and row windows.
     * Verify that bitset selection is exactly the old ascending pool scan. */
    for(int round=0;round<200;round++) {
        projectile_row_candidates_clear(&p);
        int alive[ZOMBIE_COUNT], rows[ZOMBIE_COUNT], bosses[ZOMBIE_COUNT], air[ZOMBIE_COUNT];
        for(int i=0;i<ZOMBIE_COUNT;i++) {
            alive[i]=((i*37+round*17)%11)!=0;
            rows[i]=(i*13+round)%(GRID_MAX_ROWS+2)-1; /* include invalid rows */
            bosses[i]=(i%97)==0;
            air[i]=((i+round)%13)<2;
            if(alive[i]){
                projectile_row_candidates_add(&p,i,rows[i],bosses[i]);
                if(air[i])projectile_row_candidates_add_airborne(&p,i,rows[i]);
            }
        }
        /* Differential full-screen acquisition with stable pool-order ties. */
        projectile_row_candidates_pool_query(&p,0,1,&q);
        for(int i=0;i<ZOMBIE_COUNT;i++)
            if(alive[i])assert(projectile_row_candidate_next(&q)==i);
        assert(projectile_row_candidate_next(&q)==-1);
        projectile_row_candidates_pool_query(&p,1,1,&q);
        for(int i=0;i<ZOMBIE_COUNT;i++)
            if(alive[i]&&air[i])assert(projectile_row_candidate_next(&q)==i);
        assert(projectile_row_candidate_next(&q)==-1);
        int from=round%GRID_MAX_ROWS, to=from+(round%4), include_boss=round%2;
        projectile_row_candidates_query(&p,from,to,include_boss,1,&q);
        for(int i=0;i<ZOMBIE_COUNT;i++) {
            if(alive[i]&&(((rows[i]>=0&&rows[i]<GRID_MAX_ROWS&&rows[i]>=from&&rows[i]<=to))|| (include_boss&&bosses[i])))
                assert(projectile_row_candidate_next(&q)==i);
        }
        assert(projectile_row_candidate_next(&q)==-1);
        /* Differential air-only candidate mask vs full scan, all legal rows. */
        projectile_row_candidates_query(&p,from,from,0,1,&q);
        for(int w=0;w<BP_ROW_WORDS;w++)q.bits[w]&=p.airborne[from][w];
        for(int i=0;i<ZOMBIE_COUNT;i++)
            if(alive[i]&&air[i]&&rows[i]==from)
                assert(projectile_row_candidate_next(&q)==i);
        assert(projectile_row_candidate_next(&q)==-1);
    }
    puts("T21 candidate index: PASS");
    return 0;
}
