/* probe_lose_audio.c —— v124 失败演出音效时间轴自检（宿主 gcc，无 VitaSDK 依赖）
 *
 * 只 include battle_lose_audio.h（纯逻辑），把 TowerDefenseZombieWon.LevelFail()
 * 的 t=0 / t=2.0 两个音事件跑成一条时间线，验证：
 *   1) 进入 ST_LOSE 当帧立刻发 AudioStopAll + ZombieWon，不重不漏
 *   2) 越过 2.0s 只发一次惨叫（CrazyDaveScream1/2 由播放层轮播）
 *   3) 离开失败态自动复位，重开一关能再播一遍
 *   4) 存档恢复 / 二次触发时若时间轴已过惨叫点，同帧补齐两条音
 *
 * 编译：gcc -std=c11 -O2 -Wall -I native/src/battle \
 *          -o /tmp/probe_lose_audio tools/host_probe/probe_lose_audio.c
 */
#include <stdio.h>
#include <string.h>

#include "battle_lose_audio.h"

#define SCREAM_AT 2.0f   /* battle_common.h: LOSE_SCREAM_AT */

static int g_pass = 0, g_fail = 0;
static void check(const char *name, int ok) {
    printf("%-62s %s\n", name, ok ? "PASS" : "FAIL");
    if (ok) g_pass++; else g_fail++;
}

int main(void) {
    BattleLoseAudio a = {0};
    int ev;

    /* A. 正常时间线：0 起点 -> 2.0 惨叫 -> 3.867 对话框 */
    ev = battle_lose_audio_event(&a, 0, 0.0f, SCREAM_AT);
    check("A1 未进入失败态：无事件、stage 保持 0",
          ev == LOSE_AUDIO_EV_NONE && a.stage == 0);
    ev = battle_lose_audio_event(&a, 1, 0.0f, SCREAM_AT);
    check("A2 t=0 进失败：发 START（AudioStopAll + ZombieWon）",
          ev == LOSE_AUDIO_EV_START && a.stage == 1);
    int quiet = 1;
    for (int i = 1; i <= 19; i++) {
        float t = i * 0.1f;                 /* 0.1 .. 1.9 */
        if (battle_lose_audio_event(&a, 1, t, SCREAM_AT) != LOSE_AUDIO_EV_NONE) quiet = 0;
    }
    check("A3 0.1~1.9s 之间不重复发任何音", quiet && a.stage == 1);
    ev = battle_lose_audio_event(&a, 1, 2.0f, SCREAM_AT);
    check("A4 t=2.0 发 SCREAM（CrazyDaveScream1/2）",
          ev == LOSE_AUDIO_EV_SCREAM && a.stage == 2);
    quiet = 1;
    for (int i = 0; i <= 20; i++) {
        float t = 2.0f + i * 0.1f;          /* 2.0 .. 4.0（越过对话框点） */
        if (battle_lose_audio_event(&a, 1, t, SCREAM_AT) != LOSE_AUDIO_EV_NONE) quiet = 0;
    }
    check("A5 2.0~4.0s 不再发第二条惨叫（演出末段静音）", quiet);

    /* B. 复位与重开 */
    ev = battle_lose_audio_event(&a, 0, 0.0f, SCREAM_AT);
    check("B1 离开失败态：无事件且 stage 归零", ev == LOSE_AUDIO_EV_NONE && a.stage == 0);
    ev = battle_lose_audio_event(&a, 1, 0.0f, SCREAM_AT);
    check("B2 重开一关再失败：重新发 START", ev == LOSE_AUDIO_EV_START);

    /* C. 存档恢复 / 二次触发：进场时已越过惨叫点 */
    BattleLoseAudio b = {0};
    ev = battle_lose_audio_event(&b, 1, 3.0f, SCREAM_AT);
    check("C1 t=3.0 才进失败：同帧补齐 START+SCREAM",
          ev == LOSE_AUDIO_EV_START_SCREAM && b.stage == 2);
    ev = battle_lose_audio_event(&b, 1, 3.1f, SCREAM_AT);
    check("C2 补齐之后不再重复", ev == LOSE_AUDIO_EV_NONE);

    /* D. 空指针与音名常量 */
    check("D1 空状态指针安全返回 NONE",
          battle_lose_audio_event(NULL, 1, 0.0f, SCREAM_AT) == LOSE_AUDIO_EV_NONE);
    check("D2 音名 = 原作注册表名 + Randomizer 两个短音",
          strcmp(LOSE_AUDIO_SFX_WON, "ZombieWon") == 0 &&
          strcmp(LOSE_AUDIO_SFX_SCREAM1, "CrazyDaveScream1") == 0 &&
          strcmp(LOSE_AUDIO_SFX_SCREAM2, "CrazyDaveScream2") == 0);

    printf("TOTAL PASS=%d FAIL=%d\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
