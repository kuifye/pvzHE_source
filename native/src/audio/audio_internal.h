/* audio_internal.h —— audio.c 与 audio_bgm.c 之间的私有协议，外部不要包含。 */
#ifndef AUDIO_INTERNAL_H
#define AUDIO_INTERNAL_H

#include <stdint.h>

/* 输出线程每次交给硬件的帧数（48000Hz 下约 10.7ms 一块） */
#define AUDIO_GRAIN 512
#define AUDIO_RATE 48000

/* 由混音线程调用：把下一块立体声交织 PCM 填进 dst（frames 帧 = frames*2 个样本）。 */
void audio_bgm_render(int16_t *dst, int frames);

/* 设备初始化/关闭时调用（此时混音线程尚未启动或已结束）。 */
void audio_bgm_init(void);
void audio_bgm_shutdown(void);

/* 写 ux0:data/PVZH/audio.log；任何线程都可调用。 */
void audio_logf(const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 1, 2)))
#endif
    ;

#endif
