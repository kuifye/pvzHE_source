/* audio.c —— PS Vita 输出端口 + 混音线程
 *
 * 整个工程只有这里会调用 sceAudioOutOutput。线程按固定帧数阻塞式输出，
 * 硬件消费完一块才返回，所以这个循环本身就是采样时钟，不需要额外定时器。
 *
 * 日志写到 ux0:data/PVZH/audio.log（与 boot.log 分开，避免两个线程交叉写入）。
 */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include <psp2/audioout.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/sysmodule.h>

#include "audio.h"
#include "audio_internal.h"
#include "audio_sfx.h"

#define AUDIO_LOG_PATH "ux0:data/PVZH/audio.log"

static FILE *g_log;
static SceUID g_log_mutex = -1;
static int g_port = -1;
static SceUID g_thread = -1;
static volatile int g_quit;
static int g_ready;
static volatile int g_music_volume=255;
void audio_bgm_set_volume(int volume){
 if(volume<0)volume=0;if(volume>255)volume=255;g_music_volume=volume;
}
int audio_bgm_volume(void){return g_music_volume;}

static int16_t g_mix[2][AUDIO_GRAIN * 2] __attribute__((aligned(64)));

void audio_logf(const char *fmt, ...) {
	va_list ap;
	if (!g_log) return;
	if (g_log_mutex >= 0) sceKernelLockMutex(g_log_mutex, 1, NULL);
	va_start(ap, fmt);
	vfprintf(g_log, fmt, ap);
	va_end(ap);
	fflush(g_log);
	if (g_log_mutex >= 0) sceKernelUnlockMutex(g_log_mutex, 1);
}

static int audio_thread(SceSize args, void *argp) {
	(void)args;
	(void)argp;
	audio_logf("[t] mixer start grain=%d rate=%d\n", AUDIO_GRAIN, AUDIO_RATE);

	int errors = 0, buffer = 0;
	while (!g_quit) {
        int16_t *mix=g_mix[buffer];
		audio_bgm_render(mix, AUDIO_GRAIN);
        int music_volume=g_music_volume;
        if(music_volume<255)for(int i=0;i<AUDIO_GRAIN*2;i++)
            mix[i]=(int16_t)((int32_t)mix[i]*music_volume/255);
		audio_sfx_mix(mix, AUDIO_GRAIN);
		int rc = sceAudioOutOutput(g_port, mix);
        /* Output waits for the previous buffer, not this newly queued one. */
        buffer ^= 1;
		if (rc < 0) {
			if (errors < 8) audio_logf("[!] sceAudioOutOutput rc=0x%08X\n", (unsigned)rc);
			errors++;
			sceKernelDelayThread(10000);
		}
	}

	audio_logf("[t] mixer exit (output errors=%d)\n", errors);
	return 0;
}

int audio_init(void) {
    g_quit=0;
	memset(g_mix, 0, sizeof(g_mix));

#ifndef PVZ_NO_DIAGNOSTIC_FILES
	g_log_mutex = sceKernelCreateMutex("pvz_audio_log", 0, 0, NULL);
	g_log = fopen(AUDIO_LOG_PATH, "w");
#endif
	audio_logf("[0] audio init, MAIN port %dHz stereo grain=%d\n", AUDIO_RATE, AUDIO_GRAIN);

	/* MP3 硬解依赖 AudioCodec 模块；已加载会返回错误码，忽略即可。 */
	int mrc = sceSysmoduleLoadModule(SCE_SYSMODULE_AUDIOCODEC);
	audio_logf("[1] audiocodec module rc=0x%08X\n", (unsigned)mrc);

	/* 3.60 的 MAIN 端口只接受 48000，素材已统一转码到 48000。 */
	g_port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN, AUDIO_GRAIN,
	                             AUDIO_RATE, SCE_AUDIO_OUT_MODE_STEREO);
	audio_logf("[2] open port -> %d\n", g_port);
	if (g_port < 0) {
		audio_logf("[!] 输出端口打开失败，本次运行将全程静音\n");
		g_ready = 0;
		return -1;
	}

	int vol[2] = { SCE_AUDIO_OUT_MAX_VOL, SCE_AUDIO_OUT_MAX_VOL };
	int vrc = sceAudioOutSetVolume(g_port, SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH, vol);
	audio_logf("[3] set volume rc=0x%08X\n", (unsigned)vrc);

	audio_bgm_init();
	audio_sfx_init();

	g_thread = sceKernelCreateThread("pvz_audio", audio_thread, 0x10000100, 0x8000, 0,
	                                  SCE_KERNEL_THREAD_CPU_AFFINITY_MASK_DEFAULT, NULL);
	if (g_thread < 0) {
		audio_logf("[!] create mixer thread failed 0x%08X\n", (unsigned)g_thread);
		sceAudioOutReleasePort(g_port);
		g_port = -1;
		g_ready = 0;
		return -2;
	}
	sceKernelStartThread(g_thread, 0, NULL);

	g_ready = 1;
	audio_logf("[4] audio ready\n");
	return 0;
}

void audio_shutdown(void) {
	if (g_port < 0 && g_thread < 0) return;
	audio_logf("[8] audio shutdown\n");

	g_quit = 1;
	if (g_thread >= 0) {
		sceKernelWaitThreadEnd(g_thread, NULL, NULL);
		sceKernelDeleteThread(g_thread);
		g_thread = -1;
	}
	audio_sfx_shutdown();
	audio_bgm_shutdown();
	if (g_port >= 0) {
		sceAudioOutReleasePort(g_port);
		g_port = -1;
	}
	g_ready = 0;
	audio_logf("[9] audio closed\n");
	if (g_log) {
		fclose(g_log);
		g_log = NULL;
	}
	if (g_log_mutex >= 0) {
		sceKernelDeleteMutex(g_log_mutex);
		g_log_mutex = -1;
	}
}

int audio_ready(void) {
	return g_ready;
}
