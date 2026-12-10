#ifndef BOSS_PROJECTILE_POLICY_H
#define BOSS_PROJECTILE_POLICY_H

enum { BOSS_BALL_FIRE = 1, BOSS_BALL_ICE = 2 };
#define BOSS_BALL_FORM_SEC (16.0f / 12.0f)
#define BOSS_HEAD_ATTACK_SHIFT_W 65.0f
/* Mouth center in HeadAttack4 at the spit frame, relative to the mech anchor. */
#define BOSS_HEAD_ATTACK_MOUTH_W (-120.0f)

static inline int boss_ball_counter_matches(int ball, int ball_row, int counter, int row) {
    return ball == counter && (row < 0 || ball_row == row);
}

static inline float boss_ball_roll_angle(float old_x, float new_x, float radius) {
    return radius > 0.0f ? (new_x - old_x) / radius : 0.0f;
}

/* Edgar II's projectile moves left and collides with every crossed cell. */
static inline int boss_fireball_crosses(float old_x,float new_x,float center,float reach) {
    return center+reach>=new_x && center-reach<=old_x;
}
static inline int boss_fireball_blocks(float health,float shield) {
    return health+(shield>0.0f?shield:0.0f)>=2000.0f;
}
#endif
