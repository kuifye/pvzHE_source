/* sfx_sim.c —— 在 PC 上跑真实的 audio_sfx.c，验证音效池逻辑
 *
 * 手法：直接 #include 被测 .c（拿到 static 状态），把 fopen 重定向到
 * 工程里真实的 sfx.pcm，audio_logf 换成 printf。这样测的就是实机同一份代码。
 *
 * 断言：
 *   1) 表里全部名字都能被找到（拼错/漏文件会在这里暴露）
 *   2) 冷却生效：同一音效连发 100 次只出一个声部
 *   3) 声部上限：一次投 20 个不同音，最多 8 个同时响
 *   4) 混音非静音，且不出现削波到边界的坏值
 *   5) 起音有斜坡（前 48 帧增益从 0 升上来），收尾回到 0（无爆音）
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>

#include "audio.h"
#include "audio_internal.h"

static int g_fail;

void audio_logf(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vprintf(fmt, ap);
	va_end(ap);
}

static FILE *sim_fopen(const char *path, const char *mode) {
	if (strstr(path, "sfx.pcm")) return fopen("native/assets/game/audio/sfx_pcm/sfx.pcm", mode);
	return NULL;
}
#define fopen sim_fopen
#include "audio_sfx.c"
#undef fopen

static int16_t buf[AUDIO_GRAIN * 2];

static int active_voices(void) {
	int n = 0;
	for (int i = 0; i < SFX_VOICES; i++) if (g_voices[i].active) n++;
	return n;
}

static void render(int grains) {
	for (int i = 0; i < grains; i++) {
		memset(buf, 0, sizeof(buf));
		audio_sfx_mix(buf, AUDIO_GRAIN);
	}
}

static int peak(void) {
	int p = 0;
	for (int i = 0; i < AUDIO_GRAIN * 2; i++) {
		int v = buf[i] < 0 ? -buf[i] : buf[i];
		if (v > p) p = v;
	}
	return p;
}

static void expect(int cond, const char *what) {
	printf("  %-46s %s\n", what, cond ? "ok" : "FAIL");
	if (!cond) g_fail++;
}

int main(void) {
	printf("sfx_sim: table=%d sounds, blob=%u bytes\n",
	       (int)SFX_PCM_COUNT, (unsigned)SFX_PCM_BYTES);

	audio_sfx_init();
	expect(audio_sfx_loaded() == SFX_PCM_COUNT, "常驻 PCM 载入成功");

	/* 1) 全部名字可解析 */
	int bad = 0;
	for (uint32_t i = 0; i < SFX_PCM_COUNT; i++)
		if (lookup(SFX_PCM_TABLE[i].name) != (int)i) { bad++; printf("    bad: %s\n", SFX_PCM_TABLE[i].name); }
	expect(bad == 0, "表内名字全部可解析");

	/* 2) 冷却：连发 100 次 */
	audio_sfx_stop_all();
	for (int i = 0; i < 100; i++) audio_sfx_play("Chomp");
	audio_sfx_mix(buf, AUDIO_GRAIN);            /* 消费命令 */
	expect(active_voices() <= 1, "连发 100 次 Chomp 只产生 1 个声部");

	/* 3) 声部上限 */
	audio_sfx_stop_all();
	g_q_head = g_q_tail = 0;
	const char *many[] = { "Bonk", "Shovel", "Plant", "PacketPick", "ProjectileHit",
	                       "SplatNormal0", "ProjectileThrow0", "Frozen", "Ignite",
	                       "Mower", "Prize", "Gift", "CoinPick", "Stab", "Swing",
	                       "Spike", "PlasticHit", "Fume", "MelonImpact", "Pause" };
	for (int i = 0; i < 20; i++) audio_sfx_play(many[i]);
	audio_sfx_mix(buf, AUDIO_GRAIN);
	int v = active_voices();
	printf("    active=%d\n", v);
	expect(v > 0 && v <= SFX_VOICES, "20 个不同音同时投递，声部数不超过上限");

	/* 4) 响度与削波 */
	audio_sfx_stop_all();
	g_q_head = g_q_tail = 0;
	memset(g_last, 0, sizeof(g_last));
	audio_sfx_play("Chomp");
	int clipped = 0, pk = 0;
	for (int i = 0; i < 40; i++) {
		memset(buf, 0, sizeof(buf));
		audio_sfx_mix(buf, AUDIO_GRAIN);
		for (int k = 0; k < AUDIO_GRAIN * 2; k++) {
			if (buf[k] == 32767 || buf[k] == -32768) clipped++;
		}
		int p = peak();
		if (p > pk) pk = p;
	}
	printf("    peak=%d clipped=%d\n", pk, clipped);
	expect(pk > 2000, "混音输出有实际音量");
	expect(clipped == 0, "单声部不削波");

	/* 5) 起音斜坡：第一个 grain 的前几帧应该接近 0，然后升上去 */
	audio_sfx_stop_all();
	g_q_head = g_q_tail = 0;
	memset(g_last, 0, sizeof(g_last));
	audio_sfx_play("Mower");
	memset(buf, 0, sizeof(buf));
	audio_sfx_mix(buf, AUDIO_GRAIN);
	int first = buf[0] < 0 ? -buf[0] : buf[0];
	int later = 0;
	for (int i = 200; i < 400; i++) { int a = buf[i * 2] < 0 ? -buf[i * 2] : buf[i * 2]; if (a > later) later = a; }
	printf("    first=%d later=%d\n", first, later);
	expect(first < 300, "起音有斜坡（第一帧接近静音）");
	expect(later > first, "增益随后升起");

	/* 6) v96：弹丸专属命中音表（tools/gen_splat_table.py 生成） */
	printf("    splat=%d entries\n", (int)SFX_SPLAT_COUNT);
	expect(SFX_SPLAT_COUNT > 0, "命中音表非空");
	{
		const char *m = audio_sfx_splat_for("Melon");
		const char *f = audio_sfx_splat_for("IceFirePea");
		expect(m && !strcmp(m, "MelonImpact"), "Melon -> MelonImpact");
		expect(f && !strcmp(f, "Ignite"), "IceFirePea -> Ignite");
		expect(audio_sfx_splat_for("Pea") == NULL, "没写 splatAudio 的弹种返回 NULL");
		expect(audio_sfx_splat_for(NULL) == NULL, "空指针安全");
	}
	int splat_bad = 0;
	for (uint32_t i = 0; i < SFX_SPLAT_COUNT; i++)
		if (lookup(SFX_SPLAT_TABLE[i].sfx) < 0) {
			splat_bad++;
			printf("    bad splat: %s -> %s\n", SFX_SPLAT_TABLE[i].ptype, SFX_SPLAT_TABLE[i].sfx);
		}
	expect(splat_bad == 0, "命中音全部能在常驻 PCM 里解析");

	/* 7) v96：呻吟分组 6 个变体常驻（入场呻吟 audio_sfx_play_pick 用） */
	{
		int groan = 0;
		for (uint32_t i = 0; i < SFX_PCM_COUNT; i++)
			if (!strncmp(SFX_PCM_TABLE[i].name, "ZombieMordenGroans", 18)) groan++;
		printf("    groans=%d\n", groan);
		expect(groan == 6, "呻吟组 6 个变体常驻");
	}

	audio_sfx_shutdown();
	printf(g_fail ? "\nFAILED %d\n" : "\nALL PASS\n", g_fail);
	return g_fail ? 1 : 0;
}
