/* audio_sim.c —— 在 PC 上跑 audio_bgm.c 的播放状态机
 *
 * 目的：Vita 上没有单步调试，BGM 出错的表现只有「静音 / 爆音 / 循环点断」。
 * 这里把 sceAudiodec / sceAudioOut 换成可控桩，用真实 MP3 文件跑完整流程，
 * 逐一核对：帧解析字节数对不对、循环是否真的回跳、淡入淡出斜坡是否成立。
 *
 * 解码器桩不真的解 MP3，每帧吐 1152 帧常量 PCM；因此这里的断言只针对
 * 「容器解析 + 状态机」，音频解码本身由 SceAudiodec 负责。
 *
 * 用法：
 *   audio_sim <asset_root> frames <track>
 *   audio_sim <asset_root> loop   <track> <grains>
 *   audio_sim <asset_root> switch <trackA> <trackB>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <ctype.h>

#include "psp2/types.h"
#include "psp2/io/fcntl.h"
#include "psp2/io/stat.h"
#include "psp2/kernel/threadmgr.h"
#include "psp2/audiodec.h"

#include "audio.h"
#include "audio_internal.h"

/* ---------------- 桩实现 ---------------- */

static char g_root[512] = ".";
static FILE *g_files[16];
static int g_log_on;

void audio_logf(const char *fmt, ...) {
	va_list ap;
	if (!g_log_on) return;
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fprintf(stderr, "\n");
}

static int map_path(const char *path, char *out, size_t cap) {
	const char *p = strstr(path, "assets/game/audio/");
	if (!p) return 0;
	snprintf(out, cap, "%s/%s", g_root, p);
	return 1;
}

SceUID sceIoOpen(const char *file, int flags, int mode) {
	char real[600];
	(void)flags;
	(void)mode;
	if (!map_path(file, real, sizeof(real))) return -1;
	FILE *fp = fopen(real, "rb");
	if (!fp) return -1;
	for (int i = 0; i < 16; i++) {
		if (!g_files[i]) {
			g_files[i] = fp;
			return i + 1;
		}
	}
	fclose(fp);
	return -1;
}

int sceIoClose(SceUID fd) {
	if (fd < 1 || fd > 16 || !g_files[fd - 1]) return -1;
	fclose(g_files[fd - 1]);
	g_files[fd - 1] = NULL;
	return 0;
}

int sceIoRead(SceUID fd, void *data, SceSize size) {
	if (fd < 1 || fd > 16 || !g_files[fd - 1]) return -1;
	return (int)fread(data, 1, size, g_files[fd - 1]);
}

static int g_seeks;

long long sceIoLseek(SceUID fd, long long offset, int whence) {
	if (fd < 1 || fd > 16 || !g_files[fd - 1]) return -1;
	if (whence != 1) g_seeks++;   /* 循环回跳 */


	if (fseek(g_files[fd - 1], (long)offset, whence == 1 ? SEEK_CUR : SEEK_SET) != 0) return -1;
	return ftell(g_files[fd - 1]);
}

int sceIoGetstat(const char *file, SceIoStat *st) { (void)file; (void)st; return -1; }

SceUID sceKernelCreateMutex(const char *n, unsigned int a, int c, void *o) {
	(void)n; (void)a; (void)c; (void)o;
	return 1;
}
int sceKernelDeleteMutex(SceUID u) { (void)u; return 0; }
int sceKernelLockMutex(SceUID u, int c, unsigned int *t) { (void)u; (void)c; (void)t; return 0; }
int sceKernelUnlockMutex(SceUID u, int c) { (void)u; (void)c; return 0; }

/* ---- 解码器桩 ---- */
static long long g_es_bytes;
static long long g_es_frames;
static long long g_dec_errors;

int sceAudiodecInitLibrary(SceUInt32 t, SceAudiodecInitParam *p) { (void)t; (void)p; return 0; }
int sceAudiodecTermLibrary(SceUInt32 t) { (void)t; return 0; }
int sceAudiodecCreateDecoder(SceAudiodecCtrl *c, SceUInt32 t) {
    if(c->pInfo->mp3.size!=sizeof(SceAudiodecInfoMp3) || c->pInfo->mp3.ch!=2 || c->pInfo->mp3.version!=3)return (int)0x807F2800u;
	(void)t;
	c->handle = 1;
	return 0;
}
int sceAudiodecDeleteDecoder(SceAudiodecCtrl *c) { (void)c; return 0; }
int sceAudiodecClearContext(SceAudiodecCtrl *c) { (void)c; return 0; }

