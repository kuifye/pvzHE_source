#!/usr/bin/env python3
"""Compile and exercise the *actual* zombie visual decision function bodies.

The probe replaces only heavyweight Vita/game headers with minimal type and
animation stubs. Behavior and animation-time source is read verbatim from the
production .c at test time. This is not a VitaSDK build or a full game test.
"""
from pathlib import Path
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
DECISION = ROOT / "native/src/battle/zombie_visual_decision.c"
ANIM_H = ROOT / "native/src/animation/zombie_sprite.h"

def main() -> None:
    production = DECISION.read_text(encoding="utf-8")
    production = re.sub(r"^#include\s+.*$", "", production, flags=re.M)
    constants = dict(re.findall(r"^#define\s+(ZS_[A-Z0-9_]+)\s+(\d+)\b",
                                ANIM_H.read_text(encoding="utf-8"), re.M))
    required = set(re.findall(r"\bZS_[A-Z0-9_]+\b", production))
    if required - constants.keys():
        raise AssertionError(f"unknown animation constants: {sorted(required - constants.keys())}")
    defines = "\n".join(f"#define {key} {value}" for key, value in sorted(constants.items()))
    mocks = r"""
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define TD_ZBF_BUNGEE (1u << 0)
#define TD_ZBF_DIGGER (1u << 1)
#define TD_ZBF_POLE   (1u << 2)
#define TD_ZBF_POGO   (1u << 3)
#define GARLIC_PHASE_REACTION 1
#define GARLIC_PHASE_GROSSOUT 2
#define GARLIC_PHASE_CHANGE 3
#define GARLIC_BITE_SEC 0.2f
#define ZVIS_GROSSOUT 1u
#define NECRO_CAST_SEC (25.0f/12.0f/1.5f)
#define ZOMBIE_BALLOON_POP_SEC (28.0f/24.0f)
typedef struct { int phase; float t; } GarlicState;
typedef struct {
 int type, zbh, squashed, ash_die, dying, arm_off;
 int bungi_state, in_pool, eating, vehicle_firing, vehicle_wait, throwing;
 int dolphin, air, gasp_play, dig, attacking, dancer_dancing;
 int dance_state, pole_done, pole_state, pogo, paper_angry;
 float bungi_t, dolphin_eat_t, dolphin_in_t, dolphin_jt, throw_t;
 float necro_cast_t, balloon_pop_t, dig_t, rise_t, dance_t;
 float pole_jt, anim, die_t, die_scale, vehicle_t, gasp_t, garlic_unused, freeze;
 float pea_atk_t;
 double atk_t;
 GarlicState garlic;
} Zombie;
typedef struct { const char *name; } MockDef;
static const MockDef names[] = {
 {"ZombieNormal"}, {"ZombieBackup"}, {"ZombieDisco"},
 {"ZombieImpSkeleton"}, {"ZombieDolphin"}, {"ZombieSnorkel"},
 {"ZombieGargantuar"}, {"ZombieBalloon"}, {"ZombieNecromancer"}
};
static const MockDef *zdef(const Zombie *z) {
 assert(z->type >= 0 && z->type < (int)(sizeof(names)/sizeof(names[0])));
 return &names[z->type];
}
static int garlic_biting(const GarlicState *g) {
 return g && g->phase == GARLIC_PHASE_REACTION && g->t < GARLIC_BITE_SEC;
}
static int garlic_active(const GarlicState *g) { return g && g->phase != 0; }
static int zombie_is_snorkel(const Zombie *z) { return z->type == 5; }
static float zombie_pogo_period(const Zombie *z) { (void)z; return 1.0f; }
static float zombie_sprite_snorkel_rise_sec(int type) { (void)type; return 1.2f; }
static float zombie_sprite_dolphin_sec(int type, int state) {
 (void)type; (void)state; return 1.0f;
}
static float zombie_sprite_balloon_pop_sec(int type) { (void)type; return 1.5f; }
static int zombie_sprite_garg_throw_info(int type, int *frames, float *fps, int *event) {
 (void)frames; (void)fps; (void)event; return type == 6;
}
static int zombie_sprite_has_dolphin_clips(int type) { return type == 4; }
static int zombie_sprite_has_balloon_flight(int type) { return type == 7; }
static int zombie_sprite_has_swan_flight(int type) { (void)type; return 0; }
static int zombie_sprite_has_pea_clips(int type) { (void)type; return 0; }
static float zombie_sprite_pea_attack_sec(int type) { (void)type; return 0.0f; }
/* Match the production action module's presentation hint contract. The
 * gameplay transition kernel itself is separately compiled and tested by
 * check_zombie_special_action.sh, not reimplemented in this visual fixture. */
typedef enum {
 ZSPECIAL_VISUAL_NONE = 0,
 ZSPECIAL_VISUAL_GARG_FIRE,
 ZSPECIAL_VISUAL_NECRO_CAST
} ZombieSpecialVisual;
static ZombieSpecialVisual zombie_special_visual(const Zombie *z) {
 if (!z || z->dying || z->ash_die || z->squashed)
  return ZSPECIAL_VISUAL_NONE;
 if (z->throwing) return ZSPECIAL_VISUAL_GARG_FIRE;
 if (z->necro_cast_t > 0.0f) return ZSPECIAL_VISUAL_NECRO_CAST;
 return ZSPECIAL_VISUAL_NONE;
}
typedef struct {
 int animation;
 float animation_time;
 unsigned int local_visual_flags;
} ZombieVisualDecision;
"""
    tests = r"""
static void close_time(float actual,float expected) {
 if (fabsf(actual-expected)>0.002f) {
  fprintf(stderr,"time actual=%f expected=%f\n",(double)actual,(double)expected);
  assert(0);
 }
}
int main(void) {
 Zombie z={0};
 z.anim=1.75f;
 ZombieVisualDecision d=zombie_visual_decide(&z);
 assert(d.animation==ZS_WALK);close_time(d.animation_time,1.75f);
 assert(d.local_visual_flags==0u);
 z.eating=1;d=zombie_visual_decide(&z);assert(d.animation==ZS_EAT);
 z.paper_angry=1;d=zombie_visual_decide(&z);assert(d.animation==ZS_ANGEREAT);
 z.paper_angry=0;z.eating=0;
 z.throwing=1;z.type=6;z.throw_t=0.8f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_GARG_THROW);
 close_time(d.animation_time,0.8f);
 /* Freeze is a gameplay time hold; the presentation keeps the Fire pose and
  * the same elapsed time without looking at PNG page residency. */
 z.freeze=3.0f;d=zombie_visual_decide(&z);
 assert(d.animation==ZS_GARG_THROW);close_time(d.animation_time,.8f);
 z.freeze=0.0f;
 /* Garlic reaction now visually interrupts Fire, while the original Fire
  * clock remains available for the subsequent resume. */
 z.garlic.phase=GARLIC_PHASE_GROSSOUT;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_WALK);
 assert(d.local_visual_flags==ZVIS_GROSSOUT);
 z.garlic.phase=GARLIC_PHASE_REACTION;z.garlic.t=.1f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_EAT);
 z.garlic.phase=0;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_GARG_THROW);
 close_time(d.animation_time,.8f);
 z.dying=1;z.die_t=.4f;z.die_scale=1.5f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_DEATH);
 close_time(d.animation_time,.6f);
 /* Stale attack flags cannot restart the death clip on the attack clock. */
 z.attacking=1;z.atk_t=7.0;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_DEATH);
 close_time(d.animation_time,.6f);
 z.attacking=0;
 z.arm_off=1;d=zombie_visual_decide(&z);assert(d.animation==ZS_DEATH_NOARM);
 z.ash_die=1;d=zombie_visual_decide(&z);assert(d.animation==ZS_WALK);
 z.ash_die=0;z.squashed=1;d=zombie_visual_decide(&z);
 assert(d.animation==ZS_WALK);close_time(d.animation_time,0.0f);
 z.squashed=0;z.dying=0;z.throwing=0;z.arm_off=0;
 z.type=0;z.zbh=TD_ZBF_BUNGEE;z.bungi_state=2;z.bungi_t=.2f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_BUNGI_GRAB);
 close_time(d.animation_time,.4f);
 z.zbh=TD_ZBF_DIGGER;z.bungi_state=0;z.dig=2;z.dig_t=.4f;
 z.attacking=1;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_DIGGER_DRILL);
 close_time(d.animation_time,.8f);
 z.dig_t=1.0f;d=zombie_visual_decide(&z);assert(d.animation==ZS_DIGGER_LAND);
 close_time(d.animation_time,.25f);
 z.dig_t=3.0f;d=zombie_visual_decide(&z);assert(d.animation==ZS_DIGGER_DIZZY);
 close_time(d.animation_time,1.0f);
 z.zbh=0;z.attacking=0;z.dig=0;
 z.garlic.phase=GARLIC_PHASE_REACTION;z.garlic.t=.1f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_EAT);close_time(d.animation_time,.5f);
 z.garlic.phase=GARLIC_PHASE_GROSSOUT;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_WALK);
 assert(d.local_visual_flags==ZVIS_GROSSOUT);
 z.garlic.phase=0;z.type=3;z.eating=1;z.anim=.7f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_EAT);
 close_time(d.animation_time,1.4f); /* skeleton Eat is twice speed */
 z.eating=0;z.type=7;z.air=1;z.balloon_pop_t=.3f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_BALLOON_POP);
 close_time(d.animation_time,1.2f);
 z.air=0;z.balloon_pop_t=0;z.type=8;z.necro_cast_t=.5f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_NECRO_SPAWN);
 assert(ZS_NECRO_SPAWN != ZS_DOLPHIN_JUMP_IN);
 close_time(d.animation_time, NECRO_CAST_SEC-.5f);
 z.freeze=2.0f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_NECRO_SPAWN);
 close_time(d.animation_time,NECRO_CAST_SEC-.5f);
 z.freeze=0.0f;z.garlic.phase=GARLIC_PHASE_GROSSOUT;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_WALK);
 z.garlic.phase=0;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_NECRO_SPAWN);
 close_time(d.animation_time,NECRO_CAST_SEC-.5f);
 z.dying=1;z.die_t=.33f;z.die_scale=1.0f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_DEATH);
 close_time(d.animation_time,.33f);
 z.dying=0;
 z.type=4;z.necro_cast_t=0;z.in_pool=1;z.dolphin_in_t=.2f;
 d=zombie_visual_decide(&z);assert(d.animation==ZS_DOLPHIN_JUMP_IN);
 close_time(d.animation_time,.6f);
 puts("zombie visual decision probe PASS");
 return 0;
}
"""
    with tempfile.TemporaryDirectory(prefix="pvzh_zombie_decision_") as tmp:
        c_path = Path(tmp) / "probe.c"
        exe_path = Path(tmp) / "probe"
        c_path.write_text(mocks + "\n" + defines + "\n" + production +
                          "\n" + tests, encoding="utf-8")
        cmd = [os.environ.get("CC", "cc"), "-std=c11", "-O2",
               "-Wall", "-Wextra", "-Werror", str(c_path), "-lm", "-o", str(exe_path)]
        subprocess.run(cmd, check=True)
        subprocess.run([str(exe_path)], check=True)

if __name__ == "__main__":
    main()
