/* audio_sfx.c —— 常驻 PCM 音效池 + 混音
 *
 * 结构：
 *   游戏线程  audio_sfx_play()  ->  命令环（无锁，SPSC）
 *   混音线程  audio_sfx_mix()   <-  每块取空命令环，分配合成声部，整数混音
 *
 * 为什么用命令环而不是直接改声部数组：声部状态只由混音线程读写，
 * 游戏线程只投递命令，两边没有共享可变状态，也就不需要锁，
 * 不会出现「主线程持锁时音频线程被拖住 -> 爆音」。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "audio.h"
#include "audio_internal.h"
#include "audio_sfx.h"
#include "sfx_pcm_table.h"
#include "sfx_splat_table.h"
#include "sfx_plant_table.h"

#define SFX_PATH_DATA "ux0:data/PVZH/assets/game/audio/sfx_pcm/sfx.pcm"
#define SFX_PATH_APP  "app0:assets/game/audio/sfx_pcm/sfx.pcm"

#define SFX_VOICES   8      /* 同时最多响 8 个（原作也是这样量级） */
#define SFX_QUEUE    64     /* 一帧内最多排队 64 个请求，超出丢弃 */
#define SFX_FADE     48     /* 1ms @48k，起停都用它做斜坡，防爆音 */
#define SFX_GAIN_ONE 256    /* 增益定点：256 = 1.0 */

/* v135：阳光收集音（Sun0..Sun3）实测偏小，按玩家要求整体放大 40%。
 * 不能走 audio_sfx_play_vol()：命令环的 vol 是 uint8、上限 255，而默认播放
 * 已经是 255，再往上只会 clamp 掉。改成在「命令 -> 声部」这一步按名字套倍率，
 * 手动点收 / 商店自动收集 / 点奖励全收等所有 Sun 播放点一次全覆盖。
 * gain 字段设计上限是 SFX_GAIN_ONE*2，1.4 倍远在范围内，且累加缓冲是
 * int32、末尾统一饱和，不会提前削波。PCM 表与打包资源一律不动。 */
#define SFX_SUN_COLLECT_GAIN_PCT 140

/* v235：钻石拾取用的是一枚独立音效（Diamond.ogg，与金币的 CoinPick 不是
 * 同一个文件），但它在混音里只比金币响一点点，连续捡币时几乎听不出
 * 「这是钻石」。按维护者要求给钻石单独提一档：1.35 倍，一响就知道捡到宝。
 * 和 Sun 一样只改合成端增益，PCM 表与打包资源一律不动。 */
#define SFX_DIAMOND_GAIN_PCT 135

/* 前导静音裁剪：原作 mp3 素材开头自带一段静音，实测 SplatNormal0/1/2
 * 分别 60/80/100ms、ProjectileHit 20ms。直接按表里的 off 播放，就会
 * 「先看到豌豆打中、过一会儿才听到」；三个变体延迟还不一样，听感是
 * 忽快忽慢、跟不上动作。init 时对每个音扫一次，记下有效音头，播放时跳过。
 * 只裁明显低于峰值的开头，上限 160ms，渐入音色（如 Sun）不会被误伤。 */
#define SFX_LEAD_WIN   480u                 /* 10ms 窗口 @48k */
#define SFX_LEAD_SCAN  (200u * 48u)         /* 只看前 200ms */
#define SFX_LEAD_MAX   (160u * 48u)         /* 最多裁 160ms */
#define SFX_LEAD_NSUM  (SFX_LEAD_SCAN / SFX_LEAD_WIN)

typedef struct {
	const int16_t *pcm;
	uint32_t frames;
	uint32_t pos;
	int32_t  gain;      /* 当前增益（0..SFX_GAIN_ONE*2） */
	int32_t  target;    /* 目标增益 */
	uint16_t id;
	uint8_t  active;
	uint8_t  carry;     /* 1 = 跨场景延续，切场景的 stop_all 不掐它 */
} SfxVoice;

typedef struct {
	uint16_t id;
	uint8_t  vol;
	uint8_t  carry;
} SfxCmd;

