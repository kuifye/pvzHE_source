/* audio_bgm.c —— BGM 流式播放（SceAudiodec MP3 硬解）
 *
 * 为什么用硬解：素材已全部离线转成 MP3，走 SCE_AUDIODEC_TYPE_MP3 后 CPU
 * 占用接近零，A9 可以全留给渲染。
 *
 * 数据流：
 *   mp3 文件 --(8KB 读缓冲)--> 逐帧解析 --> sceAudiodecDecode --> 环形缓冲
 *   --> 混音线程按 512 帧取出 --> 增益/淡入淡出 --> sceAudioOutOutput
 *
 * 关键约束（都踩过）：
 *   - pck 抽出的 ogg 是自建封装，但这里只读 ffmpeg 转出来的标准 MP3（含 ID3v2）
 *   - ffmpeg 会在开头写 Xing/Info 帧，必须丢弃，否则循环点会多出 24ms 静音
 *   - MP3 有比特池依赖，循环回跳后必须 sceAudiodecClearContext 重置解码器
 *   - 文件结尾与循环点都由 here 自己判定，解码器返回 EOF 不做任何事
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <malloc.h>

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/audiodec.h>
#include <psp2/kernel/threadmgr.h>

#include "audio.h"
#include "audio_internal.h"
#include "bgm_tracks.h"

#define BGM_PATH_DATA "ux0:data/PVZH/assets/game/audio/bgm/%s.mp3"
#define BGM_PATH_APP  "app0:assets/game/audio/bgm/%s.mp3"

#define BGM_NAME_MAX 63
#define RB_FRAMES    8192    /* 环形缓冲 8192 帧 ≈ 170ms */
#define PREBUFFER    4096    /* 补料水位 ≈ 85ms，扛住 PNG 解码抢盘时的 IO 抖动 */
#define ES_MAX       2048    /* 单帧最多 1441 字节 */
#define PCM_MAX      (SCE_AUDIODEC_MP3_MAX_SAMPLES * 2 * 2)

#define GAIN_FULL 52428      /* Q16，相当于 0.8 的主音量，留混音余量 */
#define FADE_STEP 3          /* 每样本 Q16 增量 ≈ 360ms 淡完 */

enum { ST_IDLE = 0, ST_IN, ST_PLAYING, ST_OUT };

/* ---- 读缓冲：把跨 8KB 边界的 MP3 帧拼起来 ---- */
typedef struct {
	SceUID fd;
	unsigned char buf[8192];
	int len;
	int pos;
	long long offset;      /* 已消费的字节数，用于记录循环回跳点 */
	long long first_frame; /* 第一个有效帧的文件偏移 */
} Mp3File;

static Mp3File s_file;

/* ---- 解码器 ---- */
static int s_ready;
static SceAudiodecCtrl s_ctrl;
static SceAudiodecInfo s_info;
static unsigned char *s_es;
static int16_t *s_pcm;
static int s_dec_errors;
static int s_rate_warned;

/* ---- 环形缓冲（立体声交织） ---- */
static int16_t s_rb[RB_FRAMES * 2];
static int s_rb_head;
static int s_rb_count;

/* ---- 播放状态 ---- */
static SceUID s_mutex = -1;
static char s_current[BGM_NAME_MAX + 1];
static char s_pending_name[BGM_NAME_MAX + 1];
static char s_next[BGM_NAME_MAX + 1];
static int s_pending;
static int s_pending_loop;
static int s_pending_preload;
enum { PRELOAD_NONE, PRELOAD_LOADING, PRELOAD_READY, PRELOAD_START, PRELOAD_FAILED };
static int s_preload; /* atomic handoff between game and mixer threads */
static int s_has_next;
static int s_next_loop;
static int s_open;
static int s_loop;
static int s_state;
static int s_gain;     /* Q16 */

static const int BR_MPEG1_L3[16] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0};
static const int BR_MPEG2_L3[16] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0};
static const int SR_MPEG1[3] = {44100, 48000, 32000};
static const int SR_MPEG2[3] = {22050, 24000, 16000};
static const int SR_MPEG25[3] = {11025, 12000, 8000};

