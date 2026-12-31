/* v158：被魅惑巨人抛出的小鬼必须继承母体阵营。
 *
 * 真编译 native/src/battle/battle_damage.c，验证半血阈值把母体 z->hypno
 * 交给 effects->spawn_imp 的第三参数；桩再按 battle.c::damage_spawn_imp
 * -> spawn_zombie_ex 的落地语义生成小鬼，断言阵营一致。
 *
 * 对照实验：用 -DPROBE_OLD_SIGNATURE + 改前源码编译，桩只有两参数
 * （等价于旧版 battle.c 直接 spawn_zombie() 不翻阵营），case 1 应断言失败。
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle_damage.h"
#include "battle_common.h"
#include "audio_sfx.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"

/* ---- 坐标与平台桩 ---------------------------------------------------- */
float GRID_X = 260.0f, CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f;
float CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;
void audio_sfx_play(const char *name) { (void)name; }
void audio_sfx_play_names(const char *const *names, int count) { (void)names; (void)count; }
int zombie_sprite_has_balloon_flight(int type) { (void)type; return 0; }
float zombie_sprite_balloon_pop_sec(int type) { (void)type; return 0.0f; }
int zombie_sprite_anim(int type, int st, int var, int *f, float *fps) {
    (void)type; (void)st; (void)var; *f = 0; *fps = 12.0f; return 0;
}
int zombie_sprite_native_death_anim(int type, int var, int *f, float *fps) {
    (void)type; (void)var; *f = 0; *fps = 12.0f; return 0;
}

/* ---- effects 桩 ------------------------------------------------------ */
static int g_spawn_calls, g_spawn_hypno, g_spawn_row;
static float g_spawn_x;
static int g_parts;
static Zombie g_imp;

static void throw_part(Zombie *z, int which) { (void)z; (void)which; g_parts++; }
static int death_clip(int type, int var, int *f, float *fps) {
    (void)type; (void)var; *f = 0; *fps = 12.0f; return 0;
}

/* 忠实复刻 battle.c::damage_spawn_imp -> spawn_zombie_ex 的落地效果：
 * 新槽 zero-init，hypno 非 0 时走 zombie_hypnotize()（battle_common.h 真实现）。 */
static void land_imp(int row, float x, int hypno) {
    memset(&g_imp, 0, sizeof g_imp);
    g_imp.used = 1;
    g_imp.row = row;
    g_imp.x = x;
    if (hypno) zombie_hypnotize(&g_imp);
}

#ifdef PROBE_OLD_SIGNATURE
/* 改前链路：spawn_imp(row, x) -> spawn_zombie()，不带阵营。 */
static void spawn_imp(int row, float x) {
    g_spawn_calls++; g_spawn_hypno = 0; g_spawn_row = row; g_spawn_x = x;
    land_imp(row, x, 0);
}
#else
static void spawn_imp(int row, float x, int hypno) {
    g_spawn_calls++; g_spawn_hypno = hypno; g_spawn_row = row; g_spawn_x = x;
    land_imp(row, x, hypno);
}
#endif

static const BattleDamageEffects effects = { throw_part, death_clip, spawn_imp };

static BattleDamageRules rules(void) {
    const TowerDefenseZombieDef *d = td_zombie_find("ZombieGargantuar");
    const TowerDefenseZombieDef *n = td_zombie_find("ZombieNormal");
    return (BattleDamageRules){ d ? d->hp : 3000.0f, S(n->speed) };
}

static Zombie garg(int hypno, float cells) {
    Zombie z;
    memset(&z, 0, sizeof z);
    z.used = 1;
    z.type = (int)(td_zombie_find("ZombieGargantuar") - TD_ZOMBIE_DEFS);
    z.hp = z.max_hp = rules().body_hp;
    z.x = W2SX(GRID_X + cells * CELL_W);
    z.row = 2;
    z.zbh = TD_ZBF_IMPTHROW;
    z.hypno = hypno;
    return z;
}

static void reset(void) {
    g_spawn_calls = g_spawn_hypno = g_spawn_row = 0;
    g_spawn_x = 0.0f; g_parts = 0;
    memset(&g_imp, 0, sizeof g_imp);
}

int main(void) {
    BattleDamageRules r = rules();

    /* case 1：友方（被魅惑）巨人半血 -> 小鬼也是友方。
     * 这是本 bug 的核心判据：旧版不传阵营，小鬼 hypno=0 反过来打自家植物。 */
    reset();
    Zombie ally = garg(1, 7.0f);
    battle_damage_normal(&ally, r.body_hp * 0.5f, r, &effects);
    assert(g_spawn_calls == 1);
    assert(ally.imp_thrown);
    assert(g_spawn_row == 2);
    assert(g_spawn_hypno == 1 && "母体阵营没有传给 spawn_imp");
    assert(g_imp.hypno == 1 && zombie_is_ally(&g_imp) && "友方巨人抛出了敌方小鬼");

    /* case 2：普通敌方巨人 -> 小鬼仍是敌方，不能把阵营写反。 */
    reset();
    Zombie foe = garg(0, 7.0f);
    battle_damage_normal(&foe, r.body_hp * 0.5f, r, &effects);
    assert(g_spawn_calls == 1);
    assert(g_spawn_hypno == 0);
    assert(g_imp.hypno == 0 && !zombie_is_ally(&g_imp));

    /* case 3：只抛一次；第二次受伤不能再生成（含不同阵营也不覆盖）。 */
    reset();
    ally = garg(1, 7.0f);
    battle_damage_normal(&ally, r.body_hp * 0.5f, r, &effects);
    battle_damage_normal(&ally, 1.0f, r, &effects);
    assert(g_spawn_calls == 1);

    /* case 4：走到房子跟前（x 不够远）不抛，阵营也无从谈起。 */
    reset();
    ally = garg(1, 3.0f);
    battle_damage_normal(&ally, r.body_hp * 0.5f, r, &effects);
    assert(g_spawn_calls == 0 && !ally.imp_thrown);

    /* case 5：灰烬/爆炸伤害走同一条 damage_common，也必须继承。 */
    reset();
    ally = garg(1, 7.0f);
    battle_damage_ash(&ally, r.body_hp * 0.5f, r, &effects);
    assert(g_spawn_calls == 1);
    assert(g_spawn_hypno == 1 && g_imp.hypno == 1);

    /* case 6：一击致死也先抛（顺序未变），且阵营照样继承。 */
    reset();
    ally = garg(1, 7.0f);
    battle_damage_normal(&ally, r.body_hp * 2.0f, r, &effects);
    assert(g_spawn_calls == 1 && ally.dying);
    assert(g_spawn_hypno == 1 && g_imp.hypno == 1);

    /* case 7：落点在巨人前方一格，位置语义不受本次改动影响。 */
    reset();
    ally = garg(1, 7.0f);
    float expect_x = ally.x - S(CELL_W);
    battle_damage_normal(&ally, r.body_hp * 0.5f, r, &effects);
    assert(g_spawn_x > expect_x - 0.01f && g_spawn_x < expect_x + 0.01f);

    puts("PASS v158 imp camp: ally->ally, foe->foe, once, x-gate, ash, lethal, landing x");
    return 0;
}