static int16_t *g_blob;
static uint32_t g_blob_frames;
static int      g_loaded;

static SfxVoice g_voices[SFX_VOICES];
static uint32_t g_clock;                    /* 已混音的帧数，用于冷却计时 */
static uint32_t g_last[SFX_PCM_COUNT];      /* 每个音上次开始播放的帧号 */
static uint32_t g_lead[SFX_PCM_COUNT];      /* 每个音要跳过的前导静音帧数 */

static SfxCmd g_queue[SFX_QUEUE];
static volatile uint32_t g_q_head, g_q_tail;

static volatile int g_master = 180;                  /* 0..255，约 70% */
static int g_warned;

/* 混音累加缓冲（int32，避免叠加时提前削波）。静态分配，只有混音线程用。 */
static int32_t g_acc[AUDIO_GRAIN * 2] __attribute__((aligned(64)));

static int lookup(const char *name) {
	if (!name || !name[0]) return -1;
	for (uint32_t i = 0; i < SFX_PCM_COUNT; i++)
		if (strcmp(SFX_PCM_TABLE[i].name, name) == 0) return (int)i;
	return -1;
}

/* 找出一个音效的有效音头：把前 200ms 切成 10ms 窗口求平均幅值，
 * 取最大窗口的 1/6 作阈值，第一个超过阈值的窗口起点就是要跳过的位置。
 * 阈值取得低（≈-16dB 相对峰值），只裁真正的静音，不碰渐入/弱起音；
 * 峰值过小的音（整体近乎静音）干脆不动。 */
static uint32_t detect_lead(const SfxPcmEntry *e) {
	const int16_t *p = g_blob + e->off;
	uint32_t n = e->frames < SFX_LEAD_SCAN ? e->frames : SFX_LEAD_SCAN;
	uint32_t nwin = n / SFX_LEAD_WIN;
	if (nwin < 2) return 0;

	uint32_t sums[SFX_LEAD_NSUM];
	uint32_t peak = 0;
	for (uint32_t w = 0; w < nwin; w++) {
		uint32_t s = 0;
		const int16_t *q = p + w * SFX_LEAD_WIN;
		for (uint32_t j = 0; j < SFX_LEAD_WIN; j++) {
			int32_t v = q[j];
			s += (uint32_t)(v < 0 ? -v : v);
		}
		s /= SFX_LEAD_WIN;
		sums[w] = s;
		if (s > peak) peak = s;
	}
	if (peak < 32) return 0;

	uint32_t th = peak / 6;
	if (th < 1) th = 1;
	for (uint32_t w = 0; w < nwin; w++) {
		if (sums[w] >= th) {
			uint32_t lead = w * SFX_LEAD_WIN;
			return lead < SFX_LEAD_MAX ? lead : SFX_LEAD_MAX;
		}
	}
	return 0;
}