/* ===================== 读缓冲 ===================== */

static int br_avail(Mp3File *f) {
	return f->len - f->pos;
}

static int br_refill(Mp3File *f) {
	if (f->pos > 0) {
		memmove(f->buf, f->buf + f->pos, (size_t)(f->len - f->pos));
		f->len -= f->pos;
		f->pos = 0;
	}
	int space = (int)sizeof(f->buf) - f->len;
	if (space <= 0) return 0;
	int n = sceIoRead(f->fd, f->buf + f->len, (SceSize)space);
	if (n <= 0) return 0;
	f->len += n;
	return 1;
}

static int br_need(Mp3File *f, int n) {
	while (br_avail(f) < n) {
		if (!br_refill(f)) return 0;
	}
	return 1;
}

static void br_skip(Mp3File *f, long long n) {
	while (n > 0) {
		int avail = br_avail(f);
		if (avail <= 0) {
			if (!br_refill(f)) return;
			avail = br_avail(f);
			if (avail <= 0) return;
		}
		int step = (n < avail) ? (int)n : avail;
		f->pos += step;
		f->offset += step;
		n -= step;
	}
}

/* ===================== MP3 帧头 ===================== */

static int mp3_header(const unsigned char *h, int *frame_len, int *channels, int *rate_out) {
	if (h[0] != 0xFF || (h[1] & 0xE0) != 0xE0) return 0;
	int ver = (h[1] >> 3) & 3;      /* 3=MPEG1 2=MPEG2 0=MPEG2.5 (1=保留) */
	int layer = (h[1] >> 1) & 3;    /* 1 = Layer III */
	int br_i = (h[2] >> 4) & 0x0F;
	int sr_i = (h[2] >> 2) & 3;
	int pad = (h[2] >> 1) & 1;
	int mode = (h[3] >> 6) & 3;
	if (ver == 1 || layer != 1 || br_i == 0 || br_i == 15 || sr_i == 3) return 0;
	int br = (ver == 3) ? BR_MPEG1_L3[br_i] : BR_MPEG2_L3[br_i];
	int rate = (ver == 3) ? SR_MPEG1[sr_i] : (ver == 2 ? SR_MPEG2[sr_i] : SR_MPEG25[sr_i]);
	if (br <= 0 || rate <= 0) return 0;
	int samples = (ver == 3) ? 1152 : 576;
	int flen = samples / 8 * br * 1000 / rate + pad;
	if (flen < 24 || flen > 1441) return 0;
	*frame_len = flen;
	*channels = (mode == 3) ? 1 : 2;
	*rate_out = rate;
	return 1;
}

static int is_vbr_header(const unsigned char *fr, int len) {
	static const int offs[2] = {36, 21};   /* MPEG1 侧信息 32B / MPEG2 单声道 17B */
	for (int k = 0; k < 2; k++) {
		int o = offs[k];
		if (o + 4 <= len &&
		    (memcmp(fr + o, "Xing", 4) == 0 || memcmp(fr + o, "Info", 4) == 0)) return 1;
	}
	return 0;
}

/* ===================== 环形缓冲 ===================== */

static void rb_reset(void) {
	s_rb_head = 0;
	s_rb_count = 0;
}

static void rb_push(int16_t l, int16_t r) {
	if (s_rb_count >= RB_FRAMES) return;
	int i = (s_rb_head + s_rb_count) % RB_FRAMES;
	s_rb[i * 2] = l;
	s_rb[i * 2 + 1] = r;
	s_rb_count++;
}

static int rb_pop(int16_t *dst, int frames) {
	int n = (s_rb_count < frames) ? s_rb_count : frames;
	for (int i = 0; i < n; i++) {
		int idx = (s_rb_head + i) % RB_FRAMES;
		dst[i * 2] = s_rb[idx * 2];
		dst[i * 2 + 1] = s_rb[idx * 2 + 1];
	}
	s_rb_head = (s_rb_head + n) % RB_FRAMES;
	s_rb_count -= n;
	return n;
}

/* ===================== 文件与解码 ===================== */

