/* probe_burn.c —— v94 火豌豆燃烧/红热计时线的宿主探针（不依赖 vitasdk）
 *
 * gcc -std=c11 -O2 -o /tmp/probe_burn tools/host_probe/probe_burn.c -lm
 * 输出由 tools/verify_v94.py 解析。
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../../native/src/battle/battle_burn.h"

static Zombie mk(void) {
    Zombie z;
    memset(&z, 0, sizeof(z));
    z.used = 1;
    z.hp = z.max_hp = 1000.0f;
    return z;
}

int main(void) {
    printf("CONST=%.3f,%.1f,%.3f\n", BURN_TIME_SEC, BURN_DPS, BURN_SPLAT_INTERVAL);
    printf("REDHEAT=%.3f,%.3f,%.3f\n", RED_HEAT_ORIG_SEC, RED_HEAT_FLASH_SEC, RED_HEAT_R);
    printf("SPLAT=%.6f,%.1f\n", FIRE_SPLAT_SEC, FIRE_SPLAT_FPS);

    /* ---- 1) 挂燃烧：时间是 max，不是叠加 ---- */
    Zombie z = mk();
    printf("IDLE burn=%.3f splat=%.3f flame=%.3f red=%.3f\n",
           z.burn_t, z.burn_splat_t, (double)zombie_burn_flame_frame(&z), z.red_heat_t);
    zombie_apply_burn(&z);
    printf("APPLY burn=%.3f splat=%.3f flame=%.3f\n",
           z.burn_t, z.burn_splat_t, (double)zombie_burn_flame_frame(&z));

    /* 命中当帧就该有火（Enter: splatTime = splatInterval -> 第一次 Step 触发） */
    const float dt = 1.0f / 60.0f;
    float total_dmg = 0.0f, t = 0.0f;
    int frames = 0, flame_frames = 0, gaps = 0, prev_on = 1;
    float first_off = -1.0f, first_on_again = -1.0f;
    for (int i = 0; i < 300; ++i) {
        float burned = zombie_burn_step(&z, dt);
        total_dmg += BURN_DPS * burned;
        t += dt;
        ++frames;
        float ff = zombie_burn_flame_frame(&z);
        int on = ff >= 0.0f;
        if (on) ++flame_frames;
        else if (prev_on && first_off < 0.0f) first_off = t;
        if (on && first_off >= 0.0f && first_on_again < 0.0f) first_on_again = t;
        if (!on) ++gaps;
        prev_on = on;
        if (i == 29)  printf("T0.5 burn=%.4f splat=%.4f flame=%.3f\n", z.burn_t, z.burn_splat_t, (double)ff);
        if (i == 59)  printf("T1.0 burn=%.4f splat=%.4f flame=%.3f\n", z.burn_t, z.burn_splat_t, (double)ff);
        if (i == 179) printf("T3.0 burn=%.4f splat=%.4f flame=%.3f\n", z.burn_t, z.burn_splat_t, (double)ff);
    }
    printf("TOTAL burned=%.4f dmg=%.3f t=%.3f frames=%d\n", total_dmg / BURN_DPS, total_dmg, t, frames);
    printf("FLAME on_frames=%d gaps=%d off_at=%.4f on_again=%.4f\n",
           flame_frames, gaps, first_off, first_on_again);
    printf("AFTER burn=%.3f flame=%.3f\n", z.burn_t, (double)zombie_burn_flame_frame(&z));

    /* ---- 2) Refresh：打第二发只把时间拉回 3 秒，不累加 ---- */
    Zombie r = mk();
    zombie_apply_burn(&r);
    for (int i = 0; i < 120; ++i) zombie_burn_step(&r, dt);   /* 烧了 2 秒 */
    printf("REFRESH_BEFORE burn=%.4f\n", r.burn_t);
    zombie_apply_burn(&r);
    printf("REFRESH_AFTER burn=%.4f splat=%.4f\n", r.burn_t, r.burn_splat_t);

    /* ---- 3) 大 dt（掉帧）：不能超烧、不能负时长 ---- */
    Zombie b = mk();
    zombie_apply_burn(&b);
    float burned = zombie_burn_step(&b, 10.0f);
    printf("BIGDT burned=%.4f burn=%.4f dmg=%.1f\n", burned, b.burn_t, BURN_DPS * burned);

    /* ---- 4) 红热：v97 起统一压成 0.3 秒的闪红。
     * 原作配置是 15 秒（RED_HEAT_ORIG_SEC 保留记录），但不管传 15 / 8 / 99，
     * 实际染色时长都只能是 RED_HEAT_FLASH_SEC；取 max 不叠加。 ---- */
    Zombie h = mk();
    zombie_apply_red_heat(&h, RED_HEAT_ORIG_SEC);
    printf("RED_FULL=%.3f\n", h.red_heat_t);
    zombie_apply_red_heat(&h, 8.0f);
    printf("RED_KEEP=%.3f\n", h.red_heat_t);
    zombie_apply_red_heat(&h, 99.0f);
    printf("RED_CLAMP=%.3f\n", h.red_heat_t);
    /* 0.3 秒后必须完全消失 */
    for (int i = 0; i < 18; ++i) { h.red_heat_t -= 1.0f / 60.0f; if (h.red_heat_t < 0) h.red_heat_t = 0; }
    printf("RED_OFF=%.3f\n", h.red_heat_t);

    /* ---- 5) 已死亡/未使用的不挂 ---- */
    Zombie d = mk();
    d.dying = 1;
    zombie_apply_burn(&d);
    Zombie u = mk();
    u.used = 0;
    zombie_apply_burn(&u);
    printf("SKIP dying=%.1f unused=%.1f\n", d.burn_t, u.burn_t);
    return 0;
}