void audio_sfx_init(void) {
	g_loaded = 0;
	g_blob = NULL;
	memset(g_voices, 0, sizeof(g_voices));
	memset(g_last, 0, sizeof(g_last));
	memset(g_lead, 0, sizeof(g_lead));
	g_q_head = g_q_tail = 0;
	g_clock = 0;
	g_warned = 0;

    /* 用户数据包可能来自旧版本；版本不匹配时继续尝试随程序附带的包。 */
    const char *const paths[] = { SFX_PATH_DATA, SFX_PATH_APP };
    FILE *f = NULL; long bytes = 0;
    for (int i = 0; i < 2; ++i) {
        f = fopen(paths[i], "rb");
        if (!f) continue;
        if (fseek(f, 0, SEEK_END) == 0) bytes = ftell(f); else bytes = -1;
        if (bytes > 0 && (uint32_t)bytes == SFX_PCM_BYTES && fseek(f, 0, SEEK_SET) == 0) break;
        audio_logf("[s] sfx pcm mismatch at %s: file=%ld expect=%u\n", paths[i], bytes, (unsigned)SFX_PCM_BYTES);
        fclose(f); f = NULL;
    }
    if (!f) { audio_logf("[s] compatible sfx pcm not found, sfx disabled\n"); return; }

	int16_t *blob = (int16_t *)malloc((size_t)bytes);
	if (!blob) {
		audio_logf("[s] sfx pcm malloc %ld failed\n", bytes);
		fclose(f);
		return;
	}
	size_t got = fread(blob, 1, (size_t)bytes, f);
	fclose(f);
	if ((long)got != bytes) {
		audio_logf("[s] sfx pcm read %u/%ld\n", (unsigned)got, bytes);
		free(blob);
		return;
	}
	g_blob = blob;
	g_blob_frames = (uint32_t)(bytes / 2);
	g_loaded = SFX_PCM_COUNT;

	/* 逐音扫描前导静音（只在 init 做一次，之后零开销）。 */
	uint32_t trimmed = 0, max_lead = 0;
	for (uint32_t i = 0; i < SFX_PCM_COUNT; i++) {
		g_lead[i] = detect_lead(&SFX_PCM_TABLE[i]);
		if (g_lead[i]) trimmed++;
		if (g_lead[i] > max_lead) max_lead = g_lead[i];
	}
	audio_logf("[s] sfx ready: %d sounds, %uKB, %u frames; "
	           "lead-trim %u sounds, max %.1fms\n",
	           SFX_PCM_COUNT, (unsigned)(bytes / 1024), (unsigned)g_blob_frames,
	           trimmed, (double)max_lead * 1000.0 / (double)SFX_PCM_RATE);
}

void audio_sfx_shutdown(void) {
	if (g_blob) {
		free(g_blob);
		g_blob = NULL;
	}
	g_loaded = 0;
	memset(g_voices, 0, sizeof(g_voices));
}

int audio_sfx_loaded(void) { return g_loaded; }

void audio_sfx_set_volume(int vol) {
	if (vol < 0) vol = 0;
	if (vol > 255) vol = 255;
	g_master = vol;
}

int audio_sfx_volume(void) { return g_master; }

/* v97：植物爆炸音查表，说明见 audio_sfx.h。 */
const char *audio_sfx_explode_for(const char *plant, int fire_method) {
	if (plant && plant[0])
		for (unsigned i = 0; i < SFX_PLANT_SOUND_COUNT; i++)
			if (strcmp(SFX_PLANT_SOUND[i].plant, plant) == 0)
				return SFX_PLANT_SOUND[i].sfx;
	if (fire_method) return "ExplodeJalapeno";
	return "ExplodeCherrybomb";
}

void audio_sfx_play(const char *name) { audio_sfx_play_vol(name, 255); }

/* 跨场景延续的音效：入队时打 carry 标记，场景切换的 stop_all 不掐它。
 * 用于「准备/就绪/种植！」开场语音——三行字只停 2s，语音 5.26s，
 * 原作让语音自然播完、战斗 BGM 叠上来，而不是进战斗时硬截断。 */
void audio_sfx_play_carry(const char *name) { audio_sfx_play_carry_vol(name, 255, 1); }

static uint32_t g_rand = 0x2545F491u;

void audio_sfx_play_pick(const char *base, int count) {
	char buf[48];
	if (!base || count <= 0) return;
	if (count == 1) { audio_sfx_play(base); return; }
	/* 只由游戏线程调用，不需要原子性 */
	g_rand = g_rand * 1664525u + 1013904223u;
	if (snprintf(buf, sizeof(buf), "%s%d", base, (int)((g_rand >> 16) % (uint32_t)count))
	    >= (int)sizeof(buf)) return;
	audio_sfx_play(buf);
}

/* 从显式名字列表里轮播一个（变体名不规则时用，如 Chomp/Chomp2/Chompsoft）。
 * 这里不能用纯随机：音效层对「同名还在响」的请求直接丢弃，而 Chomp 三个
 * 变体都约 1s 长、冷却 320ms；啃食音现在锁在动画拍点上（普通僵尸约
 * 0.8s 一拍），随机连抽到同名就会把整整一拍吞掉，听感正是「音效和啃食
 * 动作对不上」。轮播保证相邻 count 次调用一定不同名，每拍都真的能出声。 */