static void skip_id3(Mp3File *f) {
	if (!br_need(f, 10)) return;
	const unsigned char *id = f->buf + f->pos;
	if (memcmp(id, "ID3", 3) != 0) return;
	int size = ((id[6] & 0x7F) << 21) | ((id[7] & 0x7F) << 14) |
	           ((id[8] & 0x7F) << 7) | (id[9] & 0x7F);
	long long skip = 10 + size + ((id[5] & 0x10) ? 10 : 0);   /* v2.4 有 footer 再 +10 */
	br_skip(f, skip);
}

static int find_first_frame(Mp3File *f) {
	for (int i = 0; i < 16384; i++) {
		if (!br_need(f, 4)) return 0;
		int flen, ch, rate;
		if (mp3_header(f->buf + f->pos, &flen, &ch, &rate)) {
			f->first_frame = f->offset;
			return 1;
		}
		f->pos++;
		f->offset++;
	}
	return 0;
}

/* 解一帧写入环形缓冲。1=有数据，0=文件结束/无法继续。 */
static int decode_step(void) {
	Mp3File *f = &s_file;
	for (int tries = 0; tries < 128; tries++) {
		int flen, ch, rate;
		if (!br_need(f, 4)) return 0;
		if (!mp3_header(f->buf + f->pos, &flen, &ch, &rate)) {
			f->pos++;                     /* 失步，逐字节找回同步字 */
			f->offset++;
			continue;
		}
		if (!br_need(f, flen)) return 0;

		unsigned char *frame = f->buf + f->pos;
		f->pos += flen;
		f->offset += flen;

		if (is_vbr_header(frame, flen)) continue;   /* Xing/Info 头帧没有音频 */

		memcpy(s_es, frame, (size_t)flen);
		s_ctrl.pEs = s_es;
		s_ctrl.inputEsSize = (SceUInt32)flen;
		s_ctrl.outputPcmSize = 0;

		int rc = sceAudiodecDecode(&s_ctrl);
		if (rc < 0) {
			if (s_dec_errors < 8)
				audio_logf("[!] decode rc=0x%08X len=%d rate=%d ch=%d off=%lld\n",
				           (unsigned)rc, flen, rate, ch, f->offset);
			s_dec_errors++;
			continue;
		}
		int bytes = (int)s_ctrl.outputPcmSize;
		if (bytes <= 0) continue;

		if (rate != AUDIO_RATE && s_rate_warned < 2) {
			audio_logf("[!] 源采样率 %d != %d，会变速播放\n", rate, AUDIO_RATE);
			s_rate_warned++;
		}

		int samples = bytes / (2 * ch);
		if (samples > SCE_AUDIODEC_MP3_MAX_SAMPLES) samples = SCE_AUDIODEC_MP3_MAX_SAMPLES;
		for (int i = 0; i < samples; i++) {
			int16_t l = s_pcm[i * ch];
			int16_t r = (ch == 2) ? s_pcm[i * 2 + 1] : l;
			rb_push(l, r);
		}
		return 1;
	}
	return 0;
}

static void close_file(void) {
	if (s_file.fd >= 0) {
		sceIoClose(s_file.fd);
		s_file.fd = -1;
	}
	s_file.len = s_file.pos = 0;
	s_open = 0;
}

static void set_current(const char *name) {
	if (s_mutex >= 0) sceKernelLockMutex(s_mutex, 1, NULL);
	strncpy(s_current, name ? name : "", BGM_NAME_MAX);
	s_current[BGM_NAME_MAX] = '\0';
	if (s_mutex >= 0) sceKernelUnlockMutex(s_mutex, 1);
}

static void rewind_track(void) {
	if (s_file.fd < 0) return;
	sceIoLseek(s_file.fd, s_file.first_frame, SCE_SEEK_SET);
	s_file.len = 0;
	s_file.pos = 0;
	s_file.offset = s_file.first_frame;
	/* MP3 比特池跨帧，回跳后必须清上下文，否则循环点会爆音 */
	sceAudiodecClearContext(&s_ctrl);
}