int sceAudiodecDecode(SceAudiodecCtrl *c) {
	if (!c->pEs || c->inputEsSize < 4) {
		c->outputPcmSize = 0;
		g_dec_errors++;
		return -1;
	}
	g_es_frames++;
	g_es_bytes += c->inputEsSize;
	/* 输出常量 PCM：帧序号低 12 位，方便外部按幅度反推增益 */
	int samples = SCE_AUDIODEC_MP3_MAX_SAMPLES;
	int16_t *pcm = (int16_t *)c->pPcm;
	int16_t v = 1000;   /* 常量幅度：输出峰值直接等于增益，方便测淡入淡出 */
	for (int i = 0; i < samples * 2; i++) pcm[i] = v;
	c->outputPcmSize = (SceUInt32)(samples * 2 * 2);
	return 0;
}

/* ---------------- 仿真 ---------------- */

#define GRAIN 512

static int16_t g_buf[GRAIN * 2];

static int grain_peak(void) {
	int peak = 0;
	for (int i = 0; i < GRAIN * 2; i++) {
		int v = g_buf[i];
		if (v < 0) v = -v;
		if (v > peak) peak = v;
	}
	return peak;
}

static void run(int grains, int *first_audible, int *full_gain) {
	for (int g = 0; g < grains; g++) {
		audio_bgm_render(g_buf, GRAIN);
		int peak = grain_peak();
		if (peak > 0 && *first_audible < 0) *first_audible = g;
		if (peak >= 780 && *full_gain < 0) *full_gain = g;
	}
}

int main(int argc, char **argv) {
	if (argc < 4) {
		fprintf(stderr, "usage: audio_sim <asset_root> frames|loop|switch <args...>\n");
		return 2;
	}
	snprintf(g_root, sizeof(g_root), "%s", argv[1]);
	g_log_on = getenv("AUDIO_SIM_VERBOSE") != NULL;
	const char *mode = argv[2];

	audio_bgm_init();

	int first_audible = -1, full_gain = -1;

	if (strcmp(mode, "frames") == 0) {
		audio_bgm_play(argv[3], 0);
		int g = 0;
		/* 请求要等第一次 render 才被消费，所以先渲染再判断是否播完 */
		while (g < 48000) {
			audio_bgm_render(g_buf, GRAIN);
			int peak = grain_peak();
			if (peak > 0 && first_audible < 0) first_audible = g;
			if (peak >= 780 && full_gain < 0) full_gain = g;
			g++;
			if (g > 2 && audio_bgm_current()[0] == '\0') break;
		}
		printf("mode=frames track=%s\n", argv[3]);
		printf("grains=%d\n", g);
		printf("es_frames=%lld\n", g_es_frames);
		printf("es_bytes=%lld\n", g_es_bytes);
		printf("dec_errors=%lld\n", g_dec_errors);
		printf("first_audible_grain=%d\n", first_audible);
		printf("full_gain_grain=%d\n", full_gain);
	} else if (strcmp(mode, "loop") == 0) {
		int grains = (argc > 4) ? atoi(argv[4]) : 6000;
		audio_bgm_play(argv[3], 1);
		run(grains, &first_audible, &full_gain);
		printf("mode=loop track=%s\n", argv[3]);
		printf("grains=%d\n", grains);
		printf("es_frames=%lld\n", g_es_frames);
		printf("seeks=%d\n", g_seeks);
		printf("still_playing=%d\n", audio_bgm_current()[0] != 0);
	} else if (strcmp(mode, "switch") == 0) {
		const char *a = argv[3];
		const char *b = (argc > 4) ? argv[4] : "Moongrains";
		audio_bgm_play(a, 1);
		run(120, &first_audible, &full_gain);
		printf("mode=switch a=%s b=%s\n", a, b);
		printf("a_current=%s\n", audio_bgm_current());
		audio_bgm_play(b, 1);
		int min_peak = 1 << 20, max_peak = 0, dip = -1;
		for (int g = 0; g < 120; g++) {
			audio_bgm_render(g_buf, GRAIN);
			int peak = grain_peak();
			if (peak < min_peak) { min_peak = peak; dip = g; }
			if (peak < 40 && dip < 0) dip = g;
			if (peak > max_peak) max_peak = peak;
		}
		printf("b_current=%s\n", audio_bgm_current());
		printf("dip_grain=%d\n", dip);
		printf("min_peak=%d\n", min_peak);
		printf("max_peak=%d\n", max_peak);
	} else {
		fprintf(stderr, "unknown mode %s\n", mode);
		return 2;
	}

	audio_bgm_shutdown();
	return 0;
}
