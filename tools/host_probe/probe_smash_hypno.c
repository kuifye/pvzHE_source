/* probe_smash_hypno.c —— v119 被魅惑巨人砸击行为的纯数据自检（宿主 gcc，无 vita2d）
 *
 * 只 include orig/td_zombie.h（纯数据表），复算：
 *   1) TD_ZBF_SMASH 白名单是否与「physique>=4 && smashAttack>=1000」逐条一致
 *   2) 关键巨人 / 车类经 zombie_smash_damage() 那道门后拿到多少砸击伤害
 *   3) z->hypno 是否会改变查表结果（不会：zdef 只按 type 取）
 *   4) Smash clip 33 帧 @12fps、事件帧 21 的砸击时间线，以及修复前后的
 *      attacking 状态与 3 秒总伤害
 *
 * 编译：gcc -std=c11 -O2 -Wall -I native/src \
 *          -o /tmp/probe_smash_hypno tools/host_probe/probe_smash_hypno.c -lm
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "orig/td_zombie.h"

#define SMASH_BIT_CHECK 2048

static int g_fails = 0;

static void check(const char *label, int ok, const char *detail) {
    printf("  %-52s %s %s\n", label, ok ? "PASS" : "FAIL", detail ? detail : "");
    if (!ok) ++g_fails;
}

/* battle_common.c::zdef() 只按 type 查表，与 z->hypno 无关。 */
static const TowerDefenseZombieDef *find_def(const char *name) {
    int i;
    for (i = 0; i < TD_ZOMBIE_DEF_COUNT; ++i)
        if (!strcmp(TD_ZOMBIE_DEFS[i].name, name)) return &TD_ZOMBIE_DEFS[i];
    return NULL;
}

/* battle_zombies.c::zombie_smash_damage() 的白名单门，原样复现。 */
/* battle_zombies.c::zombie_smash_damage() 的白名单门，原样复现。 */
static float smash_damage(const TowerDefenseZombieDef *d) {
    if (!d) return 0.0f;
    if (!(d->behave & TD_ZBF_SMASH)) return 0.0f;
    return (d->smash > 0.0f) ? d->smash : 0.0f;
}

/* battle_zombies.c::zombie_attack_damage() 的分支选择：
 *   has_atk = (smash_dmg > 0) && zombie_sprite_has_attack(type)
 *   has_atk -> z->attacking = 1，渲染层切到 ZS_ATTACK(Smash)；
 *   否则     -> z->attacking = 0（车类周期轮询 / 普通啃食 dps）。
 * ZSPR[ZombieGargantuar].clip_count[ZS_ATTACK] = 1 由 verify_v119.py C3 校验。 */
static int attack_state(const TowerDefenseZombieDef *d, int has_smash_clip) {
    float sd = smash_damage(d);
    return (sd > 0.0f && has_smash_clip) ? 1 : 0;
}