static void open_track(const char *name, int loop) {
	close_file();
	rb_reset();
	s_has_next = 0;

	char path[160];
	snprintf(path, sizeof(path), BGM_PATH_DATA, name);
	SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
	if (fd < 0) {
		snprintf(path, sizeof(path), BGM_PATH_APP, name);
		fd = sceIoOpen(path, SCE_O_RDONLY, 0);
	}
	if (fd < 0) {
		audio_logf("[!] 打不开 BGM %s（数据包未安装？rc=0x%08X）\n", name, (unsigned)fd);
		set_current("");
		s_state = ST_IDLE;
		s_gain = 0;
		return;
	}

	s_file.fd = fd;
	s_file.len = 0;
	s_file.pos = 0;
	s_file.offset = 0;
	s_file.first_frame = 0;
	skip_id3(&s_file);
	if (!find_first_frame(&s_file)) {
		audio_logf("[!] %s 找不到 MP3 帧头\n", name);
		close_file();
		set_current("");
		s_state = ST_IDLE;
		s_gain = 0;
		return;
	}

	sceAudiodecClearContext(&s_ctrl);
	s_open = 1;
	s_loop = loop;
	s_gain = 0;
	s_state = ST_IN;
	set_current(name);
	audio_logf("[b] play \"%s\" loop=%d first_frame=%lld\n", name, loop,
	           (long long)s_file.first_frame);
}

static void fill_ring(int target) {
	int guard = 0;
	while (s_rb_count < target && guard++ < 256) {
		if (decode_step()) continue;
		if (s_loop && s_file.fd >= 0) {
			rewind_track();
			continue;
		}
		/* 非循环曲目放完：静音并释放文件 */
		audio_logf("[b] \"%s\" 播放结束\n", s_current);
		close_file();
		set_current("");
		s_state = ST_IDLE;
		return;
	}
}

/* ===================== 请求处理 ===================== */

static void poll_requests(void) {
	char want[BGM_NAME_MAX + 1];
	int loop = 0, has = 0, preload = 0;

	if (s_mutex >= 0) sceKernelLockMutex(s_mutex, 1, NULL);
	if (s_pending) {
		memcpy(want, s_pending_name, sizeof(want));
		loop = s_pending_loop;
        preload = s_pending_preload;
		s_pending = 0;
		has = 1;
	}
	if (s_mutex >= 0) sceKernelUnlockMutex(s_mutex, 1);
	if (!has) return;

	if (preload) {
        open_track(want, 0);
        if (s_open) fill_ring(PREBUFFER);
        int expected = PRELOAD_LOADING;
        int status = s_open && s_rb_count >= PREBUFFER ? PRELOAD_READY : PRELOAD_FAILED;
        (void)__atomic_compare_exchange_n(&s_preload, &expected, status, 0,
                                          __ATOMIC_RELEASE, __ATOMIC_RELAXED);
        if (expected != PRELOAD_LOADING) { close_file(); rb_reset(); s_state = ST_IDLE; }
        return;
    }
    if (!s_open) {
		open_track(want, loop);
		return;
	}
	if (strcmp(want, s_current) == 0) {
		s_loop = loop;
		return;
	}
	strncpy(s_next, want, BGM_NAME_MAX);
	s_next[BGM_NAME_MAX] = '\0';
	s_next_loop = loop;
	s_has_next = 1;
	if (s_state != ST_OUT) audio_logf("[b] 淡出切歌 -> \"%s\"\n", s_next);
	s_state = ST_OUT;
}

static void apply_gain(int16_t *dst, int frames) {
	int target = (s_state == ST_PLAYING || s_state == ST_IN) ? GAIN_FULL : 0;
	int g = s_gain;
	for (int i = 0; i < frames; i++) {
		if (g < target) {
			g += FADE_STEP;
			if (g > target) g = target;
		} else if (g > target) {
			g -= FADE_STEP;
			if (g < target) g = target;
		}
		dst[i * 2] = (int16_t)((dst[i * 2] * g) >> 16);
		dst[i * 2 + 1] = (int16_t)((dst[i * 2 + 1] * g) >> 16);
	}
	s_gain = g;
}

/* ===================== 对外接口 ===================== */