void audio_sfx_play_names(const char *const *names, int count) {
	if (!names || count <= 0) return;
	if (count == 1) { audio_sfx_play(names[0]); return; }
	static unsigned int next;
	audio_sfx_play(names[next++ % (unsigned int)count]);
}

const char *audio_sfx_splat_for(const char *ptype) {
	if (!ptype || !ptype[0]) return NULL;
	for (uint32_t i = 0; i < SFX_SPLAT_COUNT; i++)
		if (strcmp(SFX_SPLAT_TABLE[i].ptype, ptype) == 0)
			return SFX_SPLAT_TABLE[i].sfx;
	return NULL;
}

void audio_sfx_play_vol(const char *name, int vol) { audio_sfx_play_carry_vol(name, vol, 0); }

void audio_sfx_play_carry_vol(const char *name, int vol, int carry) {
	if (g_loaded <= 0) return;
	int id = lookup(name);
	if (id < 0) {
		if (g_warned < 24) {
			audio_logf("[s] unknown sfx \"%s\"\n", name ? name : "(null)");
			g_warned++;
		}
		return;
	}
	if (vol < 0) vol = 0;
	if (vol > 255) vol = 255;

	uint32_t head = g_q_head;
	uint32_t next = (head + 1) % SFX_QUEUE;
	if (next == g_q_tail) return;          /* 队列满：丢弃，绝不阻塞游戏线程 */
	g_queue[head].id = (uint16_t)id;
	g_queue[head].vol = (uint8_t)vol;
	g_queue[head].carry = (uint8_t)(carry ? 1 : 0);
	g_q_head = next;
}

void audio_sfx_stop_all(void) {
	/* 只清声部；命令环里的残留会被混音线程消费后立即停掉，
	 * 所以再清一次环，避免「切场景前投的音」在下一个场景响。
	 * v119：带 carry 标记的（开场语音）例外——声部继续响，
	 * 环里的 carry 命令也保留，其余照旧清掉。 */
	for (int i = 0; i < SFX_VOICES; i++)
		if (!g_voices[i].carry) g_voices[i].active = 0;
	SfxCmd keep[SFX_QUEUE];
	uint32_t n = 0;
	for (uint32_t q = g_q_tail; q != g_q_head; q = (q + 1) % SFX_QUEUE) {
		if (g_queue[q].carry && n < SFX_QUEUE) keep[n++] = g_queue[q];
	}
	for (uint32_t i = 0; i < n; i++) g_queue[i] = keep[i];
	g_q_head = n;
	g_q_tail = 0;
}

static SfxVoice *alloc_voice(void) {
	/* 先找空闲的 */
	for (int i = 0; i < SFX_VOICES; i++) if (!g_voices[i].active) return &g_voices[i];
	/* 都满：抢进度最靠后的（最接近播完，损失最小） */
	SfxVoice *worst = &g_voices[0];
	uint32_t best = 0;
	for (int i = 0; i < SFX_VOICES; i++) {
		uint32_t r = g_voices[i].frames ? (g_voices[i].pos * 1024u / g_voices[i].frames) : 1024u;
		if (r >= best) { best = r; worst = &g_voices[i]; }
	}
	return worst;
}

/* 单个音效的增益倍率（百分比）。目前只有阳光收集音需要抬一档。
 * 用逻辑名而不是播放点，是因为 Sun* 有 4 个随机变体、5 个调用点，
 * 散在各处调音量迟早漏一个，也不会随将来新增入口自动生效。 */
static int sfx_gain_pct_for(const char *name) {
	if (name && name[0] == 'S' && name[1] == 'u' && name[2] == 'n' &&
	    name[3] >= '0' && name[3] <= '3' && name[4] == '\0')
		return SFX_SUN_COLLECT_GAIN_PCT;
	/* v235：钻石的独立拾取音，比金币高一档，见常量区注释。 */
	if (name && strcmp(name, "Diamond") == 0)
		return SFX_DIAMOND_GAIN_PCT;
	return 100;
}