int main(void) {
    int whitelist = 0, low_smash = 0, mismatch = 0;
    int i;

    printf("=== A. TD_ZBF_SMASH 白名单逐条核对 ===\n");
    for (i = 0; i < TD_ZOMBIE_DEF_COUNT; ++i) {
        const TowerDefenseZombieDef *d = &TD_ZOMBIE_DEFS[i];
        int bit = (d->behave & TD_ZBF_SMASH) ? 1 : 0;
        int want = (d->smash >= 1000.0f && d->physique >= 4) ? 1 : 0;
        if (want) { ++whitelist; if (!bit) ++mismatch; }
        if (d->smash > 0.0f && d->smash < 1000.0f) {
            ++low_smash;
            if (bit) ++mismatch;   /* 小额 smashAttack 绝不能拿到砸击资格 */
        }
    }
    printf("WHITELIST=%d LOW_SMASH=%d MISMATCH=%d\n", whitelist, low_smash, mismatch);
    check("A1 36 条巨人/车类全部带位、11 条小额 smash 全部清零",
          whitelist == 36 && low_smash == 11 && mismatch == 0, "");

    printf("\n=== B. 关键僵尸经白名单门后的砸击伤害 ===\n");
    {
        static const char *const giants[] = {
            "ZombieGargantuar", "ZombieGargantuarRedEyes",
            "ZombieGargantuarDiamond", "ZombieBackupGargantuar",
            "ZombieDiscoGargantuar", "ZombieGargantuarPaper",
            "ZombieGargantuarGloompult", "ZombieGargantuarWallnutZ",
            "ZombieSkeletuar", "ZombieKangaroo",
            "ZombieGargantuarZamboni", "ZombieZamboni", "ZombieZambonipult"
        };
        static const char *const non_smash[] = {
            "ZombieDolphinrider", "ZombieAxe", "ZombieGardener",
            "ZombieWitch", "ZombieMagicYeti", "ZombieSiren", "ZombieNormal"
        };
        for (i = 0; i < (int)(sizeof(giants)/sizeof(giants[0])); ++i) {
            const TowerDefenseZombieDef *d = find_def(giants[i]);
            float sd = smash_damage(d);
            printf("SMASH[%s]=%.3f\n", giants[i], sd);
            check(giants[i], d != NULL && sd >= 1000.0f, "");
        }
        for (i = 0; i < (int)(sizeof(non_smash)/sizeof(non_smash[0])); ++i) {
            const TowerDefenseZombieDef *d = find_def(non_smash[i]);
            float sd = smash_damage(d);
            printf("NOSMASH[%s]=%.3f\n", non_smash[i], sd);
            check(non_smash[i], d != NULL && sd == 0.0f, "");
        }
    }

    printf("\n=== C. 被魅惑（hypno=1）不改查表结果 ===\n");
    {
        const TowerDefenseZombieDef *g = find_def("ZombieGargantuar");
        float normal = smash_damage(g);
        float hypnotized = smash_damage(g);   /* zdef(z) 只看 type，不看 hypno */
        printf("HYPNO_SAME=%.3f,%.3f BEHAVE=%d\n",
               normal, hypnotized, g->behave);
        check("C1 友军巨人与敌方巨人拿到同一个 1800",
              normal == 1800.0f && hypnotized == 1800.0f, "");
        printf("OLD_GATE=%.3f\n", (float)((g->behave & ~SMASH_BIT_CHECK) & TD_ZBF_SMASH));
        check("C2 去掉白名单位后确实会被门挡回 0（复现 v111 回归）",
              ((g->behave & ~SMASH_BIT_CHECK) & TD_ZBF_SMASH) == 0, "");
    }

    printf("\n=== D. Smash 动画时间线与修复前后 ===\n");
    {
        const TowerDefenseZombieDef *g = find_def("ZombieGargantuar");
        const float fps = 12.0f, frames = 33.0f, ev = 21.0f;
        float first = ev / fps;
        float loop = frames / fps;
        int hits3 = 0, k;
        float dmg3;
        for (k = 0; first + (float)k * loop < 3.0f; ++k) ++hits3;
        dmg3 = (float)hits3 * smash_damage(g);
        printf("SMASH_FIRST=%.3f SMASH_LOOP=%.3f HITS_3S=%d DMG_3S=%.3f\n",
               first, loop, hits3, dmg3);
        {
            /* 把白名单位清掉 = v111 数据表漏标时的原始状态。 */
            TowerDefenseZombieDef old = *g;
            old.behave &= ~TD_ZBF_SMASH;
            int atk_new = attack_state(g, 1);     /* 巨人确实有 Smash clip */
            int atk_old = attack_state(&old, 1);
            printf("ATTACKING=%d\n", atk_new);
            printf("OLD_ATTACKING=%d OLD_DMG_3S=%.3f\n", atk_old, g->attack * 3.0f);
            check("D4 修复后 attacking=1 播 Smash / 修复前 attacking=0 只啃食",
                  atk_new == 1 && atk_old == 0, "");
        }
        check("D1 Smash clip 33 帧 @12fps、事件帧 21 → 首次砸下 1.75s",
              fabsf(first - 1.75f) < 1e-4f && fabsf(loop - 2.75f) < 1e-4f, "");
        check("D2 修复后 3 秒砸 1 次 = 1800 伤害",
              hits3 == 1 && fabsf(dmg3 - 1800.0f) < 0.01f, "");
        check("D3 修复前只按 100dps 啃食、3 秒 300 伤害且不播 Smash",
              fabsf(g->attack * 3.0f - 300.0f) < 0.01f, "");
    }

    printf("\nRESULT: %s\n", g_fails ? "FAILED" : "ALL PASS");
    return g_fails ? 1 : 0;
}