void audio_bgm_render(int16_t *dst, int frames) {
	memset(dst, 0, (size_t)frames * 2 * sizeof(int16_t));
	if (!s_ready) return;

	poll_requests();
    int preload = __atomic_load_n(&s_preload, __ATOMIC_ACQUIRE);
    if (preload == PRELOAD_LOADING || preload == PRELOAD_READY || preload == PRELOAD_FAILED) return;
    if (preload == PRELOAD_START) {
        __atomic_store_n(&s_preload, PRELOAD_NONE, __ATOMIC_RELEASE);
        s_state = ST_PLAYING;
        s_gain = GAIN_FULL;
        rb_pop(dst, frames);
        apply_gain(dst, frames);
        return;
    }

	if (s_open) {
		fill_ring(frames + PREBUFFER);
		if (s_open) rb_pop(dst, frames);
	}

	apply_gain(dst, frames);

	/* 淡出到 0 的这一刻才真正换曲：旧曲尾音不会被硬切 */
	if (s_state == ST_OUT && s_gain == 0 && s_has_next) {
		open_track(s_next, s_next_loop);
	}
}

void audio_bgm_init(void) {
	s_mutex = sceKernelCreateMutex("pvz_audio_bgm", 0, 0, NULL);
	s_es = (unsigned char *)memalign(SCE_AUDIODEC_ALIGNMENT_SIZE, ES_MAX);
	s_pcm = (int16_t *)memalign(SCE_AUDIODEC_ALIGNMENT_SIZE, PCM_MAX);
	s_file.fd = -1;
	s_current[0] = '\0';
	if (!s_es || !s_pcm) {
		audio_logf("[!] 解码缓冲分配失败\n");
		return;
	}

	SceAudiodecInitParam init;
	memset(&init, 0, sizeof(init));
	init.mp3.size = sizeof(SceAudiodecInitStreamParam);
	init.mp3.totalStreams = 1;
	int rc = sceAudiodecInitLibrary(SCE_AUDIODEC_TYPE_MP3, &init);
	audio_logf("[d] init library rc=0x%08X\n", (unsigned)rc);
	/* 0x807F0003 = 已初始化（别的模块先调过），继续用即可 */
	if (rc < 0 && (unsigned)rc != 0x807F0003u) return;

	memset(&s_info, 0, sizeof(s_info));
	s_info.mp3.size = sizeof(SceAudiodecInfoMp3);
	s_info.mp3.ch = 2;
	s_info.mp3.version = SCE_AUDIODEC_MP3_MPEG_VERSION_1;
	memset(&s_ctrl, 0, sizeof(s_ctrl));
	s_ctrl.size = sizeof(SceAudiodecCtrl);
	s_ctrl.maxEsSize = ES_MAX;
	s_ctrl.pEs = s_es;
	s_ctrl.pPcm = s_pcm;
	s_ctrl.maxPcmSize = PCM_MAX;
	s_ctrl.wordLength = SCE_AUDIODEC_WORD_LENGTH_16BITS;
	s_ctrl.pInfo = &s_info;

	rc = sceAudiodecCreateDecoder(&s_ctrl, SCE_AUDIODEC_TYPE_MP3);
	audio_logf("[d] create decoder rc=0x%08X (info.size=0x%X ch=%u version=%u)\n", (unsigned)rc,
	           (unsigned)s_info.size,(unsigned)s_info.mp3.ch,(unsigned)s_info.mp3.version);

	if (rc < 0) {
		sceAudiodecTermLibrary(SCE_AUDIODEC_TYPE_MP3);
		return;
	}

	s_ready = 1;
	audio_logf("[d] mp3 decoder ready\n");
}

void audio_bgm_shutdown(void) {
	close_file();
	if (s_ready) {
		sceAudiodecDeleteDecoder(&s_ctrl);
		sceAudiodecTermLibrary(SCE_AUDIODEC_TYPE_MP3);
		s_ready = 0;
	}
	if (s_es) {
		free(s_es);
		s_es = NULL;
	}
	if (s_pcm) {
		free(s_pcm);
		s_pcm = NULL;
	}
	if (s_mutex >= 0) {
		sceKernelDeleteMutex(s_mutex);
		s_mutex = -1;
	}
}

