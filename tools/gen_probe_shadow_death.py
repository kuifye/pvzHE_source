# -*- coding: utf-8 -*-
"""生成影子僵尸亡语 C 探针：从真实源码抠出两个函数体编译运行。"""
import io, os, re

ROOT = os.path.dirname(os.path.abspath(__file__))
WORK = os.path.dirname(ROOT)          # work_shadow/
B = os.path.join(WORK, 'native', 'src', 'battle')

def read(p):
    return io.open(p, encoding='utf-8', newline='').read()

def extract(src, signature):
    start = src.find(signature)
    assert start >= 0, 'not found: ' + signature
    brace = src.find('{', start)
    assert brace >= 0
    depth = 0
    for i in range(brace, len(src)):
        if src[i] == '{':
            depth += 1
        elif src[i] == '}':
            depth -= 1
            if depth == 0:
                return src[start:i+1]
    raise SystemExit('unbalanced braces: ' + signature)

death_fn = extract(read(os.path.join(B, 'battle_damage.c')),
                   'void battle_damage_start_death(Zombie *z, const BattleDamageEffects *effects)')
spawn_fn = extract(read(os.path.join(B, 'battle.c')),
                   'static void zombie_on_death(Zombie *z)')

# 探针里不需要 CRLF，统一 LF
death_fn = death_fn.replace('\r\n', '\n')
spawn_fn = spawn_fn.replace('\r\n', '\n')

