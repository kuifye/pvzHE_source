#include <assert.h>
#include "boss_projectile_policy.h"
#include "boss_classic.h"

int main(void) {
    assert(boss_ball_roll_angle(200.0f, 164.0f, 36.0f) == -1.0f);
    assert(boss_ball_roll_angle(164.0f, 200.0f, 36.0f) == 1.0f);
    assert(boss_ball_roll_angle(164.0f, 164.0f, 36.0f) == 0.0f);
    assert(boss_ball_roll_angle(164.0f, 100.0f, 0.0f) == 0.0f);
    assert(boss_fireball_crosses(400.0f,100.0f,250.0f,40.0f));
    assert(!boss_fireball_crosses(400.0f,300.0f,200.0f,40.0f));
    assert(boss_fireball_crosses(400.0f,300.0f,260.0f,40.0f));
    assert(!boss_fireball_blocks(1999.0f,0.0f));
    assert(boss_fireball_blocks(2000.0f,0.0f));
    assert(boss_fireball_blocks(1600.0f,400.0f));
    assert(!boss_fireball_blocks(1999.0f,-1.0f));
    assert(boss_ball_counter_matches(BOSS_BALL_FIRE, 4, BOSS_BALL_FIRE, -1));
    assert(!boss_ball_counter_matches(BOSS_BALL_ICE, 4, BOSS_BALL_FIRE, -1));
    assert(boss_ball_counter_matches(BOSS_BALL_ICE, 2, BOSS_BALL_ICE, 2));
    assert(!boss_ball_counter_matches(BOSS_BALL_ICE, 3, BOSS_BALL_ICE, 2));
    assert(!boss_ball_counter_matches(BOSS_BALL_FIRE, 2, BOSS_BALL_ICE, 2));
    assert(!boss_classic_vulnerable(BOSS_CLASSIC_ENTER, 0.0f));
    assert(!boss_classic_vulnerable(BOSS_CLASSIC_SPAWN, 0.0f));
    assert(boss_classic_vulnerable(BOSS_CLASSIC_HEAD_IDLE, 0.0f));
    assert(boss_classic_vulnerable(BOSS_CLASSIC_HEAD_ATTACK, 0.0f));
    assert(boss_classic_vulnerable(BOSS_CLASSIC_DAVE_DOOM_IDLE, 0.0f));
    assert(boss_classic_vulnerable(BOSS_CLASSIC_HEAD_EXIT, 0.0f));
    assert(boss_classic_vulnerable(BOSS_CLASSIC_HEAD_EXIT, 0.5f));
    assert(!boss_classic_vulnerable(BOSS_CLASSIC_HEAD_EXIT, BOSS_HEAD_EXIT_EXPOSED_SEC));
    assert(!boss_classic_vulnerable(BOSS_CLASSIC_HEAD_EXIT, BOSS_HEAD_EXIT_SEC));
    return 0;
}