void audio_bgm_play(const char *track, int loop) {
	if (!s_ready || !track || !*track) return;

	if (s_mutex >= 0) sceKernelLockMutex(s_mutex, 1, NULL);
	int same = (strcmp(track, s_current) == 0) ||
	           (s_has_next && strcmp(track, s_next) == 0) ||
	           (s_pending && strcmp(track, s_pending_name) == 0);
	if (!same) {
		strncpy(s_pending_name, track, BGM_NAME_MAX);
		s_pending_name[BGM_NAME_MAX] = '\0';
		s_pending_loop = loop;
        s_pending_preload = 0;
		s_pending = 1;
	}
	if (s_mutex >= 0) sceKernelUnlockMutex(s_mutex, 1);
}

int audio_bgm_preload(const char *track) {
    if (!s_ready || s_mutex < 0 || !track || !*track) return 0;
    sceKernelLockMutex(s_mutex, 1, NULL);
    snprintf(s_pending_name, sizeof(s_pending_name), "%s", track);
    s_pending_loop = 0;
    s_pending_preload = 1;
    __atomic_store_n(&s_preload, PRELOAD_LOADING, __ATOMIC_RELEASE);
    s_pending = 1;
    sceKernelUnlockMutex(s_mutex, 1);
    return 1;
}

int audio_bgm_preload_status(void) {
    int state = __atomic_load_n(&s_preload, __ATOMIC_ACQUIRE);
    return state == PRELOAD_READY ? 1 : state == PRELOAD_LOADING ? 0 : -1;
}

void audio_bgm_start_preloaded(void) {
    int expected = PRELOAD_READY;
    (void)__atomic_compare_exchange_n(&s_preload, &expected, PRELOAD_START, 0,
                                      __ATOMIC_RELEASE, __ATOMIC_RELAXED);
}

void audio_bgm_stop(void) {
	if (!s_ready) return;
	if (s_mutex >= 0) sceKernelLockMutex(s_mutex, 1, NULL);
	s_pending = 0;
	s_has_next = 0;
	if (s_mutex >= 0) sceKernelUnlockMutex(s_mutex, 1);
	s_state = ST_OUT;
}

/* v124：AudioStopAll() 的「硬切」等价物。audio_bgm_stop() 走 ST_OUT 淡出，
 * Q16 增益从 52428 以 3/样本递减，约 360ms 才真正静音；而失败演出在 t=0
 * 就要让 ZombieWon 独占音轨。这里直接把增益、状态和环形缓冲清零，
 * 与 Godot 的 player.Stop() 语义一致。后续 audio_bgm_play() 仍可正常接回。 */
void audio_bgm_stop_now(void) {
	if (!s_ready) return;
    __atomic_store_n(&s_preload, PRELOAD_NONE, __ATOMIC_RELEASE);
	if (s_mutex >= 0) sceKernelLockMutex(s_mutex, 1, NULL);
	s_pending = 0;
	s_has_next = 0;
	if (s_mutex >= 0) sceKernelUnlockMutex(s_mutex, 1);
	s_state = ST_IDLE;
	s_gain = 0;
	s_rb_head = 0;
	s_rb_count = 0;
}

const char *audio_bgm_current(void) {
	static char out[BGM_NAME_MAX + 1];
	if (s_mutex >= 0) sceKernelLockMutex(s_mutex, 1, NULL);
	memcpy(out, s_current, sizeof(out));
	if (s_mutex >= 0) sceKernelUnlockMutex(s_mutex, 1);
	return out;
}

const char *audio_bgm_track_for_level(const char *level_key) {
	if (!level_key || !*level_key) return "Grasswalk";
	for (int i = 0; i < BGM_LEVEL_TRACK_COUNT; i++) {
		if (BGM_LEVEL_TRACKS[i].key && strcmp(BGM_LEVEL_TRACKS[i].key, level_key) == 0) {
			return BGM_LEVEL_TRACKS[i].battle ? BGM_LEVEL_TRACKS[i].battle : "Grasswalk";
		}
	}
	audio_logf("[!] 未知关卡 BGM 键 \"%s\"，回退 Grasswalk\n", level_key);
	return "Grasswalk";
}