TEMPLATE = r'''/* 影子僵尸亡语探针：编译运行真实函数体（不是复刻实现）。
 * 生成脚本：tools/gen_probe_shadow_death.py（本文件由它产出，勿手改）。 */
#include <stdio.h>
#include <string.h>
#include <math.h>

typedef struct { const char *name; } ZDef;
static const ZDef TD_ZOMBIE_DEFS[] = {
    {"ZombieNormal"}, {"ZombieShadow"}, {"ZombieShadowBlack"},
    {"ZombieShadowCone"}, {"ZombieShadowBucket"},
    {"ZombieShadowBlackHelmet"}, {"ZombieShadowBlackBucket"},
    {"ZombieNormalCone"}, {"ZombieFootball"},
};
#define TD_ZOMBIE_DEF_COUNT ((int)(sizeof(TD_ZOMBIE_DEFS)/sizeof(TD_ZOMBIE_DEFS[0])))

typedef struct {
    int used, dying, arm_off, type, zvar, eating, smash_timer, attacking, atk_started;
    float die_t, die_scale, die_dur, hp, armor_hp, x, atk_t;
    int row, hypno;
} Zombie;
#define zdef(z) (&TD_ZOMBIE_DEFS[(z)->type])

enum { BATTLE_DAMAGE_PART_HEAD = 0, BATTLE_DAMAGE_PART_ARM = 1 };
typedef struct {
    void (*throw_part)(Zombie *, int which);
    int (*death_clip)(int type, int variant, int *frames, float *fps);
    void (*spawn_imp)(int row, float x, int hypno);
    void (*on_death)(Zombie *z);
} BattleDamageEffects;

/* ---- 桩 ------------------------------------------------------------------ */
static int g_parts, g_on_death, g_clip_frames, g_clip_fps_x10;
static int g_spawn_n, g_spawn_type, g_spawn_row, g_spawn_hypno;
static float g_spawn_x;
static const int SHADOW_BLACK_TYPE = 2;
#define S(v) (v)
#define CELL_W 80.0f

static void stub_throw_part(Zombie *z, int which) { (void)z; (void)which; g_parts++; }
static int stub_death_clip(int type, int var, int *fr, float *fps) {
    (void)type; (void)var;
    if (g_clip_frames <= 0) return 0;
    *fr = g_clip_frames; *fps = g_clip_fps_x10 / 10.0f; return 1;
}
static void stub_spawn_imp(int row, float x, int hypno) {
    (void)row; (void)x; (void)hypno;
}
static int stub_ztype(const char *name) {
    for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
        if (!strcmp(TD_ZOMBIE_DEFS[i].name, name)) return i;
    return -1;
}
static void stub_spawn_ex(int type, int row, float x, int hypno) {
    g_spawn_n++; g_spawn_type = type; g_spawn_row = row;
    g_spawn_x = x; g_spawn_hypno = hypno;
}
#define ztype_by_name(n) stub_ztype(n)
#define spawn_zombie_ex(t,r,x,h) stub_spawn_ex(t,r,x,h)

static void real_on_death(Zombie *z);

static const BattleDamageEffects EFFECTS = {
    stub_throw_part, stub_death_clip, stub_spawn_imp, real_on_death
};

/* ---- 真实函数体 ---------------------------------------------------------- */
__DEATH_FN__

__SPAWN_FN__

/* 让 EFFECTS.on_death 指向真实 zombie_on_death（前向声明桥接）。 */
static void real_on_death(Zombie *z) { zombie_on_death(z); }

/* ---- 断言 ---------------------------------------------------------------- */
static int g_total, g_fail;
static void ck(int cond, const char *msg) {
    g_total++;
    if (!cond) { g_fail++; printf("FAIL: %s\n", msg); }
}
static void reset_stubs(void) {
    g_parts = g_on_death = 0; g_spawn_n = 0;
    g_spawn_type = -1; g_spawn_row = -1; g_spawn_hypno = -1; g_spawn_x = -1.0f;
    g_clip_frames = 0; g_clip_fps_x10 = 120;
}
static Zombie mk(int type, int row, float x, int hypno) {
    Zombie z; memset(&z, 0, sizeof z);
    z.used = 1; z.type = type; z.row = row; z.x = x; z.hypno = hypno;
    z.hp = 100.0f;
    return z;
}

int main(void) {
    /* A. 死亡幂等：dying 0->1 只触发一次回调；二次调用不再触发。 */
    for (int clip = 0; clip < 2; clip++) {
        reset_stubs();
        g_clip_frames = clip ? 33 : 0;
        Zombie z = mk(1, 3, 500.0f, 0);
        battle_damage_start_death(&z, &EFFECTS);
        ck(g_spawn_n == 1, "A shadow death must spawn exactly one entity");
        ck(z.dying == 1, "A death sets dying");
        ck(z.eating == 0 && z.attacking == 0, "A death clears attack state");
        ck(g_parts >= 2, "A death throws head + arm");
        ck(clip ? (fabsf(z.die_dur - 33.0f/12.0f) < 1e-4f)
                : (fabsf(z.die_dur - 0.25f) < 1e-4f), "A death clip duration");
        int n = g_spawn_n;
        battle_damage_start_death(&z, &EFFECTS);
        ck(g_spawn_n == n, "A second start_death is a no-op (idempotent)");
    }

    /* B. 本体三种变体都召唤；位置在前方一格；类型 = ZombieShadowBlack。 */
    const int bodies[] = {1 /*ZombieShadow*/, 3 /*Cone*/, 4 /*Bucket*/};
    for (unsigned i = 0; i < sizeof(bodies)/sizeof(bodies[0]); i++) {
        for (int hyp = 0; hyp < 2; hyp++) {
            reset_stubs();
            Zombie z = mk(bodies[i], 4, 500.0f, hyp);
            zombie_on_death(&z);
            ck(g_spawn_n == 1, "B body variant spawns one shadow");
            ck(g_spawn_type == SHADOW_BLACK_TYPE, "B spawned type is ZombieShadowBlack");
            ck(g_spawn_row == 4, "B shadow inherits row");
            ck(fabsf(g_spawn_x - (500.0f - CELL_W)) < 1e-4f, "B shadow spawns one cell ahead");
            ck(g_spawn_hypno == hyp, "B shadow inherits camp (hypno)");
        }
    }

    /* C. 影子自身不再召唤（防无限再生），含所有 Black* 变体名字。 */
    const int blacks[] = {2, 5, 6};
    for (unsigned i = 0; i < sizeof(blacks)/sizeof(blacks[0]); i++) {
        reset_stubs();
        Zombie z = mk(blacks[i], 2, 400.0f, 0);
        zombie_on_death(&z);
        ck(g_spawn_n == 0, "C shadow must NOT re-spawn a shadow");
    }

    /* D. 其它僵尸死亡不召唤影子。 */
    const int others[] = {0, 7, 8};
    for (unsigned i = 0; i < sizeof(others)/sizeof(others[0]); i++) {
        reset_stubs();
        Zombie z = mk(others[i], 1, 300.0f, 0);
        battle_damage_start_death(&z, &EFFECTS);
        ck(g_spawn_n == 0, "D unrelated zombie must not spawn shadow");
    }

    /* E. 链路模拟：本体死 -> 生成影子 -> 影子死 -> 数量不再增加。 */
    reset_stubs();
    Zombie body = mk(1, 2, 600.0f, 1);
    battle_damage_start_death(&body, &EFFECTS);
    ck(g_spawn_n == 1, "E chain: body spawns one");
    Zombie shadow = mk(SHADOW_BLACK_TYPE, g_spawn_row, g_spawn_x, g_spawn_hypno);
    battle_damage_start_death(&shadow, &EFFECTS);
    ck(g_spawn_n == 1, "E chain: shadow death terminates the chain");

    /* F. NULL 回调不崩（防御性）。 */
    reset_stubs();
    const BattleDamageEffects no_cb = {stub_throw_part, stub_death_clip, stub_spawn_imp, NULL};
    Zombie z = mk(1, 0, 200.0f, 0);
    battle_damage_start_death(&z, &no_cb);
    ck(g_spawn_n == 0, "F NULL on_death is tolerated");
    ck(z.dying == 1, "F death still proceeds without callback");

    printf("TOTAL=%d FAIL=%d\n", g_total, g_fail);
    return g_fail ? 1 : 0;
}
'''

out = TEMPLATE.replace('__DEATH_FN__', death_fn).replace('__SPAWN_FN__', spawn_fn)
p = os.path.join(WORK, 'probe_shadow_death.c')
io.open(p, 'w', encoding='utf-8', newline='\n').write(out)
print('generated', p, len(out), 'bytes')
print('death_fn lines', death_fn.count('\n'), 'spawn_fn lines', spawn_fn.count('\n'))