/* 取空命令环，把请求变成声部。只在混音线程调用。 */
static void drain_queue(void) {
	while (g_q_tail != g_q_head) {
		SfxCmd c = g_queue[g_q_tail];
		g_q_tail = (g_q_tail + 1) % SFX_QUEUE;

		if (c.id >= SFX_PCM_COUNT) continue;
		const SfxPcmEntry *e = &SFX_PCM_TABLE[c.id];

		/* 冷却：同一个音短时间内不重复触发（原作靠动画事件节流，这里按时间） */
		uint32_t cd_frames = (uint32_t)e->cooldown_ms * (AUDIO_RATE / 1000u);
		uint32_t last = g_last[c.id];
		if (last != 0 && (uint32_t)(g_clock - last) < cd_frames) continue;

		/* 同名已在响时从头重启该声部，而不是把请求丢掉。
		 * 旧的「直接丢弃」在密集事件里会吞掉大量音：SplatNormal 长 0.5~0.7s、
		 * Sun 长 1.13s，而豌豆每 ~0.1s 就可能命中一次，随机变体撞上同名就
		 * 整整少一声，听感正是「打击音没跟上」。冷却已在上面挡住同帧堆叠，
		 * 重启不会变成机关枪；重用一个声部也就不会同相位叠成"嗡"。 */
		SfxVoice *v = NULL;
		for (int i = 0; i < SFX_VOICES; i++)
			if (g_voices[i].active && g_voices[i].id == c.id) { v = &g_voices[i]; break; }
		int was_same = (v != NULL);
		if (!v) v = alloc_voice();          /* 8 个都满时会抢进度最靠后的 */

		uint32_t lead = g_lead[c.id];
		v->pcm = g_blob + e->off + lead;
		v->frames = e->frames - lead;
		v->pos = 0;
		v->id = c.id;
		/* 重启保留当前增益，避免从满音量突然跳回 0 的咔哒；新分配/抢占的
		 * 声部则从 0 走 1ms 斜坡。 */
		if (!was_same || !v->active) v->gain = 0;
		int32_t vol = (int32_t)c.vol *
		              sfx_gain_pct_for(e->name) / 100;
		v->target = vol * SFX_GAIN_ONE / 255;
		if (v->target <= 0) v->target = 1;
		v->active = 1;
		v->carry = c.carry;
		g_last[c.id] = g_clock ? g_clock : 1;
	}
}

void audio_sfx_mix(int16_t *dst, int frames) {
	if (frames <= 0) return;
	if (frames > AUDIO_GRAIN) frames = AUDIO_GRAIN;

	drain_queue();

	int master=g_master;
	int any = 0;
	for (int i = 0; i < SFX_VOICES; i++) if (g_voices[i].active) { any = 1; break; }
	g_clock += (uint32_t)frames;
	if (!any) return;

	/* 先把 BGM 搬进累加缓冲，再叠音效，最后统一饱和写回 */
	for (int i = 0; i < frames * 2; i++) g_acc[i] = dst[i];

	for (int vi = 0; vi < SFX_VOICES; vi++) {
		SfxVoice *v = &g_voices[vi];
		if (!v->active) continue;
		for (int i = 0; i < frames; i++) {
			if (v->pos >= v->frames) { v->active = 0; break; }
			/* 接近结尾时拉回 0，避免自然结束的爆音 */
			if (v->frames - v->pos <= SFX_FADE) v->target = 0;

			int32_t s = (int32_t)v->pcm[v->pos] * v->gain;
			s >>= 8;
            s=s*master/255;
			g_acc[i * 2]     += s;
			g_acc[i * 2 + 1] += s;
			v->pos++;

			if (v->gain < v->target) {
				v->gain += SFX_GAIN_ONE / SFX_FADE + 1;
				if (v->gain > v->target) v->gain = v->target;
			} else if (v->gain > v->target) {
				v->gain -= SFX_GAIN_ONE / SFX_FADE + 1;
				if (v->gain < v->target) v->gain = v->target;
			}
		}
	}

	for (int i = 0; i < frames * 2; i++) {
		int32_t s = g_acc[i];
		if (s > 32767) s = 32767;
		else if (s < -32768) s = -32768;
		dst[i] = (int16_t)s;
	}
}
